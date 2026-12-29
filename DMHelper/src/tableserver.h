#ifndef TABLESERVER_H
#define TABLESERVER_H

#include "tableprotocol.h"
#include "tableplayerlist.h"
#include <QByteArray>
#include <QColor>
#include <QDateTime>
#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <functional>

class QTcpServer;
class QTcpSocket;
class QTimer;
class QWebSocket;
class QWebSocketServer;

// One HTTP request as the table server read it (headers keyed in lower case).
struct TableHttpRequest
{
    QByteArray method;
    QString path;               // without the query string
    QHash<QByteArray, QByteArray> headers;
    QByteArray body;
};

struct TableHttpResponse
{
    int status = 0;
    QList<QPair<QByteArray, QByteArray>> headers;
    QByteArray body;
};

// Handles the WHEP requests under /<path>/whep (filled by WhepProxy). respond must be
// called exactly once, now or later, on the GUI thread.
class ITableWhepHandler
{
public:
    virtual ~ITableWhepHandler() = default;
    virtual void handleWhep(const TableHttpRequest& request, std::function<void(const TableHttpResponse&)> respond) = 0;
};

// A viewer as the share panel shows it.
struct TableViewerInfo
{
    QString id;
    QColor colour;
    QString address;
    QString userAgent;
    QDateTime joined;
    bool hasVideo = false;      // a WHEP session is linked
    // Stage 2: set when the viewer joined as a player (pcId is null for anonymous viewers)
    QString name;
    QUuid pcId;
    QString pcName;
};

// Share on network's table server (dev/specs/viewer-interaction.md): one port on the LAN
// that serves the viewer page from qrc, carries one WebSocket per viewer and passes WHEP
// requests to the handler. Runs on the GUI thread's event loop and never blocks.
class TableServer : public QObject
{
    Q_OBJECT
public:
    static constexpr int DEFAULT_MAX_VIEWERS = 16;
    static constexpr int DEFAULT_HELLO_TIMEOUT_MS = 5000;
    static constexpr int PING_RATE_PER_SECOND = 2;
    static constexpr int PING_BURST = 2;
    static constexpr qint64 JOIN_MIN_INTERVAL_MS = 2000;   // one join per viewer per 2 s
    static const char* const VIEWER_HEADER;     // X-DMH-Viewer, sent by the page with WHEP requests

    explicit TableServer(QObject* parent = nullptr);
    virtual ~TableServer() override;

    bool listen(const QHostAddress& address, quint16 port, QString* errorMessage = nullptr);
    void close();
    bool isListening() const;
    quint16 port() const;

    // The URL path the page lives under ("table" → /table, /table/ws, /table/whep)
    void setPathName(const QString& pathName);
    QString pathName() const;
    void setWhepHandler(ITableWhepHandler* handler);
    // For tests
    void setMaxViewers(int maxViewers);
    void setHelloTimeoutMs(int timeoutMs);
    void setJoinIntervalMs(qint64 intervalMs);

    QList<TableViewerInfo> viewers() const;
    TableCapabilities capabilities() const;
    bool hasViewer(const QString& viewerId) const;
    QString whepSessionOf(const QString& viewerId) const;

    // Stage 2 (dev/specs/viewer-identity.md): the PCs players can join as. joinable false (no campaign open)
    // empties the list and makes every player anonymous.
    void setPcs(const QList<TablePcEntry>& pcs, bool joinable);
    QList<TablePcEntry> pcs() const;
    bool isJoinable() const;

    // Called by the WHEP handler: the viewer's video session (its upstream path), or none.
    void linkWhepSession(const QString& viewerId, const QString& sessionPath);
    void unlinkWhepSession(const QString& sessionPath);

public slots:
    void setCapabilities(const TableCapabilities& capabilities);
    void removeViewer(const QString& viewerId);
    void broadcastReconnectVideo();
    // The DM forgets a player: the viewer becomes anonymous and its page stops rejoining by itself
    void forgetPlayer(const QString& viewerId);

signals:
    void viewersChanged();
    // name is the player's name, empty for an anonymous viewer
    void pingRequested(const QString& viewerId, const QPointF& point, const QColor& colour, const QString& name);
    void playerJoined(const QString& viewerId, const QUuid& pcId, const QString& name);
    void playerForgotten(const QUuid& pcId);
    // The DM removed a viewer: its video session (if any) should be ended too.
    void viewerRemoved(const QString& viewerId, const QString& whepSessionPath);

private slots:
    void handleNewTcpConnection();
    void handleNewWebSocket();

private:
    struct Viewer
    {
        QString id;
        QColor colour;              // the PC's colour while joined, else anonymousColour
        QColor anonymousColour;
        QString address;
        QString userAgent;
        QDateTime joined;
        QString whepSession;
        bool helloReceived = false;
        QPointer<QWebSocket> socket;
        TableRateLimiter limiter = TableRateLimiter(PING_RATE_PER_SECOND, PING_BURST);
        qint64 lastJoinMs = -1;
    };
    struct DepartedViewer
    {
        QColor colour;              // the anonymous colour
        QString whepSession;
        qint64 leftMs = 0;
    };

    void readHttp(QTcpSocket* socket);
    void routeHttp(QTcpSocket* socket, const TableHttpRequest& request);
    void sendHttp(QTcpSocket* socket, const TableHttpResponse& response, bool headOnly = false);
    void sendResource(QTcpSocket* socket, const TableHttpRequest& request, const QString& resource, const QByteArray& contentType);
    bool originAllowed(const TableHttpRequest& request) const;
    void handleText(Viewer* viewer, const QString& text);
    void handleJoin(Viewer* viewer, const TableMessage& message);
    void handleLeave(Viewer* viewer);
    // Frees the viewer's PC (if any) and gives back its anonymous colour; true if it played a PC
    bool releasePlayer(Viewer* viewer);
    TableIdentity identityOf(const Viewer* viewer, const QString& reason) const;
    void sendIdentity(Viewer* viewer, const QString& reason);
    void broadcastPcs();
    void handleViewerGone(QWebSocket* socket);
    Viewer* viewerForSocket(QWebSocket* socket);
    void purgeDeparted();
    void logDropped(const QString& viewerId, const QString& why);

    QTcpServer* _tcpServer;
    QWebSocketServer* _webSocketServer;
    ITableWhepHandler* _whepHandler;
    QString _pathName;
    QList<Viewer*> _viewers;
    QHash<QString, DepartedViewer> _departed;
    TableCapabilities _capabilities;
    TablePlayerList _players;
    bool _joinable;
    int _maxViewers;
    int _helloTimeoutMs;
    qint64 _joinIntervalMs;
    int _nextViewerNumber;
    int _droppedCount;
};

#endif // TABLESERVER_H
