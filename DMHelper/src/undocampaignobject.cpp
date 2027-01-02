#include "undocampaignobject.h"
#include "undosupport.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <algorithm>

namespace
{
    const char* const TRANSLATION_CONTEXT = "UndoCampaignObject";

    QString translate(const char* text)
    {
        return QCoreApplication::translate(TRANSLATION_CONTEXT, text);
    }

    CampaignObjectBase* parentOf(CampaignObjectBase* object)
    {
        return object ? qobject_cast<CampaignObjectBase*>(object->parent()) : nullptr;
    }

    // Puts object at the given position among the tree entries below parentObject (row < 0: at the end) and numbers
    // them again. The rows decide the order in the tree (CampaignTreeModel::addTreeEntry).
    void placeAtRow(CampaignObjectBase* parentObject, CampaignObjectBase* object, int row)
    {
        if((!parentObject) || (!object))
            return;

        QList<CampaignObjectBase*> siblings;
        const QList<CampaignObjectBase*> children = parentObject->getChildObjects();
        for(CampaignObjectBase* child : children)
        {
            if((child) && (child != object) && (child->isTreeVisible()))
                siblings.append(child);
        }

        std::stable_sort(siblings.begin(), siblings.end(), [](const CampaignObjectBase* a, const CampaignObjectBase* b) {
            return a->getRow() < b->getRow();
        });

        if((row < 0) || (row > siblings.count()))
            row = siblings.count();
        siblings.insert(row, object);

        for(int i = 0; i < siblings.count(); ++i)
            siblings.at(i)->setRow(i);
    }

    // Tells whoever watches the entry, or an entry below it, that it is gone, as if it was destroyed: a battle drops
    // a deleted character's combatant, for example. Undo doesn't give those back.
    void announceRemoval(CampaignObjectBase* object)
    {
        if(!object)
            return;

        const QList<CampaignObjectBase*> children = object->getChildObjects();
        for(CampaignObjectBase* child : children)
            announceRemoval(child);

        emit object->campaignObjectDestroyed(object->getID());
    }

    // The entry to select once object has left the tree: its parent, or for a top level entry the first other one
    QUuid nextSelection(CampaignObjectBase* campaign, CampaignObjectBase* parentObject, CampaignObjectBase* object)
    {
        if((!parentObject) || (!object))
            return QUuid();

        if(parentObject != campaign)
            return parentObject->getID();

        const QList<CampaignObjectBase*> children = parentObject->getChildObjects();
        for(CampaignObjectBase* child : children)
        {
            if((child) && (child != object) && (child->isTreeVisible()))
                return child->getID();
        }

        return QUuid();
    }
}

/******************************************************************************************************************/

UndoObjectValue::UndoObjectValue(CampaignObjectBase* campaign, const QUuid& objectId, const QString& text, Setter setter, const QVariant& oldValue, const QVariant& newValue) :
    QUndoCommand(text),
    _campaign(campaign),
    _objectId(objectId),
    _setter(setter),
    _oldValue(oldValue),
    _newValue(newValue),
    _mergeable(false),
    _timestamp(QDateTime::currentMSecsSinceEpoch())
{
}

void UndoObjectValue::setMergeable(bool mergeable)
{
    _mergeable = mergeable;
}

int UndoObjectValue::id() const
{
    return _mergeable ? UndoSupport::MergeId_ObjectValue : -1;
}

bool UndoObjectValue::mergeWith(const QUndoCommand* other)
{
    const UndoObjectValue* otherStep = dynamic_cast<const UndoObjectValue*>(other);
    if((!otherStep) || (!otherStep->_mergeable) || (otherStep->_campaign != _campaign) || (otherStep->_objectId != _objectId) ||
       (otherStep->text() != text()) || (otherStep->_timestamp - _timestamp > UndoSupport::MERGE_WINDOW_MS))
        return false;

    _newValue = otherStep->_newValue;
    _timestamp = otherStep->_timestamp;
    if(_oldValue == _newValue)
        setObsolete(true);

    return true;
}

void UndoObjectValue::undo()
{
    apply(_oldValue);
}

void UndoObjectValue::redo()
{
    apply(_newValue);
}

void UndoObjectValue::apply(const QVariant& value)
{
    UndoSupport::Guard guard;

    CampaignObjectBase* object = _campaign ? _campaign->getObjectById(_objectId) : nullptr;
    if((!object) || (!_setter))
    {
        setObsolete(true);
        return;
    }

    _setter(object, value);
}

/******************************************************************************************************************/

UndoTreeAttach::UndoTreeAttach(CampaignObjectBase* campaign, UndoTreeTarget* target, CampaignObjectBase* object, CampaignObjectBase* parentObject, Mode mode) :
    QUndoCommand(),
    _campaign(campaign),
    _target(target),
    _mode(mode),
    _objectId(object ? object->getID() : QUuid()),
    _parentId(parentObject ? parentObject->getID() : QUuid()),
    _row(object ? object->getRow() : -1),
    _detached((mode == Mode_Add) ? object : nullptr)
{
    const QString name = object ? object->getName() : QString();
    setText(((mode == Mode_Add) ? translate("Add %1") : translate("Delete %1")).arg(name));
}

UndoTreeAttach::~UndoTreeAttach()
{
    delete _detached;
}

void UndoTreeAttach::undo()
{
    if(_mode == Mode_Add)
        detach();
    else
        attach();
}

void UndoTreeAttach::redo()
{
    if(_mode == Mode_Add)
        attach();
    else
        detach();
}

void UndoTreeAttach::attach()
{
    if(!_detached)
        return;

    UndoSupport::Guard guard;

    CampaignObjectBase* parentObject = _campaign ? _campaign->getObjectById(_parentId) : nullptr;
    if(!parentObject)
    {
        qDebug() << "[UndoTreeAttach] Not able to find the parent " << _parentId << " for entry " << _objectId;
        setObsolete(true);
        return;
    }

    CampaignObjectBase* object = _detached;
    _detached = nullptr;

    placeAtRow(parentObject, object, _row);
    parentObject->setExpanded(true);
    parentObject->addObject(object);

    if(_target)
        _target->showTreeChange(_objectId);
}

void UndoTreeAttach::detach()
{
    if(_detached)
        return;

    UndoSupport::Guard guard;

    CampaignObjectBase* object = _campaign ? _campaign->getObjectById(_objectId) : nullptr;
    CampaignObjectBase* parentObject = parentOf(object);
    if((!object) || (!parentObject) || (object == _campaign))
    {
        qDebug() << "[UndoTreeAttach] Not able to find the entry " << _objectId << " or its parent";
        setObsolete(true);
        return;
    }

    _parentId = parentObject->getID();
    _row = object->getRow();
    const QUuid nextId = nextSelection(_campaign, parentObject, object);

    if(_target)
        _target->releaseTreeObject(object);

    parentObject->removeObject(object);
    _detached = object;
    announceRemoval(object);

    if(_target)
        _target->showTreeChange(nextId);
}

/******************************************************************************************************************/

UndoTreeMove::UndoTreeMove(CampaignObjectBase* campaign, UndoTreeTarget* target, CampaignObjectBase* object, const QUuid& oldParentId, int oldRow) :
    QUndoCommand(),
    _campaign(campaign),
    _target(target),
    _objectId(object ? object->getID() : QUuid()),
    _oldParentId(oldParentId),
    _oldRow(oldRow),
    _newParentId(),
    _newRow(object ? object->getRow() : -1),
    _moved(true)
{
    CampaignObjectBase* parentObject = parentOf(object);
    if(parentObject)
        _newParentId = parentObject->getID();

    setText(translate("Move %1").arg(object ? object->getName() : QString()));
}

void UndoTreeMove::undo()
{
    moveTo(_oldParentId, _oldRow);
}

void UndoTreeMove::redo()
{
    // The move itself happened before the step was added
    if(_moved)
    {
        _moved = false;
        return;
    }

    moveTo(_newParentId, _newRow);
}

void UndoTreeMove::moveTo(const QUuid& parentId, int row)
{
    UndoSupport::Guard guard;

    CampaignObjectBase* object = _campaign ? _campaign->getObjectById(_objectId) : nullptr;
    CampaignObjectBase* parentObject = _campaign ? _campaign->getObjectById(parentId) : nullptr;
    // The new parent can't be the entry itself or below it
    if((!object) || (!parentObject) || (parentObject == object) || (parentObject->getParentById(_objectId)))
    {
        qDebug() << "[UndoTreeMove] Not able to move the entry " << _objectId << " to " << parentId;
        setObsolete(true);
        return;
    }

    placeAtRow(parentObject, object, row);
    parentObject->setExpanded(true);
    parentObject->addObject(object); // nothing happens if it already is the parent

    if(_target)
        _target->showTreeChange(_objectId);
}
