#include "campaigntreeactivestack.h"
#include <QDebug>

//#define DEBUG_ACTIVE_STACK

bool CampaignTreeActiveStack::Entry::operator==(const Entry& other) const
{
    return (type == other.type) && (id == other.id) && (monster == other.monster);
}

CampaignTreeActiveStack::CampaignTreeActiveStack(QObject *parent) :
    QObject{parent},
    _activeStack(),
    _index(-1),
    _navigating(false),
    _showableCheck()
{
}

void CampaignTreeActiveStack::setShowableCheck(std::function<bool(const Entry&)> check)
{
    _showableCheck = check;
    checkAvailable();
}

bool CampaignTreeActiveStack::isNavigating() const
{
    return _navigating;
}

void CampaignTreeActiveStack::backwards()
{
    step(-1);
}

void CampaignTreeActiveStack::forwards()
{
    step(1);
}

void CampaignTreeActiveStack::push(const QUuid& uuid)
{
    if(uuid.isNull())
        return;

    Entry entry;
    entry.type = EntryType_Object;
    entry.id = uuid;
    pushEntry(entry);
}

void CampaignTreeActiveStack::pushMonster(const QString& monsterClass)
{
    if(monsterClass.isEmpty())
        return;

    Entry entry;
    entry.type = EntryType_Monster;
    entry.monster = monsterClass;
    pushEntry(entry);
}

void CampaignTreeActiveStack::removeObjects(const QSet<QUuid>& ids)
{
    if(ids.isEmpty())
        return;

    // Drop the entries, keeping the current position on the nearest earlier entry that stays
    QList<Entry> remaining;
    int newIndex = -1;
    for(int i = 0; i < _activeStack.count(); ++i)
    {
        const Entry& entry = _activeStack.at(i);
        const bool removed = (entry.type == EntryType_Object) && (ids.contains(entry.id));
        // Two equal entries side by side after a removal collapse into one
        if((!removed) && ((remaining.isEmpty()) || (!(remaining.last() == entry))))
            remaining.append(entry);
        if(i <= _index)
            newIndex = remaining.count() - 1;
    }

    _activeStack = remaining;
    _index = _activeStack.isEmpty() ? -1 : qMax(0, newIndex);
    checkAvailable();
}

void CampaignTreeActiveStack::clear()
{
#ifdef DEBUG_ACTIVE_STACK
    qDebug() << "[CampaignTreeActiveStack] Clearing stack";
#endif
    _index = -1;
    _activeStack.clear();
    checkAvailable();
}

void CampaignTreeActiveStack::refresh()
{
    checkAvailable();
}

void CampaignTreeActiveStack::pushEntry(const Entry& entry)
{
    // Showing the entry being navigated to selects it again; that is not a new entry
    if(_navigating)
        return;

    // Don't do anything if the push is the current entry
    if((_index >= 0) && (_index < _activeStack.count()) && (_activeStack.at(_index) == entry))
        return;

    // Remove all "future" entries
    while(_index < _activeStack.count() - 1)
        _activeStack.removeLast();

#ifdef DEBUG_ACTIVE_STACK
    qDebug() << "[CampaignTreeActiveStack] Pushing entry " << entry.id << entry.monster << " to index " << _index + 1;
#endif
    _activeStack.append(entry);
    ++_index;
    checkAvailable();
}

void CampaignTreeActiveStack::step(int direction)
{
    if(_navigating)
        return;

    const int target = findShowable(_index + direction, direction);
    if(target < 0)
        return;

#ifdef DEBUG_ACTIVE_STACK
    qDebug() << "[CampaignTreeActiveStack] Moving to index " << target << " of " << _activeStack.count();
#endif
    _index = target;
    const Entry entry = _activeStack.at(_index);

    _navigating = true;
    if(entry.type == EntryType_Monster)
        emit activateMonster(entry.monster);
    else
        emit activateItem(entry.id);
    _navigating = false;

    checkAvailable();
}

int CampaignTreeActiveStack::findShowable(int from, int direction) const
{
    for(int i = from; (i >= 0) && (i < _activeStack.count()); i += direction)
    {
        if(isShowable(_activeStack.at(i)))
            return i;
    }

    return -1;
}

bool CampaignTreeActiveStack::isShowable(const Entry& entry) const
{
    return _showableCheck ? _showableCheck(entry) : true;
}

void CampaignTreeActiveStack::checkAvailable()
{
    const bool validIndex = (_index >= 0) && (_index < _activeStack.count());
    emit backwardsAvailable((validIndex) && (findShowable(_index - 1, -1) >= 0));
    emit forwardsAvailable((validIndex) && (findShowable(_index + 1, 1) >= 0));
}
