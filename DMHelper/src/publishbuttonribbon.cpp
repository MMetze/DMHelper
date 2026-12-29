#include "publishbuttonribbon.h"
#include "colorpushbutton.h"
#include "ui_publishbuttonribbon.h"
#include "networksharecontroller.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QMenu>
#include <QIcon>

static const char* const SHARE_ICON_LIVE = ":/img/data/icon_die_connected.png";
static const char* const SHARE_ICON_NOT_LIVE = ":/img/data/icon_die_disconnected.png";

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

    connect(ui->btnPublish, SIGNAL(clicked(bool)), this, SLOT(handleClicked(bool)));
    connect(ui->btnPublish, SIGNAL(toggled(bool)), this, SLOT(handleToggle(bool)));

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

void PublishButtonRibbon::setPublishEnabled(bool enabled)
{
    ui->btnPublish->setEnabled(enabled);
    ui->btnPlayersWindow->setEnabled(enabled);
    ui->btnCW->setEnabled(enabled);
    ui->btnColor->setEnabled(enabled);
    ui->btnCCW->setEnabled(enabled);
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
            ui->btnShareNetwork->setToolTip(QString("Share (starting): Sharing is starting. Click to stop sharing; use the arrow to show the share panel"));
            break;
        case NetworkShareState_Live:
            ui->btnShareNetwork->setToolTip(QString("Share (live): The Player's Window is shared on the network. Click to stop sharing; use the arrow for the address and viewers"));
            break;
        case NetworkShareState_Error:
            ui->btnShareNetwork->setToolTip(QString("Share (error): Sharing stopped with an error. Click to start sharing again; use the arrow to see the error"));
            break;
        default:
            ui->btnShareNetwork->setToolTip(QString("Share: Share the Player's Window on the network, so players can watch it in a web browser"));
            break;
    }
}

void PublishButtonRibbon::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    setStandardButtonSize(*ui->btnPublish, frameHeight);
    setStandardButtonSize(*ui->btnShareNetwork, frameHeight);

    setLineHeight(*ui->line_2, frameHeight);

    setStandardButtonSize(*ui->btnPlayersWindow, frameHeight);
    setLineHeight(*ui->line_3, frameHeight);
    setStandardButtonSize(*ui->btnCW, frameHeight);
    setStandardButtonSize(*ui->btnColor, frameHeight);
    setStandardButtonSize(*ui->btnCCW, frameHeight);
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
        ui->btnPublish->setIcon(QIcon(QString(":/img/data/icon_publishon.png")));
    }
    else
    {
        ui->btnPublish->setIcon(QIcon(QString(":/img/data/icon_publish.png")));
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
