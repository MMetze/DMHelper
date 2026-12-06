#ifndef WORKSPACEFRAME_H
#define WORKSPACEFRAME_H

#include <QFrame>
#include <QList>

class SidePanelFrame;
class QAbstractButton;
class QVariantAnimation;

// The main window workspace: a left side panel (campaign tree), the central pane and a right side panel (toolbox).
// Each side panel can be collapsed to an edge tab, overlaid on the central pane or pinned in its own column.
// The children are designed in mainwindow.ui; this class only positions them, since overlays and slide
// animations cannot be expressed with a standard layout.
class WorkspaceFrame : public QFrame
{
    Q_OBJECT

public:
    explicit WorkspaceFrame(QWidget *parent = nullptr);
    virtual ~WorkspaceFrame() override;

    void setCentralPane(QWidget* centralPane);
    void setLeftPanel(SidePanelFrame* panel);
    void setRightPanel(SidePanelFrame* panel);

    // Further edge tabs (e.g. the battle's collapsed initiative list) stacked below the side panel's own edge tab,
    // in the same column. Each one is placed whenever it is shown and takes no space while hidden.
    void addEdgeTab(Qt::Edge side, QAbstractButton* edgeTab);

    virtual QSize minimumSizeHint() const override;

public slots:
    void setAnimationEnabled(bool enabled);

protected:
    virtual void resizeEvent(QResizeEvent* event) override;
    virtual bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void handlePanelStateChanged(int state);
    void handlePanelWidthRequested(int width);

private:
    struct SideData
    {
        SidePanelFrame* _panel = nullptr;
        QVariantAnimation* _animation = nullptr;
        int _geometryState = 0;     // the open state (overlay or pinned) used to place the panel
        qreal _visibleFraction = 0.0; // 0 = fully hidden, 1 = fully shown
        QList<QAbstractButton*> _extraTabs;
    };

    QList<QAbstractButton*> visibleEdgeTabs(const SideData& side) const;
    int edgeColumnWidth(const SideData& side) const;
    void placeEdgeTabs(const SideData& side, int x, int top);

    void setPanel(SideData& side, SidePanelFrame* panel);
    SideData* findSide(QObject* panel);
    void applyPanelState(SideData& side, bool animate);
    void setVisibleFraction(SideData& side, qreal fraction);
    bool isSliding(const SideData& side) const;
    bool takesColumn(const SideData& side) const;
    int clampPanelWidth(int width) const;
    void updateLayout();
    void updateStacking();
    // While an unpinned (overlay) panel is open, watch the application's mouse presses to close it on a click outside
    void updateOutsideClickFilter();

    QWidget* _centralPane;
    SideData _left;
    SideData _right;
    bool _animationEnabled;
    bool _outsideClickFilterInstalled;
};

#endif // WORKSPACEFRAME_H
