#include "stagingpanelframe.h"
#include "ui_stagingpanelframe.h"
#include "dmhstyle.h"
#include "layermenubutton.h"
#include <QEasingCurve>
#include <QIcon>
#include <QColor>
#include <QRegion>
#include <QMouseEvent>
#include <QPainter>
#include <QVariantAnimation>

static constexpr int STAGING_ANIMATION_MS = 150;
static constexpr qreal STAGING_HIDDEN_FRACTION = 0.0;
static constexpr qreal STAGING_MAX_FRACTION = 0.95;          // of the central pane width
static constexpr qreal STAGING_MIN_CONTENT_FRACTION = 0.30;  // content never narrower than this share of the central pane
static constexpr qreal STAGING_MIN_OPEN_FRACTION = 0.05;     // a drag ending narrower than this does not change the open width
static constexpr qreal STAGING_DEFAULT_OPEN_FRACTION = 0.5;
static constexpr int STAGING_BORDER_WIDTH = 2;
static constexpr int STAGING_GRIP_CORNER_RADIUS = 5;

// A rectangle with its two corners on one side rounded, as a region, built row by row so the corners are mirror
// images: a pixel is in when its centre is inside the corner circle
static QRegion roundedRegion(const QRect& rect, int radius, Qt::Edge roundedSide)
{
    radius = qMin(radius, qMin(rect.width(), rect.height()) / 2);
    QRegion region;
    for(int row = 0; row < rect.height(); ++row)
    {
        int inset = 0;
        const int cornerRow = (row < radius) ? row : ((row >= rect.height() - radius) ? (rect.height() - 1 - row) : -1);
        if(cornerRow >= 0)
        {
            const qreal dy = static_cast<qreal>(radius) - (static_cast<qreal>(cornerRow) + 0.5);
            while((inset < radius) &&
                  (((static_cast<qreal>(radius) - (static_cast<qreal>(inset) + 0.5)) * (static_cast<qreal>(radius) - (static_cast<qreal>(inset) + 0.5))) + (dy * dy) >
                   static_cast<qreal>(radius * radius)))
            {
                ++inset;
            }
        }
        const int left = (roundedSide == Qt::LeftEdge) ? inset : 0;
        region += QRect(rect.left() + left, rect.top() + row, rect.width() - inset, 1);
    }
    return region;
}
static const char* const STAGING_MINIMIZE_RIGHT_ICON = ":/img/data/right_arrow.png";
static const char* const STAGING_MINIMIZE_LEFT_ICON = ":/img/data/left_arrow.png";

StagingPanelFrame::StagingPanelFrame(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::StagingPanelFrame),
    _stack(nullptr),
    _animation(nullptr),
    _centralRect(),
    _side(Qt::RightEdge),
    _openFraction(STAGING_DEFAULT_OPEN_FRACTION),
    _widthFraction(STAGING_HIDDEN_FRACTION),
    _handleWidth(0),
    _gripRect(),
    _animationEnabled(true),
    _dragging(false),
    _activeHighlight(false)
{
    ui->setupUi(this);
    _stack = ui->stack;

    // The handle's width is designed in the .ui file
    _handleWidth = ui->frameHandle->width();
    ui->frameHandle->installEventFilter(this);

    // The grip tab's size is designed in the .ui file too; it is the same drag handle
    _gripRect = ui->frameGrip->geometry();
    ui->frameGrip->installEventFilter(this);
    // The designed width includes the handle; only the part beyond the handle is shown, next to it (see placeGrip)
    ui->frameGrip->stackUnder(ui->frameHandle);
    // The grip follows the header buttons when the header is laid out
    ui->btnPublish->installEventFilter(this);

    updateMinimizeIcon();
    updateHeaderDirection();

    _animation = new QVariantAnimation(this);
    _animation->setDuration(STAGING_ANIMATION_MS);
    _animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) { setWidthFraction(value.toReal()); });

    connect(ui->btnSwapSide, &QAbstractButton::clicked, this, &StagingPanelFrame::swapSide);
    connect(ui->btnMinimize, &QAbstractButton::clicked, this, [this]() {
        minimizePanel();
        emit minimized();
    });
    connect(ui->btnPublish, &QAbstractButton::clicked, this, &StagingPanelFrame::publishClicked);
    connect(ui->btnInitiative, &QAbstractButton::clicked, this, &StagingPanelFrame::initiativeClicked);
    connect(ui->btnLayers, &LayerMenuButton::layersAvailableChanged, ui->btnLayers, &QWidget::setVisible);
}

StagingPanelFrame::~StagingPanelFrame()
{
    delete ui;
}

CampaignObjectFrameStack* StagingPanelFrame::getStack() const
{
    return _stack;
}

CampaignObjectFrameStack* StagingPanelFrame::replaceStack(CampaignObjectFrameStack* stack)
{
    CampaignObjectFrameStack* oldStack = _stack;
    if((!stack) || (stack == oldStack))
        return oldStack;

    QLayoutItem* oldItem = ui->layoutContent->replaceWidget(oldStack, stack);
    delete oldItem; // only the layout item; the old stack is handed back to the caller
    stack->show();
    _stack = stack;
    return oldStack;
}

void StagingPanelFrame::setCentralRect(const QRect& centralRect)
{
    if(_centralRect == centralRect)
        return;

    _centralRect = centralRect;
    updatePlacement();
}

int StagingPanelFrame::getSide() const
{
    return _side;
}

void StagingPanelFrame::setSide(int side)
{
    const int newSide = (side == Qt::LeftEdge) ? Qt::LeftEdge : Qt::RightEdge;
    if(_side == newSide)
        return;

    _side = newSide;
    updateMinimizeIcon();
    updateHeaderDirection();
    updatePlacement();
}

qreal StagingPanelFrame::getOpenFraction() const
{
    return _openFraction;
}

void StagingPanelFrame::setOpenFraction(qreal fraction)
{
    if(fraction < STAGING_MIN_OPEN_FRACTION)
        fraction = STAGING_DEFAULT_OPEN_FRACTION;

    _openFraction = qMin(fraction, STAGING_MAX_FRACTION);
}

bool StagingPanelFrame::isMinimized() const
{
    return _widthFraction <= STAGING_HIDDEN_FRACTION;
}

void StagingPanelFrame::setTitle(const QString& title)
{
    ui->lblTitle->setText(title);
}

void StagingPanelFrame::setPublishEnabled(bool enabled)
{
    ui->btnPublish->setEnabled(enabled);
}

void StagingPanelFrame::setInitiativeButtonVisible(bool visible)
{
    ui->btnInitiative->setVisible(visible);
}

LayerMenuButton* StagingPanelFrame::getLayerButton() const
{
    return ui->btnLayers;
}

void StagingPanelFrame::setActiveHighlight(bool active)
{
    if(_activeHighlight == active)
        return;

    _activeHighlight = active;
    update();
}

void StagingPanelFrame::openPanel()
{
    animateTo(_openFraction);
}

void StagingPanelFrame::minimizePanel()
{
    animateTo(STAGING_HIDDEN_FRACTION);
}

void StagingPanelFrame::swapSide()
{
    setSide((_side == Qt::LeftEdge) ? Qt::RightEdge : Qt::LeftEdge);
    emit layoutChanged();
}

void StagingPanelFrame::setAnimationEnabled(bool enabled)
{
    _animationEnabled = enabled;
}

bool StagingPanelFrame::eventFilter(QObject* watched, QEvent* event)
{
    if((watched == ui->frameGrip) && (event) && (event->type() == QEvent::Paint))
    {
        paintGrip();
        return true;
    }

    if((watched == ui->btnPublish) && (event) && ((event->type() == QEvent::Move) || (event->type() == QEvent::Resize)))
    {
        placeGrip();
        update();
        return QFrame::eventFilter(watched, event);
    }

    if(((watched == ui->frameHandle) || (watched == ui->frameGrip)) && (event) && (parentWidget()))
    {
        if(event->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if(mouseEvent->button() == Qt::LeftButton)
            {
                _animation->stop();
                _dragging = true;
                return true;
            }
        }
        else if((event->type() == QEvent::MouseMove) && (_dragging) && (_centralRect.width() > 0))
        {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            const QPoint position = parentWidget()->mapFromGlobal(mouseEvent->globalPosition().toPoint());
            const int width = (_side == Qt::RightEdge) ? (_centralRect.left() + _centralRect.width() - position.x()) : (position.x() - _centralRect.left());
            const qreal fraction = static_cast<qreal>(width) / static_cast<qreal>(_centralRect.width());
            setWidthFraction(qBound(STAGING_HIDDEN_FRACTION, fraction, STAGING_MAX_FRACTION));
            return true;
        }
        else if((event->type() == QEvent::MouseButtonRelease) && (_dragging))
        {
            _dragging = false;
            if(_widthFraction >= STAGING_MIN_OPEN_FRACTION)
            {
                _openFraction = _widthFraction;
                emit layoutChanged();
            }
            else
            {
                emit minimized();
            }
            return true;
        }
    }

    return QFrame::eventFilter(watched, event);
}

void StagingPanelFrame::paintEvent(QPaintEvent* event)
{
    QFrame::paintEvent(event);

    // The border shows whether the ribbon controls this pane or the central pane
    QPainter painter(this);
    // The pane the DM works in is outlined in flame orange
    QPen borderPen(_activeHighlight ? DMHStyle::flameOrange() : palette().color(QPalette::Mid));
    borderPen.setWidth(STAGING_BORDER_WIDTH);
    borderPen.setJoinStyle(Qt::MiterJoin);
    painter.setPen(borderPen);
    painter.setBrush(Qt::NoBrush);
    const int halfBorder = STAGING_BORDER_WIDTH / 2;
    painter.drawRect(borderRect().adjusted(halfBorder, halfBorder, -halfBorder, -halfBorder));
}

void StagingPanelFrame::paintGrip()
{
    // Painted in place of the grip frame's own painting, so no inherited stylesheet background covers it
    QPainter painter(ui->frameGrip);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen gripPen(palette().color(QPalette::WindowText)); // text colour: dark in light mode, light in dark mode
    gripPen.setWidth(1);
    painter.setPen(gripPen);
    painter.setBrush(palette().button());
    // The rounded rectangle runs past the edge that touches the handle, so that side is open and its corners are cut off
    const qreal halfPen = 0.5;
    const qreal openExtension = STAGING_GRIP_CORNER_RADIUS + 1;
    QRectF tabRect = QRectF(ui->frameGrip->rect()).adjusted(halfPen, halfPen, -halfPen, -halfPen);
    if(outerSide() == Qt::LeftEdge)
        tabRect.setRight(tabRect.right() + openExtension);
    else
        tabRect.setLeft(tabRect.left() - openExtension);
    painter.drawRoundedRect(tabRect, STAGING_GRIP_CORNER_RADIUS, STAGING_GRIP_CORNER_RADIUS);
}

void StagingPanelFrame::animateTo(qreal fraction)
{
    _animation->stop();

    if((!_animationEnabled) || (!isVisible()) || (qFuzzyCompare(1.0 + fraction, 1.0 + _widthFraction)))
    {
        setWidthFraction(fraction);
        return;
    }

    _animation->setStartValue(_widthFraction);
    _animation->setEndValue(fraction);
    _animation->start();
}

void StagingPanelFrame::setWidthFraction(qreal fraction)
{
    _widthFraction = qBound(STAGING_HIDDEN_FRACTION, fraction, STAGING_MAX_FRACTION);
    updatePlacement();
}

void StagingPanelFrame::updatePlacement()
{
    if(_centralRect.width() <= 0)
        return;

    const int centralWidth = _centralRect.width();

    // The panel is never narrower than its handle, so it can always be dragged open again
    const int panelWidth = qBound(_handleWidth,
                                  qRound(_widthFraction * static_cast<qreal>(centralWidth)),
                                  centralWidth);
    // The widget is wider than the panel by the grip's overhang on the inner side, so the grip tab can stick out over
    // the central pane; a mask keeps the rest of that strip see-through and click-through
    const int overhang = gripOverhang();
    const int panelX = (_side == Qt::RightEdge) ? (_centralRect.left() + centralWidth - panelWidth - overhang) : _centralRect.left();
    setGeometry(panelX, _centralRect.top(), panelWidth + overhang, _centralRect.height());

    // The content keeps at least its minimum width against the inner edge (next to the handle) and is clipped at the
    // outer edge
    const int minimumContentWidth = qRound(STAGING_MIN_CONTENT_FRACTION * static_cast<qreal>(centralWidth));
    const int contentWidth = qMax(panelWidth - _handleWidth - (2 * STAGING_BORDER_WIDTH), minimumContentWidth);
    const int contentHeight = qMax(0, _centralRect.height() - (2 * STAGING_BORDER_WIDTH));
    if(_side == Qt::RightEdge)
    {
        ui->frameHandle->setGeometry(overhang, 0, _handleWidth, _centralRect.height());
        ui->frameContent->setGeometry(overhang + _handleWidth + STAGING_BORDER_WIDTH, STAGING_BORDER_WIDTH, contentWidth, contentHeight);
    }
    else
    {
        ui->frameHandle->setGeometry(panelWidth - _handleWidth, 0, _handleWidth, _centralRect.height());
        ui->frameContent->setGeometry(panelWidth - _handleWidth - STAGING_BORDER_WIDTH - contentWidth, STAGING_BORDER_WIDTH, contentWidth, contentHeight);
    }

    placeGrip();

    update();
}

void StagingPanelFrame::placeGrip()
{
    // The grip tab sits against the handle, level with the header buttons, and sticks out over the central pane
    const int overhang = gripOverhang();
    const int panelWidth = qMax(0, width() - overhang);
    const int headerCenter = ui->frameContent->y() + ui->btnPublish->geometry().center().y();
    const int gripTop = qMax(0, headerCenter - (_gripRect.height() / 2));
    // Only the part sticking out: it ends where the handle starts, so nothing of it sits under the handle
    const int gripX = (_side == Qt::RightEdge) ? 0 : panelWidth;
    const QRect gripRect(gripX, gripTop, overhang, _gripRect.height());
    ui->frameGrip->setGeometry(gripRect);

    // Outside the panel only the tab, rounded on its outer side, is drawn and takes clicks
    const QRect panelRect((_side == Qt::RightEdge) ? overhang : 0, 0, panelWidth, height());
    setMask(QRegion(panelRect).united(roundedRegion(gripRect, STAGING_GRIP_CORNER_RADIUS, outerSide())));
}

QRect StagingPanelFrame::borderRect() const
{
    // The area next to the handle
    const int overhang = gripOverhang();
    const int panelWidth = qMax(0, width() - overhang);
    if(_side == Qt::RightEdge)
        return QRect(overhang + _handleWidth, 0, qMax(0, panelWidth - _handleWidth), height());
    else
        return QRect(0, 0, qMax(0, panelWidth - _handleWidth), height());
}

Qt::Edge StagingPanelFrame::outerSide() const
{
    // The grip's side facing the central pane: away from the edge the panel is docked to
    return (_side == Qt::RightEdge) ? Qt::LeftEdge : Qt::RightEdge;
}

int StagingPanelFrame::gripOverhang() const
{
    return qMax(0, _gripRect.width() - _handleWidth);
}

void StagingPanelFrame::updateMinimizeIcon()
{
    // Minimising slides the panel towards its own edge
    ui->btnMinimize->setIcon(QIcon(QString(_side == Qt::LeftEdge ? STAGING_MINIMIZE_LEFT_ICON : STAGING_MINIMIZE_RIGHT_ICON)));
}

void StagingPanelFrame::updateHeaderDirection()
{
    // The header is designed for the left side, with Publish next to the central pane. On the right side it is
    // mirrored, so Publish is again the button nearest the central pane.
    ui->layoutHeader->setDirection(_side == Qt::LeftEdge ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft);
}
