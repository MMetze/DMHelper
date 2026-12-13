#include "publishbuttonribbon.h"
#include "colorpushbutton.h"
#include "layer.h"
#include "ui_publishbuttonribbon.h"
#include "networksharecontroller.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QMenu>
#include <QHash>
#include <QIcon>
#include <QPixmap>

static const char* const SHARE_ICON_LIVE = ":/img/data/icon_die_connected.png";
static const char* const SHARE_ICON_NOT_LIVE = ":/img/data/icon_die_disconnected.png";

// Upper bound on cached layer menu icons before the cache is flushed
static constexpr int LAYER_MENU_ICON_CACHE_MAX = 256;

// Every ribbon page has its own publish ribbon and they all receive the same layer list,
// so convert each layer icon image to a QIcon once and share it (keyed on the image's cacheKey).
static QIcon layerMenuIcon(const QImage& image)
{
    static QHash<qint64, QIcon> iconCache;

    if(image.isNull())
        return QIcon();

    auto it = iconCache.constFind(image.cacheKey());
    if(it != iconCache.constEnd())
        return it.value();

    if(iconCache.count() >= LAYER_MENU_ICON_CACHE_MAX)
        iconCache.clear();

    QIcon icon(QPixmap::fromImage(image));
    iconCache.insert(image.cacheKey(), icon);
    return icon;
}

PublishButtonRibbon::PublishButtonRibbon(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::PublishButtonRibbon),
    _shareState(NetworkShareState_Off),
    _shareCopyAction(nullptr),
    _shareQrCodeAction(nullptr)
{
    ui->setupUi(this);

    createShareMenu();
    connect(ui->btnShareNetwork, &QAbstractButton::clicked, this, &PublishButtonRibbon::handleShareClicked);
    ui->lblShareState->installEventFilter(this);

    connect(ui->btnPublish, SIGNAL(clicked(bool)), this, SLOT(handleClicked(bool)));
    connect(ui->btnPublish, SIGNAL(toggled(bool)), this, SLOT(handleToggle(bool)));

    connect(ui->btnLayerTool, &QAbstractButton::clicked, this, &PublishButtonRibbon::layersClicked);
    connect(ui->btnCW, SIGNAL(clicked()), ui->btnColor, SLOT(rotateCW()));
    connect(ui->btnCW, SIGNAL(clicked()), this, SIGNAL(rotateCW()));
    connect(ui->btnCW, SIGNAL(clicked()), this, SLOT(handleRotation()));
    connect(ui->btnCCW, SIGNAL(clicked()), ui->btnColor, SLOT(rotateCCW()));
    connect(ui->btnCCW, SIGNAL(clicked()), this, SIGNAL(rotateCCW()));
    connect(ui->btnCCW, SIGNAL(clicked()), this, SLOT(handleRotation()));

    connect(ui->btnColor, SIGNAL(rotationChanged(int)), this, SIGNAL(rotationChanged(int)));
    connect(ui->btnColor, SIGNAL(colorChanged(const QColor&)), this, SLOT(handleColorChanged(const QColor&)));

    connect(ui->btnPlayersWindow, SIGNAL(clicked(bool)), this, SIGNAL(playersWindowClicked(bool)));

    setDefaults();

    setCheckable(true);
    setShareState(NetworkShareState_Off);
}

PublishButtonRibbon::~PublishButtonRibbon()
{
    delete ui;
}

bool PublishButtonRibbon::isChecked() const
{
    return ui->btnPublish->isChecked();
}

bool PublishButtonRibbon::isCheckable() const
{
    return ui->btnPublish->isCheckable();
}

QColor PublishButtonRibbon::getColor() const
{
    return ui->btnColor->getColor();
}

int PublishButtonRibbon::getRotation() const
{
    return ui->btnColor->getRotation();
}

PublishButtonRibbon* PublishButtonRibbon::getPublishRibbon()
{
    return this;
}

void PublishButtonRibbon::setChecked(bool checked)
{
    if(ui->btnPublish->isChecked() != checked)
    {
        ui->btnPublish->setChecked(checked);
        //emit clicked(checked);
    }
}

void PublishButtonRibbon::setCheckable(bool checkable)
{
    ui->btnPublish->setCheckable(checkable);
}

void PublishButtonRibbon::setRotation(int rotation)
{
    ui->btnColor->setRotation(rotation);
}

void PublishButtonRibbon::setColor(const QColor& color)
{
    ui->btnColor->setColor(color);
}

void PublishButtonRibbon::clickPublish()
{
    ui->btnPublish->click();
}

void PublishButtonRibbon::cancelPublish()
{
    if((ui->btnPublish->isCheckable()) && (ui->btnPublish->isChecked()))
    {
        setChecked(false);
        handleClicked(false);
    }
}

void PublishButtonRibbon::setPlayersWindow(bool checked)
{
    ui->btnPlayersWindow->setChecked(checked);
}

void PublishButtonRibbon::setLayersEnabled(bool enabled)
{
    ui->btnLayerTool->setEnabled(enabled);
}

void PublishButtonRibbon::setLayers(QList<Layer*> layers, int selected)
{
    QMenu* oldMenu = ui->btnLayerTool->menu();
    if(oldMenu)
    {
        ui->btnLayerTool->setMenu(nullptr);
        oldMenu->deleteLater();
    }

    QAction* newDefaultAction = nullptr;
    if(layers.count() > 0)
    {
        QMenu* newMenu = new QMenu(this);
        QAction* newAction = nullptr;

        // Layers to be added in reverse order to put top-level layer at the top of the list
        for(int i = layers.count() - 1; i >= 0; --i)
        {
            if(layers.at(i))
            {
                newAction = new QAction(layerMenuIcon(layers.at(i)->getLayerIcon()), layers.at(i)->getName());
                newAction->setData(i);
                newMenu->addAction(newAction);
                if(selected == i)
                    newDefaultAction = newAction;
            }
        }

        if(!newDefaultAction)
            newDefaultAction = newAction;

        newMenu->addSeparator();
        newMenu->addAction(new QAction(QIcon(":/img/data/icon_layers.png"), QString("Edit Layers...")));

        connect(newMenu, &QMenu::triggered, this, &PublishButtonRibbon::selectLayerAction);
        ui->btnLayerTool->setMenu(newMenu);
    }

    selectLayerAction(newDefaultAction);
}

void PublishButtonRibbon::setShareState(int state)
{
    _shareState = state;

    const bool sharing = (state == NetworkShareState_Starting) || (state == NetworkShareState_Live);
    {
        QSignalBlocker blocker(ui->btnShareNetwork);
        ui->btnShareNetwork->setChecked(sharing);
    }

    ui->btnShareNetwork->setIcon(QIcon(QString(state == NetworkShareState_Live ? SHARE_ICON_LIVE : SHARE_ICON_NOT_LIVE)));

    const bool live = (state == NetworkShareState_Live);
    if(_shareCopyAction)
        _shareCopyAction->setEnabled(live);
    if(_shareQrCodeAction)
        _shareQrCodeAction->setEnabled(live);

    switch(state)
    {
        case NetworkShareState_Starting:
            ui->lblShareState->setText(QString("Starting"));
            ui->btnShareNetwork->setToolTip(QString("Sharing is starting. Click to stop sharing; use the arrow to show the share panel"));
            break;
        case NetworkShareState_Live:
            ui->lblShareState->setText(QString("Live"));
            ui->btnShareNetwork->setToolTip(QString("The Player's Window is shared on the network. Click to stop sharing; use the arrow for the address and viewers"));
            break;
        case NetworkShareState_Error:
            ui->lblShareState->setText(QString("Error"));
            ui->btnShareNetwork->setToolTip(QString("Sharing stopped with an error. Click to start sharing again; use the arrow to see the error"));
            break;
        default:
            ui->lblShareState->setText(QString("Share"));
            ui->btnShareNetwork->setToolTip(QString("Share the Player's Window on the network, so players can watch it in a web browser"));
            break;
    }
}

void PublishButtonRibbon::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    setStandardButtonSize(*ui->lblPublish, *ui->btnPublish, frameHeight);
    setStandardButtonSize(*ui->lblShareState, *ui->btnShareNetwork, frameHeight);

    setLineHeight(*ui->line_2, frameHeight);
    setLineHeight(*ui->line_4, frameHeight);

    int labelHeight = getLabelHeight(*ui->lblPublish, frameHeight);
    int buttonSize = height() - labelHeight;
    setButtonSize(*ui->btnPlayersWindow, buttonSize, buttonSize);
    setLineHeight(*ui->line_3, buttonSize);
    setWidgetSize(*ui->btnLayerTool, buttonSize * 10 / 8, buttonSize);
    setWidgetSize(*ui->lblLayers, buttonSize * 10 / 8, labelHeight);
    setButtonSize(*ui->btnCW, buttonSize, buttonSize);
    setButtonSize(*ui->btnColor, buttonSize, buttonSize);
    setButtonSize(*ui->btnCCW, buttonSize, buttonSize);
    setWidgetSize(*ui->lblPlayersWindow, buttonSize * 4 + 10, labelHeight);
}

bool PublishButtonRibbon::eventFilter(QObject* watched, QEvent* event)
{
    // A click on the Share label opens the share panel (a click on the button starts or stops sharing)
    if((event) && (event->type() == QEvent::MouseButtonRelease))
    {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        if((watched == ui->lblShareState) && (mouseEvent->button() == Qt::LeftButton))
        {
            emit shareNetworkPanelRequested(ui->btnShareNetwork);
            return true;
        }
    }

    return RibbonFrame::eventFilter(watched, event);
}

void PublishButtonRibbon::handleShareClicked(bool checked)
{
    emit shareNetworkClicked(checked, ui->btnShareNetwork);

    // The button follows the sharing state, not the click: if nothing started (or stopped), put it back
    setShareState(_shareState);
}

void PublishButtonRibbon::handleToggle(bool checked)
{
    if(checked)
    {
        emit colorChanged(ui->btnColor->getColor());
        ui->btnPublish->setIcon(QIcon(QPixmap(":/img/data/icon_publishon.png")));
    }
    else
    {
        ui->btnPublish->setIcon(QIcon(QPixmap(":/img/data/icon_publish.png")));
    }
}

void PublishButtonRibbon::handleClicked(bool checked)
{
    if((!ui->btnPublish->isCheckable()) || (checked))
        emit colorChanged(ui->btnColor->getColor());

    emit clicked(checked);
}

void PublishButtonRibbon::handleRotation()
{
    emit rotationChanged(ui->btnColor->getRotation());
}

void PublishButtonRibbon::handleColorChanged(const QColor& color)
{
    emit buttonColorChanged(color);

    if(ui->btnPublish->isCheckable())
        emit colorChanged(color);
}

void PublishButtonRibbon::selectLayerAction(QAction* action)
{
    if((action) && (action->text() == QString("Edit Layers...")))
    {
        emit layersClicked();
        return;
    }

    ui->btnLayerTool->setIcon(action ? action->icon() : QIcon(":/img/data/icon_layers.png"));
    ui->btnLayerTool->setToolTip(action ? action->text() : QString("Select the active layer"));

    if(ui->btnLayerTool->menu())
        ui->btnLayerTool->menu()->setDefaultAction(action);

    if(action)
        emit layerSelected(action->data().toInt());
}

void PublishButtonRibbon::setDefaults()
{
    ui->btnPublish->setAutoDefault(false);
    ui->btnCW->setAutoDefault(false);
    ui->btnCCW->setAutoDefault(false);
    ui->btnColor->setAutoDefault(false);

    ui->btnPublish->setDefault(false);
    ui->btnCW->setDefault(false);
    ui->btnCCW->setDefault(false);
    ui->btnColor->setDefault(false);
}

void PublishButtonRibbon::createShareMenu()
{
    // The Share button's arrow (MenuButtonPopup in the .ui): the panel, plus quick access to the address while live
    QMenu* shareMenu = new QMenu(this);

    QAction* panelAction = shareMenu->addAction(QString("Show Share Panel..."));
    connect(panelAction, &QAction::triggered, this, [this]() { emit shareNetworkPanelRequested(ui->btnShareNetwork); });

    shareMenu->addSeparator();

    _shareCopyAction = shareMenu->addAction(QString("Copy Address"));
    connect(_shareCopyAction, &QAction::triggered, this, &PublishButtonRibbon::shareCopyAddressRequested);

    _shareQrCodeAction = shareMenu->addAction(QString("Show QR Code..."));
    connect(_shareQrCodeAction, &QAction::triggered, this, &PublishButtonRibbon::shareQrCodeRequested);

    ui->btnShareNetwork->setMenu(shareMenu);
}
