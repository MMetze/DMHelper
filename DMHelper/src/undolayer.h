#ifndef UNDOLAYER_H
#define UNDOLAYER_H

#include <QUndoCommand>
#include <QPointer>
#include <QPoint>
#include <QSize>
#include <QString>
#include <QVariantMap>
#include <QList>

class Layer;
class LayerScene;
class UndoBattleObjects;

// Undo steps for the layers of an entry (Edit Layers dialog and the layers added on demand). They live in the entry's
// own undo history (UndoSupport::getEntryStack). Layers are referred to by guarded pointers: a removed layer is kept,
// detached, while its step can be undone, so the very same layer (with its fog or drawings) comes back. The tokens and
// effects of a token layer are taken off it first and kept by the step (the battle deletes any left on a removed
// layer), then put back on it.

// The base properties of a layer that the Edit Layers dialog changes
class LayerProperties
{
public:
    static LayerProperties capture(const Layer& layer);
    void apply(Layer& layer) const;

    bool operator==(const LayerProperties& other) const;
    bool operator!=(const LayerProperties& other) const;

    enum Field
    {
        Field_None = 0x00,
        Field_Name = 0x01,
        Field_Visibility = 0x02,
        Field_Link = 0x04,
        Field_Opacity = 0x08,
        Field_Position = 0x10,
        Field_Size = 0x20,
        Field_Audio = 0x40      // a video layer's sound and loop buttons
    };
    // The fields that differ (Field values)
    static int changedFields(const LayerProperties& before, const LayerProperties& after);

    QString name;
    bool visibleDM = true;
    bool visiblePlayer = true;
    bool linkedUp = false;
    qreal opacity = 1.0;
    QPoint position;
    QSize size;
    bool playAudio = false;     // video layers only
    bool looping = false;       // video layers only
};

// Adds a layer or removes it. Adding is pushed after the layer was added (the first redo does nothing); removing removes
// it on the first redo. A removed layer is detached from the scene (LayerScene::detachLayer) and kept by the step; the
// step deletes it when it leaves the history while the layer is detached. It comes back at the same place.
class UndoLayerAttach : public QUndoCommand
{
public:
    enum Mode
    {
        Mode_Add,       // the layer is in the scene already
        Mode_Remove     // redo removes the layer
    };

    UndoLayerAttach(LayerScene* scene, Layer* layer, Mode mode, QUndoCommand* parent = nullptr);
    virtual ~UndoLayerAttach() override;

    virtual void undo() override;
    virtual void redo() override;

private:
    void attach();
    void detach();
    void takeObjects();

    QPointer<LayerScene> _scene;
    QPointer<Layer> _layer;
    int _position;      // its place in the scene when it was detached
    Mode _mode;
    bool _detached;     // the layer is detached (owned by this step)
    bool _skipRedo;
    UndoBattleObjects* _objects;    // a detached token layer's tokens and effects (owned), or null
};

// A layer moved up or down in the scene. Pushed after the move (the first redo does nothing).
class UndoLayerOrder : public QUndoCommand
{
public:
    UndoLayerOrder(LayerScene* scene, Layer* layer, int fromIndex, int toIndex);

    virtual void undo() override;
    virtual void redo() override;

private:
    void moveTo(int index);

    QPointer<LayerScene> _scene;
    QPointer<Layer> _layer;
    int _fromIndex;
    int _toIndex;
    bool _skipRedo;
};

// Name, visibility, link, opacity, position or size of one or more layers (one change in the Edit Layers dialog can
// change linked layers too). Pushed after the change (the first redo does nothing). Changes of the same field of the
// same layer in quick succession (the opacity slider, spin box arrows) become one step.
class UndoLayerProperties : public QUndoCommand
{
public:
    struct Change
    {
        QPointer<Layer> layer;
        LayerProperties before;
        LayerProperties after;
    };

    UndoLayerProperties(LayerScene* scene, const QList<Change>& changes);

    virtual void undo() override;
    virtual void redo() override;
    virtual int id() const override;
    virtual bool mergeWith(const QUndoCommand* other) override;

private:
    void apply(bool useAfter);
    void updateText();

    QPointer<LayerScene> _scene;
    QList<Change> _changes;
    qint64 _timestamp;      // when it was recorded (ms), for merging
    bool _skipRedo;
};

// A layer's settings (Layer::getSettingsState) before and after a change: its settings dialog (fog colour and texture,
// image file and colorize filter, effect and particle settings...), or a ribbon control (grid size, angle, colour...;
// the party icon). Pushed after the change (the first redo does nothing). A mergeable step takes in the next one of the
// same layer and text within UndoSupport::MERGE_WINDOW_MS (spin box arrows).
class UndoLayerSettings : public QUndoCommand
{
public:
    UndoLayerSettings(Layer* layer, const QVariantMap& before, const QVariantMap& after, const QString& text = QString(), bool mergeable = false);

    virtual void undo() override;
    virtual void redo() override;
    virtual int id() const override;
    virtual bool mergeWith(const QUndoCommand* other) override;

private:
    void apply(const QVariantMap& state);

    QPointer<Layer> _layer;
    QVariantMap _before;
    QVariantMap _after;
    bool _mergeable;
    qint64 _timestamp;      // when it was recorded (ms), for merging
    bool _skipRedo;
};

#endif // UNDOLAYER_H
