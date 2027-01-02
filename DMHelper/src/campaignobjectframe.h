#ifndef CAMPAIGNOBJECTFRAME_H
#define CAMPAIGNOBJECTFRAME_H

#include <QFrame>
#include <QList>
#include <QPointer>
#include <QUndoStack>

class CampaignObjectBase;
class PublishGLRenderer;
class ControlHub;
class Layer;

class CampaignObjectFrame : public QFrame
{
    Q_OBJECT

public:
    CampaignObjectFrame(QWidget *parent = nullptr);
    virtual ~CampaignObjectFrame();

    virtual void activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer);
    virtual void deactivateObject();

    // Connects this editor to the controls it uses (ribbon tabs). Called by ControlHub when the frame becomes the
    // active editor, before its object is activated. Overrides call the base class and register every connection
    // with addControlConnection, so unbindControls can drop them.
    virtual void bindControls(ControlHub* hub);
    // Drops every connection made in bindControls. Called by ControlHub after the frame's object was deactivated.
    virtual void unbindControls();
    bool isControlsBound() const;
    // Sends the editor's current state to the bound controls again, for example when the controls are re-bound to
    // this frame while its object stays active (switching between the central pane and staging)
    virtual void refreshControls();

    // The publish state this frame last announced (setPublishEnabled / setLayers)
    bool isPublishEnabled() const;
    bool isPublishLayered() const;
    QList<Layer*> getPublishLayers() const;
    int getPublishSelectedLayer() const;
    // Makes a layer the active layer (layerSelected) and remembers it as the selected layer of the announced state
    void selectLayer(int selected);
    // Announces that publish state again, for publish controls that were bound to this frame after it announced it
    // (the frame's pane became the central pane in a publish swap)
    void emitPublishState();

    // The undo history of what the frame edits (nullptr: none). The main window's Undo and Redo act on the active
    // frame's history (ControlHub). A frame announces another history with undoStackChanged, for example when it opens
    // another entry.
    QUndoStack* getUndoStack() const;

signals:
    void undoStackChanged(QUndoStack* undoStack);

    void setPublishEnabled(bool enabled, bool layered);
    void checkedChanged(bool checked);
    void checkableChanged(bool checkable);
    void rotationChanged(int rotation);
    void backgroundColorChanged(const QColor& color);
    void setLayers(QList<Layer*> layers, int selected);

public slots:
    virtual void publishClicked(bool checked);
    virtual void setRotation(int rotation);
    virtual void setBackgroundColor(const QColor& color);
    virtual void editLayers();
    virtual void layerSelected(int selected);

protected:
    void addControlConnection(const QMetaObject::Connection& connection);
    ControlHub* getControlHub() const;
    void setUndoStack(QUndoStack* undoStack);

private:
    ControlHub* _controlHub;
    QPointer<QUndoStack> _undoStack;
    QList<QMetaObject::Connection> _controlConnections;
    bool _publishEnabled;
    bool _publishLayered;
    QList<Layer*> _publishLayers;
    int _publishSelectedLayer;
};

#endif // CAMPAIGNOBJECTFRAME_H
