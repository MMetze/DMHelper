#ifndef TABLECAMPAIGNLINK_H
#define TABLECAMPAIGNLINK_H

#include "tableprotocol.h"
#include <QList>
#include <QObject>
#include <QPointer>
#include <QUuid>

class Campaign;
class Characterv2;
class TableServer;
class QTimer;

// Connects the open campaign to the table server (dev/specs/viewer-identity.md, D3/D4):
// hands the server the PCs of every party, re-sends them when the campaign changes, and
// stores a joining player's name in the PC's "player" value (cleared when the DM forgets them).
class TableCampaignLink : public QObject
{
    Q_OBJECT
public:
    static constexpr int REFRESH_DELAY_MS = 200;
    static const char* const PLAYER_KEY;

    explicit TableCampaignLink(TableServer* server, QObject* parent = nullptr);

    // nullptr when the campaign is closed: players become anonymous and joining is closed
    void setCampaign(Campaign* campaign);

    // Every Characterv2 inside any party, in campaign order, with its party and stored player
    static QList<TablePcEntry> collectPcs(Campaign* campaign);

public slots:
    // Rebuilds the PC list now and sends it if it changed
    void refresh();
    void handlePlayerJoined(const QString& viewerId, const QUuid& pcId, const QString& name);
    void handlePlayerForgotten(const QUuid& pcId);

private slots:
    void scheduleRefresh();

private:
    Characterv2* pcById(const QUuid& pcId) const;
    // False (logged once per campaign) when the PC's template has no "player" attribute
    bool canStorePlayer(const Characterv2* character);

    QPointer<TableServer> _server;
    QPointer<Campaign> _campaign;
    QTimer* _refreshTimer;
    QList<TablePcEntry> _lastSent;
    bool _lastJoinable;
    bool _sentOnce;
    bool _missingPlayerLogged;
};

#endif // TABLECAMPAIGNLINK_H
