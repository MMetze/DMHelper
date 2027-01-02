#include "workspaceframe.h"
#include "sidepanelframe.h"
#include "stagingpanelframe.h"
#include "dmconstants.h"
#include <QAbstractButton>
#include <QApplication>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QResizeEvent>

static constexpr int PANEL_ANIMATION_MS = 150;
static constexpr int PANEL_MIN_WIDTH = 120;
static constexpr qreal PANEL_MAX_WIDTH_FRACTION = 0.6; // of the workspace width
static constexpr qreal PANEL_HIDDEN_FRACTION = 0.0;
static constexpr qreal PANEL_SHOWN_FRACTION = 1.0;
static constexpr int CORNER_BUTTON_MARGIN = 6;    // corner button distance from the central pane's edges
static constexpr int CORNER_BUTTON_SPACING = 4;   // gap between neighbouring corner buttons

WorkspaceFrame::WorkspaceFrame(QWidget *parent) :
    QFrame(parent),
    _centralPane(nullptr),
    _staging(nullptr),
    _left(),
    _right(),
    _animationEnabled(true),
    _overlayOpen(false),
    _applicationFilterInstalled(false),
    _cornerButtons(),
    _cornerClearWidget(),
    _centralRect()
{
}

WorkspaceFrame::~WorkspaceFrame()
{
    if(_applicationFilterInstalled)
        qApp->removeEventFilter(this);
}

void WorkspaceFrame::addCornerButton(QAbstractButton* button)
{
    if(!button)
        return;

    for(const CornerButton& cornerButton : std::as_const(_cornerButtons))
    {
        if(cornerButton._button == button)
            return;
    }

    CornerButton cornerButton;
    cornerButton._button = button;
    _cornerButtons.append(cornerButton);
    button->hide();
}

void WorkspaceFrame::setCornerButtonAvailable(QAbstractButton* button, bool available)
{
    for(CornerButton& cornerButton : _cornerButtons)
    {
        if(cornerButton._button == button)
        {
            if(cornerButton._available == available)
                return;

            cornerButton._available = available;
            updateCornerButtons();
            return;
        }
    }
}

void WorkspaceFrame::setCornerClearWidget(QWidget* widget)
{
    if(_cornerClearWidget == widget)
        return;

    if(_cornerClearWidget)
        _cornerClearWidget->removeEventFilter(this);

    _cornerClearWidget = widget;
    if(_cornerClearWidget)
        _cornerClearWidget->installEventFilter(this);

    updateCornerButtons();
}

void WorkspaceFrame::updateCornerButtons()
{
    // The visible part of the central pane: a staging panel on the right covers its right edge
    int right = _centralRect.left() + _centralRect.width();
    if((_staging) && (_staging->isVisible()) && (_staging->getSide() == Qt::RightEdge))
        right = qMin(right, _staging->geometry().left());

    // A part of the central pane with its own buttons along the top (the battle's initiative list) keeps them usable
    if((_cornerClearWidget) && (_cornerClearWidget->isVisible()) && (isAncestorOf(_cornerClearWidget)))
        right = qMin(right, _cornerClearWidget->mapTo(this, QPoint(0, 0)).x());

    right -= CORNER_BUTTON_MARGIN;
    for(const CornerButton& cornerButton : std::as_const(_cornerButtons))
    {
        if(!cornerButton._button)
            continue;

        if((!cornerButton._available) || (_centralRect.isEmpty()))
        {
            cornerButton._button->hide();
            continue;
        }

        const QSize buttonSize = cornerButton._button->size();
        cornerButton._button->setGeometry(right - buttonSize.width(), _centralRect.top() + CORNER_BUTTON_MARGIN,
                                          buttonSize.width(), buttonSize.height());
        cornerButton._button->raise();
        cornerButton._button->show();
        right -= buttonSize.width() + CORNER_BUTTON_SPACING;
    }

    // The buttons belong to the central pane: above it, but under the staging panel (a wide one on the left covers
    // them), the overlay panels (an open toolbox) and the edge tabs
    updateStacking();
}

void WorkspaceFrame::setCentralPane(QWidget* centralPane)
{
    _centralPane = centralPane;
    updateStacking();
    updateLayout();
}

void WorkspaceFrame::setStagingPanel(StagingPanelFrame* staging)
{
    if(_staging)
        _staging->removeEventFilter(this);

    _staging = staging;
    if(_staging)
        _staging->installEventFilter(this);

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

void WorkspaceFrame::addEdgeTab(Qt::Edge side, QAbstractButton* edgeTab)
{
    if(!edgeTab)
        return;

    SideData& sideData = (side == Qt::LeftEdge) ? _left : _right;
    if(sideData._extraTabs.contains(edgeTab))
        return;

    sideData._extraTabs.append(edgeTab);
    edgeTab->installEventFilter(this);
    updateStacking();
    updateLayout();
    updateGeometry();
}

QSize WorkspaceFrame::minimumSizeHint() const
{
    QSize result = _centralPane ? _centralPane->minimumSizeHint().expandedTo(_centralPane->minimumSize()) : QSize();

    for(const SideData* side : {&_left, &_right})
    {
        result.rwidth() += edgeColumnWidth(*side);

        if((side->_panel) && (side->_geometryState == DMHelper::SidePanelState_Pinned) && (side->_visibleFraction > PANEL_HIDDEN_FRACTION))
            result.rwidth() += PANEL_MIN_WIDTH;
    }

    return result;
}

bool WorkspaceFrame::eventFilter(QObject* watched, QEvent* event)
{
    if(!event)
        return QFrame::eventFilter(watched, event);

    // An extra edge tab was shown or hidden by its owner: the edge column may appear, disappear or change
    if(((event->type() == QEvent::ShowToParent) || (event->type() == QEvent::HideToParent)) &&
       ((_left._extraTabs.contains(watched)) || (_right._extraTabs.contains(watched))))
    {
        updateLayout();
        updateGeometry();
    }
    else if(((watched == _staging) || ((_cornerClearWidget) && (watched == _cornerClearWidget))) &&
            ((event->type() == QEvent::Move) || (event->type() == QEvent::Resize) ||
             (event->type() == QEvent::ShowToParent) || (event->type() == QEvent::HideToParent)))
    {
        // The corner buttons sit next to a staging panel on the right, or left of the part they must keep clear of,
        // so they follow its edge
        updateCornerButtons();
    }
    else if((_overlayOpen) && (event->type() == QEvent::MouseButtonPress))
    {
        // Only installed on the application while an unpinned panel is open: a click anywhere else in the workspace
        // closes it, like a popup. The click itself still goes through.
        QWidget* clickedWidget = qobject_cast<QWidget*>(watched);
        if((clickedWidget) && (isAncestorOf(clickedWidget)))
        {
            for(SideData* side : {&_left, &_right})
            {
                if((side->_panel) &&
                   (side->_panel->getState() == DMHelper::SidePanelState_Overlay) &&
                   (clickedWidget != side->_panel) &&
                   (!side->_panel->isAncestorOf(clickedWidget)))
                {
                    side->_panel->collapse();
                }
            }
        }
    }

    return QFrame::eventFilter(watched, event);
}

void WorkspaceFrame::updateOutsideClickFilter()
{
    _overlayOpen = ((_left._panel) && (_left._panel->getState() == DMHelper::SidePanelState_Overlay)) ||
                   ((_right._panel) && (_right._panel->getState() == DMHelper::SidePanelState_Overlay));
    updateApplicationFilter();
}

void WorkspaceFrame::updateApplicationFilter()
{
    const bool needed = _overlayOpen;
    if(needed == _applicationFilterInstalled)
        return;

    if(needed)
        qApp->installEventFilter(this);
    else
        qApp->removeEventFilter(this);

    _applicationFilterInstalled = needed;
}

QList<QAbstractButton*> WorkspaceFrame::visibleEdgeTabs(const SideData& side) const
{
    // The side panel's own tab first, then the extra tabs in the order they were added
    QList<QAbstractButton*> result;
    if((side._panel) && (side._panel->getEdgeTab()) && (!side._panel->getEdgeTab()->isHidden()))
        result.append(side._panel->getEdgeTab());

    for(QAbstractButton* extraTab : side._extraTabs)
    {
        if((extraTab) && (!extraTab->isHidden()))
            result.append(extraTab);
    }

    return result;
}

static QSize edgeTabSize(const QAbstractButton* edgeTab)
{
    return edgeTab->sizeHint().expandedTo(edgeTab->minimumSize()).boundedTo(edgeTab->maximumSize());
}

int WorkspaceFrame::edgeColumnWidth(const SideData& side) const
{
    int columnWidth = 0;
    const QList<QAbstractButton*> edgeTabs = visibleEdgeTabs(side);
    for(const QAbstractButton* edgeTab : edgeTabs)
        columnWidth = qMax(columnWidth, edgeTabSize(edgeTab).width());

    return columnWidth;
}

void WorkspaceFrame::placeEdgeTabs(const SideData& side, int x, int top)
{
    // The visible tabs are stacked from the top of the edge column
    int y = top;
    const QList<QAbstractButton*> edgeTabs = visibleEdgeTabs(side);
    for(QAbstractButton* edgeTab : edgeTabs)
    {
        const QSize tabSize = edgeTabSize(edgeTab);
        edgeTab->setGeometry(x, y, tabSize.width(), tabSize.height());
        y += tabSize.height();
    }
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

    updateOutsideClickFilter();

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
    placeEdgeTabs(_left, leftX, area.top());
    leftX += edgeColumnWidth(_left);
    if(_left._panel)
    {
        const int panelWidth = clampPanelWidth(_left._panel->getPanelWidth());
        const int visibleWidth = qRound(static_cast<qreal>(panelWidth) * _left._visibleFraction);
        _left._panel->setGeometry(leftX + visibleWidth - panelWidth, area.top(), panelWidth, area.height());
        if(takesColumn(_left))
            leftX += visibleWidth;
    }

    // Right side: edge tab column, then the panel sliding in from the right edge
    rightX -= edgeColumnWidth(_right);
    placeEdgeTabs(_right, rightX, area.top());
    if(_right._panel)
    {
        const int panelWidth = clampPanelWidth(_right._panel->getPanelWidth());
        const int visibleWidth = qRound(static_cast<qreal>(panelWidth) * _right._visibleFraction);
        _right._panel->setGeometry(rightX - visibleWidth, area.top(), panelWidth, area.height());
        if(takesColumn(_right))
            rightX -= visibleWidth;
    }

    const QRect centralRect(leftX, area.top(), qMax(0, rightX - leftX), area.height());
    if(_centralPane)
        _centralPane->setGeometry(centralRect);
    if(_staging)
        _staging->setCentralRect(centralRect);

    _centralRect = centralRect;
    updateCornerButtons();
}

void WorkspaceFrame::updateStacking()
{
    // Central pane at the bottom, staging over it, overlay panels above them, edge tabs on top
    if(_centralPane)
        _centralPane->lower();
    if(_staging)
        _staging->raise();

    for(SideData* side : {&_left, &_right})
    {
        if((side->_panel) && ((side->_geometryState == DMHelper::SidePanelState_Overlay) || (isSliding(*side))))
            side->_panel->raise();
    }

    for(SideData* side : {&_left, &_right})
    {
        if((side->_panel) && (side->_panel->getEdgeTab()))
            side->_panel->getEdgeTab()->raise();

        for(QAbstractButton* extraTab : std::as_const(side->_extraTabs))
        {
            if(extraTab)
                extraTab->raise();
        }
    }
}
