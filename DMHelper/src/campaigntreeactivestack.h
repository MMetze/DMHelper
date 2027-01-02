#ifndef CAMPAIGNTREEACTIVESTACK_H
#define CAMPAIGNTREEACTIVESTACK_H

#include <QObject>
#include <QList>
#include <QSet>
#include <QString>
#include <QUuid>
#include <functional>

// The back/forward history, shared by both workspace modes: one list of the entries the DM opened, either campaign
// entries or bestiary monsters. Navigating steps over entries the current mode can't show (see setShowableCheck), and
// entries are removed from the list when they are deleted.
class CampaignTreeActiveStack : public QObject
{
    Q_OBJECT
public:
    enum EntryType
    {
        EntryType_Object = 0,
        EntryType_Monster
    };

    struct Entry
    {
        EntryType type = EntryType_Object;
        QUuid id;
        QString monster;

        bool operator==(const Entry& other) const;
    };

    explicit CampaignTreeActiveStack(QObject *parent = nullptr);

    // Decides whether an entry can be shown now (in the current mode). Entries it rejects are skipped when navigating.
    void setShowableCheck(std::function<bool(const Entry&)> check);

    // Whether the stack is activating an entry right now: anything that entry pushes is not a new entry
    bool isNavigating() const;

signals:
    void activateItem(const QUuid& uuid);
    void activateMonster(const QString& monsterClass);
    void backwardsAvailable(bool available);
    void forwardsAvailable(bool available);

public slots:
    void backwards();
    void forwards();
    void push(const QUuid& uuid);
    void pushMonster(const QString& monsterClass);
    // Removes every entry for these campaign entries (they are being deleted)
    void removeObjects(const QSet<QUuid>& ids);
    void clear();
    // The showable check gives different answers now (e.g. the mode changed): updates the button states
    void refresh();

protected:
    void pushEntry(const Entry& entry);
    void step(int direction);
    int findShowable(int from, int direction) const;
    bool isShowable(const Entry& entry) const;
    void checkAvailable();

    QList<Entry> _activeStack;
    int _index;
    bool _navigating;
    std::function<bool(const Entry&)> _showableCheck;
};

#endif // CAMPAIGNTREEACTIVESTACK_H
