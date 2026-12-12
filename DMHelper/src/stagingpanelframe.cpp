#include "stagingpanelframe.h"
#include "ui_stagingpanelframe.h"
#include <QEasingCurve>
#include <QMouseEvent>
#include <QPainter>
#include <QVariantAnimation>

static constexpr int STAGING_ANIMATION_MS = 150;
static constexpr qreal STAGING_HIDDEN_FRACTION = 0.0;
static constexpr qreal STAGING_MAX_FRACTION = 0.95;          // of the central pane width
static constexpr qreal STAGING_MIN_CONTENT_FRACTION = 0.30;  // content never narrower than this share of the central pane
static constexpr qreal STAGING_MIN_OPEN_FRACTION = 0.05;     // a drag ending narrower than this does not change the open width
static constexpr qreal STAGING_DEFAULT_OPEN_FRACTION = 0.5;
static constexpr qreal STAGING_PEEK_FRACTION = 0.10;         // width after Publish
static constexpr int STAGING_BORDER_WIDTH = 2;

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
    _animationEnabled(true),
    _dragging(false),
    _activeHighlight(false)
{
    ui->setupUi(this);
    _stack = ui->stack;

    // The handle's width is designed in the .ui file
    _handleWidth = ui->frameHandle->width();
    ui->frameHandle->installEventFilter(this);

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

void StagingPanelFrame::peekPanel()
{
    animateTo(STAGING_PEEK_FRACTION);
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
    if((watched == ui->frameHandle) && (event) && (parentWidget()))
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
    QPen borderPen(palette().color(_activeHighlight ? QPalette::Highlight : QPalette::Mid));
    borderPen.setWidth(STAGING_BORDER_WIDTH);
    borderPen.setJoinStyle(Qt::MiterJoin);
    painter.setPen(borderPen);
    painter.setBrush(Qt::NoBrush);
    const int halfBorder = STAGING_BORDER_WIDTH / 2;
    painter.drawRect(borderRect().adjusted(halfBorder, halfBorder, -halfBorder, -halfBorder));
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
    const int panelX = (_side == Qt::RightEdge) ? (_centralRect.left() + centralWidth - panelWidth) : _centralRect.left();
    setGeometry(panelX, _centralRect.top(), panelWidth, _centralRect.height());

    // The content keeps at least its minimum width against the inner edge (next to the handle) and is clipped at the
    // outer edge
    const int minimumContentWidth = qRound(STAGING_MIN_CONTENT_FRACTION * static_cast<qreal>(centralWidth));
    const int contentWidth = qMax(panelWidth - _handleWidth - (2 * STAGING_BORDER_WIDTH), minimumContentWidth);
    const int contentHeight = qMax(0, _centralRect.height() - (2 * STAGING_BORDER_WIDTH));
    if(_side == Qt::RightEdge)
    {
        ui->frameHandle->setGeometry(0, 0, _handleWidth, _centralRect.height());
        ui->frameContent->setGeometry(_handleWidth + STAGING_BORDER_WIDTH, STAGING_BORDER_WIDTH, contentWidth, contentHeight);
    }
    else
    {
        ui->frameHandle->setGeometry(panelWidth - _handleWidth, 0, _handleWidth, _centralRect.height());
        ui->frameContent->setGeometry(panelWidth - _handleWidth - STAGING_BORDER_WIDTH - contentWidth, STAGING_BORDER_WIDTH, contentWidth, contentHeight);
    }

    update();
}

QRect StagingPanelFrame::borderRect() const
{
    // The area next to the handle
    if(_side == Qt::RightEdge)
        return QRect(_handleWidth, 0, qMax(0, width() - _handleWidth), height());
    else
        return QRect(0, 0, qMax(0, width() - _handleWidth), height());
}
