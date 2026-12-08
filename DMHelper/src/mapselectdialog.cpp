#include "mapselectdialog.h"
#include "ui_mapselectdialog.h"
#include "encounterbattle.h"
#include "campaign.h"
#include "mapblankdialog.h"
#include "layerblank.h"
#include <QBrush>

// The plain picture shown for "Load New Map Image..." and "Create Blank Map..."
static constexpr int BLANK_PREVIEW_WIDTH = 400;
static constexpr int BLANK_PREVIEW_HEIGHT = 300;

MapSelectDialog::MapSelectDialog(Campaign& campaign, const QUuid& currentId, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::MapSelectDialog),
    _currentItem(nullptr),
    _createBlankMap(nullptr),
    _loadNewMap(nullptr)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    connect(ui->lstMaps, &QTreeWidget::currentItemChanged, this, &MapSelectDialog::handleItemChanged);
    connect(ui->lstMaps, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item) {
        if((item == _loadNewMap) || (item == _createBlankMap) || (getItemMap(item)))
            accept();
    });
    setupSelectTree(campaign, currentId);
}

MapSelectDialog::~MapSelectDialog()
{
    delete ui;
}

bool MapSelectDialog::isMapSelected() const
{
    return getSelectedMap() != nullptr;
}

EncounterBattle* MapSelectDialog::getSelectedMap() const
{
    return getItemMap(ui->lstMaps->currentItem());
}

bool MapSelectDialog::isBlankMap() const
{
    QTreeWidgetItem* currentItem = ui->lstMaps->currentItem();
    return ((currentItem) && (currentItem == _createBlankMap));
}

Layer* MapSelectDialog::getBlankLayer() const
{
    if(!isBlankMap())
        return nullptr;

    MapBlankDialog blankDlg(const_cast<MapSelectDialog*>(this));
    int result = blankDlg.exec();
    if(result != QDialog::Accepted)
        return nullptr;

    LayerBlank* newLayer = new LayerBlank(QString("Blank Layer"), blankDlg.getMapColor());
    newLayer->setSize(blankDlg.getMapSize());
    return newLayer;
}

bool MapSelectDialog::isNewMapImage() const
{
    QTreeWidgetItem* currentItem = ui->lstMaps->currentItem();
    return ((currentItem) && (currentItem == _loadNewMap));
}

void MapSelectDialog::handleItemChanged(QTreeWidgetItem *current, QTreeWidgetItem *previous)
{
    Q_UNUSED(previous);

    if(!current)
        return;

    QImage image;

    if((current == _loadNewMap) || (current == _createBlankMap))
    {
        // Show a generic blank map
        image = QImage(BLANK_PREVIEW_WIDTH, BLANK_PREVIEW_HEIGHT, QImage::Format_ARGB32);
        image.fill(Qt::white);
    }
    else
    {
        EncounterBattle* battle = getItemMap(current);
        if(battle)
            image = battle->getMapPreviewImage();
    }

    ui->lblPreview->setPixmap(image.isNull() ? QPixmap() : QPixmap::fromImage(image).scaled(ui->lblPreview->size(), Qt::KeepAspectRatio));
}

void MapSelectDialog::setupSelectTree(Campaign& campaign, const QUuid& currentId)
{
    ui->lstMaps->clear();

    _currentItem = nullptr;

    _loadNewMap = new QTreeWidgetItem();
    _loadNewMap->setText(0, QString("Load New Map Image..."));
    ui->lstMaps->invisibleRootItem()->addChild(_loadNewMap);

    _createBlankMap = new QTreeWidgetItem();
    _createBlankMap->setText(0, QString("Create Blank Map..."));
    ui->lstMaps->invisibleRootItem()->addChild(_createBlankMap);

    QList<CampaignObjectBase*> campaignObjects = campaign.getChildObjects();
    for(CampaignObjectBase* object : campaignObjects)
    {
        insertObject(object, ui->lstMaps->invisibleRootItem(), currentId);
    }

    ui->lstMaps->expandAll();

    // Find the best guess of a map: this entry if it is one, else its parent, else its first map child
    if(_currentItem)
    {
        if(getItemMap(_currentItem))
        {
            ui->lstMaps->setCurrentItem(_currentItem);
            return;
        }

        if((_currentItem->parent()) && (getItemMap(_currentItem->parent())))
        {
            ui->lstMaps->setCurrentItem(_currentItem->parent());
            return;
        }

        for(int i = 0; i < _currentItem->childCount(); ++i)
        {
            if(getItemMap(_currentItem->child(i)))
            {
                ui->lstMaps->setCurrentItem(_currentItem->child(i));
                return;
            }
        }

        ui->lstMaps->setCurrentItem(_currentItem);
    }
}

bool MapSelectDialog::insertObject(CampaignObjectBase* object, QTreeWidgetItem* parentItem, const QUuid& currentId)
{
    if((!object) || (!parentItem))
        return false;

    bool hasMap = false;

    QTreeWidgetItem* newItem = new QTreeWidgetItem();
    newItem->setText(0, object->getName());
    decorateItem(newItem, object);

    // Every battle with a picture can be used as a map, except the entry being created or changed
    EncounterBattle* battle = dynamic_cast<EncounterBattle*>(object);
    if((battle) && (object->getID() != currentId) && (battle->getMapMediaLayer()))
    {
        hasMap = true;
        newItem->setData(0, Qt::UserRole, QVariant::fromValue(battle));
        newItem->setToolTip(0, battle->getMapFileName());
    }
    else
    {
        newItem->setForeground(0, QBrush(Qt::gray));
    }

    if(object->getID() == currentId)
    {
        hasMap = true;
        _currentItem = newItem;
    }

    QList<CampaignObjectBase*> childObjects = object->getChildObjects();
    for(CampaignObjectBase* childObject : childObjects)
    {
        if(insertObject(childObject, newItem, currentId))
            hasMap = true;
    }

    if(hasMap)
        parentItem->addChild(newItem);
    else
        delete newItem;

    return hasMap;
}

void MapSelectDialog::decorateItem(QTreeWidgetItem* item, CampaignObjectBase* object)
{
    if((!item) || (!object))
        return;

    item->setIcon(0, object->getIcon());
}

EncounterBattle* MapSelectDialog::getItemMap(const QTreeWidgetItem* item)
{
    return item ? item->data(0, Qt::UserRole).value<EncounterBattle*>() : nullptr;
}
