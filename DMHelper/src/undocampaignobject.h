#ifndef UNDOCAMPAIGNOBJECT_H
#define UNDOCAMPAIGNOBJECT_H

#include "campaignobjectbase.h"
#include <QUndoCommand>
#include <QPointer>
#include <QUuid>
#include <QVariant>
#include <functional>

// Undo steps for campaign entries: the campaign tree (add, delete, move) and single values of an entry (name, icon).
// Steps find their entries by id when they run, so they work after the entry was deleted and restored in between.
// An entry that can't be found any more makes the step obsolete (it leaves the history).

// What the campaign tree steps need from the main window
class UndoTreeTarget
{
public:
    virtual ~UndoTreeTarget() = default;

    // Before an entry leaves the tree: stop publishing it, close it in the pane that shows it and drop it (and the
    // entries below it) from the back/forward history
    virtual void releaseTreeObject(CampaignObjectBase* object) = 0;

    // After the tree changed: rebuild the tree, select the given entry (if any) and give the tree the focus, so the
    // next Undo acts on the tree again
    virtual void showTreeChange(const QUuid& selectId) = 0;
};

// One value of an entry: the setter is called with the new value on redo (also when pushed) and the old value on undo.
// campaign is where the entry is looked up (the entry itself works too: getObjectById finds the object it's called on).
// A mergeable step takes in the next one of the same entry and text within UndoSupport::MERGE_WINDOW_MS (a slider).
class UndoObjectValue : public QUndoCommand
{
public:
    using Setter = std::function<void(CampaignObjectBase*, const QVariant&)>;

    UndoObjectValue(CampaignObjectBase* campaign, const QUuid& objectId, const QString& text, Setter setter, const QVariant& oldValue, const QVariant& newValue);

    void setMergeable(bool mergeable);

    virtual void undo() override;
    virtual void redo() override;
    virtual int id() const override;
    virtual bool mergeWith(const QUndoCommand* other) override;

private:
    void apply(const QVariant& value);

    QPointer<CampaignObjectBase> _campaign;
    QUuid _objectId;
    Setter _setter;
    QVariant _oldValue;
    QVariant _newValue;
    bool _mergeable;
    qint64 _timestamp;      // when it was recorded (ms), for merging
};

// Adds an entry to the tree or deletes it (with the entries below it). A deleted entry is kept, detached from the
// campaign, while the step can be undone, so undo puts back the very same entry at the same place. The step deletes
// the entry when it leaves the history while the entry is detached.
class UndoTreeAttach : public QUndoCommand
{
public:
    enum Mode
    {
        Mode_Add,       // object is new (not in the campaign yet): redo adds it below parentObject
        Mode_Remove     // object is in the campaign: redo deletes it
    };

    UndoTreeAttach(CampaignObjectBase* campaign, UndoTreeTarget* target, CampaignObjectBase* object, CampaignObjectBase* parentObject, Mode mode);
    virtual ~UndoTreeAttach() override;

    virtual void undo() override;
    virtual void redo() override;

private:
    void attach();
    void detach();

    QPointer<CampaignObjectBase> _campaign;
    UndoTreeTarget* _target;
    Mode _mode;
    QUuid _objectId;
    QUuid _parentId;
    int _row;
    CampaignObjectBase* _detached; // owned while detached
};

// Moves an entry in the tree (drag and drop). Pushed after the move happened: the first redo does nothing.
class UndoTreeMove : public QUndoCommand
{
public:
    UndoTreeMove(CampaignObjectBase* campaign, UndoTreeTarget* target, CampaignObjectBase* object, const QUuid& oldParentId, int oldRow);

    virtual void undo() override;
    virtual void redo() override;

private:
    void moveTo(const QUuid& parentId, int row);

    QPointer<CampaignObjectBase> _campaign;
    UndoTreeTarget* _target;
    QUuid _objectId;
    QUuid _oldParentId;
    int _oldRow;
    QUuid _newParentId;
    int _newRow;
    bool _moved;
};

#endif // UNDOCAMPAIGNOBJECT_H
