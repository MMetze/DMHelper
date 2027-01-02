#include "templateframe.h"
#include "templateobject.h"
#include "templatefactory.h"
#include "undosupport.h"
#include <QBoxLayout>
#include <QScrollArea>
#include <QMessageBox>
#include <QTextEdit>
#include <QKeyEvent>
#include <QUndoCommand>
#include <QUndoStack>
#include <QPointer>
#include <QDateTime>
#include <QCoreApplication>
#include <QDebug>
#include "dmhmessagebox.h"

namespace
{
    const char* const TRANSLATION_CONTEXT = "UndoTemplateValue";

    // A change of one stored value of a character (a field, or a whole list such as the attacks), recorded after it
    // happened: the first redo does nothing. The frame shows the values again after an undo or redo.
    class UndoTemplateValue : public QUndoCommand
    {
    public:
        UndoTemplateValue(QObject* owner, TemplateObject* templateObject, const QString& key, const QVariant& before, const QVariant& after, const QString& text, const QString& mergeKey) :
            QUndoCommand(text),
            _owner(owner),
            _templateObject(templateObject),
            _key(key),
            _before(before),
            _after(after),
            _mergeKey(mergeKey),
            _timestamp(QDateTime::currentMSecsSinceEpoch()),
            _skipRedo(true)
        {
        }

        virtual void undo() override
        {
            apply(_before);
        }

        virtual void redo() override
        {
            if(_skipRedo)
            {
                _skipRedo = false;
                return;
            }

            apply(_after);
        }

        virtual int id() const override
        {
            return _mergeKey.isEmpty() ? -1 : UndoSupport::MergeId_TemplateValue;
        }

        virtual bool mergeWith(const QUndoCommand* other) override
        {
            const UndoTemplateValue* next = dynamic_cast<const UndoTemplateValue*>(other);
            if((!next) || (next->_owner != _owner) || (next->_templateObject != _templateObject) || (next->_mergeKey != _mergeKey) ||
               ((next->_timestamp - _timestamp) > UndoSupport::MERGE_WINDOW_MS))
                return false;

            _after = next->_after;
            _timestamp = next->_timestamp;
            if(_after == _before)
                setObsolete(true);

            return true;
        }

    private:
        void apply(const QVariant& value)
        {
            // The owner (the character) is gone: nothing to change
            if(!_owner)
            {
                setObsolete(true);
                return;
            }

            UndoSupport::Guard guard;
            _templateObject->restoreStoredValue(_key, value);
        }

        QPointer<QObject> _owner;
        TemplateObject* _templateObject;
        QString _key;
        QVariant _before;
        QVariant _after;
        QString _mergeKey;
        qint64 _timestamp;
        bool _skipRedo;
    };
}

TemplateFrame::TemplateFrame() :
    _uiFilename()
{
}

TemplateFrame::~TemplateFrame()
{
}

void TemplateFrame::handleEditBoxChange(QWidget* editWidget, TemplateObject* templateObject, const QString& value)
{
    if((!templateObject) || (!editWidget))
        return;

    int widgetIndex = 0;
    QBoxLayout* scrollLayout = nullptr;
    QString scrollKey;

    QWidget* parentWidget = editWidget->parentWidget();

    // Traverse up the widget hierarchy until the QScrollArea is found
    while(parentWidget)
    {
        if(QScrollArea* scrollArea = dynamic_cast<QScrollArea*>(parentWidget))
        {
            if(scrollArea->widget())
            {
                scrollLayout = dynamic_cast<QBoxLayout*>(scrollArea->widget()->layout());
                scrollKey = scrollArea->property(TemplateFactory::TEMPLATE_PROPERTY).toString();
                break;
            }
        }
        parentWidget = parentWidget->parentWidget();
    }

    if(scrollLayout)
        widgetIndex = scrollLayout->indexOf(editWidget->parentWidget());

    QString editWidgetKey = editWidget->property(TemplateFactory::TEMPLATE_PROPERTY).toString();
    const bool inList = (!scrollKey.isEmpty()) && (widgetIndex >= 0);

    // Undo: a list entry's field changes the whole list value
    QUndoStack* undoStack = getTemplateUndoStack(templateObject);
    const QString storedKey = inList ? scrollKey : editWidgetKey;
    const QVariant before = undoStack ? templateObject->getStoredValue(storedKey) : QVariant();

    if(inList)
        templateObject->setListValue(scrollKey, widgetIndex, editWidgetKey, value);
    else
        templateObject->setValue(editWidgetKey, value);

    if(undoStack)
    {
        const QString mergeKey = inList ? QString("%1/%2/%3").arg(scrollKey).arg(widgetIndex).arg(editWidgetKey) : editWidgetKey;
        recordTemplateChange(undoStack, templateObject, storedKey, before, QCoreApplication::translate(TRANSLATION_CONTEXT, "Edit %1").arg(editWidgetKey), mergeKey);
    }
}

QUndoStack* TemplateFrame::getTemplateUndoStack(TemplateObject* templateObject)
{
    Q_UNUSED(templateObject);
    return nullptr;
}

void TemplateFrame::recordTemplateChange(QUndoStack* undoStack, TemplateObject* templateObject, const QString& key, const QVariant& before, const QString& text, const QString& mergeKey)
{
    if((!undoStack) || (!templateObject))
        return;

    const QVariant after = templateObject->getStoredValue(key);
    if(after == before)
        return;

    UndoSupport::push(undoStack, new UndoTemplateValue(dynamic_cast<QObject*>(templateObject), templateObject, key, before, after, text, mergeKey));
}

void TemplateFrame::handleAddResource(QWidget* widget, TemplateObject* templateObject)
{
    if((!widget) || (!widget->parentWidget()) || (!templateObject) || (!templateObject->getFactory()))
        return;

    int widgetIndex = 0;
    QBoxLayout* scrollLayout = nullptr;
    QScrollArea* scrollArea = dynamic_cast<QScrollArea*>(widget);

    if(scrollArea)
    {
        if(scrollArea->widget())
            scrollLayout = dynamic_cast<QBoxLayout*>(scrollArea->widget()->layout());
    }
    else
    {
        scrollLayout = dynamic_cast<QBoxLayout*>(widget->parentWidget()->layout());
        if(!scrollLayout)
            return;

        widgetIndex = scrollLayout->indexOf(widget);
        if(widgetIndex < 0)
            return;

        // First parent is the dynamically created frame withing the scroll area
        if((widget->parentWidget()->parentWidget()) && (widget->parentWidget()->parentWidget()->parentWidget()))
            scrollArea = dynamic_cast<QScrollArea*>(widget->parentWidget()->parentWidget()->parentWidget());
    }

    if((!scrollLayout) || (widgetIndex < 0) || (!scrollArea))
        return;

    QString keyString = scrollArea->property(TemplateFactory::TEMPLATE_PROPERTY).toString();
    QString widgetString = scrollArea->property(TemplateFactory::TEMPLATE_WIDGET).toString();

    QWidget* newWidget = templateObject->getFactory()->createResourceWidget(keyString, widgetString, getUIFilename());
    if(!newWidget)
    {
        qDebug() << "[TemplateFrame] ERROR: Unable to create the widget: " << widgetString << ", for scroll area: " << keyString;
        return;
    }

    QUndoStack* undoStack = getTemplateUndoStack(templateObject);
    const QVariant before = undoStack ? templateObject->getStoredValue(keyString) : QVariant();
    QHash<QString, QVariant> newHash = templateObject->createListEntry(keyString, widgetIndex);
    recordTemplateChange(undoStack, templateObject, keyString, before, QCoreApplication::translate(TRANSLATION_CONTEXT, "Add to %1").arg(keyString), QString());
    QHash<QString, DMHAttribute> hashAttributes = templateObject->getFactory()->getElementList(keyString);

    // Walk through the loaded UI Widget and allocate the appropriate values to the UI elements
    templateObject->getFactory()->populateWidget(newWidget, templateObject, this, &newHash, &hashAttributes, widgetIndex, keyString);

    newWidget->installEventFilter(getFrameObject());
    scrollLayout->insertWidget(widgetIndex, newWidget);
}

void TemplateFrame::handleRemoveResource(QWidget* widget, TemplateObject* templateObject)
{
    if((!widget) || (!widget->parentWidget()) || (!templateObject) || (!templateObject->getFactory()))
        return;

    QLayout* parentLayout = dynamic_cast<QLayout*>(widget->parentWidget()->layout());
    if(!parentLayout)
        return;

    int widgetIndex = parentLayout->indexOf(widget);
    if(widgetIndex < 0)
        return;

    // First parent is the dynamically created frame withing the scroll area
    QScrollArea* scrollArea = nullptr;
    if((widget->parentWidget()->parentWidget()) && (widget->parentWidget()->parentWidget()->parentWidget()))
        scrollArea = dynamic_cast<QScrollArea*>(widget->parentWidget()->parentWidget()->parentWidget());
    if(scrollArea == nullptr)
        return;

    if(DMHMessageBox::question(nullptr, QObject::tr("Remove Resource"), QObject::tr("Are you sure you want to remove this resource?")) != QMessageBox::Yes)
        return;

    QString keyString = scrollArea->property(TemplateFactory::TEMPLATE_PROPERTY).toString();
    QList<QVariant> listValue = templateObject->getListValue(keyString);
    if(listValue.isEmpty())
        return;

    QUndoStack* undoStack = getTemplateUndoStack(templateObject);
    const QVariant before = undoStack ? templateObject->getStoredValue(keyString) : QVariant();
    listValue.remove(widgetIndex);
    templateObject->setValue(keyString, listValue);
    recordTemplateChange(undoStack, templateObject, keyString, before, QCoreApplication::translate(TRANSLATION_CONTEXT, "Remove from %1").arg(keyString), QString());

    parentLayout->removeWidget(widget);
    widget->deleteLater();
}

QString TemplateFrame::getUIFilename() const
{
    return _uiFilename;
}

void TemplateFrame::postLoadConfiguration(QWidget* owner, QWidget* uiWidget)
{
    if((!owner) || (!uiWidget))
        return;

    // Install this dialog as the event filter for each text edit to handle formatting
    QList<QTextEdit*> textEdits = uiWidget->findChildren<QTextEdit*>();
    for(QTextEdit* textEdit : textEdits)
    {
        if(textEdit)
            textEdit->installEventFilter(owner);
    }
}

bool TemplateFrame::localEventFilter(QObject* object, QEvent* event)
{
    if((!object) || (!event))
        return false;

    // Check if the object is a text edit and handle basic text formatting for it
    if(event->type() != QEvent::KeyPress)
        return false;

    QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
    if(!keyEvent)
        return false;

    QTextEdit* watched = qobject_cast<QTextEdit*>(object);
    if(!watched)
        return false;

    if((keyEvent->modifiers() & Qt::ControlModifier) == Qt::ControlModifier)
    {
        QTextCharFormat currentFormat = watched->currentCharFormat();
        QTextCharFormat deltaFormat;

        if(keyEvent->key() == Qt::Key_B)
        {
            deltaFormat.setFontWeight(currentFormat.fontWeight() == QFont::Normal ? QFont::Bold : QFont::Normal);
            watched->mergeCurrentCharFormat(deltaFormat);
        }
        else if(keyEvent->key() == Qt::Key_I)
        {
            deltaFormat.setFontItalic(!currentFormat.fontItalic());
            watched->mergeCurrentCharFormat(deltaFormat);
        }
        else if(keyEvent->key() == Qt::Key_U)
        {
            deltaFormat.setFontUnderline(!currentFormat.fontUnderline());
            watched->mergeCurrentCharFormat(deltaFormat);
        }
    }

    return false;
}
