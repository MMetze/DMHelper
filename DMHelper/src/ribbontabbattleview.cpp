#include "ribbontabbattleview.h"
#include "ui_ribbontabbattleview.h"
#include <QActionGroup>
#include <QMenu>
#include <QPainter>

// The pointer button shows the pointer image at this size
static constexpr int RIBBON_VIEW_POINTER_ICON_SIZE = 40;
// The text drawing tool has no image: its icon is a "T" drawn at this size, the letter filling this fraction of it
static constexpr int TEXT_TOOL_ICON_SIZE = 64;
static constexpr int TEXT_TOOL_LETTER_NUMERATOR = 4;
static constexpr int TEXT_TOOL_LETTER_DENOMINATOR = 5;

RibbonTabBattleView::RibbonTabBattleView(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabBattleView),
    _drawToolGroup(nullptr),
    _drawTextAction(nullptr),
    _drawLineType(Qt::SolidLine)
{
    ui->setupUi(this);

    connect(ui->btnZoomIn, SIGNAL(clicked()), this, SIGNAL(zoomInClicked()));
    connect(ui->btnZoomOut, SIGNAL(clicked()), this, SIGNAL(zoomOutClicked()));
    connect(ui->btnZoomFull, SIGNAL(clicked()), this, SIGNAL(zoomFullClicked()));
    connect(ui->btnZoomSelect, SIGNAL(clicked(bool)), this, SIGNAL(zoomSelectClicked(bool)));

    connect(ui->btnEditCamera, SIGNAL(clicked(bool)), this, SIGNAL(cameraEditClicked(bool)));
    connect(ui->btnCameraFullMap, SIGNAL(clicked()), this, SIGNAL(cameraZoomClicked()));
    connect(ui->btnCameraCouple, SIGNAL(clicked(bool)), this, SIGNAL(cameraCoupleClicked(bool)));
    connect(ui->btnCameraVisible, SIGNAL(clicked()), this, SIGNAL(cameraVisibleClicked()));
    connect(ui->btnCameraSelect, SIGNAL(clicked(bool)), this, SIGNAL(cameraSelectClicked(bool)));

    connect(ui->btnDistance, SIGNAL(clicked(bool)), this, SIGNAL(distanceClicked(bool)));
    connect(ui->btnFreeDistance, SIGNAL(clicked(bool)), this, SIGNAL(freeDistanceClicked(bool)));

    ui->btnLineColor->setRotationVisible(false);
    ui->btnLineColor->setColor(Qt::yellow);

    QMenu* lineTypeMenu = new QMenu(this);
    RibbonTabBattleView_LineTypeAction* solidAction = new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pensolid.png"), QString("Solid Line"), Qt::SolidLine);
    lineTypeMenu->addAction(solidAction);
    ui->btnLineType->setIcon(solidAction->icon());
    lineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendash.png"), QString("Dashed Line"), Qt::DashLine));
    lineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendot.png"), QString("Dotted Line"), Qt::DotLine));
    lineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendashdot.png"), QString("Dash Dot Line"), Qt::DashDotLine));
    lineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendashdotdot.png"), QString("Dash Dot Dot Line"), Qt::DashDotDotLine));
    ui->btnLineType->setMenu(lineTypeMenu);
    connect(lineTypeMenu, &QMenu::triggered, this, &RibbonTabBattleView::selectLineTypeAction);
    connect(ui->btnLineColor, &ColorPushButton::colorChanged, this, &RibbonTabBattleView::distanceLineColorChanged);
    connect(ui->spinLineWidth, SIGNAL(valueChanged(int)), this, SIGNAL(distanceLineWidthChanged(int)));

    connect(ui->btnPointer, SIGNAL(clicked(bool)), this, SIGNAL(pointerClicked(bool)));
    connect(ui->btnDraw, SIGNAL(clicked(bool)), this, SIGNAL(drawClicked(bool)));

    // The drawing tool menu: one tool at a time, the button shows the selected tool
    QMenu* drawToolMenu = new QMenu(this);
    _drawToolGroup = new QActionGroup(this);
    _drawToolGroup->setExclusive(true);
    const QList<QPair<QAction*, DMHelper::DrawToolType>> drawTools = {
        {drawToolMenu->addAction(QIcon(":/img/data/icon_freedistance.png"), tr("Path")), DMHelper::DrawToolType_Path},
        {drawToolMenu->addAction(QIcon(":/img/data/icon_distance.png"), tr("Straight Line")), DMHelper::DrawToolType_Line},
        {drawToolMenu->addAction(QIcon(":/img/data/icon_circle.png"), tr("Ellipse")), DMHelper::DrawToolType_Ellipse},
        {drawToolMenu->addAction(QIcon(":/img/data/icon_square.png"), tr("Rectangle")), DMHelper::DrawToolType_Rect},
        {drawToolMenu->addAction(createTextToolIcon(), tr("Text")), DMHelper::DrawToolType_Text},
        {drawToolMenu->addAction(QIcon(":/img/data/icon_erase.png"), tr("Eraser")), DMHelper::DrawToolType_Eraser}};
    for(const QPair<QAction*, DMHelper::DrawToolType>& drawTool : drawTools)
    {
        drawTool.first->setCheckable(true);
        drawTool.first->setData(static_cast<int>(drawTool.second));
        _drawToolGroup->addAction(drawTool.first);
        if(drawTool.second == DMHelper::DrawToolType_Text)
            _drawTextAction = drawTool.first;
    }
    drawTools.first().first->setChecked(true);
    ui->btnDrawTool->setMenu(drawToolMenu);
    connect(drawToolMenu, &QMenu::triggered, this, &RibbonTabBattleView::selectDrawToolAction);

    // The drawing settings
    ui->btnDrawColor->setRotationVisible(false);
    ui->btnDrawFillColor->setRotationVisible(false);
    ui->btnDrawFillColor->setColor(Qt::white);

    QMenu* drawLineTypeMenu = new QMenu(this);
    RibbonTabBattleView_LineTypeAction* drawSolidAction = new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pensolid.png"), QString("Solid Line"), Qt::SolidLine);
    drawLineTypeMenu->addAction(drawSolidAction);
    ui->btnDrawLineType->setIcon(drawSolidAction->icon());
    drawLineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendash.png"), QString("Dashed Line"), Qt::DashLine));
    drawLineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendot.png"), QString("Dotted Line"), Qt::DotLine));
    drawLineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendashdot.png"), QString("Dash Dot Line"), Qt::DashDotLine));
    drawLineTypeMenu->addAction(new RibbonTabBattleView_LineTypeAction(QIcon(":/img/data/icon_pendashdotdot.png"), QString("Dash Dot Dot Line"), Qt::DashDotDotLine));
    ui->btnDrawLineType->setMenu(drawLineTypeMenu);
    connect(drawLineTypeMenu, &QMenu::triggered, this, &RibbonTabBattleView::selectDrawLineTypeAction);

    connect(ui->btnDrawColor, &ColorPushButton::colorChanged, this, &RibbonTabBattleView::emitDrawSettings);
    connect(ui->spinDrawWidth, &QSpinBox::valueChanged, this, &RibbonTabBattleView::emitDrawSettings);
    connect(ui->chkDrawFill, &QCheckBox::toggled, this, &RibbonTabBattleView::emitDrawSettings);
    connect(ui->btnDrawFillColor, &ColorPushButton::colorChanged, this, &RibbonTabBattleView::emitDrawSettings);
    connect(ui->cmbDrawFont, &QFontComboBox::currentFontChanged, this, &RibbonTabBattleView::emitDrawSettings);
    connect(ui->spinDrawFontSize, &QSpinBox::valueChanged, this, &RibbonTabBattleView::emitDrawSettings);
}

RibbonTabBattleView::~RibbonTabBattleView()
{
    delete ui;
}

QList<QWidget*> RibbonTabBattleView::getViewControls() const
{
    return {ui->btnPointer, ui->btnZoomIn, ui->btnZoomOut, ui->btnZoomFull, ui->btnZoomSelect};
}

QList<QWidget*> RibbonTabBattleView::getCameraControls() const
{
    return {ui->btnEditCamera, ui->btnCameraFullMap, ui->btnCameraCouple, ui->btnCameraVisible, ui->btnCameraSelect};
}

QList<QWidget*> RibbonTabBattleView::getDrawControls() const
{
    return {ui->btnDraw, ui->btnDrawTool};
}

QList<QWidget*> RibbonTabBattleView::getDrawSettingsControls() const
{
    return {ui->btnDrawColor, ui->btnDrawLineType, ui->clusterDrawWidth, ui->clusterDrawFill, ui->clusterDrawFont};
}

QList<QWidget*> RibbonTabBattleView::getMeasureControls() const
{
    return {ui->btnDistance, ui->btnFreeDistance, ui->btnLineColor, ui->spinLineWidth, ui->btnLineType};
}

LayerDrawToolSettings RibbonTabBattleView::getDrawSettings() const
{
    QAction* toolAction = _drawToolGroup ? _drawToolGroup->checkedAction() : nullptr;
    const DMHelper::DrawToolType toolType = toolAction ? static_cast<DMHelper::DrawToolType>(toolAction->data().toInt()) : DMHelper::DrawToolType_Path;

    return LayerDrawToolSettings{toolType,
                                 ui->btnDrawColor->getColor(),
                                 ui->spinDrawWidth->value(),
                                 _drawLineType,
                                 ui->chkDrawFill->isChecked(),
                                 ui->btnDrawFillColor->getColor(),
                                 ui->cmbDrawFont->currentFont().family(),
                                 ui->spinDrawFontSize->value()};
}

void RibbonTabBattleView::setGridLocked(bool locked)
{
    ui->btnCameraFullMap->setDisabled(locked);
    ui->btnCameraCouple->setDisabled(locked);
    ui->btnCameraVisible->setDisabled(locked);
    ui->btnCameraSelect->setDisabled(locked);
}

void RibbonTabBattleView::setZoomSelect(bool checked)
{
    ui->btnZoomSelect->setChecked(checked);
}

void RibbonTabBattleView::setCameraSelect(bool checked)
{
    ui->btnCameraSelect->setChecked(checked);
}

void RibbonTabBattleView::setCameraEdit(bool checked)
{
    ui->btnEditCamera->setChecked(checked);
}

void RibbonTabBattleView::setDistanceOn(bool checked)
{
    ui->btnDistance->setChecked(checked);
}

void RibbonTabBattleView::setFreeDistanceOn(bool checked)
{
    ui->btnFreeDistance->setChecked(checked);
}

void RibbonTabBattleView::setDistanceLineType(int lineType)
{
    if(!ui->btnLineType->menu())
        return;

    int newLineType = lineType - 1;
    if((newLineType < 0) || (newLineType >= ui->btnLineType->menu()->actions().count()))
        newLineType = 0;

    selectLineTypeAction(ui->btnLineType->menu()->actions().at(newLineType));
}

void RibbonTabBattleView::setDistanceLineColor(const QColor& color)
{
    ui->btnLineColor->setColor(color);
}

void RibbonTabBattleView::setDistanceLineWidth(int lineWidth)
{
    ui->spinLineWidth->setValue(lineWidth);
}

void RibbonTabBattleView::setPointerOn(bool checked)
{
    ui->btnPointer->setChecked(checked);
}

void RibbonTabBattleView::setPointerFile(const QString& filename)
{
    QPixmap pointerImage;
    if((filename.isEmpty()) ||
       (!pointerImage.load(filename)))
    {
        pointerImage = QPixmap(":/img/data/arrow.png");
    }

    QPixmap scaledPointer = pointerImage.scaled(RIBBON_VIEW_POINTER_ICON_SIZE, RIBBON_VIEW_POINTER_ICON_SIZE, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    ui->btnPointer->setIcon(QIcon(scaledPointer));
}

void RibbonTabBattleView::setDrawOn(bool checked)
{
    ui->btnDraw->setChecked(checked);
}

void RibbonTabBattleView::selectLineTypeAction(QAction* action)
{
    if(!action)
        return;

    if(!action->icon().isNull())
        ui->btnLineType->setIcon(action->icon());

    RibbonTabBattleView_LineTypeAction* lineTypeAction = dynamic_cast<RibbonTabBattleView_LineTypeAction*>(action);
    if(!lineTypeAction)
        return;

    emit distanceLineTypeChanged(lineTypeAction->getLineType());
}

void RibbonTabBattleView::selectDrawToolAction(QAction* action)
{
    if((!action) || (!action->isChecked()))
        return;

    ui->btnDrawTool->setIcon(action->icon());
    emitDrawSettings();
}

void RibbonTabBattleView::selectDrawLineTypeAction(QAction* action)
{
    RibbonTabBattleView_LineTypeAction* lineTypeAction = dynamic_cast<RibbonTabBattleView_LineTypeAction*>(action);
    if(!lineTypeAction)
        return;

    _drawLineType = static_cast<Qt::PenStyle>(lineTypeAction->getLineType());
    ui->btnDrawLineType->setIcon(action->icon());
    emitDrawSettings();
}

void RibbonTabBattleView::emitDrawSettings()
{
    emit drawSettingsChanged(getDrawSettings());
}

void RibbonTabBattleView::changeEvent(QEvent* event)
{
    RibbonFrame::changeEvent(event);

    // The text tool's "T" is drawn in the text colour: redraw it for the new light or dark palette
    if((event) && (event->type() == QEvent::PaletteChange) && (_drawTextAction))
    {
        _drawTextAction->setIcon(createTextToolIcon());
        if(_drawTextAction->isChecked())
            ui->btnDrawTool->setIcon(_drawTextAction->icon());
    }
}

QIcon RibbonTabBattleView::createTextToolIcon() const
{
    QPixmap pixmap(TEXT_TOOL_ICON_SIZE, TEXT_TOOL_ICON_SIZE);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::TextAntialiasing);
    QFont letterFont = font();
    letterFont.setBold(true);
    letterFont.setPixelSize(TEXT_TOOL_ICON_SIZE * TEXT_TOOL_LETTER_NUMERATOR / TEXT_TOOL_LETTER_DENOMINATOR);
    painter.setFont(letterFont);
    painter.setPen(palette().color(QPalette::ButtonText));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, QStringLiteral("T"));
    painter.end();

    return QIcon(pixmap);
}

RibbonTabBattleView_LineTypeAction::RibbonTabBattleView_LineTypeAction(const QIcon &icon, const QString &text, int lineType, QObject *parent) :
    QAction(icon, text, parent),
    _lineType(lineType)
{
}

RibbonTabBattleView_LineTypeAction::~RibbonTabBattleView_LineTypeAction()
{
}

int RibbonTabBattleView_LineTypeAction::getLineType() const
{
    return _lineType;
}
