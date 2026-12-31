#ifndef UNDOTEXTDOCUMENT_H
#define UNDOTEXTDOCUMENT_H

#include <QUndoCommand>
#include <QPointer>
#include <QTextDocument>
#include <QTextEdit>

class QUndoStack;

// One undo step of a QTextDocument, in a QUndoStack. The document keeps its own undo history; this command only steps
// through it, so a text's steps share the main window's Undo and Redo (ControlHub's QUndoGroup) with the other
// histories. track() adds a command for every new step of a document.
class UndoTextDocument : public QUndoCommand
{
public:
    // editor (optional): the editor that shows the document. Undo and redo then go through it, so its cursor moves to
    // the change.
    UndoTextDocument(QTextDocument* document, QTextEdit* editor, QUndoCommand* parent = nullptr);

    virtual void undo() override;
    virtual void redo() override;

    // Pushes an UndoTextDocument onto stack for every undo step the document adds. The connection ends with the stack.
    // Undo and redo of the document must then go through the stack only, or the two histories drift apart.
    static QMetaObject::Connection track(QTextDocument* document, QTextEdit* editor, QUndoStack* stack);

private:
    QPointer<QTextDocument> _document;
    QPointer<QTextEdit> _editor;
    bool _done;
};

#endif // UNDOTEXTDOCUMENT_H
