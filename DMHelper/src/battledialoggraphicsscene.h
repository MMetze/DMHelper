#ifndef BATTLEDIALOGGRAPHICSSCENE_H
#define BATTLEDIALOGGRAPHICSSCENE_H

#include <QPixmap>
#include "camerascene.h"
#include "battledialoggraphicsscenemousehandler.h"

class BattleDialogModel;
class BattleDialogModelObject;
class BattleDialogModelEffect;
class BattleDialogModelCombatant;
class BattleDialogModelMonsterClass;
class BattleDialogModelCharacter;
class QAbstractGraphicsShapeItem;
class QMimeData;
class MapMarkerGraphicsItem;
class UndoMarker;

class BattleDialogGraphicsScene : public CameraScene
{
    Q_OBJECT

public:
    explicit BattleDialogGraphicsScene(QObject *parent = nullptr);
    virtual ~BattleDialogGraphicsScene();

    void setModel(BattleDialogModel* model);
    BattleDialogModel* getModel() const;

    void createBattleContents();
    void scaleBattleContents();
    void clearBattleContents();

    void setPointerVisibility(bool visible);
    void setPointerPos(const QPointF& pos);
    void setPointerPixmap(QPixmap pixmap);

    QPixmap getSelectedIcon() const;
    QString getSelectedIconFile() const;
    QPointF getCommandPosition() const;

    QGraphicsItem* getDistanceLine() const;
    QGraphicsSimpleTextItem* getDistanceText() const;

    QGraphicsItem* findTopObject(const QPointF &pos);
    MapMarkerGraphicsItem* findMarkerItem(const QPointF &pos);
    BattleDialogModelObject* getFinalObjectFromItem(QGraphicsItem* item);

    bool handleMouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent);
    bool handleMouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent);
    bool handleMousePressEvent(QGraphicsSceneMouseEvent *mouseEvent);
    bool handleMouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent);

    QPointF getViewportCenter();

public slots:
    void setDistanceScale(qreal gridScale); // the battle's grid scale, used when it has no grid layer
    void applyDistanceScale();
    void setDistanceLineColor(const QColor& color);
    void setDistanceLineType(int lineType);
    void setDistanceLineWidth(int lineWidth);
    void setInputMode(int inputMode);

    void setSelectedIcon(const QString& selectedIcon);

signals:
    void addEffectRadius();
    void addEffectCone();
    void addEffectCube();
    void addEffectLine();
    void addEffectSmoke();
    void addEffectFire();
    void addEffectSparks();
    void addEffectLight();
    void duplicateSelection();
    void addPC();
    void addMonsters();
    void addNPC();
    void addEffectObject();
    void addEffectObjectVideo();
    void addLayerImageFile(const QString& filename);
    void addEffectObjectFile(const QString& filename);
    void addMonsterImageFile(const QString& filename, const QPointF& position);
    void castSpell();
    void addMarker(const QPointF& position);
    void editMarker(UndoMarker* marker);
    void deleteMarker(UndoMarker* marker);

    void effectChanged(QGraphicsItem* effect);
    void applyEffect(QGraphicsItem* effect);
    void distanceChanged(const QString& distance);
    void distanceItemChanged(QGraphicsItem* shapeItem, QGraphicsSimpleTextItem* textItem);

    void pointerMove(const QPointF& pos);

    void battleMousePress(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers);
    void battleMouseMove(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers);
    void battleMouseRelease(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers);
    void battleMouseDoubleClick();

    void mapMoveToggled();
    void mapMousePress(const QPointF& pos);
    void mapMouseMove(const QPointF& pos);
    void mapMouseRelease(const QPointF& pos);

    void mapZoom(int zoomFactor);

    void itemMouseDown(QGraphicsPixmapItem* item, bool showMovement);
    void itemMoved(QGraphicsPixmapItem* item, bool* result);
    void itemMouseUp(QGraphicsPixmapItem* item);
    void itemMouseDoubleClick(QGraphicsPixmapItem* item);

    // Any mouse press and release in the scene, before the scene handles it: whatever moved in between is one undo step
    void mouseGestureStarted();
    void mouseGestureFinished();

    // The DM confirmed deleting these effects (context menu or Delete key); the frame removes them
    void effectsRemoveRequested(const QList<BattleDialogModelEffect*>& effects);

    // The effect settings dialog was confirmed: emitted just before and just after its values are applied to the
    // effects (the frame records them for undo)
    void effectsAboutToBeEdited(const QList<BattleDialogModelEffect*>& effects);
    void effectsEdited(const QList<BattleDialogModelEffect*>& effects);

    void itemChangeLayer(BattleDialogModelObject* effect);
    void itemLink(BattleDialogModelObject* item);
    void itemUnlink(BattleDialogModelObject* item);

    void combatantActivate(BattleDialogModelCombatant* combatant);
    void combatantRemove(BattleDialogModelCombatant* combatant);
    void combatantDamage(BattleDialogModelCombatant* combatant);
    void combatantHeal(BattleDialogModelCombatant* combatant);
    void combatantEditConditions(BattleDialogModelCombatant* combatant);
    void combatantHideSelected(BattleDialogModelCombatant* combatant);
    void combatantUnhideSelected(BattleDialogModelCombatant* combatant);
    void combatantKnowSelected(BattleDialogModelCombatant* combatant);
    void combatantUnknowSelected(BattleDialogModelCombatant* combatant);
    void combatantGroupSelected();
    void combatantUngroupSelected(BattleDialogModelCombatant* combatant);
    void combatantRemoveFromGroup(BattleDialogModelCombatant* combatant);
    void monsterChangeToken(BattleDialogModelMonsterClass* monster, int iconIndex);
    void monsterChangeTokenCustom(BattleDialogModelMonsterClass* monster);
    void characterChangeToken(BattleDialogModelCharacter* character, int iconIndex);
    void characterChangeTokenCustom(BattleDialogModelCharacter* character);

    void combatantHover(BattleDialogModelCombatant* combatant, bool hover);

protected slots:
    void editItem();
    void rollItem();
    void deleteItem();

    void linkItem();
    void unlinkItem();

    void activateCombatant();
    void removeCombatant();
    void changeCombatantLayer();
    void damageCombatant();
    void healCombatant();
    void editCombatantConditions();
    void hideSelectedCombatants();
    void unhideSelectedCombatants();
    void knowSelectedCombatants();
    void unknowSelectedCombatants();
    void groupSelectedCombatants();
    void ungroupSelectedCombatants();
    void removeFromGroupCombatant();
    void changeMonsterToken(BattleDialogModelMonsterClass* monster, int iconIndex);
    void changeMonsterTokenCustom(BattleDialogModelMonsterClass* monster);
    void changeCharacterToken(BattleDialogModelCharacter* character, int iconIndex);
    void changeCharacterTokenCustom(BattleDialogModelCharacter* character);

    void changeEffectLayer();
    void handleSelectionChanged();

protected:
    virtual void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent) override;
    virtual void mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent) override;
    virtual void mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent) override;
    virtual void mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent) override;
    virtual void wheelEvent(QGraphicsSceneWheelEvent *wheelEvent) override;
    virtual void keyPressEvent(QKeyEvent *keyEvent) override;
    virtual void keyReleaseEvent(QKeyEvent *keyEvent) override;

    virtual void dragEnterEvent(QGraphicsSceneDragDropEvent *event) override;
    virtual void dragMoveEvent(QGraphicsSceneDragDropEvent *event) override;
    virtual void dropEvent(QGraphicsSceneDragDropEvent *event) override;

    bool isMimeDataImage(const QMimeData* mimeData) const;
    QString getMimeDataImageFile(const QMimeData* mimeData) const;

    void applyEffectRotation(BattleDialogModelEffect* effect, QGraphicsItem* item);

//    BattleDialogModelEffect* createEffect(int type, int size, int width, const QColor& color, const QString& filename);

    BattleDialogGraphicsSceneMouseHandlerBase* getMouseHandler(QGraphicsSceneMouseEvent *mouseEvent);

    QGraphicsItem* _contextMenuItem;
    BattleDialogModel* _model;

    bool _mouseDown;
    QPointF _mouseDownPos;
    QGraphicsItem* _mouseDownItem;
    BattleDialogModelCombatant* _mouseHoverItem;
    qreal _previousRotation;
    bool _isRotation;
    QPointF _commandPosition;

    bool _spaceDown;
    int _inputMode;

    QGraphicsPixmapItem* _pointerPixmapItem;
    bool _pointerVisible;
    QPixmap _pointerPixmap;

    QString _selectedIcon;
    int _selectionCount;
    qreal _gridDistanceScale;

    BattleDialogGraphicsSceneMouseHandlerDistance _distanceMouseHandler;
    BattleDialogGraphicsSceneMouseHandlerFreeDistance _freeDistanceMouseHandler;
    BattleDialogGraphicsSceneMouseHandlerPointer _pointerMouseHandler;
    BattleDialogGraphicsSceneMouseHandlerRaw _rawMouseHandler;
    BattleDialogGraphicsSceneMouseHandlerCamera _cameraMouseHandler;
    BattleDialogGraphicsSceneMouseHandlerCombatants _combatantMouseHandler;
    BattleDialogGraphicsSceneMouseHandlerMaps _mapsMouseHandler;
};

#endif // BATTLEDIALOGGRAPHICSSCENE_H
