#ifndef LAYERSEDITDIALOG_H
#define LAYERSEDITDIALOG_H

#include <QDialog>
#include <QPointer>
#include <QList>
#include "undolayer.h"

namespace Ui {
class LayersEditDialog;
}

class Layer;
class LayerFrame;
class LayerScene;
class BattleDialogModel;
class QVBoxLayout;
class QUndoStack;

class LayersEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LayersEditDialog(LayerScene& scene, BattleDialogModel* model = nullptr, QWidget *parent = nullptr);
    ~LayersEditDialog();

    // The entry's undo history: every change made here becomes an undo step in it. Without one (nullptr, the
    // default) nothing is recorded and removed layers are deleted.
    void setUndoStack(QUndoStack* undoStack);

    virtual void done(int result) override;

protected slots:
    void selectFrame(LayerFrame* frame);
    void moveUp();
    void moveDown();
    void addLayer();
    void removeLayer();
    void editLayerSettings(LayerFrame* frame);
    void updateSceneSize();
    void updateDMVisibility(LayerFrame* frame);
    void updateVisibility(LayerFrame* frame);
    void linkedUp(LayerFrame* frame);

    void updateRenderer();

    // A layer property changed in a frame: compare all layers with the rest state once the change is complete
    void schedulePropertyCheck();
    void commitPropertyChanges();

protected:
    virtual void resizeEvent(QResizeEvent *event) override;
    virtual void showEvent(QShowEvent *event) override;
    virtual bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void resetLayout();
    void readScene();
    void clearLayout();
    void moveSelectedLayer(int offset);
    void resetPropertyRest();

    struct LayerRest
    {
        QPointer<Layer> layer;
        LayerProperties properties;
    };

    Ui::LayersEditDialog *ui;
    QVBoxLayout* _layerLayout;
    LayerScene& _scene;
    BattleDialogModel* _model;
    QPointer<QUndoStack> _undoStack;
    QList<LayerRest> _propertyRest;     // every layer's properties since the last recorded change
    bool _propertyCheckPending;
};

#endif // LAYERSEDITDIALOG_H
