#include "workspaceframe.h"
#include "sidepanelframe.h"
#include "dmconstants.h"
#include <QAbstractButton>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QResizeEvent>

static constexpr int PANEL_ANIMATION_MS = 150;
static constexpr int PANEL_MIN_WIDTH = 120;
static constexpr qreal PANEL_MAX_WIDTH_FRACTION = 0.6; // of the workspace width
static constexpr qreal PANEL_HIDDEN_FRACTION = 0.0;
static constexpr qreal PANEL_SHOWN_FRACTION = 1.0;

WorkspaceFrame::WorkspaceFrame(QWidget *parent) :
    QFrame(parent),
    _centralPane(nullptr),
    _left(),
    _right(),
    _animationEnabled(true)
{
}

WorkspaceFrame::~WorkspaceFrame()
{
}

void WorkspaceFrame::setCentralPane(QWidget* centralPane)
{
    _centralPane = centralPane;
    updateStacking();
    updateLayout();
}

void WorkspaceFrame::setLeftPanel(SidePanelFrame* panel)
{
    if(panel)
        panel->setSide(Qt::LeftEdge);

    setPanel(_left, panel);
}

void WorkspaceFrame::setRightPanel(SidePanelFrame* panel)
{
    if(panel)
        panel->setSide(Qt::RightEdge);

    setPanel(_right, panel);
}

QSize WorkspaceFrame::minimumSizeHint() const
{
    QSize result = _centralPane ? _centralPane->minimumSizeHint().expandedTo(_centralPane->minimumSize()) : QSize();

    for(const SideData* side : {&_left, &_right})
    {
        if(!side->_panel)
            continue;

        if((side->_panel->getEdgeTab()) && (!side->_panel->getEdgeTab()->isHidden()))
            result.rwidth() += side->_panel->getEdgeTab()->minimumWidth();

        if((side->_geometryState == DMHelper::SidePanelState_Pinned) && (side->_visibleFraction > PANEL_HIDDEN_FRACTION))
            result.rwidth() += PANEL_MIN_WIDTH;
    }

    return result;
}

void WorkspaceFrame::setAnimationEnabled(bool enabled)
{
    _animationEnabled = enabled;
}

void WorkspaceFrame::resizeEvent(QResizeEvent* event)
{
    QFrame::resizeEvent(event);
    updateLayout();
}

void WorkspaceFrame::handlePanelStateChanged(int state)
{
    Q_UNUSED(state);

    SideData* side = findSide(sender());
    if(side)
        applyPanelState(*side, true);
}

void WorkspaceFrame::handlePanelWidthRequested(int width)
{
    SideData* side = findSide(sender());
    if((!side) || (!side->_panel))
        return;

    side->_panel->setPanelWidth(clampPanelWidth(width));
    updateLayout();
}

void WorkspaceFrame::setPanel(SideData& side, SidePanelFrame* panel)
{
    side._panel = panel;
    if(!panel)
        return;

    side._geometryState = panel->getOpenState();
    side._visibleFraction = (panel->getState() == DMHelper::SidePanelState_Collapsed) ? PANEL_HIDDEN_FRACTION : PANEL_SHOWN_FRACTION;

    side._animation = new QVariantAnimation(this);
    side._animation->setDuration(PANEL_ANIMATION_MS);
    side._animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(side._animation, &QVariantAnimation::valueChanged, this, [this, &side](const QVariant& value) {
        setVisibleFraction(side, value.toReal());
    });
    connect(side._animation, &QVariantAnimation::finished, this, [this, &side]() {
        if((side._panel) && (side._panel->getState() == DMHelper::SidePanelState_Collapsed))
            side._panel->hide();
        updateStacking();
        updateLayout(); // a pinned panel takes its column only now, so the central pane is resized once
        updateGeometry();
    });

    connect(panel, &SidePanelFrame::stateChanged, this, &WorkspaceFrame::handlePanelStateChanged);
    connect(panel, &SidePanelFrame::panelWidthRequested, this, &WorkspaceFrame::handlePanelWidthRequested);

    applyPanelState(side, false);
}

WorkspaceFrame::SideData* WorkspaceFrame::findSide(QObject* panel)
{
    if((panel) && (panel == _left._panel))
        return &_left;
    else if((panel) && (panel == _right._panel))
        return &_right;
    else
        return nullptr;
}

void WorkspaceFrame::applyPanelState(SideData& side, bool animate)
{
    if((!side._panel) || (!side._animation))
        return;

    QAbstractButton* edgeTab = side._panel->getEdgeTab();
    qreal targetFraction = PANEL_HIDDEN_FRACTION;
    if(side._panel->getState() == DMHelper::SidePanelState_Collapsed)
    {
        if(edgeTab)
            edgeTab->show();
    }
    else
    {
        side._geometryState = side._panel->getState();
        if(edgeTab)
            edgeTab->hide();
        side._panel->show();
        targetFraction = PANEL_SHOWN_FRACTION;
    }

    side._animation->stop();
    if((animate) && (_animationEnabled) && (side._visibleFraction != targetFraction))
    {
        side._animation->setStartValue(side._visibleFraction);
        side._animation->setEndValue(targetFraction);
        side._animation->start();
        updateStacking(); // while sliding, the panel is drawn over the central pane
    }
    else
    {
        updateStacking();
        setVisibleFraction(side, targetFraction);
        if(targetFraction == PANEL_HIDDEN_FRACTION)
            side._panel->hide();
        updateGeometry();
    }
}

bool WorkspaceFrame::isSliding(const SideData& side) const
{
    return (side._animation) && (side._animation->state() == QAbstractAnimation::Running);
}

bool WorkspaceFrame::takesColumn(const SideData& side) const
{
    // Resizing the central pane on every animation frame is slow and jittery for large battle maps, so a sliding
    // pinned panel is drawn over the central pane and only takes its column once the slide has finished.
    return (side._geometryState == DMHelper::SidePanelState_Pinned) && (!isSliding(side));
}

void WorkspaceFrame::setVisibleFraction(SideData& side, qreal fraction)
{
    side._visibleFraction = fraction;
    updateLayout();
}

int WorkspaceFrame::clampPanelWidth(int width) const
{
    const int maximumWidth = qMax(PANEL_MIN_WIDTH, static_cast<int>(static_cast<qreal>(contentsRect().width()) * PANEL_MAX_WIDTH_FRACTION));
    return qBound(PANEL_MIN_WIDTH, width, maximumWidth);
}

void WorkspaceFrame::updateLayout()
{
    const QRect area = contentsRect();
    int leftX = area.left();
    int rightX = area.left() + area.width();

    // Left side: edge tab column, then the panel sliding in from the left edge
    if(_left._panel)
    {
        QAbstractButton* edgeTab = _left._panel->getEdgeTab();
        if((edgeTab) && (!edgeTab->isHidden()))
        {
            const QSize tabSize = edgeTab->sizeHint().expandedTo(edgeTab->minimumSize()).boundedTo(edgeTab->maximumSize());
            edgeTab->setGeometry(leftX, area.top(), tabSize.width(), tabSize.height());
            leftX += tabSize.width();
        }

        const int panelWidth = clampPanelWidth(_left._panel->getPanelWidth());
        const int visibleWidth = qRound(static_cast<qreal>(panelWidth) * _left._visibleFraction);
        _left._panel->setGeometry(leftX + visibleWidth - panelWidth, area.top(), panelWidth, area.height());
        if(takesColumn(_left))
            leftX += visibleWidth;
    }

    // Right side: edge tab column, then the panel sliding in from the right edge
    if(_right._panel)
    {
        QAbstractButton* edgeTab = _right._panel->getEdgeTab();
        if((edgeTab) && (!edgeTab->isHidden()))
        {
            const QSize tabSize = edgeTab->sizeHint().expandedTo(edgeTab->minimumSize()).boundedTo(edgeTab->maximumSize());
            rightX -= tabSize.width();
            edgeTab->setGeometry(rightX, area.top(), tabSize.width(), tabSize.height());
        }

        const int panelWidth = clampPanelWidth(_right._panel->getPanelWidth());
        const int visibleWidth = qRound(static_cast<qreal>(panelWidth) * _right._visibleFraction);
        _right._panel->setGeometry(rightX - visibleWidth, area.top(), panelWidth, area.height());
        if(takesColumn(_right))
            rightX -= visibleWidth;
    }

    if(_centralPane)
        _centralPane->setGeometry(leftX, area.top(), qMax(0, rightX - leftX), area.height());
}

void WorkspaceFrame::updateStacking()
{
    // Central pane at the bottom, overlay panels above it, edge tabs on top
    if(_centralPane)
        _centralPane->lower();

    for(SideData* side : {&_left, &_right})
    {
        if((side->_panel) && ((side->_geometryState == DMHelper::SidePanelState_Overlay) || (isSliding(*side))))
            side->_panel->raise();
    }

    for(SideData* side : {&_left, &_right})
    {
        if((side->_panel) && (side->_panel->getEdgeTab()))
            side->_panel->getEdgeTab()->raise();
    }
}
