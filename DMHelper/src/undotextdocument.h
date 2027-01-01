#ifndef UNDOTEXTDOCUMENT_H
#define UNDOTEXTDOCUMENT_H

#include <QUndoCommand>
#include <QPointer>
#include <QTextDocument>
#include <QTextEdit>
#include <QUndoStack>

// One undo step of a QTextDocument, in a QUndoStack. The document keeps its own undo history; this command only steps
// through it, so a text's steps share the main window's Undo and Redo (ControlHub's QUndoGroup) with the other
// histories. track() adds a command for every new step of a document.
class UndoTextDocument : public QUndoCommand
{
public:
    // editor (optional): the editor that shows the document. Undo and redo then go through it, so its cursor moves to
    // the change. stack (optional): the history the step is in, to pass an Undo or Redo on once the step is stale.
    UndoTextDocument(QTextDocument* document, QTextEdit* editor, QUndoStack* stack = nullptr, QUndoCommand* parent = nullptr);

    virtual void undo() override;
    virtual void redo() override;

    // Pushes an UndoTextDocument onto stack for every undo step the document adds. The connection ends with the stack.
    // Undo and redo of the document must then go through the stack only, or the two histories drift apart.
    static QMetaObject::Connection track(QTextDocument* document, QTextEdit* editor, QUndoStack* stack);

    // The document's text was replaced (its own history reset): the steps made so far refer to the old text. They are
    // stale from now on: each does nothing, leaves the history when it is reached and passes the Undo or Redo on to the
    // next step, so the other steps in the same history (an entry's layer steps) stay usable.
    static void invalidateSteps(QTextDocument* document);

private:
    bool isStale() const;
    void skipStale(bool isUndo);

    QPointer<QTextDocument> _document;
    QPointer<QTextEdit> _editor;
    QPointer<QUndoStack> _stack;
    int _generation;    // the document's step generation when the step was made (invalidateSteps)
    bool _done;
};

#endif // UNDOTEXTDOCUMENT_H
