#ifndef TABLEPROTOCOL_H
#define TABLEPROTOCOL_H

#include <QByteArray>
#include <QColor>
#include <QPointF>
#include <QString>

// Viewer interaction protocol, version 1 (dev/specs/viewer-interaction.md, "Protocol").
// JSON text messages between the viewer page and DMHelper. This class only parses,
// validates and builds messages: it has no network code, so any transport (the LAN
// table server today, a relay later) can carry the same messages.

enum TableMessageType
{
    TableMessageType_Unknown = 0,
    TableMessageType_Hello,
    TableMessageType_Welcome,
    TableMessageType_Capabilities,
    TableMessageType_Ping,
    TableMessageType_ReconnectVideo,
    TableMessageType_Removed
    // Reserved for later stages: join, identity (2), stroke (3), scene, moveToken, moveResult (4)
};

struct TableCapabilities
{
    bool ping = false;
};

struct TableMessage
{
    TableMessageType type = TableMessageType_Unknown;
    bool valid = false;         // false: the message must be dropped (see error)
    QString error;
    QString typeName;           // the "type" text as received
    // hello
    QString client;
    QString viewerToken;
    // ping (0-1 over the video frame)
    QPointF point;
    // welcome
    QString viewerId;
    QColor colour;
    // welcome, capabilities
    TableCapabilities capabilities;
    // removed
    QString reason;
};

class TableProtocol
{
public:
    static constexpr int PROTOCOL_VERSION = 1;
    static constexpr int MAX_MESSAGE_BYTES = 4096;

    // Parses one message. An unknown "type" gives a valid message of TableMessageType_Unknown,
    // so newer pages can talk to an older DMHelper; anything malformed gives valid == false.
    static TableMessage parse(const QByteArray& data);

    static QByteArray buildHello(const QString& client);
    static QByteArray buildWelcome(const QString& viewerId, const QColor& colour, const TableCapabilities& capabilities);
    static QByteArray buildCapabilities(const TableCapabilities& capabilities);
    static QByteArray buildPing(const QPointF& point);
    static QByteArray buildReconnectVideo();
    static QByteArray buildRemoved(const QString& reason);
};

// Token bucket: at most `burst` events at once, refilled at `ratePerSecond`.
class TableRateLimiter
{
public:
    TableRateLimiter(int ratePerSecond, int burst);

    // Takes one token if available. nowMs is a steady clock in milliseconds.
    bool tryTake(qint64 nowMs);

private:
    double _ratePerMs;
    double _capacity;
    double _tokens;
    qint64 _lastMs;
    bool _started;
};

// The colours handed to viewers in order of joining (reused after the last one).
class TableViewerPalette
{
public:
    static int count();
    static QColor colour(int index);
};

#endif // TABLEPROTOCOL_H
