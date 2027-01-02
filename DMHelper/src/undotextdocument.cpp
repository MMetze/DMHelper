#include "undotextdocument.h"
#include <QCoreApplication>
#include <QMetaObject>

namespace
{
    // Dynamic property of a tracked document: its step generation (UndoTextDocument::invalidateSteps)
    const char* const STEP_GENERATION_PROPERTY = "dmhUndoStepGeneration";

    int stepGeneration(const QTextDocument* document)
    {
        return document ? document->property(STEP_GENERATION_PROPERTY).toInt() : 0;
    }
}

UndoTextDocument::UndoTextDocument(QTextDocument* document, QTextEdit* editor, QUndoStack* stack, QUndoCommand* parent) :
    QUndoCommand(QCoreApplication::translate("UndoTextDocument", "Text Edit"), parent),
    _document(document),
    _editor(editor),
    _stack(stack),
    _generation(stepGeneration(document)),
    _done(false)
{
}

void UndoTextDocument::undo()
{
    if(isStale())
    {
        skipStale(true);
        return;
    }

    if((_editor) && (_editor->document() == _document))
        _editor->undo();
    else
        _document->undo();
}

void UndoTextDocument::redo()
{
    // QUndoStack::push calls redo: the document has already made this change
    if(!_done)
    {
        _done = true;
        return;
    }

    if(isStale())
    {
        skipStale(false);
        return;
    }

    if((_editor) && (_editor->document() == _document))
        _editor->redo();
    else
        _document->redo();
}

QMetaObject::Connection UndoTextDocument::track(QTextDocument* document, QTextEdit* editor, QUndoStack* stack)
{
    if((!document) || (!stack))
        return QMetaObject::Connection();

    QPointer<QTextEdit> editorPointer(editor);
    return QObject::connect(document, &QTextDocument::undoCommandAdded, stack, [document, editorPointer, stack]() {
        stack->push(new UndoTextDocument(document, editorPointer.data(), stack));
    });
}

void UndoTextDocument::invalidateSteps(QTextDocument* document)
{
    if(document)
        document->setProperty(STEP_GENERATION_PROPERTY, stepGeneration(document) + 1);
}

bool UndoTextDocument::isStale() const
{
    return (!_document) || (stepGeneration(_document) != _generation);
}

void UndoTextDocument::skipStale(bool isUndo)
{
    // The history removes an obsolete step once it has run; the key press goes on to the next step (queued: the
    // history is still busy with this one)
    setObsolete(true);
    if(_stack)
        QMetaObject::invokeMethod(_stack.data(), isUndo ? "undo" : "redo", Qt::QueuedConnection);
}
