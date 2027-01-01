#ifndef WORKSPACEFRAME_H
#define WORKSPACEFRAME_H

#include <QFrame>
#include <QList>
#include <QPointer>

class SidePanelFrame;
class StagingPanelFrame;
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
    // The PLAY mode staging overlay: placed over the central pane, above it but below the overlay side panels
    void setStagingPanel(StagingPanelFrame* staging);

    // Further edge tabs (e.g. the battle's collapsed initiative list) stacked below the side panel's own edge tab,
    // in the same column. Each one is placed whenever it is shown and takes no space while hidden.
    void addEdgeTab(Qt::Edge side, QAbstractButton* edgeTab);

    // Buttons in the top-right corner of the central pane (of the part staging doesn't cover), each shown while its
    // owner makes it available. The first one added sits in the corner, later ones to its left; a hidden button
    // leaves no gap. Used for Publish and for "show the initiative list" when the central battle's list is collapsed.
    void addCornerButton(QAbstractButton* button);
    void setCornerButtonAvailable(QAbstractButton* button, bool available);
    // A part of the central pane the corner buttons must stay clear of while it's shown (the central battle's open
    // initiative list along the right edge): the buttons move to its left. nullptr for none.
    void setCornerClearWidget(QWidget* widget);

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
    // The application event filter is installed while an overlay panel is open
    void updateApplicationFilter();
    void updateCornerButtons();

    QWidget* _centralPane;
    StagingPanelFrame* _staging;
    SideData _left;
    SideData _right;
    bool _animationEnabled;
    bool _overlayOpen;
    bool _applicationFilterInstalled;
    struct CornerButton
    {
        QAbstractButton* _button = nullptr;
        bool _available = false;
    };
    QList<CornerButton> _cornerButtons; // right to left
    QPointer<QWidget> _cornerClearWidget;
    QRect _centralRect;
};

#endif // WORKSPACEFRAME_H
