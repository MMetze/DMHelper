#ifndef TEMPLATEFRAME_H
#define TEMPLATEFRAME_H

#include <QString>
#include <QVariant>

class QObject;
class QEvent;
class QWidget;
class QUndoStack;
class TemplateObject;

class TemplateFrame
{
public:
    TemplateFrame();
    virtual ~TemplateFrame();

    virtual void handleEditBoxChange(QWidget* editWidget, TemplateObject* templateObject, const QString& value);
    virtual void handleAddResource(QWidget* widget, TemplateObject* templateObject);
    virtual void handleRemoveResource(QWidget* widget, TemplateObject* templateObject);

    virtual QString getUIFilename() const;

protected:
    virtual QObject* getFrameObject() = 0;
    virtual void postLoadConfiguration(QWidget* owner, QWidget* uiWidget);
    virtual bool localEventFilter(QObject* object, QEvent* event);

    // Undo: the history edits of this object go to, or nullptr if they can't be undone (the default). The frame shows
    // the values again itself after an undo or redo.
    virtual QUndoStack* getTemplateUndoStack(TemplateObject* templateObject);

    QString _uiFilename;

private:
    // Undo: records the change of the key's stored value from before to what it is now (nothing if it didn't change).
    // Changes with the same merge key in quick succession (typing) become one step; an empty merge key never merges.
    void recordTemplateChange(QUndoStack* undoStack, TemplateObject* templateObject, const QString& key, const QVariant& before, const QString& text, const QString& mergeKey);
};

#endif // TEMPLATEFRAME_H
