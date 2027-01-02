#include "remoteinputrouter.h"
#include "playerwindowframesource.h"
#include "publishglbattlerenderer.h"
#include "publishglframe.h"
#include "tableserver.h"
#include <QDebug>

RemoteInputRouter::RemoteInputRouter(TableServer* server, PlayerWindowFrameSource* source, PublishGLFrame* frame, QObject* parent) :
    QObject(parent),
    _server(server),
    _source(source),
    _frame(frame),
    _pingsAllowed(false)
{
    if(_server)
        connect(_server, &TableServer::pingRequested, this, &RemoteInputRouter::handlePing);
    if(_frame)
        connect(_frame, &PublishGLFrame::rendererChanged, this, &RemoteInputRouter::updateCapabilities);

    updateCapabilities();
}

bool RemoteInputRouter::pingsAllowed() const
{
    return _pingsAllowed;
}

bool RemoteInputRouter::pingCapable() const
{
    // Pings are anchored on the map, so only a published map or battle can show them
    return (_frame) && (dynamic_cast<PublishGLBattleRenderer*>(_frame->getRenderer()) != nullptr);
}

void RemoteInputRouter::setPingsAllowed(bool allowed)
{
    if(_pingsAllowed == allowed)
        return;

    _pingsAllowed = allowed;
    qInfo() << "[RemoteInputRouter] Viewer pings" << (allowed ? "allowed" : "off");
    updateCapabilities();
}

void RemoteInputRouter::handlePing(const QString& viewerId, const QPointF& point, const QColor& colour, const QString& name)
{
    if((!_pingsAllowed) || (!pingCapable()) || (!_source) || (!_frame))
        return;

    QPointF logicalPos;
    if(!_source->streamToWindow(point, logicalPos))
        return;     // in the stream's letterbox bars, or not capturing

    qDebug() << "[RemoteInputRouter] Ping from" << viewerId << "at" << point << "-> window" << logicalPos;
    _frame->requestPing(logicalPos, colour, name);
}

void RemoteInputRouter::updateCapabilities()
{
    if(!_server)
        return;

    TableCapabilities capabilities;
    capabilities.ping = _pingsAllowed && pingCapable();
    _server->setCapabilities(capabilities);
}
