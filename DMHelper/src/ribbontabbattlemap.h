#ifndef RIBBONTABBATTLEMAP_H
#define RIBBONTABBATTLEMAP_H

#include "ribbonframe.h"
#include <QAction>
#include <QList>

namespace Ui {
class RibbonTabBattleMap;
}

class QMenu;
class QActionGroup;
class GridConfig;

class RibbonTabBattleMap : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabBattleMap(QWidget *parent = nullptr);
    ~RibbonTabBattleMap();

    // Grid type, size, shift, colour, width, distance per square and snap
    QList<QWidget*> getGridControls() const;
    // The grid size and angle fields, narrower than the other number fields
    QList<QWidget*> getCompactGridFields() const;
    // Fog of War edit, draw/erase, smooth, brush, brush size and fill
    QList<QWidget*> getFoWControls() const;

public slots:
    void setGridConfig(const GridConfig& config);
    void setGridType(int gridType);
    void setGridScale(int scale);
    void setGridAngle(int angle);
    void setGridXOffset(int offset);
    void setGridYOffset(int offset);
    void setGridWidth(int gridWidth);
    void setGridColor(const QColor& gridColor);
    void setSnapToGrid(bool checked);
    void setGridDistance(int distancePerSquare);

    void setEditFoW(bool checked);
    void setDrawErase(bool checked);
    void setSmooth(bool checked);
    void setBrushSize(int size);
    void setSelectFoW(bool checked);

signals:
    void gridTypeChanged(int gridType);
    void gridScaleChanged(int scale);
    void gridResizeClicked();
    void gridScaleSetClicked();
    void gridAngleChanged(int angle);
    void gridXOffsetChanged(int offset);
    void gridYOffsetChanged(int offset);
    void gridWidthChanged(int gridWidth);
    void gridColorChanged(const QColor& gridColor);
    void snapToGridClicked(bool checked);
    // The distance per grid square, for measuring
    void gridDistanceChanged(int distancePerSquare);

    void editFoWClicked(bool checked);
    void drawEraseClicked(bool checked);
    void smoothClicked(bool checked);
    void brushCircleClicked();
    void brushSquareClicked();
    void brushModeChanged(int brushMode);
    void brushSizeChanged(int size);
    void selectFoWClicked(bool checked);
    void fillFoWClicked();

protected:
    virtual void timerEvent(QTimerEvent *event) override;

private slots:
    void setEraseMode();
    void spinChanged(int value);
    void selectAction(QAction* action);
    void setGridButtonIcon(const QIcon &icon);
    void selectBrushAction(QAction* action);

private:
    Ui::RibbonTabBattleMap *ui;

    QMenu* _menu;
    QActionGroup* _brushGroup;
    QAction* _brushSelectAction;
    int _timerId;
    int _lastGridScale;
    int _lastGridAngle;
};

class RibbonTabBattleMap_GridAction : public QAction
{
    Q_OBJECT

public:
    explicit RibbonTabBattleMap_GridAction(int gridType, const QString& actionIcon, const QString& actionText, QObject *parent = nullptr) :
        QAction(QIcon(actionIcon), actionText, parent),
        _gridType(gridType)
    {}

    virtual ~RibbonTabBattleMap_GridAction() override {}

    int getGridType() const { return _gridType; }

protected:
    int _gridType;

};



#endif // RIBBONTABBATTLEMAP_H
