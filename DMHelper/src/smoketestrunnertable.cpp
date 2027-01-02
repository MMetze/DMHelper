// Smoke checks for viewer interaction (dev/specs/viewer-interaction.md): the table
// protocol, the table server, the WHEP proxy, the remote input mapping and pings.

#include "smoketestrunner.h"
#include "tableprotocol.h"
#include "tableplayerlist.h"
#include "tableserver.h"
#include "tablecampaignlink.h"
#include "campaign.h"
#include "party.h"
#include "characterv2.h"
#include "monsterfactory.h"
#include "whepproxy.h"
#include "mediamtxapiclient.h"
#include "playerwindowframesource.h"
#include "publishglframe.h"
#include "pinggraphicsitem.h"
#include "publishglrenderer.h"
#include "dmconstants.h"
#include "layerdrawengine.h"
#include "layerdraw.h"
#include "layerdrawobject.h"
#include "layerscene.h"
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPointer>
#include <QElapsedTimer>
#include <QTcpServer>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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
constexpr int TEST_EXTRA_PCS = 6;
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
constexpr qreal PING_LABEL_TEST_SCALE = 2.0;
constexpr int PING_LABEL_LIGHT_THRESHOLD = 200;     // the label's white letters

// Pointer placement: an odd-sized map, a point on it, and scene units per screen pixel from zoomed in to zoomed out
const QSizeF POINTER_SCENE_SIZE(4001.0, 2999.0);
const QPointF POINTER_SCENE_POS(1234.5, 678.25);
constexpr qreal POINTER_SCALES[] = {0.05, 0.25, 1.0, 1.37, 8.0};
constexpr int POINTER_TEST_IMAGE_SIZE = 20;
const QPoint POINTER_TEST_TIP(3, 5);

// Eraser reach: view zooms, and distances from a line in screen pixels that must and must not erase it
constexpr qreal ERASER_ZOOMS[] = {0.1, 0.25, 1.0, 4.0};
constexpr qreal ERASER_NEAR_PIXELS = 6.0;
constexpr qreal ERASER_FAR_PIXELS = 12.0;
constexpr qreal ERASER_LINE_HALF = 500.0;
constexpr qreal ERASER_SHAPE_HALF = 400.0;
constexpr int ERASER_LINE_WIDTH = 1;

LayerDrawObject* eraserTestLine(qreal y)
{
    return new LayerDrawObjectLine(QPointF(-ERASER_LINE_HALF, y), QPointF(ERASER_LINE_HALF, y), Qt::black, ERASER_LINE_WIDTH);
}

LayerDrawObject* eraserTestRect(bool filled)
{
    return new LayerDrawObjectRect(QRectF(-ERASER_SHAPE_HALF, -ERASER_SHAPE_HALF, 2.0 * ERASER_SHAPE_HALF, 2.0 * ERASER_SHAPE_HALF),
                                   Qt::black, ERASER_LINE_WIDTH, Qt::SolidLine, Qt::white, filled);
}

// Draws the objects from the bottom up, clicks once with the eraser and returns the index of the erased one (-1: none)
int eraseOnce(const QList<LayerDrawObject*>& objects, const QPointF& pos, qreal zoom)
{
    QGraphicsScene scene;
    QGraphicsView view(&scene);
    view.setTransform(QTransform::fromScale(zoom, zoom));
    LayerScene layerScene;
    layerScene.dmInitialize(&scene);
    LayerDraw* layer = new LayerDraw(QStringLiteral("Drawing"));
    layerScene.appendLayer(layer);
    for(LayerDrawObject* object : objects)
        layer->addObject(object);

    LayerDrawEngine engine;
    engine.setView(&view);
    engine.setDrawLayer(layer);
    LayerDrawToolSettings settings{};
    settings.toolType = DMHelper::DrawToolType_Eraser;
    engine.setToolSettings(settings);
    engine.setActive(true);
    engine.handleMouseDown(pos, Qt::LeftButton, Qt::NoModifier);

    int erased = -1;
    const QList<LayerDrawObject*> remaining = layer->getDrawState().getObjects();
    for(int i = 0; i < objects.count(); ++i)
    {
        if(!remaining.contains(objects.at(i)))
            erased = i;
    }
    layerScene.dmUninitialize();
    return erased;
}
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

    // A player's ping carries their name above the rings (dev/specs/viewer-identity.md); anonymous pings are unchanged
    {
        PingGraphicsItem anonymous(QPointF(), Qt::red);
        PingGraphicsItem named(QPointF(), Qt::red, QStringLiteral("Aria"));
        const QRectF plainRect = anonymous.boundingRect();
        const QRectF namedRect = named.boundingRect();
        const qreal ringHalf = PingGraphicsItem::ringImageExtent(PingGraphicsItem::RING_MAX_DIAMETER) / 2.0;
        const QRectF label = PingGraphicsItem::labelRect(QStringLiteral("Aria"));
        const bool rectOk = (namedRect.height() > plainRect.height()) && (namedRect.top() < plainRect.top()) &&
                            qFuzzyCompare(plainRect.height(), 2.0 * ringHalf) && (label.bottom() <= -ringHalf) &&
                            (named.name() == QStringLiteral("Aria")) && anonymous.name().isEmpty();

        const QImage labelImage = PingGraphicsItem::labelImage(QStringLiteral("Aria"), PING_LABEL_TEST_SCALE);
        int opaque = 0;
        int light = 0;
        for(int y = 0; y < labelImage.height(); ++y)
        {
            for(int x = 0; x < labelImage.width(); ++x)
            {
                const QColor c = labelImage.pixelColor(x, y);
                if(c.alpha() == 255)
                {
                    ++opaque;
                    if(c.lightness() > PING_LABEL_LIGHT_THRESHOLD)
                        ++light;
                }
            }
        }
        const bool sizeOk = (labelImage.width() >= qFloor(label.width() * PING_LABEL_TEST_SCALE)) && (labelImage.height() >= qFloor(label.height() * PING_LABEL_TEST_SCALE));
        const bool noLabel = PingGraphicsItem::labelRect(QString()).isEmpty() && PingGraphicsItem::labelImage(QString(), PING_LABEL_TEST_SCALE).isNull();
        addResult(QStringLiteral("ping_item_label"), rectOk && sizeOk && (opaque > 0) && (light > 0) && noLabel,
                  QStringLiteral("rect %1 (plain height %2, named %3), image %4x%5 opaque %6 light %7, no name no label %8")
                      .arg(rectOk).arg(plainRect.height()).arg(namedRect.height()).arg(labelImage.width()).arg(labelImage.height())
                      .arg(opaque).arg(light).arg(noLabel));
    }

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

void SmokeTestRunner::checkPointerPlacement()
{
    // The hotspot is the picture's visible tip, not the corner of its transparent margin
    QImage margin(POINTER_TEST_IMAGE_SIZE, POINTER_TEST_IMAGE_SIZE, QImage::Format_ARGB32);
    margin.fill(Qt::transparent);
    const QPoint emptyHotspot = PublishGLRenderer::pointerHotspot(margin);
    for(int i = 0; POINTER_TEST_TIP.y() + i < POINTER_TEST_IMAGE_SIZE; ++i)
        margin.setPixelColor(POINTER_TEST_TIP + QPoint(i, i), Qt::black);
    const QPoint marginHotspot = PublishGLRenderer::pointerHotspot(margin);

    QImage full(POINTER_TEST_IMAGE_SIZE, POINTER_TEST_IMAGE_SIZE, QImage::Format_ARGB32);
    full.fill(Qt::black);
    const QPoint fullHotspot = PublishGLRenderer::pointerHotspot(full);

    const QImage arrow = QImage(QStringLiteral(":/img/data/arrow.png")).scaled(DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const QPoint arrowHotspot = PublishGLRenderer::pointerHotspot(arrow);

    addResult(QStringLiteral("pointer_hotspot"),
              emptyHotspot.isNull() && (marginHotspot == POINTER_TEST_TIP) && fullHotspot.isNull() && !arrowHotspot.isNull(),
              QStringLiteral("empty %1, margin %2, full %3, arrow %4")
                  .arg(pointText(emptyHotspot), pointText(marginHotspot), pointText(fullHotspot), pointText(arrowHotspot)));

    // The hotspot lands on the pointed-at map position at every zoom: the image's bottom left corner plus the scaled hotspot
    const QPointF expected(POINTER_SCENE_POS.x() - (POINTER_SCENE_SIZE.width() / 2.0), (POINTER_SCENE_SIZE.height() / 2.0) - POINTER_SCENE_POS.y());
    QStringList misplaced;
    for(const qreal scale : POINTER_SCALES)
    {
        const QPointF corner = PublishGLRenderer::pointerImagePosition(POINTER_SCENE_POS, POINTER_SCENE_SIZE, arrowHotspot, arrow.height(), scale);
        const QPointF tip(corner.x() + (arrowHotspot.x() * scale), corner.y() + ((arrow.height() - arrowHotspot.y()) * scale));
        if(!nearPoint(tip, expected))
            misplaced.append(QStringLiteral("scale %1: %2").arg(scale).arg(pointText(tip)));
    }
    addResult(QStringLiteral("pointer_position_any_zoom"), misplaced.isEmpty(),
              QStringLiteral("expected %1, misplaced: %2").arg(pointText(expected), misplaced.join(QStringLiteral("; "))));

    // The eraser cursor works from the eraser end of its picture: bottom left, on the picture itself
    LayerDrawEngine drawEngine;
    QCursor eraserCursor;
    QObject::connect(&drawEngine, &LayerDrawEngine::cursorChanged, &drawEngine, [&eraserCursor](const QCursor& cursor) { eraserCursor = cursor; });
    LayerDrawToolSettings eraserSettings{};
    eraserSettings.toolType = DMHelper::DrawToolType_Eraser;
    drawEngine.setToolSettings(eraserSettings);
    drawEngine.setActive(true);
    const QImage eraserImage = eraserCursor.pixmap().toImage();
    const QPoint eraserHotspot = eraserCursor.hotSpot();
    addResult(QStringLiteral("eraser_cursor_hotspot"),
              eraserImage.rect().contains(eraserHotspot) && (eraserHotspot.x() < eraserImage.width() / 3) &&
                  (eraserHotspot.y() > eraserImage.height() * 2 / 3) && (eraserImage.pixelColor(eraserHotspot).alpha() > 0),
              QStringLiteral("hotspot %1 in %2x%3").arg(pointText(eraserHotspot)).arg(eraserImage.width()).arg(eraserImage.height()));
}

void SmokeTestRunner::checkEraserReach()
{
    // A thin line is erased from a few screen pixels away, the same distance at every zoom
    QStringList wrongReach;
    for(const qreal zoom : ERASER_ZOOMS)
    {
        const int nearErased = eraseOnce({eraserTestLine(0.0)}, QPointF(0.0, ERASER_NEAR_PIXELS / zoom), zoom);
        const int farErased = eraseOnce({eraserTestLine(0.0)}, QPointF(0.0, ERASER_FAR_PIXELS / zoom), zoom);
        if((nearErased != 0) || (farErased != -1))
            wrongReach.append(QStringLiteral("zoom %1: near %2, far %3").arg(zoom).arg(nearErased).arg(farErased));
    }
    addResult(QStringLiteral("eraser_reach_any_zoom"), wrongReach.isEmpty(), wrongReach.join(QStringLiteral("; ")));

    // With more than one drawing in reach, the one the eraser is on or nearest to goes
    const QPointF nearLine(0.0, ERASER_NEAR_PIXELS);
    const int nearest = eraseOnce({eraserTestLine(0.0), eraserTestLine(ERASER_NEAR_PIXELS)}, QPointF(0.0, 1.0), 1.0);
    const int insideOutline = eraseOnce({eraserTestLine(0.0), eraserTestRect(false)}, nearLine, 1.0);
    const int onFilled = eraseOnce({eraserTestRect(true), eraserTestLine(0.0)}, nearLine, 1.0);
    const int hidden = eraseOnce({eraserTestLine(0.0), eraserTestRect(true)}, nearLine, 1.0);
    const int emptyInside = eraseOnce({eraserTestRect(false)}, nearLine, 1.0);
    addResult(QStringLiteral("eraser_picks_nearest"),
              (nearest == 0) && (insideOutline == 0) && (onFilled == 1) && (hidden == 1) && (emptyInside == 0),
              QStringLiteral("two lines %1, line in unfilled shape %2, line on filled shape %3, line under filled shape %4, inside unfilled shape %5")
                  .arg(nearest).arg(insideOutline).arg(onFilled).arg(hidden).arg(emptyInside));
}

void SmokeTestRunner::checkTableProtocol(){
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

    checkTableProtocolIdentity();
}

void SmokeTestRunner::checkTableProtocolIdentity()
{
    QStringList problems;
    const QUuid pcId = QUuid::createUuid();

    // A valid join, with the name trimmed
    const TableMessage join = TableProtocol::parse(TableProtocol::buildJoin(QStringLiteral("  Aria  "), pcId));
    if((!join.valid) || (join.type != TableMessageType_Join) || (join.name != QStringLiteral("Aria")) || (join.pcId != pcId))
        problems << QStringLiteral("valid join: ") + join.error;

    // Bad joins
    const QString pcText = pcId.toString(QUuid::WithoutBraces);
    const QList<QPair<QString, QByteArray>> badJoins = {
        { QStringLiteral("empty name"), QByteArray("{\"v\":1,\"type\":\"join\",\"name\":\"   \",\"pcId\":\"") + pcText.toLatin1() + "\"}" },
        { QStringLiteral("33-character name"), TableProtocol::buildJoin(QString(TableProtocol::MAX_PLAYER_NAME_LENGTH + 1, QLatin1Char('a')), pcId) },
        { QStringLiteral("control character"), TableProtocol::buildJoin(QStringLiteral("Ar\u0007ia"), pcId) },
        { QStringLiteral("direction override"), TableProtocol::buildJoin(QStringLiteral("Ar\u202Eia"), pcId) },
        { QStringLiteral("non-UUID pcId"), QByteArray("{\"v\":1,\"type\":\"join\",\"name\":\"Aria\",\"pcId\":\"not-a-uuid\"}") },
        { QStringLiteral("missing pcId"), QByteArray("{\"v\":1,\"type\":\"join\",\"name\":\"Aria\"}") }
    };
    for(const auto& bad : badJoins)
    {
        if(TableProtocol::parse(bad.second).valid)
            problems << QStringLiteral("accepted ") + bad.first;
    }
    if(!TableProtocol::cleanPlayerName(QString(TableProtocol::MAX_PLAYER_NAME_LENGTH, QLatin1Char('b'))).length())
        problems << QStringLiteral("32-character name refused");

    // leave, welcome.joinable
    if(TableProtocol::parse(TableProtocol::buildLeave()).type != TableMessageType_Leave)
        problems << QStringLiteral("leave");
    if(!TableProtocol::parse(TableProtocol::buildWelcome(QStringLiteral("v1"), Qt::red, TableCapabilities(), true)).joinable)
        problems << QStringLiteral("welcome joinable");

    // pcs: field names, round trip, and the 64-entry cap
    TablePcEntry entry;
    entry.id = pcId;
    entry.name = QStringLiteral("Aria");
    entry.party = QStringLiteral("The Company");
    entry.player = QStringLiteral("Sam");
    entry.playedBy = QStringLiteral("Sam");
    const QByteArray pcsBytes = TableProtocol::buildPcs({ entry }, true);
    const QJsonObject pcsFirst = QJsonDocument::fromJson(pcsBytes).object().value(QStringLiteral("list")).toArray().first().toObject();
    for(const char* key : { "id", "name", "party", "player", "playedBy" })
    {
        if(!pcsFirst.contains(QLatin1String(key)))
            problems << QStringLiteral("pcs lacks ") + QLatin1String(key);
    }
    const TableMessage pcs = TableProtocol::parse(pcsBytes);
    if((pcs.type != TableMessageType_Pcs) || (pcs.pcs.count() != 1) || (pcs.pcs.first().id != pcId) || (pcs.pcs.first().party != entry.party) || (!pcs.joinable))
        problems << QStringLiteral("pcs round trip");
    if(TableProtocol::parse(TableProtocol::buildPcs({}, false)).joinable)
        problems << QStringLiteral("pcs joinable false");
    QList<TablePcEntry> many;
    for(int i = 0; i < TableProtocol::MAX_PC_ENTRIES + TEST_EXTRA_PCS; ++i)
        many.append(entry);
    const int sentCount = QJsonDocument::fromJson(TableProtocol::buildPcs(many, true)).object().value(QStringLiteral("list")).toArray().count();
    if(sentCount != TableProtocol::MAX_PC_ENTRIES)
        problems << QStringLiteral("pcs cap sent %1").arg(sentCount);

    // identity: field names and round trip
    TableIdentity identity;
    identity.state = TableIdentityState_Joined;
    identity.name = QStringLiteral("Sam");
    identity.pcId = pcId;
    identity.pcName = QStringLiteral("Aria");
    identity.colour = QColor(Qt::green);
    identity.reason = QLatin1String(TableProtocol::REASON_TAKEN);
    const QByteArray identityBytes = TableProtocol::buildIdentity(identity);
    const QJsonObject identityObject = QJsonDocument::fromJson(identityBytes).object();
    for(const char* key : { "state", "name", "pcId", "pcName", "colour", "reason" })
    {
        if(!identityObject.contains(QLatin1String(key)))
            problems << QStringLiteral("identity lacks ") + QLatin1String(key);
    }
    const TableMessage parsedIdentity = TableProtocol::parse(identityBytes);
    if((parsedIdentity.type != TableMessageType_Identity) || (parsedIdentity.identity.state != TableIdentityState_Joined) ||
       (parsedIdentity.identity.pcId != pcId) || (parsedIdentity.identity.colour != identity.colour) ||
       (identityObject.value(QStringLiteral("state")).toString() != QStringLiteral("joined")))
        problems << QStringLiteral("identity round trip");

    addResult(QStringLiteral("table_protocol_identity"), problems.isEmpty(), problems.join(QStringLiteral("; ")));
}

void SmokeTestRunner::checkTablePlayerList()
{
    const auto makePc = [](const QString& name, const QString& party, const QString& player) {
        TablePcEntry entry;
        entry.id = QUuid::createUuid();
        entry.name = name;
        entry.party = party;
        entry.player = player;
        return entry;
    };
    const TablePcEntry aria = makePc(QStringLiteral("Aria"), QStringLiteral("Day"), QStringLiteral("Sam"));
    const TablePcEntry bram = makePc(QStringLiteral("Bram"), QStringLiteral("Day"), QStringLiteral("Robin"));
    const TablePcEntry cass = makePc(QStringLiteral("Cass"), QStringLiteral("Night"), QString());
    const QString viewerA = QStringLiteral("v1");
    const QString viewerB = QStringLiteral("v2");

    // Joining
    {
        QStringList problems;
        TablePlayerList list;
        list.setPcs({ aria, bram, cass });
        if(list.claim(viewerA, aria.id, QStringLiteral("Sam")) != TableJoinResult_Ok)
            problems << QStringLiteral("free PC refused");
        if(list.canJoin(viewerB, aria.id) != TableJoinResult_Taken)
            problems << QStringLiteral("taken PC not refused");
        if(list.claim(viewerB, aria.id, QStringLiteral("Kim")) != TableJoinResult_Taken || !list.pcOf(viewerB).isNull())
            problems << QStringLiteral("refused claim changed the list");
        if(list.canJoin(viewerA, aria.id) != TableJoinResult_Ok)
            problems << QStringLiteral("own PC counted as taken");
        if(list.canJoin(viewerB, QUuid::createUuid()) != TableJoinResult_Unknown)
            problems << QStringLiteral("unknown PC not reported");
        if(list.playerOf(aria.id) != QStringLiteral("Sam") || list.viewerOf(aria.id) != viewerA)
            problems << QStringLiteral("playerOf/viewerOf");
        if(list.claim(viewerA, bram.id, QStringLiteral("Sam")) != TableJoinResult_Ok || !list.viewerOf(aria.id).isEmpty() || list.pcOf(viewerA) != bram.id)
            problems << QStringLiteral("second PC did not release the first");
        if(list.release(viewerA) != bram.id || !list.viewerOf(bram.id).isEmpty() || !list.pcOf(viewerA).isNull())
            problems << QStringLiteral("release");
        if(!list.release(viewerA).isNull())
            problems << QStringLiteral("second release returned a PC");
        addResult(QStringLiteral("table_player_list_join"), problems.isEmpty(), problems.join(QStringLiteral("; ")));
    }

    // Suggestion (D5)
    {
        QStringList problems;
        TablePlayerList list;
        list.setPcs({ aria, bram, cass });
        if(list.suggest(cass.id, QStringLiteral("Sam")) != cass.id)
            problems << QStringLiteral("free last PC not chosen");
        list.claim(viewerB, cass.id, QStringLiteral("Kim"));
        if(list.suggest(cass.id, QStringLiteral("Robin")) != bram.id)
            problems << QStringLiteral("taken last PC did not fall back to the name");
        if(list.suggest(cass.id, QStringLiteral("Kim"), viewerB) != cass.id)
            problems << QStringLiteral("viewer's own PC not suggested");
        if(list.suggest(QUuid(), QStringLiteral("  sAm ")) != aria.id)
            problems << QStringLiteral("name match is case-sensitive");
        if(!list.suggest(QUuid(), QStringLiteral("Nobody")).isNull() || !list.suggest(QUuid(), QString()).isNull())
            problems << QStringLiteral("no match gave a PC");
        list.claim(viewerA, aria.id, QStringLiteral("Lee"));
        if(!list.suggest(QUuid(), QStringLiteral("Sam")).isNull())
            problems << QStringLiteral("name matched a taken PC");
        addResult(QStringLiteral("table_player_list_suggest"), problems.isEmpty(), problems.join(QStringLiteral("; ")));
    }

    // A new PC list
    {
        QStringList problems;
        TablePlayerList list;
        list.setPcs({ aria, bram, cass });
        list.claim(viewerA, aria.id, QStringLiteral("Sam"));
        list.claim(viewerB, bram.id, QStringLiteral("Robin"));
        TablePcEntry renamed = aria;
        renamed.name = QStringLiteral("Aria the Bold");
        const QStringList released = list.setPcs({ cass, renamed });
        if(released != QStringList{ viewerB })
            problems << QStringLiteral("released: ") + released.join(QLatin1Char(','));
        if(list.pcOf(viewerA) != aria.id || list.pc(aria.id).name != renamed.name)
            problems << QStringLiteral("kept claim lost");
        if(list.colourIndex(cass.id) != 0 || list.colourIndex(aria.id) != 1 || list.colourIndex(bram.id) != -1)
            problems << QStringLiteral("colour index not by list order");
        const QList<TablePcEntry> entries = list.entries();
        if(entries.count() != 2 || entries.at(1).playedBy != QStringLiteral("Sam") || !entries.at(0).playedBy.isEmpty())
            problems << QStringLiteral("playedBy");
        QList<TablePcEntry> many;
        for(int i = 0; i < TableProtocol::MAX_PC_ENTRIES + TEST_EXTRA_PCS; ++i)
            many.append(makePc(QString::number(i), QStringLiteral("Big"), QString()));
        list.setPcs(many);
        if(list.count() != TableProtocol::MAX_PC_ENTRIES)
            problems << QStringLiteral("cap %1").arg(list.count());
        addResult(QStringLiteral("table_player_list_update"), problems.isEmpty(), problems.join(QStringLiteral("; ")));
    }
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

    checkTableServerJoin();
    checkTableCampaignLink();
}

namespace
{
// Says hello and waits for welcome and the PC list; returns the viewer id
QString helloAndWait(TestViewer& viewer, quint16 port, TableMessage* welcome = nullptr)
{
    if(!viewer.open(port))
        return QString();
    viewer.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildHello(QStringLiteral("smoke"))));
    TableMessage received;
    if((!viewer.waitForType(TableMessageType_Welcome, &received)) || (!viewer.waitForType(TableMessageType_Pcs)))
        return QString();
    if(welcome)
        *welcome = received;
    return received.viewerId;
}

// Clears what the viewer received, sends the message and waits for a reply of the given type
bool sendAndWait(TestViewer& viewer, const QByteArray& message, TableMessageType replyType, TableMessage* reply)
{
    viewer.received.clear();
    viewer.socket.sendTextMessage(QString::fromUtf8(message));
    return viewer.waitForType(replyType, reply);
}

TablePcEntry entryOf(const TableMessage& pcs, const QUuid& pcId)
{
    for(const TablePcEntry& entry : pcs.pcs)
    {
        if(entry.id == pcId)
            return entry;
    }
    return TablePcEntry();
}
}

void SmokeTestRunner::checkTableServerJoin()
{
    TableServer server;
    if(!server.listen(QHostAddress::LocalHost, 0))
    {
        addResult(QStringLiteral("table_server_join_flow"), false, QStringLiteral("cannot listen"));
        return;
    }
    const quint16 port = server.port();
    TableCapabilities capabilities;
    capabilities.ping = true;
    server.setCapabilities(capabilities);
    server.setJoinIntervalMs(0);

    const auto makePc = [](const QString& name, const QString& party) {
        TablePcEntry entry;
        entry.id = QUuid::createUuid();
        entry.name = name;
        entry.party = party;
        return entry;
    };
    const TablePcEntry aria = makePc(QStringLiteral("Aria"), QStringLiteral("Day"));
    const TablePcEntry bram = makePc(QStringLiteral("Bram"), QStringLiteral("Day"));
    const TablePcEntry cass = makePc(QStringLiteral("Cass"), QStringLiteral("Night"));
    server.setPcs({ aria, bram, cass }, true);

    QStringList joinedSignals;
    QObject::connect(&server, &TableServer::playerJoined, [&joinedSignals](const QString& viewerId, const QUuid&, const QString& name) {
        joinedSignals.append(viewerId + QLatin1Char('=') + name);
    });
    QList<QUuid> forgottenSignals;
    QObject::connect(&server, &TableServer::playerForgotten, [&forgottenSignals](const QUuid& pcId) { forgottenSignals.append(pcId); });
    QStringList pingNames;
    QObject::connect(&server, &TableServer::pingRequested, [&pingNames](const QString&, const QPointF&, const QColor&, const QString& name) {
        pingNames.append(name);
    });

    TestViewer first;
    TestViewer second;
    TableMessage welcome;
    const QString firstId = helloAndWait(first, port, &welcome);
    // Flow: welcome + pcs, join, a taken PC, playedBy, names in the viewer list and on pings
    {
        QStringList problems;
        if(firstId.isEmpty() || !welcome.joinable)
            problems << QStringLiteral("welcome not joinable");
        TableMessage pcs;
        first.waitForType(TableMessageType_Pcs, &pcs);
        if(pcs.pcs.count() != 3 || !pcs.joinable)
            problems << QStringLiteral("pcs after welcome: %1").arg(pcs.pcs.count());

        TableMessage identity;
        if(!sendAndWait(first, TableProtocol::buildJoin(QStringLiteral(" Sam "), aria.id), TableMessageType_Identity, &identity))
            problems << QStringLiteral("no identity after join");
        else if((identity.identity.state != TableIdentityState_Joined) || (identity.identity.pcId != aria.id) ||
                (identity.identity.name != QStringLiteral("Sam")) || (identity.identity.pcName != aria.name) ||
                (identity.identity.colour != TableViewerPalette::colour(0)))
            problems << QStringLiteral("joined identity");
        waitUntil([&joinedSignals]() { return !joinedSignals.isEmpty(); });
        if(joinedSignals != QStringList{ firstId + QStringLiteral("=Sam") })
            problems << QStringLiteral("playerJoined: ") + joinedSignals.join(QLatin1Char(','));

        const QString secondId = helloAndWait(second, port);
        TableMessage secondPcs;
        second.waitForType(TableMessageType_Pcs, &secondPcs);
        if(entryOf(secondPcs, aria.id).playedBy != QStringLiteral("Sam"))
            problems << QStringLiteral("playedBy not filled in");
        TableMessage refused;
        if(!sendAndWait(second, TableProtocol::buildJoin(QStringLiteral("Kim"), aria.id), TableMessageType_Identity, &refused) ||
           (refused.identity.state != TableIdentityState_None) || (refused.identity.reason != QLatin1String(TableProtocol::REASON_TAKEN)))
            problems << QStringLiteral("taken PC not refused");
        TableMessage unknown;
        if(!sendAndWait(second, TableProtocol::buildJoin(QStringLiteral("Kim"), QUuid::createUuid()), TableMessageType_Identity, &unknown) ||
           (unknown.identity.reason != QLatin1String(TableProtocol::REASON_UNKNOWN_PC)))
            problems << QStringLiteral("unknown PC not refused");

        bool listed = false;
        for(const TableViewerInfo& info : server.viewers())
            listed = listed || ((info.id == firstId) && (info.name == QStringLiteral("Sam")) && (info.pcId == aria.id) && (info.pcName == aria.name));
        if(!listed)
            problems << QStringLiteral("viewer list lacks the player");

        first.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildPing(QPointF(TEST_X, TEST_Y))));
        second.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildPing(QPointF(TEST_X, TEST_Y))));
        waitUntil([&pingNames]() { return pingNames.count() >= 2; });
        if(!pingNames.contains(QStringLiteral("Sam")) || !pingNames.contains(QString()))
            problems << QStringLiteral("ping names: ") + pingNames.join(QLatin1Char(','));

        addResult(QStringLiteral("table_server_join_flow"), problems.isEmpty() && !secondId.isEmpty(), problems.join(QStringLiteral("; ")));
    }

    // Other: change PC, leave, disconnect, forget, the join limit, campaign closed
    {
        QStringList problems;
        TableMessage identity;
        second.received.clear();
        if(!sendAndWait(first, TableProtocol::buildJoin(QStringLiteral("Sam"), bram.id), TableMessageType_Identity, &identity) ||
           (identity.identity.pcId != bram.id) || (identity.identity.colour != TableViewerPalette::colour(1)))
            problems << QStringLiteral("change PC");
        TableMessage changedPcs;
        second.waitForType(TableMessageType_Pcs, &changedPcs);
        if(!entryOf(changedPcs, aria.id).playedBy.isEmpty() || entryOf(changedPcs, bram.id).playedBy != QStringLiteral("Sam"))
            problems << QStringLiteral("change did not free the old PC");

        if(!sendAndWait(second, TableProtocol::buildJoin(QStringLiteral("Kim"), aria.id), TableMessageType_Identity, &identity) ||
           (identity.identity.state != TableIdentityState_Joined))
            problems << QStringLiteral("freed PC not joinable");

        second.received.clear();
        if(!sendAndWait(first, TableProtocol::buildLeave(), TableMessageType_Identity, &identity) ||
           (identity.identity.state != TableIdentityState_None) || (identity.identity.reason != QLatin1String(TableProtocol::REASON_LEFT)))
            problems << QStringLiteral("leave");
        TableMessage leftPcs;
        second.waitForType(TableMessageType_Pcs, &leftPcs);
        if(!entryOf(leftPcs, bram.id).playedBy.isEmpty())
            problems << QStringLiteral("leave did not free the PC");

        // Closing the socket frees the PC for the others
        first.received.clear();
        second.socket.close();
        TableMessage closedPcs;
        const bool closedSeen = waitUntil([&first, &closedPcs, &aria]() {
            for(const TableMessage& message : std::as_const(first.received))
            {
                if((message.type == TableMessageType_Pcs) && entryOf(message, aria.id).playedBy.isEmpty())
                {
                    closedPcs = message;
                    return true;
                }
            }
            return false;
        });
        if(!closedSeen)
            problems << QStringLiteral("disconnect did not free the PC");

        // Forget
        sendAndWait(first, TableProtocol::buildJoin(QStringLiteral("Sam"), bram.id), TableMessageType_Identity, &identity);
        first.received.clear();
        server.forgetPlayer(firstId);
        if(!first.waitForType(TableMessageType_Identity, &identity) || (identity.identity.state != TableIdentityState_None) ||
           (identity.identity.reason != QLatin1String(TableProtocol::REASON_FORGOTTEN)) || (forgottenSignals != QList<QUuid>{ bram.id }))
            problems << QStringLiteral("forget");
        if(identity.identity.colour != welcome.colour)
            problems << QStringLiteral("forgotten player kept the PC colour");

        // One join per interval: the second one is ignored
        server.setJoinIntervalMs(TableServer::JOIN_MIN_INTERVAL_MS);
        TestViewer third;
        helloAndWait(third, port);
        sendAndWait(third, TableProtocol::buildJoin(QStringLiteral("Lee"), cass.id), TableMessageType_Identity, &identity);
        third.received.clear();
        third.socket.sendTextMessage(QString::fromUtf8(TableProtocol::buildJoin(QStringLiteral("Lee"), aria.id)));
        waitUntil([]() { return false; }, TEST_HELLO_TIMEOUT_MS);
        bool thirdOnCass = false;
        for(const TablePcEntry& entry : server.pcs())
            thirdOnCass = thirdOnCass || ((entry.id == cass.id) && (entry.playedBy == QStringLiteral("Lee")));
        bool answered = false;
        for(const TableMessage& message : std::as_const(third.received))
            answered = answered || (message.type == TableMessageType_Identity);
        if(answered || !thirdOnCass)
            problems << QStringLiteral("join limit");

        // Campaign closed
        third.received.clear();
        server.setPcs({}, false);
        TableMessage closedIdentity;
        TableMessage closedList;
        if(!third.waitForType(TableMessageType_Identity, &closedIdentity) || (closedIdentity.identity.reason != QLatin1String(TableProtocol::REASON_NO_CAMPAIGN)) ||
           !third.waitForType(TableMessageType_Pcs, &closedList) || closedList.joinable || !closedList.pcs.isEmpty() || server.isJoinable())
            problems << QStringLiteral("campaign closed");

        addResult(QStringLiteral("table_server_join_other"), problems.isEmpty(), problems.join(QStringLiteral("; ")));
    }

    server.close();
}

namespace
{
// A character template with only a name, and optionally the "player" value (MonsterFactory as
// the concrete base, as the health checks do)
class PlayerTestFactory : public MonsterFactory
{
public:
    explicit PlayerTestFactory(bool withPlayer)
    {
        _attributes.insert(QStringLiteral("name"), DMHAttribute(TemplateType_string, QString()));
        if(withPlayer)
            _attributes.insert(QString::fromLatin1(TableCampaignLink::PLAYER_KEY), DMHAttribute(TemplateType_string, QString()));
    }
};
}

void SmokeTestRunner::checkTableCampaignLink()
{
    QStringList problems;
    PlayerTestFactory factory(true);
    PlayerTestFactory noPlayerFactory(false);
    Campaign campaign(QStringLiteral("Link test"));
    Party* day = new Party(QStringLiteral("Day"));
    Party* night = new Party(QStringLiteral("Night"));
    campaign.addObject(day);
    campaign.addObject(night);
    const auto makeCharacter = [](const QString& name, CampaignObjectBase* parent, TemplateFactory* templateFactory) {
        Characterv2* character = new Characterv2(name);
        character->setFactory(templateFactory);
        parent->addObject(character);
        return character;
    };
    Characterv2* aria = makeCharacter(QStringLiteral("Aria"), day, &factory);
    Characterv2* bram = makeCharacter(QStringLiteral("Bram"), day, &factory);
    Characterv2* cass = makeCharacter(QStringLiteral("Cass"), night, &noPlayerFactory);
    Characterv2* npc = makeCharacter(QStringLiteral("Innkeeper"), &campaign, &factory);
    const QString playerKey = QString::fromLatin1(TableCampaignLink::PLAYER_KEY);

    TableServer server;
    TableCampaignLink link(&server);
    link.setCampaign(&campaign);

    // Exactly the three PCs, in campaign order, with their parties
    const QList<TablePcEntry> pcs = server.pcs();
    const bool listOk = (pcs.count() == 3) && server.isJoinable() &&
                        (pcs.value(0).id == aria->getID()) && (pcs.value(0).party == QStringLiteral("Day")) &&
                        (pcs.value(1).id == bram->getID()) && (pcs.value(2).id == cass->getID()) && (pcs.value(2).party == QStringLiteral("Night"));
    if(!listOk)
        problems << QStringLiteral("PC list (%1 entries)").arg(pcs.count());
    for(const TablePcEntry& entry : pcs)
    {
        if(entry.id == npc->getID())
            problems << QStringLiteral("NPC listed");
    }

    // Join stores the player; the same name again doesn't make the campaign dirty
    int dirtyCount = 0;
    QObject::connect(&campaign, &CampaignObjectBase::dirty, &campaign, [&dirtyCount]() { ++dirtyCount; });
    link.handlePlayerJoined(QStringLiteral("v1"), aria->getID(), QStringLiteral("Sam"));
    if((aria->getStringValue(playerKey) != QStringLiteral("Sam")) || (dirtyCount == 0))
        problems << QStringLiteral("join did not store the player");
    const int dirtyAfterJoin = dirtyCount;
    link.handlePlayerJoined(QStringLiteral("v1"), aria->getID(), QStringLiteral("Sam"));
    if(dirtyCount != dirtyAfterJoin)
        problems << QStringLiteral("unchanged player made the campaign dirty");
    const auto storedIn = [&server](const QUuid& id) {
        for(const TablePcEntry& entry : server.pcs())
        {
            if(entry.id == id)
                return entry.player;
        }
        return QString();
    };
    if(!waitUntil([&storedIn, aria]() { return storedIn(aria->getID()) == QStringLiteral("Sam"); }))
        problems << QStringLiteral("stored player not re-sent");

    // NPCs and templates without "player" are left alone
    link.handlePlayerJoined(QStringLiteral("v2"), npc->getID(), QStringLiteral("Kim"));
    link.handlePlayerJoined(QStringLiteral("v3"), cass->getID(), QStringLiteral("Lee"));
    if(!npc->getStringValue(playerKey).isEmpty() || cass->getStringValue(playerKey) == QStringLiteral("Lee"))
        problems << QStringLiteral("wrote a player it should not");

    // Forget clears it
    link.handlePlayerForgotten(aria->getID());
    if(!aria->getStringValue(playerKey).isEmpty())
        problems << QStringLiteral("forget did not clear the player");

    // Renaming a PC re-sends the list
    bram->setName(QStringLiteral("Bram the Bold"));
    const bool renamed = waitUntil([&server, bram]() {
        for(const TablePcEntry& entry : server.pcs())
        {
            if((entry.id == bram->getID()) && (entry.name == QStringLiteral("Bram the Bold")))
                return true;
        }
        return false;
    });
    if(!renamed)
        problems << QStringLiteral("rename not re-sent");

    // Campaign closed
    link.setCampaign(nullptr);
    if(server.isJoinable() || !server.pcs().isEmpty())
        problems << QStringLiteral("closing did not close joining");

    addResult(QStringLiteral("table_campaign_link"), problems.isEmpty(), problems.join(QStringLiteral("; ")));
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
