#ifndef UNDOSUPPORT_H
#define UNDOSUPPORT_H

#include <functional>

class QObject;
class QUndoStack;
class QUndoCommand;

// Shared rules for every undo history (see dev/architecture/undo.md)
namespace UndoSupport
{
    // Steps kept in every undo history (user decision 2026-12-31)
    constexpr int HISTORY_LIMIT = 50;

    // Changes of the same field in quick succession (a spin box's arrows, typing) become one step when they are this
    // close together
    constexpr int MERGE_WINDOW_MS = 1500;

    // QUndoCommand::id of the steps that merge, one per kind so different kinds never merge
    enum MergeId
    {
        MergeId_BattleCombat = 1,
        MergeId_TemplateValue,
        MergeId_LayerProperties,
        MergeId_LayerSettings,
        MergeId_ObjectValue
    };

    // Set while an undo step runs (its undo or redo). Whatever changes then is part of that step, so nothing may add
    // another step meanwhile (see push).
    class Guard
    {
    public:
        Guard();
        ~Guard();

        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;

        static bool isActive();
    };

    // A new, empty undo history with the standard limit
    QUndoStack* createStack(QObject* parent);

    // The undo history of an entry (a battle, for example), created when first asked for. It is a child of the entry,
    // so it follows the entry from pane to pane, survives a delete that can be undone and ends with the entry.
    QUndoStack* getEntryStack(QObject* entry);

    // Runs the step and adds it to the history. While another step runs (or without a history), the step is only run,
    // not kept: it can't be undone. Returns whether the step was kept.
    bool push(QUndoStack* stack, QUndoCommand* command);

    // True while push adds a step: a history's indexChanged then means a new step, not an undo or redo
    bool isPushing();

    // Told which history got a step, after push kept it (ControlHub: Undo then acts on the history the DM's last step
    // went to). One observer; an empty function removes it.
    using PushObserver = std::function<void(QUndoStack*)>;
    void setPushObserver(const PushObserver& observer);
}

#endif // UNDOSUPPORT_H
