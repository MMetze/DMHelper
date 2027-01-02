#include "campaignobjectframe.h"
#include <QDebug>

CampaignObjectFrame::CampaignObjectFrame(QWidget *parent) :
    QFrame(parent),
    _controlHub(nullptr),
    _undoStack(),
    _controlConnections(),
    _publishEnabled(false),
    _publishLayered(false),
    _publishLayers(),
    _publishSelectedLayer(0)
{
    // Remember the publish state each frame announces, so it can be announced again (emitPublishState)
    connect(this, &CampaignObjectFrame::setPublishEnabled, this, [this](bool enabled, bool layered) {
        _publishEnabled = enabled;
        _publishLayered = layered;
    });
    connect(this, &CampaignObjectFrame::setLayers, this, [this](QList<Layer*> layers, int selected) {
        _publishLayers = layers;
        _publishSelectedLayer = selected;
    });
}

CampaignObjectFrame::~CampaignObjectFrame()
{
    for(const QMetaObject::Connection& connection : std::as_const(_controlConnections))
        disconnect(connection);
}

void CampaignObjectFrame::activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer)
{
    Q_UNUSED(object);
    Q_UNUSED(currentRenderer);

    emit checkableChanged(false);
    emit setPublishEnabled(false, false);
}

void CampaignObjectFrame::deactivateObject()
{
}

void CampaignObjectFrame::bindControls(ControlHub* hub)
{
    if(_controlHub)
        unbindControls();

    _controlHub = hub;
}

void CampaignObjectFrame::unbindControls()
{
    for(const QMetaObject::Connection& connection : std::as_const(_controlConnections))
        disconnect(connection);
    _controlConnections.clear();
    _controlHub = nullptr;
}

bool CampaignObjectFrame::isControlsBound() const
{
    return _controlHub != nullptr;
}

void CampaignObjectFrame::refreshControls()
{
}

bool CampaignObjectFrame::isPublishEnabled() const
{
    return _publishEnabled;
}

bool CampaignObjectFrame::isPublishLayered() const
{
    return _publishLayered;
}

QList<Layer*> CampaignObjectFrame::getPublishLayers() const
{
    return _publishLayers;
}

int CampaignObjectFrame::getPublishSelectedLayer() const
{
    return _publishSelectedLayer;
}

void CampaignObjectFrame::selectLayer(int selected)
{
    _publishSelectedLayer = selected;
    layerSelected(selected);
}

void CampaignObjectFrame::emitPublishState()
{
    const bool enabled = _publishEnabled;
    const bool layered = _publishLayered;
    const QList<Layer*> layers = _publishLayers;
    const int selected = _publishSelectedLayer;

    emit setPublishEnabled(enabled, layered);
    if(enabled)
        emit setLayers(layers, selected);
}

QUndoStack* CampaignObjectFrame::getUndoStack() const
{
    return _undoStack;
}

void CampaignObjectFrame::publishClicked(bool checked)
{
    Q_UNUSED(checked);
    qDebug() << "[CampaignObjectFrame] Unexpected base class call of publishClicked for " << this;
}

void CampaignObjectFrame::setRotation(int rotation)
{
    Q_UNUSED(rotation);
    qDebug() << "[CampaignObjectFrame] Unexpected base class call of setRotation for " << this;
}

void CampaignObjectFrame::setBackgroundColor(const QColor& color)
{
    Q_UNUSED(color);
    qDebug() << "[CampaignObjectFrame] Unexpected base class call of setBackgroundColor for " << this;
}

void CampaignObjectFrame::editLayers()
{
    qDebug() << "[CampaignObjectFrame] Unexpected base class call of editLayers for " << this;
}

void CampaignObjectFrame::layerSelected(int selected)
{
    Q_UNUSED(selected);
}

void CampaignObjectFrame::addControlConnection(const QMetaObject::Connection& connection)
{
    _controlConnections.append(connection);
}

ControlHub* CampaignObjectFrame::getControlHub() const
{
    return _controlHub;
}

void CampaignObjectFrame::setUndoStack(QUndoStack* undoStack)
{
    if(_undoStack == undoStack)
        return;

    _undoStack = undoStack;
    emit undoStackChanged(undoStack);
}
