#include "legacymapconverter.h"
#include "map.h"
#include "encounterbattle.h"
#include "battledialogmodel.h"
#include "layerscene.h"
#include "layergrid.h"
#include "layertokens.h"
#include "layerreference.h"
#include "undomarker.h"
#include "party.h"
#include "dmconstants.h"
#include <QDebug>

// A map marker at icon scale 100 was this many party-scale units across; a battle marker at icon scale 100 is one
// grid square. Used to keep converted markers the same size.
static constexpr qreal MAP_MARKER_FULL_SIZE_PER_PARTY_SCALE = 40.0;
static constexpr int MINIMUM_MARKER_ICON_SCALE = 1;
// The map's party icon was drawn this many pixels smaller than the party scale (as battle tokens are)
static constexpr int PARTY_ICON_SCALE_MARGIN = 2;
// Name of the token layer that carries a converted map's party icon (as created by BattleFrame)
static const char* const PARTY_LAYER_NAME = "Party";

int LegacyMapConverter::convert(CampaignObjectBase* root)
{
    if(!root)
        return 0;

    // Parents come before their children, so a map inside a map is converted after its new parent battle exists
    const QList<CampaignObjectBase*> maps = root->getChildObjectsByType(DMHelper::CampaignType_Map);
    if(maps.isEmpty())
        return 0;

    qDebug() << "[LegacyMapConverter] Converting " << maps.count() << " legacy maps to battles";

    int converted = 0;
    for(CampaignObjectBase* object : maps)
    {
        Map* map = dynamic_cast<Map*>(object);
        if(!map)
            continue;

        if(convertMap(map, root))
            ++converted;
    }

    // No battle may keep a link to a map: the maps are gone, and the link is not saved again once it is empty
    const QList<CampaignObjectBase*> battles = root->getChildObjectsByType(DMHelper::CampaignType_Battle);
    for(CampaignObjectBase* object : battles)
    {
        EncounterBattle* battle = dynamic_cast<EncounterBattle*>(object);
        if((battle) && (battle->getBattleDialogModel()))
            battle->getBattleDialogModel()->clearLegacyMap();
    }

    qDebug() << "[LegacyMapConverter] Converted " << converted << " of " << maps.count() << " legacy maps";
    return converted;
}

EncounterBattle* LegacyMapConverter::convertMap(Map* map, CampaignObjectBase* root)
{
    if(!map)
        return nullptr;

    CampaignObjectBase* parentObject = qobject_cast<CampaignObjectBase*>(map->parent());
    if(!parentObject)
    {
        qDebug() << "[LegacyMapConverter] ERROR: map has no parent, not converted: " << map->getName() << ", ID: " << map->getID();
        return nullptr;
    }

    qDebug() << "[LegacyMapConverter] Converting map " << map->getTreePath() << ", ID: " << map->getID();

    // Build the battle completely before anything is taken from the map
    EncounterBattle* battle = new EncounterBattle(map->getName());
    battle->setID(map->getID());
    battle->_audioTrackId = map->getAudioTrackId(); // nothing played a map's track, so playAudio is dropped

    BattleDialogModel* model = new BattleDialogModel(battle);
    model->setBackgroundColor(map->getBackgroundColor());
    model->setMapRect(map->getMapRect());
    model->setCameraRect(QRectF(map->getCameraRect()));
    model->setDistanceLineColor(map->getDistanceLineColor());
    model->setDistanceLineType(map->getDistanceLineType());
    model->setDistanceLineWidth(map->getDistanceLineWidth());
    model->setDistanceScale(map->getMapScale());
    model->setShowMarkers(map->getShowMarkers());
    model->setInitiativeType(DMHelper::InitiativeType_None);
    model->setInitiativePanelCollapsed(true);
    battle->_battleModel = model;

    // Take the map's place in the tree: same row, expansion and icon, and its children
    battle->setRow(map->getRow());
    battle->setExpanded(map->getExpanded());
    battle->setIconFile(map->getIconFile());

    const QList<CampaignObjectBase*> children = map->getChildObjects();
    for(CampaignObjectBase* child : children)
    {
        if((child) && (child != &map->getLayerScene()))
            battle->addObject(child);
    }

    parentObject->addObject(battle);

    // The battle is in the tree now, so the party can be found through the campaign
    moveLayers(map, battle);
    moveMarkers(map, battle);
    moveParty(map, battle);
    battle->connectModelLayers();

    replaceMapReferences(root, map, battle);

    parentObject->removeObject(map);
    delete map;

    return battle;
}

void LegacyMapConverter::moveLayers(Map* map, EncounterBattle* battle)
{
    BattleDialogModel* model = battle->getBattleDialogModel();
    LayerScene& mapScene = map->getLayerScene();
    LayerScene& battleScene = model->getLayerScene();

    // The party scale becomes the scene scale (the size of tokens where there is no grid)
    int partyScale = mapScene.getScale();
    battleScene.setScale(partyScale > 0 ? partyScale : DMHelper::STARTING_GRID_SCALE);

    int selectedLayer = mapScene.getSelectedLayerIndex();
    while(mapScene.layerCount() > 0)
    {
        Layer* layer = mapScene.takeLayer(0);
        if(layer)
            battleScene.appendLayer(layer);
    }

    if((selectedLayer >= 0) && (selectedLayer < battleScene.layerCount()))
        battleScene.setSelectedLayerIndex(selectedLayer);
}

void LegacyMapConverter::moveMarkers(Map* map, EncounterBattle* battle)
{
    BattleDialogModel* model = battle->getBattleDialogModel();

    // Keep each marker the same size: on maps it scaled with the party scale, on battles with the grid
    // (the grid nearest the selected layer, as BattleFrame sizes them)
    int partyScale = map->getLayerScene().getScale();
    if(partyScale <= 0)
        partyScale = DMHelper::STARTING_GRID_SCALE;

    LayerScene& battleScene = model->getLayerScene();
    LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(battleScene.getNearest(battleScene.getSelectedLayer(), DMHelper::LayerType_Grid));
    int gridScale = gridLayer ? gridLayer->getConfig().getGridScale() : battleScene.getScale();
    if(gridScale <= 0)
        gridScale = DMHelper::STARTING_GRID_SCALE;

    const QList<UndoMarker*> markers = map->getMarkers();
    for(UndoMarker* marker : markers)
    {
        if(!marker)
            continue;

        map->removeMarker(marker);

        qreal newIconScale = static_cast<qreal>(marker->getMarker().getIconScale()) * MAP_MARKER_FULL_SIZE_PER_PARTY_SCALE * static_cast<qreal>(partyScale) / static_cast<qreal>(gridScale);
        marker->getMarker().setIconScale(qMax(MINIMUM_MARKER_ICON_SCALE, qRound(newIconScale)));
        model->addMarker(marker);
    }
}

void LegacyMapConverter::moveParty(Map* map, EncounterBattle* battle)
{
    Party* party = map->getParty();
    QString partyIcon = map->getPartyAltIcon();
    if((!party) && (partyIcon.isEmpty()))
        return;

    // The party icon is a token on a token layer of its own, on top, scaled like that layer's tokens
    BattleDialogModel* model = battle->getBattleDialogModel();
    LayerScene& battleScene = model->getLayerScene();
    int selectedLayer = battleScene.getSelectedLayerIndex();

    LayerTokens* partyLayer = new LayerTokens(model, QString(PARTY_LAYER_NAME));
    battleScene.appendLayer(partyLayer);
    if(selectedLayer >= 0)
        battleScene.setSelectedLayerIndex(selectedLayer);

    if(party)
        partyLayer->setParty(party);
    else
        partyLayer->setPartyIcon(partyIcon);

    partyLayer->setShowParty(map->getShowParty());

    // The map stored the icon's top-left corner, the token layer stores its centre; (-1,-1) means "not placed yet"
    // for both, which starts the icon in the middle of the scene
    QPoint mapPosition = map->getPartyIconPos();
    if((mapPosition.x() != -1) || (mapPosition.y() != -1))
    {
        int partyScale = map->getLayerScene().getScale();
        if(partyScale <= 0)
            partyScale = DMHelper::STARTING_GRID_SCALE;

        qreal halfIconSize = static_cast<qreal>(partyScale - PARTY_ICON_SCALE_MARGIN) / 2.0;
        partyLayer->setPartyPosition(QPointF(mapPosition) + QPointF(halfIconSize, halfIconSize));
    }
}

void LegacyMapConverter::replaceMapReferences(CampaignObjectBase* root, Map* map, EncounterBattle* battle)
{
    // Layers of other battles (and maps not converted yet) that show this map's layers now show the battle's: the
    // layers themselves were moved, only the owning object changes
    QList<CampaignObjectBase*> owners = root->getChildObjectsByType(DMHelper::CampaignType_Battle);
    owners.append(root->getChildObjectsByType(DMHelper::CampaignType_Map));

    for(CampaignObjectBase* owner : std::as_const(owners))
    {
        LayerScene* scene = nullptr;
        if(EncounterBattle* ownerBattle = dynamic_cast<EncounterBattle*>(owner))
        {
            if(ownerBattle->getBattleDialogModel())
            {
                scene = &ownerBattle->getBattleDialogModel()->getLayerScene();

                // An old battle linked to this map (mapID) gets its layers through the references above
                BattleDialogModel* ownerModel = ownerBattle->getBattleDialogModel();
                if((ownerModel->getMap() == map) || (ownerModel->getPreviousMap() == map))
                    ownerModel->clearLegacyMap();
            }
        }
        else if(Map* ownerMap = dynamic_cast<Map*>(owner))
        {
            if(ownerMap != map)
                scene = &ownerMap->getLayerScene();
        }

        if(!scene)
            continue;

        const QList<Layer*> layers = scene->getLayers();
        for(Layer* layer : layers)
        {
            LayerReference* reference = dynamic_cast<LayerReference*>(layer);
            if(reference)
                reference->replaceReferenceObject(map, battle);
        }
    }
}
