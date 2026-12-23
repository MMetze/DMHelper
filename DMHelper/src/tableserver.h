#ifndef TABLESERVER_H
#define TABLESERVER_H

#include "tableprotocol.h"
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

    QList<TableViewerInfo> viewers() const;
    TableCapabilities capabilities() const;
    bool hasViewer(const QString& viewerId) const;
    QString whepSessionOf(const QString& viewerId) const;

    // Called by the WHEP handler: the viewer's video session (its upstream path), or none.
    void linkWhepSession(const QString& viewerId, const QString& sessionPath);
    void unlinkWhepSession(const QString& sessionPath);

public slots:
    void setCapabilities(const TableCapabilities& capabilities);
    void removeViewer(const QString& viewerId);
    void broadcastReconnectVideo();

signals:
    void viewersChanged();
    void pingRequested(const QString& viewerId, const QPointF& point, const QColor& colour);
    // The DM removed a viewer: its video session (if any) should be ended too.
    void viewerRemoved(const QString& viewerId, const QString& whepSessionPath);

private slots:
    void handleNewTcpConnection();
    void handleNewWebSocket();

private:
    struct Viewer
    {
        QString id;
        QColor colour;
        QString address;
        QString userAgent;
        QDateTime joined;
        QString whepSession;
        bool helloReceived = false;
        QPointer<QWebSocket> socket;
        TableRateLimiter limiter = TableRateLimiter(PING_RATE_PER_SECOND, PING_BURST);
    };
    struct DepartedViewer
    {
        QColor colour;
        QString whepSession;
        qint64 leftMs = 0;
    };

    void readHttp(QTcpSocket* socket);
    void routeHttp(QTcpSocket* socket, const TableHttpRequest& request);
    void sendHttp(QTcpSocket* socket, const TableHttpResponse& response, bool headOnly = false);
    void sendResource(QTcpSocket* socket, const TableHttpRequest& request, const QString& resource, const QByteArray& contentType);
    bool originAllowed(const TableHttpRequest& request) const;
    void handleText(Viewer* viewer, const QString& text);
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
    int _maxViewers;
    int _helloTimeoutMs;
    int _nextViewerNumber;
    int _droppedCount;
};

#endif // TABLESERVER_H
