#include "networkshareframe.h"
#include "ui_networkshareframe.h"
#include "networksharecontroller.h"
#include "optionscontainer.h"
#include "shareqrdialog.h"
#include "tableserver.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QSignalBlocker>
#include <QDebug>

static const char* const VIEWER_TIME_FORMAT = "hh:mm";
// The viewer's ping colour, shown as a dot in the list
static constexpr int VIEWER_SWATCH_SIZE = 12;
// List item data: true when the viewer joined as a player (Forget applies)
static constexpr int PLAYER_ROLE = Qt::UserRole + 1;

NetworkShareFrame::NetworkShareFrame(NetworkShareController* controller, OptionsContainer* options, QWidget *parent) :
    QFrame(parent),
    ui(new Ui::NetworkShareFrame),
    _controller(controller),
    _options(options),
    _playerWindowVisible(true)
{
    ui->setupUi(this);

    // A popup: it closes when the DM clicks anywhere else
    setWindowFlags(Qt::Popup);

    connect(ui->btnCopy, &QAbstractButton::clicked, this, &NetworkShareFrame::copyViewerAddress);
    connect(ui->btnQrCode, &QAbstractButton::clicked, this, &NetworkShareFrame::showQrCode);
    connect(ui->btnRemoveViewer, &QAbstractButton::clicked, this, &NetworkShareFrame::handleRemoveViewer);
    connect(ui->btnForget, &QAbstractButton::clicked, this, &NetworkShareFrame::handleForgetPlayer);
    connect(ui->btnRestart, &QAbstractButton::clicked, this, &NetworkShareFrame::handleRestart);
    connect(ui->btnFirewallNoteOk, &QAbstractButton::clicked, this, &NetworkShareFrame::handleFirewallNoteOk);
    connect(ui->listViewers, &QListWidget::itemSelectionChanged, this, &NetworkShareFrame::updateViewerButtons);

    // Viewer pings follow the option; MainWindow passes it on to the RemoteInputRouter
    if(_options)
    {
        ui->chkAllowViewerPings->setChecked(_options->getShareAllowViewerPings());
        connect(ui->chkAllowViewerPings, &QAbstractButton::toggled, _options, &OptionsContainer::setShareAllowViewerPings);
        connect(_options, &OptionsContainer::shareSettingsChanged, this, [this]() {
            const QSignalBlocker blocker(ui->chkAllowViewerPings);
            ui->chkAllowViewerPings->setChecked(_options->getShareAllowViewerPings());
        });
    }

    if(_controller)
    {
        connect(_controller, &NetworkShareController::stateChanged, this, &NetworkShareFrame::updateState);
        connect(_controller, &NetworkShareController::statusMessageChanged, this, &NetworkShareFrame::updateState);
        connect(_controller, &NetworkShareController::viewerUrlChanged, this, &NetworkShareFrame::updateState);
        if(_controller->tableServer())
            connect(_controller->tableServer(), &TableServer::viewersChanged, this, &NetworkShareFrame::updateViewers);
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
    else
        updateViewers();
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
    if((!_controller) || (!_controller->tableServer()))
        return;

    // Removing takes away the viewer's video too (the WHEP proxy ends its session)
    QStringList viewerIds;
    const QList<QListWidgetItem*> selected = ui->listViewers->selectedItems();
    for(QListWidgetItem* item : selected)
    {
        if(item)
            viewerIds.append(item->data(Qt::UserRole).toString());
    }

    for(const QString& viewerId : std::as_const(viewerIds))
    {
        qInfo() << "[NetworkShare] Removing viewer" << viewerId;
        _controller->tableServer()->removeViewer(viewerId);
    }
}

void NetworkShareFrame::handleForgetPlayer()
{
    if((!_controller) || (!_controller->tableServer()))
        return;

    // Forget clears the PC's stored player (TableCampaignLink) and stops that page rejoining by itself
    QStringList viewerIds;
    const QList<QListWidgetItem*> selected = ui->listViewers->selectedItems();
    for(QListWidgetItem* item : selected)
    {
        if((item) && (item->data(PLAYER_ROLE).toBool()))
            viewerIds.append(item->data(Qt::UserRole).toString());
    }

    for(const QString& viewerId : std::as_const(viewerIds))
    {
        qInfo() << "[NetworkShare] Forgetting the player of viewer" << viewerId;
        _controller->tableServer()->forgetPlayer(viewerId);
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

void NetworkShareFrame::updateViewers()
{
    if((!_controller) || (!_controller->tableServer()) || (_controller->state() != NetworkShareState_Live))
    {
        clearViewers();
        return;
    }

    // Keep the selection across updates
    QStringList selectedIds;
    const QList<QListWidgetItem*> selected = ui->listViewers->selectedItems();
    for(QListWidgetItem* item : selected)
        selectedIds.append(item->data(Qt::UserRole).toString());

    ui->listViewers->clear();
    const QList<TableViewerInfo> viewers = _controller->tableServer()->viewers();
    for(const TableViewerInfo& viewer : viewers)
    {
        // Players as "Name (PC)", with the device after it; anonymous viewers by their device
        const bool isPlayer = !viewer.pcId.isNull();
        QString text = describeViewer(viewer.address, viewer.userAgent);
        if(isPlayer)
            text = QString("%1 (%2) - %3").arg(viewer.name, viewer.pcName, text);
        if(viewer.joined.isValid())
            text += QString(", since %1").arg(viewer.joined.toString(VIEWER_TIME_FORMAT));
        if(!viewer.hasVideo)
            text += QString(" (video connecting)");

        QPixmap swatch(VIEWER_SWATCH_SIZE, VIEWER_SWATCH_SIZE);
        swatch.fill(Qt::transparent);
        QPainter painter(&swatch);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(viewer.colour);
        painter.drawEllipse(swatch.rect());
        painter.end();

        QListWidgetItem* item = new QListWidgetItem(QIcon(swatch), text);
        item->setData(Qt::UserRole, viewer.id);
        item->setData(PLAYER_ROLE, isPlayer);
        item->setToolTip(viewer.userAgent);
        ui->listViewers->addItem(item);
        item->setSelected(selectedIds.contains(viewer.id));
    }

    ui->lblViewerCount->setText(QString::number(viewers.count()));
    updateViewerButtons();
}

void NetworkShareFrame::updateViewerButtons()
{
    const bool live = (_controller) && (_controller->state() == NetworkShareState_Live);
    const QList<QListWidgetItem*> selected = ui->listViewers->selectedItems();
    bool playerSelected = false;
    for(const QListWidgetItem* item : selected)
        playerSelected = playerSelected || ((item) && (item->data(PLAYER_ROLE).toBool()));

    ui->btnRemoveViewer->setEnabled(live && (!selected.isEmpty()));
    ui->btnForget->setEnabled(live && playerSelected);
}

void NetworkShareFrame::clearViewers()
{
    ui->listViewers->clear();
    ui->lblViewerCount->setText(QString::number(0));
    updateViewerButtons();
}

QString NetworkShareFrame::describeViewer(const QString& address, const QString& userAgent)
{
    const QString host = address;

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
