#ifndef LAYERREFERENCE_H
#define LAYERREFERENCE_H

#include "layer.h"

class Campaign;
class CampaignObjectBase;

class LayerReference : public Layer
{
    Q_OBJECT
public:
    explicit LayerReference(CampaignObjectBase* referenceObject = nullptr, Layer* referenceLayer = nullptr, int order = 0, QObject *parent = nullptr);
    virtual ~LayerReference();

    virtual void inputXML(const QDomElement &element, bool isImport) override;
    virtual void postProcessXML(Campaign* campaign, const QDomElement &element, bool isImport) override;

    virtual QRectF boundingRect() const override;

    virtual QString getName() const override;
    virtual QImage getLayerIcon() const override;
    virtual bool defaultShader() const override;

    virtual DMHelper::LayerType getType() const override;
    virtual DMHelper::LayerType getFinalType() const override;
    virtual Layer* getFinalLayer() override;
    virtual Layer* clone() const override;

    // Local Layer Interface (generally should call set*() versions below
    virtual void applyOrder(int order) override;
    virtual void applyLayerVisibleDM(bool layerVisible) override;
    virtual void applyLayerVisiblePlayer(bool layerVisible) override;
    virtual void applyOpacity(qreal opacity) override;
    virtual void applyPosition(const QPoint& position) override;
    virtual void applySize(const QSize& size) override;

    // Finds the referenced entry and layer from the ids read from the file. False while the layer can't be found: the
    // referenced entry may come later in the file and not have its layers yet, so Campaign::resolveLayerReferences()
    // tries again once everything is read. reportFailure logs a layer that can't be found.
    bool resolveReference(Campaign* campaign, bool reportFailure);
    bool hasUnresolvedReference() const;

    DMHelper::LayerType getReferencedType() const;
    Layer* getReferenceLayer() const;
    CampaignObjectBase* getReferenceObject() const;
    // Points the reference at newObject if it currently points at oldObject (used when a legacy map, together with
    // its layers, is replaced by a battle with the same id)
    void replaceReferenceObject(CampaignObjectBase* oldObject, CampaignObjectBase* newObject);
    virtual void clearReference();

public slots:
    // DM Window Generic Interface
    virtual void dmInitialize(QGraphicsScene* scene) override;
    virtual void dmUninitialize() override;
    virtual void dmUpdate() override;

    // Player Window Generic Interface
    virtual void playerGLInitialize(PublishGLRenderer* renderer, PublishGLScene* scene) override;
    virtual void playerGLUninitialize() override;
    virtual bool playerGLUpdate() override;
    virtual void playerGLPaint(QOpenGLFunctions* functions, GLint defaultModelMatrix, const GLfloat* projectionMatrix) override;
    virtual void playerGLResize(int w, int h) override;
    virtual void playerSetShaders(unsigned int programRGB, int modelMatrixRGB, int projectionMatrixRGB, unsigned int programRGBA, int modelMatrixRGBA, int projectionMatrixRGBA, int alphaRGBA) override;
    virtual bool playerIsInitialized() override;

    // Layer Specific Interface
    virtual void initialize(const QSize& sceneSize) override;
    virtual void uninitialize() override;
    virtual void aboutToDelete() override;
    virtual void setScale(int scale) override;

signals:
    void referenceDestroyed(Layer* layer, Layer* reference);

protected slots:
    void handleReferenceDestroyed(Layer *layer);

protected:
    // Layer Specific Interface
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;
    void setReferenceLayer(Layer* layer);
    void copyReferenceValues();
    // Gives the DM mirror back to the referenced layer, if there is one
    void releaseDMMirror();

    CampaignObjectBase* _referenceObject;
    QUuid _referenceObjectId;
    Layer* _referenceLayer;
    QUuid _referenceLayerId;

    // This reference's own DM view of the referenced layer (Layer::dmCreateMirror), so the map and a battle built on it
    // can be shown in two panes at once. nullptr while not shown, or when the layer type has no mirror: then the
    // reference shares the referenced layer's own DM item, as before.
    QGraphicsItem* _dmMirror;
    // True while this reference has put the referenced layer's own DM item in its scene (no mirror). Only then does
    // dmUninitialize pass on: the layer's item may otherwise belong to the referenced entry, shown in the other pane.
    bool _dmSharedItem;
    // True while resolveReference() resolves a reference this one points at, so a loop of references ends
    bool _resolving;
};

#endif // LAYERREFERENCE_H
