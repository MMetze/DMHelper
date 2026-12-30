#include "ribbontabbattlemap.h"
#include "ui_ribbontabbattlemap.h"
#include "dmconstants.h"
#include "grid.h"
#include "gridconfig.h"
#include <QMenu>
#include <QActionGroup>

const int GRID_SIZE_PAUSE_TIMER = 750;

// Tooltips of the Fill/Clear button, which follows the draw/erase mode
static const char* const FILL_FOW_TOOLTIP = "Fill: Fill the Fog of War";
static const char* const CLEAR_FOW_TOOLTIP = "Clear: Clear the Fog of War";

RibbonTabBattleMap::RibbonTabBattleMap(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabBattleMap),
    _menu(new QMenu(this)),
    _brushGroup(new QActionGroup(this)),
    _brushSelectAction(nullptr),
    _timerId(0),
    _lastGridScale(1),
    _lastGridAngle(1)
{
    ui->setupUi(this);


    ui->btnGrid->setMenu(_menu);

    RibbonTabBattleMap_GridAction* gridAction = new RibbonTabBattleMap_GridAction(Grid::GridType_Square, QString(":/img/data/icon_grid.png"), QString("Square Grid"));
    _menu->addAction(gridAction);
    RibbonTabBattleMap_GridAction* gridIsoAction = new RibbonTabBattleMap_GridAction(Grid::GridType_Isosquare, QString(":/img/data/icon_gridiso.png"), QString("Isometric Grid"));
    _menu->addAction(gridIsoAction);
    RibbonTabBattleMap_GridAction* gridHexAction = new RibbonTabBattleMap_GridAction(Grid::GridType_Hex, QString(":/img/data/icon_gridhex.png"), QString("Hex Grid"));
    _menu->addAction(gridHexAction);
    RibbonTabBattleMap_GridAction* gridHexIsoAction = new RibbonTabBattleMap_GridAction(Grid::GridType_Isohex, QString(":/img/data/icon_gridhexiso.png"), QString("Isometric Hex Grid"));
    _menu->addAction(gridHexIsoAction);
    selectAction(gridAction);
    connect(_menu, &QMenu::triggered, this, &RibbonTabBattleMap::selectAction);

    connect(ui->btnGridResize, SIGNAL(clicked(bool)), this, SIGNAL(gridResizeClicked()));

    connect(ui->spinGridScale, SIGNAL(valueChanged(int)), this, SLOT(spinChanged(int)));
    connect(ui->spinGridAngle, SIGNAL(valueChanged(int)), this, SLOT(spinChanged(int)));
    connect(ui->btnGridCount, &QAbstractButton::clicked, this, &RibbonTabBattleMap::gridScaleSetClicked);
    connect(ui->sliderX, SIGNAL(valueChanged(int)), this, SIGNAL(gridXOffsetChanged(int)));
    connect(ui->sliderY, SIGNAL(valueChanged(int)), this, SIGNAL(gridYOffsetChanged(int)));

    ui->btnGridColor->setRotationVisible(false);
    ui->btnGridColor->setColor(Qt::black);
    connect(ui->btnGridColor, &ColorPushButton::colorChanged, this, &RibbonTabBattleMap::gridColorChanged);
    connect(ui->spinGridWidth, SIGNAL(valueChanged(int)), this, SIGNAL(gridWidthChanged(int)));
    connect(ui->btnSnapToGrid, SIGNAL(clicked(bool)), this, SIGNAL(snapToGridClicked(bool)));
    connect(ui->spinGridDistance, SIGNAL(valueChanged(int)), this, SIGNAL(gridDistanceChanged(int)));

    connect(ui->btnMapEdit, SIGNAL(clicked(bool)), this, SIGNAL(editFoWClicked(bool)));
    connect(ui->btnFoWErase, SIGNAL(clicked(bool)), this, SIGNAL(drawEraseClicked(bool)));
    connect(ui->btnSmooth, SIGNAL(clicked(bool)), this, SIGNAL(smoothClicked(bool)));
    connect(ui->spinSize, SIGNAL(valueChanged(int)), this, SIGNAL(brushSizeChanged(int)));
    connect(ui->btnFillFoW, SIGNAL(clicked(bool)), this, SIGNAL(fillFoWClicked()));

    // The brush menu: one exclusive choice of brush, shown on the button
    QMenu* brushMenu = new QMenu(this);
    QAction* circleAction = brushMenu->addAction(QIcon(":/img/data/circle.png"), tr("Circle Brush"));
    circleAction->setData(DMHelper::BrushType_Circle);
    QAction* squareAction = brushMenu->addAction(QIcon(":/img/data/square.png"), tr("Square Brush"));
    squareAction->setData(DMHelper::BrushType_Square);
    _brushSelectAction = brushMenu->addAction(QIcon(":/img/data/icon_select.png"), tr("Rectangle Select"));
    _brushSelectAction->setData(DMHelper::BrushType_Select);
    QAction* polygonAction = brushMenu->addAction(QIcon(":/img/data/icon_brushpolygon.png"), tr("Polygon"));
    polygonAction->setData(DMHelper::BrushType_Polygon);
    for(QAction* brushAction : brushMenu->actions())
    {
        brushAction->setCheckable(true);
        _brushGroup->addAction(brushAction);
    }
    _brushGroup->setExclusive(true);
    circleAction->setChecked(true);
    ui->btnBrush->setMenu(brushMenu);
    connect(_brushGroup, &QActionGroup::triggered, this, &RibbonTabBattleMap::selectBrushAction);

    // Set up the extra slot to configure the erase button
    connect(ui->btnFoWErase, SIGNAL(clicked(bool)), this, SLOT(setEraseMode()));

    setEraseMode();
}

RibbonTabBattleMap::~RibbonTabBattleMap()
{
    if(_timerId)
        killTimer(_timerId);

    delete ui;
}

void RibbonTabBattleMap::setGridConfig(const GridConfig& config)
{
    setGridType(config.getGridType());
    setGridScale(config.getGridScale());
    setGridAngle(config.getGridAngle());
    setGridXOffset(config.getGridOffsetX());
    setGridYOffset(config.getGridOffsetY());
    setGridWidth(config.getGridPen().width());
    setGridColor(config.getGridPen().color());
    setSnapToGrid(config.isSnapToGrid());
    setGridDistance(config.getDistancePerSquare());
}

void RibbonTabBattleMap::setGridType(int gridType)
{
    if((gridType < Grid::GridType_Square) || (gridType > Grid::GridType_Isohex))
        return;

    QList<QAction*> actionList = _menu->actions();
    foreach(QAction* action, actionList)
    {
        RibbonTabBattleMap_GridAction* gridAction = dynamic_cast<RibbonTabBattleMap_GridAction*>(action);
        if((gridAction) && (gridAction->getGridType() == gridType))
        {
            selectAction(gridAction);
            return;
        }
    }
}

void RibbonTabBattleMap::setGridScale(int scale)
{
    ui->spinGridScale->setValue(scale);
    _lastGridScale = scale;
}

void RibbonTabBattleMap::setGridAngle(int angle)
{
    ui->spinGridAngle->setValue(angle);
    _lastGridAngle = angle;
}

void RibbonTabBattleMap::setGridXOffset(int offset)
{
    ui->sliderX->setValue(offset);
}

void RibbonTabBattleMap::setGridYOffset(int offset)
{
    ui->sliderY->setValue(offset);
}

void RibbonTabBattleMap::setGridWidth(int gridWidth)
{
    ui->spinGridWidth->setValue(gridWidth);
}

void RibbonTabBattleMap::setGridColor(const QColor& gridColor)
{
    ui->btnGridColor->setColor(gridColor);
}

void RibbonTabBattleMap::setSnapToGrid(bool checked)
{
    ui->btnSnapToGrid->setChecked(checked);
}

void RibbonTabBattleMap::setGridDistance(int distancePerSquare)
{
    if(ui->spinGridDistance->value() == distancePerSquare)
        return;

    QSignalBlocker blocker(ui->spinGridDistance);
    ui->spinGridDistance->setValue(distancePerSquare);
}

void RibbonTabBattleMap::setEditFoW(bool checked)
{
    ui->btnMapEdit->setChecked(checked);
}

void RibbonTabBattleMap::setDrawErase(bool checked)
{
    ui->btnFoWErase->setChecked(checked);
    setEraseMode();
}

void RibbonTabBattleMap::setSmooth(bool checked)
{
    ui->btnSmooth->setChecked(checked);
}

void RibbonTabBattleMap::setBrushSize(int size)
{
    ui->spinSize->setValue(size);
}

void RibbonTabBattleMap::setSelectFoW(bool checked)
{
    // As with an exclusive button group, unchecking the selected brush leaves it selected
    if((checked) && (_brushSelectAction))
    {
        _brushSelectAction->setChecked(true);
        ui->btnBrush->setIcon(_brushSelectAction->icon());
    }
}

QList<QWidget*> RibbonTabBattleMap::getGridControls() const
{
    return {ui->btnGrid, ui->btnGridResize, ui->clusterGridSize, ui->clusterGridShift, ui->btnGridColor, ui->spinGridWidth, ui->clusterGridDistance, ui->btnSnapToGrid};
}

QList<QWidget*> RibbonTabBattleMap::getCompactGridFields() const
{
    return {ui->spinGridScale, ui->spinGridAngle};
}

QList<QWidget*> RibbonTabBattleMap::getFoWControls() const
{
    return {ui->btnMapEdit, ui->btnFoWErase, ui->btnSmooth, ui->btnBrush, ui->clusterBrushSize, ui->btnFillFoW};
}

void RibbonTabBattleMap::timerEvent(QTimerEvent *event)
{
    if((!event) && (event->timerId() != _timerId))
        return;

    killTimer(_timerId);

    if(ui->spinGridScale->value() != _lastGridScale)
    {
        _lastGridScale = ui->spinGridScale->value();
        emit gridScaleChanged(_lastGridScale);
    }

    if(ui->spinGridAngle->value() != _lastGridAngle)
    {
        _lastGridAngle = ui->spinGridAngle->value();
        emit gridAngleChanged(_lastGridAngle);
    }

    _timerId = 0;
}

void RibbonTabBattleMap::setEraseMode()
{
    if(ui->btnFoWErase->isChecked())
    {
        ui->btnFillFoW->setIcon(QIcon(QString(":/img/data/icon_square.png")));
        ui->btnFillFoW->setToolTip(tr(CLEAR_FOW_TOOLTIP));
    }
    else
    {
        ui->btnFillFoW->setIcon(QIcon(QString(":/img/data/square.png")));
        ui->btnFillFoW->setToolTip(tr(FILL_FOW_TOOLTIP));
    }
}

void RibbonTabBattleMap::spinChanged(int value)
{
    Q_UNUSED(value);

    // Need to buffer changes here for a second
    if(_timerId != 0)
        killTimer(_timerId);

    _timerId = startTimer(GRID_SIZE_PAUSE_TIMER);
}

void RibbonTabBattleMap::selectAction(QAction* action)
{
    if(!action)
        return;

    RibbonTabBattleMap_GridAction* gridAction = dynamic_cast<RibbonTabBattleMap_GridAction*>(action);
    if(!gridAction)
        return;

    setGridButtonIcon(action->icon());
    ui->spinGridAngle->setEnabled((gridAction->getGridType() == Grid::GridType_Isosquare) || (gridAction->getGridType() == Grid::GridType_Isohex));
    emit gridTypeChanged(gridAction->getGridType());
}

void RibbonTabBattleMap::setGridButtonIcon(const QIcon &icon)
{
    ui->btnGrid->setIcon(icon);
}

void RibbonTabBattleMap::selectBrushAction(QAction* action)
{
    if(!action)
        return;

    ui->btnBrush->setIcon(action->icon());

    const int brushMode = action->data().toInt();
    if(brushMode == DMHelper::BrushType_Circle)
        emit brushCircleClicked();
    else if(brushMode == DMHelper::BrushType_Square)
        emit brushSquareClicked();

    emit brushModeChanged(brushMode);
}
