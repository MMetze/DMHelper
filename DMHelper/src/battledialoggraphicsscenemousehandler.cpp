#include "battledialoggraphicsscenemousehandler.h"
#include "battledialoggraphicsscene.h"
#include "battledialogmodel.h"
#include "layergrid.h"
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QGraphicsSimpleTextItem>
#include <QBrush>
#include <QPen>
#include <QLine>
#include <QtMath>

// Measuring defaults until a scale is set: a grid square of this many pixels stands for this distance
static constexpr qreal DEFAULT_DISTANCE_PIXELS_PER_SQUARE = 5.0;
static constexpr qreal DEFAULT_DISTANCE_UNITS_PER_SQUARE = 5.0;

BattleDialogGraphicsSceneMouseHandlerBase::BattleDialogGraphicsSceneMouseHandlerBase(BattleDialogGraphicsScene& scene) :
    QObject(),
    _scene(scene)
{
}

BattleDialogGraphicsSceneMouseHandlerBase::~BattleDialogGraphicsSceneMouseHandlerBase()
{
}

bool BattleDialogGraphicsSceneMouseHandlerBase::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    Q_UNUSED(mouseEvent);
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerBase::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    Q_UNUSED(mouseEvent);
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerBase::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    Q_UNUSED(mouseEvent);
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerBase::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    Q_UNUSED(mouseEvent);
    return false;
}


/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerDistanceBase::BattleDialogGraphicsSceneMouseHandlerDistanceBase(BattleDialogGraphicsScene& scene)  :
    BattleDialogGraphicsSceneMouseHandlerBase(scene),
    _scale(DEFAULT_DISTANCE_PIXELS_PER_SQUARE),
    _unitsPerSquare(DEFAULT_DISTANCE_UNITS_PER_SQUARE),
    _color(Qt::yellow),
    _lineType(Qt::SolidLine),
    _lineWidth(1)
{
}

BattleDialogGraphicsSceneMouseHandlerDistanceBase::~BattleDialogGraphicsSceneMouseHandlerDistanceBase()
{
}

void BattleDialogGraphicsSceneMouseHandlerDistanceBase::setDistanceScale(qreal pixelsPerSquare, qreal unitsPerSquare)
{
    _scale = pixelsPerSquare;
    _unitsPerSquare = unitsPerSquare;
}

void BattleDialogGraphicsSceneMouseHandlerDistanceBase::setDistanceLineColor(const QColor& color)
{
    _color = color;
}

void BattleDialogGraphicsSceneMouseHandlerDistanceBase::setDistanceLineType(int lineType)
{
    _lineType = lineType;
}

void BattleDialogGraphicsSceneMouseHandlerDistanceBase::setDistanceLineWidth(int lineWidth)
{
    _lineWidth = lineWidth;
}

QString BattleDialogGraphicsSceneMouseHandlerDistanceBase::createDistanceString(qreal lineDistance) const
{
    return QString::number(lineDistance, 'f', 1);
}


/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerDistance::BattleDialogGraphicsSceneMouseHandlerDistance(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerDistanceBase(scene),
    _distanceLine(nullptr),
    _distanceText(nullptr)
{
}

BattleDialogGraphicsSceneMouseHandlerDistance::~BattleDialogGraphicsSceneMouseHandlerDistance()
{
}

void BattleDialogGraphicsSceneMouseHandlerDistance::cleanup()
{
    emit distanceItemChanged(nullptr, nullptr);
    delete _distanceLine; _distanceLine = nullptr;
    delete _distanceText; _distanceText = nullptr;
}

bool BattleDialogGraphicsSceneMouseHandlerDistance::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if((!_distanceLine) || (!_distanceText) || (_scale <= 0.0) || (mouseEvent->buttons() == Qt::NoButton))
        return false;

    QLineF line = _distanceLine->line();
    QPointF position = mouseEvent->scenePos();
    if(_scene.getModel())
    {
        LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_scene.getModel()->getLayerScene().getFirst(DMHelper::LayerType_Grid));
        if((gridLayer) && (gridLayer->getConfig().isSnapToGrid()))
        {
            // Snap the current position to the grid
            QPointF offset = gridLayer->getConfig().getGridOffset() * gridLayer->getConfig().getGridScale() / 100.0;
            position -= offset;
            qreal gridSize = _scene.getModel()->getLayerScene().getScale();
            int intGridSize = static_cast<int>(gridSize);
            position.setX((static_cast<qreal>(static_cast<int>(position.x()) / intGridSize) * gridSize) + gridSize);
            position.setY((static_cast<qreal>(static_cast<int>(position.y()) / intGridSize) * gridSize) + gridSize);
            position += offset;
        }
    }
    line.setP2(position);
    _distanceLine->setLine(line);

    updateDistance();

    mouseEvent->accept();
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerDistance::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(_distanceLine)
        delete _distanceLine;

    QPointF textposition = mouseEvent->scenePos();
    if(_scene.getModel())
    {
        LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_scene.getModel()->getLayerScene().getFirst(DMHelper::LayerType_Grid));
        if((gridLayer) && (gridLayer->getConfig().isSnapToGrid()))
        {
            // Snap the current position to the grid
            QPointF offset = gridLayer->getConfig().getGridOffset() * gridLayer->getConfig().getGridScale() / 100.0;
            textposition -= offset;
            qreal gridSize = _scene.getModel()->getLayerScene().getScale();
            int intGridSize = static_cast<int>(gridSize);
            textposition.setX((static_cast<qreal>(static_cast<int>(textposition.x()) / intGridSize) * gridSize) + gridSize);
            textposition.setY((static_cast<qreal>(static_cast<int>(textposition.y()) / intGridSize) * gridSize) + gridSize);
            textposition += offset;
        }
    }

    _distanceLine = _scene.addLine(QLineF(textposition, textposition), QPen(QBrush(_color), _lineWidth, static_cast<Qt::PenStyle>(_lineType)));
    _distanceLine->setPen(QPen(QBrush(_color), _lineWidth, static_cast<Qt::PenStyle>(_lineType)));
    _distanceLine->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);

    if(_distanceText)
        delete _distanceText;
    _distanceText = _scene.addSimpleText(QString("0"));
    _distanceText->setBrush(QBrush(_color));
    _distanceText->setPos(textposition);
    _distanceText->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
    _distanceText->setFlag(QGraphicsItem::ItemIgnoresTransformations, true);

    QFont textFont = _distanceText->font();
    textFont.setPointSize(16);
    _distanceText->setFont(textFont);

    emit distanceItemChanged(_distanceLine, _distanceText);

    mouseEvent->accept();
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerDistance::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    mouseEvent->accept();
    return false;
}

QGraphicsItem* BattleDialogGraphicsSceneMouseHandlerDistance::getDistanceLine() const
{
    return _distanceLine;
}

QGraphicsSimpleTextItem* BattleDialogGraphicsSceneMouseHandlerDistance::getDistanceText() const
{
    return _distanceText;
}

void BattleDialogGraphicsSceneMouseHandlerDistance::updateDistance()
{
    if((!_distanceLine) || (!_distanceText) || (_scale <= 0.0))
        return;

    QLineF line = _distanceLine->line();
    qreal lineDistance = _unitsPerSquare * line.length() / _scale;

    QString distanceText = createDistanceString(lineDistance);

    _distanceText->setText(distanceText);
    _distanceText->setPos(line.center());
    emit distanceChanged(distanceText);
}


/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerFreeDistance::BattleDialogGraphicsSceneMouseHandlerFreeDistance(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerDistanceBase(scene),
    _mouseDownPos(),
    _distancePath(nullptr),
    _distanceText(nullptr)
{
}

BattleDialogGraphicsSceneMouseHandlerFreeDistance::~BattleDialogGraphicsSceneMouseHandlerFreeDistance()
{
}

void BattleDialogGraphicsSceneMouseHandlerFreeDistance::cleanup()
{
    emit distanceItemChanged(nullptr, nullptr);

    delete _distancePath; _distancePath = nullptr;
    delete _distanceText; _distanceText = nullptr;
}

bool BattleDialogGraphicsSceneMouseHandlerFreeDistance::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if((!_distanceText) || (_scale <= 0.0) || (mouseEvent->buttons() == Qt::NoButton))
        return false;

    QPointF scenePos = mouseEvent->scenePos();
    QPainterPath currentPath;
    if(_distancePath)
    {
        currentPath = _distancePath->path();
        currentPath.lineTo(scenePos);
        _distancePath->setPath(currentPath);
    }
    else
    {
        // Wait for a real move: a path without any line is empty, QGraphicsPathItem drops empty paths, and the next
        // lineTo would then start at (0,0)
        if(scenePos == _mouseDownPos)
            return false;

        currentPath.moveTo(_mouseDownPos);
        currentPath.lineTo(scenePos);
        _distancePath = _scene.addPath(currentPath, QPen(QBrush(_color), _lineWidth, static_cast<Qt::PenStyle>(_lineType)));
        _distancePath->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
        emit distanceItemChanged(_distancePath, _distanceText);
    }
    _distanceText->setPos(scenePos + QPointF(5.0, 5.0));

    updateDistance();

    mouseEvent->accept();
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerFreeDistance::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    _mouseDownPos = mouseEvent->scenePos();

    _distanceText = _scene.addSimpleText(QString("0"));
    _distanceText->setBrush(QBrush(_color));
    QFont textFont = _distanceText->font();
    textFont.setPointSize(16);
    _distanceText->setFont(textFont);
    _distanceText->setPos(_mouseDownPos + QPointF(5.0, 5.0));
    _distanceText->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
    _distanceText->setFlag(QGraphicsItem::ItemIgnoresTransformations, true);

    mouseEvent->accept();
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerFreeDistance::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    mouseEvent->accept();
    return false;
}

QGraphicsItem* BattleDialogGraphicsSceneMouseHandlerFreeDistance::getDistanceLine() const
{
    return _distancePath;
}

QGraphicsSimpleTextItem* BattleDialogGraphicsSceneMouseHandlerFreeDistance::getDistanceText() const
{
    return _distanceText;
}

void BattleDialogGraphicsSceneMouseHandlerFreeDistance::updateDistance()
{
    if((!_distancePath) || (!_distanceText) || (_scale <= 0.0))
        return;

    qreal lineDistance = _unitsPerSquare * _distancePath->path().length() / _scale;
    QString distanceText = createDistanceString(lineDistance);
    _distanceText->setText(distanceText);

    emit distanceChanged(distanceText);
}



/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerPointer::BattleDialogGraphicsSceneMouseHandlerPointer(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerBase(scene)
{
}

BattleDialogGraphicsSceneMouseHandlerPointer::~BattleDialogGraphicsSceneMouseHandlerPointer()
{
}

bool BattleDialogGraphicsSceneMouseHandlerPointer::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    _scene.setPointerPos(mouseEvent->scenePos());
    emit pointerMoved(mouseEvent->scenePos());
    mouseEvent->ignore();
    return true;
}

bool BattleDialogGraphicsSceneMouseHandlerPointer::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    mouseEvent->ignore();
    return true;
}

bool BattleDialogGraphicsSceneMouseHandlerPointer::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    mouseEvent->ignore();
    return true;
}



/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerRaw::BattleDialogGraphicsSceneMouseHandlerRaw(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerBase(scene)
{
}

BattleDialogGraphicsSceneMouseHandlerRaw::~BattleDialogGraphicsSceneMouseHandlerRaw()
{
}

bool BattleDialogGraphicsSceneMouseHandlerRaw::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(mouseEvent)
    {
        emit rawMouseMove(mouseEvent->scenePos(), mouseEvent->buttons(), mouseEvent->modifiers());
        mouseEvent->accept();
    }

    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerRaw::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(mouseEvent)
    {
        emit rawMousePress(mouseEvent->scenePos(), mouseEvent->buttons(), mouseEvent->modifiers());
        mouseEvent->accept();
    }
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerRaw::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(mouseEvent)
    {
        emit rawMouseRelease(mouseEvent->scenePos(), mouseEvent->buttons(), mouseEvent->modifiers());
        mouseEvent->accept();
    }
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerRaw::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(mouseEvent)
    {
        emit rawMouseDoubleClick();
        mouseEvent->accept();
    }
    return false;
}


/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerCamera::BattleDialogGraphicsSceneMouseHandlerCamera(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerBase(scene)
{
}

BattleDialogGraphicsSceneMouseHandlerCamera::~BattleDialogGraphicsSceneMouseHandlerCamera()
{
}

bool BattleDialogGraphicsSceneMouseHandlerCamera::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return checkMouseEvent(mouseEvent);
}

bool BattleDialogGraphicsSceneMouseHandlerCamera::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return checkMouseEvent(mouseEvent);
}

bool BattleDialogGraphicsSceneMouseHandlerCamera::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return checkMouseEvent(mouseEvent);
}

bool BattleDialogGraphicsSceneMouseHandlerCamera::checkMouseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    QGraphicsItem* item = _scene.findTopObject(mouseEvent->scenePos());
    if((item) && (item->zValue() < DMHelper::BattleDialog_Z_Overlay))
    {
        // Ignore any interactions with items other than overlays. The camera rect is set to Z_Overlay when active.
        mouseEvent->ignore();
        return false;
    }
    else
    {
        // Continue with normal processing
        return true;
    }
}


/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerCombatants::BattleDialogGraphicsSceneMouseHandlerCombatants(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerBase(scene)
{
}

BattleDialogGraphicsSceneMouseHandlerCombatants::~BattleDialogGraphicsSceneMouseHandlerCombatants()
{
}

bool BattleDialogGraphicsSceneMouseHandlerCombatants::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return _scene.handleMouseDoubleClickEvent(mouseEvent);
}

bool BattleDialogGraphicsSceneMouseHandlerCombatants::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return _scene.handleMouseMoveEvent(mouseEvent);
}

bool BattleDialogGraphicsSceneMouseHandlerCombatants::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return _scene.handleMousePressEvent(mouseEvent);
}

bool BattleDialogGraphicsSceneMouseHandlerCombatants::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    return _scene.handleMouseReleaseEvent(mouseEvent);
}


/******************************************************************************************************/


BattleDialogGraphicsSceneMouseHandlerMaps::BattleDialogGraphicsSceneMouseHandlerMaps(BattleDialogGraphicsScene& scene) :
    BattleDialogGraphicsSceneMouseHandlerBase(scene)
{
}

BattleDialogGraphicsSceneMouseHandlerMaps::~BattleDialogGraphicsSceneMouseHandlerMaps()
{
}

bool BattleDialogGraphicsSceneMouseHandlerMaps::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    emit mapMouseMove(mouseEvent->scenePos());
    mouseEvent->accept();
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerMaps::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    emit mapMousePress(mouseEvent->scenePos());
    mouseEvent->accept();
    return false;
}

bool BattleDialogGraphicsSceneMouseHandlerMaps::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    emit mapMouseRelease(mouseEvent->scenePos());
    mouseEvent->accept();
    return false;
}
