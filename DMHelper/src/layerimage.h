#ifndef LAYERIMAGE_H
#define LAYERIMAGE_H

#include "layer.h"
#include "mapcolorizefilter.h"
#include <QImage>
#include <QPixmap>

class PublishGLBattleBackground;
class QGraphicsPixmapItem;

class LayerImage : public Layer
{
    Q_OBJECT
public:
    explicit LayerImage(const QString& name = QString(), const QString& filename = QString(), int order = 0, QObject *parent = nullptr);
    virtual ~LayerImage() override;

    virtual void inputXML(const QDomElement &element, bool isImport) override;

    virtual QRectF boundingRect() const override;
    virtual QImage getLayerIcon() const override;
    virtual DMHelper::LayerType getType() const override;
    virtual Layer* clone() const override;

    // Local Interface
    virtual void applyOrder(int order) override;
    virtual void applyLayerVisibleDM(bool layerVisible) override;
    virtual void applyLayerVisiblePlayer(bool layerVisible) override;
    virtual void applyOpacity(qreal opacity) override;
    virtual void applyPosition(const QPoint& position) override;
    virtual void applySize(const QSize& size) override;

    // DM mirrors for a battle built on this layer's map (see Layer::dmCreateMirror)
    virtual QGraphicsItem* dmCreateMirror(QGraphicsScene* scene) override;
    virtual void dmDestroyMirror(QGraphicsItem* mirror) override;

    QString getImageFile() const;
    QImage getImage() const;
    QImage getImageUnfiltered() const;

    bool isFilterApplied() const;
    MapColorizeFilter getFilter() const;

    // Layer settings: change, reload or colorize the image file
    virtual bool hasSettings() const override;
    virtual void editSettings() override;
    // The image file and the colorize filter
    virtual QVariantMap getSettingsState() const override;
    virtual void restoreSettingsState(const QVariantMap& state) override;

public slots:
    // DM Window Generic Interface
    virtual void dmInitialize(QGraphicsScene* scene) override;
    virtual void dmUninitialize() override;
    virtual void dmUpdate() override;

    // Player Window Generic Interface
    virtual void playerGLInitialize(PublishGLRenderer* renderer, PublishGLScene* scene) override;
    virtual void playerGLUninitialize() override;
    virtual void playerGLPaint(QOpenGLFunctions* functions, GLint defaultModelMatrix, const GLfloat* projectionMatrix) override;
    virtual void playerGLResize(int w, int h) override;
    virtual bool playerIsInitialized() override;

    // Layer Specific Interface
    virtual void initialize(const QSize& sceneSize) override;
    virtual void uninitialize() override;

    // Local Interface
    void updateImage(const QImage& image);
    void setFileName(const QString& filename);
    void setApplyFilter(bool applyFilter);
    void setFilter(const MapColorizeFilter& filter);

    // Replace or re-read the image file while the layer is shown (DM view and player's window update in place)
    void changeFile(const QString& filename);
    void reloadFile();
    void colorize();

signals:
    void imageChanged(const QImage& image);

protected slots:
    // Local Interface
    void updateImageInternal(const QImage& newImage);
    void changeImageInternal(const QImage& newImage);

protected:
    // Layer Specific Interface
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;

    // DM Window Methods
    void cleanupDM();
    void cleanupDMMirrors();
    // The DM pixmap of the current image, converted once and reused while the image doesn't change
    const QPixmap& getDMPixmap();
    QGraphicsPixmapItem* addDMPixmapItem(QGraphicsScene* scene);

    // Player Window Methods
    void cleanupPlayer();

    // DM Window Members
    QGraphicsPixmapItem* _graphicsItem;
    QList<QGraphicsPixmapItem*> _dmMirrors;

    // Player Window Members
    PublishGLBattleBackground* _imageGLObject;
    PublishGLScene* _scene;

    // Core contents
    QString _filename;
    QImage _originalImage;
    QImage _layerImage;
    bool _filterApplied;
    MapColorizeFilter _filter;

    // Derived images, rebuilt only when the image or the filter changes: the filtered image (getImage) and the small
    // layer icon (getLayerIcon), which are otherwise recomputed from the full-size image on every entry switch
    mutable QImage _filteredCache;
    mutable qint64 _filteredCacheSourceKey;
    mutable MapColorizeFilter _filteredCacheFilter;
    mutable QImage _iconCache;
    mutable qint64 _iconCacheSourceKey;
    QPixmap _dmPixmapCache;
    qint64 _dmPixmapCacheSourceKey;

};

#endif // LAYERIMAGE_H
