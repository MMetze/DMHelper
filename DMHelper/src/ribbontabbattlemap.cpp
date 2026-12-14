#include "ribbontabbattlemap.h"
#include "ui_ribbontabbattlemap.h"
#include "dmconstants.h"
#include "grid.h"
#include "gridconfig.h"
#include <QMenu>

const int GRID_SIZE_PAUSE_TIMER = 750;

// Grid size/angle spin boxes and shift sliders: width relative to the ribbon height (numerator/denominator)
static constexpr int RIBBON_MAP_SLIDER_WIDTH_NUMERATOR = 3;
static constexpr int RIBBON_MAP_SLIDER_WIDTH_DENOMINATOR = 2;
// Grid colour button: size relative to the ribbon height (numerator/denominator)
static constexpr int RIBBON_MAP_COLOR_BUTTON_NUMERATOR = 3;
static constexpr int RIBBON_MAP_COLOR_BUTTON_DENOMINATOR = 4;
// Brush size spin box: width as a multiple of the width of its "Size" label
static constexpr int RIBBON_MAP_BRUSH_SPIN_WIDTH_FACTOR = 3;
// Tooltips of the Fill/Clear button, which follows the draw/erase mode
static const char* const FILL_FOW_TOOLTIP = "Fill: Fill the Fog of War";
static const char* const CLEAR_FOW_TOOLTIP = "Clear: Clear the Fog of War";

RibbonTabBattleMap::RibbonTabBattleMap(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabBattleMap),
    _menu(new QMenu(this)),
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

    connect(ui->btnMapEdit, SIGNAL(clicked(bool)), this, SIGNAL(editFoWClicked(bool)));
    connect(ui->btnFoWErase, SIGNAL(clicked(bool)), this, SIGNAL(drawEraseClicked(bool)));
    connect(ui->btnSmooth, SIGNAL(clicked(bool)), this, SIGNAL(smoothClicked(bool)));
    connect(ui->btnBrushCircle, SIGNAL(clicked(bool)), this, SIGNAL(brushCircleClicked()));
    connect(ui->btnBrushSquare, SIGNAL(clicked(bool)), this, SIGNAL(brushSquareClicked()));
    connect(ui->spinSize, SIGNAL(valueChanged(int)), this, SIGNAL(brushSizeChanged(int)));
    connect(ui->btnFillFoW, SIGNAL(clicked(bool)), this, SIGNAL(fillFoWClicked()));

    // Set up the brush mode button group
    ui->btnGrpBrush->setId(ui->btnBrushCircle, DMHelper::BrushType_Circle);
    ui->btnGrpBrush->setId(ui->btnBrushSquare, DMHelper::BrushType_Square);
    ui->btnGrpBrush->setId(ui->btnBrushSelect, DMHelper::BrushType_Select);
    ui->btnGrpBrush->setId(ui->btnBrushPolygon, DMHelper::BrushType_Polygon);
    connect(ui->btnGrpBrush, SIGNAL(idClicked(int)), this, SIGNAL(brushModeChanged(int)));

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

PublishButtonRibbon* RibbonTabBattleMap::getPublishRibbon()
{
    return ui->framePublish;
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
    ui->btnBrushSelect->setChecked(checked);
}

void RibbonTabBattleMap::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();


    setStandardButtonSize(*ui->btnGrid, frameHeight);
    setStandardButtonSize(*ui->btnGridResize, frameHeight);
    setStandardButtonSize(*ui->btnSnapToGrid, frameHeight);

    setStandardButtonSize(*ui->btnMapEdit, frameHeight);
    setStandardButtonSize(*ui->btnFoWErase, frameHeight);
    setStandardButtonSize(*ui->btnSmooth, frameHeight);

    setStandardButtonSize(*ui->btnFillFoW, frameHeight);

    setLineHeight(*ui->line_4, frameHeight);
    setLineHeight(*ui->line_5, frameHeight);

    // The clusters have two rows of half the ribbon height
    int rowHeight = frameHeight / 2;
    QFontMetrics metrics = ui->lblGridScale->fontMetrics();

    // Grid size cluster
    int labelWidth = qMax(metrics.horizontalAdvance(ui->lblGridScale->text()),
                          qMax(metrics.horizontalAdvance(ui->lblSliderX->text()),
                               metrics.horizontalAdvance(ui->lblSliderY->text())));
    int sliderWidth = frameHeight * RIBBON_MAP_SLIDER_WIDTH_NUMERATOR / RIBBON_MAP_SLIDER_WIDTH_DENOMINATOR;
    setWidgetSize(*ui->lblGridScale, labelWidth, rowHeight);
    setWidgetSize(*ui->spinGridScale, sliderWidth, rowHeight);
    setWidgetSize(*ui->btnGridCount, rowHeight, rowHeight);
    setWidgetSize(*ui->lblGridAngle, labelWidth, rowHeight);
    ui->spacerAngle->changeSize(rowHeight, rowHeight, QSizePolicy::Fixed, QSizePolicy::Fixed);
    setWidgetSize(*ui->spinGridAngle, sliderWidth, rowHeight);
    setWidgetSize(*ui->lblSliderX, labelWidth, rowHeight);
    setWidgetSize(*ui->sliderX, sliderWidth, rowHeight);
    setWidgetSize(*ui->lblSliderY, labelWidth, rowHeight);
    setWidgetSize(*ui->sliderY, sliderWidth, rowHeight);

    int colorButtonSize = frameHeight * RIBBON_MAP_COLOR_BUTTON_NUMERATOR / RIBBON_MAP_COLOR_BUTTON_DENOMINATOR;
    setWidgetSize(*ui->btnGridColor, colorButtonSize, colorButtonSize);
    setWidgetSize(*ui->spinGridWidth, frameHeight, rowHeight);

    // Brush cluster
    setButtonSize(*ui->btnBrushCircle, rowHeight, rowHeight);
    setButtonSize(*ui->btnBrushSquare, rowHeight, rowHeight);
    setButtonSize(*ui->btnBrushSelect, rowHeight, rowHeight);
    setButtonSize(*ui->btnBrushPolygon, rowHeight, rowHeight);
    int sizeWidth = metrics.horizontalAdvance(ui->lblSize->text());
    setWidgetSize(*ui->lblSize, sizeWidth, rowHeight);
    setWidgetSize(*ui->spinSize, sizeWidth * RIBBON_MAP_BRUSH_SPIN_WIDTH_FACTOR, rowHeight);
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
