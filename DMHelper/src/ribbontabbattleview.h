#ifndef RIBBONTABBATTLEVIEW_H
#define RIBBONTABBATTLEVIEW_H

#include "ribbonframe.h"
#include "layerdrawengine.h"
#include <QAction>
#include <QList>

namespace Ui {
class RibbonTabBattleView;
}

class QActionGroup;

// The view, camera, drawing and measuring controls of maps and battles. No longer a tab of its own:
// ControlGroupManager places its controls in the Map tab or the toolbox.
class RibbonTabBattleView : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabBattleView(QWidget *parent = nullptr);
    ~RibbonTabBattleView();

    // Pointer and zoom
    QList<QWidget*> getViewControls() const;
    // Edit camera and the four camera presets
    QList<QWidget*> getCameraControls() const;
    // Draw and the drawing tool menu
    QList<QWidget*> getDrawControls() const;
    // The drawing settings: colour, line type and width, fill, font
    QList<QWidget*> getDrawSettingsControls() const;
    // Distance line and path, and the line colour, width and style
    QList<QWidget*> getMeasureControls() const;

    // The drawing tool and its settings, as the Draw controls show them
    LayerDrawToolSettings getDrawSettings() const;

public slots:
    void setGridLocked(bool locked);

    void setZoomSelect(bool checked);
    void setCameraSelect(bool checked);
    void setCameraEdit(bool checked);

    void setDistanceOn(bool checked);
    void setFreeDistanceOn(bool checked);

    void setDistanceLineType(int lineType);
    void setDistanceLineColor(const QColor& color);
    void setDistanceLineWidth(int lineWidth);

    void setPointerOn(bool checked);
    void setPointerFile(const QString& filename);

    void setDrawOn(bool checked);

signals:
    void zoomInClicked();
    void zoomOutClicked();
    void zoomFullClicked();
    void zoomSelectClicked(bool checked);

    void cameraCoupleClicked(bool checked);
    void cameraZoomClicked();
    void cameraVisibleClicked();
    void cameraSelectClicked(bool checked);
    void cameraEditClicked(bool checked);

    void distanceClicked(bool checked);
    void freeDistanceClicked(bool);

    void distanceLineTypeChanged(int lineType);
    void distanceLineColorChanged(const QColor& color);
    void distanceLineWidthChanged(int lineWidth);

    void pointerClicked(bool checked);

    void drawClicked(bool checked);
    void drawSettingsChanged(const LayerDrawToolSettings& settings);

protected:
    virtual void changeEvent(QEvent* event) override;

protected slots:
    void selectLineTypeAction(QAction* action);
    void selectDrawToolAction(QAction* action);
    void selectDrawLineTypeAction(QAction* action);
    void emitDrawSettings();

private:
    QIcon createTextToolIcon() const;

    Ui::RibbonTabBattleView *ui;

    QActionGroup* _drawToolGroup;
    QAction* _drawTextAction;
    Qt::PenStyle _drawLineType;
};

class RibbonTabBattleView_LineTypeAction : public QAction
{
    Q_OBJECT

public:
    explicit RibbonTabBattleView_LineTypeAction(const QIcon &icon, const QString &text, int lineType, QObject *parent = nullptr);
    virtual ~RibbonTabBattleView_LineTypeAction() override;

    int getLineType() const;

protected:
    int _lineType;

};

#endif // RIBBONTABBATTLEVIEW_H
