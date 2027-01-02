#ifndef PUBLISHGLBATTLERENDERER_H
#define PUBLISHGLBATTLERENDERER_H

#include "publishglrenderer.h"
#include "publishglscene.h"
#include <QList>
#include <QHash>
#include <QImage>
#include <QColor>
#include <QMatrix4x4>
#include <QPixmap>

class BattleDialogModel;
class PublishGLBattleObject;
class PublishGLBattleToken;
class PublishGLBattleEffect;
class PublishGLBattleBackground;
class BattleDialogModelCombatant;
class Layer;
class QGraphicsItem;
class QGraphicsSimpleTextItem;

class PublishGLBattleRenderer : public PublishGLRenderer
{
    Q_OBJECT
public:
    PublishGLBattleRenderer(BattleDialogModel* model, QObject *parent);
    virtual ~PublishGLBattleRenderer() override;

    virtual CampaignObjectBase* getObject() override;
    virtual QColor getBackgroundColor() override;

    // DMH OpenGL renderer calls
    virtual void rendererDeactivated() override;
    virtual bool deleteOnDeactivation() override;
    virtual QRect getScissorRect() override;

    virtual void setBackgroundColor(const QColor& color) override;
    virtual QSizeF getBackgroundSize() = 0;

    // Standard OpenGL calls
    virtual void initializeGL() override;
    virtual void cleanupGL() override;
    virtual void resizeGL(int w, int h) override;
    virtual void paintGL() override;

public slots:
    // DMH OpenGL renderer calls
    virtual void updateProjectionMatrix() override;
    // The initiative list is laid out in the turned window, so it is rebuilt for a new turn
    virtual void setRotation(int rotation) override;

    void setCameraRect(const QRectF& cameraRect);
    void setInitiativeType(int initiativeType);
    void setInitiativeScale(qreal initiativeScale);
    void combatantTokenTypeChanged();

    void distanceChanged(const QString& distance);
    void distanceItemChanged(QGraphicsItem* shapeItem, QGraphicsSimpleTextItem* textItem);

    void movementChanged(bool visible, BattleDialogModelCombatant* combatant, qreal remaining);
    void activeCombatantChanged(BattleDialogModelCombatant* activeCombatant);

    void setActiveToken(const QString& activeTokenFile);
    void setSelectionToken(const QString& selectionTokenFile);
    void setCombatantFrame(const QString& combatantFrame);
    void setCountdownFrame(const QString& countdownFrame);
    void setShowCountdown(bool showCountdown);
    void setCountdownValues(qreal countdown, const QColor& countdownColor);

protected:
    // Background overrides
    virtual void initializeBackground() = 0;
    virtual bool isBackgroundReady() = 0;
    virtual void resizeBackground(int w, int h) = 0;
    virtual void paintBackground(QOpenGLFunctions* functions) = 0;
    virtual void updateBackground();

    virtual void updateSelectionTokens();
    void updateTokens();
    virtual void createContents();
    void cleanupContents();

    virtual void updateInitiative();
    virtual void paintInitiative(QOpenGLFunctions* functions);

    virtual void createShaders();
    void destroyShaders();

protected slots:
    void recreateContents();
    void activeCombatantMoved();
    void tokenSelectionChanged(PublishGLBattleToken* token);
    void tokensChanged();
    void createLineToken();
    void layerAdded(Layer* layer);
    void layerRemoved(Layer* layer);
    void handleCombatantDrawnGL(QOpenGLFunctions* functions, BattleDialogModelCombatant* combatant, PublishGLBattleToken* combatantToken);
    void markersChanged();

protected:
    void createMarkerTokensGL();
    void cleanupMarkerTokensGL();

    // The measured distance: on the map, so it turns with it, in the initiative names' font at one texture pixel per
    // screen pixel, so it is the same size as them at any camera zoom
    void paintLineTextGL(QOpenGLFunctions* functions);

    // Viewer pings (dev/specs/viewer-interaction.md), one ring and one dot texture per colour
    void paintPingsGL(QOpenGLFunctions* functions);
    void cleanupPingsGL();
    PublishGLImage* pingImageGL(QHash<QRgb, PublishGLImage*>& images, const QColor& colour, bool ring);
    // A player's name above their pings (dev/specs/viewer-identity.md), one texture per name
    PublishGLImage* pingLabelGL(const QString& name);

    bool _initialized;
    BattleDialogModel* _model;
    PublishGLScene _scene;

    QMatrix4x4 _projectionMatrix;
    QRectF _cameraRect;
    QRect _scissorRect;
    unsigned int _shaderProgramRGB;
    int _shaderModelMatrixRGB;
    int _shaderProjectionMatrixRGB;
    unsigned int _shaderProgramRGBA;
    int _shaderModelMatrixRGBA;
    int _shaderProjectionMatrixRGBA;
    int _shaderAlphaRGBA;
    unsigned int _shaderProgramRGBColor;
    int _shaderModelMatrixRGBColor;
    int _shaderProjectionMatrixRGBColor;
    int _shaderRGBColor;

    QHash<BattleDialogModelCombatant*, PublishGLBattleToken*> _combatantTokens;
    QHash<BattleDialogModelCombatant*, PublishGLImage*> _combatantNames;
    PublishGLImage* _unknownToken;
    PublishGLImage* _initiativeBackground;
    QList<PublishGLBattleEffect*> _effectTokens;

    int _initiativeType;
    qreal _initiativeScale;
    qreal _initiativeTokenHeight;
    bool _movementVisible;
    int _movementType;
    QList<int> _movementRanges;
    BattleDialogModelCombatant* _movementCombatant;
    PublishGLImage* _movementToken;
    QString _tokenFrameFile;
    PublishGLImage* _tokenFrame;
    QString _countdownFrameFile;
    PublishGLImage* _countdownFrame;
    PublishGLImage* _countdownFill;
    bool _showCountdown;
    qreal _countdownScale;
    QColor _countdownColor;

    BattleDialogModelCombatant* _activeCombatant;

    QString _activeTokenFile;
    PublishGLImage* _activeToken;
    QString _selectionTokenFile;
    PublishGLImage* _selectionToken;

    bool _recreateLine;
    QGraphicsItem* _lineItem;
    QGraphicsSimpleTextItem* _lineText;
    PublishGLImage* _lineImage;
    PublishGLImage* _lineTextImage;
    QPointF _lineTextScenePos; // where the distance text sits on the map (scene coordinates, its top left corner)

    bool _updateSelectionTokens;
    bool _updateInitiative;
    bool _updateTokens;
    bool _recreateContent;

    QList<PublishGLImage*> _markerTokens;
    bool _recreateMarkers;

    QHash<QRgb, PublishGLImage*> _pingRings;
    QHash<QRgb, PublishGLImage*> _pingDots;
    QHash<QString, PublishGLImage*> _pingLabels;
};

#endif // PUBLISHGLBATTLERENDERER_H
