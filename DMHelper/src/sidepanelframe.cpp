#include "sidepanelframe.h"
#include "dmconstants.h"
#include <QAbstractButton>
#include <QMouseEvent>
#include <QResizeEvent>

// Width of the invisible drag handle on the panel's inner edge (matches the inner layout margin in mainwindow.ui)
static constexpr int SIDE_PANEL_GRIP_WIDTH = 6;
static constexpr int SIDE_PANEL_DEFAULT_WIDTH = 250;

// The drag handle on the inner edge of a side panel. It has no signals of its own: it reports drags directly to
// its owning panel, which turns them into a requested panel width.
class SidePanelGrip : public QWidget
{
public:
    explicit SidePanelGrip(SidePanelFrame* owner) :
        QWidget(owner),
        _owner(owner),
        _dragging(false)
    {
        setCursor(Qt::SizeHorCursor);
    }

protected:
    virtual void mousePressEvent(QMouseEvent* event) override
    {
        if(event->button() != Qt::LeftButton)
        {
            QWidget::mousePressEvent(event);
            return;
        }

        _dragging = true;
        event->accept();
    }

    virtual void mouseMoveEvent(QMouseEvent* event) override
    {
        if(!_dragging)
        {
            QWidget::mouseMoveEvent(event);
            return;
        }

        _owner->handleGripDrag(static_cast<int>(event->globalPosition().x()));
        event->accept();
    }

    virtual void mouseReleaseEvent(QMouseEvent* event) override
    {
        _dragging = false;
        QWidget::mouseReleaseEvent(event);
    }

private:
    SidePanelFrame* _owner;
    bool _dragging;
};

SidePanelFrame::SidePanelFrame(QWidget *parent) :
    QFrame(parent),
    _side(Qt::LeftEdge),
    _state(DMHelper::SidePanelState_Pinned),
    _openState(DMHelper::SidePanelState_Pinned),
    _panelWidth(SIDE_PANEL_DEFAULT_WIDTH),
    _collapseButton(nullptr),
    _pinButton(nullptr),
    _edgeTab(nullptr),
    _grip(nullptr)
{
    // When overlaid, the panel must paint the inherited parchment stylesheet background so the central pane
    // does not show through
    setAttribute(Qt::WA_StyledBackground, true);

    _grip = new SidePanelGrip(this);
    positionGrip();
}

SidePanelFrame::~SidePanelFrame()
{
}

void SidePanelFrame::setSide(Qt::Edge side)
{
    if((side != Qt::LeftEdge) && (side != Qt::RightEdge))
        return;

    _side = side;
    positionGrip();
}

Qt::Edge SidePanelFrame::getSide() const
{
    return _side;
}

void SidePanelFrame::setStateButtons(QAbstractButton* collapseButton, QAbstractButton* pinButton)
{
    _collapseButton = collapseButton;
    _pinButton = pinButton;

    if(_collapseButton)
        connect(_collapseButton, &QAbstractButton::clicked, this, &SidePanelFrame::collapse);
    if(_pinButton)
        connect(_pinButton, &QAbstractButton::clicked, this, [this](bool checked) {
            setState(checked ? DMHelper::SidePanelState_Pinned : DMHelper::SidePanelState_Overlay);
        });

    updateButtons();
}

void SidePanelFrame::setEdgeTab(QAbstractButton* edgeTab)
{
    _edgeTab = edgeTab;
    if(_edgeTab)
        connect(_edgeTab, &QAbstractButton::clicked, this, &SidePanelFrame::restore);
}

QAbstractButton* SidePanelFrame::getEdgeTab() const
{
    return _edgeTab;
}

int SidePanelFrame::getState() const
{
    return _state;
}

int SidePanelFrame::getOpenState() const
{
    return _openState;
}

int SidePanelFrame::getPanelWidth() const
{
    return _panelWidth;
}

void SidePanelFrame::handleGripDrag(int globalX)
{
    int requestedWidth = 0;
    if(_side == Qt::LeftEdge)
        requestedWidth = globalX - mapToGlobal(QPoint(0, 0)).x();
    else
        requestedWidth = mapToGlobal(QPoint(width(), 0)).x() - globalX;

    emit panelWidthRequested(requestedWidth);
}

void SidePanelFrame::setState(int state)
{
    if((state != DMHelper::SidePanelState_Collapsed) &&
       (state != DMHelper::SidePanelState_Overlay) &&
       (state != DMHelper::SidePanelState_Pinned))
        return;

    if(state != DMHelper::SidePanelState_Collapsed)
        _openState = state;

    if(_state == state)
    {
        updateButtons();
        return;
    }

    _state = state;
    updateButtons();
    emit stateChanged(_state);
}

void SidePanelFrame::setOpenState(int openState)
{
    if((openState == DMHelper::SidePanelState_Overlay) || (openState == DMHelper::SidePanelState_Pinned))
    {
        _openState = openState;
        updateButtons();
    }
}

void SidePanelFrame::setPanelWidth(int width)
{
    _panelWidth = width;
}

void SidePanelFrame::restore()
{
    setState(_openState);
}

void SidePanelFrame::collapse()
{
    setState(DMHelper::SidePanelState_Collapsed);
}

void SidePanelFrame::resizeEvent(QResizeEvent* event)
{
    QFrame::resizeEvent(event);
    positionGrip();
}

void SidePanelFrame::updateButtons()
{
    // The pin shows the open state, which is also the state the edge tab restores
    if(_pinButton)
        _pinButton->setChecked(_openState == DMHelper::SidePanelState_Pinned);
}

void SidePanelFrame::positionGrip()
{
    if(!_grip)
        return;

    const int gripX = (_side == Qt::LeftEdge) ? width() - SIDE_PANEL_GRIP_WIDTH : 0;
    _grip->setGeometry(gripX, 0, SIDE_PANEL_GRIP_WIDTH, height());
    _grip->raise();
}
