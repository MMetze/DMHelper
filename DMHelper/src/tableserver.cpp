#include "tableserver.h"
#include <QFile>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QDebug>
#include <chrono>

const char* const TableServer::VIEWER_HEADER = "X-DMH-Viewer";

namespace
{
const char* const SERVER_NAME = "DMHelper";
const char* const DEFAULT_PATH_NAME = "table";

// HTTP limits: a viewer only ever sends small requests (page, script, SDP offers)
constexpr int MAX_REQUEST_HEAD_BYTES = 8 * 1024;
constexpr int MAX_REQUEST_BODY_BYTES = 64 * 1024;
constexpr int REQUEST_TIMEOUT_MS = 10000;
// A viewer whose WebSocket dropped can resume its id and colour within this time
constexpr qint64 RESUME_WINDOW_MS = 60000;
// Dropped messages are logged for the first few, then every Nth
constexpr int DROPPED_LOG_FIRST = 10;
constexpr int DROPPED_LOG_EVERY = 100;

constexpr int HTTP_OK = 200;
constexpr int HTTP_FOUND = 302;
constexpr int HTTP_BAD_REQUEST = 400;
constexpr int HTTP_FORBIDDEN = 403;
constexpr int HTTP_NOT_FOUND = 404;
constexpr int HTTP_METHOD_NOT_ALLOWED = 405;
constexpr int HTTP_PAYLOAD_TOO_LARGE = 413;
constexpr int HTTP_HEADERS_TOO_LARGE = 431;
constexpr int HTTP_UNAVAILABLE = 503;

const char* const RESOURCE_INDEX = ":/tableviewer/index.html";
const char* const RESOURCE_SCRIPT = ":/tableviewer/viewer.js";
const char* const RESOURCE_STYLE = ":/tableviewer/viewer.css";
const char* const TYPE_HTML = "text/html; charset=utf-8";
const char* const TYPE_SCRIPT = "text/javascript; charset=utf-8";
const char* const TYPE_STYLE = "text/css; charset=utf-8";
const char* const TYPE_TEXT = "text/plain; charset=utf-8";
const char* const REMOVED_REASON = "Removed by the DM";
const char* const FULL_MESSAGE = "This table is full. Ask the DM to remove a viewer, then reload the page.";

const char* const VIEWER_ID_PREFIX = "v";

qint64 steadyMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

QByteArray reasonPhrase(int status)
{
    switch(status)
    {
        case 200: return QByteArrayLiteral("OK");
        case 201: return QByteArrayLiteral("Created");
        case 204: return QByteArrayLiteral("No Content");
        case 302: return QByteArrayLiteral("Found");
        case 400: return QByteArrayLiteral("Bad Request");
        case 403: return QByteArrayLiteral("Forbidden");
        case 404: return QByteArrayLiteral("Not Found");
        case 405: return QByteArrayLiteral("Method Not Allowed");
        case 413: return QByteArrayLiteral("Payload Too Large");
        case 431: return QByteArrayLiteral("Request Header Fields Too Large");
        case 502: return QByteArrayLiteral("Bad Gateway");
        case 503: return QByteArrayLiteral("Service Unavailable");
        case 504: return QByteArrayLiteral("Gateway Timeout");
        default: return QByteArrayLiteral("Status");
    }
}

TableHttpResponse textResponse(int status, const QByteArray& text)
{
    TableHttpResponse response;
    response.status = status;
    response.headers.append(qMakePair(QByteArrayLiteral("Content-Type"), QByteArray(TYPE_TEXT)));
    response.body = text;
    return response;
}

// Parses "METHOD /path HTTP/1.1" and the header lines of a request head.
bool parseHead(const QByteArray& head, TableHttpRequest& request)
{
    const QList<QByteArray> lines = head.split('\n');
    if(lines.isEmpty())
        return false;

    const QList<QByteArray> requestLine = lines.first().trimmed().split(' ');
    if((requestLine.count() != 3) || (!requestLine.at(2).startsWith("HTTP/1.")))
        return false;

    request.method = requestLine.at(0);
    const QByteArray target = requestLine.at(1);
    if(!target.startsWith('/'))
        return false;
    const int query = target.indexOf('?');
    request.path = QString::fromUtf8(query >= 0 ? target.left(query) : target);

    for(int i = 1; i < lines.count(); ++i)
    {
        const QByteArray line = lines.at(i).trimmed();
        if(line.isEmpty())
            continue;
        const int colon = line.indexOf(':');
        if(colon <= 0)
            return false;
        request.headers.insert(line.left(colon).trimmed().toLower(), line.mid(colon + 1).trimmed());
    }
    return true;
}
}

TableServer::TableServer(QObject* parent) :
    QObject(parent),
    _tcpServer(new QTcpServer(this)),
    _webSocketServer(new QWebSocketServer(QString::fromLatin1(SERVER_NAME), QWebSocketServer::NonSecureMode, this)),
    _whepHandler(nullptr),
    _pathName(QString::fromLatin1(DEFAULT_PATH_NAME)),
    _viewers(),
    _departed(),
    _capabilities(),
    _players(),
    _joinable(false),
    _maxViewers(DEFAULT_MAX_VIEWERS),
    _helloTimeoutMs(DEFAULT_HELLO_TIMEOUT_MS),
    _joinIntervalMs(JOIN_MIN_INTERVAL_MS),
    _nextViewerNumber(1),
    _droppedCount(0)
{
    connect(_tcpServer, &QTcpServer::newConnection, this, &TableServer::handleNewTcpConnection);
    connect(_webSocketServer, &QWebSocketServer::newConnection, this, &TableServer::handleNewWebSocket);
}

TableServer::~TableServer()
{
    close();
}

bool TableServer::listen(const QHostAddress& address, quint16 port, QString* errorMessage)
{
    if(_tcpServer->isListening())
        close();

    if(!_tcpServer->listen(address, port))
    {
        if(errorMessage)
            *errorMessage = _tcpServer->errorString();
        qWarning() << "[TableServer] Cannot listen on" << address << port << _tcpServer->errorString();
        return false;
    }

    qInfo() << "[TableServer] Listening on" << address << _tcpServer->serverPort();
    return true;
}

void TableServer::close()
{
    const bool hadViewers = !_viewers.isEmpty();
    const QList<Viewer*> viewers = _viewers;
    _viewers.clear();
    for(Viewer* viewer : viewers)
    {
        _players.release(viewer->id);
        if(viewer->socket)
        {
            viewer->socket->disconnect(this);
            viewer->socket->close();
            viewer->socket->deleteLater();
        }
        delete viewer;
    }
    _departed.clear();

    if(_tcpServer->isListening())
    {
        _tcpServer->close();
        qInfo() << "[TableServer] Closed";
    }

    if(hadViewers)
        emit viewersChanged();
}

bool TableServer::isListening() const
{
    return _tcpServer->isListening();
}

quint16 TableServer::port() const
{
    return _tcpServer->serverPort();
}

void TableServer::setPathName(const QString& pathName)
{
    _pathName = pathName;
}

QString TableServer::pathName() const
{
    return _pathName;
}

void TableServer::setWhepHandler(ITableWhepHandler* handler)
{
    _whepHandler = handler;
}

void TableServer::setMaxViewers(int maxViewers)
{
    _maxViewers = maxViewers;
}

void TableServer::setHelloTimeoutMs(int timeoutMs)
{
    _helloTimeoutMs = timeoutMs;
}

void TableServer::setJoinIntervalMs(qint64 intervalMs)
{
    _joinIntervalMs = intervalMs;
}

QList<TableViewerInfo> TableServer::viewers() const
{
    QList<TableViewerInfo> result;
    for(const Viewer* viewer : _viewers)
    {
        if(!viewer->helloReceived)
            continue;
        TableViewerInfo info;
        info.id = viewer->id;
        info.colour = viewer->colour;
        info.address = viewer->address;
        info.userAgent = viewer->userAgent;
        info.joined = viewer->joined;
        info.hasVideo = !viewer->whepSession.isEmpty();
        info.pcId = _players.pcOf(viewer->id);
        if(!info.pcId.isNull())
        {
            info.name = _players.nameOf(viewer->id);
            info.pcName = _players.pc(info.pcId).name;
        }
        result.append(info);
    }
    return result;
}

TableCapabilities TableServer::capabilities() const
{
    return _capabilities;
}

bool TableServer::hasViewer(const QString& viewerId) const
{
    for(const Viewer* viewer : _viewers)
    {
        if((viewer->helloReceived) && (viewer->id == viewerId))
            return true;
    }
    return false;
}

QString TableServer::whepSessionOf(const QString& viewerId) const
{
    for(const Viewer* viewer : _viewers)
    {
        if(viewer->id == viewerId)
            return viewer->whepSession;
    }
    return QString();
}

void TableServer::setPcs(const QList<TablePcEntry>& pcs, bool joinable)
{
    const bool joinableChanged = (_joinable != joinable);
    _joinable = joinable;
    const QStringList released = _players.setPcs(joinable ? pcs : QList<TablePcEntry>());
    const QString releasedReason = QString::fromLatin1(joinable ? TableProtocol::REASON_UNKNOWN_PC : TableProtocol::REASON_NO_CAMPAIGN);

    for(Viewer* viewer : std::as_const(_viewers))
    {
        if(!viewer->helloReceived)
            continue;

        if(released.contains(viewer->id))
        {
            qInfo() << "[TableServer] Viewer" << viewer->id << "is no longer a player:" << releasedReason;
            viewer->colour = viewer->anonymousColour;
            sendIdentity(viewer, releasedReason);
        }
        else if(!_players.pcOf(viewer->id).isNull())
        {
            // The PC may have been renamed or moved in the list (its colour follows its position)
            viewer->colour = TableViewerPalette::colour(_players.colourIndex(_players.pcOf(viewer->id)));
            sendIdentity(viewer, QString());
        }
    }

    if(joinableChanged)
        qInfo() << "[TableServer] Joining as a player is" << (joinable ? "open" : "closed") << "-" << _players.count() << "PC(s)";

    broadcastPcs();
    emit viewersChanged();
}

QList<TablePcEntry> TableServer::pcs() const
{
    return _players.entries();
}

bool TableServer::isJoinable() const
{
    return _joinable;
}

void TableServer::forgetPlayer(const QString& viewerId)
{
    for(Viewer* viewer : std::as_const(_viewers))
    {
        if((!viewer->helloReceived) || (viewer->id != viewerId))
            continue;

        const QUuid pcId = _players.pcOf(viewer->id);
        if(pcId.isNull())
            return;

        qInfo() << "[TableServer] The DM forgot the player of viewer" << viewer->id;
        releasePlayer(viewer);
        sendIdentity(viewer, QString::fromLatin1(TableProtocol::REASON_FORGOTTEN));
        broadcastPcs();
        emit playerForgotten(pcId);
        emit viewersChanged();
        return;
    }
}

void TableServer::linkWhepSession(const QString& viewerId, const QString& sessionPath)
{
    for(Viewer* viewer : std::as_const(_viewers))
    {
        if((viewer->helloReceived) && (viewer->id == viewerId))
        {
            viewer->whepSession = sessionPath;
            emit viewersChanged();
            return;
        }
    }
}

void TableServer::unlinkWhepSession(const QString& sessionPath)
{
    for(Viewer* viewer : std::as_const(_viewers))
    {
        if(viewer->whepSession == sessionPath)
        {
            viewer->whepSession.clear();
            emit viewersChanged();
            return;
        }
    }
}

void TableServer::setCapabilities(const TableCapabilities& capabilities)
{
    if(_capabilities.ping == capabilities.ping)
        return;

    _capabilities = capabilities;
    const QString message = QString::fromUtf8(TableProtocol::buildCapabilities(_capabilities));
    for(const Viewer* viewer : std::as_const(_viewers))
    {
        if((viewer->helloReceived) && (viewer->socket))
            viewer->socket->sendTextMessage(message);
    }
}

void TableServer::removeViewer(const QString& viewerId)
{
    for(int i = 0; i < _viewers.count(); ++i)
    {
        Viewer* viewer = _viewers.at(i);
        if(viewer->id != viewerId)
            continue;

        qInfo() << "[TableServer] Removing viewer" << viewer->id << viewer->address;
        _viewers.removeAt(i);
        const bool wasPlayer = !_players.release(viewer->id).isNull();
        const QString session = viewer->whepSession;
        if(viewer->socket)
        {
            viewer->socket->disconnect(this);
            viewer->socket->sendTextMessage(QString::fromUtf8(TableProtocol::buildRemoved(QString::fromLatin1(REMOVED_REASON))));
            viewer->socket->close(QWebSocketProtocol::CloseCodeNormal, QString::fromLatin1(REMOVED_REASON));
            viewer->socket->deleteLater();
        }
        delete viewer;
        if(wasPlayer)
            broadcastPcs();
        emit viewerRemoved(viewerId, session);
        emit viewersChanged();
        return;
    }
}

void TableServer::broadcastReconnectVideo()
{
    const QString message = QString::fromUtf8(TableProtocol::buildReconnectVideo());
    int count = 0;
    for(const Viewer* viewer : std::as_const(_viewers))
    {
        if((viewer->helloReceived) && (viewer->socket))
        {
            viewer->socket->sendTextMessage(message);
            ++count;
        }
    }
    qInfo() << "[TableServer] Asked" << count << "viewer(s) to reconnect their video";
}

void TableServer::handleNewTcpConnection()
{
    while(QTcpSocket* socket = _tcpServer->nextPendingConnection())
    {
        // A request that never completes is dropped
        QTimer* timeout = new QTimer(socket);
        timeout->setObjectName(QStringLiteral("tableRequestTimeout"));
        timeout->setSingleShot(true);
        connect(timeout, &QTimer::timeout, socket, &QAbstractSocket::abort);
        timeout->start(REQUEST_TIMEOUT_MS);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { readHttp(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [socket]() { socket->deleteLater(); });
    }
}

void TableServer::readHttp(QTcpSocket* socket)
{
    // Peek, don't read: a WebSocket upgrade is handed over with the request still unread.
    const QByteArray available = socket->peek(socket->bytesAvailable());
    const int headEnd = available.indexOf("\r\n\r\n");
    if(headEnd < 0)
    {
        if(available.size() > MAX_REQUEST_HEAD_BYTES)
        {
            sendHttp(socket, textResponse(HTTP_HEADERS_TOO_LARGE, reasonPhrase(HTTP_HEADERS_TOO_LARGE)));
            socket->readAll();
        }
        return;
    }

    TableHttpRequest request;
    if((headEnd > MAX_REQUEST_HEAD_BYTES) || (!parseHead(available.left(headEnd), request)))
    {
        socket->readAll();
        sendHttp(socket, textResponse(HTTP_BAD_REQUEST, reasonPhrase(HTTP_BAD_REQUEST)));
        return;
    }

    const QString wsPath = QStringLiteral("/%1/ws").arg(_pathName);
    if((request.path == wsPath) && (request.headers.value("upgrade").toLower() == "websocket"))
    {
        socket->disconnect(this);
        if(!originAllowed(request))
        {
            qWarning() << "[TableServer] WebSocket refused: origin" << request.headers.value("origin") << "is not this server";
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            socket->readAll();
            sendHttp(socket, textResponse(HTTP_FORBIDDEN, reasonPhrase(HTTP_FORBIDDEN)));
            return;
        }
        if(_viewers.count() >= _maxViewers)
        {
            qWarning() << "[TableServer] Viewer refused: the table is full (" << _maxViewers << ")";
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            socket->readAll();
            sendHttp(socket, textResponse(HTTP_UNAVAILABLE, QByteArray(FULL_MESSAGE)));
            return;
        }
        delete socket->findChild<QTimer*>(QStringLiteral("tableRequestTimeout"));
        _webSocketServer->handleConnection(socket);
        return;
    }

    const int contentLength = request.headers.value("content-length", QByteArray("0")).toInt();
    if((contentLength < 0) || (contentLength > MAX_REQUEST_BODY_BYTES))
    {
        socket->readAll();
        sendHttp(socket, textResponse(HTTP_PAYLOAD_TOO_LARGE, reasonPhrase(HTTP_PAYLOAD_TOO_LARGE)));
        return;
    }

    const int bodyStart = headEnd + 4;
    if(available.size() < bodyStart + contentLength)
        return;     // wait for the rest of the body

    socket->read(bodyStart);
    request.body = socket->read(contentLength);
    socket->disconnect(this);   // one request per connection (Connection: close)
    connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    routeHttp(socket, request);
}

void TableServer::routeHttp(QTcpSocket* socket, const TableHttpRequest& request)
{
    const QString base = QStringLiteral("/") + _pathName;
    const bool get = (request.method == "GET");
    const bool head = (request.method == "HEAD");

    if((request.path == QStringLiteral("/")) && (get || head))
    {
        TableHttpResponse response = textResponse(HTTP_FOUND, QByteArray());
        response.headers.append(qMakePair(QByteArrayLiteral("Location"), base.toUtf8()));
        sendHttp(socket, response, head);
        return;
    }

    if((request.path == base) || (request.path == base + QStringLiteral("/")) || (request.path == base + QStringLiteral("/index.html")))
    {
        sendResource(socket, request, QString::fromLatin1(RESOURCE_INDEX), TYPE_HTML);
        return;
    }
    if(request.path == base + QStringLiteral("/viewer.js"))
    {
        sendResource(socket, request, QString::fromLatin1(RESOURCE_SCRIPT), TYPE_SCRIPT);
        return;
    }
    if(request.path == base + QStringLiteral("/viewer.css"))
    {
        sendResource(socket, request, QString::fromLatin1(RESOURCE_STYLE), TYPE_STYLE);
        return;
    }

    const QString whepBase = base + QStringLiteral("/whep");
    if((request.path == whepBase) || request.path.startsWith(whepBase + QStringLiteral("/")))
    {
        if(!_whepHandler)
        {
            sendHttp(socket, textResponse(HTTP_UNAVAILABLE, QByteArrayLiteral("The video is not ready yet.")));
            return;
        }
        QPointer<QTcpSocket> guard(socket);
        QPointer<TableServer> self(this);
        _whepHandler->handleWhep(request, [self, guard](const TableHttpResponse& response) {
            if((self) && (guard))
                self->sendHttp(guard, response);
        });
        return;
    }

    sendHttp(socket, textResponse(HTTP_NOT_FOUND, reasonPhrase(HTTP_NOT_FOUND)));
}

void TableServer::sendResource(QTcpSocket* socket, const TableHttpRequest& request, const QString& resource, const QByteArray& contentType)
{
    const bool head = (request.method == "HEAD");
    if((request.method != "GET") && (!head))
    {
        TableHttpResponse response = textResponse(HTTP_METHOD_NOT_ALLOWED, reasonPhrase(HTTP_METHOD_NOT_ALLOWED));
        response.headers.append(qMakePair(QByteArrayLiteral("Allow"), QByteArrayLiteral("GET, HEAD")));
        sendHttp(socket, response);
        return;
    }

    QFile file(resource);
    if(!file.open(QIODevice::ReadOnly))
    {
        qWarning() << "[TableServer] Missing viewer page resource" << resource;
        sendHttp(socket, textResponse(HTTP_NOT_FOUND, reasonPhrase(HTTP_NOT_FOUND)));
        return;
    }

    TableHttpResponse response;
    response.status = HTTP_OK;
    response.headers.append(qMakePair(QByteArrayLiteral("Content-Type"), contentType));
    response.body = file.readAll();
    sendHttp(socket, response, head);
}

void TableServer::sendHttp(QTcpSocket* socket, const TableHttpResponse& response, bool headOnly)
{
    if((!socket) || (socket->state() != QAbstractSocket::ConnectedState))
        return;

    QByteArray out = QByteArrayLiteral("HTTP/1.1 ") + QByteArray::number(response.status) + ' ' + reasonPhrase(response.status) + "\r\n";
    for(const QPair<QByteArray, QByteArray>& header : response.headers)
        out += header.first + ": " + header.second + "\r\n";
    out += QByteArrayLiteral("Content-Length: ") + QByteArray::number(response.body.size()) + "\r\n";
    out += QByteArrayLiteral("Cache-Control: no-store\r\n");
    out += QByteArrayLiteral("X-Content-Type-Options: nosniff\r\n");
    out += QByteArrayLiteral("Connection: close\r\n\r\n");
    if(!headOnly)
        out += response.body;

    socket->write(out);
    socket->disconnectFromHost();
}

bool TableServer::originAllowed(const TableHttpRequest& request) const
{
    // Browsers send Origin with WebSocket handshakes: only the page this server served may connect.
    const QByteArray origin = request.headers.value("origin");
    if(origin.isEmpty())
        return true;

    const QUrl originUrl(QString::fromUtf8(origin));
    QString originHost = originUrl.host();
    if(originUrl.port() > 0)
        originHost += QStringLiteral(":") + QString::number(originUrl.port());
    return originHost.compare(QString::fromUtf8(request.headers.value("host")), Qt::CaseInsensitive) == 0;
}

void TableServer::handleNewWebSocket()
{
    while(QWebSocket* socket = _webSocketServer->nextPendingConnection())
    {
        socket->setMaxAllowedIncomingMessageSize(TableProtocol::MAX_MESSAGE_BYTES);
        socket->setMaxAllowedIncomingFrameSize(TableProtocol::MAX_MESSAGE_BYTES);

        Viewer* viewer = new Viewer();
        viewer->socket = socket;
        // Listening on all addresses gives IPv4 viewers as "::ffff:a.b.c.d"; show them as plain IPv4
        bool isIpv4 = false;
        const quint32 ipv4 = socket->peerAddress().toIPv4Address(&isIpv4);
        viewer->address = isIpv4 ? QHostAddress(ipv4).toString() : socket->peerAddress().toString();
        viewer->userAgent = QString::fromUtf8(socket->request().rawHeader("User-Agent"));
        _viewers.append(viewer);

        connect(socket, &QWebSocket::textMessageReceived, this, [this, socket](const QString& text) {
            Viewer* sender = viewerForSocket(socket);
            if(sender)
                handleText(sender, text);
        });
        connect(socket, &QWebSocket::binaryMessageReceived, this, [this, socket](const QByteArray&) {
            Viewer* sender = viewerForSocket(socket);
            logDropped(sender ? sender->id : QString(), QStringLiteral("binary message"));
        });
        connect(socket, &QWebSocket::disconnected, this, [this, socket]() { handleViewerGone(socket); });

        // The page must say hello first
        QPointer<QWebSocket> guard(socket);
        QTimer::singleShot(_helloTimeoutMs, this, [this, guard]() {
            if(!guard)
                return;
            Viewer* waiting = viewerForSocket(guard);
            if((waiting) && (!waiting->helloReceived))
            {
                qInfo() << "[TableServer] No hello from" << waiting->address << "; closing";
                guard->close(QWebSocketProtocol::CloseCodePolicyViolated, QStringLiteral("hello expected"));
            }
        });
    }
}

void TableServer::handleText(Viewer* viewer, const QString& text)
{
    const TableMessage message = TableProtocol::parse(text.toUtf8());
    if(!message.valid)
    {
        logDropped(viewer->id, message.error);
        return;
    }

    if(message.type == TableMessageType_Hello)
    {
        if(viewer->helloReceived)
            return;

        purgeDeparted();
        bool resumed = false;
        if((!message.viewerToken.isEmpty()) && (_departed.contains(message.viewerToken)) && (!hasViewer(message.viewerToken)))
        {
            const DepartedViewer departed = _departed.take(message.viewerToken);
            viewer->id = message.viewerToken;
            viewer->anonymousColour = departed.colour;
            viewer->whepSession = departed.whepSession;
            resumed = true;
        }
        else
        {
            const int number = _nextViewerNumber++;
            viewer->id = QString::fromLatin1(VIEWER_ID_PREFIX) + QString::number(number);
            viewer->anonymousColour = TableViewerPalette::colour(number - 1);
        }
        viewer->colour = viewer->anonymousColour;   // a page rejoins as a player after welcome
        viewer->helloReceived = true;
        viewer->joined = QDateTime::currentDateTime();
        qInfo() << "[TableServer] Viewer" << viewer->id << (resumed ? "resumed from" : "joined from") << viewer->address << message.client;
        if(viewer->socket)
        {
            viewer->socket->sendTextMessage(QString::fromUtf8(TableProtocol::buildWelcome(viewer->id, viewer->colour, _capabilities, _joinable)));
            viewer->socket->sendTextMessage(QString::fromUtf8(TableProtocol::buildPcs(_players.entries(), _joinable)));
        }
        emit viewersChanged();
        return;
    }

    if(!viewer->helloReceived)
    {
        logDropped(viewer->address, QStringLiteral("message before hello"));
        return;
    }

    if(message.type == TableMessageType_Ping)
    {
        if(!_capabilities.ping)
            return;     // the page already shows that pings are off
        if(!viewer->limiter.tryTake(steadyMs()))
        {
            logDropped(viewer->id, QStringLiteral("ping rate limit"));
            return;
        }
        emit pingRequested(viewer->id, message.point, viewer->colour, _players.nameOf(viewer->id));
        return;
    }

    if(message.type == TableMessageType_Join)
    {
        handleJoin(viewer, message);
        return;
    }

    if(message.type == TableMessageType_Leave)
    {
        handleLeave(viewer);
        return;
    }

    // Unknown or DMHelper-to-page types: ignored (a newer page may send more)
    if(message.type == TableMessageType_Unknown)
        logDropped(viewer->id, QStringLiteral("unknown type ") + message.typeName);
}

void TableServer::handleJoin(Viewer* viewer, const TableMessage& message)
{
    const qint64 now = steadyMs();
    if((viewer->lastJoinMs >= 0) && (now - viewer->lastJoinMs < _joinIntervalMs))
    {
        logDropped(viewer->id, QStringLiteral("join rate limit"));
        return;
    }
    viewer->lastJoinMs = now;

    if(!_joinable)
    {
        sendIdentity(viewer, QString::fromLatin1(TableProtocol::REASON_NO_CAMPAIGN));
        return;
    }

    const TableJoinResult result = _players.claim(viewer->id, message.pcId, message.name);
    if(result != TableJoinResult_Ok)
    {
        // A player keeps its current PC when a change is refused
        const char* reason = (result == TableJoinResult_Taken) ? TableProtocol::REASON_TAKEN : TableProtocol::REASON_UNKNOWN_PC;
        qInfo() << "[TableServer] Join refused for viewer" << viewer->id << ":" << reason;
        sendIdentity(viewer, QString::fromLatin1(reason));
        return;
    }

    viewer->colour = TableViewerPalette::colour(_players.colourIndex(message.pcId));
    qInfo() << "[TableServer] Viewer" << viewer->id << "joined as a player, PC" << message.pcId.toString(QUuid::WithoutBraces);
    sendIdentity(viewer, QString());
    broadcastPcs();
    emit playerJoined(viewer->id, message.pcId, message.name);
    emit viewersChanged();
}

void TableServer::handleLeave(Viewer* viewer)
{
    const bool wasPlayer = releasePlayer(viewer);
    sendIdentity(viewer, QString::fromLatin1(TableProtocol::REASON_LEFT));
    if(wasPlayer)
    {
        qInfo() << "[TableServer] Viewer" << viewer->id << "left its PC";
        broadcastPcs();
        emit viewersChanged();
    }
}

bool TableServer::releasePlayer(Viewer* viewer)
{
    viewer->colour = viewer->anonymousColour;
    return !_players.release(viewer->id).isNull();
}

TableIdentity TableServer::identityOf(const Viewer* viewer, const QString& reason) const
{
    TableIdentity identity;
    identity.pcId = _players.pcOf(viewer->id);
    identity.state = identity.pcId.isNull() ? TableIdentityState_None : TableIdentityState_Joined;
    if(identity.state == TableIdentityState_Joined)
    {
        identity.name = _players.nameOf(viewer->id);
        identity.pcName = _players.pc(identity.pcId).name;
    }
    identity.colour = viewer->colour;
    identity.reason = reason;
    return identity;
}

void TableServer::sendIdentity(Viewer* viewer, const QString& reason)
{
    if(viewer->socket)
        viewer->socket->sendTextMessage(QString::fromUtf8(TableProtocol::buildIdentity(identityOf(viewer, reason))));
}

void TableServer::broadcastPcs()
{
    const QString message = QString::fromUtf8(TableProtocol::buildPcs(_players.entries(), _joinable));
    for(const Viewer* viewer : std::as_const(_viewers))
    {
        if((viewer->helloReceived) && (viewer->socket))
            viewer->socket->sendTextMessage(message);
    }
}

void TableServer::handleViewerGone(QWebSocket* socket)
{
    for(int i = 0; i < _viewers.count(); ++i)
    {
        Viewer* viewer = _viewers.at(i);
        if(viewer->socket != socket)
            continue;

        _viewers.removeAt(i);
        const bool wasPlayer = viewer->helloReceived && (!_players.release(viewer->id).isNull());
        if(viewer->helloReceived)
        {
            qInfo() << "[TableServer] Viewer" << viewer->id << "disconnected";
            DepartedViewer departed;
            departed.colour = viewer->anonymousColour;
            departed.whepSession = viewer->whepSession;
            departed.leftMs = steadyMs();
            _departed.insert(viewer->id, departed);
        }
        const bool listed = viewer->helloReceived;
        delete viewer;
        socket->deleteLater();
        if(wasPlayer)
            broadcastPcs();
        if(listed)
            emit viewersChanged();
        return;
    }
}

TableServer::Viewer* TableServer::viewerForSocket(QWebSocket* socket)
{
    for(Viewer* viewer : std::as_const(_viewers))
    {
        if(viewer->socket == socket)
            return viewer;
    }
    return nullptr;
}

void TableServer::purgeDeparted()
{
    const qint64 now = steadyMs();
    for(auto it = _departed.begin(); it != _departed.end();)
    {
        if(now - it.value().leftMs > RESUME_WINDOW_MS)
            it = _departed.erase(it);
        else
            ++it;
    }
}

void TableServer::logDropped(const QString& viewerId, const QString& why)
{
    ++_droppedCount;
    if((_droppedCount <= DROPPED_LOG_FIRST) || ((_droppedCount % DROPPED_LOG_EVERY) == 0))
        qInfo() << "[TableServer] Dropped a message from" << viewerId << ":" << why << "(" << _droppedCount << "dropped so far)";
}
