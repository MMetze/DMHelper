// Smoke checks for viewer interaction (dev/specs/viewer-interaction.md): the table
// protocol, the table server, the WHEP proxy, the remote input mapping and pings.

#include "smoketestrunner.h"
#include "tableprotocol.h"
#include "tableserver.h"
#include "whepproxy.h"
#include "mediamtxapiclient.h"
#include "playerwindowframesource.h"
#include "publishglframe.h"
#include "pinggraphicsitem.h"
#include "publishglrenderer.h"
#include <QGraphicsScene>
#include <QPointer>
#include <QElapsedTimer>
#include <QTcpServer>
#include <QEventLoop>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QTcpSocket>
#include <QTimer>
#include <QWebSocket>
#include <functional>

namespace
{
constexpr int NET_WAIT_MS = 3000;
constexpr int NET_POLL_MS = 10;
constexpr int TEST_HELLO_TIMEOUT_MS = 200;
constexpr int TEST_OVERSIZE_HEAD_BYTES = 9 * 1024;
constexpr int HTTP_STATUS_OK = 200;
constexpr int HTTP_STATUS_FOUND = 302;
constexpr int HTTP_STATUS_NOT_FOUND = 404;
constexpr int HTTP_STATUS_UNAVAILABLE = 503;
constexpr int HTTP_STATUS_CREATED = 201;
constexpr int HTTP_STATUS_CLIENT_ERROR = 400;
constexpr int HTTP_STATUS_SERVER_ERROR = 500;
constexpr int TEST_FINGERPRINT_BYTES = 32;
constexpr int WHEP_WAIT_MS = 8000;

// Runs the event loop until done() is true or the time is up.
bool waitUntil(std::function<bool()> done, int timeoutMs = NET_WAIT_MS)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while(!done())
    {
        if(elapsed.elapsed() > timeoutMs)
            return false;
        QEventLoop loop;
        QTimer::singleShot(NET_POLL_MS, &loop, &QEventLoop::quit);
        loop.exec();
    }
    return true;
}

struct HttpResult
{
    int status = 0;
    QByteArray body;
    QByteArray contentType;
    QByteArray location;
};

HttpResult httpRequest(QNetworkAccessManager& manager, const QByteArray& method, const QString& url, const QByteArray& body = QByteArray())
{
    QNetworkRequest request{QUrl(url)};
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    if(!body.isEmpty())
        request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/sdp"));
    QNetworkReply* reply = manager.sendCustomRequest(request, method, body);
    waitUntil([reply]() { return reply->isFinished(); });
    HttpResult result;
    result.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    result.body = reply->readAll();
    result.contentType = reply->rawHeader("Content-Type");
    result.location = reply->rawHeader("Location");
    reply->deleteLater();
    return result;
}

// A WebSocket test client that records what it receives.
struct TestViewer
{
    QWebSocket socket;
    QList<TableMessage> received;
    bool connected = false;
    bool disconnected = false;

    explicit TestViewer(const QString& origin = QString()) : socket(origin)
    {
        QObject::connect(&socket, &QWebSocket::connected, [this]() { connected = true; });
        QObject::connect(&socket, &QWebSocket::disconnected, [this]() { disconnected = true; });
        QObject::connect(&socket, &QWebSocket::textMessageReceived, [this](const QString& text) { received.append(TableProtocol::parse(text.toUtf8())); });
    }

    bool open(quint16 port)
    {
        socket.open(QUrl(QStringLiteral("ws://127.0.0.1:%1/table/ws").arg(port)));
        return waitUntil([this]() { return connected || disconnected; }) && connected;
    }

    bool waitForType(TableMessageType type, TableMessage* result = nullptr)
    {
        const bool found = waitUntil([this, type]() {
            for(const TableMessage& message : std::as_const(received))
                if(message.type == type)
                    return true;
            return false;
        });
        if(found && result)
        {
            for(const TableMessage& message : std::as_const(received))
                if(message.type == type)
                    *result = message;
        }
        return found;
    }
};

// A stand-in for MediaMTX's WHEP endpoint: records requests, answers as told.
class StubWhepUpstream : public QObject
{
public:
    struct Recorded { QByteArray method; QByteArray path; QByteArray viewerHeader; QByteArray body; };
    QList<Recorded> requests;
    int status = 201;
    QByteArray location;

    StubWhepUpstream()
    {
        connect(&_server, &QTcpServer::newConnection, this, [this]() {
            while(QTcpSocket* socket = _server.nextPendingConnection())
            {
                connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { read(socket); });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
        _server.listen(QHostAddress::LocalHost, 0);
    }
    quint16 port() const { return _server.serverPort(); }

private:
    void read(QTcpSocket* socket)
    {
        const QByteArray data = socket->peek(socket->bytesAvailable());
        const int headEnd = data.indexOf("\r\n\r\n");
        if(headEnd < 0)
            return;
        int contentLength = 0;
        const QList<QByteArray> lines = data.left(headEnd).split('\n');
        Recorded recorded;
        const QList<QByteArray> requestLine = lines.first().trimmed().split(' ');
        recorded.method = requestLine.value(0);
        recorded.path = requestLine.value(1);
        for(const QByteArray& line : lines)
        {
            const QByteArray lower = line.trimmed().toLower();
            if(lower.startsWith("content-length:"))
                contentLength = lower.mid(lower.indexOf(':') + 1).trimmed().toInt();
            if(lower.startsWith("x-dmh-viewer:"))
                recorded.viewerHeader = line.trimmed().mid(line.indexOf(':') + 1).trimmed();
        }
        if(data.size() < headEnd + 4 + contentLength)
            return;
        socket->readAll();
        recorded.body = data.mid(headEnd + 4, contentLength);
        requests.append(recorded);

        QByteArray response = QByteArrayLiteral("HTTP/1.1 ") + QByteArray::number(status) + " Stub\r\n";
        response += "Content-Type: application/sdp\r\nETag: \"stub\"\r\n";
        if(!location.isEmpty())
            response += "Location: " + location + "\r\n";
        response += "Content-Length: 5\r\nConnection: close\r\n\r\nv=0\r\n";
        socket->write(response);
        socket->disconnectFromHost();
    }

    QTcpServer _server;
};

// A recv-only H.264 offer as a browser sends it, enough for MediaMTX to create a reader
// session and answer (ICE/DTLS never complete in the check, which is fine).
QByteArray testWhepOffer()
{
    QStringList fingerprint;
    for(int i = 0; i < TEST_FINGERPRINT_BYTES; ++i)
        fingerprint.append(QStringLiteral("%1").arg(i, 2, 16, QLatin1Char('0')).toUpper());
    const QStringList lines = {
        QStringLiteral("v=0"),
        QStringLiteral("o=- 4611731400430051336 2 IN IP4 127.0.0.1"),
        QStringLiteral("s=-"),
        QStringLiteral("t=0 0"),
        QStringLiteral("a=group:BUNDLE 0"),
        QStringLiteral("a=msid-semantic: WMS"),
        QStringLiteral("m=video 9 UDP/TLS/RTP/SAVPF 96"),
        QStringLiteral("c=IN IP4 0.0.0.0"),
        QStringLiteral("a=rtcp:9 IN IP4 0.0.0.0"),
        QStringLiteral("a=ice-ufrag:dmhs"),
        QStringLiteral("a=ice-pwd:dmhelpersmoketestpassword"),
        QStringLiteral("a=ice-options:trickle"),
        QStringLiteral("a=fingerprint:sha-256 ") + fingerprint.join(QLatin1Char(':')),
        QStringLiteral("a=setup:actpass"),
        QStringLiteral("a=mid:0"),
        QStringLiteral("a=recvonly"),
        QStringLiteral("a=rtcp-mux"),
        QStringLiteral("a=rtpmap:96 H264/90000"),
        QStringLiteral("a=rtcp-fb:96 nack"),
        QStringLiteral("a=rtcp-fb:96 nack pli"),
        QStringLiteral("a=fmtp:96 level-asymmetry-allowed=1;packetization-mode=1;profile-level-id=42e01f"),
        QString()
    };
    return lines.join(QStringLiteral("\r\n")).toUtf8();
}

HttpResult whepRequest(QNetworkAccessManager& manager, const QByteArray& method, const QUrl& url, const QString& viewerId, const QByteArray& body = QByteArray())
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    if(!body.isEmpty())
        request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/sdp"));
    if(!viewerId.isEmpty())
        request.setRawHeader(QByteArray(TableServer::VIEWER_HEADER), viewerId.toUtf8());
    QNetworkReply* reply = manager.sendCustomRequest(request, method, body);
    waitUntil([reply]() { return reply->isFinished(); }, WHEP_WAIT_MS);
    HttpResult result;
    result.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    result.body = reply->readAll();
    result.contentType = reply->rawHeader("Content-Type");
    result.location = reply->rawHeader("Location");
    reply->deleteLater();
    return result;
}

// Opens a viewer on server and returns its id ("" on failure).
QString joinTestViewer(TestViewer& viewer, quint16 port)
{
    if(!viewer.open(port))
        return QString();
    viewer.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildHello(QStringLiteral("smoke"))));
    TableMessage welcome;
    return viewer.waitForType(TableMessageType_Welcome, &welcome) ? welcome.viewerId : QString();
}
constexpr int TEST_RATE_PER_SECOND = 2;
constexpr int TEST_BURST = 2;
constexpr qint64 TEST_START_MS = 100000;
constexpr qint64 TEST_SAME_SECOND_MS = 300;
constexpr qint64 TEST_REFILL_MS = 600;
constexpr double TEST_X = 0.25;
constexpr double TEST_Y = 0.75;

// Remote input mapping: a 1080p stream of a 4:3 window (pillarbox: 240-pixel bars left and
// right) and of a 64:27 ultrawide window (letterbox: 135-pixel bars top and bottom)
const QSize MAP_STREAM_SIZE(1920, 1080);
const QSize MAP_WINDOW_4_3(1600, 1200);
const QSize MAP_WINDOW_ULTRAWIDE(2560, 1080);
constexpr qreal MAP_PILLAR_EDGE = 240.0 / 1920.0;
constexpr qreal MAP_LETTER_EDGE = 135.0 / 1080.0;
constexpr qreal MAP_IN_BAR = 0.05;
constexpr qreal MAP_DPR_ONE_AND_HALF = 1.5;
constexpr qreal MAP_DPR_TWO = 2.0;
constexpr qreal MAP_TOLERANCE = 0.01;
const QRect MAP_SCISSOR(100, 50, 800, 600);

bool nearPoint(const QPointF& a, const QPointF& b)
{
    return (qAbs(a.x() - b.x()) < MAP_TOLERANCE) && (qAbs(a.y() - b.y()) < MAP_TOLERANCE);
}

QString pointText(const QPointF& p)
{
    return QStringLiteral("(%1, %2)").arg(p.x()).arg(p.y());
}

// The renderer's ping list and repaint timer, without GL (nothing is painted)
class TestPingRenderer : public PublishGLRenderer
{
public:
    virtual void initializeGL() override {}
    virtual void resizeGL(int w, int h) override { Q_UNUSED(w); Q_UNUSED(h); }
    virtual void paintGL() override {}
    virtual void updateProjectionMatrix() override {}

    int pingCount() const { return _pings.count(); }
    int pingCount(const QColor& colour) const
    {
        int result = 0;
        for(const PingEntry& ping : _pings)
        {
            if(ping.colour == colour)
                ++result;
        }
        return result;
    }
    bool timerActive() const { return _pingTimer->isActive(); }
};
constexpr int PING_EXPIRY_GRACE_MS = 1000;
}

void SmokeTestRunner::checkRemoteInputMapping()
{
    const QPointF centre(0.5, 0.5);
    const qreal one = 1.0;

    // Pillarbox: the picture spans x 0.125-0.875 of the stream
    QPointF mid, topLeft, bottomRight, inBar;
    const bool midOk = PlayerWindowFrameSource::mapStreamToWindow(centre, MAP_STREAM_SIZE, MAP_WINDOW_4_3, one, mid);
    const bool tlOk = PlayerWindowFrameSource::mapStreamToWindow(QPointF(MAP_PILLAR_EDGE, 0.0), MAP_STREAM_SIZE, MAP_WINDOW_4_3, one, topLeft);
    const bool brOk = PlayerWindowFrameSource::mapStreamToWindow(QPointF(one - MAP_PILLAR_EDGE, one), MAP_STREAM_SIZE, MAP_WINDOW_4_3, one, bottomRight);
    const bool barOk = PlayerWindowFrameSource::mapStreamToWindow(QPointF(MAP_IN_BAR, 0.5), MAP_STREAM_SIZE, MAP_WINDOW_4_3, one, inBar);
    addResult(QStringLiteral("remote_input_mapping_pillarbox"),
              midOk && nearPoint(mid, QPointF(800.0, 600.0)) &&
              tlOk && nearPoint(topLeft, QPointF(0.0, 0.0)) &&
              brOk && nearPoint(bottomRight, QPointF(1600.0, 1200.0)) && !barOk,
              QStringLiteral("centre %1, top-left %2, bottom-right %3, bar accepted %4")
                  .arg(pointText(mid), pointText(topLeft), pointText(bottomRight)).arg(barOk));

    // Letterbox: the picture spans y 0.125-0.875 of the stream
    QPointF lMid, lTop, lBar;
    const bool lMidOk = PlayerWindowFrameSource::mapStreamToWindow(centre, MAP_STREAM_SIZE, MAP_WINDOW_ULTRAWIDE, one, lMid);
    const bool lTopOk = PlayerWindowFrameSource::mapStreamToWindow(QPointF(0.0, MAP_LETTER_EDGE), MAP_STREAM_SIZE, MAP_WINDOW_ULTRAWIDE, one, lTop);
    const bool lBarOk = PlayerWindowFrameSource::mapStreamToWindow(QPointF(0.5, MAP_IN_BAR), MAP_STREAM_SIZE, MAP_WINDOW_ULTRAWIDE, one, lBar);
    addResult(QStringLiteral("remote_input_mapping_letterbox"),
              lMidOk && nearPoint(lMid, QPointF(1280.0, 540.0)) && lTopOk && nearPoint(lTop, QPointF(0.0, 0.0)) && !lBarOk,
              QStringLiteral("centre %1, top-left %2, bar accepted %3").arg(pointText(lMid), pointText(lTop)).arg(lBarOk));

    // Scaled displays: the same logical window at 150% and 200% maps to the same logical point
    QPointF dpr15, dpr2;
    const QSize device15(qRound(MAP_WINDOW_4_3.width() * MAP_DPR_ONE_AND_HALF), qRound(MAP_WINDOW_4_3.height() * MAP_DPR_ONE_AND_HALF));
    const QSize device2(qRound(MAP_WINDOW_4_3.width() * MAP_DPR_TWO), qRound(MAP_WINDOW_4_3.height() * MAP_DPR_TWO));
    const QPointF quarter(MAP_PILLAR_EDGE + (one - 2.0 * MAP_PILLAR_EDGE) / 4.0, 0.25);
    const bool dpr15Ok = PlayerWindowFrameSource::mapStreamToWindow(quarter, MAP_STREAM_SIZE, device15, MAP_DPR_ONE_AND_HALF, dpr15);
    const bool dpr2Ok = PlayerWindowFrameSource::mapStreamToWindow(quarter, MAP_STREAM_SIZE, device2, MAP_DPR_TWO, dpr2);
    addResult(QStringLiteral("remote_input_mapping_dpr"),
              dpr15Ok && nearPoint(dpr15, QPointF(400.0, 300.0)) && dpr2Ok && nearPoint(dpr2, QPointF(400.0, 300.0)),
              QStringLiteral("150% %1, 200% %2").arg(pointText(dpr15), pointText(dpr2)));

    // Nothing to map onto
    QPointF unused;
    const bool emptyStream = PlayerWindowFrameSource::mapStreamToWindow(centre, QSize(), MAP_WINDOW_4_3, one, unused);
    const bool emptyWindow = PlayerWindowFrameSource::mapStreamToWindow(centre, MAP_STREAM_SIZE, QSize(), one, unused);
    addResult(QStringLiteral("remote_input_mapping_empty"), !emptyStream && !emptyWindow,
              QStringLiteral("empty stream accepted %1, empty window accepted %2").arg(emptyStream).arg(emptyWindow));

    // Window position -> 0-1 publish position inside the renderer's scissor rect
    QPointF publishCentre, publishCorner, publishOutside;
    const bool pcOk = PublishGLFrame::convertWindowPosition(QPointF(500.0, 350.0), MAP_SCISSOR, publishCentre);
    const bool pkOk = PublishGLFrame::convertWindowPosition(QPointF(MAP_SCISSOR.topLeft()), MAP_SCISSOR, publishCorner);
    const bool poOk = PublishGLFrame::convertWindowPosition(QPointF(50.0, 50.0), MAP_SCISSOR, publishOutside);
    addResult(QStringLiteral("remote_input_mapping_publish_position"),
              pcOk && nearPoint(publishCentre, centre) && pkOk && nearPoint(publishCorner, QPointF(0.0, 0.0)) && !poOk,
              QStringLiteral("centre %1, corner %2, outside accepted %3").arg(pointText(publishCentre), pointText(publishCorner)).arg(poOk));
}

void SmokeTestRunner::checkPingItem()
{
    // The shared look: rings grow and fade, the dot holds then fades out at the end
    qreal startDiameter = 0.0, startOpacity = 0.0, endDiameter = 0.0, endOpacity = 0.0;
    PingGraphicsItem::ringAt(0.0, startDiameter, startOpacity);
    PingGraphicsItem::ringAt(1.0, endDiameter, endOpacity);
    const bool lookOk = (startOpacity > endOpacity) && (startDiameter < endDiameter) &&
                        qFuzzyCompare(endDiameter, PingGraphicsItem::RING_MAX_DIAMETER) && qFuzzyIsNull(endOpacity) &&
                        qFuzzyCompare(PingGraphicsItem::dotOpacityAt(0.5), 1.0) && qFuzzyIsNull(PingGraphicsItem::dotOpacityAt(1.0));

    // Ring texture: clear in the middle, the colour on the ring
    const int size = 64;
    const QImage ring = PingGraphicsItem::ringImage(Qt::red, size);
    const QColor middle = ring.pixelColor(size / 2, size / 2);
    bool ringColoured = false;
    for(int x = 0; x < size / 2; ++x)
    {
        const QColor c = ring.pixelColor(x, size / 2);
        if((c.alpha() > 0) && (c.red() > c.green()) && (c.red() > c.blue()))
            ringColoured = true;
    }

    // The item: never selectable or clickable, a fixed screen size, gone from the scene when finished
    QGraphicsScene scene;
    QPointer<PingGraphicsItem> item = new PingGraphicsItem(QPointF(10.0, 20.0), Qt::red);
    scene.addItem(item);
    const bool flagsOk = (item->flags() & QGraphicsItem::ItemIgnoresTransformations) &&
                         !(item->flags() & QGraphicsItem::ItemIsSelectable) &&
                         (item->acceptedMouseButtons() == Qt::NoButton) &&
                         (item->type() == PingGraphicsItem::Type);
    item->finish();
    const bool removed = !scene.items().contains(item.data());
    const bool deleted = waitUntil([&item]() { return item.isNull(); });

    addResult(QStringLiteral("ping_item"), lookOk && (middle.alpha() == 0) && ringColoured && flagsOk && removed && deleted,
              QStringLiteral("look %1, middle alpha %2, ring coloured %3, flags %4, removed %5, deleted %6")
                  .arg(lookOk).arg(middle.alpha()).arg(ringColoured).arg(flagsOk).arg(removed).arg(deleted));

    // The renderer: at most MAX_PER_COLOUR per viewer colour; the repaint timer runs only while pings show
    TestPingRenderer renderer;
    const bool idleBefore = !renderer.timerActive();
    for(int i = 0; i <= PingGraphicsItem::MAX_PER_COLOUR; ++i)
        renderer.addPing(QPointF(i, i), Qt::red);
    renderer.addPing(QPointF(), Qt::blue);
    const int redCount = renderer.pingCount(Qt::red);
    const int blueCount = renderer.pingCount(Qt::blue);
    const bool activeWhileShowing = renderer.timerActive();
    const bool expired = waitUntil([&renderer]() { return (renderer.pingCount() == 0) && (!renderer.timerActive()); },
                                   PingGraphicsItem::LIFETIME_MS + PING_EXPIRY_GRACE_MS);
    addResult(QStringLiteral("ping_renderer_list"),
              idleBefore && (redCount == PingGraphicsItem::MAX_PER_COLOUR) && (blueCount == 1) && activeWhileShowing && expired,
              QStringLiteral("idle before %1, red %2, blue %3, timer while showing %4, expired and timer stopped %5")
                  .arg(idleBefore).arg(redCount).arg(blueCount).arg(activeWhileShowing).arg(expired));
}

void SmokeTestRunner::checkTableProtocol()
{
    // Valid messages
    const TableMessage hello = TableProtocol::parse(QByteArrayLiteral("{\"v\":1,\"type\":\"hello\",\"client\":\"page-1\"}"));
    addResult(QStringLiteral("table_protocol_hello"),
              hello.valid && (hello.type == TableMessageType_Hello) && (hello.client == QStringLiteral("page-1")), hello.error);

    const TableMessage ping = TableProtocol::parse(TableProtocol::buildPing(QPointF(TEST_X, TEST_Y)));
    addResult(QStringLiteral("table_protocol_ping"),
              ping.valid && (ping.type == TableMessageType_Ping) && qFuzzyCompare(ping.point.x(), TEST_X) && qFuzzyCompare(ping.point.y(), TEST_Y),
              ping.error);

    // Round trips of what DMHelper sends
    TableCapabilities capabilities;
    capabilities.ping = true;
    const TableMessage welcome = TableProtocol::parse(TableProtocol::buildWelcome(QStringLiteral("v3"), TableViewerPalette::colour(1), capabilities));
    const TableMessage removed = TableProtocol::parse(TableProtocol::buildRemoved(QStringLiteral("Removed by the DM")));
    const TableMessage reconnect = TableProtocol::parse(TableProtocol::buildReconnectVideo());
    const TableMessage caps = TableProtocol::parse(TableProtocol::buildCapabilities(TableCapabilities()));
    addResult(QStringLiteral("table_protocol_build"),
              welcome.valid && (welcome.type == TableMessageType_Welcome) && (welcome.viewerId == QStringLiteral("v3")) &&
              (welcome.colour == TableViewerPalette::colour(1)) && welcome.capabilities.ping &&
              removed.valid && (removed.type == TableMessageType_Removed) && (removed.reason == QStringLiteral("Removed by the DM")) &&
              reconnect.valid && (reconnect.type == TableMessageType_ReconnectVideo) &&
              caps.valid && (caps.type == TableMessageType_Capabilities) && !caps.capabilities.ping);

    // Bad input is dropped
    struct BadCase { const char* name; QByteArray data; };
    const BadCase badCases[] = {
        { "x out of range", QByteArrayLiteral("{\"v\":1,\"type\":\"ping\",\"x\":1.5,\"y\":0.5}") },
        { "negative y", QByteArrayLiteral("{\"v\":1,\"type\":\"ping\",\"x\":0.5,\"y\":-0.1}") },
        { "NaN as text", QByteArrayLiteral("{\"v\":1,\"type\":\"ping\",\"x\":\"NaN\",\"y\":0.5}") },
        { "missing y", QByteArrayLiteral("{\"v\":1,\"type\":\"ping\",\"x\":0.5}") },
        { "wrong version", QByteArrayLiteral("{\"v\":2,\"type\":\"ping\",\"x\":0.5,\"y\":0.5}") },
        { "no version", QByteArrayLiteral("{\"type\":\"hello\"}") },
        { "no type", QByteArrayLiteral("{\"v\":1}") },
        { "array root", QByteArrayLiteral("[1,2,3]") },
        { "not JSON", QByteArrayLiteral("ping 0.5 0.5") },
        { "too large", QByteArray("{\"v\":1,\"type\":\"hello\",\"client\":\"") + QByteArray(TableProtocol::MAX_MESSAGE_BYTES, 'a') + QByteArray("\"}") },
        { "client not text", QByteArrayLiteral("{\"v\":1,\"type\":\"hello\",\"client\":42}") }
    };
    QStringList accepted;
    for(const BadCase& badCase : badCases)
    {
        if(TableProtocol::parse(badCase.data).valid)
            accepted.append(QString::fromLatin1(badCase.name));
    }
    addResult(QStringLiteral("table_protocol_rejects"), accepted.isEmpty(), QStringLiteral("accepted: ") + accepted.join(QStringLiteral(", ")));

    // An unknown type is not an error (newer pages, older DMHelper)
    const TableMessage unknown = TableProtocol::parse(QByteArrayLiteral("{\"v\":1,\"type\":\"moveToken\",\"tokenId\":\"a\"}"));
    addResult(QStringLiteral("table_protocol_unknown_type"),
              unknown.valid && (unknown.type == TableMessageType_Unknown) && (unknown.typeName == QStringLiteral("moveToken")));

    // Rate limiter: 2 at once, the third in the same second refused, refilled after
    TableRateLimiter limiter(TEST_RATE_PER_SECOND, TEST_BURST);
    const bool first = limiter.tryTake(TEST_START_MS);
    const bool second = limiter.tryTake(TEST_START_MS);
    const bool third = limiter.tryTake(TEST_START_MS + TEST_SAME_SECOND_MS);
    const bool refilled = limiter.tryTake(TEST_START_MS + TEST_SAME_SECOND_MS + TEST_REFILL_MS);
    addResult(QStringLiteral("table_rate_limit"), first && second && !third && refilled,
              QStringLiteral("first=%1 second=%2 third=%3 refilled=%4").arg(first).arg(second).arg(third).arg(refilled));

    // Palette: distinct colours, reused after the last
    bool distinct = true;
    for(int i = 0; i < TableViewerPalette::count(); ++i)
        for(int j = i + 1; j < TableViewerPalette::count(); ++j)
            distinct = distinct && (TableViewerPalette::colour(i) != TableViewerPalette::colour(j));
    addResult(QStringLiteral("table_palette"),
              distinct && (TableViewerPalette::colour(TableViewerPalette::count()) == TableViewerPalette::colour(0)));
}

void SmokeTestRunner::checkTableServer()
{
    TableServer server;
    QString listenError;
    if(!server.listen(QHostAddress::LocalHost, 0, &listenError))
    {
        addResult(QStringLiteral("table_server_listen"), false, listenError);
        return;
    }
    const quint16 port = server.port();
    const QString base = QStringLiteral("http://127.0.0.1:%1").arg(port);

    // HTTP: the page from qrc, a redirect from /, 404 elsewhere, 503 for WHEP without a handler
    {
        QNetworkAccessManager manager;
        QFile indexFile(QStringLiteral(":/tableviewer/index.html"));
        const QByteArray indexBytes = indexFile.open(QIODevice::ReadOnly) ? indexFile.readAll() : QByteArray();

        const HttpResult page = httpRequest(manager, "GET", base + QStringLiteral("/table"));
        const HttpResult root = httpRequest(manager, "GET", base + QStringLiteral("/"));
        const HttpResult missing = httpRequest(manager, "GET", base + QStringLiteral("/nothing"));
        const HttpResult outside = httpRequest(manager, "GET", base + QStringLiteral("/table/../secret"));
        const HttpResult whep = httpRequest(manager, "POST", base + QStringLiteral("/table/whep"), QByteArrayLiteral("v=0"));

        const bool pageOk = (page.status == HTTP_STATUS_OK) && (!indexBytes.isEmpty()) && (page.body == indexBytes) &&
                            page.contentType.startsWith("text/html");
        // The script and stylesheet the page loads
        QStringList assetProblems;
        const char* const assets[][2] = { { "viewer.js", "text/javascript" }, { "viewer.css", "text/css" } };
        for(const auto& asset : assets)
        {
            QFile assetFile(QStringLiteral(":/tableviewer/") + QString::fromLatin1(asset[0]));
            const QByteArray assetBytes = assetFile.open(QIODevice::ReadOnly) ? assetFile.readAll() : QByteArray();
            const HttpResult served = httpRequest(manager, "GET", base + QStringLiteral("/table/") + QString::fromLatin1(asset[0]));
            if((assetBytes.isEmpty()) || (served.status != HTTP_STATUS_OK) || (served.body != assetBytes) || (!served.contentType.startsWith(asset[1])))
                assetProblems.append(QStringLiteral("%1 (%2, %3 bytes)").arg(QString::fromLatin1(asset[0])).arg(served.status).arg(served.body.size()));
        }
        // The page links only to the table server's own files
        const bool selfContained = !indexBytes.contains("http://") && !indexBytes.contains("https://") && indexBytes.contains("/table/viewer.js");
        if(!selfContained)
            assetProblems.append(QStringLiteral("index.html links outside the table server"));

        addResult(QStringLiteral("table_server_assets"), assetProblems.isEmpty(), assetProblems.join(QStringLiteral("; ")));

        addResult(QStringLiteral("table_server_http"),
                  pageOk && (root.status == HTTP_STATUS_FOUND) && (root.location == "/table") &&
                  (missing.status == HTTP_STATUS_NOT_FOUND) && (outside.status == HTTP_STATUS_NOT_FOUND) &&
                  (whep.status == HTTP_STATUS_UNAVAILABLE),
                  QStringLiteral("page=%1 (%2 bytes, %3) root=%4 %5 missing=%6 outside=%7 whep=%8")
                      .arg(page.status).arg(page.body.size()).arg(QString::fromLatin1(page.contentType))
                      .arg(root.status).arg(QString::fromLatin1(root.location)).arg(missing.status).arg(outside.status).arg(whep.status));
    }

    // A request head that never ends is refused
    {
        QTcpSocket raw;
        raw.connectToHost(QHostAddress::LocalHost, port);
        const bool rawConnected = waitUntil([&raw]() { return raw.state() == QAbstractSocket::ConnectedState; });
        QByteArray response;
        if(rawConnected)
        {
            raw.write(QByteArrayLiteral("GET /table HTTP/1.1\r\nX-Filler: ") + QByteArray(TEST_OVERSIZE_HEAD_BYTES, 'a'));
            waitUntil([&raw, &response]() { response += raw.readAll(); return raw.state() != QAbstractSocket::ConnectedState; });
            response += raw.readAll();
        }
        addResult(QStringLiteral("table_server_http_head_limit"), response.startsWith("HTTP/1.1 431"), QString::fromLatin1(response.left(40)));
    }

    // WebSocket viewers
    TableCapabilities capabilities;
    capabilities.ping = true;
    server.setCapabilities(capabilities);
    server.setHelloTimeoutMs(TEST_HELLO_TIMEOUT_MS);

    QList<QPointF> pings;
    QObject::connect(&server, &TableServer::pingRequested, [&pings](const QString&, const QPointF& point, const QColor&) { pings.append(point); });
    QStringList removedIds;
    QObject::connect(&server, &TableServer::viewerRemoved, [&removedIds](const QString& id, const QString&) { removedIds.append(id); });

    TestViewer first;
    const bool firstOpen = first.open(port);
    first.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildHello(QStringLiteral("smoke"))));
    TableMessage welcome;
    const bool welcomed = first.waitForType(TableMessageType_Welcome, &welcome);
    const bool welcomeOk = welcomed && (welcome.viewerId == QStringLiteral("v1")) && (welcome.colour == TableViewerPalette::colour(0)) &&
                           welcome.capabilities.ping && (server.viewers().count() == 1);

    // Two pings pass, the third within the same second is rate limited, an invalid one is dropped
    first.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildPing(QPointF(TEST_X, TEST_Y))));
    first.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildPing(QPointF(TEST_Y, TEST_X))));
    first.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildPing(QPointF(TEST_X, TEST_X))));
    first.socket.sendTextMessage(QStringLiteral("{\"v\":1,\"type\":\"ping\",\"x\":2,\"y\":0.5}"));
    waitUntil([&pings]() { return pings.count() >= 2; });
    waitUntil([]() { return false; }, TEST_HELLO_TIMEOUT_MS);     // let any extra ping arrive
    const bool pingsOk = (pings.count() == 2) && qFuzzyCompare(pings.at(0).x(), TEST_X);

    addResult(QStringLiteral("table_server_ws"), firstOpen && welcomeOk && pingsOk,
              QStringLiteral("open=%1 welcome=%2 (%3) pings=%4").arg(firstOpen).arg(welcomeOk).arg(welcome.viewerId).arg(pings.count()));

    // No hello: closed after the timeout
    {
        TestViewer silent;
        const bool silentOpen = silent.open(port);
        const bool closed = waitUntil([&silent]() { return silent.disconnected; });
        addResult(QStringLiteral("table_server_hello_timeout"), silentOpen && closed);
    }

    // Another site's page may not connect
    {
        TestViewer foreign(QStringLiteral("http://elsewhere.example"));
        const bool foreignOpen = foreign.open(port);
        addResult(QStringLiteral("table_server_origin"), !foreignOpen);
    }

    // The viewer cap
    {
        waitUntil([&server]() { return server.viewers().count() == 1; });
        server.setMaxViewers(1);
        TestViewer extra;
        const bool extraOpen = extra.open(port);
        server.setMaxViewers(TableServer::DEFAULT_MAX_VIEWERS);
        addResult(QStringLiteral("table_server_viewer_cap"), !extraOpen);
    }

    // Resume: a dropped viewer gets its id and colour back with its token
    {
        TestViewer leaving;
        leaving.open(port);
        leaving.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildHello(QStringLiteral("smoke"))));
        TableMessage leavingWelcome;
        leaving.waitForType(TableMessageType_Welcome, &leavingWelcome);
        leaving.socket.close();
        waitUntil([&server, &leavingWelcome]() { return !server.hasViewer(leavingWelcome.viewerId); });

        TestViewer returning;
        returning.open(port);
        returning.socket.sendTextMessage(QStringLiteral("{\"v\":1,\"type\":\"hello\",\"client\":\"smoke\",\"viewerToken\":\"%1\"}").arg(leavingWelcome.viewerId));
        TableMessage returningWelcome;
        returning.waitForType(TableMessageType_Welcome, &returningWelcome);
        addResult(QStringLiteral("table_server_resume"),
                  (!leavingWelcome.viewerId.isEmpty()) && (returningWelcome.viewerId == leavingWelcome.viewerId) &&
                  (returningWelcome.colour == leavingWelcome.colour),
                  QStringLiteral("%1 -> %2").arg(leavingWelcome.viewerId, returningWelcome.viewerId));
    }

    // Remove: the viewer is told, disconnected and reported
    server.removeViewer(QStringLiteral("v1"));
    const bool toldRemoved = first.waitForType(TableMessageType_Removed);
    const bool firstClosed = waitUntil([&first]() { return first.disconnected; });
    addResult(QStringLiteral("table_server_remove"),
              toldRemoved && firstClosed && removedIds.contains(QStringLiteral("v1")) && !server.hasViewer(QStringLiteral("v1")),
              QStringLiteral("told=%1 closed=%2 reported=%3").arg(toldRemoved).arg(firstClosed).arg(removedIds.join(QStringLiteral(","))));

    server.close();
}

void SmokeTestRunner::checkWhepProxy()
{
    StubWhepUpstream upstream;
    TableServer server;
    WhepProxy proxy(&server);
    if((upstream.port() == 0) || (!server.listen(QHostAddress::LocalHost, 0)))
    {
        addResult(QStringLiteral("stream_whep_proxy"), false, QStringLiteral("could not listen"));
        return;
    }
    proxy.setUpstream(upstream.port(), QStringLiteral("table"));
    const QString base = QStringLiteral("http://127.0.0.1:%1").arg(server.port());

    TestViewer viewer;
    const QString viewerId = joinTestViewer(viewer, server.port());
    QNetworkAccessManager manager;

    // POST: forwarded with the body (the viewer header stays in DMHelper); an absolute Location becomes a path;
    // the session is linked to the viewer
    upstream.status = HTTP_STATUS_CREATED;
    upstream.location = QStringLiteral("http://127.0.0.1:%1/table/whep/abc-123").arg(upstream.port()).toUtf8();
    const HttpResult created = whepRequest(manager, "POST", QUrl(base + QStringLiteral("/table/whep")), viewerId, testWhepOffer());
    const bool forwarded = (upstream.requests.count() == 1) && (upstream.requests.first().method == "POST") &&
                           (upstream.requests.first().path == "/table/whep") && (upstream.requests.first().body == testWhepOffer()) &&
                           upstream.requests.first().viewerHeader.isEmpty();
    const bool rewritten = (created.status == HTTP_STATUS_CREATED) && (created.location == "/table/whep/abc-123");
    const bool linked = (server.whepSessionOf(viewerId) == QStringLiteral("/table/whep/abc-123"));

    // A relative Location passes unchanged; a Location elsewhere is dropped
    upstream.location = QByteArrayLiteral("/table/whep/def-456");
    const HttpResult relative = whepRequest(manager, "POST", QUrl(base + QStringLiteral("/table/whep")), QString(), testWhepOffer());
    upstream.location = QByteArrayLiteral("http://elsewhere.example/table/whep/x");
    const HttpResult foreign = whepRequest(manager, "POST", QUrl(base + QStringLiteral("/table/whep")), QString(), testWhepOffer());
    const bool locationsOk = (relative.location == "/table/whep/def-456") && foreign.location.isEmpty();

    // Paths outside /table/whep[/<segment>] and wrong methods never reach MediaMTX
    const int before = upstream.requests.count();
    const HttpResult encoded = whepRequest(manager, "PATCH", QUrl::fromEncoded("http://127.0.0.1:" + QByteArray::number(server.port()) + "/table/whep/abc%2F..%2Fv3"), QString(), "x");
    const HttpResult nested = whepRequest(manager, "DELETE", QUrl(base + QStringLiteral("/table/whep/abc/def")), QString());
    const HttpResult getBase = whepRequest(manager, "GET", QUrl(base + QStringLiteral("/table/whep")), QString());
    const HttpResult postSession = whepRequest(manager, "POST", QUrl(base + QStringLiteral("/table/whep/abc-123")), QString(), testWhepOffer());
    const bool refused = (upstream.requests.count() == before) && (encoded.status == HTTP_STATUS_NOT_FOUND) &&
                         (nested.status == HTTP_STATUS_NOT_FOUND) && (getBase.status >= HTTP_STATUS_CLIENT_ERROR) &&
                         (postSession.status >= HTTP_STATUS_CLIENT_ERROR);

    // DELETE by the page unlinks; Remove by the DM ends the linked session upstream
    upstream.status = HTTP_STATUS_OK;
    upstream.location.clear();
    const HttpResult deleted = whepRequest(manager, "DELETE", QUrl(base + QStringLiteral("/table/whep/abc-123")), viewerId);
    const bool unlinked = (deleted.status == HTTP_STATUS_OK) && server.whepSessionOf(viewerId).isEmpty();

    server.linkWhepSession(viewerId, QStringLiteral("/table/whep/ghi-789"));
    const int beforeRemove = upstream.requests.count();
    server.removeViewer(viewerId);
    const bool endedOnRemove = waitUntil([&upstream, beforeRemove]() {
        return (upstream.requests.count() > beforeRemove) && (upstream.requests.last().method == "DELETE") &&
               (upstream.requests.last().path == "/table/whep/ghi-789");
    });

    // No upstream: 503
    proxy.setUpstream(0, QString());
    const HttpResult noUpstream = whepRequest(manager, "POST", QUrl(base + QStringLiteral("/table/whep")), QString(), testWhepOffer());

    addResult(QStringLiteral("stream_whep_proxy"),
              (!viewerId.isEmpty()) && forwarded && rewritten && linked && locationsOk && refused && unlinked && endedOnRemove &&
              (noUpstream.status == HTTP_STATUS_UNAVAILABLE),
              QStringLiteral("viewer=%1 forwarded=%2 rewritten=%3 (%4) linked=%5 locations=%6 refused=%7 (%8 %9 %10 %11) unlinked=%12 endedOnRemove=%13 noUpstream=%14")
                  .arg(viewerId).arg(forwarded).arg(rewritten).arg(QString::fromLatin1(created.location)).arg(linked).arg(locationsOk)
                  .arg(refused).arg(encoded.status).arg(nested.status).arg(getBase.status).arg(postSession.status)
                  .arg(unlinked).arg(endedOnRemove).arg(noUpstream.status));
    server.close();
}

void SmokeTestRunner::checkWhepProxyReal(quint16 mediaMtxHttpPort, MediaMtxApiClient* api, const QString& pathName)
{
    // Runs while the pipeline check has a live MediaMTX path: a real offer through the proxy
    TableServer server;
    server.setPathName(pathName);
    WhepProxy proxy(&server);
    proxy.setUpstream(mediaMtxHttpPort, pathName);
    if(!server.listen(QHostAddress::LocalHost, 0))
    {
        addResult(QStringLiteral("stream_whep_proxy_real"), false, QStringLiteral("could not listen"));
        return;
    }

    TestViewer viewer;
    const QString viewerId = joinTestViewer(viewer, server.port());
    QNetworkAccessManager manager;
    const QString base = QStringLiteral("http://127.0.0.1:%1/%2/whep").arg(server.port()).arg(pathName);

    // A malformed offer: MediaMTX's own error comes back unchanged
    const HttpResult direct = whepRequest(manager, "POST", QUrl(QStringLiteral("http://127.0.0.1:%1/%2/whep").arg(mediaMtxHttpPort).arg(pathName)), QString(), QByteArrayLiteral("v=0\r\n"));
    const HttpResult malformed = whepRequest(manager, "POST", QUrl(base), QString(), QByteArrayLiteral("v=0\r\n"));
    const bool errorPassedOn = (malformed.status >= HTTP_STATUS_CLIENT_ERROR) && (malformed.status < HTTP_STATUS_SERVER_ERROR) &&
                               (malformed.status == direct.status);
    addResult(QStringLiteral("stream_whep_proxy_error"), errorPassedOn,
              QStringLiteral("direct=%1 proxied=%2 %3").arg(direct.status).arg(malformed.status).arg(QString::fromUtf8(malformed.body.left(120)).trimmed()));

    // A real offer: a reader session, a Location on the table server, linked to the viewer
    auto readerSessions = [api, pathName]() {
        int count = -1;
        bool done = false;
        api->listWebRtcSessions([&](bool ok, const QList<MediaMtxWebRtcSession>& sessions) {
            count = 0;
            for(const MediaMtxWebRtcSession& session : sessions)
                if(ok && (session.path == pathName))
                    ++count;
            done = true;
        });
        waitUntil([&done]() { return done; });
        return count;
    };

    const int sessionsBefore = readerSessions();
    const HttpResult created = whepRequest(manager, "POST", QUrl(base), viewerId, testWhepOffer());
    const int sessionsDuring = readerSessions();
    const QString sessionPath = QString::fromUtf8(created.location);
    const bool createdOk = (created.status == HTTP_STATUS_CREATED) && proxy.isSessionPath(sessionPath) &&
                           created.body.startsWith("v=0") && (server.whepSessionOf(viewerId) == sessionPath);

    bool deletedOk = false;
    int sessionsAfter = -1;
    int deleteStatus = 0;
    if(createdOk)
    {
        const HttpResult deleted = whepRequest(manager, "DELETE", QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port()) + sessionPath), viewerId);
        deleteStatus = deleted.status;
        waitUntil([&]() { sessionsAfter = readerSessions(); return sessionsAfter <= sessionsBefore; }, WHEP_WAIT_MS);
        deletedOk = (deleted.status == HTTP_STATUS_OK) && (sessionsAfter == sessionsBefore) && server.whepSessionOf(viewerId).isEmpty();
    }

    addResult(QStringLiteral("stream_whep_proxy_real"), createdOk && deletedOk && (sessionsDuring == sessionsBefore + 1),
              QStringLiteral("POST=%1 Location=%2 answer=%3 bytes sessions %4 -> %5 -> %6 DELETE=%7 %8")
                  .arg(created.status).arg(sessionPath).arg(created.body.size()).arg(sessionsBefore).arg(sessionsDuring).arg(sessionsAfter)
                  .arg(deleteStatus).arg(createdOk ? QString() : QString::fromUtf8(created.body.left(160)).trimmed()));
    server.close();
}
