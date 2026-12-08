#include "networkshareframe.h"
#include "ui_networkshareframe.h"
#include "networksharecontroller.h"
#include "mediamtxapiclient.h"
#include "optionscontainer.h"
#include "shareqrdialog.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QPointer>
#include <QScreen>
#include <QTimer>
#include <QDebug>

// The spec polls the viewer list every 2 s; a closed browser tab can stay listed for about 20 s (MediaMTX timeout)
static constexpr int VIEWER_POLL_INTERVAL_MS = 2000;
static const char* const VIEWER_STATE_READ = "read";
static const char* const VIEWER_TIME_FORMAT = "hh:mm";

NetworkShareFrame::NetworkShareFrame(NetworkShareController* controller, OptionsContainer* options, QWidget *parent) :
    QFrame(parent),
    ui(new Ui::NetworkShareFrame),
    _controller(controller),
    _options(options),
    _viewerTimer(new QTimer(this)),
    _playerWindowVisible(true),
    _viewerPollPending(false)
{
    ui->setupUi(this);

    // A popup: it closes when the DM clicks anywhere else
    setWindowFlags(Qt::Popup);

    connect(ui->btnCopy, &QAbstractButton::clicked, this, &NetworkShareFrame::copyViewerAddress);
    connect(ui->btnQrCode, &QAbstractButton::clicked, this, &NetworkShareFrame::showQrCode);
    connect(ui->btnRemoveViewer, &QAbstractButton::clicked, this, &NetworkShareFrame::handleRemoveViewer);
    connect(ui->btnRestart, &QAbstractButton::clicked, this, &NetworkShareFrame::handleRestart);
    connect(ui->btnFirewallNoteOk, &QAbstractButton::clicked, this, &NetworkShareFrame::handleFirewallNoteOk);
    connect(ui->listViewers, &QListWidget::itemSelectionChanged, this, &NetworkShareFrame::updateViewerButtons);

    _viewerTimer->setInterval(VIEWER_POLL_INTERVAL_MS);
    connect(_viewerTimer, &QTimer::timeout, this, &NetworkShareFrame::pollViewers);

    if(_controller)
    {
        connect(_controller, &NetworkShareController::stateChanged, this, &NetworkShareFrame::updateState);
        connect(_controller, &NetworkShareController::statusMessageChanged, this, &NetworkShareFrame::updateState);
        connect(_controller, &NetworkShareController::viewerUrlChanged, this, &NetworkShareFrame::updateState);
    }

    updateState();
}

NetworkShareFrame::~NetworkShareFrame()
{
    delete ui;
}

void NetworkShareFrame::showAt(QWidget* anchor)
{
    updateState();
    adjustSize();

    if(anchor)
    {
        // Below the button, kept on the button's screen
        QPoint position = anchor->mapToGlobal(QPoint(0, anchor->height()));
        QScreen* screen = anchor->screen();
        if(screen)
        {
            const QRect available = screen->availableGeometry();
            position.setX(qBound(available.left(), position.x(), qMax(available.left(), available.right() - width())));
            position.setY(qBound(available.top(), position.y(), qMax(available.top(), available.bottom() - height())));
        }
        move(position);
    }

    show();
    raise();
    activateWindow();
}

void NetworkShareFrame::copyAddress(const QString& address)
{
    if((address.isEmpty()) || (!QGuiApplication::clipboard()))
        return;

    QGuiApplication::clipboard()->setText(address);
}

void NetworkShareFrame::setPlayerWindowVisible(bool visible)
{
    if(_playerWindowVisible == visible)
        return;

    _playerWindowVisible = visible;
    updateState();
}

void NetworkShareFrame::showEvent(QShowEvent* event)
{
    QFrame::showEvent(event);
    pollViewers();
    _viewerTimer->start();
}

void NetworkShareFrame::hideEvent(QHideEvent* event)
{
    _viewerTimer->stop();
    QFrame::hideEvent(event);
}

void NetworkShareFrame::updateState()
{
    const int state = _controller ? _controller->state() : NetworkShareState_Off;
    const QString address = _controller ? _controller->viewerUrl() : QString();
    const bool live = (state == NetworkShareState_Live);

    QString status;
    switch(state)
    {
        case NetworkShareState_Starting:
            status = _controller->statusMessage().isEmpty() ? QString("Starting...") : _controller->statusMessage();
            break;
        case NetworkShareState_Live:
            status = QString("Live: players can watch at the address below.");
            if(!_playerWindowVisible)
                status += QString(" The Player's Window is hidden, so viewers see its last picture.");
            break;
        case NetworkShareState_Error:
            status = _controller->statusMessage().isEmpty() ? QString("Sharing stopped with an error.") : _controller->statusMessage();
            break;
        default:
            status = QString("Not sharing. Click Share on the ribbon to start.");
            break;
    }
    ui->lblStatus->setText(status);
    ui->btnRestart->setVisible(state == NetworkShareState_Error);

    ui->edtAddress->setText(address);
    ui->btnCopy->setEnabled(!address.isEmpty());
    ui->btnQrCode->setEnabled(!address.isEmpty());

    const bool showFirewallNote = (_options) && (!_options->getShareFirstUseShown());
    ui->label_4->setVisible(showFirewallNote);
    ui->frameFirewallNote->setVisible(showFirewallNote);

    if(!live)
        clearViewers();
    else if(isVisible())
        pollViewers();
}

void NetworkShareFrame::copyViewerAddress()
{
    copyAddress(_controller ? _controller->viewerUrl() : QString());
}

void NetworkShareFrame::showQrCode()
{
    const QString address = _controller ? _controller->viewerUrl() : QString();
    if(address.isEmpty())
        return;

    // The popup closes as the dialog takes the focus; the dialog belongs to the main window
    QWidget* dialogParent = parentWidget() ? parentWidget()->window() : nullptr;
    hide();

    ShareQrDialog dialog(address, dialogParent);
    dialog.exec();
}

void NetworkShareFrame::handleRemoveViewer()
{
    if((!_controller) || (!_controller->apiClient()))
        return;

    const QList<QListWidgetItem*> selected = ui->listViewers->selectedItems();
    for(QListWidgetItem* item : selected)
    {
        if(!item)
            continue;

        const QString sessionId = item->data(Qt::UserRole).toString();
        qInfo() << "[NetworkShare] Removing viewer" << item->text() << sessionId;
        QPointer<NetworkShareFrame> frame(this);
        _controller->apiClient()->kickWebRtcSession(sessionId, [frame](bool ok) {
            Q_UNUSED(ok);
            if(frame)
                frame->pollViewers();
        });
    }
}

void NetworkShareFrame::handleRestart()
{
    if(_controller)
        _controller->start();
}

void NetworkShareFrame::handleFirewallNoteOk()
{
    if(_options)
        _options->setShareFirstUseShown(true);

    updateState();
    adjustSize();
}

void NetworkShareFrame::pollViewers()
{
    if((!_controller) || (!_controller->apiClient()) || (_controller->state() != NetworkShareState_Live) || (_viewerPollPending))
        return;

    _viewerPollPending = true;
    const QString pathName = _controller->pathName();
    QPointer<NetworkShareFrame> frame(this);
    _controller->apiClient()->listWebRtcSessions([frame, pathName](bool ok, const QList<MediaMtxWebRtcSession>& sessions) {
        if(!frame)
            return;

        frame->_viewerPollPending = false;
        if((!ok) || (!frame->_controller) || (frame->_controller->state() != NetworkShareState_Live))
            return;

        // Keep the selection across updates
        QStringList selectedIds;
        const QList<QListWidgetItem*> selected = frame->ui->listViewers->selectedItems();
        for(QListWidgetItem* item : selected)
            selectedIds.append(item->data(Qt::UserRole).toString());

        frame->ui->listViewers->clear();
        int viewerCount = 0;
        for(const MediaMtxWebRtcSession& session : sessions)
        {
            // Only players watching the shared picture (DMHelper's own publishing session is not a viewer)
            if((session.state != QLatin1String(VIEWER_STATE_READ)) || (session.path != pathName))
                continue;

            QListWidgetItem* item = new QListWidgetItem(describeViewer(session.remoteAddress, session.userAgent) +
                                                        (session.created.isValid() ? QString(", since %1").arg(session.created.toLocalTime().toString(VIEWER_TIME_FORMAT)) : QString()));
            item->setData(Qt::UserRole, session.id);
            item->setToolTip(session.userAgent);
            frame->ui->listViewers->addItem(item);
            item->setSelected(selectedIds.contains(session.id));
            ++viewerCount;
        }

        frame->ui->lblViewerCount->setText(QString::number(viewerCount));
        frame->updateViewerButtons();
    });
}

void NetworkShareFrame::updateViewerButtons()
{
    ui->btnRemoveViewer->setEnabled((_controller) && (_controller->state() == NetworkShareState_Live) && (!ui->listViewers->selectedItems().isEmpty()));
}

void NetworkShareFrame::clearViewers()
{
    ui->listViewers->clear();
    ui->lblViewerCount->setText(QString::number(0));
    updateViewerButtons();
}

QString NetworkShareFrame::describeViewer(const QString& remoteAddress, const QString& userAgent)
{
    // "192.168.1.30:51234" -> "192.168.1.30"; IPv6 addresses come as "[...]:port"
    QString host = remoteAddress;
    const int portSeparator = host.lastIndexOf(QLatin1Char(':'));
    if((portSeparator > 0) && (host.count(QLatin1Char(':')) == 1))
        host = host.left(portSeparator);
    else if(host.startsWith(QLatin1Char('[')) && (host.contains(QLatin1String("]:"))))
        host = host.mid(1, host.indexOf(QLatin1String("]:")) - 1);

    // A rough device name from the browser's user agent, enough to tell the players' devices apart
    QString device;
    if(userAgent.contains(QLatin1String("iPhone")))
        device = QString("iPhone");
    else if(userAgent.contains(QLatin1String("iPad")))
        device = QString("iPad");
    else if(userAgent.contains(QLatin1String("Android")))
        device = QString("Android");
    else if(userAgent.contains(QLatin1String("Windows")))
        device = QString("Windows");
    else if(userAgent.contains(QLatin1String("Macintosh")))
        device = QString("Mac");
    else if(userAgent.contains(QLatin1String("Linux")))
        device = QString("Linux");

    return device.isEmpty() ? host : QString("%1 (%2)").arg(host, device);
}
