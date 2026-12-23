#include "layermenubutton.h"
#include "layer.h"
#include <QAction>
#include <QHash>
#include <QIcon>
#include <QMenu>
#include <QPixmap>

static const char* const LAYER_BUTTON_DEFAULT_ICON = ":/img/data/icon_layers.png";

// Menu action data of the Edit Layers... entry; layer entries carry their layer index (0 or more)
static constexpr int EDIT_LAYERS_ACTION_DATA = -1;

// Upper bound on cached layer menu icons before the cache is flushed
static constexpr int LAYER_MENU_ICON_CACHE_MAX = 256;

// The layer menu is rebuilt whenever the entry's layers change, so convert each layer icon image to a QIcon once and
// share it (keyed on the image's cacheKey)
static QIcon layerMenuIcon(const QImage& image)
{
    static QHash<qint64, QIcon> iconCache;

    if(image.isNull())
        return QIcon();

    auto it = iconCache.constFind(image.cacheKey());
    if(it != iconCache.constEnd())
        return it.value();

    if(iconCache.count() >= LAYER_MENU_ICON_CACHE_MAX)
        iconCache.clear();

    QIcon icon(QPixmap::fromImage(image));
    iconCache.insert(image.cacheKey(), icon);
    return icon;
}

LayerMenuButton::LayerMenuButton(QWidget* parent) :
    QToolButton(parent),
    _hasLayers(false)
{
    connect(this, &QAbstractButton::clicked, this, &LayerMenuButton::editLayersClicked);
}

LayerMenuButton::~LayerMenuButton()
{
}

bool LayerMenuButton::hasLayers() const
{
    return _hasLayers;
}

void LayerMenuButton::setLayers(QList<Layer*> layers, int selected)
{
    // The old menu may be the one whose action is being handled (choosing a layer can make the entry announce its
    // layers again), so it is only deleted later
    QMenu* oldMenu = menu();
    if(oldMenu)
    {
        setMenu(nullptr);
        oldMenu->deleteLater();
    }

    QAction* selectedAction = nullptr;
    QAction* lastLayerAction = nullptr;
    if(!layers.isEmpty())
    {
        QMenu* newMenu = new QMenu(this);

        // Top layer first: the layers are added in reverse order
        for(int i = layers.count() - 1; i >= 0; --i)
        {
            Layer* layer = layers.at(i);
            if(!layer)
                continue;

            lastLayerAction = newMenu->addAction(layerMenuIcon(layer->getLayerIcon()), layer->getName());
            lastLayerAction->setData(i);
            if(selected == i)
                selectedAction = lastLayerAction;
        }

        newMenu->addSeparator();
        QAction* editAction = newMenu->addAction(QIcon(QString(LAYER_BUTTON_DEFAULT_ICON)), tr("Edit Layers..."));
        editAction->setData(EDIT_LAYERS_ACTION_DATA);

        connect(newMenu, &QMenu::triggered, this, &LayerMenuButton::selectLayerAction);
        setMenu(newMenu);
    }

    if(!selectedAction)
        selectedAction = lastLayerAction;

    showSelectedLayer(selectedAction);

    const bool hasLayers = (lastLayerAction != nullptr);
    if(_hasLayers != hasLayers)
    {
        _hasLayers = hasLayers;
        emit layersAvailableChanged(_hasLayers);
    }
}

void LayerMenuButton::selectLayerAction(QAction* action)
{
    if(!action)
        return;

    const int layerIndex = action->data().toInt();
    if(layerIndex == EDIT_LAYERS_ACTION_DATA)
    {
        emit editLayersClicked();
        return;
    }

    showSelectedLayer(action);
    emit layerSelected(layerIndex);
}

void LayerMenuButton::showSelectedLayer(QAction* action)
{
    setIcon(action ? action->icon() : QIcon(QString(LAYER_BUTTON_DEFAULT_ICON)));
    setToolTip(action ? tr("Layers: %1 is the active layer. Click to edit the layers; use the arrow to choose the active layer").arg(action->text())
                      : tr("Layers: Edit the layers; use the arrow to choose the active layer"));

    if(menu())
        menu()->setDefaultAction(action);
}
