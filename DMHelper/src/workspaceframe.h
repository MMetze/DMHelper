#ifndef WORKSPACEFRAME_H
#define WORKSPACEFRAME_H

#include <QFrame>

class SidePanelFrame;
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

    virtual QSize minimumSizeHint() const override;

public slots:
    void setAnimationEnabled(bool enabled);

protected:
    virtual void resizeEvent(QResizeEvent* event) override;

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
    };

    void setPanel(SideData& side, SidePanelFrame* panel);
    SideData* findSide(QObject* panel);
    void applyPanelState(SideData& side, bool animate);
    void setVisibleFraction(SideData& side, qreal fraction);
    bool isSliding(const SideData& side) const;
    bool takesColumn(const SideData& side) const;
    int clampPanelWidth(int width) const;
    void updateLayout();
    void updateStacking();

    QWidget* _centralPane;
    SideData _left;
    SideData _right;
    bool _animationEnabled;
};

#endif // WORKSPACEFRAME_H
