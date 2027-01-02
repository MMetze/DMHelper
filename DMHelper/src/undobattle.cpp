#include "undobattle.h"
#include "undosupport.h"
#include "undomarker.h"
#include "mapmarkergraphicsitem.h"
#include "battledialogmodel.h"
#include "battledialogmodelcombatant.h"
#include "battledialogmodeleffect.h"
#include "battledialogmodelinitiativeevent.h"
#include "battledialogmodelmonsterbase.h"
#include "battledialogmodelcombatantgroup.h"
#include "battledialogmodeleffectobjectvideo.h"
#include "battledialogeffectsettingsbase.h"
#include "layertokens.h"
#include "layerfow.h"
#include "undofowbase.h"
#include "layerdraw.h"
#include "layerdrawobject.h"
#include "layerdrawstate.h"
#include "dmconstants.h"
#include <QCoreApplication>
#include <QGraphicsItem>
#include <QUndoStack>
#include <QDateTime>
#include <QSet>
#include <QDomDocument>
#include <QDir>
#include <QDebug>
#include <algorithm>

namespace
{
    const char* const TRANSLATION_CONTEXT = "UndoBattle";

    QString translate(const char* text)
    {
        return QCoreApplication::translate(TRANSLATION_CONTEXT, text);
    }

    // "Add Goblin" for one object, "Add 3 Tokens" for several
    QString objectsText(const char* singleText, const char* multipleText, const QList<BattleDialogModelObject*>& objects)
    {
        if((objects.count() == 1) && (objects.constFirst()))
            return translate(singleText).arg(objects.constFirst()->getName());

        return translate(multipleText).arg(objects.count());
    }

    // The token layer that holds the object, or nullptr when it is on none (e.g. an effect's own token image)
    LayerTokens* findObjectLayer(BattleDialogModelObject* object)
    {
        LayerTokens* layer = object ? object->getLayer() : nullptr;
        if((layer) && (layer->containsObject(object)))
            return layer;

        return nullptr;
    }

    // The tokens and effects on the battle's token layers that are linked to the object (follow it)
    QList<QPointer<BattleDialogModelObject>> findFollowers(BattleDialogModel* model, BattleDialogModelObject* object)
    {
        QList<QPointer<BattleDialogModelObject>> followers;
        if((!model) || (!object))
            return followers;

        const QList<Layer*> tokenLayers = model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
        for(Layer* layer : tokenLayers)
        {
            LayerTokens* tokens = dynamic_cast<LayerTokens*>(layer);
            if(!tokens)
                continue;

            const QList<BattleDialogModelCombatant*> combatants = tokens->getCombatants();
            for(BattleDialogModelCombatant* combatant : combatants)
            {
                if((combatant) && (combatant != object) && (combatant->getLinkedObject() == object))
                    followers.append(combatant);
            }

            const QList<BattleDialogModelEffect*> effects = tokens->getEffects();
            for(BattleDialogModelEffect* effect : effects)
            {
                if((effect) && (effect != object) && (effect->getLinkedObject() == object))
                    followers.append(effect);
            }
        }

        return followers;
    }
}

/******************************************************************************************************************/

UndoBattleMove::UndoBattleMove(BattleDialogModel* model) :
    QUndoCommand(),
    _model(model),
    _objects(),
    _markers(),
    _drawObjects(),
    _partyIcons(),
    _moved(true)
{
}

void UndoBattleMove::addObject(BattleDialogModelObject* object, const QPointF& oldPosition, qreal oldRotation, const QPointF& newPosition, qreal newRotation)
{
    if(object)
        _objects.append({object, oldPosition, oldRotation, newPosition, newRotation});
}

void UndoBattleMove::addMarker(UndoMarker* marker, const QPoint& oldPosition, const QPoint& newPosition)
{
    if(marker)
        _markers.append({marker, oldPosition, newPosition});
}

void UndoBattleMove::addDrawObject(LayerDraw* layer, LayerDrawObject* object, const QPointF& oldPosition, const QPointF& newPosition)
{
    if((layer) && (object))
        _drawObjects.append({layer, object, oldPosition, newPosition});
}

void UndoBattleMove::addPartyIcon(LayerTokens* layer, const QPointF& oldPosition, const QPointF& newPosition)
{
    if(layer)
        _partyIcons.append({layer, oldPosition, newPosition});
}

bool UndoBattleMove::isEmpty() const
{
    return (_objects.isEmpty()) && (_markers.isEmpty()) && (_drawObjects.isEmpty()) && (_partyIcons.isEmpty());
}

void UndoBattleMove::updateText()
{
    const int count = _objects.count() + _markers.count() + _drawObjects.count() + _partyIcons.count();
    bool rotated = false;
    for(const ObjectPlacement& placement : std::as_const(_objects))
    {
        if(placement.oldRotation != placement.newRotation)
            rotated = true;
    }

    if((count == 1) && (!_objects.isEmpty()) && (_objects.constFirst().object))
        setText((rotated ? translate("Turn %1") : translate("Move %1")).arg(_objects.constFirst().object->getName()));
    else if((count == 1) && (!_markers.isEmpty()) && (_markers.constFirst().marker))
        setText(translate("Move Marker %1").arg(_markers.constFirst().marker->getMarker().getTitle()));
    else if((count == 1) && (!_drawObjects.isEmpty()))
        setText(translate("Move Drawing"));
    else if((count == 1) && (!_partyIcons.isEmpty()))
        setText(translate("Move Party"));
    else
        setText((rotated ? translate("Turn %1 Items") : translate("Move %1 Items")).arg(count));
}

void UndoBattleMove::undo()
{
    apply(false);
}

void UndoBattleMove::redo()
{
    // The gesture itself moved everything before the step was added
    if(_moved)
    {
        _moved = false;
        return;
    }

    apply(true);
}

void UndoBattleMove::apply(bool useNew)
{
    UndoSupport::Guard guard;

    // Moving an object also moves the objects linked to it, so a linked object placed before the object it follows is
    // moved again: repeat until everything is in place (one pass per link level at most)
    bool anyFound = false;
    const int maxPasses = _objects.count() + 1;
    for(int pass = 0; pass < maxPasses; ++pass)
    {
        bool anyPlaced = false;
        for(const ObjectPlacement& placement : std::as_const(_objects))
        {
            if(!placement.object)
                continue;

            anyFound = true;
            const QPointF position = useNew ? placement.newPosition : placement.oldPosition;
            const qreal rotation = useNew ? placement.newRotation : placement.oldRotation;
            if((placement.object->getPosition() != position) || (placement.object->getRotation() != rotation))
            {
                placeObject(placement.object, position, rotation);
                anyPlaced = true;
            }
        }

        if(!anyPlaced)
            break;
    }

    for(const MarkerPlacement& placement : std::as_const(_markers))
    {
        if(!placement.marker)
            continue;

        anyFound = true;
        placeMarker(_model, placement.marker, useNew ? placement.newPosition : placement.oldPosition);
    }

    for(const DrawPlacement& placement : std::as_const(_drawObjects))
    {
        // A drawing that was erased meanwhile (and is kept by an erase step) stays where it is
        if((!placement.layer) || (!placement.object) || (placement.layer->getDrawState().indexOf(placement.object.data()) < 0))
            continue;

        anyFound = true;
        placeDrawObject(placement.layer, placement.object, useNew ? placement.newPosition : placement.oldPosition);
    }

    for(const PartyPlacement& placement : std::as_const(_partyIcons))
    {
        if(!placement.layer)
            continue;

        anyFound = true;
        placement.layer->setPartyPosition(useNew ? placement.newPosition : placement.oldPosition);
    }

    if(!anyFound)
        setObsolete(true);
}

void UndoBattleMove::placeObject(BattleDialogModelObject* object, const QPointF& position, qreal rotation)
{
    if(!object)
        return;

    BattleDialogModelEffect* effect = qobject_cast<BattleDialogModelEffect*>(object);
    BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(object);
    LayerTokens* layer = object->getLayer();
    QGraphicsItem* item = nullptr;
    if(layer)
        item = effect ? layer->getEffectItem(effect) : layer->getCombatantItem(combatant);

    // Turned like the scene's right-drag does it
    if(object->getRotation() != rotation)
    {
        object->setRotation(rotation);
        if(item)
        {
            if((effect) && (effect->hasEffectTransform()))
                effect->updateTransform(item);
            else
                item->setRotation(rotation);
        }
    }

    // Moving a token's item moves the token too; an effect's item and the effect are moved separately, like a drag
    const QPointF delta = position - object->getPosition();
    if((item) && (!delta.isNull()))
        item->moveBy(delta.x(), delta.y());
    object->setPosition(position);
}

void UndoBattleMove::placeMarker(BattleDialogModel* model, UndoMarker* marker, const QPoint& position)
{
    if(!marker)
        return;

    // The model's position first: the item's move then reports no change (BattleFrame::handleMapMarkerMoved)
    marker->getMarker().setPosition(position);
    if(marker->getMarkerItem())
        marker->getMarkerItem()->setPos(position);

    if(model)
        model->markerChanged();
}

void UndoBattleMove::placeDrawObject(LayerDraw* layer, LayerDrawObject* object, const QPointF& position)
{
    if(!object)
        return;

    // The item's move sets the drawing's position too (LayerDrawShape::itemChange); set it anyway if it isn't shown
    QGraphicsItem* item = layer ? layer->getGraphicsItem(object) : nullptr;
    if(item)
        item->setPos(position);
    object->setPosition(position);
}

/******************************************************************************************************************/

UndoBattleObjects::UndoBattleObjects(BattleDialogModel* model, const QList<BattleDialogModelObject*>& objects, Mode mode, QUndoCommand* parent) :
    QUndoCommand(parent),
    _model(model),
    _entries(),
    _mode(mode),
    _detached(false),
    _skipRedo(mode == Mode_Add)
{
    for(BattleDialogModelObject* object : objects)
    {
        if(!object)
            continue;

        LayerTokens* layer = findObjectLayer(object);
        Entry entry;
        entry.object = object;
        entry.layerId = layer ? layer->getID() : QUuid();
        entry.owned = false;
        entry.initiativeEvent = (dynamic_cast<BattleDialogModelInitiativeEvent*>(object) != nullptr);
        entry.listIndex = -1;
        _entries.append(entry);
    }

    if(mode == Mode_Add)
        setText(objectsText("Add %1", "Add %1 Items", objects));
    else
        setText(objectsText("Remove %1", "Remove %1 Items", objects));
}

UndoBattleObjects::~UndoBattleObjects()
{
    for(const Entry& entry : std::as_const(_entries))
    {
        if(entry.owned)
            delete entry.object.data();
    }
}

void UndoBattleObjects::undo()
{
    if(_mode == Mode_Add)
        detach();
    else
        attach();
}

void UndoBattleObjects::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    if(_mode == Mode_Add)
        attach();
    else
        detach();
}

void UndoBattleObjects::detach()
{
    if((_detached) || (!_model))
        return;

    UndoSupport::Guard guard;

    // Their places in the initiative list, all before any goes: removing one moves the places after it
    for(Entry& entry : _entries)
    {
        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(entry.object.data());
        entry.listIndex = combatant ? _model->getCombatantIndex(combatant) : -1;
    }

    bool anyFound = false;
    for(Entry& entry : _entries)
    {
        BattleDialogModelObject* object = entry.object;
        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(object);

        // An initiative event is only in the initiative list
        if(entry.initiativeEvent)
        {
            BattleDialogModelInitiativeEvent* event = dynamic_cast<BattleDialogModelInitiativeEvent*>(object);
            if((!event) || (!_model->hasInitiativeEvent(event)))
                continue;

            anyFound = true;
            _model->takeInitiativeEvent(event);
            entry.owned = true;
            continue;
        }

        LayerTokens* layer = findObjectLayer(object);
        if(!layer)
            continue;

        anyFound = true;
        entry.layerId = layer->getID();

        // The links to and from it, to put back with it. Its own link goes now (the layer still disconnects it); the
        // objects that followed it follow what it followed, as when it is deleted.
        entry.linkedTo = object->getLinkedObject();
        entry.linkedFrom = findFollowers(_model, object);
        object->setLinkedObject(nullptr);

        BattleDialogModelEffect* effect = qobject_cast<BattleDialogModelEffect*>(object);
        if(combatant)
        {
            if(_model->getActiveCombatant() == combatant)
                _model->setActiveCombatant(nullptr);

            // Removed from the layer first: the frame drops the token's widget while its group is still known
            entry.groupId = combatant->getGroupId();
            layer->removeCombatant(combatant);
            _model->removeCombatantFromGroup(combatant);
        }
        else if(effect)
        {
            layer->removeEffect(effect);
        }

        BattleDialogModelObject* newLink = entry.linkedTo;
        if((newLink) && (!findObjectLayer(newLink)))
            newLink = nullptr;
        for(const QPointer<BattleDialogModelObject>& follower : std::as_const(entry.linkedFrom))
        {
            if(follower)
                follower->setLinkedObject(newLink);
        }

        entry.owned = true;
    }

    _detached = true;
    if(!anyFound)
        setObsolete(true);
}

void UndoBattleObjects::attach()
{
    if((!_detached) || (!_model))
        return;

    UndoSupport::Guard guard;

    LayerScene& layerScene = _model->getLayerScene();
    bool anyFound = false;
    for(Entry& entry : _entries)
    {
        BattleDialogModelObject* object = entry.object;
        if((!object) || (!entry.owned))
            continue;

        if(entry.initiativeEvent)
        {
            BattleDialogModelInitiativeEvent* event = dynamic_cast<BattleDialogModelInitiativeEvent*>(object);
            if(!event)
                continue;

            anyFound = true;
            _model->appendInitiativeEvent(event);
            entry.owned = false;
            continue;
        }

        // Back on its layer, or on the first token layer if that one was removed meanwhile
        LayerTokens* layer = dynamic_cast<LayerTokens*>(layerScene.findLayer(entry.layerId));
        if(!layer)
            layer = dynamic_cast<LayerTokens*>(layerScene.getPriority(DMHelper::LayerType_Tokens));
        if(!layer)
        {
            qDebug() << "[UndoBattleObjects] No token layer to put back " << object->getName();
            continue;
        }

        anyFound = true;
        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(object);
        BattleDialogModelEffect* effect = qobject_cast<BattleDialogModelEffect*>(object);
        if(combatant)
        {
            // Back in its group if the group is still there
            if((!entry.groupId.isNull()) && (_model->getGroup(entry.groupId)))
                combatant->setGroupId(entry.groupId);
            layer->addCombatant(combatant);
            if(!entry.groupId.isNull())
                emit _model->groupChanged(entry.groupId);
        }
        else if(effect)
        {
            layer->addEffect(effect);
        }

        entry.owned = false;
    }

    restoreOrder();
    restoreLinks();

    _detached = false;
    if(!anyFound)
        setObsolete(true);
}

void UndoBattleObjects::restoreOrder()
{
    // Back to their places in the initiative list (they came back at its end), lowest place first so the places
    // before them are right already
    QList<const Entry*> placed;
    for(const Entry& entry : std::as_const(_entries))
    {
        if((entry.object) && (!entry.owned) && (entry.listIndex >= 0))
            placed.append(&entry);
    }

    std::sort(placed.begin(), placed.end(), [](const Entry* a, const Entry* b) { return a->listIndex < b->listIndex; });

    for(const Entry* entry : std::as_const(placed))
    {
        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(entry->object.data());
        const int currentIndex = _model->getCombatantIndex(combatant);
        const int targetIndex = std::min(entry->listIndex, _model->getCombatantCount() - 1);
        if((currentIndex >= 0) && (targetIndex >= 0) && (currentIndex != targetIndex))
            _model->moveCombatant(currentIndex, targetIndex);
    }
}

void UndoBattleObjects::restoreLinks()
{
    // The links of the objects back, and those of the objects that followed them; newest removal first, so a chain
    // removed together comes back as it was
    for(int i = _entries.count() - 1; i >= 0; --i)
    {
        const Entry& entry = _entries.at(i);
        if((!entry.object) || (entry.owned) || (entry.initiativeEvent))
            continue;

        if((entry.linkedTo) && (findObjectLayer(entry.linkedTo)))
            entry.object->setLinkedObject(entry.linkedTo);

        for(const QPointer<BattleDialogModelObject>& follower : entry.linkedFrom)
        {
            if((!follower) || (!findObjectLayer(follower)))
                continue;

            // Through no link, so the layer moves its follow connection
            follower->setLinkedObject(nullptr);
            follower->setLinkedObject(entry.object);
        }
    }
}

/******************************************************************************************************************/

UndoBattleChangeLayer::UndoBattleChangeLayer(BattleDialogModel* model, const QList<BattleDialogModelObject*>& objects, LayerTokens* targetLayer) :
    QUndoCommand(),
    _model(model),
    _targetLayerId(targetLayer ? targetLayer->getID() : QUuid()),
    _entries()
{
    for(BattleDialogModelObject* object : objects)
    {
        LayerTokens* layer = findObjectLayer(object);
        if((!layer) || (layer == targetLayer))
            continue;

        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(object);
        Entry entry;
        entry.object = object;
        entry.fromLayerId = layer->getID();
        entry.listIndex = ((combatant) && (model)) ? model->getCombatantIndex(combatant) : -1;
        entry.linkedTo = object->getLinkedObject();
        entry.linkedFrom = findFollowers(model, object);
        _entries.append(entry);
    }

    const QString layerName = targetLayer ? targetLayer->getName() : QString();
    if((_entries.count() == 1) && (_entries.constFirst().object))
        setText(translate("Move %1 to Layer %2").arg(_entries.constFirst().object->getName(), layerName));
    else
        setText(translate("Move %1 Items to Layer %2").arg(_entries.count()).arg(layerName));
}

bool UndoBattleChangeLayer::isEmpty() const
{
    return _entries.isEmpty();
}

void UndoBattleChangeLayer::undo()
{
    if(!_model)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;

    LayerScene& layerScene = _model->getLayerScene();
    for(const Entry& entry : std::as_const(_entries))
    {
        LayerTokens* fromLayer = dynamic_cast<LayerTokens*>(layerScene.findLayer(entry.fromLayerId));
        if((entry.object) && (fromLayer))
            moveObject(entry.object, fromLayer);
    }

    // Back to their places in the initiative list (moving put them at its end), lowest place first
    QList<const Entry*> placed;
    for(const Entry& entry : std::as_const(_entries))
    {
        if((entry.object) && (entry.listIndex >= 0))
            placed.append(&entry);
    }

    std::sort(placed.begin(), placed.end(), [](const Entry* a, const Entry* b) { return a->listIndex < b->listIndex; });

    for(const Entry* entry : std::as_const(placed))
    {
        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(entry->object.data());
        const int currentIndex = _model->getCombatantIndex(combatant);
        const int targetIndex = std::min(entry->listIndex, _model->getCombatantCount() - 1);
        if((currentIndex >= 0) && (targetIndex >= 0) && (currentIndex != targetIndex))
            _model->moveCombatant(currentIndex, targetIndex);
    }

    // The links as they were before the move (the old layer handed the followers on); through no link, so the layer
    // that holds each object now makes its follow connection
    for(const Entry& entry : std::as_const(_entries))
    {
        if(!entry.object)
            continue;

        if((entry.linkedTo) && (findObjectLayer(entry.linkedTo)))
        {
            entry.object->setLinkedObject(nullptr);
            entry.object->setLinkedObject(entry.linkedTo);
        }

        for(const QPointer<BattleDialogModelObject>& follower : entry.linkedFrom)
        {
            if((!follower) || (!findObjectLayer(follower)))
                continue;

            follower->setLinkedObject(nullptr);
            follower->setLinkedObject(entry.object);
        }
    }
}

void UndoBattleChangeLayer::redo()
{
    LayerTokens* targetLayer = _model ? dynamic_cast<LayerTokens*>(_model->getLayerScene().findLayer(_targetLayerId)) : nullptr;
    if(!targetLayer)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    for(const Entry& entry : std::as_const(_entries))
    {
        if(entry.object)
            moveObject(entry.object, targetLayer);
    }
}

void UndoBattleChangeLayer::moveObject(BattleDialogModelObject* object, LayerTokens* layer)
{
    LayerTokens* currentLayer = findObjectLayer(object);
    if((!currentLayer) || (!layer) || (currentLayer == layer))
        return;

    // As BattleFrame::moveCombatantToLayer and moveEffectToLayer do it
    if(BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(object))
    {
        currentLayer->removeCombatant(combatant);
        layer->addCombatant(combatant);
    }
    else if(BattleDialogModelEffect* effect = qobject_cast<BattleDialogModelEffect*>(object))
    {
        currentLayer->removeEffect(effect);
        layer->addEffect(effect);
    }
}

/******************************************************************************************************************/

namespace
{
    // The effect as it is saved: two signatures differ if any of its values differ
    QString effectSignature(BattleDialogModelEffect* effect)
    {
        if(!effect)
            return QString();

        QDomDocument doc;
        QDomElement root = doc.createElement(QString::fromLatin1("effect-signature"));
        doc.appendChild(root);
        QDir directory;
        effect->outputXML(doc, root, directory, false);
        return doc.toString();
    }
}

UndoBattleEffectEdit::UndoBattleEffectEdit() :
    QUndoCommand(),
    _entries(),
    _skipRedo(true)
{
}

UndoBattleEffectEdit::~UndoBattleEffectEdit()
{
    for(const Entry& entry : std::as_const(_entries))
    {
        delete entry.before;
        delete entry.after;
    }
}

void UndoBattleEffectEdit::captureBefore(const QList<BattleDialogModelEffect*>& effects)
{
    for(BattleDialogModelEffect* effect : effects)
    {
        if(!effect)
            continue;

        Entry entry;
        entry.effect = effect;
        entry.before = effect->clone();
        entry.after = nullptr;
        entry.beforeSignature = effectSignature(effect);
        _entries.append(entry);
    }

    if((_entries.count() == 1) && (_entries.constFirst().effect))
        setText(translate("Edit %1").arg(_entries.constFirst().effect->getName()));
    else
        setText(translate("Edit %1 Effects").arg(_entries.count()));
}

bool UndoBattleEffectEdit::captureAfter()
{
    bool anyChanged = false;
    for(Entry& entry : _entries)
    {
        if(!entry.effect)
            continue;

        delete entry.after;
        entry.after = entry.effect->clone();
        if(effectSignature(entry.effect) != entry.beforeSignature)
            anyChanged = true;
    }

    return anyChanged;
}

void UndoBattleEffectEdit::undo()
{
    apply(false);
}

void UndoBattleEffectEdit::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    apply(true);
}

void UndoBattleEffectEdit::apply(bool useAfter)
{
    UndoSupport::Guard guard;

    bool anyFound = false;
    for(const Entry& entry : std::as_const(_entries))
    {
        const BattleDialogModelEffect* values = useAfter ? entry.after : entry.before;
        if((!entry.effect) || (!values))
            continue;

        anyFound = true;
        applyValues(entry.effect, values);
    }

    if(!anyFound)
        setObsolete(true);
}

void UndoBattleEffectEdit::applyValues(BattleDialogModelEffect* effect, const BattleDialogModelEffect* values)
{
    if((!effect) || (!values))
        return;

    const BattleDialogModelEffectObjectVideo* videoValues = dynamic_cast<const BattleDialogModelEffectObjectVideo*>(values);
    BattleDialogModelEffectObjectVideo* videoEffect = dynamic_cast<BattleDialogModelEffectObjectVideo*>(effect);
    if((videoValues) && (videoEffect))
    {
        // The video effect's dialog shows the playing video, which a clone doesn't have: its values are set directly
        videoEffect->setEffectActive(videoValues->getEffectActive());
        videoEffect->setEffectVisible(videoValues->getEffectVisible());
        videoEffect->setPlayAudio(videoValues->isPlayAudio());
        videoEffect->setRotation(videoValues->getRotation());
        videoEffect->setSize(videoValues->getSize());
        videoEffect->setWidth(videoValues->getWidth());
        videoEffect->setColor(videoValues->getColor());
        videoEffect->setColorize(videoValues->isColorize());
        videoEffect->setColorizeColor(videoValues->getColorizeColor());
        videoEffect->setEffectTransparencyType(videoValues->getEffectTransparencyType());
        videoEffect->setTransparentColor(videoValues->getTransparentColor());
        videoEffect->setTransparentTolerance(videoValues->getTransparentTolerance());
    }
    else
    {
        // The effect's own dialog, filled from the kept values, applies them the way it applied the change
        BattleDialogEffectSettingsBase* editor = values->getEffectEditor();
        if(editor)
        {
            editor->copyValuesFromSettings(*effect);
            delete editor;
        }
    }

    // The dialog leaves an empty name alone
    if(effect->getTip() != values->getTip())
        effect->setTip(values->getTip());

    // A turn alone doesn't recreate the effect's item (BattleDialogGraphicsScene::applyEffectRotation)
    LayerTokens* layer = findObjectLayer(effect);
    QGraphicsItem* item = layer ? layer->getEffectItem(effect) : nullptr;
    if(item)
    {
        if(effect->hasEffectTransform())
            effect->updateTransform(item);
        else
            item->setRotation(effect->getRotation());
    }
}

/******************************************************************************************************************/

UndoBattleMarker::UndoBattleMarker(BattleDialogModel* model, UndoMarker* marker, Mode mode) :
    QUndoCommand(),
    _model(model),
    _marker(marker),
    _mode(mode),
    _detached(false),
    _skipRedo(mode == Mode_Add)
{
    const QString title = marker ? marker->getMarker().getTitle() : QString();
    setText(((mode == Mode_Add) ? translate("Add Marker %1") : translate("Delete Marker %1")).arg(title));
}

UndoBattleMarker::~UndoBattleMarker()
{
    if((!_detached) || (!_marker))
        return;

    // takeMarker already dropped the graphics item (once back in the event loop); this is only a safety net
    _marker->cleanupMarkerItem();
    delete _marker.data();
}

void UndoBattleMarker::undo()
{
    if(_mode == Mode_Add)
        detach();
    else
        attach();
}

void UndoBattleMarker::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    if(_mode == Mode_Add)
        attach();
    else
        detach();
}

void UndoBattleMarker::attach()
{
    if((!_detached) || (!_model) || (!_marker))
    {
        if(!_marker)
            setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    _model->addMarker(_marker);
    _model->markerChanged();
    _detached = false;
}

void UndoBattleMarker::detach()
{
    if((_detached) || (!_model) || (!_marker))
    {
        if(!_marker)
            setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    _model->takeMarker(_marker);
    _model->markerChanged();
    _detached = true;
}

/******************************************************************************************************************/

UndoBattleMarkerEdit::UndoBattleMarkerEdit(BattleDialogModel* model, UndoMarker* marker, const MapMarker& oldMarker, const MapMarker& newMarker) :
    QUndoCommand(translate("Edit Marker %1").arg(oldMarker.getTitle())),
    _model(model),
    _marker(marker),
    _oldMarker(oldMarker),
    _newMarker(newMarker),
    _skipRedo(true)
{
}

void UndoBattleMarkerEdit::undo()
{
    apply(_oldMarker);
}

void UndoBattleMarkerEdit::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    apply(_newMarker);
}

void UndoBattleMarkerEdit::apply(const MapMarker& marker)
{
    if(!_marker)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    _marker->setMarker(marker);
    if(_model)
        _model->markerChanged();
}

/******************************************************************************************************************/

UndoBattleFow::UndoBattleFow(LayerFow* layer, const QString& text) :
    QUndoCommand(text),
    _layer(layer),
    _actionSerial(0),
    _skipRedo(true)
{
    // The action the drawer just added to the layer's stack
    QUndoStack* stack = layer ? layer->getUndoStack() : nullptr;
    const UndoFowBase* action = ((stack) && (stack->index() > 0)) ? dynamic_cast<const UndoFowBase*>(stack->command(stack->index() - 1)) : nullptr;
    if(action)
        _actionSerial = action->getSerial();
}

UndoBattleFow::~UndoBattleFow()
{
    if((_layer) && (_actionSerial != 0))
        _layer->releaseBackup(_actionSerial);
}

namespace
{
    // The serial of the action at this place of the fog stack, or 0
    quint64 fowActionSerial(const QUndoStack* stack, int index)
    {
        if((!stack) || (index < 0) || (index >= stack->count()))
            return 0;

        const UndoFowBase* action = dynamic_cast<const UndoFowBase*>(stack->command(index));
        return action ? action->getSerial() : 0;
    }
}

void UndoBattleFow::undo()
{
    QUndoStack* stack = _layer ? _layer->getUndoStack() : nullptr;

    // Only while this step's action is the last one done; anything else means the fog changed another way
    if((_actionSerial == 0) || (!stack) || (fowActionSerial(stack, stack->index() - 1) != _actionSerial))
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    stack->undo();
}

void UndoBattleFow::redo()
{
    // The action was done before the step was added
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    QUndoStack* stack = _layer ? _layer->getUndoStack() : nullptr;
    if((_actionSerial == 0) || (!stack) || (fowActionSerial(stack, stack->index()) != _actionSerial))
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    stack->redo();
}

/******************************************************************************************************************/

UndoBattleDraw::UndoBattleDraw(LayerDraw* layer, const QList<LayerDrawObject*>& objects, Mode mode) :
    QUndoCommand(),
    _layer(layer),
    _entries(),
    _mode(mode),
    _skipRedo(mode == Mode_Add)
{
    for(LayerDrawObject* object : objects)
    {
        if(object)
            _entries.append({object, -1, false});
    }

    if(mode == Mode_Add)
        setText(translate("Draw"));
    else if(_entries.count() == 1)
        setText(translate("Erase Drawing"));
    else
        setText(translate("Erase %1 Drawings").arg(_entries.count()));
}

UndoBattleDraw::~UndoBattleDraw()
{
    for(const Entry& entry : std::as_const(_entries))
    {
        if(entry.owned)
            delete entry.object.data();
    }
}

void UndoBattleDraw::undo()
{
    if(_mode == Mode_Add)
        detach();
    else
        attach();
}

void UndoBattleDraw::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    if(_mode == Mode_Add)
        attach();
    else
        detach();
}

void UndoBattleDraw::attach()
{
    if(!_layer)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    LayerDrawState& state = _layer->getDrawState();

    // Lowest place first, so every drawing lands where it was
    QList<Entry*> ordered;
    for(Entry& entry : _entries)
    {
        if((entry.owned) && (entry.object))
            ordered.append(&entry);
    }
    std::sort(ordered.begin(), ordered.end(), [](const Entry* a, const Entry* b) { return a->index < b->index; });

    for(Entry* entry : std::as_const(ordered))
    {
        state.insertObject(entry->index, entry->object);
        entry->owned = false;
    }

    if(ordered.isEmpty())
        setObsolete(true);
}

void UndoBattleDraw::detach()
{
    if(!_layer)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    LayerDrawState& state = _layer->getDrawState();

    // Places are noted before anything is taken, then the highest is taken first so the others keep theirs
    QList<Entry*> ordered;
    for(Entry& entry : _entries)
    {
        if((entry.owned) || (!entry.object))
            continue;

        entry.index = state.indexOf(entry.object.data());
        if(entry.index >= 0)
            ordered.append(&entry);
    }
    std::sort(ordered.begin(), ordered.end(), [](const Entry* a, const Entry* b) { return a->index > b->index; });

    for(Entry* entry : std::as_const(ordered))
    {
        if(state.takeObject(entry->object->getId()))
            entry->owned = true;
    }

    if(ordered.isEmpty())
        setObsolete(true);
}

/******************************************************************************************************************/

namespace
{
    // The distance moved this turn is a move, not a combat change (UndoBattleMove)
    bool isCombatOverrideKey(const QString& key)
    {
        return key != QLatin1String(BattleDialogModelCombatant::DMH_KEY_MOVED);
    }

    bool isInList(BattleDialogModel* model, BattleDialogModelCombatant* combatant)
    {
        return (model) && (combatant) && (model->getCombatantIndex(combatant) >= 0);
    }
}

bool BattleCombatState::CombatantState::sameAs(const CombatantState& other) const
{
    return (combatant == other.combatant) &&
           (initiative == other.initiative) &&
           (shown == other.shown) &&
           (known == other.known) &&
           (done == other.done) &&
           (overrides == other.overrides) &&
           (hitPoints == other.hitPoints) &&
           (conditions == other.conditions) &&
           (monster == other.monster) &&
           (legendaryCount == other.legendaryCount) &&
           (resourceCounters == other.resourceCounters);
}

bool BattleCombatState::GroupState::operator==(const GroupState& other) const
{
    return (id == other.id) && (name == other.name) && (initiative == other.initiative);
}

BattleCombatState BattleCombatState::capture(BattleDialogModel* model)
{
    BattleCombatState state;
    if(!model)
        return state;

    const QList<BattleDialogModelCombatant*> combatants = model->getCombatantList();
    for(BattleDialogModelCombatant* combatant : combatants)
    {
        if(!combatant)
            continue;

        CombatantState combatantState;
        combatantState.combatant = combatant;
        combatantState.initiative = combatant->getInitiative();
        combatantState.shown = combatant->getShown();
        combatantState.known = combatant->getKnown();
        combatantState.done = combatant->getDone();
        const QStringList keys = combatant->overrideKeys();
        for(const QString& key : keys)
        {
            if(isCombatOverrideKey(key))
                combatantState.overrides.insert(key, combatant->getOverride(key));
        }
        combatantState.hitPoints = combatant->getHitPoints();
        combatantState.conditions = combatant->getConditionList();

        if(BattleDialogModelMonsterBase* monster = qobject_cast<BattleDialogModelMonsterBase*>(combatant))
        {
            combatantState.monster = true;
            combatantState.legendaryCount = monster->getLegendaryCount();
            const QStringList counterNames = monster->getResourceCounterNames();
            for(const QString& counterName : counterNames)
                combatantState.resourceCounters.insert(counterName, monster->getResourceCount(counterName));
        }

        state._combatants.append(combatantState);
        state._order.append(combatant);
    }

    state._active = model->getActiveCombatant();
    state._hasActive = true;

    const QList<BattleDialogModelCombatantGroup*> groups = model->getGroups();
    for(BattleDialogModelCombatantGroup* group : groups)
    {
        if(group)
            state._groups.append({group->getId(), group->getName(), group->getInitiative()});
    }
    state._hasGroups = true;

    return state;
}

void BattleCombatState::reduce(BattleCombatState& before, BattleCombatState& after)
{
    // Combatants added or removed meanwhile are another step's business (UndoBattleObjects)
    QSet<const BattleDialogModelCombatant*> beforeSet;
    for(const CombatantState& state : std::as_const(before._combatants))
    {
        if(state.combatant)
            beforeSet.insert(state.combatant.data());
    }

    QSet<const BattleDialogModelCombatant*> common;
    for(const CombatantState& state : std::as_const(after._combatants))
    {
        if((state.combatant) && (beforeSet.contains(state.combatant.data())))
            common.insert(state.combatant.data());
    }

    // Only the combatants that changed
    QList<CombatantState> beforeChanged;
    QList<CombatantState> afterChanged;
    for(const CombatantState& afterState : std::as_const(after._combatants))
    {
        if((!afterState.combatant) || (!common.contains(afterState.combatant.data())))
            continue;

        const CombatantState* beforeState = before.findState(afterState.combatant);
        if((beforeState) && (!beforeState->sameAs(afterState)))
        {
            beforeChanged.append(*beforeState);
            afterChanged.append(afterState);
        }
    }
    before._combatants = beforeChanged;
    after._combatants = afterChanged;

    // The order of the combatants in both, if it changed
    auto filterOrder = [&common](const QList<QPointer<BattleDialogModelCombatant>>& order)
    {
        QList<QPointer<BattleDialogModelCombatant>> filtered;
        for(const QPointer<BattleDialogModelCombatant>& combatant : order)
        {
            if((combatant) && (common.contains(combatant.data())))
                filtered.append(combatant);
        }
        return filtered;
    };
    before._order = filterOrder(before._order);
    after._order = filterOrder(after._order);
    if(before._order == after._order)
    {
        before._order.clear();
        after._order.clear();
    }

    // The active combatant, if it changed between combatants in both (removing the active one clears it: not this)
    const bool activeKnown = ((!before._active) || (common.contains(before._active.data()))) &&
                             ((!after._active) || (common.contains(after._active.data())));
    const bool activeChanged = (before._hasActive) && (after._hasActive) && (before._active != after._active) && (activeKnown);
    before._hasActive = activeChanged;
    after._hasActive = activeChanged;

    // The groups in both that changed
    QList<GroupState> beforeGroups;
    QList<GroupState> afterGroups;
    for(const GroupState& afterGroup : std::as_const(after._groups))
    {
        for(const GroupState& beforeGroup : std::as_const(before._groups))
        {
            if((beforeGroup.id == afterGroup.id) && (!(beforeGroup == afterGroup)))
            {
                beforeGroups.append(beforeGroup);
                afterGroups.append(afterGroup);
            }
        }
    }
    before._groups = beforeGroups;
    after._groups = afterGroups;
    before._hasGroups = !beforeGroups.isEmpty();
    after._hasGroups = !afterGroups.isEmpty();
}

bool BattleCombatState::isEmpty() const
{
    return (_combatants.isEmpty()) && (_order.isEmpty()) && (!_hasActive) && (_groups.isEmpty());
}

bool BattleCombatState::sameAs(const BattleCombatState& other) const
{
    BattleCombatState first = *this;
    BattleCombatState second = other;
    reduce(first, second);
    return (first.isEmpty()) && (second.isEmpty());
}

void BattleCombatState::restore(BattleDialogModel* model) const
{
    if(!model)
        return;

    for(const CombatantState& state : _combatants)
    {
        if(isInList(model, state.combatant))
            restoreCombatant(state);
    }

    restoreGroups(model);
    restoreOrder(model);

    if(_hasActive)
    {
        if(!_active)
            model->setActiveCombatant(nullptr);
        else if(isInList(model, _active))
            model->setActiveCombatant(_active);
    }
}

void BattleCombatState::restoreCombatant(const CombatantState& state)
{
    BattleDialogModelCombatant* combatant = state.combatant;
    if(!combatant)
        return;

    // The per-encounter values first: the typed setters below then only update what mirrors them
    const QString sizeKey = QString::fromLatin1(BattleDialogModelCombatant::DMH_KEY_SIZE_CATEGORY);
    const QVariant oldSize = combatant->getOverride(sizeKey);
    const QStringList currentKeys = combatant->overrideKeys();
    for(const QString& key : currentKeys)
    {
        if((isCombatOverrideKey(key)) && (!state.overrides.contains(key)))
            combatant->clearOverride(key);
    }
    for(auto it = state.overrides.constBegin(); it != state.overrides.constEnd(); ++it)
        combatant->setOverride(it.key(), it.value());

    // The size is part of the token's shape
    if(combatant->getOverride(sizeKey) != oldSize)
        emit combatant->objectMoved(combatant);

    if(combatant->getInitiative() != state.initiative)
        combatant->setInitiative(state.initiative);
    if(combatant->getShown() != state.shown)
        combatant->setShown(state.shown);
    if(combatant->getKnown() != state.known)
        combatant->setKnown(state.known);
    if(combatant->getDone() != state.done)
        combatant->setDone(state.done);
    if(combatant->getConditionList() != state.conditions)
        combatant->setConditionList(state.conditions);

    if(state.monster)
    {
        if(BattleDialogModelMonsterBase* monster = qobject_cast<BattleDialogModelMonsterBase*>(combatant))
        {
            if(monster->getLegendaryCount() != state.legendaryCount)
                monster->setLegendaryCount(state.legendaryCount);
            for(auto it = state.resourceCounters.constBegin(); it != state.resourceCounters.constEnd(); ++it)
            {
                if(monster->getResourceCount(it.key()) != it.value())
                    monster->setResourceCount(it.key(), it.value());
            }
        }
    }

    // Hit points last: depending on the ruleset they are one of the values above already
    if(combatant->getHitPoints() != state.hitPoints)
        combatant->setHitPoints(state.hitPoints);
}

void BattleCombatState::restoreGroups(BattleDialogModel* model) const
{
    for(const GroupState& state : _groups)
    {
        BattleDialogModelCombatantGroup* group = model->getGroup(state.id);
        if(!group)
            continue;

        if(group->getName() != state.name)
            group->setName(state.name);
        if(group->getInitiative() != state.initiative)
            group->setInitiative(state.initiative);
        emit model->groupChanged(state.id);
    }
}

void BattleCombatState::restoreOrder(BattleDialogModel* model) const
{
    if(_order.isEmpty())
        return;

    // The places the remembered combatants hold now get them in the remembered order; the others stay where they are
    QList<BattleDialogModelCombatant*> combatants = model->getCombatantList();
    QList<BattleDialogModelCombatant*> ordered;
    for(const QPointer<BattleDialogModelCombatant>& combatant : _order)
    {
        if((combatant) && (combatants.contains(combatant.data())))
            ordered.append(combatant.data());
    }

    int next = 0;
    for(int i = 0; (i < combatants.count()) && (next < ordered.count()); ++i)
    {
        if(ordered.contains(combatants.at(i)))
            combatants[i] = ordered.at(next++);
    }

    bool changed = false;
    const QList<BattleDialogModelCombatant*> current = model->getCombatantList();
    for(int i = 0; i < combatants.count(); ++i)
    {
        if(combatants.at(i))
            combatants.at(i)->setSortPosition(i);
        if((i < current.count()) && (current.at(i) != combatants.at(i)))
            changed = true;
    }

    if(changed)
        model->sortCombatantsBySortValue();
}

const BattleCombatState::CombatantState* BattleCombatState::findState(const BattleDialogModelCombatant* combatant) const
{
    for(const CombatantState& state : _combatants)
    {
        if(state.combatant.data() == combatant)
            return &state;
    }

    return nullptr;
}

BattleDialogModelCombatant* BattleCombatState::singleCombatant() const
{
    return (_combatants.count() == 1) ? _combatants.constFirst().combatant.data() : nullptr;
}

int BattleCombatState::changedCombatantCount() const
{
    return _combatants.count();
}

bool BattleCombatState::hasOrder() const
{
    return !_order.isEmpty();
}

bool BattleCombatState::hasActive() const
{
    return _hasActive;
}

bool BattleCombatState::hasGroups() const
{
    return !_groups.isEmpty();
}

int BattleCombatState::changedFields(const BattleCombatState& before, const BattleCombatState& after)
{
    if((before._combatants.count() != 1) || (after._combatants.count() != 1))
        return Field_None;

    const CombatantState& first = before._combatants.constFirst();
    const CombatantState& second = after._combatants.constFirst();
    if(first.combatant != second.combatant)
        return Field_None;

    // Values the typed fields mirror into the overrides don't count as other changes
    QHash<QString, QVariant> firstOverrides = first.overrides;
    QHash<QString, QVariant> secondOverrides = second.overrides;
    const char* const mirroredKeys[] = { BattleDialogModelCombatant::DMH_KEY_INITIATIVE,
                                         BattleDialogModelCombatant::DMH_KEY_IS_SHOWN,
                                         BattleDialogModelCombatant::DMH_KEY_IS_KNOWN,
                                         BattleDialogModelCombatant::DMH_KEY_IS_DONE,
                                         BattleDialogModelCombatant::DMH_KEY_HEALTH,
                                         BattleDialogModelCombatant::DMH_KEY_CONDITIONS };
    for(const char* key : mirroredKeys)
    {
        firstOverrides.remove(QString::fromLatin1(key));
        secondOverrides.remove(QString::fromLatin1(key));
    }

    int fields = Field_None;
    if(first.initiative != second.initiative)
        fields |= Field_Initiative;
    if((first.shown != second.shown) || (first.known != second.known) || (first.done != second.done))
        fields |= Field_Flags;
    if(first.hitPoints != second.hitPoints)
        fields |= Field_HitPoints;
    if(first.conditions != second.conditions)
        fields |= Field_Conditions;
    if((fields & Field_HitPoints) == 0)
    {
        // The ruleset may keep the hit points as a resource: then they show as an override change only
        if((firstOverrides != secondOverrides) || (first.legendaryCount != second.legendaryCount) || (first.resourceCounters != second.resourceCounters))
            fields |= Field_Other;
    }
    else if((first.legendaryCount != second.legendaryCount) || (first.resourceCounters != second.resourceCounters))
    {
        fields |= Field_Other;
    }

    return fields;
}

/******************************************************************************************************************/

UndoBattleCombat::UndoBattleCombat(BattleDialogModel* model, const BattleCombatState& before, const BattleCombatState& after, const QString& text, bool named) :
    QUndoCommand(text),
    _model(model),
    _before(before),
    _after(after),
    _named(named),
    _timestamp(QDateTime::currentMSecsSinceEpoch()),
    _skipRedo(true)
{
}

void UndoBattleCombat::undo()
{
    if(!_model)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    _before.restore(_model);
}

void UndoBattleCombat::redo()
{
    // The change happened before the step was added
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    if(!_model)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    _after.restore(_model);
}

int UndoBattleCombat::id() const
{
    return UndoSupport::MergeId_BattleCombat;
}

bool UndoBattleCombat::mergeWith(const QUndoCommand* other)
{
    const UndoBattleCombat* next = dynamic_cast<const UndoBattleCombat*>(other);
    if((!next) || (_named) || (next->_named) || (next->_model != _model))
        return false;

    if((next->_timestamp - _timestamp) > UndoSupport::MERGE_WINDOW_MS)
        return false;

    // One field of one combatant, the same in both steps
    BattleDialogModelCombatant* combatant = _after.singleCombatant();
    if((!combatant) || (next->_before.singleCombatant() != combatant))
        return false;

    if((_after.hasOrder()) || (_after.hasActive()) || (_after.hasGroups()) ||
       (next->_after.hasOrder()) || (next->_after.hasActive()) || (next->_after.hasGroups()))
        return false;

    const int fields = BattleCombatState::changedFields(_before, _after);
    if((fields == BattleCombatState::Field_None) || (fields != BattleCombatState::changedFields(next->_before, next->_after)))
        return false;

    _after = next->_after;
    _timestamp = next->_timestamp;

    // Back where it started (up and down again): nothing left to undo
    if(_before.sameAs(_after))
        setObsolete(true);

    return true;
}