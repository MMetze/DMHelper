#include "publishbuttonproxy.h"
#include "publishbuttonribbon.h"
#include "networksharecontroller.h"

PublishButtonProxy::PublishButtonProxy(QObject *parent) :
    QObject(parent),
    _rotation(0),
    _shareState(NetworkShareState_Off),
    _publishEnabled(false),
    _checked(false)
{
    connect(this, SIGNAL(rotationChanged(int)), this, SLOT(internalSetRotation(int)));
    connect(this, &PublishButtonProxy::shareSetChecked, this, &PublishButtonProxy::internalSetChecked);
    connect(this, SIGNAL(shareSetRotation(int)), this, SLOT(internalSetRotation(int)));
}

void PublishButtonProxy::addPublishButton(PublishButtonRibbon* publishButton)
{
    if(!publishButton)
        return;

    connect(publishButton, SIGNAL(clicked(bool)), this, SIGNAL(clicked(bool)));
    connect(publishButton, SIGNAL(clicked(bool)), this, SIGNAL(shareSetChecked(bool)));
    connect(publishButton, SIGNAL(rotateCW()), this, SIGNAL(rotateCW()));
    connect(publishButton, SIGNAL(rotateCCW()), this, SIGNAL(rotateCCW()));
    connect(publishButton, SIGNAL(rotationChanged(int)), this, SIGNAL(rotationChanged(int)));
    connect(publishButton, SIGNAL(rotationChanged(int)), this, SIGNAL(shareSetRotation(int)));
    connect(publishButton, SIGNAL(colorChanged(const QColor&)), this, SIGNAL(colorChanged(const QColor&)));
    connect(publishButton, SIGNAL(colorChanged(const QColor&)), this, SIGNAL(shareSetColor(const QColor&)));
    connect(publishButton, SIGNAL(buttonColorChanged(const QColor&)), this, SIGNAL(shareSetColor(const QColor&)));
    connect(publishButton, SIGNAL(playersWindowClicked(bool)), this, SIGNAL(playersWindowClicked(bool)));
    connect(publishButton, SIGNAL(playersWindowClicked(bool)), this, SIGNAL(shareSetPlayersWindow(bool)));

    // Only the publish buttons follow the entry; the Share button is always available
    connect(this, &PublishButtonProxy::sharePublishEnabled, publishButton, &PublishButtonRibbon::setPublishEnabled);
    connect(this, SIGNAL(shareSetChecked(bool)), publishButton, SLOT(setChecked(bool)));
    connect(this, SIGNAL(shareSetCheckable(bool)), publishButton, SLOT(setCheckable(bool)));
    connect(this, SIGNAL(shareSetRotation(int)), publishButton, SLOT(setRotation(int)));
    connect(this, SIGNAL(shareSetColor(const QColor&)), publishButton, SLOT(setColor(const QColor&)));
    connect(this, SIGNAL(shareCancelPublish()), publishButton, SLOT(cancelPublish()));
    connect(this, SIGNAL(shareSetPlayersWindow(bool)), publishButton, SLOT(setPlayersWindow(bool)));

    connect(publishButton, &PublishButtonRibbon::shareNetworkClicked, this, &PublishButtonProxy::shareNetworkClicked);
    connect(publishButton, &PublishButtonRibbon::shareNetworkPanelRequested, this, &PublishButtonProxy::shareNetworkPanelRequested);
    connect(publishButton, &PublishButtonRibbon::shareCopyAddressRequested, this, &PublishButtonProxy::shareCopyAddressRequested);
    connect(publishButton, &PublishButtonRibbon::shareQrCodeRequested, this, &PublishButtonProxy::shareQrCodeRequested);
    connect(this, &PublishButtonProxy::shareSetShareState, publishButton, &PublishButtonRibbon::setShareState);
    publishButton->setShareState(_shareState);

    // A button added now must show the current state, not the one it had when its tab was last shown
    publishButton->setPublishEnabled(_publishEnabled);
    publishButton->setChecked(_checked);
}

void PublishButtonProxy::removePublishButton(PublishButtonRibbon* publishButton)
{
    if(!publishButton)
        return;

    disconnect(publishButton, nullptr, this, nullptr);
    disconnect(this, nullptr, publishButton, nullptr);
}

int PublishButtonProxy::getRotation() const
{
    return _rotation;
}

bool PublishButtonProxy::isPublishEnabled() const
{
    return _publishEnabled;
}

bool PublishButtonProxy::isChecked() const
{
    return _checked;
}

void PublishButtonProxy::setPublishEnabled(bool enabled, bool layered)
{
    Q_UNUSED(layered);

    _publishEnabled = enabled;
    emit sharePublishEnabled(enabled);
}

void PublishButtonProxy::setChecked(bool checked)
{
    emit shareSetChecked(checked);
}

void PublishButtonProxy::setCheckable(bool checkable)
{
    Q_UNUSED(checkable);

    emit shareSetCheckable(true);
}

void PublishButtonProxy::setRotation(int rotation)
{
    emit shareSetRotation(rotation);
}

void PublishButtonProxy::setColor(const QColor& color)
{
    emit shareSetColor(color);
}

void PublishButtonProxy::cancelPublish()
{
    emit shareCancelPublish();
}

void PublishButtonProxy::setPlayersWindow(bool checked)
{
    emit shareSetPlayersWindow(checked);
}

void PublishButtonProxy::setShareState(int state)
{
    _shareState = state;
    emit shareSetShareState(state);
}

void PublishButtonProxy::internalSetRotation(int rotation)
{
    _rotation = rotation;
}

void PublishButtonProxy::internalSetChecked(bool checked)
{
    _checked = checked;
}
