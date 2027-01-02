#ifndef WHEPPROXY_H
#define WHEPPROXY_H

#include "tableserver.h"
#include <QObject>
#include <QPointer>

class QNetworkAccessManager;

// Forwards the viewer page's WHEP requests (/<path>/whep[/<session>]) from the table
// server to MediaMTX on localhost, rewrites Location so the session stays on the table
// server's address, and links each WHEP session to the viewer that opened it
// (X-DMH-Viewer). Upstream URLs are built only from the configured port, the fixed path
// and a validated session segment: never from anything else in the request.
class WhepProxy : public QObject, public ITableWhepHandler
{
    Q_OBJECT
public:
    static constexpr int DEFAULT_TIMEOUT_MS = 5000;

    explicit WhepProxy(TableServer* server, QObject* parent = nullptr);
    virtual ~WhepProxy() override;

    // MediaMTX's WebRTC HTTP port on 127.0.0.1; 0 = not available (requests get 503)
    void setUpstream(quint16 port, const QString& pathName);
    quint16 upstreamPort() const;
    void setTimeoutMs(int timeoutMs);

    virtual void handleWhep(const TableHttpRequest& request, std::function<void(const TableHttpResponse&)> respond) override;

    // True for "/<path>/whep/<segment>" with a segment of letters, digits and '-'
    bool isSessionPath(const QString& path) const;

public slots:
    // Ends a viewer's video session at MediaMTX (DELETE), e.g. when the DM removes the viewer.
    void endSession(const QString& sessionPath);
    void handleViewerRemoved(const QString& viewerId, const QString& sessionPath);

private:
    QString whepBase() const;
    QString rewriteLocation(const QByteArray& location, const QUrl& requestUrl) const;

    QPointer<TableServer> _server;
    QNetworkAccessManager* _network;
    quint16 _upstreamPort;
    QString _pathName;
    int _timeoutMs;
};

#endif // WHEPPROXY_H
