#ifndef TABLEPROTOCOL_H
#define TABLEPROTOCOL_H

#include <QByteArray>
#include <QColor>
#include <QList>
#include <QPointF>
#include <QString>
#include <QUuid>

// Viewer interaction protocol, version 1 (dev/specs/viewer-interaction.md, "Protocol";
// stage 2 additions in dev/specs/viewer-identity.md). JSON text messages between the viewer
// page and DMHelper. This class only parses, validates and builds messages: it has no network
// code, so any transport (the LAN table server today, a relay later) can carry the same messages.

enum TableMessageType
{
    TableMessageType_Unknown = 0,
    TableMessageType_Hello,
    TableMessageType_Welcome,
    TableMessageType_Capabilities,
    TableMessageType_Ping,
    TableMessageType_ReconnectVideo,
    TableMessageType_Removed,
    TableMessageType_Join,          // stage 2: page asks to play a PC
    TableMessageType_Leave,         // stage 2: page goes back to watching
    TableMessageType_Pcs,           // stage 2: the campaign's PCs
    TableMessageType_Identity       // stage 2: who this viewer is
    // Reserved for later stages: stroke (3), scene, moveToken, moveResult (4)
};

enum TableIdentityState
{
    TableIdentityState_None = 0,    // watching, not a player
    TableIdentityState_Joined
};

struct TableCapabilities
{
    bool ping = false;
};

// One PC offered to joining players
struct TablePcEntry
{
    QUuid id;
    QString name;
    QString party;
    QString player;     // the player stored with the character (may be empty)
    QString playedBy;   // the connected viewer playing it now (empty when free)
};

struct TableIdentity
{
    TableIdentityState state = TableIdentityState_None;
    QString name;
    QUuid pcId;
    QString pcName;
    QColor colour;
    QString reason;     // TableProtocol::REASON_* or empty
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
    // welcome, pcs (stage 2)
    bool joinable = false;
    // join (stage 2): name already trimmed and checked
    QString name;
    QUuid pcId;
    // pcs, identity (stage 2; parsed for tests and future clients)
    QList<TablePcEntry> pcs;
    TableIdentity identity;
};

class TableProtocol
{
public:
    static constexpr int PROTOCOL_VERSION = 1;
    static constexpr int MAX_MESSAGE_BYTES = 4096;
    static constexpr int MAX_PLAYER_NAME_LENGTH = 32;
    static constexpr int MAX_PC_ENTRIES = 64;

    // identity reasons
    static const char* const REASON_TAKEN;
    static const char* const REASON_UNKNOWN_PC;
    static const char* const REASON_FORGOTTEN;
    static const char* const REASON_NO_CAMPAIGN;
    static const char* const REASON_LEFT;

    // Parses one message. An unknown "type" gives a valid message of TableMessageType_Unknown,
    // so newer pages can talk to an older DMHelper; anything malformed gives valid == false.
    static TableMessage parse(const QByteArray& data);

    // A player name trimmed; empty if it is not 1-32 characters or contains control characters
    static QString cleanPlayerName(const QString& name);

    static QByteArray buildHello(const QString& client);
    static QByteArray buildWelcome(const QString& viewerId, const QColor& colour, const TableCapabilities& capabilities, bool joinable = false);
    static QByteArray buildCapabilities(const TableCapabilities& capabilities);
    static QByteArray buildPing(const QPointF& point);
    static QByteArray buildReconnectVideo();
    static QByteArray buildRemoved(const QString& reason);
    static QByteArray buildJoin(const QString& name, const QUuid& pcId);
    static QByteArray buildLeave();
    // At most MAX_PC_ENTRIES are sent. joinable repeats welcome.joinable when it changes (campaign opened or closed).
    static QByteArray buildPcs(const QList<TablePcEntry>& pcs, bool joinable);
    static QByteArray buildIdentity(const TableIdentity& identity);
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
