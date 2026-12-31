#ifndef TEXTBROWSERMARGINS_H
#define TEXTBROWSERMARGINS_H

#include <QTextBrowser>
#include <QPointer>
#include <QUndoStack>

class TextBrowserMargins : public QTextBrowser
{
    Q_OBJECT
public:
    explicit TextBrowserMargins(QWidget *parent = nullptr);

    // The undo history of the shown document (see UndoTextDocument). While set, Undo and Redo (keys and context menu)
    // go through it instead of straight to the document, so both histories stay in step.
    void setUndoStack(QUndoStack* undoStack);

public slots:
    void setTextWidth(int textWidth);

protected:
    virtual void resizeEvent(QResizeEvent *event) override;
    virtual void keyPressEvent(QKeyEvent *event) override;
    virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void contextMenuEvent(QContextMenuEvent *event) override;

    void updateTextWidth();

private:
    int _textWidth;
    QPointer<QUndoStack> _undoStack;
};

#endif // TEXTBROWSERMARGINS_H
