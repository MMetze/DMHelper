#ifndef LAYERVIDEO_H
#define LAYERVIDEO_H

#include "layer.h"
#include <QImage>

//#define LAYERVIDEO_USE_OPENGL

// Perf statistics for the CPU upload path; reported as a periodic qDebug line from playerGLPaint
#ifndef LAYERVIDEO_USE_OPENGL
#define LAYERVIDEO_PERF_STATS
#endif

#ifdef LAYERVIDEO_PERF_STATS
#include <QElapsedTimer>
#endif

class QGraphicsPixmapItem;

#ifdef LAYERVIDEO_USE_OPENGL
    class VideoPlayerGLPlayer;
    class VideoPlayerGLScreenshot;
#else
    class VideoPlayer;
    class VideoPlayerScreenshot;
    class PublishGLBattleBackground;
#endif

class LayerVideo : public Layer
{
    Q_OBJECT
public:
    explicit LayerVideo(const QString& name = QString(), const QString& filename = QString(), int order = 0, QObject *parent = nullptr);
    virtual ~LayerVideo() override;

    virtual void inputXML(const QDomElement &element, bool isImport) override;

    virtual bool hasAudio() const override;

    // Layer settings: change or reload the video file
    virtual bool hasSettings() const override;
    virtual void editSettings() override;
    // The video file
    virtual QVariantMap getSettingsState() const override;
    virtual void restoreSettingsState(const QVariantMap& state) override;

    virtual QRectF boundingRect() const override;
    virtual QImage getLayerIcon() const override;
    virtual DMHelper::LayerType getType() const override;
    virtual Layer* clone() const override;

    // Local Layer Interface
    virtual void applyOrder(int order) override;
    virtual void applyLayerVisibleDM(bool layerVisible) override;
    virtual void applyLayerVisiblePlayer(bool layerVisible) override;
    virtual void applyOpacity(qreal opacity) override;
    virtual void applyPosition(const QPoint& position) override;
    virtual void applySize(const QSize& size) override;

    virtual QString getVideoFile() const;
    virtual bool getPlayAudio() const;
    virtual QImage getScreenshot() const;

    virtual bool isLooping() const;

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
    virtual bool playerIsInitialized() override;

    // Layer Specific Interface
    virtual void initialize(const QSize& sceneSize) override;
    virtual void uninitialize() override;
    virtual void playerGLSetUniforms(QOpenGLFunctions* functions, GLint defaultModelMatrix, const GLfloat* projectionMatrix);
    virtual void setPlayAudio(bool playAudio);
    virtual void setLooping(bool looping);
    virtual void setVideoFile(const QString& filename);

    // Replace or re-read the video file while the layer is shown. The DM view updates immediately; the player's
    // window objects are released on the next playerGLUpdate (inside the GL context) and then recreated.
    void changeFile(const QString& filename);
    void reloadFile();

signals:
    void updateProjectionMatrix();
    void screenshotAvailable();

protected slots:
    // Local Interface
    virtual void handleScreenshotReady(const QImage& image);
    virtual void requestScreenshot();
    virtual void clearScreenshot();

protected:
    // Layer Specific Interface
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;

    // DM Window Methods
    virtual void updateImage(const QSize& size = QSize());
    void cleanupDM();

    // Player Window Methods
    void createPlayerObjectGL(PublishGLRenderer* renderer);
    void cleanupPlayerObject();
    void cleanupPlayer();

#ifdef LAYERVIDEO_PERF_STATS
    void recordUploadStat(qint64 uploadNs);
    void reportStatsIfDue();
#endif

    // DM Window Members
    QGraphicsPixmapItem* _graphicsItem;

    // Player Window Members
#ifdef LAYERVIDEO_USE_OPENGL
    VideoPlayerGLPlayer* _videoGLPlayer;
    VideoPlayerGLScreenshot* _screenshot;
#else
    VideoPlayer* _videoPlayer;
    VideoPlayerScreenshot* _screenshot;
    PublishGLBattleBackground* _videoObject;
    QSize _playerSize;
#endif
    PublishGLScene* _scene;

#ifdef LAYERVIDEO_PERF_STATS
    QElapsedTimer _statReportTimer;
    QElapsedTimer _statIntervalTimer;
    quint64 _statUploadCount = 0;
    qint64 _statUploadAccumNs = 0;
    qint64 _statUploadMaxNs = 0;
    quint64 _statIntervalCount = 0;
    qint64 _statIntervalAccumNs = 0;
    qint64 _statIntervalMinNs = 0;
    qint64 _statIntervalMaxNs = 0;
    unsigned int _statLastDecoded = 0;
    unsigned int _statLastDropped = 0;
    qint64 _statLastDecodeAccumNs = 0;
    unsigned int _statLastDecodeCount = 0;
#endif

    // Core contents
    QString _filename;
    bool _playAudio;
    bool _looping;
    QImage _layerScreenshot;
    QGraphicsScene* _dmScene;
    bool _playerReloadPending;
    // Small layer icon made from the screenshot, rebuilt only when the screenshot changes
    mutable QImage _iconCache;
    mutable qint64 _iconCacheSourceKey;
};

#endif // LAYERVIDEO_H
