#ifndef BATTLEDIALOGMODEL_H
#define BATTLEDIALOGMODEL_H

#include "battledialogmodelcombatant.h"
#include "battledialogmodeleffect.h"
#include "battledialoglogger.h"
#include "layerscene.h"
#include <QList>
#include <QRect>
#include <QPen>

class BattleDialogModelCombatantGroup;
class BattleDialogModelInitiativeEvent;
class EncounterBattle;
#include "map.h"
#include "layer.h"
class LayerGrid;
class GridConfig;
class UndoMarker;

class BattleDialogModel : public CampaignObjectBase
{
    Q_OBJECT

public:
    // Value of the per-battle initiative display meaning "use the global default from the options"
    static constexpr int INITIATIVE_TYPE_DEFAULT = -1;

    explicit BattleDialogModel(EncounterBattle* encounter, const QString& name = QString(), QObject *parent = nullptr);
    virtual ~BattleDialogModel() override;

    // From CampaignObjectBase
    virtual void inputXML(const QDomElement &element, bool isImport) override;
    virtual void copyValues(const CampaignObjectBase* other) override;
    virtual int getObjectType() const override;

    virtual const CampaignObjectBase* getParentByType(int parentType) const override;
    virtual CampaignObjectBase* getParentByType(int parentType) override;

    virtual const CampaignObjectBase* getParentById(const QUuid& id) const override;
    virtual CampaignObjectBase* getParentById(const QUuid& id) override;

    QGraphicsItem* getObjectItem(BattleDialogModelObject* object) const;

    QList<BattleDialogModelCombatant*> getCombatantList() const;
    int getCombatantCount() const;
    BattleDialogModelCombatant* getCombatant(int index) const;
    BattleDialogModelCombatant* getCombatantById(QUuid combatantId) const;
    int getCombatantIndex(BattleDialogModelCombatant* combatant) const;
    void moveCombatant(int fromIndex, int toIndex);
    void removeCombatant(BattleDialogModelCombatant* combatant);
    void appendCombatant(BattleDialogModelCombatant* combatant, LayerTokens* targetLayer = nullptr);
    void appendCombatantToList(BattleDialogModelCombatant* combatant);
    void removeCombatantFromList(BattleDialogModelCombatant* combatant);
    bool isCombatantInList(Combatant* combatant) const;

    // Initiative events: synthetic combatants (e.g. lair actions) with no
    // map presence. Owned directly by the model and merged into the
    // combatant initiative list.
    QList<BattleDialogModelInitiativeEvent*> getInitiativeEvents() const;
    void appendInitiativeEvent(BattleDialogModelInitiativeEvent* event);
    void removeInitiativeEvent(BattleDialogModelInitiativeEvent* event);
    // Removes the event from the battle without deleting it (an undo step keeps it)
    void takeInitiativeEvent(BattleDialogModelInitiativeEvent* event);
    bool hasInitiativeEvent(BattleDialogModelInitiativeEvent* event) const;

    // Group management
    QList<BattleDialogModelCombatantGroup*> getGroups() const;
    BattleDialogModelCombatantGroup* getGroup(const QUuid& groupId) const;
    QList<BattleDialogModelCombatant*> getGroupMembers(const QUuid& groupId) const;
    BattleDialogModelCombatantGroup* createGroup(const QString& name, const QList<BattleDialogModelCombatant*>& members);
    void addGroup(BattleDialogModelCombatantGroup* group);
    void removeGroup(const QUuid& groupId);
    void ungroupCombatants(const QUuid& groupId);
    void removeCombatantFromGroup(BattleDialogModelCombatant* combatant);

    QList<BattleDialogModelEffect*> getEffectList() const;
    int getEffectCount() const;
    BattleDialogModelEffect* getEffect(int index) const;
    BattleDialogModelEffect* getEffectById(QUuid effectId) const;
    void removeEffect(BattleDialogModelEffect* effect);
    void appendEffect(BattleDialogModelEffect* effect);
    void appendEffectToList(BattleDialogModelEffect* effect);
    void removeEffectFromList(BattleDialogModelEffect* effect);

    LayerTokens* getLayerFromEffect(BattleDialogModelEffect* effect);
    LayerTokens* getLayerFromEffect(QList<Layer*> tokenLayers, BattleDialogModelEffect* effect);

    int getGridScale() const;

    Map* getMap() const;
    // Drops the legacy link to a Map (mapID) without any other change; used when maps are converted to battles
    void clearLegacyMap();
    const QRect& getMapRect() const;
    const QRect& getPreviousMapRect() const;
    Map* getPreviousMap() const;
    QRectF getCameraRect() const;
    QColor getBackgroundColor() const;
    bool getShowAlive() const;
    bool getShowDead() const;
    bool getShowEffects() const;
    bool getShowMovement() const;
    int getCombatantTokenType() const;
    int getInitiativeType() const; // DMHelper::InitiativeType, or INITIATIVE_TYPE_DEFAULT
    bool getInitiativePanelCollapsed() const;
    int getDistanceScale() const; // distance units per 1000 pixels; 0 = measure with the grid
    QColor getDistanceLineColor() const;
    int getDistanceLineType() const;
    int getDistanceLineWidth() const;
    const BattleDialogLogger& getLogger() const;
    BattleDialogLogger& getLogger(); // the live, serialized combat log for this battle
    BattleDialogModelCombatant* getActiveCombatant() const;
    QImage getBackgroundImage() const;

    // Map markers (pins with a title, description and optional link to another entry)
    bool getShowMarkers() const;
    QList<UndoMarker*> getMarkers() const;
    int getMarkerCount() const;
    void addMarker(UndoMarker* marker);
    void removeMarker(UndoMarker* marker);
    // Removes the marker without deleting it (it can be added again, e.g. by undo); the caller owns it
    void takeMarker(UndoMarker* marker);

    LayerScene& getLayerScene();
    const LayerScene& getLayerScene() const;

public slots:
    void setMap(Map* map, const QRect& mapRect);
    void setMapRect(const QRect& mapRect);
    void setCameraRect(const QRectF& rect);
    void setBackgroundColor(const QColor& color);
    void setShowAlive(bool showAlive);
    void setShowDead(bool showDead);
    void setShowEffects(bool showEffects);
    void setShowMovement(bool showMovement);
    void setCombatantTokenType(int combatantTokenType);
    void setInitiativeType(int initiativeType);
    void setInitiativePanelCollapsed(bool collapsed);
    void setDistanceScale(int distanceScale);
    void setDistanceLineColor(const QColor& color);
    void setDistanceLineType(int lineType);
    void setDistanceLineWidth(int lineWidth);
    void setActiveCombatant(BattleDialogModelCombatant* activeCombatant);
    void setBackgroundImage(QImage backgroundImage);
    void setShowMarkers(bool showMarkers);
    void markerChanged();
    void sortCombatants();
    void sortCombatantsBySortValue();

signals:
    void mapChanged(Map* map);
    void mapRectChanged(const QRect& mapRect);
    void cameraRectChanged(const QRectF& rect);
    void backgroundColorChanged(const QColor& color);
    void showAliveChanged(bool showAlive);
    void showDeadChanged(bool showDead);
    void showEffectsChanged(bool showEffects);
    void showMovementChanged(bool showMovement);
    void initiativeTypeChanged(int initiativeType);
    void initiativePanelCollapsedChanged(bool collapsed);
    void distanceScaleChanged(int distanceScale);
    void distanceLineColorChanged(const QColor& color);
    void distanceLineTypeChanged(int lineType);
    void distanceLineWidthChanged(int lineWidth);
    void combatantListChanged();
    void effectListChanged();
    void activeCombatantChanged(BattleDialogModelCombatant* activeCombatant);
    void initiativeOrderChanged();
    void backgroundImageChanged(QImage backgroundImage);
    void layerVisibilityChanged(Layer* layer);
    void gridScaleChanged(const GridConfig& config);
    void showMarkersChanged(bool showMarkers);
    void markersChanged();
    void mapMarkerMoved(UndoMarker* marker);
    void mapMarkerEdited(UndoMarker* marker);
    void mapMarkerActivated(UndoMarker* marker);

    void combatantAdded(BattleDialogModelCombatant* combatant);
    void combatantRemoved(BattleDialogModelCombatant* combatant);

    void groupAdded(const QUuid& groupId);
    void groupRemoved(const QUuid& groupId);
    void groupChanged(const QUuid& groupId);

protected slots:
    void mapDestroyed(const QUuid& id);
    void characterDestroyed(const QUuid& destroyedId);
    void handleScaleChanged(Layer* layer);
    void handleLayerRemoved(Layer* layer);
    void resetCombatantSortValues();

protected:
    virtual QDomElement createOutputXML(QDomDocument &doc) override;
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;
    virtual bool belongsToObject(QDomElement& element) override;

private:
//    static bool CompareCombatants(const BattleDialogModelCombatant* a, const BattleDialogModelCombatant* b);
    static bool CompareCombatantsBySortValue(const BattleDialogModelCombatant* a, const BattleDialogModelCombatant* b);

    // Encounter
    EncounterBattle* _encounter;

    // Battle content values
    // Note: combatants are owned by the layers, this list is for initiative sorting only
    QList<BattleDialogModelCombatant*> _combatants;
    QList<BattleDialogModelEffect*> _effects;
    QList<BattleDialogModelCombatantGroup*> _groups;
    QList<BattleDialogModelInitiativeEvent*> _initiativeEvents;

    // Visualization values
    LayerScene _layerScene;
    Map* _map;
    QRect _mapRect;
    Map* _previousMap;
    QRect _previousMapRect;

    QRectF _cameraRect;

    QColor _backgroundColor;

    bool _showAlive;
    bool _showDead;
    bool _showEffects;
    bool _showMovement;
    int _combatantTokenType;
    int _initiativeType;
    bool _initiativePanelCollapsed;
    int _distanceScale;
    QColor _distanceLineColor;
    int _distanceLineType;
    int _distanceLineWidth;

    BattleDialogModelCombatant* _activeCombatant;

    BattleDialogLogger _logger;

    QImage _backgroundImage;

    bool _showMarkers;
    QList<UndoMarker*> _markerList;
};

#endif // BATTLEDIALOGMODEL_H
