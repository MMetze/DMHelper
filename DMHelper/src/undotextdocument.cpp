#include "undotextdocument.h"
#include <QUndoStack>
#include <QCoreApplication>

UndoTextDocument::UndoTextDocument(QTextDocument* document, QTextEdit* editor, QUndoCommand* parent) :
    QUndoCommand(QCoreApplication::translate("UndoTextDocument", "Text Edit"), parent),
    _document(document),
    _editor(editor),
    _done(false)
{
}

void UndoTextDocument::undo()
{
    if(!_document)
        return;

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

    if(!_document)
        return;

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
        stack->push(new UndoTextDocument(document, editorPointer.data()));
    });
}
