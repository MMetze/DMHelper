#ifndef MAPSELECTDIALOG_H
#define MAPSELECTDIALOG_H

#include <QDialog>
#include <QUuid>

namespace Ui {
class MapSelectDialog;
}

class Campaign;
class CampaignObjectBase;
class EncounterBattle;
class QTreeWidgetItem;
class Layer;

// Picks the map for a new battle: an existing battle or map entry (its layers are referenced, never its token
// layers), a new image file, or a blank map
class MapSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MapSelectDialog(Campaign& campaign, const QUuid& currentId, QWidget *parent = nullptr);
    ~MapSelectDialog();

    bool isMapSelected() const;
    EncounterBattle* getSelectedMap() const;
    bool isBlankMap() const;
    Layer* getBlankLayer() const;
    bool isNewMapImage() const;

protected slots:
    void handleItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous);
    void setupSelectTree(Campaign& campaign, const QUuid& currentId);
    bool insertObject(CampaignObjectBase* object, QTreeWidgetItem* parentItem, const QUuid& currentId);
    void decorateItem(QTreeWidgetItem* item, CampaignObjectBase* object);

protected:
    static EncounterBattle* getItemMap(const QTreeWidgetItem* item);

    Ui::MapSelectDialog *ui;

    QTreeWidgetItem* _currentItem;
    QTreeWidgetItem* _createBlankMap;
    QTreeWidgetItem* _loadNewMap;
};

#endif // MAPSELECTDIALOG_H
