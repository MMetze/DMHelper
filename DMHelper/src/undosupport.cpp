#include "undosupport.h"
#include <QUndoStack>
#include <QUndoCommand>
#include <QDebug>

namespace
{
    // How many undo steps are running (a step can run inside another's undo or redo)
    int guardDepth = 0;

    // How many pushes are adding a step right now
    int pushDepth = 0;

    // The object name of an entry's undo history (getEntryStack)
    const char* const ENTRY_STACK_NAME = "dmh-entry-undo";

    // Told about each step kept (setPushObserver)
    UndoSupport::PushObserver& pushObserver()
    {
        static UndoSupport::PushObserver observer;
        return observer;
    }
}

UndoSupport::Guard::Guard()
{
    ++guardDepth;
}

UndoSupport::Guard::~Guard()
{
    --guardDepth;
}

bool UndoSupport::Guard::isActive()
{
    return guardDepth > 0;
}

QUndoStack* UndoSupport::createStack(QObject* parent)
{
    QUndoStack* stack = new QUndoStack(parent);
    stack->setUndoLimit(HISTORY_LIMIT);
    return stack;
}

QUndoStack* UndoSupport::getEntryStack(QObject* entry)
{
    if(!entry)
        return nullptr;

    QUndoStack* stack = entry->findChild<QUndoStack*>(QString::fromLatin1(ENTRY_STACK_NAME), Qt::FindDirectChildrenOnly);
    if(!stack)
    {
        stack = createStack(entry);
        stack->setObjectName(QString::fromLatin1(ENTRY_STACK_NAME));
    }

    return stack;
}

bool UndoSupport::push(QUndoStack* stack, QUndoCommand* command)
{
    if(!command)
        return false;

    if((stack) && (!Guard::isActive()))
    {
        ++pushDepth;
        stack->push(command);
        --pushDepth;

        // The command may have been merged into the previous step and deleted: only the history is passed on
        if(pushObserver())
            pushObserver()(stack);
        return true;
    }

    if(stack)
        qWarning() << "[UndoSupport] WARNING: a step was started while another step runs, it can't be undone: " << command->text();

    command->redo();
    delete command;
    return false;
}

bool UndoSupport::isPushing()
{
    return pushDepth > 0;
}

void UndoSupport::setPushObserver(const PushObserver& observer)
{
    pushObserver() = observer;
}
