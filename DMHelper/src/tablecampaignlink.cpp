#include "tablecampaignlink.h"
#include "tableserver.h"
#include "campaign.h"
#include "characterv2.h"
#include "dmconstants.h"
#include "templatefactory.h"
#include <QTimer>
#include <QDebug>

const char* const TableCampaignLink::PLAYER_KEY = "player";

namespace
{
QString storedPlayer(const Characterv2* character)
{
    // Without a factory the template values can't be read safely
    if((!character) || (!character->getFactory()))
        return QString();
    return character->getStringValue(QString::fromLatin1(TableCampaignLink::PLAYER_KEY));
}

void collectFrom(CampaignObjectBase* object, QList<TablePcEntry>& result)
{
    if(!object)
        return;

    Characterv2* character = qobject_cast<Characterv2*>(object);
    if((character) && (character->isInParty()))
    {
        const CampaignObjectBase* party = character->getParentByType(DMHelper::CampaignType_Party);
        TablePcEntry entry;
        entry.id = character->getID();
        entry.name = character->getName();
        entry.party = party ? party->getName() : QString();
        entry.player = storedPlayer(character);
        result.append(entry);
    }

    for(CampaignObjectBase* child : object->getChildObjects())
        collectFrom(child, result);
}

bool samePcs(const QList<TablePcEntry>& first, const QList<TablePcEntry>& second)
{
    if(first.count() != second.count())
        return false;

    for(int i = 0; i < first.count(); ++i)
    {
        const TablePcEntry& a = first.at(i);
        const TablePcEntry& b = second.at(i);
        if((a.id != b.id) || (a.name != b.name) || (a.party != b.party) || (a.player != b.player))
            return false;
    }
    return true;
}
}

TableCampaignLink::TableCampaignLink(TableServer* server, QObject* parent) :
    QObject(parent),
    _server(server),
    _campaign(),
    _refreshTimer(new QTimer(this)),
    _lastSent(),
    _lastJoinable(false),
    _sentOnce(false),
    _missingPlayerLogged(false)
{
    _refreshTimer->setSingleShot(true);
    _refreshTimer->setInterval(REFRESH_DELAY_MS);
    connect(_refreshTimer, &QTimer::timeout, this, &TableCampaignLink::refresh);

    if(_server)
    {
        connect(_server, &TableServer::playerJoined, this, &TableCampaignLink::handlePlayerJoined);
        connect(_server, &TableServer::playerForgotten, this, &TableCampaignLink::handlePlayerForgotten);
    }
}

void TableCampaignLink::setCampaign(Campaign* campaign)
{
    if(_campaign == campaign)
        return;

    if(_campaign)
        disconnect(_campaign, nullptr, this, nullptr);

    _campaign = campaign;
    _missingPlayerLogged = false;

    // Child changes (characters added, moved, renamed or edited) reach the campaign as dirty/changed
    if(_campaign)
    {
        connect(_campaign, &CampaignObjectBase::dirty, this, &TableCampaignLink::scheduleRefresh);
        connect(_campaign, &CampaignObjectBase::changed, this, &TableCampaignLink::scheduleRefresh);
    }

    _refreshTimer->stop();
    refresh();
}

QList<TablePcEntry> TableCampaignLink::collectPcs(Campaign* campaign)
{
    QList<TablePcEntry> result;
    collectFrom(campaign, result);
    return result;
}

void TableCampaignLink::refresh()
{
    _refreshTimer->stop();
    if(!_server)
        return;

    const bool joinable = !_campaign.isNull();
    const QList<TablePcEntry> pcs = joinable ? collectPcs(_campaign) : QList<TablePcEntry>();
    if((_sentOnce) && (joinable == _lastJoinable) && (samePcs(pcs, _lastSent)))
        return;

    _server->setPcs(pcs, joinable);
    _lastSent = pcs;
    _lastJoinable = joinable;
    _sentOnce = true;
}

void TableCampaignLink::handlePlayerJoined(const QString& viewerId, const QUuid& pcId, const QString& name)
{
    Characterv2* character = pcById(pcId);
    if((!character) || (!canStorePlayer(character)))
        return;

    if(storedPlayer(character) == name)
        return;     // unchanged: the campaign doesn't become dirty

    qInfo() << "[TableCampaignLink] Viewer" << viewerId << "plays" << character->getName() << "- storing the player name";
    character->setStringValue(QString::fromLatin1(PLAYER_KEY), name);
}

void TableCampaignLink::handlePlayerForgotten(const QUuid& pcId)
{
    Characterv2* character = pcById(pcId);
    if((!character) || (!canStorePlayer(character)) || (storedPlayer(character).isEmpty()))
        return;

    qInfo() << "[TableCampaignLink] Clearing the player of" << character->getName();
    character->setStringValue(QString::fromLatin1(PLAYER_KEY), QString());
}

void TableCampaignLink::scheduleRefresh()
{
    // Coalesces bursts of changes; at most one rebuild per delay
    if(!_refreshTimer->isActive())
        _refreshTimer->start();
}

Characterv2* TableCampaignLink::pcById(const QUuid& pcId) const
{
    if((!_campaign) || (pcId.isNull()))
        return nullptr;

    Characterv2* character = qobject_cast<Characterv2*>(_campaign->getObjectById(pcId));
    return ((character) && (character->isInParty())) ? character : nullptr;
}

bool TableCampaignLink::canStorePlayer(const Characterv2* character)
{
    const TemplateFactory* factory = character ? character->getFactory() : nullptr;
    if((factory) && (factory->hasAttribute(QString::fromLatin1(PLAYER_KEY))))
        return true;

    if(!_missingPlayerLogged)
    {
        qInfo() << "[TableCampaignLink] This ruleset's character template has no \"player\" attribute: players can join, but their names are not stored with the characters";
        _missingPlayerLogged = true;
    }
    return false;
}
