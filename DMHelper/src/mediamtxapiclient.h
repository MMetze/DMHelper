#ifndef MEDIAMTXAPICLIENT_H
#define MEDIAMTXAPICLIENT_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

// One WebRTC session as reported by GET /v3/webrtc/sessions/list.
struct MediaMtxWebRtcSession
{
    QString id;
    QString path;
    QString state;          // "read" or "publish"
    QString remoteAddress;
    QString userAgent;
    QDateTime created;
    bool peerConnectionEstablished = false;
    qint64 outboundBytes = 0;
};

// Asynchronous client for the MediaMTX control API (v3), bound to 127.0.0.1.
// All callbacks run on the thread that owns this object; none is called after
// the client is destroyed.
class MediaMtxApiClient : public QObject
{
    Q_OBJECT
public:
    explicit MediaMtxApiClient(QObject* parent = nullptr);

    void setPort(quint16 port);
    quint16 port() const;

    // GET /v3/info: true when the API answers.
    void probe(std::function<void(bool ok)> callback);
    // GET /v3/paths/get/<name>: the path object; "ready" is true once the source delivers data.
    void getPath(const QString& name, std::function<void(bool ok, const QJsonObject& path)> callback);
    // GET /v3/webrtc/sessions/list (all pages).
    void listWebRtcSessions(std::function<void(bool ok, const QList<MediaMtxWebRtcSession>& sessions)> callback);
    // POST /v3/webrtc/sessions/kick/<id>
    void kickWebRtcSession(const QString& id, std::function<void(bool ok)> callback);

    static QList<MediaMtxWebRtcSession> parseSessions(const QJsonObject& listReply);

private:
    QNetworkReply* sendGet(const QString& path);
    QNetworkReply* sendPost(const QString& path);
    void requestSessionPage(int page, QList<MediaMtxWebRtcSession> collected,
                            std::function<void(bool ok, const QList<MediaMtxWebRtcSession>& sessions)> callback);

    QNetworkAccessManager* _network;
    quint16 _port;
};

#endif // MEDIAMTXAPICLIENT_H
