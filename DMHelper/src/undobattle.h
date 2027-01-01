#ifndef UNDOBATTLE_H
#define UNDOBATTLE_H

#include "mapcontent.h"
#include <QUndoCommand>
#include <QPointer>
#include <QPointF>
#include <QList>
#include <QUuid>
#include <QHash>
#include <QVariant>
#include <QStringList>

class BattleDialogModel;
class BattleDialogModelObject;
class UndoMarker;
class LayerFow;
class LayerDraw;
class LayerDrawObject;
class BattleDialogModelCombatant;
class BattleDialogModelCombatantGroup;
class BattleDialogModelEffect;
class LayerTokens;

// Undo steps for what's on a battle map (or a map): tokens, effects and markers. They live in the battle's own undo
// history (UndoSupport::getEntryStack), so they follow the battle between the central pane and staging. Objects are
// referred to by guarded pointers: removed objects are kept, detached, while their step can be undone, so they are the
// same objects when they come back. A step whose objects are all gone becomes obsolete.

// Where an object or a marker was before and after a mouse gesture (drag or right-drag rotation). Pushed after the
// gesture: the first redo does nothing.
class UndoBattleMove : public QUndoCommand
{
public:
    UndoBattleMove(BattleDialogModel* model);

    void addObject(BattleDialogModelObject* object, const QPointF& oldPosition, qreal oldRotation, const QPointF& newPosition, qreal newRotation);
    void addMarker(UndoMarker* marker, const QPoint& oldPosition, const QPoint& newPosition);
    void addDrawObject(LayerDraw* layer, LayerDrawObject* object, const QPointF& oldPosition, const QPointF& newPosition);
    void addPartyIcon(LayerTokens* layer, const QPointF& oldPosition, const QPointF& newPosition);
    bool isEmpty() const;
    void updateText();

    virtual void undo() override;
    virtual void redo() override;

    // Places an object on the map: its graphics item (if the battle is shown) and its model values
    static void placeObject(BattleDialogModelObject* object, const QPointF& position, qreal rotation);
    static void placeMarker(BattleDialogModel* model, UndoMarker* marker, const QPoint& position);
    static void placeDrawObject(LayerDraw* layer, LayerDrawObject* object, const QPointF& position);

private:
    void apply(bool useNew);

    struct ObjectPlacement
    {
        QPointer<BattleDialogModelObject> object;
        QPointF oldPosition;
        qreal oldRotation;
        QPointF newPosition;
        qreal newRotation;
    };

    struct MarkerPlacement
    {
        QPointer<UndoMarker> marker;
        QPoint oldPosition;
        QPoint newPosition;
    };

    struct DrawPlacement
    {
        QPointer<LayerDraw> layer;
        QPointer<LayerDrawObject> object;
        QPointF oldPosition;
        QPointF newPosition;
    };

    // The party icon of a token layer (LayerTokens::getPartyPosition)
    struct PartyPlacement
    {
        QPointer<LayerTokens> layer;
        QPointF oldPosition;
        QPointF newPosition;
    };

    QPointer<BattleDialogModel> _model;
    QList<ObjectPlacement> _objects;
    QList<MarkerPlacement> _markers;
    QList<DrawPlacement> _drawObjects;
    QList<PartyPlacement> _partyIcons;
    bool _moved;
};

// Adds tokens, effects and initiative events or removes them. Adding is pushed after the objects were added (the first
// redo does nothing); removing removes them on the first redo. Removed objects are detached from their token layer (an
// event from the initiative list) and kept by the step; it deletes them when it leaves the history while they are
// detached. Coming back, they get their place in the initiative order and their links (to and from them) back.
class UndoBattleObjects : public QUndoCommand
{
public:
    enum Mode
    {
        Mode_Add,       // the objects are on the map already
        Mode_Remove     // redo removes the objects
    };

    UndoBattleObjects(BattleDialogModel* model, const QList<BattleDialogModelObject*>& objects, Mode mode, QUndoCommand* parent = nullptr);
    virtual ~UndoBattleObjects() override;

    virtual void undo() override;
    virtual void redo() override;

private:
    void attach();
    void detach();

    void restoreOrder();
    void restoreLinks();

    struct Entry
    {
        QPointer<BattleDialogModelObject> object;
        QUuid layerId;
        QUuid groupId;
        bool owned;             // detached by this step, so the step deletes it if it leaves the history first
        bool initiativeEvent;   // an initiative event (no token): kept in the initiative list only
        int listIndex;          // its place in the initiative list when detached (-1: none, an effect)
        QPointer<BattleDialogModelObject> linkedTo;             // the object it was linked to
        QList<QPointer<BattleDialogModelObject>> linkedFrom;    // the objects linked to it
    };

    QPointer<BattleDialogModel> _model;
    QList<Entry> _entries;
    Mode _mode;
    bool _detached;     // the objects are detached
    bool _skipRedo;     // Mode_Add: the first redo does nothing
};

// Tokens and effects moved to another token layer. Redo moves them (the first redo too, so the step records the links
// before the move drops them); undo puts them back on their layers, at their places in the initiative list, with the
// objects that followed them linked again.
class UndoBattleChangeLayer : public QUndoCommand
{
public:
    UndoBattleChangeLayer(BattleDialogModel* model, const QList<BattleDialogModelObject*>& objects, LayerTokens* targetLayer);

    bool isEmpty() const;

    virtual void undo() override;
    virtual void redo() override;

private:
    struct Entry
    {
        QPointer<BattleDialogModelObject> object;
        QUuid fromLayerId;
        int listIndex;          // its place in the initiative list before the move (-1: none, an effect)
        QPointer<BattleDialogModelObject> linkedTo;
        QList<QPointer<BattleDialogModelObject>> linkedFrom;
    };

    static void moveObject(BattleDialogModelObject* object, LayerTokens* layer);

    QPointer<BattleDialogModel> _model;
    QUuid _targetLayerId;
    QList<Entry> _entries;
};

// The settings of one or more effects before and after their settings dialog (name, size, colour, rotation, and what
// the effect's kind adds). The values are kept as clones of the effects; putting them back applies them as the dialog
// does. Pushed after the change (the first redo does nothing).
class UndoBattleEffectEdit : public QUndoCommand
{
public:
    UndoBattleEffectEdit();
    virtual ~UndoBattleEffectEdit() override;

    // The values before the dialog applies its own
    void captureBefore(const QList<BattleDialogModelEffect*>& effects);
    // The values after it; false if no effect changed
    bool captureAfter();

    virtual void undo() override;
    virtual void redo() override;

    // Gives the effect the settings of values (a clone of it)
    static void applyValues(BattleDialogModelEffect* effect, const BattleDialogModelEffect* values);

private:
    void apply(bool useAfter);

    struct Entry
    {
        QPointer<BattleDialogModelEffect> effect;
        BattleDialogModelEffect* before;
        BattleDialogModelEffect* after;
        QString beforeSignature;    // the effect as saved, to tell whether the dialog changed it
    };

    QList<Entry> _entries;
    bool _skipRedo;
};

// The combat state of a battle: per combatant its initiative, shown/known/done flags, hit points, conditions,
// per-encounter values (overrides) and monster counters; and the initiative order, the active combatant and the
// groups' names and initiatives. Not positions or the moved distance (moves are UndoBattleMove), not the combatants
// themselves (UndoBattleObjects), not which group a combatant is in. Only combatants in both states are compared.
class BattleCombatState
{
public:
    // Everything in the battle now
    static BattleCombatState capture(BattleDialogModel* model);
    // The parts of before and after that differ (the steps keep only these)
    static void reduce(BattleCombatState& before, BattleCombatState& after);

    bool isEmpty() const;
    bool sameAs(const BattleCombatState& other) const;
    // Puts the battle back to this state, setting only what differs
    void restore(BattleDialogModel* model) const;

    // For the step's name: the one combatant that changed (else nullptr) and what changed of it
    BattleDialogModelCombatant* singleCombatant() const;
    int changedCombatantCount() const;
    bool hasOrder() const;
    bool hasActive() const;
    bool hasGroups() const;

    enum Field
    {
        Field_None = 0x00,
        Field_Initiative = 0x01,
        Field_Flags = 0x02,
        Field_HitPoints = 0x04,
        Field_Conditions = 0x08,
        Field_Other = 0x10
    };
    // The fields of the single combatant that differ between before and after (Field values)
    static int changedFields(const BattleCombatState& before, const BattleCombatState& after);

private:
    struct CombatantState
    {
        QPointer<BattleDialogModelCombatant> combatant;
        int initiative = 0;
        bool shown = true;
        bool known = true;
        bool done = false;
        QHash<QString, QVariant> overrides;
        int hitPoints = 0;
        QStringList conditions;
        bool monster = false;
        int legendaryCount = 0;
        QHash<QString, int> resourceCounters;

        bool sameAs(const CombatantState& other) const;
    };

    struct GroupState
    {
        QUuid id;
        QString name;
        int initiative = 0;

        bool operator==(const GroupState& other) const;
    };

    static void restoreCombatant(const CombatantState& state);
    void restoreGroups(BattleDialogModel* model) const;
    void restoreOrder(BattleDialogModel* model) const;
    const CombatantState* findState(const BattleDialogModelCombatant* combatant) const;

    QList<CombatantState> _combatants;
    QList<QPointer<BattleDialogModelCombatant>> _order;    // empty: the order isn't part of this state
    QPointer<BattleDialogModelCombatant> _active;
    bool _hasActive = false;
    QList<GroupState> _groups;
    bool _hasGroups = false;
};

// A change of the combat state (turns and rounds, initiative, rolls and sorting, damage and healing, conditions,
// flags, resources, groups), recorded by BattleFrame after it happened: the first redo does nothing. Changes of the
// same field of the same combatant in quick succession (a spin box's arrows) become one step.
class UndoBattleCombat : public QUndoCommand
{
public:
    UndoBattleCombat(BattleDialogModel* model, const BattleCombatState& before, const BattleCombatState& after, const QString& text, bool named);

    virtual void undo() override;
    virtual void redo() override;
    virtual int id() const override;
    virtual bool mergeWith(const QUndoCommand* other) override;

private:
    QPointer<BattleDialogModel> _model;
    BattleCombatState _before;
    BattleCombatState _after;
    bool _named;            // named by the action that caused it (Next Turn, Roll Initiative...): never merged
    qint64 _timestamp;      // when it was recorded (ms), for merging
    bool _skipRedo;
};

// Adds a marker or deletes it. Adding is pushed after the marker was added (the first redo does nothing). A deleted
// marker is kept by the step (BattleDialogModel::takeMarker); the battle frame gives it a graphics item again when it
// comes back.
class UndoBattleMarker : public QUndoCommand
{
public:
    enum Mode
    {
        Mode_Add,
        Mode_Remove
    };

    UndoBattleMarker(BattleDialogModel* model, UndoMarker* marker, Mode mode);
    virtual ~UndoBattleMarker() override;

    virtual void undo() override;
    virtual void redo() override;

private:
    void attach();
    void detach();

    QPointer<BattleDialogModel> _model;
    QPointer<UndoMarker> _marker;
    Mode _mode;
    bool _detached;
    bool _skipRedo;
};

// A marker's details (title, description, icon, link...) before and after its dialog. Pushed after the change.
class UndoBattleMarkerEdit : public QUndoCommand
{
public:
    UndoBattleMarkerEdit(BattleDialogModel* model, UndoMarker* marker, const MapMarker& oldMarker, const MapMarker& newMarker);

    virtual void undo() override;
    virtual void redo() override;

private:
    void apply(const MapMarker& marker);

    QPointer<BattleDialogModel> _model;
    QPointer<UndoMarker> _marker;
    MapMarker _oldMarker;
    MapMarker _newMarker;
    bool _skipRedo;
};

// One fog action (a stroke, shape, polygon, fill or clear). The fog layer's own stack holds the actions and is what
// gets saved, so this step only steps that stack back and forward; LayerFow makes the undo fast. Pushed after the
// action was done (the first redo does nothing). Actions loaded from the file have no step, so they can't be undone.
class UndoBattleFow : public QUndoCommand
{
public:
    UndoBattleFow(LayerFow* layer, const QString& text);
    // Out of the history: the action's undo backup is no longer needed
    virtual ~UndoBattleFow() override;

    virtual void undo() override;
    virtual void redo() override;

private:
    QPointer<LayerFow> _layer;
    quint64 _actionSerial;          // the action this step belongs to (UndoFowBase::getSerial); 0 = none
    bool _skipRedo;
};

// Adds drawings to a drawing layer or removes them (draw, erase, Delete). Adding is pushed after the drawing was added
// (the first redo does nothing). Removed drawings are kept by the step and put back at the same place in the layer.
class UndoBattleDraw : public QUndoCommand
{
public:
    enum Mode
    {
        Mode_Add,       // the drawings are on the layer already
        Mode_Remove     // redo removes them
    };

    UndoBattleDraw(LayerDraw* layer, const QList<LayerDrawObject*>& objects, Mode mode);
    virtual ~UndoBattleDraw() override;

    virtual void undo() override;
    virtual void redo() override;

private:
    void attach();
    void detach();

    struct Entry
    {
        QPointer<LayerDrawObject> object;
        int index;      // its place in the layer when it was removed
        bool owned;     // removed by this step, so the step deletes it if it leaves the history first
    };

    QPointer<LayerDraw> _layer;
    QList<Entry> _entries;
    Mode _mode;
    bool _skipRedo;
};

#endif // UNDOBATTLE_H
