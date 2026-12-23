#include "whepproxy.h"
#include "mediamtxconfig.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>
#include <QDebug>

namespace
{
constexpr int HTTP_NOT_FOUND = 404;
constexpr int HTTP_METHOD_NOT_ALLOWED = 405;
constexpr int HTTP_BAD_GATEWAY = 502;
constexpr int HTTP_UNAVAILABLE = 503;
constexpr int HTTP_GATEWAY_TIMEOUT = 504;
constexpr int HTTP_SUCCESS_FIRST = 200;
constexpr int HTTP_SUCCESS_LAST = 299;
constexpr int HTTP_CREATED = 201;

const char* const SESSION_SEGMENT_PATTERN = "^[A-Za-z0-9-]+$";
const char* const TYPE_TEXT = "text/plain; charset=utf-8";

// Request headers passed on to MediaMTX, and response headers passed back to the page
const char* const FORWARDED_REQUEST_HEADERS[] = { "content-type", "if-match", "accept" };
const char* const RETURNED_RESPONSE_HEADERS[] = { "Content-Type", "ETag", "Link", "Accept-Patch" };

TableHttpResponse textResponse(int status, const QByteArray& text)
{
    TableHttpResponse response;
    response.status = status;
    response.headers.append(qMakePair(QByteArrayLiteral("Content-Type"), QByteArray(TYPE_TEXT)));
    response.body = text;
    return response;
}

bool isSuccess(int status)
{
    return (status >= HTTP_SUCCESS_FIRST) && (status <= HTTP_SUCCESS_LAST);
}
}

WhepProxy::WhepProxy(TableServer* server, QObject* parent) :
    QObject(parent),
    _server(server),
    _network(new QNetworkAccessManager(this)),
    _upstreamPort(0),
    _pathName(server ? server->pathName() : QString::fromLatin1(MediaMtxConfig::DEFAULT_PATH_NAME)),
    _timeoutMs(DEFAULT_TIMEOUT_MS)
{
    if(_server)
    {
        _server->setWhepHandler(this);
        connect(_server, &TableServer::viewerRemoved, this, &WhepProxy::handleViewerRemoved);
    }
}

WhepProxy::~WhepProxy()
{
    if(_server)
        _server->setWhepHandler(nullptr);
}

void WhepProxy::setUpstream(quint16 port, const QString& pathName)
{
    _upstreamPort = port;
    if(!pathName.isEmpty())
        _pathName = pathName;
}

quint16 WhepProxy::upstreamPort() const
{
    return _upstreamPort;
}

void WhepProxy::setTimeoutMs(int timeoutMs)
{
    _timeoutMs = timeoutMs;
}

QString WhepProxy::whepBase() const
{
    return QStringLiteral("/%1/whep").arg(_pathName);
}

bool WhepProxy::isSessionPath(const QString& path) const
{
    const QString prefix = whepBase() + QStringLiteral("/");
    if(!path.startsWith(prefix))
        return false;

    static const QRegularExpression segmentPattern(QString::fromLatin1(SESSION_SEGMENT_PATTERN));
    return segmentPattern.match(path.mid(prefix.length())).hasMatch();
}

void WhepProxy::handleWhep(const TableHttpRequest& request, std::function<void(const TableHttpResponse&)> respond)
{
    if(_upstreamPort == 0)
    {
        respond(textResponse(HTTP_UNAVAILABLE, QByteArrayLiteral("The video is not ready yet.")));
        return;
    }

    const bool isBase = (request.path == whepBase());
    const bool isSession = isSessionPath(request.path);
    if((!isBase) && (!isSession))
    {
        respond(textResponse(HTTP_NOT_FOUND, QByteArrayLiteral("Not Found")));
        return;
    }

    const QByteArray method = request.method;
    const bool allowed = (method == "OPTIONS") || (isBase && (method == "POST")) || (isSession && ((method == "PATCH") || (method == "DELETE")));
    if(!allowed)
    {
        TableHttpResponse response = textResponse(HTTP_METHOD_NOT_ALLOWED, QByteArrayLiteral("Method Not Allowed"));
        response.headers.append(qMakePair(QByteArrayLiteral("Allow"), isBase ? QByteArrayLiteral("POST, OPTIONS") : QByteArrayLiteral("PATCH, DELETE, OPTIONS")));
        respond(response);
        return;
    }

    // Only the validated path goes upstream; the host and port are fixed.
    QUrl upstream;
    upstream.setScheme(QStringLiteral("http"));
    upstream.setHost(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS));
    upstream.setPort(_upstreamPort);
    upstream.setPath(request.path);

    QNetworkRequest forward(upstream);
    forward.setTransferTimeout(_timeoutMs);
    forward.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    forward.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    for(const char* header : FORWARDED_REQUEST_HEADERS)
    {
        const QByteArray value = request.headers.value(QByteArray(header));
        if(!value.isEmpty())
            forward.setRawHeader(QByteArray(header), value);
    }

    const QString viewerId = QString::fromUtf8(request.headers.value(QByteArray(TableServer::VIEWER_HEADER).toLower()));
    const QString requestPath = request.path;
    QNetworkReply* reply = _network->sendCustomRequest(forward, method, request.body);
    QPointer<WhepProxy> self(this);
    connect(reply, &QNetworkReply::finished, this, [self, reply, respond, method, viewerId, requestPath, upstream]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if(status == 0)
        {
            const bool timedOut = (reply->error() == QNetworkReply::OperationCanceledError) || (reply->error() == QNetworkReply::TimeoutError);
            qWarning() << "[WhepProxy]" << method << requestPath << "failed:" << reply->errorString();
            respond(textResponse(timedOut ? HTTP_GATEWAY_TIMEOUT : HTTP_BAD_GATEWAY,
                                 QByteArrayLiteral("The video server did not answer.")));
            return;
        }

        TableHttpResponse response;
        response.status = status;
        response.body = reply->readAll();
        for(const char* header : RETURNED_RESPONSE_HEADERS)
        {
            const QByteArray value = reply->rawHeader(QByteArray(header));
            if(!value.isEmpty())
                response.headers.append(qMakePair(QByteArray(header), value));
        }

        QString sessionPath;
        const QByteArray location = reply->rawHeader("Location");
        if((self) && (!location.isEmpty()))
        {
            sessionPath = self->rewriteLocation(location, upstream);
            if(!sessionPath.isEmpty())
                response.headers.append(qMakePair(QByteArrayLiteral("Location"), sessionPath.toUtf8()));
            else
                qWarning() << "[WhepProxy] Unexpected Location from MediaMTX, not passed on:" << location;
        }

        if((self) && (self->_server))
        {
            if((method == "POST") && (status == HTTP_CREATED) && (!sessionPath.isEmpty()) && (!viewerId.isEmpty()))
                self->_server->linkWhepSession(viewerId, sessionPath);
            else if((method == "DELETE") && isSuccess(status))
                self->_server->unlinkWhepSession(requestPath);
        }

        if(!isSuccess(status))
            qInfo() << "[WhepProxy]" << method << requestPath << "->" << status << response.body.left(200);
        respond(response);
    });
}

QString WhepProxy::rewriteLocation(const QByteArray& location, const QUrl& requestUrl) const
{
    // Location may be absolute or relative; keep only a path of the expected form.
    const QUrl resolved = requestUrl.resolved(QUrl::fromEncoded(location));
    if((resolved.host() != QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)) || (resolved.port() != _upstreamPort))
        return QString();

    const QString path = resolved.path();
    return isSessionPath(path) ? path : QString();
}

void WhepProxy::endSession(const QString& sessionPath)
{
    if((_upstreamPort == 0) || (!isSessionPath(sessionPath)))
        return;

    QUrl upstream;
    upstream.setScheme(QStringLiteral("http"));
    upstream.setHost(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS));
    upstream.setPort(_upstreamPort);
    upstream.setPath(sessionPath);

    QNetworkRequest request(upstream);
    request.setTransferTimeout(_timeoutMs);
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    QNetworkReply* reply = _network->sendCustomRequest(request, QByteArrayLiteral("DELETE"));
    connect(reply, &QNetworkReply::finished, this, [reply, sessionPath]() {
        reply->deleteLater();
        qInfo() << "[WhepProxy] Ended video session" << sessionPath << "->"
                << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    });
}

void WhepProxy::handleViewerRemoved(const QString& viewerId, const QString& sessionPath)
{
    Q_UNUSED(viewerId);
    if(!sessionPath.isEmpty())
        endSession(sessionPath);
}
