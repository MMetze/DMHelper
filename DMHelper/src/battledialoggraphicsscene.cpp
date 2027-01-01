#include "battledialoggraphicsscene.h"
#include "mapmarkergraphicsitem.h"
#include "undomarker.h"
#include "battledialogeffectsettingsbase.h"
#include "battledialogmodel.h"
#include "battledialogmodeleffect.h"
#include "battledialogmodeleffectfactory.h"
#include "battledialogmodelmonsterclass.h"
#include "battledialogmodelcharacter.h"
#include "battledialogmodelcombatant.h"
#include "campaign.h"
#include "characterv2.h"
#include "monsterclassv2.h"
#include "movementmodehelper.h"
#include "dmhmessagebox.h"
#include "unselectedpixmap.h"
#include "layertokens.h"
#include "layergrid.h"
#include <QMenu>
#include <QActionGroup>
#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>
#include <QGraphicsItem>
#include <QGraphicsView>
#include <QtMath>
#include <QMimeData>
#include <QMimeDatabase>
#include <QMessageBox>
#include <QPushButton>
#include <QFileDialog>
#include <QInputDialog>
#include <QDebug>

// TODO: adjust grid offsets to really match resized battle contents.

// Distance measuring: units per grid square without a grid, and the pixel count a map's own distance scale refers to
static constexpr qreal DISTANCE_UNITS_PER_GRID_SQUARE = 5.0;
static constexpr qreal MAP_DISTANCE_SCALE_PIXELS = 1000.0;

// Uncomment this to log non-movement mouse actions
//#define BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS

// Uncomment this to log all mouse movement actions
//#define BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEMOVE


BattleDialogGraphicsScene::BattleDialogGraphicsScene(QObject *parent) :
    CameraScene(parent),
    _contextMenuItem(nullptr),
    _model(nullptr),
    _mouseDown(false),
    _mouseDownPos(),
    _mouseDownItem(nullptr),
    _mouseHoverItem(nullptr),
    _previousRotation(0.0),
    _isRotation(false),
    _commandPosition(DMHelper::INVALID_POINT),
    _spaceDown(false),
    _inputMode(-1),
    _pointerPixmapItem(nullptr),
    _pointerVisible(false),
    _pointerPixmap(),
    _selectedIcon(),
    _selectionCount(0),
    _gridDistanceScale(DMHelper::STARTING_GRID_SCALE),
    _distanceMouseHandler(*this),
    _freeDistanceMouseHandler(*this),
    _pointerMouseHandler(*this),
    _rawMouseHandler(*this),
    _cameraMouseHandler(*this),
    _combatantMouseHandler(*this),
    _mapsMouseHandler(*this)
{
    connect(&_distanceMouseHandler, &BattleDialogGraphicsSceneMouseHandlerDistance::distanceChanged, this, &BattleDialogGraphicsScene::distanceChanged);
    connect(&_freeDistanceMouseHandler, &BattleDialogGraphicsSceneMouseHandlerFreeDistance::distanceChanged, this, &BattleDialogGraphicsScene::distanceChanged);
    connect(&_distanceMouseHandler, &BattleDialogGraphicsSceneMouseHandlerDistance::distanceItemChanged, this, &BattleDialogGraphicsScene::distanceItemChanged);
    connect(&_freeDistanceMouseHandler, &BattleDialogGraphicsSceneMouseHandlerFreeDistance::distanceItemChanged, this, &BattleDialogGraphicsScene::distanceItemChanged);

    connect(&_pointerMouseHandler, &BattleDialogGraphicsSceneMouseHandlerPointer::pointerMoved, this, &BattleDialogGraphicsScene::pointerMove);

    connect(&_rawMouseHandler, &BattleDialogGraphicsSceneMouseHandlerRaw::rawMousePress, this, &BattleDialogGraphicsScene::battleMousePress);
    connect(&_rawMouseHandler, &BattleDialogGraphicsSceneMouseHandlerRaw::rawMouseMove, this, &BattleDialogGraphicsScene::battleMouseMove);
    connect(&_rawMouseHandler, &BattleDialogGraphicsSceneMouseHandlerRaw::rawMouseRelease, this, &BattleDialogGraphicsScene::battleMouseRelease);
    connect(&_rawMouseHandler, &BattleDialogGraphicsSceneMouseHandlerRaw::rawMouseDoubleClick, this, &BattleDialogGraphicsScene::battleMouseDoubleClick);

    connect(&_mapsMouseHandler, &BattleDialogGraphicsSceneMouseHandlerMaps::mapMousePress, this, &BattleDialogGraphicsScene::mapMousePress);
    connect(&_mapsMouseHandler, &BattleDialogGraphicsSceneMouseHandlerMaps::mapMouseMove, this, &BattleDialogGraphicsScene::mapMouseMove);
    connect(&_mapsMouseHandler, &BattleDialogGraphicsSceneMouseHandlerMaps::mapMouseRelease, this, &BattleDialogGraphicsScene::mapMouseRelease);

    connect(this, &BattleDialogGraphicsScene::selectionChanged, this, &BattleDialogGraphicsScene::handleSelectionChanged);
}

BattleDialogGraphicsScene::~BattleDialogGraphicsScene()
{
}

void BattleDialogGraphicsScene::setModel(BattleDialogModel* model)
{
    _model = model;
}

BattleDialogModel* BattleDialogGraphicsScene::getModel() const
{
    return _model;
}

void BattleDialogGraphicsScene::createBattleContents()
{
    if(!_model)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: unable to create scene contents, no model exists.";
        return;
    }

    qDebug() << "[Battle Dialog Scene] Creating scene contents";

    LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Grid));
    setDistanceScale(gridLayer ? gridLayer->getConfig().getGridScale() : _model->getGridScale());

    QGraphicsView* view = views().constFirst();
    if(view)
    {
        if(_pointerPixmap.isNull())
            _pointerPixmap.load(":/img/data/arrow.png");
        _pointerPixmapItem = addPixmap(_pointerPixmap.scaled(DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        _pointerPixmapItem->setShapeMode(QGraphicsPixmapItem::BoundingRectShape);
        _pointerPixmapItem->setTransformationMode(Qt::SmoothTransformation);
        QRectF sizeInScene = view->mapToScene(0, 0, DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE).boundingRect();
        _pointerPixmapItem->setScale(sizeInScene.width() / static_cast<qreal>(DMHelper::CURSOR_SIZE));
        _pointerPixmapItem->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
        _pointerPixmapItem->setVisible(_pointerVisible);
    }
}

void BattleDialogGraphicsScene::scaleBattleContents()
{
    if(_pointerPixmapItem)
    {
        QGraphicsView* view = views().constFirst();
        if(view)
        {
            QRectF sizeInScene = view->mapToScene(0, 0, DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE).boundingRect();
            _pointerPixmapItem->setScale(sizeInScene.width() / static_cast<qreal>(DMHelper::CURSOR_SIZE));
        }
    }
}

void BattleDialogGraphicsScene::clearBattleContents()
{
    delete _pointerPixmapItem; _pointerPixmapItem = nullptr;
}

void BattleDialogGraphicsScene::setPointerVisibility(bool visible)
{
    if(_pointerVisible == visible)
        return;

    _pointerVisible = visible;
    if(_pointerPixmapItem)
        _pointerPixmapItem->setVisible(_pointerVisible);
}

void BattleDialogGraphicsScene::setPointerPos(const QPointF& pos)
{
    if(_pointerPixmapItem)
        _pointerPixmapItem->setPos(pos);
}

void BattleDialogGraphicsScene::setPointerPixmap(QPixmap pixmap)
{
    _pointerPixmap = pixmap;
    if(_pointerPixmapItem)
        _pointerPixmapItem->setPixmap(_pointerPixmap.scaled(DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

QPixmap BattleDialogGraphicsScene::getSelectedIcon() const
{
    QPixmap result;

    if((_selectedIcon.isEmpty()) || (!result.load(_selectedIcon)))
        result.load(QString(":/img/data/selected.png"));

    return result;
}

QString BattleDialogGraphicsScene::getSelectedIconFile() const
{
    return _selectedIcon;
}

QPointF BattleDialogGraphicsScene::getCommandPosition() const
{
    return _commandPosition;
}

QGraphicsItem* BattleDialogGraphicsScene::getDistanceLine() const
{
    QGraphicsItem* result = _distanceMouseHandler.getDistanceLine();
    if(!result)
        result = _freeDistanceMouseHandler.getDistanceLine();

    return result;
}

QGraphicsSimpleTextItem* BattleDialogGraphicsScene::getDistanceText() const
{
    QGraphicsSimpleTextItem* result = _distanceMouseHandler.getDistanceText();
    if(!result)
        result = _freeDistanceMouseHandler.getDistanceText();

    return result;
}

QGraphicsItem* BattleDialogGraphicsScene::findTopObject(const QPointF &pos)
{
    QGraphicsView* localView = views().constFirst();
    if(!localView)
        return nullptr;

    QList<QGraphicsItem *> itemList = items(pos, Qt::IntersectsItemBoundingRect, Qt::DescendingOrder, localView->transform());
    if(itemList.count() <= 0)
        return nullptr;

    // Search for the first selectable item
    for(QGraphicsItem* item : std::as_const(itemList))
    {
        if((item)&&((item->flags() & QGraphicsItem::ItemIsSelectable) == QGraphicsItem::ItemIsSelectable))
            return dynamic_cast<QGraphicsItem*>(item);
    }

    // If we get here, nothing selectable was found. The callers assume a returned item is selectable!
    return nullptr;
}

MapMarkerGraphicsItem* BattleDialogGraphicsScene::findMarkerItem(const QPointF &pos)
{
    const QList<QGraphicsItem*> itemList = items(pos);
    for(QGraphicsItem* item : itemList)
    {
        if(!item)
            continue;

        // The marker's icon and texts report the marker type too and are children of the marker group
        if(item->type() != MapMarkerGraphicsItem::Type)
            continue;

        MapMarkerGraphicsItem* markerItem = dynamic_cast<MapMarkerGraphicsItem*>(item);
        if((!markerItem) && (item->parentItem()))
            markerItem = dynamic_cast<MapMarkerGraphicsItem*>(item->parentItem());

        if(markerItem)
            return markerItem;
    }

    return nullptr;
}

BattleDialogModelObject* BattleDialogGraphicsScene::getFinalObjectFromItem(QGraphicsItem* item)
{
    if(!item)
        return nullptr;

    BattleDialogModelEffect* effect = BattleDialogModelEffect::getEffectFromItem(item);
    if(effect)
    {
        return BattleDialogModelEffect::getFinalEffect(effect);
    }
    else
    {
        UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(item);
        return pixmap ? pixmap->getObject() : nullptr;
    }
}

bool BattleDialogGraphicsScene::handleMouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
    qDebug() << "[Battle Dialog Scene] doubleclick detected at " << mouseEvent->scenePos();
#endif

    // Map markers handle their own mouse events
    if((mouseEvent->button() == Qt::LeftButton) && (!findTopObject(mouseEvent->scenePos())) && (findMarkerItem(mouseEvent->scenePos())))
        return true;

    if(mouseEvent->button() == Qt::LeftButton)
    {
        QGraphicsItem* item = findTopObject(mouseEvent->scenePos());

        if(item)
        {
            QUuid itemId = BattleDialogModelEffect::getEffectIdFromItem(item);
            if(!(itemId.isNull()))
            {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
                qDebug() << "[Battle Dialog Scene] doubleclick identified on item " << itemId;
#endif
                _contextMenuItem = item;
                editItem();
                _contextMenuItem = nullptr;
            }
            else if((item->flags() & QGraphicsItem::ItemIsSelectable) == QGraphicsItem::ItemIsSelectable)
            {
                QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(item);
                if(pixItem)
                {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
                    qDebug() << "[Battle Dialog Scene] doubleclick on combatant " << pixItem;
#endif
                    emit itemMouseDoubleClick(pixItem);
                }
            }
        }

        _mouseDown = false;
        _mouseDownItem = nullptr;
        mouseEvent->accept();
        return false;
    }

    return true;
}

bool BattleDialogGraphicsScene::handleMouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(!_mouseDown)
    {
        BattleDialogModelCombatant* newHoverItem = nullptr;
        UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(findTopObject(mouseEvent->scenePos()));
        if(pixmap)
            newHoverItem = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());

        if(_mouseHoverItem != newHoverItem)
        {
            if(_mouseHoverItem)
                emit combatantHover(_mouseHoverItem, false);

            if(newHoverItem)
                emit combatantHover(newHoverItem, true);

            _mouseHoverItem = newHoverItem;
        }
    }
    else
    {
        if(!_mouseDownItem)
        {
            _mouseDown = false;
            return true;
        }

        QGraphicsItem* abstractShape = _mouseDownItem;
        QUuid effectId = BattleDialogModelEffect::getEffectIdFromItem(_mouseDownItem);

        if(mouseEvent->buttons() & Qt::RightButton)
        {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEMOVE
            qDebug() << "[Battle Dialog Scene] right button mouse move detected on " << abstractShape << " at " << mouseEvent->scenePos() << " mousedown=" << _mouseDown;
#endif

            if(_mouseDown)
            {
                // |A·B| = |A| |B| COS(θ)
                // |A×B| = |A| |B| SIN(θ)
                QPointF eventPos = mouseEvent->scenePos() - _mouseDownItem->scenePos();
                qreal cross = _mouseDownPos.x()*eventPos.y()-_mouseDownPos.y()*eventPos.x();
                qreal dot = _mouseDownPos.x()*eventPos.x()+_mouseDownPos.y()*eventPos.y();
                qreal angle = qRadiansToDegrees(qAtan2(cross, dot));

                _isRotation = true;

                if((abstractShape) && (!effectId.isNull()))
                {
                    BattleDialogModelEffect* effect = BattleDialogModelEffect::getEffectFromItem(_mouseDownItem);
                    if(effect)
                        effect->setRotation(_previousRotation + angle);

                    if((effect) && (effect->hasEffectTransform()))
                        effect->updateTransform(_mouseDownItem);
                    else
                        _mouseDownItem->setRotation(_previousRotation + angle);

                    emit effectChanged(abstractShape);
                }
                else
                {
                    // Only battle objects rotate (the party icon, for example, does not)
                    BattleDialogModelObject* object = getFinalObjectFromItem(_mouseDownItem);
                    QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(_mouseDownItem);
                    if((pixItem) && (object))
                        pixItem->setRotation(_previousRotation + angle);

                    if(object)
                        object->setRotation(_previousRotation + angle);
                }
            }

            mouseEvent->accept();
            return false;
        }
        else if(mouseEvent->buttons() & Qt::LeftButton)
        {
            if((abstractShape) && (!effectId.isNull()))
            {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEMOVE
                qDebug() << "[Battle Dialog Scene] left button mouse move detected on " << abstractShape << " at " << mouseEvent->scenePos() << " mousedown=" << _mouseDown;
#endif
                BattleDialogModelEffect* effect = BattleDialogModelEffect::getEffectFromItem(abstractShape);
                if(effect)
                {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEMOVE
                    qDebug() << "[Battle Dialog Scene] left button setting effect position for " << effect << " to shape " << abstractShape;
#endif
                    effect->setPosition(abstractShape->pos());
                }
                emit effectChanged(abstractShape);
            }
            else
            {
                QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(_mouseDownItem);
                if(pixItem)
                {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEMOVE
                    qDebug() << "[Battle Dialog Scene] left mouse move on combatant " << pixItem;
#endif
                    bool result = true;
                    emit itemMoved(pixItem, &result);
                    if(!result)
                        return false;
                }
            }
        }

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEMOVE
        qDebug() << "[Battle Dialog Scene] mouse move default handling triggered " << mouseEvent;
#endif
    }

    return true;
}

bool BattleDialogGraphicsScene::handleMousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    QGraphicsItem* item = findTopObject(mouseEvent->scenePos());
    _isRotation = false;

    // Map markers handle their own left-button events (dragging, details, ctrl-click to open the linked entry)
    if((!item) && (mouseEvent->button() == Qt::LeftButton) && (findMarkerItem(mouseEvent->scenePos())))
        return true;

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
    qDebug() << "[Battle Dialog Scene] mouse press at " << mouseEvent->scenePos() << " item " << item;
#endif

    if(item)
    {
        if(_mouseHoverItem)
        {
            emit combatantHover(_mouseHoverItem, false);
            _mouseHoverItem = nullptr;
        }

        if(!BattleDialogModelEffect::getEffectIdFromItem(item).isNull())
        {
            _mouseDown = true;
            _mouseDownPos = mouseEvent->scenePos() - item->scenePos();
            _mouseDownItem = item;

            if(mouseEvent->button() == Qt::RightButton)
            {
                _previousRotation = _mouseDownItem->rotation();
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
                 qDebug() << "[Battle Dialog Scene] right mouse down on " << _mouseDownItem << " identified: pos=" << _mouseDownPos << ", rot=" << _previousRotation;
#endif
                mouseEvent->accept();
                return false;
            }
            else if(mouseEvent->button() == Qt::LeftButton)
            {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
                qDebug() << "[Battle Dialog Scene] left mouse down on " << _mouseDownItem << " identified: pos=" << _mouseDownPos << ".";
#endif
                emit effectChanged(item);
            }
            else
            {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
                qDebug() << "[Battle Dialog Scene] other mouse button down on " << _mouseDownItem << " identified: pos=" << _mouseDownPos << ".";
#endif
            }
        }
        else if((item->flags() & QGraphicsItem::ItemIsSelectable) == QGraphicsItem::ItemIsSelectable)
        {
            QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(item);
            if(pixItem)
            {
                if((mouseEvent->button() == Qt::LeftButton) ||
                   (mouseEvent->button() == Qt::RightButton))
                {
                    _mouseDown = true;
                    _mouseDownPos = mouseEvent->scenePos() - item->scenePos();
                    _mouseDownItem = item;

                    if(mouseEvent->button() == Qt::RightButton)
                        _previousRotation = _mouseDownItem->rotation();

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
                    if(mouseEvent->button() == Qt::LeftButton)
                        qDebug() << "[Battle Dialog Scene] left mouse down on combatant " << pixItem;
                    else
                        qDebug() << "[Battle Dialog Scene] right mouse down on combatant " << pixItem;
#endif
                    emit itemMouseDown(pixItem, (mouseEvent->button() == Qt::LeftButton));
                    mouseEvent->accept();
                }
            }
        }
    }
    else
    {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
        qDebug() << "[Battle Dialog Scene] ignoring mouse click for non-selectable item " << item;
#endif
        mouseEvent->ignore();
        return false;
    }

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
    qDebug() << "[Battle Dialog Scene] mouse press default handling triggered " << mouseEvent;
#endif

    return true;
}

bool BattleDialogGraphicsScene::handleMouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if((mouseEvent->button() == Qt::RightButton) && (!_isRotation))
    {
        QGraphicsItem* item = findTopObject(mouseEvent->scenePos());
        QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(item);

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
        qDebug() << "[Battle Dialog Scene] right mouse released at " << mouseEvent->scenePos() << " for item " << item;
#endif

        emit itemMouseUp(pixItem);

        QMenu menu(views().constFirst());
        if((item) && (!BattleDialogModelEffect::getEffectIdFromItem(item).isNull()))
        {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
            qDebug() << "[Battle Dialog Scene] right click identified on effect " << item;
#endif
            if(_mouseDownPos == mouseEvent->scenePos() - item->scenePos())
            {
                _contextMenuItem = item;

                QAction* rollItem = new QAction(QString("Apply Effect..."), &menu);
                connect(rollItem, SIGNAL(triggered()), this, SLOT(rollItem()));
                menu.addAction(rollItem);

                BattleDialogModelObject* object = getFinalObjectFromItem(item);
                if(object)
                {
                    if(object->getLinkedObject() == nullptr)
                    {
                        QAction* linkItemAction = new QAction(QString("Link Effect..."), &menu);
                        connect(linkItemAction, SIGNAL(triggered()), this, SLOT(linkItem()));
                        menu.addAction(linkItemAction);
                    }
                    else
                    {
                        QAction* unlinkItemAction = new QAction(QString("Unlink Effect"), &menu);
                        connect(unlinkItemAction, SIGNAL(triggered()), this, SLOT(unlinkItem()));
                        menu.addAction(unlinkItemAction);
                    }
                }

                if((_model) && (_model->getLayerScene().layerCount(DMHelper::LayerType_Tokens) > 1))
                {
                    QAction* shiftItem = new QAction(QString("Change Layer..."), &menu);
                    connect(shiftItem, SIGNAL(triggered()), this, SLOT(changeEffectLayer()));
                    menu.addAction(shiftItem);
                }

                menu.addSeparator();

                QAction* edtItem = new QAction(QString("Edit Effect..."), &menu);
                connect(edtItem, SIGNAL(triggered()), this, SLOT(editItem()));
                menu.addAction(edtItem);

                int selectedEffectCount = 0;
                const QList<QGraphicsItem*> selectedForMenu = selectedItems();
                if(selectedForMenu.contains(item))
                {
                    foreach(QGraphicsItem* selItem, selectedForMenu)
                    {
                        if((selItem) && (!BattleDialogModelEffect::getEffectIdFromItem(selItem).isNull()))
                            ++selectedEffectCount;
                    }
                }
                const QString deleteLabel = (selectedEffectCount > 1) ? QString("Delete Effects...") : QString("Delete Effect...");
                QAction* deleteItem = new QAction(deleteLabel, &menu);
                connect(deleteItem, SIGNAL(triggered()), this, SLOT(deleteItem()));
                menu.addAction(deleteItem);

                QAction* duplicateItem = new QAction(QString("Duplicate..."), &menu);
                connect(duplicateItem, SIGNAL(triggered()), this, SIGNAL(duplicateSelection()));
                menu.addAction(duplicateItem);

                menu.addSeparator();
            }
        }
        else if((item) && (pixItem) && ((item->flags() & QGraphicsItem::ItemIsSelectable) == QGraphicsItem::ItemIsSelectable) && (getFinalObjectFromItem(item)))
        {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
            qDebug() << "[Battle Dialog Scene] right click identified on combatant " << pixItem;
#endif
            _contextMenuItem = item;
            _mouseDownPos = mouseEvent->scenePos();

            QAction* activateItem = new QAction(QString("Activate"), &menu);
            connect(activateItem, SIGNAL(triggered()), this, SLOT(activateCombatant()));
            menu.addAction(activateItem);

            QAction* removeItem = new QAction(QString("Remove"), &menu);
            connect(removeItem, SIGNAL(triggered()), this, SLOT(removeCombatant()));
            menu.addAction(removeItem);

            BattleDialogModelObject* object = getFinalObjectFromItem(item);
            if(object)
            {
                if(object->getLinkedObject() == nullptr)
                {
                    QAction* linkItemAction = new QAction(QString("Link Combatant..."), &menu);
                    connect(linkItemAction, SIGNAL(triggered()), this, SLOT(linkItem()));
                    menu.addAction(linkItemAction);
                }
                else
                {
                    QAction* unlinkItemAction = new QAction(QString("Unlink Combatant"), &menu);
                    connect(unlinkItemAction, SIGNAL(triggered()), this, SLOT(unlinkItem()));
                    menu.addAction(unlinkItemAction);
                }
            }

            if((_model) && (_model->getLayerScene().layerCount(DMHelper::LayerType_Tokens) > 1))
            {
                QAction* shiftItem = new QAction(QString("Change Layer..."), &menu);
                connect(shiftItem, SIGNAL(triggered()), this, SLOT(changeCombatantLayer()));
                menu.addAction(shiftItem);
            }

            QAction* duplicateItem = new QAction(QString("Duplicate..."), &menu);
            connect(duplicateItem, SIGNAL(triggered()), this, SIGNAL(duplicateSelection()));
            menu.addAction(duplicateItem);

            menu.addSeparator();

            QAction* damageItem = new QAction(QString("Damage..."), &menu);
            connect(damageItem, SIGNAL(triggered()), this, SLOT(damageCombatant()));
            menu.addAction(damageItem);

            QAction* healItem = new QAction(QString("Heal..."), &menu);
            connect(healItem, SIGNAL(triggered()), this, SLOT(healCombatant()));
            menu.addAction(healItem);

            QAction* editConditionsItem = new QAction(QString("Edit Conditions..."), &menu);
            connect(editConditionsItem, SIGNAL(triggered()), this, SLOT(editCombatantConditions()));
            menu.addAction(editConditionsItem);

            Campaign* campaign = _model ? dynamic_cast<Campaign*>(_model->getParentByType(DMHelper::CampaignType_Campaign)) : nullptr;
            if((campaign) && (campaign->getRuleset().getMovementType() == DMHelper::MovementType_Distance))
            {
                QList<BattleDialogModelCombatant*> movementTargets;
                QList<QGraphicsItem*> selectedForMovement = selectedItems();
                if((selectedForMovement.count() > 0) && (selectedForMovement.contains(item)))
                {
                    foreach(QGraphicsItem* selItem, selectedForMovement)
                    {
                        UnselectedPixmap* selPix = dynamic_cast<UnselectedPixmap*>(selItem);
                        if(selPix)
                        {
                            BattleDialogModelCombatant* c = dynamic_cast<BattleDialogModelCombatant*>(selPix->getObject());
                            if((c) && (!movementTargets.contains(c)))
                                movementTargets.append(c);
                        }
                    }
                }
                else
                {
                    BattleDialogModelCombatant* c = dynamic_cast<BattleDialogModelCombatant*>(object);
                    if(c)
                        movementTargets.append(c);
                }

                if(!movementTargets.isEmpty())
                {
                    QMenu* movementMenu = menu.addMenu(QStringLiteral("Movement Mode"));
                    QActionGroup* movementGroup = new QActionGroup(movementMenu);
                    movementGroup->setExclusive(true);

                    const QList<MovementModeHelper::MovementModeValue> commonModes = MovementModeHelper::intersectMovementModes(movementTargets);

                    bool sameMode = true;
                    QString checkedMode;
                    for(int i = 0; i < movementTargets.count(); ++i)
                    {
                        BattleDialogModelCombatant* target = movementTargets.at(i);
                        const QString effectiveMode = MovementModeHelper::effectiveMovementModeKey(target, MovementModeHelper::getMovementModes(target));
                        if(i == 0)
                            checkedMode = effectiveMode;
                        else if(effectiveMode != checkedMode)
                            sameMode = false;
                    }

                    for(const MovementModeHelper::MovementModeValue& mode : commonModes)
                    {
                        QAction* modeAction = new QAction(QStringLiteral("%1 (%2 ft.)").arg(mode.label).arg(mode.speedFt), movementMenu);
                        modeAction->setCheckable(true);
                        modeAction->setChecked(sameMode && (checkedMode == mode.key));
                        movementGroup->addAction(modeAction);
                        connect(modeAction, &QAction::triggered, this, [movementTargets, selectedKey = mode.key]() {
                            for(BattleDialogModelCombatant* target : movementTargets)
                            {
                                if(!target)
                                    continue;

                                const QList<MovementModeHelper::MovementModeValue> targetModes = MovementModeHelper::getMovementModes(target);
                                if(MovementModeHelper::hasMovementMode(targetModes, selectedKey))
                                {
                                    target->setSelectedMovementMode(selectedKey);
                                    target->clearCustomMovementSpeedFt();
                                }
                            }
                        });
                        movementMenu->addAction(modeAction);
                    }

                    if(!commonModes.isEmpty())
                        movementMenu->addSeparator();

                    QAction* customAction = new QAction(QStringLiteral("Custom..."), movementMenu);
                    connect(customAction, &QAction::triggered, this, [this, movementTargets]() {
                        if(movementTargets.isEmpty())
                            return;

                        int initialValue = movementTargets.first()->getCustomMovementSpeedFt();
                        if(initialValue <= 0)
                            initialValue = qMax(MovementModeHelper::CustomMovementMinSpeed, MovementModeHelper::effectiveMovementSpeedFt(movementTargets.first()));

                        bool ok = false;
                        const int customSpeed = QInputDialog::getInt(views().constFirst(),
                                                                     QStringLiteral("Custom Movement Speed"),
                                                                     QStringLiteral("Movement speed (ft.):"),
                                                                     initialValue,
                                                                     MovementModeHelper::CustomMovementMinSpeed,
                                                                     MovementModeHelper::CustomMovementMaxSpeed,
                                                                     1,
                                                                     &ok);
                        if(!ok)
                            return;

                        for(BattleDialogModelCombatant* target : movementTargets)
                        {
                            if(!target)
                                continue;

                            target->setCustomMovementSpeedFt(customSpeed);
                            target->setSelectedMovementMode(QStringLiteral("custom"));
                        }
                    });
                    movementMenu->addAction(customAction);
                }
            }

            {
                QList<BattleDialogModelCombatant*> sizeTargets;
                const QList<QGraphicsItem*> selectedForSize = selectedItems();
                if(selectedForSize.contains(item))
                {
                    for(QGraphicsItem* selItem : selectedForSize)
                    {
                        UnselectedPixmap* selPix = dynamic_cast<UnselectedPixmap*>(selItem);
                        BattleDialogModelCombatant* c = selPix ? dynamic_cast<BattleDialogModelCombatant*>(selPix->getObject()) : nullptr;
                        if((c) && (c->getCombatantType() != DMHelper::CombatantType_InitiativeEvent) && (!sizeTargets.contains(c)))
                            sizeTargets.append(c);
                    }
                }
                else
                {
                    BattleDialogModelCombatant* c = dynamic_cast<BattleDialogModelCombatant*>(object);
                    if((c) && (c->getCombatantType() != DMHelper::CombatantType_InitiativeEvent))
                        sizeTargets.append(c);
                }

                if(!sizeTargets.isEmpty())
                {
                    QMenu* sizeMenu = menu.addMenu(QStringLiteral("Size"));
                    QActionGroup* sizeGroup = new QActionGroup(sizeMenu);
                    sizeGroup->setExclusive(true);

                    const int currentSize = sizeTargets.first()->getSizeCategory();
                    bool sameSize = true;
                    for(BattleDialogModelCombatant* target : sizeTargets)
                    {
                        if(target->getSizeCategory() != currentSize)
                            sameSize = false;
                    }

                    for(int sizeCategory = DMHelper::CombatantSize_Tiny; sizeCategory <= DMHelper::CombatantSize_Colossal; ++sizeCategory)
                    {
                        QAction* sizeAction = new QAction(MonsterClassv2::convertCategoryToSize(sizeCategory), sizeMenu);
                        sizeAction->setCheckable(true);
                        sizeAction->setChecked(sameSize && (currentSize == sizeCategory));
                        sizeGroup->addAction(sizeAction);
                        connect(sizeAction, &QAction::triggered, this, [sizeTargets, sizeCategory]() {
                            for(BattleDialogModelCombatant* target : sizeTargets)
                                target->setSizeCategoryOverride(sizeCategory);
                        });
                        sizeMenu->addAction(sizeAction);
                    }
                }
            }

            menu.addSeparator();

            // Determine visibility/known state of relevant combatants for conditional menu items
            {
                bool anyVisible = false;
                bool anyHidden = false;
                bool anyKnown = false;
                bool anyUnknown = false;

                QList<QGraphicsItem*> selected = selectedItems();
                if((selected.count() > 0) && (selected.contains(item)))
                {
                    foreach(QGraphicsItem* selItem, selected)
                    {
                        UnselectedPixmap* selPix = dynamic_cast<UnselectedPixmap*>(selItem);
                        if(selPix)
                        {
                            BattleDialogModelCombatant* c = dynamic_cast<BattleDialogModelCombatant*>(selPix->getObject());
                            if(c)
                            {
                                if(c->getShown()) anyVisible = true; else anyHidden = true;
                                if(c->getKnown()) anyKnown = true; else anyUnknown = true;
                            }
                        }
                    }
                }
                else
                {
                    BattleDialogModelCombatant* c = dynamic_cast<BattleDialogModelCombatant*>(object);
                    if(c)
                    {
                        if(c->getShown()) anyVisible = true; else anyHidden = true;
                        if(c->getKnown()) anyKnown = true; else anyUnknown = true;
                    }
                }

                if(anyVisible)
                {
                    QAction* hideSelectedItem = new QAction(QString("Mark Invisible"), &menu);
                    connect(hideSelectedItem, SIGNAL(triggered()), this, SLOT(hideSelectedCombatants()));
                    menu.addAction(hideSelectedItem);
                }

                if(anyHidden)
                {
                    QAction* unhideSelectedItem = new QAction(QString("Mark Visible"), &menu);
                    connect(unhideSelectedItem, SIGNAL(triggered()), this, SLOT(unhideSelectedCombatants()));
                    menu.addAction(unhideSelectedItem);
                }

                if(anyKnown)
                {
                    QAction* unknowSelectedItem = new QAction(QString("Mark Unknown"), &menu);
                    connect(unknowSelectedItem, SIGNAL(triggered()), this, SLOT(unknowSelectedCombatants()));
                    menu.addAction(unknowSelectedItem);
                }

                if(anyUnknown)
                {
                    QAction* knowSelectedItem = new QAction(QString("Mark Known"), &menu);
                    connect(knowSelectedItem, SIGNAL(triggered()), this, SLOT(knowSelectedCombatants()));
                    menu.addAction(knowSelectedItem);
                }
            }

            menu.addSeparator();

            if(object)
            {
                BattleDialogModelMonsterClass* monster = dynamic_cast<BattleDialogModelMonsterClass*>(object);
                if(monster)
                {
                    MonsterClassv2* monsterClass = monster->getMonsterClass();
                    if(monsterClass)
                    {
                        // Parented to the menu - QMenu::addMenu(QMenu*) does not take ownership
                        QMenu* tokenMenu = new QMenu(QString("Select Token..."), &menu);

                        QStringList iconList = monsterClass->getIconList();
                        for(int i = 0; i < iconList.count(); ++i)
                        {
                            QAction* tokenAction = new QAction(iconList.at(i), tokenMenu);
                            connect(tokenAction, &QAction::triggered, [this, i, monster](){this->changeMonsterToken(monster, i);});
                            tokenMenu->addAction(tokenAction);
                        }

                        QAction* customAction = new QAction(QString("Custom..."), tokenMenu);
                        connect(customAction, &QAction::triggered, [this, monster](){this->changeMonsterTokenCustom(monster);});
                        tokenMenu->addAction(customAction);

                        menu.addMenu(tokenMenu);
                        menu.addSeparator();
                    }
                }

                BattleDialogModelCharacter* characterCombatant = dynamic_cast<BattleDialogModelCharacter*>(object);
                if(characterCombatant)
                {
                    Characterv2* character = characterCombatant->getCharacter();
                    if(character)
                    {
                        QMenu* tokenMenu = new QMenu(QString("Select Token..."), &menu);

                        QStringList iconList = character->getIconList();
                        for(int i = 0; i < iconList.count(); ++i)
                        {
                            QFileInfo fi(iconList.at(i));
                            QAction* tokenAction = new QAction(fi.fileName(), tokenMenu);
                            connect(tokenAction, &QAction::triggered, [this, i, characterCombatant](){this->changeCharacterToken(characterCombatant, i);});
                            tokenMenu->addAction(tokenAction);
                        }

                        QAction* customAction = new QAction(QString("Custom..."), tokenMenu);
                        connect(customAction, &QAction::triggered, [this, characterCombatant](){this->changeCharacterTokenCustom(characterCombatant);});
                        tokenMenu->addAction(customAction);

                        menu.addMenu(tokenMenu);
                        menu.addSeparator();
                    }
                }
            }

            // Group/Ungroup actions
            {
                BattleDialogModelCombatant* combatantObj = dynamic_cast<BattleDialogModelCombatant*>(object);

                QList<QGraphicsItem*> selectedForGroup = selectedItems();
                int selectedCombatantCount = 0;
                if((selectedForGroup.count() > 0) && (selectedForGroup.contains(item)))
                {
                    foreach(QGraphicsItem* selItem, selectedForGroup)
                    {
                        UnselectedPixmap* selPix = dynamic_cast<UnselectedPixmap*>(selItem);
                        if(selPix)
                        {
                            BattleDialogModelCombatant* c = dynamic_cast<BattleDialogModelCombatant*>(selPix->getObject());
                            if(c)
                                ++selectedCombatantCount;
                        }
                    }
                }

                if((selectedCombatantCount >= 1) || (combatantObj != nullptr))
                {
                    QAction* groupItem = new QAction(QString("Group Selected..."), &menu);
                    connect(groupItem, &QAction::triggered, this, [this, item]() {
                        if((selectedItems().isEmpty()) && (item))
                            item->setSelected(true);

                        groupSelectedCombatants();
                    });
                    menu.addAction(groupItem);
                }

                if((combatantObj) && (!combatantObj->getGroupId().isNull()))
                {
                    QAction* removeFromGroupItem = new QAction(QString("Remove from Group"), &menu);
                    connect(removeFromGroupItem, SIGNAL(triggered()), this, SLOT(removeFromGroupCombatant()));
                    menu.addAction(removeFromGroupItem);

                    QAction* ungroupItem = new QAction(QString("Ungroup All"), &menu);
                    connect(ungroupItem, SIGNAL(triggered()), this, SLOT(ungroupSelectedCombatants()));
                    menu.addAction(ungroupItem);
                }

                if((selectedCombatantCount >= 1) || (combatantObj != nullptr) || ((combatantObj) && (!combatantObj->getGroupId().isNull())))
                    menu.addSeparator();
            }
        }
        else
        {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
            qDebug() << "[Battle Dialog Scene] right click identified on background";
#endif
            _mouseDownPos = mouseEvent->scenePos();

            MapMarkerGraphicsItem* markerItem = item ? nullptr : findMarkerItem(mouseEvent->scenePos());
            UndoMarker* marker = markerItem ? markerItem->getMarker() : nullptr;
            if(marker)
            {
                QAction* editMarkerAction = new QAction(QString("Edit Marker..."), &menu);
                connect(editMarkerAction, &QAction::triggered, this, [this, marker]() { emit editMarker(marker); });
                menu.addAction(editMarkerAction);

                QAction* deleteMarkerAction = new QAction(QString("Delete Marker..."), &menu);
                connect(deleteMarkerAction, &QAction::triggered, this, [this, marker]() { emit deleteMarker(marker); });
                menu.addAction(deleteMarkerAction);

                menu.addSeparator();
            }
        }

        QAction* addRadiusItem = new QAction(QString("Create Radius Effect"), &menu);
        connect(addRadiusItem, SIGNAL(triggered()), this, SIGNAL(addEffectRadius()));
        menu.addAction(addRadiusItem);

        QAction* addConeItem = new QAction(QString("Create Cone Effect"), &menu);
        connect(addConeItem, SIGNAL(triggered()), this, SIGNAL(addEffectCone()));
        menu.addAction(addConeItem);

        QAction* addCubeItem = new QAction(QString("Create Cube Effect"), &menu);
        connect(addCubeItem, SIGNAL(triggered()), this, SIGNAL(addEffectCube()));
        menu.addAction(addCubeItem);

        QAction* addLineItem = new QAction(QString("Create Line Effect"), &menu);
        connect(addLineItem, SIGNAL(triggered()), this, SIGNAL(addEffectLine()));
        menu.addAction(addLineItem);

        QAction* addSmokeItem = new QAction(QString("Create Smoke Effect"), &menu);
        connect(addSmokeItem, SIGNAL(triggered()), this, SIGNAL(addEffectSmoke()));
        menu.addAction(addSmokeItem);

        QAction* addFireItem = new QAction(QString("Create Fire Effect"), &menu);
        connect(addFireItem, SIGNAL(triggered()), this, SIGNAL(addEffectFire()));
        menu.addAction(addFireItem);

        QAction* addSparksItem = new QAction(QString("Create Sparks Effect"), &menu);
        connect(addSparksItem, SIGNAL(triggered()), this, SIGNAL(addEffectSparks()));
        menu.addAction(addSparksItem);

        QAction* addLightItem = new QAction(QString("Create Light Effect"), &menu);
        connect(addLightItem, SIGNAL(triggered()), this, SIGNAL(addEffectLight()));
        menu.addAction(addLightItem);

        menu.addSeparator();

        QAction* addPCItem = new QAction(QString("Add PC..."), &menu);
        connect(addPCItem, SIGNAL(triggered()), this, SIGNAL(addPC()));
        menu.addAction(addPCItem);

        QAction* addMonsterItem = new QAction(QString("Add Monsters..."), &menu);
        connect(addMonsterItem, SIGNAL(triggered()), this, SIGNAL(addMonsters()));
        menu.addAction(addMonsterItem);

        QAction* addNPCItem = new QAction(QString("Add NPC..."), &menu);
        connect(addNPCItem, SIGNAL(triggered()), this, SIGNAL(addNPC()));
        menu.addAction(addNPCItem);

        QAction* addObjectItem = new QAction(QString("Add Image Object..."), &menu);
        connect(addObjectItem, SIGNAL(triggered()), this, SIGNAL(addEffectObject()));
        menu.addAction(addObjectItem);

        QAction* addObjectVideoItem = new QAction(QString("Add Video Object..."), &menu);
        connect(addObjectVideoItem, SIGNAL(triggered()), this, SIGNAL(addEffectObjectVideo()));
        menu.addAction(addObjectVideoItem);

        QAction* castItem = new QAction(QString("Cast Spell..."), &menu);
        connect(castItem, SIGNAL(triggered()), this, SIGNAL(castSpell()));
        menu.addAction(castItem);

        menu.addSeparator();

        QAction* addMarkerItem = new QAction(QString("Add Marker..."), &menu);
        connect(addMarkerItem, &QAction::triggered, this, [this, markerPosition = mouseEvent->scenePos()]() { emit addMarker(markerPosition); });
        menu.addAction(addMarkerItem);

        _commandPosition = _mouseDownPos;
        menu.exec(mouseEvent->screenPos());
        _commandPosition = DMHelper::INVALID_POINT;
    }
    else if(mouseEvent->button() == Qt::LeftButton)
    {
        QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(_mouseDownItem);

        if(pixItem)
        {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
            qDebug() << "[Battle Dialog Scene] left mouse released at " << mouseEvent->scenePos() << " for item " << pixItem;
#endif
            emit itemMouseUp(pixItem);
        }
        else
        {
#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
            qDebug() << "[Battle Dialog Scene] left mouse released on background";
#endif
        }
    }

    _contextMenuItem = nullptr;
    _mouseDown = false;
    _mouseDownItem = nullptr;

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
    qDebug() << "[Battle Dialog Scene] mouse release default handling triggered " << mouseEvent;
#endif

    return true;
}

QPointF BattleDialogGraphicsScene::getViewportCenter()
{
    QPointF combatantPos(DMHelper::INVALID_POINT);

    QGraphicsView* view = views().constFirst();
    if(view)
    {
        QRectF viewportRect = view->mapToScene(view->viewport()->rect()).boundingRect().toAlignedRect();
        combatantPos = viewportRect.topLeft() + QPointF(viewportRect.width() / 2, viewportRect.height() / 2);
    }

    return combatantPos;
}

void BattleDialogGraphicsScene::setDistanceScale(qreal gridScale)
{
    if(gridScale <= 0.0)
        return;

    _gridDistanceScale = gridScale;
    applyDistanceScale();
}

void BattleDialogGraphicsScene::applyDistanceScale()
{
    // The measuring tools count the nearest grid's distance per square for each grid square. A battle without a grid
    // counts DISTANCE_UNITS_PER_GRID_SQUARE units per square of the battle's grid scale, unless it has its own scale in
    // units per MAP_DISTANCE_SCALE_PIXELS pixels, as maps had.
    qreal pixelsPerSquare = _gridDistanceScale;
    qreal unitsPerSquare = DISTANCE_UNITS_PER_GRID_SQUARE;
    LayerGrid* gridLayer = _model ? dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Grid)) : nullptr;
    if(gridLayer)
    {
        pixelsPerSquare = gridLayer->getConfig().getGridScale();
        unitsPerSquare = gridLayer->getConfig().getDistancePerSquare();
    }
    else if((_model) && (_model->getDistanceScale() > 0))
    {
        pixelsPerSquare = MAP_DISTANCE_SCALE_PIXELS;
        unitsPerSquare = _model->getDistanceScale();
    }

    _distanceMouseHandler.setDistanceScale(pixelsPerSquare, unitsPerSquare);
    _freeDistanceMouseHandler.setDistanceScale(pixelsPerSquare, unitsPerSquare);
}

void BattleDialogGraphicsScene::setDistanceLineColor(const QColor& color)
{
    _distanceMouseHandler.setDistanceLineColor(color);
    _freeDistanceMouseHandler.setDistanceLineColor(color);
}

void BattleDialogGraphicsScene::setDistanceLineType(int lineType)
{
    _distanceMouseHandler.setDistanceLineType(lineType);
    _freeDistanceMouseHandler.setDistanceLineType(lineType);
}

void BattleDialogGraphicsScene::setDistanceLineWidth(int lineWidth)
{
    _distanceMouseHandler.setDistanceLineWidth(lineWidth);
    _freeDistanceMouseHandler.setDistanceLineWidth(lineWidth);
}

void BattleDialogGraphicsScene::setInputMode(int inputMode)
{
    if(((_inputMode == DMHelper::BattleFrameState_Distance) || (_inputMode == DMHelper::BattleFrameState_FreeDistance)) &&
       ((inputMode != DMHelper::BattleFrameState_Distance) && (inputMode != DMHelper::BattleFrameState_FreeDistance)))
    {
        _distanceMouseHandler.cleanup();
        _freeDistanceMouseHandler.cleanup();
    }

    _inputMode = inputMode;
}

void BattleDialogGraphicsScene::setSelectedIcon(const QString& selectedIcon)
{
    _selectedIcon = selectedIcon;
}

void BattleDialogGraphicsScene::editItem()
{
    if(!_model)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: unable to edit item, no model exists!";
        return;
    }

    if(!_contextMenuItem)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: attempted to edit item, no context menu item known! ";
        return;
    }

    BattleDialogModelEffect* effect = BattleDialogModelEffect::getEffectFromItem(_contextMenuItem);
    if(!effect)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: attempted to edit item, no model data available! " << _contextMenuItem;
        return;
    }

    BattleDialogEffectSettingsBase* settings = effect->getEffectEditor();
    if(!settings)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: attempted to edit item, not effect editor available for this effect: " << _contextMenuItem;
        return;
    }

    // Merge in any other selected effects of the same type
    QList<QGraphicsItem*> selected = selectedItems();
    foreach(QGraphicsItem* effectItem, selected)
    {
        BattleDialogModelEffect* selectedEffect = BattleDialogModelEffect::getEffectFromItem(effectItem);
        if((selectedEffect) && (selectedEffect != effect) && (selectedEffect->getEffectType() == effect->getEffectType()))
            settings->mergeValuesToSettings(*selectedEffect);
    }

    settings->exec();
    if(settings->result() == QDialog::Accepted)
    {
        QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);

        QList<BattleDialogModelEffect*> editedEffects;
        foreach(QGraphicsItem* effectItem, selected)
        {
            BattleDialogModelEffect* selectedEffect = BattleDialogModelEffect::getEffectFromItem(effectItem);
            if((selectedEffect) && (selectedEffect->getEffectType() == effect->getEffectType()) && (!editedEffects.contains(selectedEffect)))
                editedEffects.append(selectedEffect);
        }
        emit effectsAboutToBeEdited(editedEffects);

        foreach(QGraphicsItem* effectItem, selected)
        {
            BattleDialogModelEffect* selectedEffect = BattleDialogModelEffect::getEffectFromItem(effectItem);
            if((selectedEffect) && (selectedEffect->getEffectType() == effect->getEffectType()))
            {
                settings->copyValuesFromSettings(*selectedEffect);
                LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(_model->getLayerFromEffect(tokenLayers, selectedEffect));
                if(tokenLayer)
                {
                    QGraphicsItem* updatedItem = tokenLayer->getEffectItem(selectedEffect);
                    applyEffectRotation(selectedEffect, updatedItem ? updatedItem : effectItem);
                    emit effectChanged(updatedItem ? updatedItem : effectItem);
                }
                else
                {
                    applyEffectRotation(selectedEffect, effectItem);
                    emit effectChanged(effectItem);
                }
            }
        }

        emit effectsEdited(editedEffects);
    }
    settings->deleteLater();
}

// Rotation changes alone don't recreate the effect item, so the new angle must be pushed to it directly
void BattleDialogGraphicsScene::applyEffectRotation(BattleDialogModelEffect* effect, QGraphicsItem* item)
{
    if((!effect) || (!item))
        return;

    if(effect->hasEffectTransform())
        effect->updateTransform(item);
    else
        item->setRotation(effect->getRotation());
}

void BattleDialogGraphicsScene::rollItem()
{
    qDebug() << "[Battle Dialog Scene] Roll Item triggered for " << _contextMenuItem;
    if(_contextMenuItem)
        emit applyEffect(_contextMenuItem);
}

void BattleDialogGraphicsScene::deleteItem()
{
    if(!_model)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: unable to delete item, no model exists!";
        return;
    }

    // Build the candidate item list. A right-click on an item that is NOT part of the
    // current selection acts on just that item (standard Qt convention); otherwise
    // operate on all currently selected items. Falls back to the context-menu item if
    // there is no selection at all (e.g. menu invocation on a non-selectable container).
    QList<QGraphicsItem*> candidates;
    const QList<QGraphicsItem*> selected = selectedItems();
    if((_contextMenuItem) && (!selected.contains(_contextMenuItem)))
    {
        candidates.append(_contextMenuItem);
    }
    else if(!selected.isEmpty())
    {
        candidates = selected;
    }
    else if(_contextMenuItem)
    {
        candidates.append(_contextMenuItem);
    }

    // Resolve each candidate to its effect, descending into the area child item when
    // present (matches the legacy single-delete behaviour). Skip non-effect items so a
    // mixed selection cannot accidentally remove combatants. De-duplicate so a parent
    // and its area child are not deleted twice.
    QList<BattleDialogModelEffect*> effectsToDelete;
    QList<QGraphicsItem*> resolvedItems;
    foreach(QGraphicsItem* candidate, candidates)
    {
        if(!candidate)
            continue;

        QGraphicsItem* resolved = candidate;
        const QList<QGraphicsItem*> childItems = resolved->childItems();
        for(QGraphicsItem* childItem : childItems)
        {
            if(childItem->data(BATTLE_DIALOG_MODEL_EFFECT_ROLE).toInt() == BattleDialogModelEffect::BattleDialogModelEffectRole_Area)
                resolved = childItem;
        }

        BattleDialogModelEffect* effect = BattleDialogModelEffect::getEffectFromItem(resolved);
        if((effect) && (!effectsToDelete.contains(effect)))
        {
            effectsToDelete.append(effect);
            resolvedItems.append(resolved);
            if(resolved != candidate)
                resolvedItems.append(candidate);
        }
    }

    if(effectsToDelete.isEmpty())
    {
        qDebug() << "[Battle Dialog Scene] ERROR: attempted to delete effect, no effect items found in selection!";
        return;
    }

    const QString prompt = (effectsToDelete.size() == 1)
        ? QString("Are you sure you wish to delete this effect?")
        : QString("Are you sure you wish to delete these %1 effects?").arg(effectsToDelete.size());
    const QString title = (effectsToDelete.size() == 1) ? QString("Confirm Delete Effect") : QString("Confirm Delete Effects");
    QMessageBox::StandardButton result = DMHMessageBox::question(nullptr, title, prompt, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if(result != QMessageBox::Yes)
        return;

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
    qDebug() << "[Battle Dialog Scene] confirmed deleting " << effectsToDelete.size() << " effect(s)";
#endif

    if((_mouseDownItem) && (resolvedItems.contains(_mouseDownItem)))
    {
        _mouseDown = false;
        _mouseDownItem = nullptr;
    }

    // The frame removes them as one undo step
    emit effectsRemoveRequested(effectsToDelete);

    _contextMenuItem = nullptr;
}

void BattleDialogGraphicsScene::linkItem()
{
    if(!_contextMenuItem)
        return;

    BattleDialogModelObject* object = getFinalObjectFromItem(_contextMenuItem);
    if(object)
        emit itemLink(object);

    _contextMenuItem = nullptr;
}

void BattleDialogGraphicsScene::unlinkItem()
{
    if(!_contextMenuItem)
        return;

    BattleDialogModelObject* object = getFinalObjectFromItem(_contextMenuItem);
    if(object)
        emit itemUnlink(object);

    _contextMenuItem = nullptr;
}

void BattleDialogGraphicsScene::activateCombatant()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantActivate(combatant);
}

void BattleDialogGraphicsScene::removeCombatant()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantRemove(combatant);
}

void BattleDialogGraphicsScene::changeCombatantLayer()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit itemChangeLayer(combatant);
}

void BattleDialogGraphicsScene::damageCombatant()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantDamage(combatant);
}

void BattleDialogGraphicsScene::healCombatant()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantHeal(combatant);
}

void BattleDialogGraphicsScene::editCombatantConditions()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantEditConditions(combatant);
}

void BattleDialogGraphicsScene::hideSelectedCombatants()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantHideSelected(combatant);
}

void BattleDialogGraphicsScene::unhideSelectedCombatants()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantUnhideSelected(combatant);
}

void BattleDialogGraphicsScene::knowSelectedCombatants()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantKnowSelected(combatant);
}

void BattleDialogGraphicsScene::unknowSelectedCombatants()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantUnknowSelected(combatant);
}

void BattleDialogGraphicsScene::groupSelectedCombatants()
{
    emit combatantGroupSelected();
}

void BattleDialogGraphicsScene::ungroupSelectedCombatants()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantUngroupSelected(combatant);
}

void BattleDialogGraphicsScene::removeFromGroupCombatant()
{
    UnselectedPixmap* pixmap = dynamic_cast<UnselectedPixmap*>(_contextMenuItem);
    if(!pixmap)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(pixmap->getObject());
    if(combatant)
        emit combatantRemoveFromGroup(combatant);
}

void BattleDialogGraphicsScene::changeMonsterToken(BattleDialogModelMonsterClass* monster, int iconIndex)
{
    if(monster)
        emit monsterChangeToken(monster, iconIndex);
}

void BattleDialogGraphicsScene::changeMonsterTokenCustom(BattleDialogModelMonsterClass* monster)
{
    if(monster)
        emit monsterChangeTokenCustom(monster);
}

void BattleDialogGraphicsScene::changeCharacterToken(BattleDialogModelCharacter* character, int iconIndex)
{
    if(character)
        emit characterChangeToken(character, iconIndex);
}

void BattleDialogGraphicsScene::changeCharacterTokenCustom(BattleDialogModelCharacter* character)
{
    if(character)
        emit characterChangeTokenCustom(character);
}

void BattleDialogGraphicsScene::changeEffectLayer()
{
    BattleDialogModelEffect* effect = dynamic_cast<BattleDialogModelEffect*>(getFinalObjectFromItem(_contextMenuItem));
    if(effect)
        emit itemChangeLayer(effect);
}

void BattleDialogGraphicsScene::handleSelectionChanged()
{
    _selectionCount = selectedItems().count();
}

void BattleDialogGraphicsScene::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(!mouseEvent)
        return;

    BattleDialogGraphicsSceneMouseHandlerBase* mouseHandler = getMouseHandler(mouseEvent);
    if(mouseHandler)
    {
        if(!mouseHandler->mouseDoubleClickEvent(mouseEvent))
            return;
    }

#ifdef BATTLE_DIALOG_GRAPHICS_SCENE_LOG_MOUSEEVENTS
    qDebug() << "[Battle Dialog Scene] mouse double click default handling triggered " << mouseEvent;
#endif
    // If the function reaches this point, default handling is expected
    QGraphicsScene::mousePressEvent(mouseEvent);
}

void BattleDialogGraphicsScene::mouseMoveEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(!_model)
    {
        qDebug() << "[Battle Dialog Scene] ERROR: unable to handle mouse move event, no model exists.";
        return;
    }

    if(!mouseEvent)
        return;

    BattleDialogGraphicsSceneMouseHandlerBase* mouseHandler = getMouseHandler(mouseEvent);
    if(mouseHandler)
    {
        if(!mouseHandler->mouseMoveEvent(mouseEvent))
            return;
    }

    // If the function reaches this point, default handling (ie drag and move) is expected
    QGraphicsScene::mouseMoveEvent(mouseEvent);
}

void BattleDialogGraphicsScene::mousePressEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(!mouseEvent)
        return;

    emit mouseGestureStarted();

    BattleDialogGraphicsSceneMouseHandlerBase* mouseHandler = getMouseHandler(mouseEvent);
    if(mouseHandler)
    {
        if((mouseHandler == &_distanceMouseHandler) || (mouseHandler == &_freeDistanceMouseHandler))
        {
            _distanceMouseHandler.cleanup();
            _freeDistanceMouseHandler.cleanup();
        }

        if(!mouseHandler->mousePressEvent(mouseEvent))
            return;
    }

    // If the function reaches this point, default handling is expected
    QGraphicsScene::mousePressEvent(mouseEvent);
}

void BattleDialogGraphicsScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *mouseEvent)
{
    if(!mouseEvent)
        return;

    // Before the release is handled: a right-click menu opened by the release may change things on its own
    emit mouseGestureFinished();

    BattleDialogGraphicsSceneMouseHandlerBase* mouseHandler = getMouseHandler(mouseEvent);
    if(mouseHandler)
    {
        if(!mouseHandler->mouseReleaseEvent(mouseEvent))
            return;
    }

    // If the function reaches this point, default handling is expected
    QGraphicsScene::mouseReleaseEvent(mouseEvent);
}

void BattleDialogGraphicsScene::wheelEvent(QGraphicsSceneWheelEvent *wheelEvent)
{
    if((wheelEvent) &&
       ((wheelEvent->orientation() & Qt::Vertical) == Qt::Vertical) &&
       ((wheelEvent->modifiers() & Qt::ControlModifier) == Qt::ControlModifier))
    {
        wheelEvent->accept();
        emit mapZoom(wheelEvent->delta());
    }
}

void BattleDialogGraphicsScene::keyPressEvent(QKeyEvent *keyEvent)
{
    if((!_spaceDown) && (keyEvent) && (!keyEvent->isAutoRepeat()) && (keyEvent->key() == Qt::Key_Space))
    {
        _spaceDown = true;
        emit mapMoveToggled();
    }

    if((keyEvent) && (!keyEvent->isAutoRepeat()) &&
       ((keyEvent->key() == Qt::Key_Delete) || (keyEvent->key() == Qt::Key_Backspace)))
    {
        // Only swallow the event if at least one selected item is an effect; this keeps
        // combatants and other non-effect items unaffected by the Delete shortcut.
        bool hasEffectSelected = false;
        const QList<QGraphicsItem*> selected = selectedItems();
        foreach(QGraphicsItem* item, selected)
        {
            if((item) && (!BattleDialogModelEffect::getEffectIdFromItem(item).isNull()))
            {
                hasEffectSelected = true;
                break;
            }
        }

        if(hasEffectSelected)
        {
            _contextMenuItem = nullptr;
            keyEvent->accept();
            deleteItem();
            return;
        }
    }

    QGraphicsScene::keyPressEvent(keyEvent);
}

void BattleDialogGraphicsScene::keyReleaseEvent(QKeyEvent *keyEvent)
{
    if((_spaceDown) && (keyEvent) && (!keyEvent->isAutoRepeat()) && (keyEvent->key() == Qt::Key_Space))
    {
        _spaceDown = false;
        emit mapMoveToggled();
    }

    QGraphicsScene::keyReleaseEvent(keyEvent);
}

void BattleDialogGraphicsScene::dragEnterEvent(QGraphicsSceneDragDropEvent *event)
{
    if(!event)
        return;

    if(isMimeDataImage(event->mimeData()))
    {
        event->acceptProposedAction();
        return;
    }

    QGraphicsScene::dragEnterEvent(event);
}

void BattleDialogGraphicsScene::dragMoveEvent(QGraphicsSceneDragDropEvent *event)
{
    if(!event)
        return;

    event->acceptProposedAction();
}

void BattleDialogGraphicsScene::dropEvent(QGraphicsSceneDragDropEvent *event)
{
    if(!event)
        return;

    if(isMimeDataImage(event->mimeData()))
    {
        QMessageBox msgBox;
        msgBox.setText("Do you want to add the image as a layer, token, or monster?");
        msgBox.setIcon(QMessageBox::Question);
        QPushButton* layerButton = msgBox.addButton("Layer", QMessageBox::ActionRole);
        QPushButton* tokenButton = msgBox.addButton("Token", QMessageBox::ActionRole);
        QPushButton* monsterButton = msgBox.addButton("Monster", QMessageBox::ActionRole);
        msgBox.addButton("Cancel", QMessageBox::RejectRole);
        msgBox.exec();

        if(msgBox.clickedButton() == layerButton)
        {
            event->acceptProposedAction();
            emit addLayerImageFile(getMimeDataImageFile(event->mimeData()));
        }
        else if(msgBox.clickedButton() == tokenButton)
        {
            event->acceptProposedAction();
            emit addEffectObjectFile(getMimeDataImageFile(event->mimeData()));
        }
        else if(msgBox.clickedButton() == monsterButton)
        {
            event->acceptProposedAction();
            emit addMonsterImageFile(getMimeDataImageFile(event->mimeData()), event->scenePos());
        }
        else
        {
            event->ignore();
        }

        return;
    }

    QGraphicsScene::dropEvent(event);
}

bool BattleDialogGraphicsScene::isMimeDataImage(const QMimeData* mimeData) const
{
    if(!mimeData)
        return false;

    if(mimeData->hasUrls())
    {
        foreach(QUrl url, mimeData->urls())
        {
            if(url.isLocalFile())
            {
                QString filePath = url.toLocalFile();
                QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filePath);
                if((mimeType.isValid()) &&
                    (mimeType.name().startsWith("image/")))
                    return true;
            }
        }
    }

    return false;
}

QString BattleDialogGraphicsScene::getMimeDataImageFile(const QMimeData* mimeData) const
{
    if(!mimeData)
        return QString();

    if(mimeData->hasUrls())
    {
        foreach(QUrl url, mimeData->urls())
        {
            if(url.isLocalFile())
            {
                QString filePath = url.toLocalFile();
                QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filePath);
                if((mimeType.isValid()) && (mimeType.name().startsWith("image/")))
                    return filePath;
            }
        }
    }

    return QString();
}

/*
BattleDialogModelEffect* BattleDialogGraphicsScene::createEffect(int type, int size, int width, const QColor& color, const QString& filename)
{
    BattleDialogModelEffect* result = nullptr;
    qreal scaledHalfSize;
    QPointF effectPosition = _commandPosition != DMHelper::INVALID_POINT ? _commandPosition : getViewportCenter();

    switch(type)
    {
        case BattleDialogModelEffect::BattleDialogModelEffect_Radius:
            result = BattleDialogModelEffectFactory::createEffectRadius(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Cone:
            result = BattleDialogModelEffectFactory::createEffectCone(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Cube:
            scaledHalfSize = static_cast<qreal>(size) * _model->getGridScale() / (5.0 * 2.0);
            effectPosition -= QPointF(scaledHalfSize, scaledHalfSize);
            result = BattleDialogModelEffectFactory::createEffectCube(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Line:
            result = BattleDialogModelEffectFactory::createEffectLine(effectPosition, size, width, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Object:
            result = BattleDialogModelEffectFactory::createEffectObject(effectPosition, QSize(width, size), color, filename);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_ObjectVideo:
            result = BattleDialogModelEffectFactory::createEffectObjectVideo(effectPosition, QSize(width, size), color, filename);
            break;
        default:
            break;
    }

    return result;
}
*/

BattleDialogGraphicsSceneMouseHandlerBase* BattleDialogGraphicsScene::getMouseHandler(QGraphicsSceneMouseEvent *mouseEvent)
{
    BattleDialogGraphicsSceneMouseHandlerBase* result = nullptr;

    if((mouseEvent) && (((mouseEvent->buttons() & Qt::MiddleButton) == Qt::MiddleButton) || (_spaceDown)))
    {
        result = &_mapsMouseHandler;
    }
    else
    {
        switch(_inputMode)
        {
            case DMHelper::BattleFrameState_FoWEdit:
            case DMHelper::BattleFrameState_Draw:
                result = &_rawMouseHandler;
                break;
            case DMHelper::BattleFrameState_Pointer:
                result = &_pointerMouseHandler;
                break;
            case DMHelper::BattleFrameState_Distance:
                result = &_distanceMouseHandler;
                break;
            case DMHelper::BattleFrameState_FreeDistance:
                result = &_freeDistanceMouseHandler;
                break;
            case DMHelper::BattleFrameState_CameraEdit:
                result = &_cameraMouseHandler;
                break;
            case DMHelper::BattleFrameState_CombatantEdit:
                result = &_combatantMouseHandler;
                break;
            case DMHelper::BattleFrameState_ZoomSelect:
            case DMHelper::BattleFrameState_CameraSelect:
            case DMHelper::BattleFrameState_FoWSelect:
                result = &_combatantMouseHandler;
                break;
            default:
                result = nullptr;
                break;
        }

        if((result == &_combatantMouseHandler) &&
           (mouseEvent) &&
           ((mouseEvent->modifiers() & Qt::ControlModifier) == Qt::ControlModifier) &&
           (mouseEvent->buttons() != Qt::NoButton) &&
           (_selectionCount == 0))
        {
            // Ctrl-drag on empty space pans the map, but ctrl-click on a map marker opens its linked entry
            QGraphicsItem* item = findTopObject(mouseEvent->scenePos());
            if(((!item) || ((item->flags() & QGraphicsItem::ItemIsSelectable) != QGraphicsItem::ItemIsSelectable)) &&
               (!findMarkerItem(mouseEvent->scenePos())))
                result = &_mapsMouseHandler;
        }
    }

    return result;
}

