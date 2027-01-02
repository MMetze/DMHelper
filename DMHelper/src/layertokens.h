#ifndef LAYERTOKENS_H
#define LAYERTOKENS_H

#include "layer.h"
#include <QHash>
#include <QPointer>

class BattleDialogModel;
#include "battledialogmodelcombatant.h"
#include "battledialogmodeleffect.h"
class BattleDialogModelObject;
class PublishGLBattleToken;
class PublishGLBattleEffect;
class QGraphicsPixmapItem;
class QGraphicsItem;
class BattleTokenHealthBar;
class Campaign;
class Party;
class MapPartyIconItem;
class PublishGLImage;

class LayerTokens : public Layer
{
    Q_OBJECT
public:
    explicit LayerTokens(BattleDialogModel* model = nullptr, const QString& name = QString(), int order = 0, QObject *parent = nullptr);
    virtual ~LayerTokens() override;

    virtual void inputXML(const QDomElement &element, bool isImport) override;
    virtual void postProcessXML(Campaign* campaign, const QDomElement &element, bool isImport) override;

    virtual QRectF boundingRect() const override;
    virtual QImage getLayerIcon() const override;
    virtual bool defaultShader() const override;
    virtual DMHelper::LayerType getType() const override;
    virtual Layer* clone() const override;

    // The party icon (party or picture, shown or not), for undo
    virtual QVariantMap getSettingsState() const override;
    virtual void restoreSettingsState(const QVariantMap& state) override;

    // Local Layer Interface (generally should call set*() versions below)
    virtual void applyOrder(int order) override;
    virtual void applyLayerVisibleDM(bool layerVisible) override;
    virtual void applyLayerVisiblePlayer(bool layerVisible) override;
    virtual void applyOpacity(qreal opacity) override;
    virtual void applyPosition(const QPoint& position) override;
    virtual void applySize(const QSize& size) override;

    // Local Interface
    const QList<BattleDialogModelCombatant*> getCombatants() const;
    QList<BattleDialogModelCombatant*> getCombatants();
    QList<QGraphicsPixmapItem*> getCombatantItems();
    const QList<BattleDialogModelEffect*> getEffects() const;
    QList<BattleDialogModelEffect*> getEffects();
    QList<QGraphicsItem*> getEffectItems();
    BattleDialogModelObject* getObjectById(QUuid id);
    bool containsObject(BattleDialogModelObject* battleObject);
    QGraphicsItem* getObjectItem(BattleDialogModelObject* battleObject);

    int getScale() const;

    // Party icon: a token on this layer that is scaled like all other tokens of the layer
    bool hasPartyIcon() const;
    Party* getParty();
    QUuid getPartyId() const;
    QString getPartyAltIcon() const;
    bool getShowParty() const;
    QPointF getPartyPosition() const;
    QPixmap getPartyPixmap();
    QGraphicsItem* getPartyItem() const;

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
    virtual void setScale(int scale) override;

    // Local Interface
    void setModel(BattleDialogModel* model); // Note: only works if model not yet set!
    void addCombatant(BattleDialogModelCombatant* combatant);
    void removeCombatant(BattleDialogModelCombatant* combatant);
    bool containsCombatant(BattleDialogModelCombatant* combatant);
    QGraphicsItem* getCombatantItem(BattleDialogModelCombatant* combatant);
    PublishGLBattleToken* getCombatantToken(BattleDialogModelCombatant* combatant);
    BattleDialogModelCombatant* getCombatantFromItem(QGraphicsPixmapItem* item);

    void addEffect(BattleDialogModelEffect* effect);
    void removeEffect(BattleDialogModelEffect* effect);
    void effectReady(BattleDialogModelEffect* effect);
    bool containsEffect(BattleDialogModelEffect* effect);
    QGraphicsItem* getEffectItem(BattleDialogModelEffect* effect);
    BattleDialogModelEffect* getEffectFromItem(QGraphicsItem* item);
    void refreshEffects();

    void setParty(Party* party);
    void setPartyIcon(const QString& partyIcon);
    void setShowParty(bool showParty);
    void setPartyPosition(const QPointF& position);

signals:
    void objectRemoved(BattleDialogModelObject* object);
    void partyChanged();
    void postCombatantDrawGL(QOpenGLFunctions* functions, BattleDialogModelCombatant* combatant, PublishGLBattleToken* combatantToken);

protected slots:
    // Local Interface
    void handleCombatantSelected(BattleDialogModelCombatant* combatant);
    void combatantMoved(BattleDialogModelObject* object);
    void combatantConditionChanged(BattleDialogModelCombatant* combatant);
    void combatantOverrideChanged(BattleDialogModelCombatant* combatant, const QString& key);
    void aliveVisibilityChanged(bool showAlive);
    void deadVisibilityChanged(bool showDead);
    void effectChanged(BattleDialogModelEffect* effect);
    void effectMoved(BattleDialogModelObject* object);
    void effectVisibilityChanged(bool showEffects);
    void linkedObjectChanged(BattleDialogModelObject* object, BattleDialogModelObject* previousLink);
    void linkedObjectMoved(BattleDialogModelObject* object);
    void healthBarVisibilityChanged(int mode);
    void glHealthBarVisibilityChanged(int mode);
    void handlePartyItemMoved(const QPointF& pos);

protected:
    // Layer Specific Interface
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;

    // DM Window Methods
    void cleanupDM();
    void resolveCampaign();
    void refreshHealthBar(BattleDialogModelCombatant* combatant);
    QGraphicsPixmapItem* createCombatantIcon(QGraphicsScene* scene, BattleDialogModelCombatant* combatant);
    QGraphicsItem* createEffectIcon(QGraphicsScene* scene, BattleDialogModelEffect* effect);
    QGraphicsItem* addEffectShape(QGraphicsScene* scene, BattleDialogModelEffect* effect);
    QGraphicsItem* addSpellEffect(QGraphicsScene* scene, BattleDialogModelEffect* effect);
    QGraphicsItem* findCombatantItem(BattleDialogModelCombatant* combatant);
    BattleDialogModelEffect* findEffectKey(BattleDialogModelEffect* effect);
    QGraphicsItem* findEffectItem(BattleDialogModelEffect* effect);
    QGraphicsItem* findGraphicsItem(BattleDialogModelObject* object);
    qreal getTotalScale(QGraphicsItem& item);
    bool isItemInEffect(QGraphicsPixmapItem* item, QGraphicsItem* effect);
    bool isItemInEffectArea(QGraphicsPixmapItem* item, QGraphicsItem* collisionEffect);
    void removeSpecificEffectFromItem(QGraphicsPixmapItem* item, BattleDialogModelEffect* effect);
    void applyEffectToItem(QGraphicsPixmapItem* item, BattleDialogModelEffect* effect);
    void applyEffectToToken(PublishGLBattleToken* token, BattleDialogModelEffect* effect);
    void removeEffectFromToken(PublishGLBattleToken* token, BattleDialogModelEffect* effect);
    QPixmap generateCombatantPixmap(BattleDialogModelCombatant* combatant);
    void applyCombatantTooltip(QGraphicsItem* item, BattleDialogModelCombatant* combatant);
    void applyCombatantVisibility(bool layerVisible, bool aliveVisible, bool deadVisible);
    void applySingleCombatantVisibility(BattleDialogModelCombatant* combatant, bool layerVisible, bool aliveVisible, bool deadVisible);
    void applyEffectVisibility(bool visible);
    void updatePartyItem();
    void applyPartyItemScale();
    void cleanupPartyItem();
    QPointF getEffectivePartyPosition() const;
    void requestRendererUpdate();

    // Player Window Methods
    void cleanupPlayer();
    void createPartyTokenGL();
    void updatePartyTokenPosition();

    // DM Window Members
    qreal getIconOrder(int iconType, qreal order);

    // Player Window Members
    PublishGLScene* _glScene;
    bool _playerInitialized;

    // Core contents
    BattleDialogModel* _model;
    QList<BattleDialogModelCombatant*> _combatants;
    QHash<BattleDialogModelCombatant*, QGraphicsPixmapItem*> _combatantIconHash;
    QHash<BattleDialogModelCombatant*, PublishGLBattleToken*> _combatantTokenHash;

    QList<BattleDialogModelEffect*> _effects;
    QHash<BattleDialogModelEffect*, QGraphicsItem*> _effectIconHash;
    QHash<BattleDialogModelEffect*, PublishGLBattleEffect*> _effectTokenHash;

    int _scale;
    int _appliedOrder;

    // Health bar overlay (DM view). Guarded: a layer kept by an undo step can outlive its campaign.
    QPointer<Campaign> _campaign;
    QHash<BattleDialogModelCombatant*, BattleTokenHealthBar*> _healthBarHash;

    // Party icon
    QUuid _partyId;
    QString _partyAltIcon;
    bool _showParty;
    QPointF _partyPosition; // centre of the icon relative to the layer; INVALID_POINT = centre of the scene
    MapPartyIconItem* _partyItem;
    bool _movingPartyItem;
    PublishGLImage* _partyToken;
    bool _recreatePartyToken;
};

#endif // LAYERTOKENS_H
