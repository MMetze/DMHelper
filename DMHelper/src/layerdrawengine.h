#ifndef LAYERDRAWENGINE_H
#define LAYERDRAWENGINE_H

#include "dmconstants.h"
#include <QObject>
#include <QPointF>
#include <QCursor>
#include <QColor>
#include <QString>

class LayerDraw;
class LayerDrawObject;
class QGraphicsItem;
class QGraphicsScene;
class QGraphicsView;
class QKeyEvent;

// The drawing tool and its settings: set from the Draw controls (see RibbonTabBattleView)
struct LayerDrawToolSettings
{
    DMHelper::DrawToolType toolType;
    QColor lineColor;
    int lineWidth;
    Qt::PenStyle lineType;
    bool filled;
    QColor fillColor;
    QString fontFamily;
    int fontSize;
};

class LayerDrawEngine : public QObject
{
    Q_OBJECT
public:
    explicit LayerDrawEngine(QObject *parent = nullptr);

public slots:
    void setDrawLayer(LayerDraw* drawLayer);
    // The view the drawing happens in: its zoom keeps the eraser the same size on the screen
    void setView(QGraphicsView* view);
    void setActive(bool active);
    void setToolSettings(const LayerDrawToolSettings& settings);

    void handleMouseDown(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers);
    void handleMouseMoved(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers);
    void handleMouseUp(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers);
    bool handleKeyPress(QKeyEvent* event);

signals:
    void cursorChanged(const QCursor& cursor);
    // A finished drawing was added to the layer
    void objectAdded(LayerDraw* layer, LayerDrawObject* object);
    // The eraser or the Delete key wants these drawings removed. The listener removes them (as an undo step); with no
    // listener the engine removes and deletes them itself.
    void objectsRemoveRequested(LayerDraw* layer, const QList<LayerDrawObject*>& objects);

private:
    void removeObjects(const QList<LayerDrawObject*>& objects);
    void handlePathMouseDown(const QPointF& pos);
    void handlePathMouseMoved(const QPointF& pos);
    void handleLineMouseDown(const QPointF& pos);
    void handleLineMouseMoved(const QPointF& pos);
    void handleRectMouseDown(const QPointF& pos);
    void handleRectMouseMoved(const QPointF& pos);
    void handleEllipseMouseDown(const QPointF& pos);
    void handleEllipseMouseMoved(const QPointF& pos);
    void handleTextMouseDown(const QPointF& pos);
    void handleEraserMouseDown(const QPointF& pos);
    void handleToolTypeChanged(DMHelper::DrawToolType toolType);
    void commitActiveObject();
    void discardActiveObject();

    LayerDraw* _drawLayer;
    QGraphicsView* _view;
    LayerDrawToolSettings _settings;
    bool _active;

    QPointF _mouseDownPos;
    DMHelper::DrawToolType _activeTool;
    LayerDrawObject* _activeDrawObject;
    QGraphicsItem* _activeItem;
};

#endif // LAYERDRAWENGINE_H
