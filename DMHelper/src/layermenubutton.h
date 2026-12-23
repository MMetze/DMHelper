#ifndef LAYERMENUBUTTON_H
#define LAYERMENUBUTTON_H

#include <QToolButton>
#include <QList>

class Layer;
class QAction;

// The layer button of an editor pane (the central pane's corner, the staging header). Its menu lists the layers of the
// pane's entry, top layer first, to choose the active layer, with Edit Layers... at the end; clicking the button itself
// opens the Layers dialog. The button shows the active layer's icon. Promoted from a QToolButton in Qt Designer, where
// its popup mode (MenuButtonPopup), size and icon are set.
class LayerMenuButton : public QToolButton
{
    Q_OBJECT

public:
    explicit LayerMenuButton(QWidget* parent = nullptr);
    virtual ~LayerMenuButton() override;

    // Whether there are layers to choose from: the pane's entry has layers and can be published
    bool hasLayers() const;

public slots:
    // An empty list means the entry has no layers (or none can be chosen now)
    void setLayers(QList<Layer*> layers, int selected);

signals:
    // A layer was chosen in the menu: its index in the layer scene
    void layerSelected(int selected);
    // The button was clicked, or Edit Layers... chosen in the menu
    void editLayersClicked();
    // hasLayers() changed
    void layersAvailableChanged(bool available);

private slots:
    void selectLayerAction(QAction* action);

private:
    void showSelectedLayer(QAction* action);

    bool _hasLayers;
};

#endif // LAYERMENUBUTTON_H
