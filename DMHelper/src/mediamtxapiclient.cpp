#include "mediamtxapiclient.h"
#include "mediamtxconfig.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace
{
constexpr int API_REQUEST_TIMEOUT_MS = 1500;
constexpr int SESSION_ITEMS_PER_PAGE = 100;
constexpr int SESSION_MAX_PAGES = 20;
constexpr int HTTP_STATUS_OK = 200;

QJsonObject replyObject(QNetworkReply* reply, bool* ok)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    *ok = (reply->error() == QNetworkReply::NoError) && (status == HTTP_STATUS_OK);
    if(!*ok)
        return QJsonObject();

    const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
    return document.object();
}
}

MediaMtxApiClient::MediaMtxApiClient(QObject* parent) :
    QObject(parent),
    _network(new QNetworkAccessManager(this)),
    _port(0)
{
}

void MediaMtxApiClient::setPort(quint16 port)
{
    _port = port;
}

quint16 MediaMtxApiClient::port() const
{
    return _port;
}

QNetworkReply* MediaMtxApiClient::sendGet(const QString& path)
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS));
    url.setPort(_port);
    const int queryStart = path.indexOf(QLatin1Char('?'));
    url.setPath(queryStart < 0 ? path : path.left(queryStart));
    if(queryStart >= 0)
        url.setQuery(path.mid(queryStart + 1));

    QNetworkRequest request(url);
    request.setTransferTimeout(API_REQUEST_TIMEOUT_MS);
    return _network->get(request);
}

QNetworkReply* MediaMtxApiClient::sendPost(const QString& path)
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS));
    url.setPort(_port);
    url.setPath(path);

    QNetworkRequest request(url);
    request.setTransferTimeout(API_REQUEST_TIMEOUT_MS);
    return _network->post(request, QByteArray());
}

void MediaMtxApiClient::probe(std::function<void(bool ok)> callback)
{
    QNetworkReply* reply = sendGet(QStringLiteral("/v3/info"));
    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        bool ok = false;
        replyObject(reply, &ok);
        reply->deleteLater();
        callback(ok);
    });
}

void MediaMtxApiClient::getPath(const QString& name, std::function<void(bool ok, const QJsonObject& path)> callback)
{
    QNetworkReply* reply = sendGet(QStringLiteral("/v3/paths/get/") + name);
    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        bool ok = false;
        const QJsonObject object = replyObject(reply, &ok);
        reply->deleteLater();
        callback(ok, object);
    });
}

void MediaMtxApiClient::listWebRtcSessions(std::function<void(bool ok, const QList<MediaMtxWebRtcSession>& sessions)> callback)
{
    requestSessionPage(0, QList<MediaMtxWebRtcSession>(), callback);
}

void MediaMtxApiClient::requestSessionPage(int page, QList<MediaMtxWebRtcSession> collected,
                                           std::function<void(bool ok, const QList<MediaMtxWebRtcSession>& sessions)> callback)
{
    QNetworkReply* reply = sendGet(QStringLiteral("/v3/webrtc/sessions/list?page=%1&itemsPerPage=%2").arg(page).arg(SESSION_ITEMS_PER_PAGE));
    connect(reply, &QNetworkReply::finished, this, [this, reply, page, collected, callback]() mutable {
        bool ok = false;
        const QJsonObject object = replyObject(reply, &ok);
        reply->deleteLater();
        if(!ok)
        {
            callback(false, collected);
            return;
        }

        collected.append(parseSessions(object));
        const int pageCount = object.value(QStringLiteral("pageCount")).toInt();
        if((page + 1 < pageCount) && (page + 1 < SESSION_MAX_PAGES))
            requestSessionPage(page + 1, collected, callback);
        else
            callback(true, collected);
    });
}

void MediaMtxApiClient::kickWebRtcSession(const QString& id, std::function<void(bool ok)> callback)
{
    QNetworkReply* reply = sendPost(QStringLiteral("/v3/webrtc/sessions/kick/") + id);
    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (reply->error() == QNetworkReply::NoError) && (status == HTTP_STATUS_OK);
        reply->deleteLater();
        callback(ok);
    });
}

QList<MediaMtxWebRtcSession> MediaMtxApiClient::parseSessions(const QJsonObject& listReply)
{
    QList<MediaMtxWebRtcSession> result;
    const QJsonArray items = listReply.value(QStringLiteral("items")).toArray();
    for(const QJsonValue& value : items)
    {
        const QJsonObject item = value.toObject();
        MediaMtxWebRtcSession session;
        session.id = item.value(QStringLiteral("id")).toString();
        session.path = item.value(QStringLiteral("path")).toString();
        session.state = item.value(QStringLiteral("state")).toString();
        session.remoteAddress = item.value(QStringLiteral("remoteAddr")).toString();
        session.userAgent = item.value(QStringLiteral("userAgent")).toString();
        session.created = QDateTime::fromString(item.value(QStringLiteral("created")).toString(), Qt::ISODateWithMs);
        session.peerConnectionEstablished = item.value(QStringLiteral("peerConnectionEstablished")).toBool();
        session.outboundBytes = item.value(QStringLiteral("outboundBytes")).toVariant().toLongLong();
        result.append(session);
    }
    return result;
}
