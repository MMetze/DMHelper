#ifndef REMOTEINPUTROUTER_H
#define REMOTEINPUTROUTER_H

#include <QObject>
#include <QPointer>

class PlayerWindowFrameSource;
class PublishGLFrame;
class TableServer;

// Viewer input from Share on network (dev/specs/viewer-interaction.md): maps a viewer's
// 0-1 point over the stream frame back to the player window and hands it to the player
// window as a ping, which the published battle shows. Also tells the table server whether
// pings are possible right now (allowed by the DM, and a map or battle is on the player window).
class RemoteInputRouter : public QObject
{
    Q_OBJECT
public:
    RemoteInputRouter(TableServer* server, PlayerWindowFrameSource* source, PublishGLFrame* frame, QObject* parent = nullptr);

    bool pingsAllowed() const;
    bool pingCapable() const;

public slots:
    void setPingsAllowed(bool allowed);

private slots:
    // name: the player's name, empty for an anonymous viewer
    void handlePing(const QString& viewerId, const QPointF& point, const QColor& colour, const QString& name);
    void updateCapabilities();

private:
    QPointer<TableServer> _server;
    QPointer<PlayerWindowFrameSource> _source;
    QPointer<PublishGLFrame> _frame;
    bool _pingsAllowed;
};

#endif // REMOTEINPUTROUTER_H
