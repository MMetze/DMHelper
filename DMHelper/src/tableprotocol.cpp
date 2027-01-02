#include "tableprotocol.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <cmath>

const char* const TableProtocol::REASON_TAKEN = "taken";
const char* const TableProtocol::REASON_UNKNOWN_PC = "unknownPc";
const char* const TableProtocol::REASON_FORGOTTEN = "forgotten";
const char* const TableProtocol::REASON_NO_CAMPAIGN = "noCampaign";
const char* const TableProtocol::REASON_LEFT = "left";

namespace
{
const char* const KEY_VERSION = "v";
const char* const KEY_TYPE = "type";
const char* const KEY_CLIENT = "client";
const char* const KEY_VIEWER_TOKEN = "viewerToken";
const char* const KEY_VIEWER_ID = "viewerId";
const char* const KEY_COLOUR = "colour";
const char* const KEY_CAPABILITIES = "capabilities";
const char* const KEY_PING = "ping";
const char* const KEY_X = "x";
const char* const KEY_Y = "y";
const char* const KEY_REASON = "reason";
const char* const KEY_JOINABLE = "joinable";
const char* const KEY_NAME = "name";
const char* const KEY_PC_ID = "pcId";
const char* const KEY_PC_NAME = "pcName";
const char* const KEY_LIST = "list";
const char* const KEY_ID = "id";
const char* const KEY_PARTY = "party";
const char* const KEY_PLAYER = "player";
const char* const KEY_PLAYED_BY = "playedBy";
const char* const KEY_STATE = "state";

const char* const TYPE_HELLO = "hello";
const char* const TYPE_WELCOME = "welcome";
const char* const TYPE_CAPABILITIES = "capabilities";
const char* const TYPE_PING = "ping";
const char* const TYPE_RECONNECT_VIDEO = "reconnectVideo";
const char* const TYPE_REMOVED = "removed";
const char* const TYPE_JOIN = "join";
const char* const TYPE_LEAVE = "leave";
const char* const TYPE_PCS = "pcs";
const char* const TYPE_IDENTITY = "identity";

const char* const STATE_NONE = "none";
const char* const STATE_JOINED = "joined";

// Longest client, token, id or reason text accepted from a message
constexpr int MAX_TEXT_LENGTH = 200;
constexpr double MS_PER_SECOND = 1000.0;

// Distinct on a map and on each other; the same order on every share
const QColor PALETTE[] = {
    QColor(0xE6, 0x39, 0x46),   // red
    QColor(0x2A, 0x9D, 0xF4),   // blue
    QColor(0xF4, 0xC4, 0x30),   // yellow
    QColor(0x2E, 0xC4, 0x6E),   // green
    QColor(0xB5, 0x5C, 0xE8),   // purple
    QColor(0xFF, 0x8C, 0x1A),   // orange
    QColor(0x1E, 0xD6, 0xD6),   // cyan
    QColor(0xFF, 0x6F, 0xB5)    // pink
};
constexpr int PALETTE_COUNT = static_cast<int>(sizeof(PALETTE) / sizeof(PALETTE[0]));

QJsonObject baseObject(const char* type)
{
    QJsonObject object;
    object.insert(QLatin1String(KEY_VERSION), TableProtocol::PROTOCOL_VERSION);
    object.insert(QLatin1String(KEY_TYPE), QLatin1String(type));
    return object;
}

QByteArray toBytes(const QJsonObject& object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

QJsonObject capabilitiesObject(const TableCapabilities& capabilities)
{
    QJsonObject object;
    object.insert(QLatin1String(KEY_PING), capabilities.ping);
    return object;
}

TableCapabilities readCapabilities(const QJsonObject& object)
{
    TableCapabilities capabilities;
    capabilities.ping = object.value(QLatin1String(KEY_PING)).toBool();
    return capabilities;
}

TableMessage invalid(const QString& error)
{
    TableMessage message;
    message.valid = false;
    message.error = error;
    return message;
}

bool readText(const QJsonObject& object, const char* key, QString& result)
{
    const QJsonValue value = object.value(QLatin1String(key));
    if(value.isUndefined() || value.isNull())
        return true;
    if((!value.isString()) || (value.toString().length() > MAX_TEXT_LENGTH))
        return false;
    result = value.toString();
    return true;
}

bool readUnitCoordinate(const QJsonObject& object, const char* key, qreal& result)
{
    const QJsonValue value = object.value(QLatin1String(key));
    if(!value.isDouble())
        return false;
    const double number = value.toDouble();
    if((!std::isfinite(number)) || (number < 0.0) || (number > 1.0))
        return false;
    result = number;
    return true;
}

// A UUID in text, with or without braces; empty or missing gives a null id
bool readUuid(const QJsonObject& object, const char* key, QUuid& result)
{
    QString text;
    if(!readText(object, key, text))
        return false;
    if(text.isEmpty())
    {
        result = QUuid();
        return true;
    }
    result = QUuid::fromString(text);
    return !result.isNull();
}

QString uuidText(const QUuid& id)
{
    return id.isNull() ? QString() : id.toString(QUuid::WithoutBraces);
}

TablePcEntry readPcEntry(const QJsonObject& object)
{
    TablePcEntry entry;
    readUuid(object, KEY_ID, entry.id);
    readText(object, KEY_NAME, entry.name);
    readText(object, KEY_PARTY, entry.party);
    readText(object, KEY_PLAYER, entry.player);
    readText(object, KEY_PLAYED_BY, entry.playedBy);
    return entry;
}
}

QString TableProtocol::cleanPlayerName(const QString& name)
{
    const QString trimmed = name.trimmed();
    if((trimmed.isEmpty()) || (trimmed.length() > MAX_PLAYER_NAME_LENGTH))
        return QString();

    for(const QChar ch : trimmed)
    {
        // Control and invisible formatting characters (for example text direction overrides)
        if((ch.category() == QChar::Other_Control) || (ch.category() == QChar::Other_Format) ||
           (ch == QChar::LineSeparator) || (ch == QChar::ParagraphSeparator))
            return QString();
    }

    return trimmed;
}

TableMessage TableProtocol::parse(const QByteArray& data)
{
    if(data.size() > MAX_MESSAGE_BYTES)
        return invalid(QStringLiteral("message too large"));

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if(parseError.error != QJsonParseError::NoError)
        return invalid(QStringLiteral("not JSON: ") + parseError.errorString());
    if(!document.isObject())
        return invalid(QStringLiteral("not a JSON object"));

    const QJsonObject object = document.object();
    const QJsonValue version = object.value(QLatin1String(KEY_VERSION));
    if((!version.isDouble()) || (version.toInt() != PROTOCOL_VERSION))
        return invalid(QStringLiteral("unsupported protocol version"));

    const QJsonValue typeValue = object.value(QLatin1String(KEY_TYPE));
    if(!typeValue.isString())
        return invalid(QStringLiteral("missing type"));

    TableMessage message;
    message.typeName = typeValue.toString().left(MAX_TEXT_LENGTH);
    message.valid = true;

    if(message.typeName == QLatin1String(TYPE_HELLO))
    {
        message.type = TableMessageType_Hello;
        if((!readText(object, KEY_CLIENT, message.client)) || (!readText(object, KEY_VIEWER_TOKEN, message.viewerToken)))
            return invalid(QStringLiteral("bad hello text"));
    }
    else if(message.typeName == QLatin1String(TYPE_PING))
    {
        message.type = TableMessageType_Ping;
        qreal x = 0.0;
        qreal y = 0.0;
        if((!readUnitCoordinate(object, KEY_X, x)) || (!readUnitCoordinate(object, KEY_Y, y)))
            return invalid(QStringLiteral("ping coordinates must be numbers from 0 to 1"));
        message.point = QPointF(x, y);
    }
    else if(message.typeName == QLatin1String(TYPE_WELCOME))
    {
        message.type = TableMessageType_Welcome;
        QString colourText;
        if((!readText(object, KEY_VIEWER_ID, message.viewerId)) || (!readText(object, KEY_COLOUR, colourText)))
            return invalid(QStringLiteral("bad welcome text"));
        message.colour = QColor::fromString(colourText);
        message.capabilities = readCapabilities(object.value(QLatin1String(KEY_CAPABILITIES)).toObject());
        message.joinable = object.value(QLatin1String(KEY_JOINABLE)).toBool();
    }
    else if(message.typeName == QLatin1String(TYPE_JOIN))
    {
        message.type = TableMessageType_Join;
        QString rawName;
        if(!readText(object, KEY_NAME, rawName))
            return invalid(QStringLiteral("bad join name"));
        message.name = cleanPlayerName(rawName);
        if(message.name.isEmpty())
            return invalid(QStringLiteral("a player name must be 1 to 32 characters, without control characters"));
        if((!readUuid(object, KEY_PC_ID, message.pcId)) || (message.pcId.isNull()))
            return invalid(QStringLiteral("join needs the id of a PC"));
    }
    else if(message.typeName == QLatin1String(TYPE_LEAVE))
    {
        message.type = TableMessageType_Leave;
    }
    else if(message.typeName == QLatin1String(TYPE_PCS))
    {
        message.type = TableMessageType_Pcs;
        message.joinable = object.value(QLatin1String(KEY_JOINABLE)).toBool();
        const QJsonArray list = object.value(QLatin1String(KEY_LIST)).toArray();
        for(const QJsonValue& value : list)
        {
            if(message.pcs.count() >= MAX_PC_ENTRIES)
                break;
            message.pcs.append(readPcEntry(value.toObject()));
        }
    }
    else if(message.typeName == QLatin1String(TYPE_IDENTITY))
    {
        message.type = TableMessageType_Identity;
        QString stateText;
        QString colourText;
        readText(object, KEY_STATE, stateText);
        message.identity.state = (stateText == QLatin1String(STATE_JOINED)) ? TableIdentityState_Joined : TableIdentityState_None;
        readText(object, KEY_NAME, message.identity.name);
        readUuid(object, KEY_PC_ID, message.identity.pcId);
        readText(object, KEY_PC_NAME, message.identity.pcName);
        readText(object, KEY_COLOUR, colourText);
        message.identity.colour = QColor::fromString(colourText);
        readText(object, KEY_REASON, message.identity.reason);
    }
    else if(message.typeName == QLatin1String(TYPE_CAPABILITIES))
    {
        message.type = TableMessageType_Capabilities;
        message.capabilities = readCapabilities(object);
    }
    else if(message.typeName == QLatin1String(TYPE_RECONNECT_VIDEO))
    {
        message.type = TableMessageType_ReconnectVideo;
    }
    else if(message.typeName == QLatin1String(TYPE_REMOVED))
    {
        message.type = TableMessageType_Removed;
        if(!readText(object, KEY_REASON, message.reason))
            return invalid(QStringLiteral("bad removed text"));
    }
    else
    {
        message.type = TableMessageType_Unknown;
    }

    return message;
}

QByteArray TableProtocol::buildHello(const QString& client)
{
    QJsonObject object = baseObject(TYPE_HELLO);
    object.insert(QLatin1String(KEY_CLIENT), client);
    return toBytes(object);
}

QByteArray TableProtocol::buildWelcome(const QString& viewerId, const QColor& colour, const TableCapabilities& capabilities, bool joinable)
{
    QJsonObject object = baseObject(TYPE_WELCOME);
    object.insert(QLatin1String(KEY_VIEWER_ID), viewerId);
    object.insert(QLatin1String(KEY_COLOUR), colour.name(QColor::HexRgb));
    object.insert(QLatin1String(KEY_CAPABILITIES), capabilitiesObject(capabilities));
    object.insert(QLatin1String(KEY_JOINABLE), joinable);
    return toBytes(object);
}

QByteArray TableProtocol::buildJoin(const QString& name, const QUuid& pcId)
{
    QJsonObject object = baseObject(TYPE_JOIN);
    object.insert(QLatin1String(KEY_NAME), name);
    object.insert(QLatin1String(KEY_PC_ID), uuidText(pcId));
    return toBytes(object);
}

QByteArray TableProtocol::buildLeave()
{
    return toBytes(baseObject(TYPE_LEAVE));
}

QByteArray TableProtocol::buildPcs(const QList<TablePcEntry>& pcs, bool joinable)
{
    QJsonArray list;
    for(const TablePcEntry& entry : pcs)
    {
        if(list.count() >= MAX_PC_ENTRIES)
            break;
        QJsonObject pc;
        pc.insert(QLatin1String(KEY_ID), uuidText(entry.id));
        pc.insert(QLatin1String(KEY_NAME), entry.name);
        pc.insert(QLatin1String(KEY_PARTY), entry.party);
        pc.insert(QLatin1String(KEY_PLAYER), entry.player);
        pc.insert(QLatin1String(KEY_PLAYED_BY), entry.playedBy);
        list.append(pc);
    }

    QJsonObject object = baseObject(TYPE_PCS);
    object.insert(QLatin1String(KEY_LIST), list);
    object.insert(QLatin1String(KEY_JOINABLE), joinable);
    return toBytes(object);
}

QByteArray TableProtocol::buildIdentity(const TableIdentity& identity)
{
    QJsonObject object = baseObject(TYPE_IDENTITY);
    object.insert(QLatin1String(KEY_STATE), QLatin1String(identity.state == TableIdentityState_Joined ? STATE_JOINED : STATE_NONE));
    object.insert(QLatin1String(KEY_NAME), identity.name);
    object.insert(QLatin1String(KEY_PC_ID), uuidText(identity.pcId));
    object.insert(QLatin1String(KEY_PC_NAME), identity.pcName);
    object.insert(QLatin1String(KEY_COLOUR), identity.colour.isValid() ? identity.colour.name(QColor::HexRgb) : QString());
    object.insert(QLatin1String(KEY_REASON), identity.reason);
    return toBytes(object);
}

QByteArray TableProtocol::buildCapabilities(const TableCapabilities& capabilities)
{
    QJsonObject object = baseObject(TYPE_CAPABILITIES);
    object.insert(QLatin1String(KEY_PING), capabilities.ping);
    return toBytes(object);
}

QByteArray TableProtocol::buildPing(const QPointF& point)
{
    QJsonObject object = baseObject(TYPE_PING);
    object.insert(QLatin1String(KEY_X), point.x());
    object.insert(QLatin1String(KEY_Y), point.y());
    return toBytes(object);
}

QByteArray TableProtocol::buildReconnectVideo()
{
    return toBytes(baseObject(TYPE_RECONNECT_VIDEO));
}

QByteArray TableProtocol::buildRemoved(const QString& reason)
{
    QJsonObject object = baseObject(TYPE_REMOVED);
    object.insert(QLatin1String(KEY_REASON), reason);
    return toBytes(object);
}

TableRateLimiter::TableRateLimiter(int ratePerSecond, int burst) :
    _ratePerMs(static_cast<double>(ratePerSecond) / MS_PER_SECOND),
    _capacity(static_cast<double>(burst)),
    _tokens(static_cast<double>(burst)),
    _lastMs(0),
    _started(false)
{
}

bool TableRateLimiter::tryTake(qint64 nowMs)
{
    if(_started)
    {
        const qint64 elapsed = qMax<qint64>(0, nowMs - _lastMs);
        _tokens = qMin(_capacity, _tokens + (static_cast<double>(elapsed) * _ratePerMs));
    }
    _started = true;
    _lastMs = nowMs;

    if(_tokens < 1.0)
        return false;

    _tokens -= 1.0;
    return true;
}

int TableViewerPalette::count()
{
    return PALETTE_COUNT;
}

QColor TableViewerPalette::colour(int index)
{
    if(index < 0)
        index = 0;
    return PALETTE[index % PALETTE_COUNT];
}
