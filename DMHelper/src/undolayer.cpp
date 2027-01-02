#include "undolayer.h"
#include "undosupport.h"
#include "layer.h"
#include "layerscene.h"
#include "layervideo.h"
#include "layertokens.h"
#include "battledialogmodel.h"
#include "battledialogmodelcombatant.h"
#include "battledialogmodeleffect.h"
#include "undobattle.h"
#include "publishglrenderer.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>

namespace
{
    const char* const TRANSLATION_CONTEXT = "UndoLayer";

    QString translate(const char* text)
    {
        return QCoreApplication::translate(TRANSLATION_CONTEXT, text);
    }

    // The player's window shows the change
    void refreshPlayer(LayerScene* scene)
    {
        if((scene) && (scene->getRenderer()))
            scene->getRenderer()->updateRender();
    }

    // Fields that a spin box's arrows or a slider change step by step, so their steps merge
    bool isStepwiseField(int fields)
    {
        return (fields == LayerProperties::Field_Opacity) ||
               (fields == LayerProperties::Field_Position) ||
               (fields == LayerProperties::Field_Size);
    }
}

/******************************************************************************************************************/

LayerProperties LayerProperties::capture(const Layer& layer)
{
    LayerProperties properties;
    properties.name = layer.getName();
    properties.visibleDM = layer.getLayerVisibleDM();
    properties.visiblePlayer = layer.getLayerVisiblePlayer();
    properties.linkedUp = layer.getLinkedUp();
    properties.opacity = layer.getOpacity();
    properties.position = layer.getPosition();
    properties.size = layer.getSize();
    if(const LayerVideo* videoLayer = dynamic_cast<const LayerVideo*>(&layer))
    {
        properties.playAudio = videoLayer->getPlayAudio();
        properties.looping = videoLayer->isLooping();
    }
    return properties;
}

void LayerProperties::apply(Layer& layer) const
{
    layer.setName(name);
    layer.setLinkedUp(linkedUp);
    layer.setLayerVisibleDM(visibleDM);
    layer.setLayerVisiblePlayer(visiblePlayer);
    layer.setOpacity(opacity);
    layer.setPosition(position);
    layer.setSize(size);
    if(LayerVideo* videoLayer = dynamic_cast<LayerVideo*>(&layer))
    {
        if(videoLayer->getPlayAudio() != playAudio)
            videoLayer->setPlayAudio(playAudio);
        if(videoLayer->isLooping() != looping)
            videoLayer->setLooping(looping);
    }
}

bool LayerProperties::operator==(const LayerProperties& other) const
{
    return changedFields(*this, other) == Field_None;
}

bool LayerProperties::operator!=(const LayerProperties& other) const
{
    return !operator==(other);
}

int LayerProperties::changedFields(const LayerProperties& before, const LayerProperties& after)
{
    int fields = Field_None;
    if(before.name != after.name)
        fields |= Field_Name;
    if((before.visibleDM != after.visibleDM) || (before.visiblePlayer != after.visiblePlayer))
        fields |= Field_Visibility;
    if(before.linkedUp != after.linkedUp)
        fields |= Field_Link;
    if(before.opacity != after.opacity)
        fields |= Field_Opacity;
    if(before.position != after.position)
        fields |= Field_Position;
    if(before.size != after.size)
        fields |= Field_Size;
    if((before.playAudio != after.playAudio) || (before.looping != after.looping))
        fields |= Field_Audio;
    return fields;
}

/******************************************************************************************************************/

UndoLayerAttach::UndoLayerAttach(LayerScene* scene, Layer* layer, Mode mode, QUndoCommand* parent) :
    QUndoCommand(parent),
    _scene(scene),
    _layer(layer),
    _position((scene) ? scene->getLayerIndex(layer) : -1),
    _mode(mode),
    _detached(false),
    _skipRedo(mode == Mode_Add),
    _objects(nullptr)
{
    const QString name = layer ? layer->getName() : QString();
    setText(((mode == Mode_Add) ? translate("Add Layer %1") : translate("Remove Layer %1")).arg(name));
}

UndoLayerAttach::~UndoLayerAttach()
{
    // The kept tokens and effects go first (they are off the layer); then the layer
    delete _objects;
    _objects = nullptr;

    // Out of the history while the layer is out of its scene: nothing can bring it back
    if((_detached) && (_layer))
    {
        _layer->aboutToDelete();
        _layer->deleteLater();
    }
}

void UndoLayerAttach::undo()
{
    if(_mode == Mode_Add)
        detach();
    else
        attach();
}

void UndoLayerAttach::redo()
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

void UndoLayerAttach::detach()
{
    if(_detached)
        return;

    const int position = ((_scene) && (_layer)) ? _scene->getLayerIndex(_layer) : -1;
    if(position < 0)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    takeObjects();
    _scene->detachLayer(position);
    _position = position;
    _detached = true;
    refreshPlayer(_scene);
}

void UndoLayerAttach::takeObjects()
{
    // A token layer's tokens and effects leave it first, kept by this step: the battle deletes those still on a
    // removed layer (BattleDialogModel::handleLayerRemoved). The Edit Layers dialog takes them off in a step of its
    // own before this one, then there are none left here.
    LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(_layer.data());
    BattleDialogModel* model = _scene ? qobject_cast<BattleDialogModel*>(_scene->parent()) : nullptr;
    if((!tokenLayer) || (!model))
        return;

    QList<BattleDialogModelObject*> objects;
    const QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
    for(BattleDialogModelCombatant* combatant : combatants)
    {
        if(combatant)
            objects.append(combatant);
    }

    const QList<BattleDialogModelEffect*> effects = tokenLayer->getEffects();
    for(BattleDialogModelEffect* effect : effects)
    {
        if(effect)
            objects.append(effect);
    }

    if(objects.isEmpty())
        return;

    delete _objects;
    _objects = new UndoBattleObjects(model, objects, UndoBattleObjects::Mode_Remove);
    _objects->redo();
}

void UndoLayerAttach::attach()
{
    if(!_detached)
        return;

    if((!_scene) || (!_layer))
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    if((_position >= 0) && (_position < _scene->layerCount()))
        _scene->insertLayer(_position, _layer);
    else
        _scene->appendLayer(_layer);

    // Its tokens and effects back on it (they come back to the layer they left)
    if(_objects)
    {
        _objects->undo();
        delete _objects;
        _objects = nullptr;
    }

    _detached = false;
    refreshPlayer(_scene);
}

/******************************************************************************************************************/

UndoLayerOrder::UndoLayerOrder(LayerScene* scene, Layer* layer, int fromIndex, int toIndex) :
    QUndoCommand(),
    _scene(scene),
    _layer(layer),
    _fromIndex(fromIndex),
    _toIndex(toIndex),
    _skipRedo(true)
{
    const QString name = layer ? layer->getName() : QString();
    setText(((toIndex > fromIndex) ? translate("Raise Layer %1") : translate("Lower Layer %1")).arg(name));
}

void UndoLayerOrder::undo()
{
    moveTo(_fromIndex);
}

void UndoLayerOrder::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    moveTo(_toIndex);
}

void UndoLayerOrder::moveTo(int index)
{
    const int current = ((_scene) && (_layer)) ? _scene->getLayerIndex(_layer) : -1;
    if((current < 0) || (index < 0) || (index >= _scene->layerCount()))
    {
        setObsolete(true);
        return;
    }

    if(current == index)
        return;

    UndoSupport::Guard guard;
    _scene->moveLayer(current, index);
    refreshPlayer(_scene);
}

/******************************************************************************************************************/

UndoLayerProperties::UndoLayerProperties(LayerScene* scene, const QList<Change>& changes) :
    QUndoCommand(),
    _scene(scene),
    _changes(changes),
    _timestamp(QDateTime::currentMSecsSinceEpoch()),
    _skipRedo(true)
{
    updateText();
}

void UndoLayerProperties::undo()
{
    apply(false);
}

void UndoLayerProperties::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    apply(true);
}

int UndoLayerProperties::id() const
{
    return UndoSupport::MergeId_LayerProperties;
}

bool UndoLayerProperties::mergeWith(const QUndoCommand* other)
{
    const UndoLayerProperties* otherStep = dynamic_cast<const UndoLayerProperties*>(other);
    if((!otherStep) || (otherStep->_scene != _scene) || (_changes.count() != 1) || (otherStep->_changes.count() != 1))
        return false;

    const Change& change = _changes.constFirst();
    const Change& otherChange = otherStep->_changes.constFirst();
    if((!change.layer) || (change.layer != otherChange.layer))
        return false;

    if(otherStep->_timestamp - _timestamp > UndoSupport::MERGE_WINDOW_MS)
        return false;

    const int fields = LayerProperties::changedFields(change.before, change.after);
    if((!isStepwiseField(fields)) || (LayerProperties::changedFields(otherChange.before, otherChange.after) != fields))
        return false;

    _changes.first().after = otherChange.after;
    _timestamp = otherStep->_timestamp;
    if(_changes.constFirst().before == _changes.constFirst().after)
        setObsolete(true);

    return true;
}

void UndoLayerProperties::apply(bool useAfter)
{
    UndoSupport::Guard guard;

    bool anyFound = false;
    for(const Change& change : std::as_const(_changes))
    {
        if(!change.layer)
            continue;

        anyFound = true;
        (useAfter ? change.after : change.before).apply(*change.layer);
    }

    if(!anyFound)
        setObsolete(true);

    refreshPlayer(_scene);
}

void UndoLayerProperties::updateText()
{
    if((_changes.count() == 1) && (_changes.constFirst().layer))
    {
        const Change& change = _changes.constFirst();
        const QString name = change.after.name;
        switch(LayerProperties::changedFields(change.before, change.after))
        {
            case LayerProperties::Field_Name: setText(translate("Rename Layer %1").arg(name)); break;
            case LayerProperties::Field_Visibility: setText(translate("Change Visibility of Layer %1").arg(name)); break;
            case LayerProperties::Field_Link: setText(translate("Change Link of Layer %1").arg(name)); break;
            case LayerProperties::Field_Opacity: setText(translate("Change Opacity of Layer %1").arg(name)); break;
            case LayerProperties::Field_Position: setText(translate("Move Layer %1").arg(name)); break;
            case LayerProperties::Field_Size: setText(translate("Resize Layer %1").arg(name)); break;
            case LayerProperties::Field_Audio: setText(translate("Change Sound of Layer %1").arg(name)); break;
            default: setText(translate("Change Layer %1").arg(name)); break;
        }
        return;
    }

    bool visibilityOnly = true;
    for(const Change& change : std::as_const(_changes))
    {
        if((LayerProperties::changedFields(change.before, change.after) & ~(LayerProperties::Field_Visibility | LayerProperties::Field_Link)) != 0)
            visibilityOnly = false;
    }

    setText((visibilityOnly ? translate("Change Visibility of %1 Layers") : translate("Change %1 Layers")).arg(_changes.count()));
}

/******************************************************************************************************************/

UndoLayerSettings::UndoLayerSettings(Layer* layer, const QVariantMap& before, const QVariantMap& after, const QString& text, bool mergeable) :
    QUndoCommand(),
    _layer(layer),
    _before(before),
    _after(after),
    _mergeable(mergeable),
    _timestamp(QDateTime::currentMSecsSinceEpoch()),
    _skipRedo(true)
{
    setText(text.isEmpty() ? translate("Change Settings of Layer %1").arg(layer ? layer->getName() : QString()) : text);
}

int UndoLayerSettings::id() const
{
    return _mergeable ? UndoSupport::MergeId_LayerSettings : -1;
}

bool UndoLayerSettings::mergeWith(const QUndoCommand* other)
{
    const UndoLayerSettings* otherStep = dynamic_cast<const UndoLayerSettings*>(other);
    if((!otherStep) || (!otherStep->_mergeable) || (!_layer) || (otherStep->_layer != _layer) ||
       (otherStep->text() != text()) || (otherStep->_timestamp - _timestamp > UndoSupport::MERGE_WINDOW_MS))
        return false;

    _after = otherStep->_after;
    _timestamp = otherStep->_timestamp;
    if(_before == _after)
        setObsolete(true);

    return true;
}

void UndoLayerSettings::undo()
{
    apply(_before);
}

void UndoLayerSettings::redo()
{
    if(_skipRedo)
    {
        _skipRedo = false;
        return;
    }

    apply(_after);
}

void UndoLayerSettings::apply(const QVariantMap& state)
{
    if(!_layer)
    {
        setObsolete(true);
        return;
    }

    UndoSupport::Guard guard;
    _layer->restoreSettingsState(state);
    refreshPlayer(_layer->getLayerScene());
}
