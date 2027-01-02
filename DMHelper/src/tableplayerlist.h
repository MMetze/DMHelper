#ifndef TABLEPLAYERLIST_H
#define TABLEPLAYERLIST_H

#include "tableprotocol.h"
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUuid>

// The PCs offered to joining players and which connected viewer plays which PC
// (dev/specs/viewer-identity.md, D4-D6). Pure logic: no network or campaign types,
// so the table server and the smoke tests share the same rules.

enum TableJoinResult
{
    TableJoinResult_Ok = 0,
    TableJoinResult_Taken,      // another viewer plays this PC
    TableJoinResult_Unknown     // not in the PC list
};

class TablePlayerList
{
public:
    TablePlayerList();

    // Replaces the PC list (at most TableProtocol::MAX_PC_ENTRIES are kept). Claims on PCs still
    // listed are kept; the viewers whose PC disappeared are released and returned.
    QStringList setPcs(const QList<TablePcEntry>& pcs);

    // The PC list with playedBy filled in from the claims
    QList<TablePcEntry> entries() const;
    int count() const;
    bool hasPc(const QUuid& pcId) const;
    TablePcEntry pc(const QUuid& pcId) const;

    TableJoinResult canJoin(const QString& viewerId, const QUuid& pcId) const;
    // Claims the PC for the viewer, releasing the viewer's previous PC. Nothing changes unless the result is Ok.
    TableJoinResult claim(const QString& viewerId, const QUuid& pcId, const QString& name);
    // Frees the viewer's PC; returns it (null when the viewer played none)
    QUuid release(const QString& viewerId);

    QUuid pcOf(const QString& viewerId) const;
    QString nameOf(const QString& viewerId) const;
    // The viewer playing the PC, and its player name (empty when free)
    QString viewerOf(const QUuid& pcId) const;
    QString playerOf(const QUuid& pcId) const;

    // D5: the last PC if listed and free for the viewer, else the first free PC whose stored player
    // matches the name (ignoring case), else a null id.
    QUuid suggest(const QUuid& lastPcId, const QString& name, const QString& viewerId = QString()) const;

    // Position of the PC in the list, used to pick its colour; -1 when not listed
    int colourIndex(const QUuid& pcId) const;

private:
    struct Claim
    {
        QUuid pcId;
        QString name;
    };

    bool isFreeFor(const QUuid& pcId, const QString& viewerId) const;

    QList<TablePcEntry> _pcs;
    QHash<QString, Claim> _claims;    // by viewer id
};

#endif // TABLEPLAYERLIST_H
