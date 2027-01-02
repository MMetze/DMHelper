#ifndef BATTLEFRAME_H
#define BATTLEFRAME_H

#include "campaignobjectframe.h"
#include <QHash>
#include <QMap>
#include <QPointer>
#include <QUuid>
#include "battledialoggraphicsscene.h"
#include "battleframemapdrawer.h"
#include "battleframestatemachine.h"

#include "characterv2.h"
#include "battledialogmodelcombatant.h"
#include "battledialogmodel.h"
#include "layer.h"
#include "publishglrenderer.h"
#include "undobattle.h"
#include <memory>

class BattleDialogModelCombatantGroup;
class BattleDialogModelInitiativeEvent;
class CombatantWidget;
class CombatantGroupWidget;
class CombatantDialog;
class QVBoxLayout;
class EncounterBattle;
class BattleDialogLogger;
class Grid;
class GridConfig;
class GridSizer;
class Map;
class QTimer;
class RuleHealth;
class CameraRect;
class BattleCombatantFrame;
class QGraphicsPolygonItem;
class QGraphicsRectItem;
class QGraphicsLineItem;
class UnselectedPixmap;
class CombatantRolloverFrame;
class PublishGLBattleRenderer;
class LayerTokens;
class LayerGrid;
class LayerFow;
class LayerDraw;
class LayerDrawObject;
class LayerDrawEngine;
struct LayerDrawToolSettings;
class Party;
class UndoMarker;
class PingGraphicsItem;

namespace Ui {
class BattleFrame;
}

//#define DEBUG_FILL_BOUNDING_RECTS

class BattleFrame : public CampaignObjectFrame
{
    Q_OBJECT

public:
    explicit BattleFrame(QWidget *parent = nullptr);
    virtual ~BattleFrame() override;

    virtual void activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer) override;
    virtual void deactivateObject() override;

    virtual void bindControls(ControlHub* hub) override;
    virtual void unbindControls() override;
    virtual void refreshControls() override;

    // True while this battle's renderer is on the player's window
    bool isPublishing() const;

    void setBattle(EncounterBattle* battle);
    EncounterBattle* getBattle();

    void setBattleMap();

    void addCombatant(BattleDialogModelCombatant* combatant, LayerTokens* targetLayer = nullptr);
    void addCombatants(QList<BattleDialogModelCombatant*> combatants);
    QList<BattleDialogModelCombatant*> getCombatants() const;
    QList<BattleDialogModelCombatant*> getLivingCombatants() const;
    BattleDialogModelCombatant* getFirstLivingCombatant() const;
    QList<BattleDialogModelCombatant*> getMonsters() const;
    QList<BattleDialogModelCombatant*> getLivingMonsters() const;

    void recreateCombatantWidgets();

    QRect viewportRect();
    QPoint viewportCenter();

    BattleFrameMapDrawer* getMapDrawer() const;

    bool isInitiativePanelCollapsed() const;
    // The initiative list with its buttons along the top (hidden while collapsed)
    QWidget* getInitiativePanel() const;

    enum BattleFrameMode
    {
        BattleFrameMode_Battle = 0,
        BattleFrameMode_Combatants,
        BattleFrameMode_Map,
        BattleFrameMode_Grid
    };

public slots:
    void clear();
    void roll();
    void sort();
    void top();
    void next();

    void setTargetSize(const QSize& targetSize);
    void setTargetLabelSize(const QSize& targetSize);
    void publishWindowMouseDown(const QPointF& position);
    void publishWindowMouseMove(const QPointF& position);
    void publishWindowMouseRelease(const QPointF& position);
    // A viewer of Share on network pinged this publish position (dev/specs/viewer-interaction.md)
    // name: the player's name, empty for an anonymous viewer (dev/specs/viewer-identity.md)
    void publishWindowPing(const QPointF& position, const QColor& colour, const QString& name);

    void setGridScale(int gridScale);
    void setGridScale(int gridScale, int xOffset, int yOffset);
    void selectGridCount();
    void resizeGrid();
    void setGridAngle(int gridAngle);
    void setGridType(int gridType);
    void setXOffset(int xOffset);
    void setYOffset(int yOffset);
    void setGridWidth(int gridWidth);
    void setGridColor(const QColor& gridColor);
    void setRatioLocked(bool ratioLocked);
    void setGridLocked(bool gridLocked);
    void setGridLockScale(qreal gridLockScale);
    void setSnapToGrid(bool snapToGrid);

    void setInitiativeType(int initiativeType); // global default from the options, used when the battle has none
    void setBattleInitiativeType(int initiativeType); // the current battle's own player-window initiative display
    void setInitiativePanelCollapsed(bool collapsed);
    // View-only initiative list state for this pane (staging): starts collapsed and never changes the battle's saved
    // state. Off: the battle's saved state applies.
    void setInitiativeViewOverride(bool override);
    // Like setInitiativeViewOverride, but the open battle keeps its current collapsed state (publish swap)
    void moveInitiativeViewState(bool override);
    void setInitiativeScale(qreal initiativeScale);
    void setCombatantTokenType(int combatantTokenType);
    void setShowCountdown(bool showCountdown);
    void setCountdownDuration(int countdownDuration);
    void setPointerFile(const QString& filename);
    void setSelectedIcon(const QString& selectedIcon);
    void setActiveIcon(const QString& activeIcon);
    void createActiveIcon();
    void setCombatantFrame(const QString& combatantFrame);
    void createCombatantFrame();
    void setCountdownFrame(const QString& countdownFrame);
    void createCountdownFrame();

    void zoomIn();
    void zoomOut();
    void zoomFit();
    void zoomSelect(bool enabled);
    void zoomDelta(int delta);
    void cancelSelect();
    void ribbonTabChanged();

    // Public for connection to battle ribbon
    void addMonsters();
    void addCharacter();
    void addNPC();
    void addInitiativeEvent();
    void addLairActionsEvent();
    void setLairActionsEventEnabled(bool enabled);
    void addEffectObject();
    void addEffectObjectFile(const QString& filename);
    void addMonsterImageFile(const QString& filename, const QPointF& position);
    void addEffectObjectVideo();
    void addEffectObjectVideoFile(const QString& filename);
    void addLayerImageFile(const QString& filename);
    void castSpell();

    void addEffectRadius();
    void addEffectCone();
    void addEffectCube();
    void addEffectLine();
    void addEffectSmoke();
    void addEffectFire();
    void addEffectSparks();
    void addEffectLight();
    void registerEffect(BattleDialogModelEffect* effect);

    void duplicateSelection();
    bool duplicateItem(QGraphicsItem* item);
    bool duplicateCombatant(LayerTokens* tokenLayer, BattleDialogModelCombatant* combatant);
    bool duplicateEffect(LayerTokens* tokenLayer, BattleDialogModelEffect* effect);

    // Public for connection to map ribbon
    void setCameraCouple();
    void setCameraMap();
    void setCameraVisible();
    void setCameraSelect(bool enabled);
    void setCameraEdit(bool enabled);

    void setDistance(bool enabled);
    void setFreeDistance(bool enabled);
    // The distance per square of the nearest grid, for measuring
    void setGridDistance(int distancePerSquare);
    void setDistanceLineColor(const QColor& color);
    void setDistanceLineType(int lineType);
    void setDistanceLineWidth(int lineWidth);

    void setShowHeight(bool showHeight);
    void setHeight(qreal height);

    void setFoWEdit(bool enabled);
    void setFoWSelect(bool enabled);

    void setPointerOn(bool enabled);
    void setDrawOn(bool enabled);
    void showStatistics();

    virtual void layerSelected(int selected) override;

    // Public for connection to the world map ribbon
    void setParty(Party* party);
    void setPartyIcon(const QString& partyIcon);
    void setShowParty(bool showParty);
    void setPartyScale(int scale);
    void setShowMarkers(bool showMarkers);
    void addNewMarker();
    void addMarker(const QPointF& markerPosition);
    void editMapMarker(UndoMarker* marker);
    void deleteMapMarker(UndoMarker* marker);

    // Publish slots from CampaignObjectFrame
    virtual void publishClicked(bool checked) override;
    virtual void setRotation(int rotation) override;
    virtual void setBackgroundColor(const QColor& color) override;
    virtual void editLayers() override;

signals:
    void characterSelected(QUuid id);
    void monsterSelected(const QString& monsterClass);

    void registerRenderer(PublishGLRenderer* renderer);

    void initiativeActiveChanged(bool initiativeActive);
    void initiativeTypeChanged(int initiativeType);
    void initiativePanelCollapsedChanged(bool collapsed);
    void lairActionsEnabledChanged(bool enabled);

    void showPublishWindow();
    void pointerChanged(const QCursor& cursor);

    void modelChanged(BattleDialogModel* model);

    void gridConfigChanged(const GridConfig& config);
    void zoomSelectToggled(bool enabled);

    void cameraSelectToggled(bool enabled);
    void cameraEditToggled(bool enabled);
    void cameraRectChanged(const QRectF& cameraRect);

    void distanceToggled(bool enabled);
    void freeDistanceToggled(bool enabled);
    void distanceChanged(const QString&);
    void distanceLineColorChanged(const QColor& color);
    void distanceLineTypeChanged(int lineType);
    void distanceLineWidthChanged(int lineWidth);

    void mapMoveToggled();

    void foWEditToggled(bool enabled);
    void foWSelectToggled(bool enabled);
    void mapCreated();

    void pointerToggled(bool enabled);
    void pointerFileNameChanged(const QString& filename);
    void drawToggled(bool enabled);

    void movementChanged(bool visible, BattleDialogModelCombatant* combatant, qreal remaining);

    void partyChanged(Party* party);
    void partyIconChanged(const QString& partyIcon);
    void showPartyChanged(bool showParty);
    void partyScaleChanged(int scale);
    void showMarkersChanged(bool showMarkers);
    void encounterSelected(QUuid id);

    void navigateForwards();
    void navigateBackwards();

protected:
    virtual void keyPressEvent(QKeyEvent * event) override;
    virtual bool eventFilter(QObject *obj, QEvent *event) override;
    virtual void resizeEvent(QResizeEvent *event) override;
    virtual void showEvent(QShowEvent *event) override;

private slots:
    void handleRendererDeactivated();
    void bindModelControls(BattleDialogModel* model);
    void releaseModelControls();
    // Sort and Clear Done on the combat controls follow this battle
    void applyCombatControlState();
    void updateCombatantVisibility();
    void updateMap();
    void handleContextMenu(BattleDialogModelCombatant* combatant, const QPoint& position);
    void handleGroupContextMenu(BattleDialogModelCombatantGroup* group, const QPoint& position);
    void handleGroupClicked(CombatantGroupWidget* groupWidget);
    void handleCombatantSelected(BattleDialogModelCombatant* combatant);
    void handleCombatantHover(BattleDialogModelCombatant* combatant, bool hover);
    void handleCombatantActivate(BattleDialogModelCombatant* combatant);
    void handleCombatantRemove(BattleDialogModelCombatant* combatant);
    void handleCombatantAdded(BattleDialogModelCombatant* combatant);
    void handleCombatantRemoved(BattleDialogModelCombatant* combatant);
    void handleCombatantVisibilityChanged(BattleDialogModelCombatant* combatant);
    void handleCombatantDamage(BattleDialogModelCombatant* combatant);
    void handleCombatantHeal(BattleDialogModelCombatant* combatant);
    void handleCombatantEditConditions(BattleDialogModelCombatant* combatant);
    void handleCombatantHideSelected(BattleDialogModelCombatant* combatant);
    void handleCombatantUnhideSelected(BattleDialogModelCombatant* combatant);
    void handleCombatantKnowSelected(BattleDialogModelCombatant* combatant);
    void handleCombatantUnknowSelected(BattleDialogModelCombatant* combatant);
    void handleCombatantGroupSelected();
    void handleCombatantUngroupSelected(BattleDialogModelCombatant* combatant);
    void handleCombatantRemoveFromGroup(BattleDialogModelCombatant* combatant);
    void handleChangeMonsterToken(BattleDialogModelMonsterClass* monster, int iconIndex);
    void handleChangeMonsterTokenCustom(BattleDialogModelMonsterClass* monster);
    void handleChangeCharacterToken(BattleDialogModelCharacter* character, int iconIndex);
    void handleChangeCharacterTokenCustom(BattleDialogModelCharacter* character);
    void handleApplyEffect(QGraphicsItem* effect);

    void handleItemChangeLayer(BattleDialogModelObject* battleObject);
    void handleItemLink(BattleDialogModelObject* item);
    void handleItemUnlink(BattleDialogModelObject* item);

    void handleItemMouseDown(QGraphicsPixmapItem* item, bool showMovement);
    void handleItemMoved(QGraphicsPixmapItem* item, bool* result);
    void handleItemMouseUp(QGraphicsPixmapItem* item);
    void handleItemChanged(QGraphicsItem* item);
    void handleItemMouseDoubleClick(QGraphicsPixmapItem* item);

    void handleMapMousePress(const QPointF& pos);
    void handleMapMouseMove(const QPointF& pos);
    void handleMapMouseRelease(const QPointF& pos);
    void handleSceneChanged(const QList<QRectF> &region);
    void handleLayersChanged();
    void handleLayerSelected(Layer* layer);

    void handleDrawToggled(bool enabled);
    // The drawing tool and its settings, from the Draw controls
    void setDrawSettings(const LayerDrawToolSettings& settings);
    void createDrawEngine();

    void itemLink();
    void itemUnlink();

    void removeCombatant();
    void activateCombatant();
    void changeCombatantLayer();
    void damageCombatant();
    void healCombatant();
    void editSelectedCombatantConditions();
    void hideSelectedCombatant();
    void unhideSelectedCombatant();
    void knowSelectedCombatant();
    void unknowSelectedCombatant();
    void groupSelectedCombatants();
    void ungroupSelectedCombatants();
    void removeFromGroup();
    void applyCombatantHPChange(BattleDialogModelCombatant* combatant, int hpChange);
    void setSelectedCombatant(BattleDialogModelCombatant* selected);
    void setUniqueSelection(BattleDialogModelCombatant* selected);
    void updateCombatantWidget(BattleDialogModelCombatant* combatant);
    void updateCombatantIcon(BattleDialogModelCombatant* combatant);
    void registerCombatantDamage(BattleDialogModelCombatant* combatant, int damage);

    void addMonsterFinished(CombatantDialog* combatantDlg, int result);
    void copyMonsters();
    void clearCopy();
    void pasteMonsters();

    void updateHighlights();
    void countdownTimerExpired();
    void updateCountdownText();
    void handleRubberBandChanged(QRect rubberBandRect, QPointF fromScenePoint, QPointF toScenePoint);

    void setCombatantVisibility(bool aliveVisible, bool deadVisible);
    void setSingleCombatantVisibility(BattleDialogModelCombatant* combatant, bool aliveVisible, bool deadVisible);

    void setMapCursor();
    void setCameraSelectable(bool selectable);
    void setScale(qreal s);
    void storeViewRect();
    void fitViewToMapRect();
    // Stores the part of the map the DM chose to see (zoom to fit, zoom to selection)
    void setMapRectFromView(const QRectF& mapRect);

    int getEffectiveInitiativeType() const;
    // Keeps the initiative list to its share of a narrow pane (INITIATIVE_MAX_WIDTH_FRACTION)
    void limitInitiativeWidth();
    void applyInitiativeType();
    void applyInitiativePanelState();
    void applyDistanceSettings();

    LayerTokens* getPartyLayer(bool create);
    int getCurrentGridScale() const;
    void applyWorldMapSettings();
    void initializeMarkers();
    void cleanupMarkers();
    qreal getMarkerFullSize() const;
    void applyMarkerVisibility();
    void handleMapMarkerMoved(UndoMarker* marker);
    void handleMapMarkerActivated(UndoMarker* marker);
    void handleActivateMapMarker();

    void gridSizerAccepted();
    void gridSizerRejected();

    void setModel(BattleDialogModel* model);
    void selectAddCharacter(QList<Characterv2*> characters, const QString& title, const QString& label);

    void setEditMode();
    void setItemsInert(bool inert);

    void handlePolygonChanged(const QPolygonF& polygon);
    void handlePolygonCancelled();
    void handlePolygonPendingLineChanged(const QLineF& line);

    void handleSelectRectChanged(const QRectF& rect);
    void handleSelectRectCancelled();

    void removeRollover();
    void clearDoneFlags();

    void rendererActivated(PublishGLBattleRenderer* renderer);
    void rendererDeactivated();

    // State Machine
    void stateUpdated();

    // Undo (see dev/architecture/undo.md): moves and turns between a mouse press and release are one step
    void handleGestureStarted();
    void handleGestureFinished();
    void handleEffectsRemoveRequested(const QList<BattleDialogModelEffect*>& effects);
    // The effect settings dialog: the effects' values before (kept) and after it become one step
    void handleEffectsAboutToBeEdited(const QList<BattleDialogModelEffect*>& effects);
    void handleEffectsEdited(const QList<BattleDialogModelEffect*>& effects);
    void handleFowActionAdded(LayerFow* layer, int actionType);
    void handleDrawObjectAdded(LayerDraw* layer, LayerDrawObject* object);
    void handleDrawObjectsRemoveRequested(LayerDraw* layer, const QList<LayerDrawObject*>& objects);
    // After an undo step ran: the initiative list and the markers follow what the step put back or removed
    void handleUndoIndexChanged();
    void syncMarkerItems();
    void flushAddedObjects();
    // Undo of the combat state: a change is compared with the last state once the event loop runs again, and becomes
    // a step if anything differs
    void scheduleCombatCheck();
    void commitCombatChange();

private:
    // Undo: everything an action changes in the combat state (Next Turn, Roll Initiative...) is one step with its name,
    // also across the dialogs it shows; earlier changes become their own step first. An action inside another is part
    // of the outer one.
    class CombatActionScope
    {
    public:
        CombatActionScope(BattleFrame* frame, const QString& text);
        ~CombatActionScope();
        CombatActionScope(const CombatActionScope&) = delete;
        CombatActionScope& operator=(const CombatActionScope&) = delete;
    private:
        BattleFrame* _frame;
    };
    void beginCombatAction(const QString& text);
    void endCombatAction();
    // Undo: the combat state now is the state to compare with
    void resetCombatRest();
    void connectCombatWatch(BattleDialogModelCombatant* combatant);
    // Undo: the initiative list and the tokens show the combat state an undo step put back
    void syncCombatWidgets();
    // Undo: objects added by the DM since the event loop last ran become one Add step (flushAddedObjects)
    void recordAddedObject(BattleDialogModelObject* object);
    // Undo: removes tokens and effects from the map as one step (kept by the step so they can come back)
    void removeObjectsUndoable(const QList<BattleDialogModelObject*>& objects);
    // Undo: an initiative event just added becomes an Add step
    void recordAddedInitiativeEvent(BattleDialogModelInitiativeEvent* event);
    // Undo: a layer just added (a token or drawing layer offered on demand, a dropped picture) becomes an Add step
    void recordAddedLayer(Layer* layer);
    // Undo: a ribbon control changed a layer's settings (grid, party icon); before is Layer::getSettingsState from
    // before the change. Steps of the same kind in quick succession merge (spin box arrows).
    void recordLayerSettings(Layer* layer, const QVariantMap& before, const QString& text);
    // The grid the grid controls change: the one nearest to the selected layer
    LayerGrid* getCurrentGridLayer() const;
    QUndoStack* getBattleUndoStack() const;
    // Undo: the Display filter buttons (living, dead, effects, movement) are steps on the battle
    enum DisplayFilter
    {
        DisplayFilter_Living = 0,
        DisplayFilter_Dead,
        DisplayFilter_Effects,
        DisplayFilter_Movement
    };
    void setDisplayFilter(DisplayFilter filter, bool show);

    CombatantWidget* createCombatantWidget(BattleDialogModelCombatant* combatant);
    void clearCombatantWidgets();
    void buildCombatantWidgets();
    void reorderCombatantWidgets();
    void setActiveCombatant(BattleDialogModelCombatant* active, bool expandActiveGroup = true);
    void relocateCombatantIcon(QGraphicsPixmapItem* icon);

    // Starts a new round. Returns true when the ruleset re-rolled initiative and
    // the combatant order was re-sorted (e.g. 2e rolls every round).
    bool newRound();

    // Damage logging: remember each combatant's HP so a change is logged once,
    // as the actually applied amount, whichever UI path reported it.
    void seedLoggedHitPoints(const BattleDialogModelCombatant* combatant);

    // Resolve the active ruleset's RuleHealth, or nullptr when no campaign /
    // ruleset is reachable (e.g. detached unit-test paths). Callers should
    // fall back to the legacy getHitPoints() <= 0 predicate when this returns
    // nullptr so behaviour matches the pre-refactor code.
    RuleHealth* currentRuleHealth() const;
    // False when the campaign's ruleset has no initiative (initiative type None)
    bool isInitiativeRuleActive() const;
    bool isCombatantDead(const BattleDialogModelCombatant* combatant) const;
    bool shouldShowCombatant(const BattleDialogModelCombatant* combatant, bool aliveVisible, bool deadVisible) const;

    QWidget* findCombatantWidgetFromPosition(const QPoint& position) const;
    QGraphicsPixmapItem* getItemFromCombatant(BattleDialogModelCombatant* combatant) const;
    BattleDialogModelObject* getObjectFromItem(QGraphicsItem* item) const;
    BattleDialogModelCombatant* getCombatantFromItem(QGraphicsItem* item) const;
    BattleDialogModelCombatant* getCombatantFromItem(QGraphicsPixmapItem* item) const;
    CombatantWidget* getWidgetFromCombatant(BattleDialogModelCombatant* combatant) const;
    bool hasLairActionsEvent() const;
    void emitLairActionsState();
    void moveRectToPixmap(QGraphicsItem* rectItem, QGraphicsPixmapItem* pixmapItem);
    BattleDialogModelCombatant* getNextCombatant(BattleDialogModelCombatant* combatant);
    void detachAndDeleteCombatantWidget(BattleDialogModelCombatant* combatant);
    void removeSingleCombatant(BattleDialogModelCombatant* combatant, bool updateActiveCombatant = true);
    QList<BattleDialogModelCombatant*> getContextMenuCombatants(BattleDialogModelCombatant* combatant) const;
    void editCombatantConditions(const QList<BattleDialogModelCombatant*>& combatants);

    bool validateTokenLayerExists();
    bool validateDrawLayerExists();

    void updatePublishEnable();

    void clearBattleFrame();
    void cleanupBattleMap();
    void replaceBattleMap();
    bool doSceneContentsExist();
    void createSceneContents();
    void resizeBattleMap();
    int widthFrameToBackground(int frameWidth);
    int widthBackgroundToFrame(int backgroundWidth);
    QSize sizeFrameToBackground(const QSize& frameSize);
    QSize sizeBackgroundToFrame(const QSize& backgroundSize);
    int getFrameWidth();
    int getFrameHeight();
    QSize getTargetBackgroundSize(const QSize& originalBackgroundSize, const QSize& targetSize);
    QSize getRotatedTargetBackgroundSize(const QSize& originalBackgroundSize);
    QSize getRotatedTargetFrameSize(const QSize& originalBackgroundSize);

    bool convertPublishToScene(const QPointF& publishPosition, QPointF& scenePosition);

    void updateCameraRect();
    QRectF getCameraRect();
    void setCameraToView();

    BattleDialogModelEffect* createEffect(int type, int size, int width, const QColor& color, const QString& filename);

    bool isItemInEffect(QGraphicsPixmapItem* item, QGraphicsItem* effect);
    void applyPersonalEffectToItem(QGraphicsPixmapItem* item);

    void startMovement(BattleDialogModelCombatant* combatant, QGraphicsPixmapItem* item, int speed);
    void updateMovement(BattleDialogModelCombatant* combatant, QGraphicsPixmapItem* item);
    void endMovement();

    QPixmap getPointerPixmap();
    static QCursor createPointerCursor(const QPixmap& pointerPixmap);

    // State Machine
    void prepareStateMachine();

    Ui::BattleFrame *ui;
    EncounterBattle* _battle;
    BattleDialogModel* _model;
    QVBoxLayout* _combatantLayout;
    BattleDialogLogger* _logger; // owned by the battle model, never deleted here
    QHash<QUuid, int> _loggedHitPoints; // last HP seen per combatant, for logging the actually applied change once
    LayerDrawEngine* _drawEngine;
    
    QMap<BattleDialogModelCombatant*, QPointer<CombatantWidget>> _combatantWidgets;
    QMap<QUuid, QPointer<CombatantGroupWidget>> _groupWidgets;

    BattleFrameStateMachine _stateMachine;

    BattleDialogModelCombatant* _selectedCombatant;
    BattleDialogModelCombatant* _contextMenuCombatant;
    bool _mouseDown;
    QPoint _mouseDownPos;
    CombatantRolloverFrame* _hoverFrame;
    QWidget* _hoverFrameOwner;
    bool _dragInProgress;
    QWidget* _dragLastTarget;

    bool _publishMouseDown;
    QPointF _publishMouseDownPos;
    QGraphicsItem* _publishEffectItem;
    QGraphicsItem* _publishPartyItem;

    BattleDialogGraphicsScene* _scene;
    QGraphicsPixmapItem* _activePixmap;
    qreal _selectedScale;
    QGraphicsEllipseItem* _movementPixmap;
    CameraRect* _cameraRect;
    QRectF _publishRectValue;
    bool _includeHeight;
    qreal _pitchHeight;

    QTimer* _countdownTimer;
    qreal _countdown;

    bool _isPublishing;
    bool _isVideo;

    // Viewer pings showing on the DM's map (never saved; each deletes itself)
    QList<QPointer<PingGraphicsItem>> _pings;

    QPixmap _fowImage;
    QImage _bwFoWImage;
    QImage _combatantFrame;
    QImage _countdownFrame;
    QSize _targetSize;
    QSize _targetLabelSize;

    GridSizer* _gridSizer;
    bool _isRatioLocked;
    bool _isGridLocked;
    bool _clearDoneVisible;
    qreal _gridLockScale;

    BattleFrameMapDrawer* _mapDrawer;
    QGraphicsPolygonItem* _polygonPreview;
    QGraphicsLineItem* _polygonPendingLine;
    QGraphicsRectItem* _selectRectPreview;

    PublishGLBattleRenderer* _renderer;

    int _initiativeType;
    qreal _initiativeScale;
    bool _initiativeViewOverride;
    bool _initiativeViewCollapsed;
    int _combatantTokenType;
    bool _showCountdown;
    int _countdownDuration;
    QColor _countdownColor;
    QString _pointerFile;
    QString _activeFile;
    QString _combatantFile;
    QString _countdownFile;

    QRect _rubberBandRect;
    qreal _scale;
    bool _fittingView;          // true while fitViewToMapRect moves the view, so the move is not stored
    // Outer size of the view at the last fit; a different size means a resize, not a scroll. The view's own size, not
    // its viewport's: a fit can show or hide a scroll bar, which resizes the viewport, and refitting on that could
    // toggle the scroll bar back and forth forever.
    QSize _fittedViewSize;
    QUuid _activatedMarkerId;   // entry linked to a ctrl-clicked marker, opened once the click is finished
    int _rotation;
    QList<BattleDialogModelCombatant*> _copyList;

    qreal _moveRadius;
    QPointF _moveStart;

    QList<QMetaObject::Connection> _modelControlConnections; // battle tab filter buttons -> current battle model only

    // Undo
    struct ObjectPlacement
    {
        QPointer<BattleDialogModelObject> object;
        QPointF position;
        qreal rotation;
    };
    struct MarkerPlacement
    {
        QPointer<UndoMarker> marker;
        QPoint position;
    };
    struct DrawPlacement
    {
        QPointer<LayerDraw> layer;
        QPointer<LayerDrawObject> object;
        QPointF position;
    };
    QList<ObjectPlacement> _gestureObjects;   // where everything was at the last mouse press
    QList<MarkerPlacement> _gestureMarkers;
    QList<DrawPlacement> _gestureDrawObjects;
    struct PartyPlacement
    {
        QPointer<LayerTokens> layer;
        QPointF position;
    };
    QList<PartyPlacement> _gesturePartyIcons;
    bool _gestureActive;
    QList<QPointer<BattleDialogModelObject>> _pendingAddedObjects;
    QPointer<BattleDialogModel> _pendingAddedModel;
    QPointer<QUndoStack> _pendingAddedStack;
    QMetaObject::Connection _undoIndexConnection;

    // Undo of the combat state: the state since the last step, compared with the state after a change
    BattleCombatState _combatRest;
    QPointer<BattleDialogModel> _combatRestModel;
    bool _combatCheckPending;
    QString _combatActionText;      // the name of the action running (Next Turn...), else derived from the change
    int _combatActionDepth;         // actions running (CombatActionScope)

    // Undo of the effect settings dialog: the values before it, until it applied its own
    std::unique_ptr<UndoBattleEffectEdit> _pendingEffectEdit;
};

#endif // BATTLEFRAME_H
