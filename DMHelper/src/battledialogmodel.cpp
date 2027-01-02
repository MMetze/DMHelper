#include "battledialogmodel.h"
#include "battledialogmodelmonsterbase.h"
#include "battledialogmodelcombatantgroup.h"
#include "battledialogmodelinitiativeevent.h"
#include "dmconstants.h"
#include "campaign.h"
#include "map.h"
#include "layergrid.h"
#include "layertokens.h"
#include "layerreference.h"
#include "encounterbattle.h"
#include "ruleinitiative.h"
#include "undomarker.h"
#include "mapcontent.h"
#include "mapmarkergraphicsitem.h"
#include <QTimer>
#include <QPointer>
#include <QDebug>

// Distance measuring line defaults (also the measuring tools' own defaults)
static const QColor DEFAULT_DISTANCE_LINE_COLOR(Qt::yellow);
static constexpr int DEFAULT_DISTANCE_LINE_TYPE = Qt::SolidLine;
static constexpr int DEFAULT_DISTANCE_LINE_WIDTH = 1;
static constexpr int DEFAULT_DISTANCE_SCALE = 0; // measure with the grid
// The battle's own (legacy) distance scale is in units per this many pixels
static constexpr qreal DISTANCE_SCALE_PIXELS = 1000.0;
static constexpr bool DEFAULT_SHOW_MARKERS = true;

BattleDialogModel::BattleDialogModel(EncounterBattle* encounter, const QString& name, QObject *parent) :
    CampaignObjectBase(name, parent),
    _encounter(encounter),
    _combatants(),
    _effects(),
    _groups(),
    _initiativeEvents(),
    _layerScene(this),
    _map(nullptr),
    _mapRect(),
    _previousMap(nullptr),
    _previousMapRect(),
    _cameraRect(),
    _backgroundColor(Qt::black),
    _showAlive(true),
    _showDead(false),
    _showEffects(true),
    _showMovement(true),
    _combatantTokenType(DMHelper::CombatantTokenType_CharactersAndMonsters),
    _initiativeType(INITIATIVE_TYPE_DEFAULT),
    _initiativePanelCollapsed(false),
    _distanceScale(DEFAULT_DISTANCE_SCALE),
    _distanceLineColor(DEFAULT_DISTANCE_LINE_COLOR),
    _distanceLineType(DEFAULT_DISTANCE_LINE_TYPE),
    _distanceLineWidth(DEFAULT_DISTANCE_LINE_WIDTH),
    _activeCombatant(nullptr),
    _logger(),
    _backgroundImage(),
    _showMarkers(DEFAULT_SHOW_MARKERS),
    _markerList()
{
    if(_encounter)
        connect(this, &BattleDialogModel::dirty, _encounter, &EncounterBattle::dirty);

    connect(&_layerScene, &LayerScene::dirty, this, &BattleDialogModel::dirty);
    connect(&_layerScene, &LayerScene::layerScaleChanged, this, &BattleDialogModel::handleScaleChanged);
    connect(&_layerScene, &LayerScene::layerRemoved, this, &BattleDialogModel::handleLayerRemoved);
    connect(&_logger, &BattleDialogLogger::eventLogged, this, &BattleDialogModel::dirty);
}

BattleDialogModel::~BattleDialogModel()
{
    qDeleteAll(_effects);
    qDeleteAll(_groups);
    qDeleteAll(_initiativeEvents);
    qDeleteAll(_markerList);
    _layerScene.clearLayers();
}

void BattleDialogModel::inputXML(const QDomElement &element, bool isImport)
{
    Q_UNUSED(isImport);

    _backgroundColor = QColor(element.attribute("backgroundColorR", QString::number(0)).toInt(),
                         element.attribute("backgroundColorG", QString::number(0)).toInt(),
                         element.attribute("backgroundColorB", QString::number(0)).toInt());
    _cameraRect = QRectF(element.attribute("cameraRectX", QString::number(0.0)).toDouble(),
                         element.attribute("cameraRectY", QString::number(0.0)).toDouble(),
                         element.attribute("cameraRectWidth", QString::number(0.0)).toDouble(),
                         element.attribute("cameraRectHeight", QString::number(0.0)).toDouble());
    // TODO: Layers - need this as backwards compability
    int gridScale = element.attribute("gridScale", QString::number(DMHelper::STARTING_GRID_SCALE)).toInt();
    _layerScene.setScale(gridScale);

    _showAlive = static_cast<bool>(element.attribute("showAlive", QString::number(1)).toInt());
    _showDead = static_cast<bool>(element.attribute("showDead", QString::number(0)).toInt());
    _showEffects = static_cast<bool>(element.attribute("showEffects", QString::number(1)).toInt());
    _showMovement = static_cast<bool>(element.attribute("showMovement", QString::number(1)).toInt());
    // Battles saved before the initiative display was per battle have no value and follow the global option
    _initiativeType = element.attribute("initiativeType", QString::number(INITIATIVE_TYPE_DEFAULT)).toInt();
    _initiativePanelCollapsed = static_cast<bool>(element.attribute("initiativePanelCollapsed", QString::number(0)).toInt());
    _distanceScale = element.attribute("distanceScale", QString::number(DEFAULT_DISTANCE_SCALE)).toInt();
    _distanceLineColor = QColor(element.attribute("lineColor", DEFAULT_DISTANCE_LINE_COLOR.name()));
    _distanceLineType = element.attribute("lineType", QString::number(DEFAULT_DISTANCE_LINE_TYPE)).toInt();
    _distanceLineWidth = element.attribute("lineWidth", QString::number(DEFAULT_DISTANCE_LINE_WIDTH)).toInt();
    _showMarkers = static_cast<bool>(element.attribute("showMarkers", QString::number(DEFAULT_SHOW_MARKERS)).toInt());

    // Read the map markers
    qDeleteAll(_markerList);
    _markerList.clear();
    QDomElement markersElement = element.firstChildElement(QString("markers"));
    if(!markersElement.isNull())
    {
        QDomElement markerElement = markersElement.firstChildElement(QString("marker"));
        while(!markerElement.isNull())
        {
            UndoMarker* newMarker = new UndoMarker(MapMarker());
            newMarker->inputXML(markerElement, isImport);
            addMarker(newMarker);
            markerElement = markerElement.nextSiblingElement(QString("marker"));
        }
    }

    _logger.inputXML(element.firstChildElement("battlelogger"), isImport);

    // Read combatant groups
    qDeleteAll(_groups);
    _groups.clear();
    QDomElement groupsElement = element.firstChildElement("combatantgroups");
    if(!groupsElement.isNull())
    {
        QDomElement groupElement = groupsElement.firstChildElement("combatantgroup");
        while(!groupElement.isNull())
        {
            BattleDialogModelCombatantGroup* group = new BattleDialogModelCombatantGroup(QString(), this);
            group->inputXML(groupElement);
            _groups.append(group);
            connect(group, &BattleDialogModelCombatantGroup::dirty, this, &BattleDialogModel::dirty);
            groupElement = groupElement.nextSiblingElement("combatantgroup");
        }
    }

    // Read initiative events (synthetic combatants with no map presence)
    qDeleteAll(_initiativeEvents);
    _initiativeEvents.clear();
    QDomElement eventsElement = element.firstChildElement("initiativeevents");
    if(!eventsElement.isNull())
    {
        QDomElement eventElement = eventsElement.firstChildElement("initiativeevent");
        while(!eventElement.isNull())
        {
            BattleDialogModelInitiativeEvent* event = new BattleDialogModelInitiativeEvent(QString(), 0, this);
            event->inputXML(eventElement, isImport);
            appendInitiativeEvent(event);
            eventElement = eventElement.nextSiblingElement("initiativeevent");
        }
    }

    Campaign* campaign = dynamic_cast<Campaign*>(getParentByType(DMHelper::CampaignType_Campaign));
    if(campaign)
    {
        int mapIdInt = DMH_GLOBAL_INVALID_ID;
        QUuid mapId = parseIdString(element.attribute("mapID"), &mapIdInt);
        Map* battleMap = dynamic_cast<Map*>(campaign->getObjectById(mapId));
        if(battleMap)
        {
            QRect mapRect(element.attribute("mapRectX", QString::number(0)).toInt(),
                          element.attribute("mapRectY", QString::number(0)).toInt(),
                          element.attribute("mapRectWidth", QString::number(0)).toInt(),
                          element.attribute("mapRectHeight", QString::number(0)).toInt());

            setMap(battleMap, mapRect);
        }
    }

    QDomElement layersElement = element.firstChildElement(QString("layer-scene"));
    if(!layersElement.isNull())
    {
        _layerScene.inputXML(layersElement, isImport);

        // Set the model for any token layers
        for(int i = 0; i < _layerScene.layerCount(); ++i)
        {
            Layer* layer = _layerScene.layerAt(i);
            if((layer) && (layer->getType() == DMHelper::LayerType_Tokens))
            {
                LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
                if(tokenLayer)
                    tokenLayer->setModel(this);
            }
        }
        _layerScene.postProcessXML(layersElement, isImport);
        sortCombatantsBySortValue();
    }
    else
    {
        if(_map)
        {
            for(int i = 0; i < _map->getLayerScene().layerCount(); ++i)
            {
                Layer* layer = _map->getLayerScene().layerAt(i);
                if(layer)
                    _layerScene.appendLayer(new LayerReference(_map, layer, layer->getOrder()));
            }
        }

        int gridScale = element.attribute("gridScale", QString::number(DMHelper::STARTING_GRID_SCALE)).toInt();
        _layerScene.setScale(gridScale);

        //use the grid Scale to seed the layer scale, if the grid is on, read the rest and create a grid layer
        LayerGrid* gridLayer = nullptr;
        bool gridOn = static_cast<bool>(element.attribute("showGrid",QString::number(1)).toInt());
        if(gridOn)
        {
            gridLayer = new LayerGrid();
            gridLayer->inputXML(element, isImport);
            gridLayer->setName(QString("grid"));
        }

        LayerTokens* tokenLayer = new LayerTokens(this);
        tokenLayer->inputXML(element, isImport);
        tokenLayer->setName(QString("tokens"));
        tokenLayer->setLayerScene(&_layerScene);
        tokenLayer->postProcessXML(campaign, element, isImport);

        int fowPosition = _layerScene.getLayerIndex(_layerScene.getFirst(DMHelper::LayerType_Fow));
        if(fowPosition == -1)
        {
            if(gridLayer)
                _layerScene.appendLayer(gridLayer);
            _layerScene.appendLayer(tokenLayer);
        }
        else
        {
            _layerScene.insertLayer(fowPosition, tokenLayer);
            if(gridLayer)
                _layerScene.insertLayer(fowPosition, gridLayer);
        }
    }

    // Older files could set a distance scale for the whole battle (units per DISTANCE_SCALE_PIXELS pixels). Measuring
    // now uses each grid's distance per square: convert it for the grids. Without a grid the battle keeps the old scale.
    if(_distanceScale > 0)
    {
        bool converted = false;
        const QList<Layer*> gridLayers = _layerScene.getLayers(DMHelper::LayerType_Grid);
        for(Layer* layer : gridLayers)
        {
            LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(layer);
            if(!gridLayer)
                continue;

            GridConfig& config = gridLayer->getConfig();
            const int distancePerSquare = qRound(static_cast<qreal>(_distanceScale) * config.getGridScale() / DISTANCE_SCALE_PIXELS);
            QSignalBlocker blocker(&config);
            config.setDistancePerSquare(qMax(1, distancePerSquare));
            converted = true;
        }

        if(converted)
            _distanceScale = DEFAULT_DISTANCE_SCALE;
    }

    // Todo: Layers - include active ID
    QUuid activeId(element.attribute("activeId"));

    if(!activeId.isNull())
    {
        bool activeFound = false;
        QList<Layer*> tokenLayers = _layerScene.getLayers(DMHelper::LayerType_Tokens);
        foreach(Layer* layer, tokenLayers)
        {
            LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
            if(tokenLayer)
            {
                QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
                foreach(BattleDialogModelCombatant* combatant, combatants)
                {
                    if(combatant->getID() == activeId)
                    {
                        setActiveCombatant(combatant);
                        activeFound = true;
                    }
                }
            }
        }

        // Initiative events have no token layer, so an active event is only
        // found in the event list (they were read above, before this lookup).
        if(!activeFound)
        {
            for(BattleDialogModelInitiativeEvent* event : std::as_const(_initiativeEvents))
            {
                if((event) && (event->getID() == activeId))
                {
                    setActiveCombatant(event);
                    break;
                }
            }
        }
    }

    // Re-establish links to linked items
    QList<Layer*> tokenLayers = _layerScene.getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
            foreach(BattleDialogModelCombatant* combatant, combatants)
            {
                if(!combatant->getLinkedID().isNull())
                    combatant->setLinkedObject(tokenLayer->getObjectById(combatant->getLinkedID()));
            }

            QList<BattleDialogModelEffect*> effects = tokenLayer->getEffects();
            foreach(BattleDialogModelEffect* effect, effects)
            {
                if(!effect->getLinkedID().isNull())
                    effect->setLinkedObject(tokenLayer->getObjectById(effect->getLinkedID()));
            }
        }
    }
}

void BattleDialogModel::copyValues(const CampaignObjectBase* other)
{
    const BattleDialogModel* otherModel = dynamic_cast<const BattleDialogModel*>(other);
    if(!otherModel)
        return;

    _backgroundColor = otherModel->_backgroundColor;
    _cameraRect = otherModel->_cameraRect;
    _showAlive = otherModel->_showAlive;
    _showDead = otherModel->_showDead;
    _showEffects = otherModel->_showEffects;
    _showMovement = otherModel->_showMovement;
    _initiativeType = otherModel->_initiativeType;
    _initiativePanelCollapsed = otherModel->_initiativePanelCollapsed;
    _distanceScale = otherModel->_distanceScale;
    _distanceLineColor = otherModel->_distanceLineColor;
    _distanceLineType = otherModel->_distanceLineType;
    _distanceLineWidth = otherModel->_distanceLineWidth;
    _showMarkers = otherModel->_showMarkers;

    qDeleteAll(_markerList);
    _markerList.clear();
    for(UndoMarker* marker : otherModel->_markerList)
    {
        if(marker)
            addMarker(marker->clone());
    }

    _logger = otherModel->_logger;

    _layerScene.copyValues(&otherModel->_layerScene);

    CampaignObjectBase::copyValues(other);
}

int BattleDialogModel::getObjectType() const
{
    return DMHelper::CampaignType_BattleContent;
}

const CampaignObjectBase* BattleDialogModel::getParentByType(int parentType) const
{
    if(parentType == DMHelper::CampaignType_BattleContent)
        return this;

    if(!_encounter)
        return nullptr;

    if(parentType == _encounter->getObjectType())
        return _encounter;

    return _encounter->getParentByType(parentType);
}

CampaignObjectBase* BattleDialogModel::getParentByType(int parentType)
{
    if(parentType == DMHelper::CampaignType_BattleContent)
        return this;

    if(!_encounter)
        return nullptr;

    if(parentType == _encounter->getObjectType())
        return _encounter;

    return _encounter->getParentByType(parentType);
}

const CampaignObjectBase* BattleDialogModel::getParentById(const QUuid& id) const
{
    if(id == getID())
        return this;

    if(!_encounter)
        return nullptr;

    if(id == _encounter->getID())
        return _encounter;

    return _encounter->getParentById(id);
}

CampaignObjectBase* BattleDialogModel::getParentById(const QUuid& id)
{
    if(id == getID())
        return this;

    if(!_encounter)
        return nullptr;

    if(id == _encounter->getID())
        return _encounter;

    return _encounter->getParentById(id);
}

QGraphicsItem* BattleDialogModel::getObjectItem(BattleDialogModelObject* object) const
{
    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(object);
    BattleDialogModelEffect* effect = dynamic_cast<BattleDialogModelEffect*>(object);

    QList<Layer*> tokenLayers = _layerScene.getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            QGraphicsItem* item = nullptr;
            if(combatant)
                item = tokenLayer->getCombatantItem(combatant);
            else if(effect)
                item = tokenLayer->getEffectItem(effect);

            if(item)
                return item;
        }
    }

    return nullptr;
}

QList<BattleDialogModelCombatant*> BattleDialogModel::getCombatantList() const
{
    return _combatants;
}

int BattleDialogModel::getCombatantCount() const
{
    return _combatants.count();
}

BattleDialogModelCombatant* BattleDialogModel::getCombatant(int index) const
{
    if((index < 0) || (index >= _combatants.count()))
        return nullptr;
    else
        return _combatants.at(index);
}

BattleDialogModelCombatant* BattleDialogModel::getCombatantById(QUuid combatantId) const
{
    for(BattleDialogModelCombatant* combatant : _combatants)
    {
        if((combatant) && (combatant->getCombatant()) && (combatant->getCombatant()->getID() == combatantId))
            return combatant;
    }

    return nullptr;
}

int BattleDialogModel::getCombatantIndex(BattleDialogModelCombatant* combatant) const
{
    return combatant ? _combatants.indexOf(combatant) : -1;
}

void BattleDialogModel::moveCombatant(int fromIndex, int toIndex)
{
    if((fromIndex < 0) || (fromIndex >= _combatants.size()) || (toIndex < 0) || (toIndex >= _combatants.size()))
    {
        qDebug() << "[Battle Dialog Model] ERROR: move from or to an invalid index! from: " << fromIndex << ", to: " << toIndex;
        return;
    }

    _combatants.move(fromIndex, toIndex);
    resetCombatantSortValues();

    emit combatantListChanged();
    emit dirty();
}

void BattleDialogModel::removeCombatant(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QList<Layer*> tokenLayers = _layerScene.getLayers(DMHelper::LayerType_Tokens);
    for(Layer* layer : tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if((tokenLayer) && (tokenLayer->containsCombatant(combatant)))
        {
            tokenLayer->removeCombatant(combatant);
            if(_activeCombatant == combatant)
                setActiveCombatant(nullptr);

            delete combatant;
            return;
        }
    }
}

void BattleDialogModel::handleLayerRemoved(Layer* layer)
{
    // A deleted token layer takes its combatants and effects with it. Without this they stay in the initiative
    // list pointing at the deleted layer. layerRemoved is emitted while the layer still exists and only for a
    // single removal (not by clearLayers), so the battle itself is not being torn down here.
    LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
    if(!tokenLayer)
        return;

    const QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
    for(BattleDialogModelCombatant* combatant : combatants)
    {
        if(!combatant)
            continue;

        if(_activeCombatant == combatant)
            setActiveCombatant(nullptr);

        // Remove from the layer first: combatantRemoved lets the frame drop the widget while the group id is intact
        tokenLayer->removeCombatant(combatant);
        removeCombatantFromGroup(combatant);
        delete combatant;
    }

    const QList<BattleDialogModelEffect*> effects = tokenLayer->getEffects();
    for(BattleDialogModelEffect* effect : effects)
    {
        if(!effect)
            continue;

        tokenLayer->removeEffect(effect);
        delete effect;
    }
}

void BattleDialogModel::appendCombatant(BattleDialogModelCombatant* combatant, LayerTokens* targetLayer)
{
    if(!combatant)
        return;

    LayerTokens* layer = (targetLayer ? targetLayer : dynamic_cast<LayerTokens*>(_layerScene.getPriority(DMHelper::LayerType_Tokens)));
    if(!layer)
        return;

    layer->addCombatant(combatant);
}

void BattleDialogModel::appendCombatantToList(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    _combatants.append(combatant);
    combatant->setSortPosition(combatant->getSortPosition() >= 0 ? combatant->getSortPosition() : _combatants.count() - 1);

    // For a character addition, connect to the destroyed signal
    if((combatant->getCombatantType() == DMHelper::CombatantType_Character) && (combatant->getCombatant()))
        connect(combatant->getCombatant(), &CampaignObjectBase::campaignObjectDestroyed, this, &BattleDialogModel::characterDestroyed);

    // For a monster addition, also react to image changes
    if((combatant->getCombatantType() == DMHelper::CombatantType_Monster))
    {
        BattleDialogModelMonsterBase* monster = dynamic_cast<BattleDialogModelMonsterBase*>(combatant);
        if(monster)
            connect(monster, &BattleDialogModelMonsterBase::imageChanged, this, &BattleDialogModel::combatantListChanged);
    }

    emit combatantAdded(combatant);
    emit combatantListChanged();
    emit dirty();
}

void BattleDialogModel::removeCombatantFromList(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    if(!_combatants.removeOne(combatant))
        return;

    if((combatant->getCombatantType() == DMHelper::CombatantType_Character) && (combatant->getCombatant()))
        disconnect(combatant->getCombatant(), &CampaignObjectBase::campaignObjectDestroyed, this, &BattleDialogModel::characterDestroyed);

    if(combatant->getCombatantType() == DMHelper::CombatantType_Monster)
    {
        BattleDialogModelMonsterBase* monster = dynamic_cast<BattleDialogModelMonsterBase*>(combatant);
        if(monster)
            disconnect(monster, &BattleDialogModelMonsterBase::imageChanged, this, &BattleDialogModel::combatantListChanged);
    }

    resetCombatantSortValues();

    emit combatantRemoved(combatant);
    emit combatantListChanged();
    emit dirty();
}

bool BattleDialogModel::isCombatantInList(Combatant* combatant) const
{
    if(!combatant)
        return false;

    if(_combatants.isEmpty())
        return false;

    QListIterator<BattleDialogModelCombatant*> it(_combatants);
    while(it.hasNext())
    {
        BattleDialogModelCombatant* listCombatant = it.next();
        if((listCombatant) && (listCombatant->getCombatant()) && (listCombatant->getCombatant()->getID() == combatant->getID()))
            return true;
    }

    return false;
}

QList<BattleDialogModelInitiativeEvent*> BattleDialogModel::getInitiativeEvents() const
{
    return _initiativeEvents;
}

void BattleDialogModel::appendInitiativeEvent(BattleDialogModelInitiativeEvent* event)
{
    if(!event)
        return;

    _initiativeEvents.append(event);
    appendCombatantToList(event);
}

void BattleDialogModel::removeInitiativeEvent(BattleDialogModelInitiativeEvent* event)
{
    if(!event)
        return;

    takeInitiativeEvent(event);
    delete event;
}

void BattleDialogModel::takeInitiativeEvent(BattleDialogModelInitiativeEvent* event)
{
    if((!event) || (!_initiativeEvents.contains(event)))
        return;

    if(_activeCombatant == event)
        setActiveCombatant(nullptr);

    _initiativeEvents.removeOne(event);
    removeCombatantFromList(event);
}

bool BattleDialogModel::hasInitiativeEvent(BattleDialogModelInitiativeEvent* event) const
{
    return (event) && (_initiativeEvents.contains(event));
}

QList<BattleDialogModelCombatantGroup*> BattleDialogModel::getGroups() const
{
    return _groups;
}

BattleDialogModelCombatantGroup* BattleDialogModel::getGroup(const QUuid& groupId) const
{
    for(BattleDialogModelCombatantGroup* group : _groups)
    {
        if(group && group->getId() == groupId)
            return group;
    }
    return nullptr;
}

QList<BattleDialogModelCombatant*> BattleDialogModel::getGroupMembers(const QUuid& groupId) const
{
    QList<BattleDialogModelCombatant*> members;
    if(groupId.isNull())
        return members;

    for(BattleDialogModelCombatant* combatant : _combatants)
    {
        if(combatant && combatant->getGroupId() == groupId)
            members.append(combatant);
    }
    return members;
}

BattleDialogModelCombatantGroup* BattleDialogModel::createGroup(const QString& name, const QList<BattleDialogModelCombatant*>& members)
{
    if(members.isEmpty())
        return nullptr;

    BattleDialogModelCombatantGroup* group = new BattleDialogModelCombatantGroup(name, this);

    for(BattleDialogModelCombatant* combatant : members)
    {
        if(combatant)
            combatant->setGroupId(group->getId());
    }

    _groups.append(group);
    connect(group, &BattleDialogModelCombatantGroup::dirty, this, &BattleDialogModel::dirty);

    emit groupAdded(group->getId());
    emit dirty();
    return group;
}

void BattleDialogModel::addGroup(BattleDialogModelCombatantGroup* group)
{
    if(!group)
        return;

    group->setParent(this);
    _groups.append(group);
    connect(group, &BattleDialogModelCombatantGroup::dirty, this, &BattleDialogModel::dirty);

    emit groupAdded(group->getId());
    emit dirty();
}

void BattleDialogModel::removeGroup(const QUuid& groupId)
{
    for(int i = 0; i < _groups.count(); ++i)
    {
        if(_groups.at(i) && _groups.at(i)->getId() == groupId)
        {
            BattleDialogModelCombatantGroup* group = _groups.takeAt(i);
            delete group;
            emit groupRemoved(groupId);
            emit dirty();
            return;
        }
    }
}

void BattleDialogModel::ungroupCombatants(const QUuid& groupId)
{
    if(groupId.isNull())
        return;

    for(BattleDialogModelCombatant* combatant : _combatants)
    {
        if(combatant && combatant->getGroupId() == groupId)
            combatant->setGroupId(QUuid());
    }

    removeGroup(groupId);
}

void BattleDialogModel::removeCombatantFromGroup(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QUuid groupId = combatant->getGroupId();
    if(groupId.isNull())
        return;

    combatant->setGroupId(QUuid());

    // Remove the group only when it becomes empty.
    QList<BattleDialogModelCombatant*> remaining = getGroupMembers(groupId);
    if(remaining.isEmpty())
    {
        removeGroup(groupId);
    }
    else
    {
        emit groupChanged(groupId);
        emit dirty();
    }
}

QList<BattleDialogModelEffect*> BattleDialogModel::getEffectList() const
{
    return _effects;
}

int BattleDialogModel::getEffectCount() const
{
    return _effects.count();
}

BattleDialogModelEffect* BattleDialogModel::getEffect(int index) const
{
    if((index < 0) || (index >= _effects.count()))
        return nullptr;
    else
        return _effects.at(index);
}

BattleDialogModelEffect* BattleDialogModel::getEffectById(QUuid effectId) const
{
    for(BattleDialogModelEffect* effect : _effects)
    {
        if((effect) && (effect->getID() == effectId))
            return effect;
    }

    return nullptr;
}

void BattleDialogModel::removeEffect(BattleDialogModelEffect* effect)
{
    if(!effect)
        return;

    QList<Layer*> tokenLayers = _layerScene.getLayers(DMHelper::LayerType_Tokens);
    for(Layer* layer : tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if((tokenLayer) && (tokenLayer->containsEffect(effect)))
        {
            tokenLayer->removeEffect(effect);
            delete effect;
            return;
        }
    }
}

void BattleDialogModel::appendEffect(BattleDialogModelEffect* effect)
{
    if(!effect)
        return;

    LayerTokens* layer = dynamic_cast<LayerTokens*>(_layerScene.getPriority(DMHelper::LayerType_Tokens));
    if(!layer)
        return;

    layer->addEffect(effect);
}

void BattleDialogModel::appendEffectToList(BattleDialogModelEffect* effect)
{
    if(!effect)
        return;

    _effects.append(effect);

    emit effectListChanged();
    emit dirty();
}

void BattleDialogModel::removeEffectFromList(BattleDialogModelEffect* effect)
{
    if(!effect)
        return;

    if(!_effects.removeOne(effect))
        return;

    emit effectListChanged();
    emit dirty();
}

LayerTokens* BattleDialogModel::getLayerFromEffect(BattleDialogModelEffect* effect)
{
    return getLayerFromEffect(_layerScene.getLayers(DMHelper::LayerType_Tokens), effect);
}

LayerTokens* BattleDialogModel::getLayerFromEffect(QList<Layer*> tokenLayers, BattleDialogModelEffect* effect)
{
    if((tokenLayers.isEmpty()) || (!effect))
        return nullptr;

    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if((tokenLayer) && (tokenLayer->containsEffect(effect)))
            return tokenLayer;
    }

    return nullptr;
}

int BattleDialogModel::getGridScale() const
{
    return _layerScene.getScale();
}

Map* BattleDialogModel::getMap() const
{
    return _map;
}

const QRect& BattleDialogModel::getMapRect() const
{
    return _mapRect;
}

const QRect& BattleDialogModel::getPreviousMapRect() const
{
    return _previousMapRect;
}

Map* BattleDialogModel::getPreviousMap() const
{
    return _previousMap;
}

QRectF BattleDialogModel::getCameraRect() const
{
    return _cameraRect;
}

QColor BattleDialogModel::getBackgroundColor() const
{
    return _backgroundColor;
}

bool BattleDialogModel::getShowAlive() const
{
    return _showAlive;
}

bool BattleDialogModel::getShowDead() const
{
    return _showDead;
}

bool BattleDialogModel::getShowEffects() const
{
    return _showEffects;
}

bool BattleDialogModel::getShowMovement() const
{
    return _showMovement;
}

int BattleDialogModel::getCombatantTokenType() const
{
    return _combatantTokenType;
}

int BattleDialogModel::getInitiativeType() const
{
    return _initiativeType;
}

bool BattleDialogModel::getInitiativePanelCollapsed() const
{
    return _initiativePanelCollapsed;
}

int BattleDialogModel::getDistanceScale() const
{
    return _distanceScale;
}

QColor BattleDialogModel::getDistanceLineColor() const
{
    return _distanceLineColor;
}

int BattleDialogModel::getDistanceLineType() const
{
    return _distanceLineType;
}

int BattleDialogModel::getDistanceLineWidth() const
{
    return _distanceLineWidth;
}

const BattleDialogLogger& BattleDialogModel::getLogger() const
{
    return _logger;
}

BattleDialogLogger& BattleDialogModel::getLogger()
{
    return _logger;
}

BattleDialogModelCombatant* BattleDialogModel::getActiveCombatant() const
{
    return _activeCombatant;
}

QImage BattleDialogModel::getBackgroundImage() const
{
    return _backgroundImage;
}

bool BattleDialogModel::getShowMarkers() const
{
    return _showMarkers;
}

QList<UndoMarker*> BattleDialogModel::getMarkers() const
{
    return _markerList;
}

int BattleDialogModel::getMarkerCount() const
{
    return _markerList.count();
}

void BattleDialogModel::addMarker(UndoMarker* marker)
{
    if((!marker) || (_markerList.contains(marker)))
        return;

    connect(marker, &UndoMarker::mapMarkerMoved, this, &BattleDialogModel::mapMarkerMoved);
    connect(marker, &UndoMarker::mapMarkerEdited, this, &BattleDialogModel::mapMarkerEdited);
    connect(marker, &UndoMarker::mapMarkerActivated, this, &BattleDialogModel::mapMarkerActivated);

    _markerList.append(marker);
    emit markersChanged();
}

void BattleDialogModel::removeMarker(UndoMarker* marker)
{
    if((!marker) || (!_markerList.removeOne(marker)))
        return;

    disconnect(marker, nullptr, this, nullptr);

    // The removal can be triggered from inside the marker item's own mouse handling, so the item and the
    // marker are only deleted once control is back in the event loop
    if(marker->getMarkerItem())
        marker->getMarkerItem()->setVisible(false);
    QTimer::singleShot(0, marker, [marker]() {
        marker->cleanupMarkerItem();
        marker->deleteLater();
    });

    emit markersChanged();
}

void BattleDialogModel::takeMarker(UndoMarker* marker)
{
    if((!marker) || (!_markerList.removeOne(marker)))
        return;

    disconnect(marker, nullptr, this, nullptr);

    // Like removeMarker, the graphics item goes once control is back in the event loop, unless the marker came back
    if(marker->getMarkerItem())
        marker->getMarkerItem()->setVisible(false);
    QPointer<BattleDialogModel> model(this);
    QTimer::singleShot(0, marker, [model, marker]() {
        if((!model) || (!model->_markerList.contains(marker)))
            marker->cleanupMarkerItem();
    });

    emit markersChanged();
}

LayerScene& BattleDialogModel::getLayerScene()
{
    return _layerScene;
}

const LayerScene& BattleDialogModel::getLayerScene() const
{
    return _layerScene;
}

void BattleDialogModel::clearLegacyMap()
{
    if(_map)
        disconnect(_map, &CampaignObjectBase::campaignObjectDestroyed, this, &BattleDialogModel::mapDestroyed);
    if(_previousMap)
        disconnect(_previousMap, &CampaignObjectBase::campaignObjectDestroyed, this, &BattleDialogModel::mapDestroyed);

    _map = nullptr;
    _previousMap = nullptr;
}

void BattleDialogModel::setMap(Map* map, const QRect& mapRect)
{
    if(_map == map)
        return;

    _previousMap = _map;
    _map = map;

    disconnect(_previousMap, &CampaignObjectBase::campaignObjectDestroyed, this, &BattleDialogModel::mapDestroyed);
    connect(_map, &CampaignObjectBase::campaignObjectDestroyed, this, &BattleDialogModel::mapDestroyed);

    _previousMapRect = _mapRect;
    _mapRect = mapRect;

    if((_map) && (_previousMap != _map) && (_combatants.count() > 0))
    {
        _map->initialize();

        // TODO: Layers


        QRect mapRect(QPoint(), _map->getBackgroundImage().size());
        qDebug() << "[Battle Dialog Model] new map set in model: " << _map->getFileName() << " and setting all contents outside the map to the middle.";
        for(BattleDialogModelCombatant* combatant : _combatants)
        {
            if((combatant) && (!mapRect.contains(combatant->getPosition().toPoint())))
                combatant->setPosition(QPointF(_mapRect.x() + _mapRect.width() / 2, _mapRect.y() + _mapRect.height() / 2));
        }
    }

    emit mapChanged(_map);
    emit dirty();
}

void BattleDialogModel::setMapRect(const QRect& mapRect)
{
    if(_mapRect != mapRect)
    {
        _mapRect = mapRect;
        emit mapRectChanged(_mapRect);
    }
}

void BattleDialogModel::setCameraRect(const QRectF& rect)
{
    if(_cameraRect != rect)
    {
        _cameraRect = rect;
        emit cameraRectChanged(_cameraRect);
        emit dirty();
    }
}

void BattleDialogModel::setBackgroundColor(const QColor& color)
{
    if(_backgroundColor != color)
    {
        _backgroundColor = color;
        emit backgroundColorChanged(color);
        emit dirty();
    }
}

void BattleDialogModel::setShowAlive(bool showAlive)
{
    if(_showAlive != showAlive)
    {
        _showAlive = showAlive;
        emit showAliveChanged(_showAlive);
        emit dirty();
    }
}

void BattleDialogModel::setShowDead(bool showDead)
{
    if(_showDead != showDead)
    {
        _showDead = showDead;
        emit showDeadChanged(_showDead);
        emit dirty();
    }
}

void BattleDialogModel::setShowEffects(bool showEffects)
{
    if(_showEffects != showEffects)
    {
        _showEffects = showEffects;
        emit showEffectsChanged(_showEffects);
        emit dirty();
    }
}

void BattleDialogModel::setShowMovement(bool showMovement)
{
    if(_showMovement != showMovement)
    {
        _showMovement = showMovement;
        emit showMovementChanged(_showMovement);
        emit dirty();
    }
}

void BattleDialogModel::setCombatantTokenType(int combatantTokenType)
{
    _combatantTokenType = combatantTokenType;
}

void BattleDialogModel::setInitiativeType(int initiativeType)
{
    if(_initiativeType != initiativeType)
    {
        _initiativeType = initiativeType;
        emit initiativeTypeChanged(_initiativeType);
        emit dirty();
    }
}

void BattleDialogModel::setInitiativePanelCollapsed(bool collapsed)
{
    if(_initiativePanelCollapsed != collapsed)
    {
        _initiativePanelCollapsed = collapsed;
        emit initiativePanelCollapsedChanged(_initiativePanelCollapsed);
        emit dirty();
    }
}

void BattleDialogModel::setDistanceScale(int distanceScale)
{
    if(distanceScale < 0)
        distanceScale = DEFAULT_DISTANCE_SCALE;

    if(_distanceScale != distanceScale)
    {
        _distanceScale = distanceScale;
        emit distanceScaleChanged(_distanceScale);
        emit dirty();
    }
}

void BattleDialogModel::setDistanceLineColor(const QColor& color)
{
    if(_distanceLineColor != color)
    {
        _distanceLineColor = color;
        emit distanceLineColorChanged(_distanceLineColor);
        emit dirty();
    }
}

void BattleDialogModel::setDistanceLineType(int lineType)
{
    if(_distanceLineType != lineType)
    {
        _distanceLineType = lineType;
        emit distanceLineTypeChanged(_distanceLineType);
        emit dirty();
    }
}

void BattleDialogModel::setDistanceLineWidth(int lineWidth)
{
    if(_distanceLineWidth != lineWidth)
    {
        _distanceLineWidth = lineWidth;
        emit distanceLineWidthChanged(_distanceLineWidth);
        emit dirty();
    }
}

void BattleDialogModel::setActiveCombatant(BattleDialogModelCombatant* activeCombatant)
{
    if(_activeCombatant != activeCombatant)
    {
        _activeCombatant = activeCombatant;
        emit activeCombatantChanged(_activeCombatant);
        emit dirty();
    }
}

void BattleDialogModel::setBackgroundImage(QImage backgroundImage)
{
    if(_backgroundImage != backgroundImage)
    {
        _backgroundImage = backgroundImage;
        emit backgroundImageChanged(_backgroundImage);
        emit dirty();
    }
}

void BattleDialogModel::setShowMarkers(bool showMarkers)
{
    if(_showMarkers != showMarkers)
    {
        _showMarkers = showMarkers;
        emit showMarkersChanged(_showMarkers);
        emit dirty();
    }
}

void BattleDialogModel::markerChanged()
{
    emit markersChanged();
    emit dirty();
}

void BattleDialogModel::sortCombatants()
{
    Campaign* campaign = dynamic_cast<Campaign*>(getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return;

    RuleInitiative* ruleInitiative = campaign->getRuleset().getRuleInitiative();
    if(!ruleInitiative)
        return;

    // Sort the flat combatant list with a single comparator. Two rules:
    //   1. A combatant in a group is placed using the group's own initiative,
    //      not its individual initiative. Members of the same group always
    //      end up adjacent because they share the same placement key.
    //   2. Comparisons within the same group, and tie-breaks between any two
    //      combatants whose effective initiatives are equal, are delegated to
    //      RuleInitiative::compareCombatants so each ruleset stays in charge
    //      of its own ordering rules (5e dex tiebreak, 2e weapon-speed, etc.).
    auto effectiveInitiative = [this](const BattleDialogModelCombatant* c) -> int {
        if(!c)
            return 0;
        const QUuid gid = c->getGroupId();
        if(!gid.isNull())
        {
            if(BattleDialogModelCombatantGroup* group = getGroup(gid))
                return group->getInitiative();
        }
        return c->getInitiative();
    };

    std::sort(_combatants.begin(), _combatants.end(),
              [&effectiveInitiative, ruleInitiative]
              (const BattleDialogModelCombatant* a, const BattleDialogModelCombatant* b) {
        if((!a) || (!b))
            return false;

        const QUuid ga = a->getGroupId();
        const QUuid gb = b->getGroupId();

        // Same group: ruleset decides intra-group order.
        if((!ga.isNull()) && (ga == gb))
            return ruleInitiative->compareCombatants(a, b);

        const int ia = effectiveInitiative(a);
        const int ib = effectiveInitiative(b);
        if(ia != ib)
            return ruleInitiative->initiativeValueGoesFirst(ia, ib);

        // Same effective initiative across different groups (or one
        // ungrouped): fall through to the ruleset comparator for a
        // deterministic tiebreak.
        return ruleInitiative->compareCombatants(a, b);
    });

    resetCombatantSortValues();

    emit initiativeOrderChanged();
    emit dirty();
}

void BattleDialogModel::sortCombatantsBySortValue()
{
    std::sort(_combatants.begin(), _combatants.end(), CompareCombatantsBySortValue);
    emit initiativeOrderChanged();
    emit dirty();
}

void BattleDialogModel::mapDestroyed(const QUuid& id)
{
    Q_UNUSED(id);
    // TODO: Layers
    setMap(nullptr, QRect());
}

void BattleDialogModel::characterDestroyed(const QUuid& destroyedId)
{
    for(int i = 0; i < _combatants.count(); ++i)
    {
        BattleDialogModelCombatant* combatant = _combatants.at(i);
        if((combatant) &&
           (combatant->getCombatantType() == DMHelper::CombatantType_Character) &&
           (combatant->getCombatant()) &&
           (combatant->getCombatant()->getID() == destroyedId))
        {
            removeCombatant(combatant);
            return;
        }
    }
}

void BattleDialogModel::handleScaleChanged(Layer* layer)
{
    if(!layer)
        return;

    Layer* selectedLayer = _layerScene.getSelectedLayer();
    if(!selectedLayer)
        return;

    Layer* nearestLayer = _layerScene.getNearest(selectedLayer, DMHelper::LayerType_Grid);
    if(nearestLayer != layer)
        return;

    LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(nearestLayer);
    if(gridLayer)
        emit gridScaleChanged(gridLayer->getConfig());
}

void BattleDialogModel::resetCombatantSortValues()
{
    for(int i = 0; i < _combatants.count(); ++i)
    {
        BattleDialogModelCombatant* combatant = _combatants.at(i);
        if(combatant)
            combatant->setSortPosition(i);
    }
}

QDomElement BattleDialogModel::createOutputXML(QDomDocument &doc)
{
    return doc.createElement("battle");
}

void BattleDialogModel::internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport)
{
    element.setAttribute("mapID", _map ? _map->getID().toString() : QUuid().toString());
    element.setAttribute("mapRectX", _mapRect.x());
    element.setAttribute("mapRectY", _mapRect.y());
    element.setAttribute("mapRectWidth", _mapRect.width());
    element.setAttribute("mapRectHeight", _mapRect.height());
    element.setAttribute("cameraRectX", _cameraRect.x());
    element.setAttribute("cameraRectY", _cameraRect.y());
    element.setAttribute("cameraRectWidth", _cameraRect.width());
    element.setAttribute("cameraRectHeight", _cameraRect.height());
    element.setAttribute("backgroundColorR", _backgroundColor.red());
    element.setAttribute("backgroundColorG", _backgroundColor.green());
    element.setAttribute("backgroundColorB", _backgroundColor.blue());
    element.setAttribute("background", _mapRect.height());
    element.setAttribute("showAlive", _showAlive);
    element.setAttribute("showDead", _showDead);
    element.setAttribute("showEffects", _showEffects);
    element.setAttribute("showMovement", _showMovement);
    if(_initiativeType != INITIATIVE_TYPE_DEFAULT)
        element.setAttribute("initiativeType", _initiativeType);
    if(_initiativePanelCollapsed)
        element.setAttribute("initiativePanelCollapsed", _initiativePanelCollapsed);
    if(_distanceScale != DEFAULT_DISTANCE_SCALE)
        element.setAttribute("distanceScale", _distanceScale);
    if(_distanceLineColor != DEFAULT_DISTANCE_LINE_COLOR)
        element.setAttribute("lineColor", _distanceLineColor.name());
    if(_distanceLineType != DEFAULT_DISTANCE_LINE_TYPE)
        element.setAttribute("lineType", _distanceLineType);
    if(_distanceLineWidth != DEFAULT_DISTANCE_LINE_WIDTH)
        element.setAttribute("lineWidth", _distanceLineWidth);
    element.setAttribute("activeId", _activeCombatant ? _activeCombatant->getID().toString() : QUuid().toString());
    if(_showMarkers != DEFAULT_SHOW_MARKERS)
        element.setAttribute("showMarkers", _showMarkers);

    _logger.outputXML(doc, element, targetDirectory, isExport);

    if(!_markerList.isEmpty())
    {
        QDomElement markersElement = doc.createElement("markers");
        for(UndoMarker* marker : std::as_const(_markerList))
        {
            if(marker)
            {
                QDomElement markerElement = doc.createElement("marker");
                marker->outputXML(doc, markerElement, targetDirectory, isExport);
                markersElement.appendChild(markerElement);
            }
        }
        element.appendChild(markersElement);
    }

    if(!_groups.isEmpty())
    {
        QDomElement groupsElement = doc.createElement("combatantgroups");
        for(BattleDialogModelCombatantGroup* group : _groups)
        {
            if(group)
                groupsElement.appendChild(group->createOutputXML(doc));
        }
        element.appendChild(groupsElement);
    }

    if(!_initiativeEvents.isEmpty())
    {
        QDomElement eventsElement = doc.createElement("initiativeevents");
        for(BattleDialogModelInitiativeEvent* event : _initiativeEvents)
        {
            if(event)
                event->outputXML(doc, eventsElement, targetDirectory, isExport);
        }
        element.appendChild(eventsElement);
    }

    CampaignObjectBase::internalOutputXML(doc, element, targetDirectory, isExport);
}

bool BattleDialogModel::belongsToObject(QDomElement& element)
{
    Q_UNUSED(element);

    // Don't auto-input any child objects of the battle. The battle will handle this itself.
    return true;
}

/*
bool BattleDialogModel::CompareCombatants(const BattleDialogModelCombatant* a, const BattleDialogModelCombatant* b)
{
    if((!a)||(!b))
        return false;

    if(a->getInitiative() == b->getInitiative())
    {
        return a->getDexterity() > b->getDexterity();
    }
    else
    {
        return a->getInitiative() > b->getInitiative();
    }
}
*/

bool BattleDialogModel::CompareCombatantsBySortValue(const BattleDialogModelCombatant* a, const BattleDialogModelCombatant* b)
{
    if((!a)||(!b))
        return false;

    return a->getSortPosition() < b->getSortPosition();
}
