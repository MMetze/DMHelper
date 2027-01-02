#include "tableplayerlist.h"

TablePlayerList::TablePlayerList() :
    _pcs(),
    _claims()
{
}

QStringList TablePlayerList::setPcs(const QList<TablePcEntry>& pcs)
{
    _pcs = pcs.mid(0, TableProtocol::MAX_PC_ENTRIES);
    for(TablePcEntry& entry : _pcs)
        entry.playedBy.clear();

    QStringList released;
    for(auto it = _claims.begin(); it != _claims.end(); )
    {
        if(hasPc(it.value().pcId))
        {
            ++it;
        }
        else
        {
            released.append(it.key());
            it = _claims.erase(it);
        }
    }

    return released;
}

QList<TablePcEntry> TablePlayerList::entries() const
{
    QList<TablePcEntry> result = _pcs;
    for(TablePcEntry& entry : result)
        entry.playedBy = playerOf(entry.id);
    return result;
}

int TablePlayerList::count() const
{
    return _pcs.count();
}

bool TablePlayerList::hasPc(const QUuid& pcId) const
{
    return colourIndex(pcId) >= 0;
}

TablePcEntry TablePlayerList::pc(const QUuid& pcId) const
{
    const int index = colourIndex(pcId);
    if(index < 0)
        return TablePcEntry();

    TablePcEntry entry = _pcs.at(index);
    entry.playedBy = playerOf(pcId);
    return entry;
}

TableJoinResult TablePlayerList::canJoin(const QString& viewerId, const QUuid& pcId) const
{
    if((pcId.isNull()) || (!hasPc(pcId)))
        return TableJoinResult_Unknown;

    return isFreeFor(pcId, viewerId) ? TableJoinResult_Ok : TableJoinResult_Taken;
}

TableJoinResult TablePlayerList::claim(const QString& viewerId, const QUuid& pcId, const QString& name)
{
    const TableJoinResult result = canJoin(viewerId, pcId);
    if(result == TableJoinResult_Ok)
        _claims.insert(viewerId, Claim{pcId, name});    // replaces the viewer's previous claim

    return result;
}

QUuid TablePlayerList::release(const QString& viewerId)
{
    return _claims.take(viewerId).pcId;
}

QUuid TablePlayerList::pcOf(const QString& viewerId) const
{
    return _claims.value(viewerId).pcId;
}

QString TablePlayerList::nameOf(const QString& viewerId) const
{
    return _claims.value(viewerId).name;
}

QString TablePlayerList::viewerOf(const QUuid& pcId) const
{
    if(pcId.isNull())
        return QString();

    for(auto it = _claims.cbegin(); it != _claims.cend(); ++it)
    {
        if(it.value().pcId == pcId)
            return it.key();
    }

    return QString();
}

QString TablePlayerList::playerOf(const QUuid& pcId) const
{
    const QString viewerId = viewerOf(pcId);
    return viewerId.isEmpty() ? QString() : _claims.value(viewerId).name;
}

QUuid TablePlayerList::suggest(const QUuid& lastPcId, const QString& name, const QString& viewerId) const
{
    if((!lastPcId.isNull()) && (hasPc(lastPcId)) && (isFreeFor(lastPcId, viewerId)))
        return lastPcId;

    const QString cleanName = name.trimmed();
    if(cleanName.isEmpty())
        return QUuid();

    for(const TablePcEntry& entry : _pcs)
    {
        if((entry.player.trimmed().compare(cleanName, Qt::CaseInsensitive) == 0) && (isFreeFor(entry.id, viewerId)))
            return entry.id;
    }

    return QUuid();
}

int TablePlayerList::colourIndex(const QUuid& pcId) const
{
    if(pcId.isNull())
        return -1;

    for(int i = 0; i < _pcs.count(); ++i)
    {
        if(_pcs.at(i).id == pcId)
            return i;
    }

    return -1;
}

bool TablePlayerList::isFreeFor(const QUuid& pcId, const QString& viewerId) const
{
    const QString owner = viewerOf(pcId);
    return (owner.isEmpty()) || ((!viewerId.isEmpty()) && (owner == viewerId));
}
