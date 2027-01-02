#include "layerdrawengine.h"
#include "layerdraw.h"
#include "layerdrawshape.h"
#include "layerdrawstate.h"
#include "layerdrawobject.h"
#include <QMetaMethod>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QPen>
#include <QInputDialog>
#include <QKeyEvent>
#include <QCursor>

// The drawing settings before the Draw controls set them (the same defaults as the controls)
static constexpr int DEFAULT_DRAW_LINE_WIDTH = 5;
static constexpr int DEFAULT_DRAW_FONT_SIZE = 12;
static const char* const DEFAULT_DRAW_FONT_FAMILY = "Arial";

// The eraser end of the pencil in icon_erase.png, in the picture's own pixels: the point that erases
static constexpr int ERASER_TIP_X = 68;
static constexpr int ERASER_TIP_Y = 330;
// How far from that point a drawing can be and still be erased, in screen pixels
static constexpr qreal ERASER_RADIUS = 8.0;

LayerDrawEngine::LayerDrawEngine(QObject *parent) :
    QObject{parent},
    _drawLayer{nullptr},
    _view{nullptr},
    _settings{DMHelper::DrawToolType_Path, QColor(Qt::black), DEFAULT_DRAW_LINE_WIDTH, Qt::SolidLine, false, QColor(Qt::white), QString::fromLatin1(DEFAULT_DRAW_FONT_FAMILY), DEFAULT_DRAW_FONT_SIZE},
    _active{false},
    _mouseDownPos{},
    _activeTool{DMHelper::DrawToolType_Path},
    _activeDrawObject{nullptr},
    _activeItem{nullptr}
{}

void LayerDrawEngine::setDrawLayer(LayerDraw* drawLayer)
{
    _drawLayer = drawLayer;
}

void LayerDrawEngine::setView(QGraphicsView* view)
{
    _view = view;
}

void LayerDrawEngine::setActive(bool active)
{
    _active = active;
    if(_active)
        handleToolTypeChanged(_settings.toolType);
    else
        discardActiveObject();
}

void LayerDrawEngine::setToolSettings(const LayerDrawToolSettings& settings)
{
    const bool toolChanged = (settings.toolType != _settings.toolType);
    _settings = settings;

    // The cursor shows the eraser or the pen
    if((toolChanged) && (_active))
        handleToolTypeChanged(_settings.toolType);
}

void LayerDrawEngine::handleMouseDown(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers)
{
    Q_UNUSED(modifiers);

    if((!_drawLayer) || (!_active) || (buttons == Qt::NoButton))
        return;

    _mouseDownPos = pos;
    _activeTool = _settings.toolType;

    if(_activeDrawObject)
        discardActiveObject();

    switch(_activeTool)
    {
        case DMHelper::DrawToolType_Path:
            handlePathMouseDown(pos);
            break;
        case DMHelper::DrawToolType_Line:
            handleLineMouseDown(pos);
            break;
        case DMHelper::DrawToolType_Rect:
            handleRectMouseDown(pos);
            break;
        case DMHelper::DrawToolType_Ellipse:
            handleEllipseMouseDown(pos);
            break;
        case DMHelper::DrawToolType_Text:
            handleTextMouseDown(pos);
            break;
        case DMHelper::DrawToolType_Eraser:
            handleEraserMouseDown(pos);
            break;
    }
}

void LayerDrawEngine::handleMouseMoved(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers)
{
    Q_UNUSED(modifiers);

    if((!_drawLayer) || (buttons == Qt::NoButton))
        return;

    switch(_activeTool)
    {
        case DMHelper::DrawToolType_Path:
            handlePathMouseMoved(pos);
            break;
        case DMHelper::DrawToolType_Line:
            handleLineMouseMoved(pos);
            break;
        case DMHelper::DrawToolType_Rect:
            handleRectMouseMoved(pos);
            break;
        case DMHelper::DrawToolType_Ellipse:
            handleEllipseMouseMoved(pos);
            break;
        default:
            break;
    }
}

void LayerDrawEngine::handleMouseUp(const QPointF& pos, const Qt::MouseButtons buttons, const Qt::KeyboardModifiers modifiers)
{
    Q_UNUSED(pos);
    Q_UNUSED(buttons);
    Q_UNUSED(modifiers);

    if(!_activeDrawObject)
        return;

    if(!_activeItem)
    {
        discardActiveObject();
        return;
    }

    commitActiveObject();
}

bool LayerDrawEngine::handleKeyPress(QKeyEvent* event)
{
    if((!event) || (!_drawLayer))
        return false;

    if(event->key() == Qt::Key_Delete)
    {
        removeObjects(_drawLayer->getSelectedObjects());
        return true;
    }

    return false;
}

// --- Path tool ---

void LayerDrawEngine::handlePathMouseDown(const QPointF& pos)
{
    _activeDrawObject = new LayerDrawObjectPath(pos, _settings.lineColor, _settings.lineWidth, _settings.lineType);
}

void LayerDrawEngine::handlePathMouseMoved(const QPointF& pos)
{
    LayerDrawObjectPath* pathObject = dynamic_cast<LayerDrawObjectPath*>(_activeDrawObject);
    if(!pathObject)
        return;

    // A move that stays on the last point adds nothing. As the first move it would also break the path: a path without
    // any line is empty, QGraphicsPathItem drops empty paths, and the next lineTo would then start at (0,0).
    if((!pathObject->getPoints().isEmpty()) && (pathObject->getPoints().constLast() == pos))
        return;

    pathObject->addPoint(pos);

    if(!_activeItem)
    {
        _activeItem = _drawLayer->createGraphicsItem(_activeDrawObject);
    }
    else
    {
        QGraphicsPathItem* pathItem = dynamic_cast<QGraphicsPathItem*>(_activeItem);
        if(!pathItem)
            return;

        QPainterPath path = pathItem->path();
        path.lineTo(pos);
        pathItem->setPath(path);
    }
}

// --- Line tool ---

void LayerDrawEngine::handleLineMouseDown(const QPointF& pos)
{
    _activeDrawObject = new LayerDrawObjectLine(pos, pos, _settings.lineColor, _settings.lineWidth, _settings.lineType);
}

void LayerDrawEngine::handleLineMouseMoved(const QPointF& pos)
{
    LayerDrawObjectLine* lineObject = dynamic_cast<LayerDrawObjectLine*>(_activeDrawObject);
    if(!lineObject)
        return;

    lineObject->setEndPoint(pos);

    if(!_activeItem)
    {
        _activeItem = _drawLayer->createGraphicsItem(_activeDrawObject);
    }
    else
    {
        QGraphicsLineItem* lineItem = dynamic_cast<QGraphicsLineItem*>(_activeItem);
        if(!lineItem)
            return;

        lineItem->setLine(QLineF(lineObject->getStartPoint(), pos));
    }
}

// --- Rect tool ---

void LayerDrawEngine::handleRectMouseDown(const QPointF& pos)
{
    QRectF rect(pos, QSizeF(0.0, 0.0));
    bool filled = _settings.filled;
    QColor fillColor = filled ? _settings.fillColor : Qt::transparent;
    _activeDrawObject = new LayerDrawObjectRect(rect, _settings.lineColor, _settings.lineWidth, _settings.lineType, fillColor, filled);
}

void LayerDrawEngine::handleRectMouseMoved(const QPointF& pos)
{
    LayerDrawObjectRect* rectObject = dynamic_cast<LayerDrawObjectRect*>(_activeDrawObject);
    if(!rectObject)
        return;

    QRectF rect = QRectF(_mouseDownPos, pos).normalized();
    rectObject->setRect(rect);

    if(!_activeItem)
    {
        _activeItem = _drawLayer->createGraphicsItem(_activeDrawObject);
    }
    else
    {
        QGraphicsRectItem* rectItem = dynamic_cast<QGraphicsRectItem*>(_activeItem);
        if(!rectItem)
            return;

        rectItem->setRect(rect);
    }
}

// --- Ellipse tool ---

void LayerDrawEngine::handleEllipseMouseDown(const QPointF& pos)
{
    QRectF rect(pos, QSizeF(0.0, 0.0));
    bool filled = _settings.filled;
    QColor fillColor = filled ? _settings.fillColor : Qt::transparent;
    _activeDrawObject = new LayerDrawObjectEllipse(rect, _settings.lineColor, _settings.lineWidth, _settings.lineType, fillColor, filled);
}

void LayerDrawEngine::handleEllipseMouseMoved(const QPointF& pos)
{
    LayerDrawObjectEllipse* ellipseObject = dynamic_cast<LayerDrawObjectEllipse*>(_activeDrawObject);
    if(!ellipseObject)
        return;

    QRectF rect = QRectF(_mouseDownPos, pos).normalized();
    ellipseObject->setRect(rect);

    if(!_activeItem)
    {
        _activeItem = _drawLayer->createGraphicsItem(_activeDrawObject);
    }
    else
    {
        QGraphicsEllipseItem* ellipseItem = dynamic_cast<QGraphicsEllipseItem*>(_activeItem);
        if(!ellipseItem)
            return;

        ellipseItem->setRect(rect);
    }
}

// --- Text tool ---

void LayerDrawEngine::handleTextMouseDown(const QPointF& pos)
{
    bool ok = false;
    QString text = QInputDialog::getText(nullptr, QString("Text"), QString("Enter text:"), QLineEdit::Normal, QString(), &ok);
    if(!ok || text.isEmpty())
        return;

    LayerDrawObjectText* textObject = new LayerDrawObjectText(pos, text, _settings.lineColor, _settings.fontFamily, _settings.fontSize);
    _activeDrawObject = textObject;
    _activeItem = _drawLayer->createGraphicsItem(_activeDrawObject);

    commitActiveObject();
}

// --- Eraser tool ---

void LayerDrawEngine::handleEraserMouseDown(const QPointF& pos)
{
    if(!_drawLayer)
        return;

    const qreal viewScale = _view ? _view->transform().m11() : 1.0;
    LayerDrawObject* erased = _drawLayer->findObjectToErase(pos, viewScale > 0.0 ? ERASER_RADIUS / viewScale : ERASER_RADIUS);
    if(erased)
        removeObjects({erased});
}

void LayerDrawEngine::handleToolTypeChanged(DMHelper::DrawToolType toolType)
{
    if(toolType == DMHelper::DrawToolType_Eraser)
    {
        QPixmap erasePixmap(":/img/data/icon_erase.png");
        int cursorSize = DMHelper::CURSOR_SIZE / 2;
        QPixmap scaled = erasePixmap.scaled(cursorSize, cursorSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        emit cursorChanged(QCursor(scaled,
                                   ERASER_TIP_X * cursorSize / erasePixmap.width(),
                                   ERASER_TIP_Y * cursorSize / erasePixmap.height()));
    }
    else
    {
        QPixmap drawPixmap(":/img/data/icon_edit.png");
        int cursorSize = DMHelper::CURSOR_SIZE / 2;
        QPixmap scaled = drawPixmap.scaled(cursorSize, cursorSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        emit cursorChanged(QCursor(scaled,
                                   58 * cursorSize / drawPixmap.width(),
                                   350 * cursorSize / drawPixmap.height()));
    }
}

// --- Helpers ---

void LayerDrawEngine::commitActiveObject()
{
    if((!_activeDrawObject) || (!_drawLayer))
        return;

    LayerDrawObject* addedObject = _activeDrawObject;
    _drawLayer->addObject(addedObject);
    _activeDrawObject = nullptr;
    _activeItem = nullptr;
    emit objectAdded(_drawLayer, addedObject);
}

void LayerDrawEngine::removeObjects(const QList<LayerDrawObject*>& objects)
{
    if((!_drawLayer) || (objects.isEmpty()))
        return;

    if(isSignalConnected(QMetaMethod::fromSignal(&LayerDrawEngine::objectsRemoveRequested)))
    {
        emit objectsRemoveRequested(_drawLayer, objects);
        return;
    }

    // Nobody keeps an undo step (e.g. the smoke tests): removing the drawing from the layer also drops its pictures
    for(LayerDrawObject* object : objects)
    {
        if((object) && (_drawLayer->getDrawState().takeObject(object->getId())))
            delete object;
    }
}

void LayerDrawEngine::discardActiveObject()
{
    // The layer must forget the object: a new one can get the same address and would then find the deleted item
    if((_drawLayer) && (_activeDrawObject))
        _drawLayer->removeObject(_activeDrawObject);

    if(_activeItem)
    {
        if(_activeItem->scene())
            _activeItem->scene()->removeItem(_activeItem);
        delete _activeItem;
        _activeItem = nullptr;
    }

    delete _activeDrawObject;
    _activeDrawObject = nullptr;
}
