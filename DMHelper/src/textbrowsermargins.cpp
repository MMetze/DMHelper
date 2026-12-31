#include "textbrowsermargins.h"
#include <QMargins>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTextCursor>
#include <QTextBlock>
#include <QCoreApplication>
#include <QContextMenuEvent>
#include <QMenu>
#include <QScrollBar>

// Object names Qt gives the Undo and Redo actions of QTextEdit's standard context menu
static const QString CONTEXT_ACTION_UNDO = QStringLiteral("edit-undo");
static const QString CONTEXT_ACTION_REDO = QStringLiteral("edit-redo");

TextBrowserMargins::TextBrowserMargins(QWidget *parent) :
    QTextBrowser(parent),
    _textWidth(100),
    _undoStack()
{
}

void TextBrowserMargins::setUndoStack(QUndoStack* undoStack)
{
    _undoStack = undoStack;
}

void TextBrowserMargins::setTextWidth(int textWidth)
{
    if((textWidth < 10) || (textWidth > 100) || (textWidth == _textWidth))
        return;

    _textWidth = textWidth;
    updateTextWidth();
}

void TextBrowserMargins::resizeEvent(QResizeEvent *event)
{
    updateTextWidth();
    QTextBrowser::resizeEvent(event);
}

void TextBrowserMargins::keyPressEvent(QKeyEvent *event)
{
    if((_undoStack) && (event->matches(QKeySequence::Undo)))
    {
        _undoStack->undo();
        event->accept();
    }
    else if((_undoStack) && (event->matches(QKeySequence::Redo)))
    {
        _undoStack->redo();
        event->accept();
    }
    else if(event->modifiers() == Qt::AltModifier)
    {
        event->ignore();
    }
    else
    {
        QTextBrowser::keyPressEvent(event);
        QCoreApplication::sendPostedEvents(window(), QEvent::UpdateRequest);
    }
}

void TextBrowserMargins::mouseReleaseEvent(QMouseEvent *event)
{
    static const QChar checkboxUnchecked(0x2610); // ☐
    static const QChar checkboxChecked(0x2611);   // ☑

    if(event->button() == Qt::LeftButton)
    {
        QTextCursor clickCursor = cursorForPosition(event->pos());
        QTextBlock block = clickCursor.block();
        QString blockText = block.text();

        if(!blockText.isEmpty() && (blockText[0] == checkboxUnchecked || blockText[0] == checkboxChecked))
        {
            int posInBlock = clickCursor.position() - block.position();
            // Toggle if the user clicked on the checkbox character itself (position 0)
            // or the space right after it (position 1)
            if(posInBlock <= 1)
            {
                QTextCursor editCursor = textCursor();
                int savedPos = editCursor.position();

                QTextCursor toggleCursor(document());
                toggleCursor.setPosition(block.position());
                toggleCursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1);

                QChar replacement = (blockText[0] == checkboxUnchecked) ? checkboxChecked : checkboxUnchecked;
                toggleCursor.insertText(QString(replacement));

                // Restore the user's editing cursor
                editCursor.setPosition(savedPos);
                setTextCursor(editCursor);

                event->accept();
                return;
            }
        }
    }

    QTextBrowser::mouseReleaseEvent(event);
}

void TextBrowserMargins::contextMenuEvent(QContextMenuEvent *event)
{
    if(!_undoStack)
    {
        QTextBrowser::contextMenuEvent(event);
        return;
    }

    // The standard menu, with its Undo and Redo going through the undo history
    const QPoint documentPos = event->pos() + QPoint(horizontalScrollBar()->value(), verticalScrollBar()->value());
    QMenu* menu = createStandardContextMenu(documentPos);
    if(!menu)
        return;

    const QList<QAction*> actions = menu->actions();
    for(QAction* action : actions)
    {
        const bool isUndo = (action->objectName() == CONTEXT_ACTION_UNDO);
        const bool isRedo = (action->objectName() == CONTEXT_ACTION_REDO);
        if((!isUndo) && (!isRedo))
            continue;

        disconnect(action, &QAction::triggered, nullptr, nullptr);
        action->setEnabled(isUndo ? _undoStack->canUndo() : _undoStack->canRedo());
        if(isUndo)
            connect(action, &QAction::triggered, _undoStack.data(), &QUndoStack::undo);
        else
            connect(action, &QAction::triggered, _undoStack.data(), &QUndoStack::redo);
    }

    menu->exec(event->globalPos());
    delete menu;
}

void TextBrowserMargins::updateTextWidth()
{
    int absoluteWidth = width() * _textWidth / 100;
    int targetMargin = (width() - absoluteWidth) / 2;

    QMargins margins = viewportMargins();
    margins.setLeft(targetMargin);
    margins.setRight(targetMargin);
    setViewportMargins(margins);
}

