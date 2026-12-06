#ifndef SIDEPANELFRAME_H
#define SIDEPANELFRAME_H

#include <QFrame>

class QAbstractButton;
class SidePanelGrip;

// A side panel of the main workspace (campaign tree on the left, toolbox on the right).
// It can be collapsed to an edge tab, overlaid on the central pane or pinned in its own column
// (DMHelper::SidePanelState). The panel only holds the state; WorkspaceFrame does the layout.
// The panel contents, the three state buttons and the edge tab are designed in mainwindow.ui.
class SidePanelFrame : public QFrame
{
    Q_OBJECT

public:
    explicit SidePanelFrame(QWidget *parent = nullptr);
    virtual ~SidePanelFrame() override;

    void setSide(Qt::Edge side);
    Qt::Edge getSide() const;

    // collapseButton collapses the panel; pinButton is a checkable toggle between pinned (checked) and overlay
    void setStateButtons(QAbstractButton* collapseButton, QAbstractButton* pinButton);
    void setEdgeTab(QAbstractButton* edgeTab);
    QAbstractButton* getEdgeTab() const;

    int getState() const;
    int getOpenState() const; // the state the edge tab restores: overlay or pinned
    int getPanelWidth() const;

    // Called by the resize grip on the panel's inner edge
    void handleGripDrag(int globalX);

signals:
    void stateChanged(int state);
    void panelWidthRequested(int width);

public slots:
    void setState(int state);
    void setOpenState(int openState);
    void setPanelWidth(int width);
    void restore();
    void collapse();

protected:
    virtual void resizeEvent(QResizeEvent* event) override;

private:
    void updateButtons();
    void positionGrip();

    Qt::Edge _side;
    int _state;
    int _openState;
    int _panelWidth;

    QAbstractButton* _collapseButton;
    QAbstractButton* _pinButton;
    QAbstractButton* _edgeTab;
    SidePanelGrip* _grip;
};

#endif // SIDEPANELFRAME_H
