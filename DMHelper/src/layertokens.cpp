#include "layertokens.h"
#include "battledialogmodel.h"
#include "battledialogmodelcombatant.h"
#include "battledialogmodelcharacter.h"
#include "battledialogmodelmonsterbase.h"
#include "battledialogmodelmonsterclass.h"
#include "battledialogmodelmonstercombatant.h"
#include "battletokenhealthbar.h"
#include "campaign.h"
#include "characterv2.h"
#include "campaignobjectbase.h"
#include "unselectedpixmap.h"
#include "publishglrenderer.h"
#include "publishglbattletoken.h"
#include "publishglbattleeffect.h"
#include "publishglbattleeffectvideo.h"
#include "publishglbattleeffectsmoke.h"
#include "publishglbattleeffectfire.h"
#include "publishglbattleeffectsparks.h"
#include "publishglbattleeffectlight.h"
#include "battledialogmodeleffectsmoke.h"
#include "battledialogmodeleffectfire.h"
#include "battledialogmodeleffectsparks.h"
#include "battledialogmodeleffectlight.h"
#include "bestiary.h"
#include "monster.h"
#include "monsterclassv2.h"
#include "battledialogmodeleffectfactory.h"
#include "battledialogmodeleffectobject.h"
#include "battledialogmodeleffectobjectvideo.h"
#include "conditions.h"
#include "rulehealth.h"
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include "layertokensdarkeneffect.h"
#include "party.h"
#include "mappartyiconitem.h"
#include "publishglimage.h"
#include "publishglbattleobject.h"
#include "publishglscene.h"
#include <QImage>
#include <QPainter>
#include <QtGlobal>
#include <QDebug>

static constexpr bool DEFAULT_SHOW_PARTY = true;
static constexpr int TOKEN_SCALE_BORDER = 2; // tokens are drawn this many pixels smaller than a grid square

// Keys of the settings state (getSettingsState)
static const char* const SETTINGS_KEY_PARTY_ID = "partyId";
static const char* const SETTINGS_KEY_PARTY_ICON = "partyIcon";
static const char* const SETTINGS_KEY_SHOW_PARTY = "showParty";

static bool showHealthBarInDM(int mode)
{
    return mode == DMHelper::TokenHealthBarMode_DMViewOnly || mode == DMHelper::TokenHealthBarMode_BothViews;
}

static bool showHealthBarInPlayer(int mode)
{
    return mode == DMHelper::TokenHealthBarMode_BothViews;
}

LayerTokens::LayerTokens(BattleDialogModel* model, const QString& name, int order, QObject *parent) :
    Layer{name, order, parent},
    _glScene(nullptr),
    _playerInitialized(false),
    _model(),
    _combatants(),
    _combatantIconHash(),
    _combatantTokenHash(),
    _effects(),
    _effectIconHash(),
    _effectTokenHash(),
    _scale(DMHelper::STARTING_GRID_SCALE),
    _appliedOrder(order),
    _campaign(nullptr),
    _healthBarHash(),
    _partyId(),
    _partyAltIcon(),
    _showParty(DEFAULT_SHOW_PARTY),
    _partyPosition(DMHelper::INVALID_POINT),
    _partyItem(nullptr),
    _movingPartyItem(false),
    _partyToken(nullptr),
    _recreatePartyToken(false)
{
    setModel(model);
}

LayerTokens::~LayerTokens()
{
    cleanupDM();
    cleanupPlayer();
}

void LayerTokens::inputXML(const QDomElement &element, bool isImport)
{
    _partyId = QUuid(element.attribute("party"));
    _partyAltIcon = element.attribute("partyalticon");
    _showParty = static_cast<bool>(element.attribute("showparty", QString::number(DEFAULT_SHOW_PARTY)).toInt());
    _partyPosition = QPointF(element.attribute("partyX", QString::number(DMHelper::INVALID_POINT.x())).toDouble(),
                             element.attribute("partyY", QString::number(DMHelper::INVALID_POINT.y())).toDouble());

    Layer::inputXML(element, isImport);
}

void LayerTokens::postProcessXML(Campaign* campaign, const QDomElement &element, bool isImport)
{
    if((!_model) || (!campaign))
        return;

    QDomElement combatantsElement = element.firstChildElement("combatants");
    if(!combatantsElement.isNull())
    {
        QDomElement combatantElement = combatantsElement.firstChildElement("battlecombatant");
        while(!combatantElement.isNull())
        {
            BattleDialogModelCombatant* combatant = nullptr;
            int combatantType = combatantElement.attribute("type", QString::number(DMHelper::CombatantType_Base)).toInt();
            if(combatantType == DMHelper::CombatantType_Character)
            {
                QUuid combatantId = QUuid(combatantElement.attribute("combatantId"));
                Characterv2* character = campaign->getCharacterById(combatantId);
                if(!character)
                    character = campaign->getNPCById(combatantId);

                if(character)
                    combatant = new BattleDialogModelCharacter(character);
                else
                    qDebug() << "[LayerTokens] Unknown character ID type found: " << combatantId;
            }
            else if(combatantType == DMHelper::CombatantType_Monster)
            {
                int monsterType = combatantElement.attribute("monsterType", QString::number(BattleDialogModelMonsterBase::BattleMonsterType_Base)).toInt();
                if(monsterType == BattleDialogModelMonsterBase::BattleMonsterType_Combatant)
                {
                    QUuid combatantId = QUuid(combatantElement.attribute("combatantId"));
                    Monster* monster = dynamic_cast<Monster*>(_model->getCombatantById(combatantId));
                    if(monster)
                        combatant = new BattleDialogModelMonsterCombatant(monster);
                    else
                        qDebug() << "[LayerTokens] Unknown monster ID type found: " << combatantId << " for battle";// " << battleId;
                }
                else if(monsterType == BattleDialogModelMonsterBase::BattleMonsterType_Class)
                {
                    QString monsterClassName = combatantElement.attribute("monsterClass");
                    MonsterClassv2* monsterClass = Bestiary::Instance()->getMonsterClass(monsterClassName);
                    if(monsterClass)
                        combatant = new BattleDialogModelMonsterClass(monsterClass);
                    else
                        qDebug() << "[LayerTokens] Unknown monster class type found: " << monsterClassName;
                }
                else
                {
                    qDebug() << "[LayerTokens] Invalid monster type found: " << monsterType;
                }
            }
            else
            {
                qDebug() << "[LayerTokens] Invalid combatant type found: " << combatantType;
            }

            if(combatant)
            {
                combatant->inputXML(combatantElement, isImport);
                combatant->setLayer(this);
                combatant->postProcessXML(combatantElement, isImport);
                addCombatant(combatant);
            }

            combatantElement = combatantElement.nextSiblingElement("battlecombatant");
        }
    }

    QDomElement effectsElement = element.firstChildElement("effects");
    if(!effectsElement.isNull())
    {
        QDomElement effectElement = effectsElement.firstChildElement();
        while(!effectElement.isNull())
        {
            BattleDialogModelEffect* newEffect = BattleDialogModelEffectFactory::createEffect(effectElement, isImport);
            if(newEffect)
            {
                QDomElement effectChildElement = effectElement.firstChildElement();
                if(!effectChildElement.isNull())
                {
                    BattleDialogModelEffect* childEffect = BattleDialogModelEffectFactory::createEffect(effectChildElement, isImport);
                    if(childEffect)
                        newEffect->addObject(childEffect);
                }
                addEffect(newEffect);
            }

            effectElement = effectElement.nextSiblingElement();
        }
    }

    // Now go through the combatants and effects again to reestablish any existing links
    for(int i = 0; i < _combatants.count(); ++i)
    {
        if((_combatants.at(i)) && (_combatants.at(i)->getLinkedObject()))
            linkedObjectChanged(_combatants.at(i), nullptr);
    }

    for(int i = 0; i < _effects.count(); ++i)
    {
        if((_effects.at(i)) && (_effects.at(i)->getLinkedObject()))
            linkedObjectChanged(_effects.at(i), nullptr);
    }
}

QRectF LayerTokens::boundingRect() const
{
    return QRectF();
}

bool LayerTokens::defaultShader() const
{
    return false;
}

QImage LayerTokens::getLayerIcon() const
{
    return resourceIcon(QString(":/img/data/icon_contentcharacter.png"));
}

DMHelper::LayerType LayerTokens::getType() const
{
    return DMHelper::LayerType_Tokens;
}

Layer* LayerTokens::clone() const
{
    LayerTokens* newLayer = new LayerTokens(_model, _name, _order);

    copyBaseValues(newLayer);

    // TODO: Layers - Needs to actually clone lists of combatants and effects...
    return newLayer;
}

void LayerTokens::applyOrder(int order)
{
    // A LayerReference applies its own order here, which differs from this layer's _order
    _appliedOrder = order;

    qreal combatantOrder = getIconOrder(DMHelper::CampaignType_BattleContentCombatant, order);
    foreach(QGraphicsPixmapItem* pixmapItem, _combatantIconHash)
    {
        if(pixmapItem)
            pixmapItem->setZValue(combatantOrder);
    }

    qreal effectOrder = getIconOrder(DMHelper::CampaignType_BattleContentEffect, order);
    foreach(QGraphicsItem* graphicsItem, _effectIconHash)
    {
        if(graphicsItem)
            graphicsItem->setZValue(effectOrder);
    }

    if(_partyItem)
        _partyItem->setZValue(combatantOrder);
}

void LayerTokens::applyLayerVisibleDM(bool layerVisible)
{
    if(!_model)
        return;

    applyCombatantVisibility(layerVisible, _model->getShowAlive(), _model->getShowDead());
    applyEffectVisibility(layerVisible && _model->getShowEffects());

    if(_partyItem)
        _partyItem->setVisible(layerVisible && _showParty);
}

void LayerTokens::applyLayerVisiblePlayer(bool layerVisible)
{
    Q_UNUSED(layerVisible)
}

void LayerTokens::applyOpacity(qreal opacity)
{
    _opacityReference = opacity;

    QHashIterator<BattleDialogModelCombatant*, QGraphicsPixmapItem*> i(_combatantIconHash);
    while(i.hasNext())
    {
        i.next();
        if(i.value())
            i.value()->setOpacity(i.key()->getShown() ? opacity : opacity * 0.5);
    }

    foreach(QGraphicsItem* graphicsItem, _effectIconHash)
    {
        if(graphicsItem)
            graphicsItem->setOpacity(opacity);
    }

    if(_partyItem)
        _partyItem->setOpacity(opacity);
}

void LayerTokens::applyPosition(const QPoint& position)
{
    QPoint delta = position - _position;

    foreach(BattleDialogModelCombatant* combatant, _combatants)
    {
        if(combatant)
        {
            QGraphicsPixmapItem* combatantIcon = _combatantIconHash.value(combatant);
            if(combatantIcon)
                combatantIcon->setPos(combatant->getPosition() + delta);
        }
    }

    foreach(BattleDialogModelEffect* effect, _effects)
    {
        if(effect)
        {
            QGraphicsItem* effectIcon = findEffectItem(effect);
            if(effectIcon)
                effectIcon->setPos(effect->getPosition() + delta);
        }
    }

    if(_partyItem)
    {
        _movingPartyItem = true;
        _partyItem->setPos(getEffectivePartyPosition() + position);
        _movingPartyItem = false;
    }
}

void LayerTokens::applySize(const QSize& size)
{
    Q_UNUSED(size);
}

const QList<BattleDialogModelCombatant*> LayerTokens::getCombatants() const
{
    return _combatants;
}

QList<BattleDialogModelCombatant*> LayerTokens::getCombatants()
{
    return _combatants;
}

QList<QGraphicsPixmapItem*> LayerTokens::getCombatantItems()
{
    return _combatantIconHash.values();
}

const QList<BattleDialogModelEffect*> LayerTokens::getEffects() const
{
    return _effects;
}

QList<BattleDialogModelEffect*> LayerTokens::getEffects()
{
    return _effects;
}

QList<QGraphicsItem*> LayerTokens::getEffectItems()
{
    return _effectIconHash.values();
}

BattleDialogModelObject* LayerTokens::getObjectById(QUuid id)
{
    for(int i = 0; i < _combatants.count(); ++i)
    {
        if((_combatants.at(i)) && (_combatants.at(i)->getID() == id))
            return _combatants.at(i);
    }

    for(int i = 0; i < _effects.count(); ++i)
    {
        if((_effects.at(i)) && (_effects.at(i)->getID() == id))
            return _effects.at(i);
    }

    return nullptr;
}

bool LayerTokens::containsObject(BattleDialogModelObject* battleObject)
{
    return ((containsEffect(dynamic_cast<BattleDialogModelEffect*>(battleObject))) ||
            (containsCombatant(dynamic_cast<BattleDialogModelCombatant*>(battleObject))));
}

QGraphicsItem* LayerTokens::getObjectItem(BattleDialogModelObject* battleObject)
{
    return findGraphicsItem(battleObject);
}

int LayerTokens::getScale() const
{
    return _scale;
}

bool LayerTokens::hasPartyIcon() const
{
    return ((!_partyId.isNull()) || (!_partyAltIcon.isEmpty()));
}

Party* LayerTokens::getParty()
{
    if(_partyId.isNull())
        return nullptr;

    resolveCampaign();
    return _campaign ? dynamic_cast<Party*>(_campaign->getObjectById(_partyId)) : nullptr;
}

QUuid LayerTokens::getPartyId() const
{
    return _partyId;
}

QString LayerTokens::getPartyAltIcon() const
{
    return _partyAltIcon;
}

bool LayerTokens::getShowParty() const
{
    return _showParty;
}

QPointF LayerTokens::getPartyPosition() const
{
    return _partyPosition;
}

QPixmap LayerTokens::getPartyPixmap()
{
    QPixmap partyPixmap;

    Party* party = getParty();
    if(party)
    {
        partyPixmap = party->getIconPixmap(DMHelper::PixmapSize_Battle);
    }
    else if((!_partyAltIcon.isEmpty()) && (partyPixmap.load(_partyAltIcon)))
    {
        partyPixmap = partyPixmap.scaled(DMHelper::PixmapSizes[DMHelper::PixmapSize_Battle][0],
                                         DMHelper::PixmapSizes[DMHelper::PixmapSize_Battle][1],
                                         Qt::KeepAspectRatio,
                                         Qt::SmoothTransformation);
    }

    return partyPixmap;
}

QGraphicsItem* LayerTokens::getPartyItem() const
{
    return _partyItem;
}

void LayerTokens::dmInitialize(QGraphicsScene* scene)
{
    if(!scene)
        return;

    for(int i = 0; i < _combatants.count(); ++i)
    {
        createCombatantIcon(scene, _combatants.at(i));
    }

    for(int i = 0; i < _effects.count(); ++i)
    {
        createEffectIcon(scene, _effects.at(i));
    }

    resolveCampaign();
    if(_campaign)
    {
        connect(_campaign, &Campaign::tokenHealthBarModeChanged, this, &LayerTokens::healthBarVisibilityChanged);

        // Create health bars for combatants loaded from XML (whose pixmap items were just created above)
        for(int i = 0; i < _combatants.count(); ++i)
        {
            BattleDialogModelCombatant* combatant = _combatants.at(i);
            QGraphicsPixmapItem* pixmapItem = _combatantIconHash.value(combatant);
            if(pixmapItem && !_healthBarHash.contains(combatant))
            {
                BattleTokenHealthBar* healthBar = new BattleTokenHealthBar(combatant, pixmapItem);
                _healthBarHash.insert(combatant, healthBar);
                healthBar->setVisible(showHealthBarInDM(_campaign->getTokenHealthBarMode()));
                refreshHealthBar(combatant);
            }
        }
    }

    updatePartyItem();

    Layer::dmInitialize(scene);
}

void LayerTokens::dmUninitialize()
{
    cleanupDM();
}

void LayerTokens::dmUpdate()
{
}

void LayerTokens::playerGLInitialize(PublishGLRenderer* renderer, PublishGLScene* scene)
{
    if((!scene) || (!_model))
        return;

    _glScene = scene;

    for(int i = 0; i < _combatants.count(); ++i)
    {
        BattleDialogModelCombatant* combatant = _combatants.at(i);
        if(combatant)
        {
            if((_model->getCombatantTokenType() == DMHelper::CombatantTokenType_CharactersAndMonsters) ||
              ((_model->getCombatantTokenType() == DMHelper::CombatantTokenType_CharactersOnly) && (combatant->getCombatantType() == DMHelper::CombatantType_Character)) ||
              ((_model->getCombatantTokenType() == DMHelper::CombatantTokenType_MonstersOnly) && (combatant->getCombatantType() == DMHelper::CombatantType_Monster)))
            {
                PublishGLBattleToken* combatantToken = new PublishGLBattleToken(_glScene, combatant);
                _combatantTokenHash.insert(combatant, combatantToken);
            }
        }
    }

    for(int i = 0; i < _effects.count(); ++i)
    {
        BattleDialogModelEffect* effect = _effects.at(i);
        if(effect)
        {
            PublishGLBattleEffect* effectToken;
            int effectType = effect->getEffectType();
            if(effectType == BattleDialogModelEffect::BattleDialogModelEffect_ObjectVideo)
            {
                PublishGLBattleEffectVideo* effectVideo = new PublishGLBattleEffectVideo(_glScene, dynamic_cast<BattleDialogModelEffectObjectVideo*>(effect));
                connect(effectVideo, &PublishGLBattleEffectVideo::updateWidget, renderer, &PublishGLRenderer::updateWidget);
                effectToken = effectVideo;
            }
            else if(effectType == BattleDialogModelEffect::BattleDialogModelEffect_Smoke)
            {
                PublishGLBattleEffectSmoke* effectSmoke = new PublishGLBattleEffectSmoke(_glScene, dynamic_cast<BattleDialogModelEffectSmoke*>(effect));
                connect(effectSmoke, &PublishGLBattleEffectAnimated::updateWidget, renderer, &PublishGLRenderer::updateWidget);
                effectToken = effectSmoke;
            }
            else if(effectType == BattleDialogModelEffect::BattleDialogModelEffect_Fire)
            {
                PublishGLBattleEffectFire* effectFire = new PublishGLBattleEffectFire(_glScene, dynamic_cast<BattleDialogModelEffectFire*>(effect));
                connect(effectFire, &PublishGLBattleEffectAnimated::updateWidget, renderer, &PublishGLRenderer::updateWidget);
                effectToken = effectFire;
            }
            else if(effectType == BattleDialogModelEffect::BattleDialogModelEffect_Sparks)
            {
                PublishGLBattleEffectSparks* effectSparks = new PublishGLBattleEffectSparks(_glScene, dynamic_cast<BattleDialogModelEffectSparks*>(effect));
                connect(effectSparks, &PublishGLBattleEffectAnimated::updateWidget, renderer, &PublishGLRenderer::updateWidget);
                effectToken = effectSparks;
            }
            else if(effectType == BattleDialogModelEffect::BattleDialogModelEffect_Light)
            {
                PublishGLBattleEffectLight* effectLight = new PublishGLBattleEffectLight(_glScene, dynamic_cast<BattleDialogModelEffectLight*>(effect));
                connect(effectLight, &PublishGLBattleEffectAnimated::updateWidget, renderer, &PublishGLRenderer::updateWidget);
                effectToken = effectLight;
            }
            else
            {
                effectToken = new PublishGLBattleEffect(_glScene, effect);
            }
            effectToken->prepareObjectsGL();
            connect(effectToken, &PublishGLBattleObject::changed, renderer, &PublishGLRenderer::updateWidget);
            _effectTokenHash.insert(effect, effectToken);
        }
    }

    createPartyTokenGL();

    _playerInitialized = true;

    resolveCampaign();
    if(_campaign)
    {
        bool showHealthBars = showHealthBarInPlayer(_campaign->getTokenHealthBarMode());
        QHashIterator<BattleDialogModelCombatant*, PublishGLBattleToken*> i(_combatantTokenHash);
        while(i.hasNext())
        {
            i.next();
            if(i.value())
                i.value()->setHealthBarEnabled(showHealthBars);
        }
        connect(_campaign, &Campaign::tokenHealthBarModeChanged, this, &LayerTokens::glHealthBarVisibilityChanged, Qt::QueuedConnection);
    }

    Layer::playerGLInitialize(renderer, scene);
}

void LayerTokens::playerGLUninitialize()
{
    if(_campaign)
        disconnect(_campaign, &Campaign::tokenHealthBarModeChanged, this, &LayerTokens::glHealthBarVisibilityChanged);

    _playerInitialized = false;
    cleanupPlayer();
}

void LayerTokens::playerGLPaint(QOpenGLFunctions* functions, GLint defaultModelMatrix, const GLfloat* projectionMatrix)
{
    Q_UNUSED(defaultModelMatrix);

    if(!_model)
        return;

    DMH_DEBUG_OPENGL_PAINTGL();

    QMatrix4x4 localMatrix;

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBA);
    functions->glUseProgram(_shaderProgramRGBA);
    //functions->glUniform1f(_shaderAlphaRGBA, _opacityReference);
    DMH_DEBUG_OPENGL_glUniformMatrix4fv4(_shaderProjectionMatrixRGBA, 1, GL_FALSE, projectionMatrix);
    functions->glUniformMatrix4fv(_shaderProjectionMatrixRGBA, 1, GL_FALSE, projectionMatrix);
    functions->glActiveTexture(GL_TEXTURE0); // activate the texture unit first before binding texture

    // Draw Effects first
    if(_model->getShowEffects())
    {
        foreach(BattleDialogModelEffect* effect, _effects)
        {
            if((effect) && (effect->getEffectVisible()))
            {
                PublishGLBattleEffect* effectToken = _effectTokenHash.value(effect);
                if(effectToken)
                {
                    if(!effectToken->hasCustomShaders())
                    {
                        localMatrix = effectToken->getMatrix();
                        localMatrix.translate(_position.x(), _position.y());
                        DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, localMatrix.constData(), localMatrix);
                        functions->glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, localMatrix.constData());
                        DMH_DEBUG_OPENGL_glUniform1f(_shaderAlphaRGBA, effectToken->getEffectAlpha() * _opacityReference);
                        functions->glUniform1f(_shaderAlphaRGBA, effectToken->getEffectAlpha() * _opacityReference);
                    }
                    effectToken->paintGL(functions, projectionMatrix);
                    if(effectToken->hasCustomShaders())
                    {
                        DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGBA);
                        functions->glUseProgram(_shaderProgramRGBA);
                    }
                }
            }
        }
    }

    // Draw the combatants
    foreach(BattleDialogModelCombatant* combatant, _combatants)
    {
        PublishGLBattleToken* combatantToken = _combatantTokenHash.value(combatant);
        if((combatant) && (combatantToken))
        {
            if((combatantToken->isPC()) || ((combatant->getKnown()) &&
                                            (combatant->getShown()) &&
                                            ((_model->getShowDead()) || (!RuleHealth::combatantIsDead(combatant))) &&
                                            ((_model->getShowAlive()) || (RuleHealth::combatantIsDead(combatant)))))
            {
                localMatrix = combatantToken->getMatrix();
                localMatrix.translate(_position.x(), _position.y());
                DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, localMatrix.constData(), localMatrix);
                functions->glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, localMatrix.constData());
                DMH_DEBUG_OPENGL_glUniform1f(_shaderAlphaRGBA, _opacityReference);
                functions->glUniform1f(_shaderAlphaRGBA, _opacityReference);
                combatantToken->paintGL(functions, projectionMatrix);
                combatantToken->paintEffects(_shaderModelMatrixRGBA);

                emit postCombatantDrawGL(functions, combatant, combatantToken);
            }
        }
    }

    // Draw the party icon
    if(_recreatePartyToken)
        createPartyTokenGL();

    if((_partyToken) && (_showParty))
    {
        DMH_DEBUG_OPENGL_glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, _partyToken->getMatrixData(), _partyToken->getMatrix());
        functions->glUniformMatrix4fv(_shaderModelMatrixRGBA, 1, GL_FALSE, _partyToken->getMatrixData());
        DMH_DEBUG_OPENGL_glUniform1f(_shaderAlphaRGBA, _opacityReference);
        functions->glUniform1f(_shaderAlphaRGBA, _opacityReference);
        _partyToken->paintGL(functions, projectionMatrix);
    }

    DMH_DEBUG_OPENGL_glUseProgram(_shaderProgramRGB);
    functions->glUseProgram(_shaderProgramRGB);
}

void LayerTokens::playerGLResize(int w, int h)
{
    Q_UNUSED(w);
    Q_UNUSED(h);
}

bool LayerTokens::playerIsInitialized()
{
    return _playerInitialized;
}

void LayerTokens::initialize(const QSize& sceneSize)
{
    Q_UNUSED(sceneSize);
}

void LayerTokens::uninitialize()
{
}

void LayerTokens::setScale(int scale)
{
    if(_scale == scale)
        return;

    _scale = scale;

    // Trigger each combatant to be rescaled
    qreal scaleFactor;
    foreach(BattleDialogModelCombatant* combatant, _combatants)
    {
        if(combatant)
        {
            PublishGLBattleToken* combatantToken = _combatantTokenHash.value(combatant);
            if(combatantToken)
                combatantToken->combatantMoved();

            QGraphicsPixmapItem* combatantIcon = _combatantIconHash.value(combatant);
            if(combatantIcon)
            {
                scaleFactor = (static_cast<qreal>(scale-2)) * combatant->getSizeFactor() / static_cast<qreal>(qMax(combatantIcon->pixmap().width(), combatantIcon->pixmap().height()));
                combatantIcon->setScale(scaleFactor);
            }
        }
    }

    // Trigger each effect to be rescaled
    foreach(BattleDialogModelEffect* effect, _effects)
    {
        BattleDialogModelEffect* effectKey = findEffectKey(effect);
        if(effectKey)
        {
            PublishGLBattleEffect* effectToken = _effectTokenHash.value(effect);
            if(effectToken)
                effectToken->effectMoved();

            effectChanged(effectKey);
        }
    }

    // The party icon scales like the other tokens of this layer
    applyPartyItemScale();
    updatePartyTokenPosition();
}

void LayerTokens::setModel(BattleDialogModel* model)
{
    if((_model) || (!model))
        return;

    _model = model;
    connect(_model, &BattleDialogModel::showEffectsChanged, this, &LayerTokens::effectVisibilityChanged);
    connect(_model, &BattleDialogModel::showAliveChanged, this, &LayerTokens::aliveVisibilityChanged);
    connect(_model, &BattleDialogModel::showDeadChanged, this, &LayerTokens::deadVisibilityChanged);
}

void LayerTokens::addCombatant(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    if(_combatants.contains(combatant))
        return;

    combatant->setLayer(this);
    if(RuleHealth* health = RuleHealth::forCombatant(combatant))
    {
        const QString key = health->resourceHealthKey(combatant);
        if(!key.isEmpty())
        {
            if(!combatant->hasOverride(key) && combatant->getCombatantType() == DMHelper::CombatantType_Monster)
                health->rollInitial(combatant);
            combatant->clearOverride(QString::fromLatin1(BattleDialogModelCombatant::DMH_KEY_HEALTH));
        }
    }
    _combatants.append(combatant);
    _model->appendCombatantToList(combatant);
    connect(combatant, &BattleDialogModelObject::linkChanged, this, &LayerTokens::linkedObjectChanged);
    connect(combatant, &BattleDialogModelCombatant::dirty, this, &LayerTokens::dirty);
    connect(combatant, &BattleDialogModelEffect::objectMoved, this, &LayerTokens::combatantMoved);
    connect(combatant, &BattleDialogModelCombatant::conditionsChanged, this, &LayerTokens::combatantConditionChanged);
    connect(combatant, &BattleDialogModelCombatant::overrideChanged, this, &LayerTokens::combatantOverrideChanged);
    connect(this, &LayerTokens::objectRemoved, combatant, &BattleDialogModelObject::objectRemoved);

    // Wire HP-change signal for health bar refresh
    BattleDialogModelMonsterBase* monsterBase = qobject_cast<BattleDialogModelMonsterBase*>(combatant);
    if(monsterBase)
    {
        connect(monsterBase, &BattleDialogModelMonsterBase::dataChanged, this, [this](BattleDialogModelMonsterBase* mb) {
            refreshHealthBar(mb);
        });
    }
    else
    {
        BattleDialogModelCharacter* charCombatant = qobject_cast<BattleDialogModelCharacter*>(combatant);
        if(charCombatant && charCombatant->getCharacter())
        {
            connect(charCombatant->getCharacter(), &CampaignObjectBase::dirty, this, [this, combatant]() {
                refreshHealthBar(combatant);
            });
        }
    }

    if((getLayerScene()) && (getLayerScene()->getDMScene()))
    {
        QGraphicsPixmapItem* combatantItem = createCombatantIcon(getLayerScene()->getDMScene(), combatant);
        if(!combatantItem)
            return;

        combatantItem->setZValue(getIconOrder(DMHelper::CampaignType_BattleContentCombatant, _appliedOrder));
        combatantItem->setVisible(getLayerVisibleDM());
        combatantItem->setOpacity(combatant->getShown() ? _opacityReference : _opacityReference * 0.5);

        // Create health bar for this combatant
        BattleTokenHealthBar* healthBar = new BattleTokenHealthBar(combatant, combatantItem);
        _healthBarHash.insert(combatant, healthBar);
        healthBar->setVisible(_campaign ? showHealthBarInDM(_campaign->getTokenHealthBarMode()) : false);
        refreshHealthBar(combatant);
    }
}

void LayerTokens::removeCombatant(BattleDialogModelCombatant* combatant)
{
    if((!combatant) || (!_model))
        return;

    disconnect(combatant, &BattleDialogModelObject::linkChanged, this, &LayerTokens::linkedObjectChanged);
    disconnect(combatant, &BattleDialogModelCombatant::dirty, this, &LayerTokens::dirty);
    disconnect(combatant, &BattleDialogModelEffect::objectMoved, this, &LayerTokens::combatantMoved);
    disconnect(combatant, &BattleDialogModelCombatant::conditionsChanged, this, &LayerTokens::combatantConditionChanged);
    disconnect(combatant, &BattleDialogModelCombatant::overrideChanged, this, &LayerTokens::combatantOverrideChanged);
    disconnect(this, &LayerTokens::objectRemoved, combatant, &BattleDialogModelObject::objectRemoved);

    // Disconnect HP-change signal
    BattleDialogModelMonsterBase* monsterBase = qobject_cast<BattleDialogModelMonsterBase*>(combatant);
    if(monsterBase)
    {
        disconnect(monsterBase, &BattleDialogModelMonsterBase::dataChanged, this, nullptr);
    }
    else
    {
        BattleDialogModelCharacter* charCombatant = qobject_cast<BattleDialogModelCharacter*>(combatant);
        if(charCombatant && charCombatant->getCombatant())
            disconnect(charCombatant->getCombatant(), &CampaignObjectBase::dirty, this, nullptr);
    }

    // Remove health bar (delete before the pixmap parent item to avoid double-free)
    BattleTokenHealthBar* healthBar = _healthBarHash.take(combatant);
    delete healthBar;

    if(!_combatants.removeOne(combatant))
        return;

    combatant->setLayer(nullptr);
    _model->removeCombatantFromList(combatant);
    emit objectRemoved(combatant);

    QGraphicsPixmapItem* combatantIcon = _combatantIconHash.take(combatant);
    if(combatantIcon)
    {
        QGraphicsScene* scene = combatantIcon->scene();
        if(scene)
            scene->removeItem(combatantIcon);

        delete combatantIcon;
    }

    PublishGLBattleToken* combatantToken = _combatantTokenHash.take(combatant);
    delete combatantToken;
}

bool LayerTokens::containsCombatant(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return false;

    return _combatants.contains(combatant);
}

QGraphicsItem* LayerTokens::getCombatantItem(BattleDialogModelCombatant* combatant)
{
    return findCombatantItem(combatant);
}

PublishGLBattleToken* LayerTokens::getCombatantToken(BattleDialogModelCombatant* combatant)
{
    return combatant ? _combatantTokenHash.value(combatant) : nullptr;
}

BattleDialogModelCombatant* LayerTokens::getCombatantFromItem(QGraphicsPixmapItem* item)
{
    return _combatantIconHash.key(item, nullptr);
}

void LayerTokens::addEffect(BattleDialogModelEffect* effect)
{
    if((!effect) || (!_model))
        return;

    if(_effects.contains(effect))
        return;

    effect->setLayer(this);
    _effects.append(effect);
    connect(effect, &BattleDialogModelEffect::effectChanged, this, &LayerTokens::effectChanged);
    connect(effect, &BattleDialogModelEffect::objectMoved, this, &LayerTokens::effectMoved);
    connect(this, &LayerTokens::objectRemoved, effect, &BattleDialogModelObject::objectRemoved);
    connect(effect, &BattleDialogModelObject::linkChanged, this, &LayerTokens::linkedObjectChanged);
    connect(effect, &BattleDialogModelEffect::dirty, this, &LayerTokens::dirty);
    _model->appendEffectToList(effect);

    effectReady(effect);
}

void LayerTokens::removeEffect(BattleDialogModelEffect* effect)
{
    if((!effect) || (!_model))
        return;

    disconnect(effect, &BattleDialogModelEffect::effectChanged, this, &LayerTokens::effectChanged);
    disconnect(effect, &BattleDialogModelEffect::objectMoved, this, &LayerTokens::effectMoved);
    disconnect(this, &LayerTokens::objectRemoved, effect, &BattleDialogModelObject::objectRemoved);
    disconnect(effect, &BattleDialogModelObject::linkChanged, this, &LayerTokens::linkedObjectChanged);

    if(!_effects.removeOne(effect))
        return;

    effect->setLayer(nullptr);

    _model->removeEffectFromList(effect);
    emit objectRemoved(effect);

    QList<Layer*> tokenLayers = _layerScene->getLayers(DMHelper::LayerType_Tokens);
    for(int i = 0; i < tokenLayers.count(); ++i)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(i));
        if(tokenLayer)
        {
            QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
            foreach(BattleDialogModelCombatant* combatant, combatants)
            {
                QGraphicsPixmapItem* combatantItem = dynamic_cast<QGraphicsPixmapItem*>(tokenLayer->getCombatantItem(combatant));
                if(combatantItem)
                    removeSpecificEffectFromItem(combatantItem, effect);
            }
        }
    }

    BattleDialogModelEffect* effectKey = findEffectKey(effect);
    if(!effectKey)
        return;

    QGraphicsItem* effectIcon = _effectIconHash.take(effectKey);
    if(effectIcon)
    {
        QGraphicsScene* scene = effectIcon->scene();
        if(scene)
            scene->removeItem(effectIcon);

        delete effectIcon;
    }

    PublishGLBattleEffect* effectToken = _effectTokenHash.take(effectKey);
    delete effectToken;
}

void LayerTokens::effectReady(BattleDialogModelEffect* effect)
{
    if((!effect) || (!getLayerScene()) || (!getLayerScene()->getDMScene()))
        return;

    QGraphicsItem* effectIcon = createEffectIcon(getLayerScene()->getDMScene(), effect);
    if(!effectIcon)
        return;

    effectIcon->setZValue(getIconOrder(DMHelper::CampaignType_BattleContentEffect, _appliedOrder));
    effectIcon->setVisible(getLayerVisibleDM() && _model->getShowEffects());
    effectIcon->setOpacity(_opacityReference);
    effectIcon->setPos(effect->getPosition() + _position);
}

bool LayerTokens::containsEffect(BattleDialogModelEffect* effect)
{
    if(!effect)
        return false;

    return _effects.contains(effect);
}

QGraphicsItem* LayerTokens::getEffectItem(BattleDialogModelEffect* effect)
{
    return findEffectItem(effect);
}

BattleDialogModelEffect* LayerTokens::getEffectFromItem(QGraphicsItem* item)
{
    return _effectIconHash.key(item, nullptr);
}

void LayerTokens::refreshEffects()
{
    foreach(BattleDialogModelEffect* effect, _effects)
    {
        effectMoved(effect);
    }
}

void LayerTokens::setParty(Party* party)
{
    QUuid newPartyId = party ? party->getID() : QUuid();
    if((_partyId == newPartyId) && ((party == nullptr) || (_partyAltIcon.isEmpty())))
        return;

    _partyId = newPartyId;
    _partyAltIcon = QString();
    _recreatePartyToken = true;
    updatePartyItem();
    requestRendererUpdate();
    emit partyChanged();
    emit dirty();
}

void LayerTokens::setPartyIcon(const QString& partyIcon)
{
    if((_partyAltIcon == partyIcon) && (_partyId.isNull()))
        return;

    _partyId = QUuid();
    _partyAltIcon = partyIcon;
    _recreatePartyToken = true;
    updatePartyItem();
    requestRendererUpdate();
    emit partyChanged();
    emit dirty();
}

QVariantMap LayerTokens::getSettingsState() const
{
    QVariantMap state;
    state.insert(QString::fromLatin1(SETTINGS_KEY_PARTY_ID), _partyId);
    state.insert(QString::fromLatin1(SETTINGS_KEY_PARTY_ICON), _partyAltIcon);
    state.insert(QString::fromLatin1(SETTINGS_KEY_SHOW_PARTY), _showParty);
    return state;
}

void LayerTokens::restoreSettingsState(const QVariantMap& state)
{
    if(!state.contains(QString::fromLatin1(SETTINGS_KEY_PARTY_ID)))
        return;

    const QUuid partyId = state.value(QString::fromLatin1(SETTINGS_KEY_PARTY_ID)).toUuid();
    const QString partyIcon = state.value(QString::fromLatin1(SETTINGS_KEY_PARTY_ICON)).toString();
    const bool showParty = state.value(QString::fromLatin1(SETTINGS_KEY_SHOW_PARTY)).toBool();
    if((_partyId == partyId) && (_partyAltIcon == partyIcon) && (_showParty == showParty))
        return;

    // As setParty / setPartyIcon / setShowParty do, all at once
    if((_partyId != partyId) || (_partyAltIcon != partyIcon))
        _recreatePartyToken = true;
    _partyId = partyId;
    _partyAltIcon = partyIcon;
    _showParty = showParty;
    updatePartyItem();
    requestRendererUpdate();
    emit partyChanged();
    emit dirty();
}

void LayerTokens::setShowParty(bool showParty)
{
    if(_showParty == showParty)
        return;

    _showParty = showParty;
    updatePartyItem();
    requestRendererUpdate();
    emit partyChanged();
    emit dirty();
}

void LayerTokens::setPartyPosition(const QPointF& position)
{
    if(_partyPosition == position)
        return;

    _partyPosition = position;

    if(_partyItem)
    {
        _movingPartyItem = true;
        _partyItem->setPos(getEffectivePartyPosition() + _position);
        _movingPartyItem = false;
    }

    updatePartyTokenPosition();
    emit dirty();
}

void LayerTokens::handlePartyItemMoved(const QPointF& pos)
{
    if(_movingPartyItem)
        return;

    _partyPosition = pos - _position;
    updatePartyTokenPosition();
    emit dirty();
}

void LayerTokens::updatePartyItem()
{
    QGraphicsScene* dmScene = getLayerScene() ? getLayerScene()->getDMScene() : nullptr;
    QPixmap partyPixmap = hasPartyIcon() ? getPartyPixmap() : QPixmap();
    if((!dmScene) || (partyPixmap.isNull()))
    {
        cleanupPartyItem();
        return;
    }

    if(!_partyItem)
    {
        _partyItem = new MapPartyIconItem();
        dmScene->addItem(_partyItem);
        _partyItem->setFlag(QGraphicsItem::ItemIsMovable, true);
        _partyItem->setFlag(QGraphicsItem::ItemIsSelectable, true);
        _partyItem->setZValue(getIconOrder(DMHelper::CampaignType_BattleContentCombatant, _appliedOrder));
        _partyItem->setOpacity(_opacityReference);
        connect(_partyItem, &MapPartyIconItem::positionChanged, this, &LayerTokens::handlePartyItemMoved);
    }

    _movingPartyItem = true;
    _partyItem->setPixmap(partyPixmap);
    _partyItem->setOffset(-static_cast<qreal>(partyPixmap.width()) / 2.0, -static_cast<qreal>(partyPixmap.height()) / 2.0);
    _partyItem->setPos(getEffectivePartyPosition() + _position);
    _movingPartyItem = false;

    _partyItem->setToolTip(QString("<b>") + (getParty() ? getParty()->getName() : QString("Party")) + QString("</b> (") + getName() + QString(")"));
    _partyItem->setVisible(getLayerVisibleDM() && _showParty);
    applyPartyItemScale();
}

void LayerTokens::applyPartyItemScale()
{
    if(!_partyItem)
        return;

    QPixmap partyPixmap = _partyItem->pixmap();
    if(partyPixmap.isNull())
        return;

    _partyItem->setScale(static_cast<qreal>(_scale - TOKEN_SCALE_BORDER) / static_cast<qreal>(qMax(partyPixmap.width(), partyPixmap.height())));
}

void LayerTokens::cleanupPartyItem()
{
    if(!_partyItem)
        return;

    disconnect(_partyItem, &MapPartyIconItem::positionChanged, this, &LayerTokens::handlePartyItemMoved);
    if(_partyItem->scene())
        _partyItem->scene()->removeItem(_partyItem);
    delete _partyItem;
    _partyItem = nullptr;
}

QPointF LayerTokens::getEffectivePartyPosition() const
{
    if((_partyPosition != DMHelper::INVALID_POINT) || (!_layerScene))
        return _partyPosition;

    // No position stored yet: start in the middle of the scene
    QSizeF sceneSize = _layerScene->sceneSize();
    return QPointF(sceneSize.width() / 2.0, sceneSize.height() / 2.0) - _position;
}

void LayerTokens::createPartyTokenGL()
{
    delete _partyToken;
    _partyToken = nullptr;
    _recreatePartyToken = false;

    if((!_glScene) || (!hasPartyIcon()))
        return;

    QImage partyImage = getPartyPixmap().toImage();
    if(partyImage.isNull())
        return;

    _partyToken = new PublishGLImage(partyImage);
    updatePartyTokenPosition();
}

void LayerTokens::updatePartyTokenPosition()
{
    if((!_partyToken) || (!_glScene))
        return;

    QSize imageSize = _partyToken->getImageSize();
    if(imageSize.isEmpty())
        return;

    // Only the token's matrix changes here, no GL calls are made
    QPointF worldPosition = PublishGLBattleObject::sceneToWorld(_glScene->getSceneRect(), getEffectivePartyPosition() + _position);
    _partyToken->setPositionScale(worldPosition, static_cast<float>(_scale - TOKEN_SCALE_BORDER) / static_cast<float>(qMax(imageSize.width(), imageSize.height())));
    requestRendererUpdate();
}

void LayerTokens::requestRendererUpdate()
{
    if((getLayerScene()) && (getLayerScene()->getRenderer()))
        emit getLayerScene()->getRenderer()->updateWidget();
}

void LayerTokens::handleCombatantSelected(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QGraphicsPixmapItem* item = _combatantIconHash.value(combatant);
    if(item)
        item->setSelected(combatant->getSelected());
}

void LayerTokens::combatantMoved(BattleDialogModelObject* object)
{
    if(!_layerScene)
        return;

    BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(object);
    if(!combatant)
        return;

    QGraphicsPixmapItem* combatantItem = _combatantIconHash.value(combatant);
    if(!combatantItem)
        return;

    PublishGLBattleToken* combatantToken = _combatantTokenHash.value(combatant);

    QList<Layer*> tokenLayers = _layerScene->getLayers(DMHelper::LayerType_Tokens);
    for(int i = 0; i < tokenLayers.count(); ++i)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(i));
        if(tokenLayer)
        {
            QList<BattleDialogModelEffect*> effects = tokenLayer->getEffects();
            foreach(BattleDialogModelEffect* effect, effects)
            {
                QGraphicsItem* effectItem = dynamic_cast<QGraphicsItem*>(tokenLayer->getEffectItem(effect));
                if(effectItem)
                {
                    QGraphicsItem* collisionEffect = effectItem;
                    foreach(QGraphicsItem* childEffect, effectItem->childItems())
                    {
                        if((childEffect) && (childEffect->data(BATTLE_DIALOG_MODEL_EFFECT_ROLE).toInt() == BattleDialogModelEffect::BattleDialogModelEffectRole_Area))
                            collisionEffect = childEffect;
                    }

                    if((!effect->getEffectActive()) || (!isItemInEffectArea(combatantItem, collisionEffect)))
                    {
                        removeSpecificEffectFromItem(combatantItem, effect);
                        removeEffectFromToken(combatantToken, effect);
                    }
                    else
                    {
                        applyEffectToItem(combatantItem, effect);
                        applyEffectToToken(combatantToken, effect);
                    }
                }
            }
        }
    }
}

void LayerTokens::combatantConditionChanged(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QGraphicsPixmapItem* item = _combatantIconHash.value(combatant);
    if(!item)
        return;

    QPixmap pix = generateCombatantPixmap(combatant);
    if(pix.isNull())
        return;

    item->setPixmap(pix);
    item->setOffset(-static_cast<qreal>(pix.width())/2.0, -static_cast<qreal>(pix.height())/2.0);
    applyCombatantTooltip(item, combatant);
}

void LayerTokens::combatantOverrideChanged(BattleDialogModelCombatant* combatant, const QString& key)
{
    if(!combatant)
        return;

    RuleHealth* health = RuleHealth::forCombatant(combatant);
    if((key == QLatin1String(BattleDialogModelCombatant::DMH_KEY_HEALTH)) ||
       (health && key == health->resourceHealthKey(combatant)))
    {
        refreshHealthBar(combatant);
        if(_model)
            applySingleCombatantVisibility(combatant, getLayerVisibleDM(), _model->getShowAlive(), _model->getShowDead());
        if(getLayerScene() && getLayerScene()->getRenderer())
            emit getLayerScene()->getRenderer()->updateWidget();
    }
    if(key != QLatin1String(BattleDialogModelCombatant::DMH_KEY_SIZE_CATEGORY))
        return;

    QGraphicsPixmapItem* item = _combatantIconHash.value(combatant);
    if(!item)
        return;

    const QPixmap pix = item->pixmap();
    if(pix.isNull())
        return;

    item->setScale((static_cast<qreal>(_scale-2)) * combatant->getSizeFactor() / static_cast<qreal>(qMax(pix.width(), pix.height())));
}

void LayerTokens::aliveVisibilityChanged(bool showAlive)
{
    if(!_model)
        return;

    applyCombatantVisibility(getLayerVisibleDM(), showAlive, _model->getShowDead());
}

void LayerTokens::deadVisibilityChanged(bool showDead)
{
    if(!_model)
        return;

    applyCombatantVisibility(getLayerVisibleDM(), _model->getShowAlive(), showDead);
}

void LayerTokens::effectChanged(BattleDialogModelEffect* effect)
{
    if((!effect) || (!_model) || (!_layerScene))
        return;

    BattleDialogModelEffect* keyEffect = findEffectKey(effect);
    if(keyEffect)
    {
        QGraphicsItem* graphicsItem = _effectIconHash.value(keyEffect);
        if(graphicsItem)
        {
            if(graphicsItem->scene())
                graphicsItem->scene()->removeItem(graphicsItem);
            delete graphicsItem;
            _effectIconHash.remove(keyEffect);
        }

        effectReady(effect);
    }

        // Remove current effect markers from all combatants
    QList<Layer*> tokenLayers = _layerScene->getLayers(DMHelper::LayerType_Tokens);
    for(int i = 0; i < tokenLayers.count(); ++i)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(i));
        if(tokenLayer)
        {
            QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
            foreach(BattleDialogModelCombatant* combatant, combatants)
            {
                QGraphicsPixmapItem* combatantItem = dynamic_cast<QGraphicsPixmapItem*>(tokenLayer->getCombatantItem(combatant));
                if(combatantItem)
                {
                    removeSpecificEffectFromItem(combatantItem, effect);
                    removeEffectFromToken(tokenLayer->getCombatantToken(combatant), effect);
                }
            }
        }
    }

    // Refresh the effect markers
    effectMoved(effect);
}

void LayerTokens::effectMoved(BattleDialogModelObject* object)
{
    if(!_layerScene)
        return;

    BattleDialogModelEffect* movedEffect = dynamic_cast<BattleDialogModelEffect*>(object);
    BattleDialogModelEffect* keyEffect = findEffectKey(movedEffect);
    if(!keyEffect)
        return;

    QGraphicsItem* effectItem = _effectIconHash.value(keyEffect);
    if(!effectItem)
        return;

    QGraphicsItem* collisionEffect = effectItem;
    foreach(QGraphicsItem* childEffect, effectItem->childItems())
    {
        if((childEffect) && (childEffect->data(BATTLE_DIALOG_MODEL_EFFECT_ROLE).toInt() == BattleDialogModelEffect::BattleDialogModelEffectRole_Area))
            collisionEffect = childEffect;
    }

    QList<Layer*> tokenLayers = _layerScene->getLayers(DMHelper::LayerType_Tokens);
    for(int i = 0; i < tokenLayers.count(); ++i)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(i));
        if(tokenLayer)
        {
            QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
            foreach(BattleDialogModelCombatant* combatant, combatants)
            {
                QGraphicsPixmapItem* combatantItem = dynamic_cast<QGraphicsPixmapItem*>(tokenLayer->getCombatantItem(combatant));
                if(combatantItem)
                {
                    if((!movedEffect->getEffectActive()) || (!isItemInEffectArea(combatantItem, collisionEffect)))
                    {
                        removeSpecificEffectFromItem(combatantItem, movedEffect);
                        removeEffectFromToken(tokenLayer->getCombatantToken(combatant), movedEffect);
                    }
                    else
                    {
                        applyEffectToItem(combatantItem, movedEffect);
                        applyEffectToToken(tokenLayer->getCombatantToken(combatant), movedEffect);
                    }
                }
            }
        }
    }
}

void LayerTokens::effectVisibilityChanged(bool showEffects)
{
    if(!_model)
        return;

    applyEffectVisibility(getLayerVisibleDM() && showEffects);
}

void LayerTokens::linkedObjectChanged(BattleDialogModelObject* object, BattleDialogModelObject* previousLink)
{
    if(!object)
        return;

    if(object->getLinkedObject())
    {
        connect(object->getLinkedObject(), &BattleDialogModelObject::objectMovedDelta, object, &BattleDialogModelObject::parentMoved);
        connect(object, &BattleDialogModelObject::objectMoved, this, &LayerTokens::linkedObjectMoved);
    }
    else
    {
        disconnect(previousLink, &BattleDialogModelObject::objectMovedDelta, object, &BattleDialogModelObject::parentMoved);
        disconnect(object, &BattleDialogModelObject::objectMoved, this, &LayerTokens::linkedObjectMoved);
    }
}

void LayerTokens::linkedObjectMoved(BattleDialogModelObject* object)
{
    if(!object)
        return;

    QGraphicsItem* objectItem = findGraphicsItem(object);
    if((!objectItem) || (objectItem->pos() == object->getPosition()))
        return;

    objectItem->setPos(object->getPosition());
}

void LayerTokens::internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport)
{
    if(hasPartyIcon())
    {
        if(!_partyId.isNull())
            element.setAttribute("party", _partyId.toString());
        else
            element.setAttribute("partyalticon", _partyAltIcon);
        if(_showParty != DEFAULT_SHOW_PARTY)
            element.setAttribute("showparty", _showParty);
        if(_partyPosition != DMHelper::INVALID_POINT)
        {
            element.setAttribute("partyX", _partyPosition.x());
            element.setAttribute("partyY", _partyPosition.y());
        }
    }

    if(_combatants.count() > 0)
    {
        QDomElement combatantsElement = doc.createElement("combatants");
        foreach(BattleDialogModelCombatant* combatant, _combatants)
        {
            if(combatant)
                combatant->outputXML(doc, combatantsElement, targetDirectory, isExport);
        }
        element.appendChild(combatantsElement);
    }

    if(_effects.count() > 0)
    {
        QDomElement effectsElement = doc.createElement("effects");
        foreach(BattleDialogModelEffect* effect, _effects)
        {
            if(effect)
                effect->outputXML(doc, effectsElement, targetDirectory, isExport);
        }
        element.appendChild(effectsElement);
    }

    Layer::internalOutputXML(doc, element, targetDirectory, isExport);
}

void LayerTokens::cleanupDM()
{
    // Delete health bars before their pixmap parents to avoid double-free
    qDeleteAll(_healthBarHash);
    _healthBarHash.clear();

    if(_campaign)
    {
        disconnect(_campaign, &Campaign::tokenHealthBarModeChanged, this, &LayerTokens::healthBarVisibilityChanged);
        _campaign = nullptr;
    }

    QList<QGraphicsPixmapItem*> combatantItems = _combatantIconHash.values();
    for(QGraphicsPixmapItem* pixmapItem : std::as_const(combatantItems))
    {
        if((pixmapItem) && (pixmapItem->scene()))
            pixmapItem->scene()->removeItem(pixmapItem);

        delete pixmapItem;
    }
    _combatantIconHash.clear();

    QList<QGraphicsItem*> effectItems = _effectIconHash.values();
    for(QGraphicsItem* graphicsItem : std::as_const(effectItems))
    {
        if((graphicsItem) && (graphicsItem->scene()))
            graphicsItem->scene()->removeItem(graphicsItem);

        delete graphicsItem;
    }
    _effectIconHash.clear();

    cleanupPartyItem();
}

QGraphicsPixmapItem* LayerTokens::createCombatantIcon(QGraphicsScene* scene, BattleDialogModelCombatant* combatant)
{
    if((!combatant) || (_combatantIconHash.contains(combatant)) || (!_model))
        return nullptr;

    if((_model->getCombatantTokenType() == DMHelper::CombatantTokenType_None) ||
       ((_model->getCombatantTokenType() == DMHelper::CombatantTokenType_CharactersOnly) && (combatant->getCombatantType() != DMHelper::CombatantType_Character)) ||
       ((_model->getCombatantTokenType() == DMHelper::CombatantTokenType_MonstersOnly) && (combatant->getCombatantType() != DMHelper::CombatantType_Monster)))
        return nullptr;

    QPixmap pix = generateCombatantPixmap(combatant);
    if(pix.isNull())
        return nullptr;

    QGraphicsPixmapItem* pixmapItem = new UnselectedPixmap(pix, combatant);
    scene->addItem(pixmapItem);
    pixmapItem->setFlag(QGraphicsItem::ItemIsMovable, true);
    pixmapItem->setFlag(QGraphicsItem::ItemIsSelectable, true);
    pixmapItem->setPos(combatant->getPosition() + _position);
    pixmapItem->setRotation(combatant->getRotation());
    pixmapItem->setOffset(-static_cast<qreal>(pix.width())/2.0, -static_cast<qreal>(pix.height())/2.0);
    qreal sizeFactor = combatant->getSizeFactor();
    qreal scaleFactor = (static_cast<qreal>(_scale-2)) * sizeFactor / static_cast<qreal>(qMax(pix.width(), pix.height()));
    pixmapItem->setScale(scaleFactor);
    if(!combatant->getKnown())
        pixmapItem->setGraphicsEffect(new LayerTokensDarkenEffect());
    pixmapItem->setOpacity(combatant->getShown() ? 1.0 : 0.5);
    applyCombatantTooltip(pixmapItem, combatant);

    qreal gridSize = (static_cast<qreal>(_scale)) / scaleFactor;
    qreal gridOffset = gridSize * static_cast<qreal>(sizeFactor) / 2.0;
    QGraphicsRectItem* rect = new QGraphicsRectItem(0, 0, gridSize * sizeFactor, gridSize * static_cast<qreal>(sizeFactor));
    rect->setPos(-gridOffset, -gridOffset);
    rect->setParentItem(pixmapItem);
    rect->setVisible(false);

    _combatantIconHash.insert(combatant, pixmapItem);
    connect(combatant, &BattleDialogModelCombatant::combatantSelected, this, &LayerTokens::handleCombatantSelected);

    return pixmapItem;
}

QGraphicsItem* LayerTokens::createEffectIcon(QGraphicsScene* scene, BattleDialogModelEffect* effect)
{
    if((!effect) || (!scene))
        return nullptr;

    QGraphicsItem* result = nullptr;

    if(effect->children().count() == 1)
        result = addSpellEffect(scene, effect);

    if(!result)
        result = addEffectShape(scene, effect);

    if(result)
        effectMoved(effect);

    return result;
}

QGraphicsItem* LayerTokens::addEffectShape(QGraphicsScene* scene, BattleDialogModelEffect* effect)
{
    if((!_model) || (!scene) || (!effect) || (_effectIconHash.contains(effect)))
        return nullptr;

    QGraphicsItem* shape = effect->createEffectShape(_scale);
    if(shape)
    {
        shape->setPos(effect->getPosition() + _position);
        shape->setToolTip(QString("<b>") + effect->getName() + QString("</b> (") + getName() + QString(")"));
        scene->addItem(shape);
        _effectIconHash.insert(effect, shape);
    }

    return shape;
}

QGraphicsItem* LayerTokens::addSpellEffect(QGraphicsScene* scene, BattleDialogModelEffect* effect)
{
    if((!_model) || (!effect))
        return nullptr;

    QList<CampaignObjectBase*> childEffects = effect->getChildObjects();
    if(childEffects.count() != 1)
    {
        qDebug() << "[LayerTokens] ERROR: cannot add spell effect because it does not have exactly one child object!";
        return nullptr;
    }

    BattleDialogModelEffectObject* tokenEffect = dynamic_cast<BattleDialogModelEffectObject*>(childEffects.at(0));
    if(!tokenEffect)
    {
        qDebug() << "[LayerTokens] ERROR: cannot add spell effect because it's child is not an effect!";
        return nullptr;
    }

    QGraphicsPixmapItem* tokenItem = dynamic_cast<QGraphicsPixmapItem*>(addEffectShape(scene, tokenEffect));
    if(!tokenItem)
    {
        qDebug() << "[LayerTokens] ERROR: unable to add the spell effect's token object to the scene!";
        return nullptr;
    }

    QGraphicsItem* effectItem = effect->createEffectShape(1.0);
    if(!effectItem)
    {
        qDebug() << "[LayerTokens] ERROR: unable to create the spell effect's basic shape!";
        return nullptr;
    }

    if((effect->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Cone) ||
       (effect->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Line))
    {
        tokenItem->setOffset(QPointF(-tokenItem->boundingRect().width() / 2.0, 0.0));
    }
    else if(effect->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Cube)
    {
        tokenItem->setOffset(QPointF(0.0, 0.0));
    }

    if(effect->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Radius)
    {
        tokenItem->setOffset(QPointF(-tokenItem->boundingRect().width() / 2.0,
                                     -tokenItem->boundingRect().height() / 2.0));
        effectItem->setScale(1.0 / (2.0 * tokenEffect->getImageScaleFactor()));
    }
    else
    {
        effectItem->setScale(1.0 / tokenEffect->getImageScaleFactor());
    }

    effectItem->setParentItem(tokenItem);
    effectItem->setFlag(QGraphicsItem::ItemIsSelectable, false);
    effectItem->setFlag(QGraphicsItem::ItemIsMovable, false);
    effectItem->setFlag(QGraphicsItem::ItemStacksBehindParent, true);
    effectItem->setData(BATTLE_DIALOG_MODEL_EFFECT_ROLE, BattleDialogModelEffect::BattleDialogModelEffectRole_Area);
    effectItem->setPos(QPointF(0.0, 0.0));

    return tokenItem;
}

QGraphicsItem* LayerTokens::findCombatantItem(BattleDialogModelCombatant* combatant)
{
    return combatant ? _combatantIconHash.value(combatant) : nullptr;
}

BattleDialogModelEffect* LayerTokens::findEffectKey(BattleDialogModelEffect* effect)
{
    if(!effect)
        return nullptr;

    QList<CampaignObjectBase*> childObjects = effect->getChildObjects();
    if(childObjects.count() == 1)
        return dynamic_cast<BattleDialogModelEffect*>(childObjects.at(0));
    else
        return effect;
}

QGraphicsItem* LayerTokens::findEffectItem(BattleDialogModelEffect* effect)
{
    if(!effect)
        return nullptr;

    BattleDialogModelEffect* effectKey = findEffectKey(effect);

    return effectKey ? _effectIconHash.value(effectKey) : nullptr;
}

QGraphicsItem* LayerTokens::findGraphicsItem(BattleDialogModelObject* object)
{
    if(!object)
        return nullptr;

    QGraphicsItem* combatantItem = findCombatantItem(dynamic_cast<BattleDialogModelCombatant*>(object));
    if(combatantItem)
        return combatantItem;

    return findEffectItem(dynamic_cast<BattleDialogModelEffect*>(object));
}

qreal LayerTokens::getTotalScale(QGraphicsItem& item)
{
    qreal result = item.scale();

    QGraphicsItem* parentItem = item.parentItem();
    while(parentItem)
    {
        result *= parentItem->scale();
        parentItem = parentItem->parentItem();
    }

    return result;
}

bool LayerTokens::isItemInEffect(QGraphicsPixmapItem* item, QGraphicsItem* effect)
{
    if((!item) || (!effect))
        return false;

    QGraphicsItem* collisionEffect = effect;
    foreach(QGraphicsItem* childEffect, effect->childItems())
    {
        if(childEffect->data(BATTLE_DIALOG_MODEL_EFFECT_ROLE).toInt() == BattleDialogModelEffect::BattleDialogModelEffectRole_Area)
            collisionEffect = childEffect;
    }

    return isItemInEffectArea(item, collisionEffect);
}

bool LayerTokens::isItemInEffectArea(QGraphicsPixmapItem* item, QGraphicsItem* collisionEffect)
{
    if((!item) || (!collisionEffect))
        return false;

    if(item->childItems().count() > 0)
    {
        foreach(QGraphicsItem* childItem, item->childItems())
        {
            if((childItem) && (childItem->data(BATTLE_CONTENT_CHILD_INDEX).toInt() == BattleDialogItemChild_Area))
                return childItem->collidesWithItem(collisionEffect);
        }
    }

    return item->collidesWithItem(collisionEffect);
}

void LayerTokens::removeSpecificEffectFromItem(QGraphicsPixmapItem* item, BattleDialogModelEffect* effect)
{
    if((!item) || (!effect))
        return;

    qulonglong effectId = reinterpret_cast<qulonglong>(effect);

    foreach(QGraphicsItem* childItem, item->childItems())
    {
        if((childItem) &&
           (childItem->data(BATTLE_CONTENT_CHILD_INDEX).toInt() == BattleDialogItemChild_AreaEffect) &&
           (childItem->data(BATTLE_CONTENT_CHILD_ID).toULongLong() == effectId))
        {
            childItem->setParentItem(nullptr);
            delete childItem;
        }
    }
}

void LayerTokens::applyEffectToItem(QGraphicsPixmapItem* item, BattleDialogModelEffect* effect)
{
    if((!item) || (!effect))
        return;

    qulonglong effectId = reinterpret_cast<qulonglong>(effect);

    foreach(QGraphicsItem* childItem, item->childItems())
    {
        if((childItem) &&
           (childItem->data(BATTLE_CONTENT_CHILD_INDEX).toInt() == BattleDialogItemChild_AreaEffect) &&
           (childItem->data(BATTLE_CONTENT_CHILD_ID).toULongLong() == effectId))
        {
            // This effect is already applied to this object
            return;
        }
    }

    QColor ellipseColor = effect->getColor();
    if(!ellipseColor.isValid())
        return;

    QRect itemRect = item->boundingRect().toRect();
    int maxSize = qMax(itemRect.width(), itemRect.height());

    QGraphicsEllipseItem* effectItem = new QGraphicsEllipseItem(-maxSize/2, -maxSize/2, maxSize, maxSize);
    effectItem->setPen(QPen(ellipseColor, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    ellipseColor.setAlpha(128);
    effectItem->setBrush(QBrush(ellipseColor));
    effectItem->setData(BATTLE_CONTENT_CHILD_INDEX, BattleDialogItemChild_AreaEffect);
    effectItem->setData(BATTLE_CONTENT_CHILD_ID, effectId);
    effectItem->setParentItem(item);
}

void LayerTokens::applyEffectToToken(PublishGLBattleToken* token, BattleDialogModelEffect* effect)
{
    if((!token) || (!effect))
        return;

    // Don't re-add the effect to the token
    if(token->hasEffectHighlight(effect))
        return;

    token->addEffectHighlight(effect);
}

void LayerTokens::removeEffectFromToken(PublishGLBattleToken* token, BattleDialogModelEffect* effect)
{
    if((!token) || (!effect))
        return;

    token->removeEffectHighlight(effect);
}

QPixmap LayerTokens::generateCombatantPixmap(BattleDialogModelCombatant* combatant)
{
    if((!combatant) || (!_model))
        return QPixmap();

    QPixmap result = combatant->getIconPixmap(DMHelper::PixmapSize_Battle);
    if(RuleHealth::combatantIsUnconscious(combatant))
    {
        QImage originalImage = result.toImage();
        QImage grayscaleImage = originalImage.convertToFormat(QImage::Format_Grayscale8);
        result = QPixmap::fromImage(grayscaleImage);
    }

    applySingleCombatantVisibility(combatant, getLayerVisibleDM(), _model->getShowAlive(), _model->getShowDead());

    if(Conditions::activeConditions())
        Conditions::activeConditions()->drawConditions(&result, combatant->getConditionList());

    return result;
}

void LayerTokens::applyCombatantTooltip(QGraphicsItem* item, BattleDialogModelCombatant* combatant)
{
    if((!item) || (!combatant))
        return;

    QString itemTooltip = QString("<b>") + combatant->getName() + QString("</b> (") + getName() + QString(")");
    QStringList conditionString = Conditions::getConditionStrings(combatant->getConditionList());
    if(conditionString.count() > 0)
        itemTooltip += QString("<p>") + conditionString.join(QString("<br/>"));

    item->setToolTip(itemTooltip);
}

void LayerTokens::applyCombatantVisibility(bool layerVisible, bool aliveVisible, bool deadVisible)
{

    foreach(BattleDialogModelCombatant* combatant, _combatants)
    {
        applySingleCombatantVisibility(combatant, layerVisible, aliveVisible, deadVisible);
    }
}

void LayerTokens::applySingleCombatantVisibility(BattleDialogModelCombatant* combatant, bool layerVisible, bool aliveVisible, bool deadVisible)
{
    if(!combatant)
        return;

    QGraphicsPixmapItem* pixmapItem = _combatantIconHash.value(combatant);
    if(!pixmapItem)
        return;

    bool combatantVisible = layerVisible && (((!RuleHealth::combatantIsDead(combatant)) || (combatant->getCombatantType() == DMHelper::CombatantType_Character)) ? aliveVisible : deadVisible);
    pixmapItem->setVisible(combatantVisible);
}

void LayerTokens::applyEffectVisibility(bool visible)
{
    foreach(QGraphicsItem* graphicsItem, _effectIconHash)
    {
        if(graphicsItem)
            graphicsItem->setVisible(visible);
    }
}

void LayerTokens::cleanupPlayer()
{
    qDeleteAll(_combatantTokenHash);
    _combatantTokenHash.clear();

    qDeleteAll(_effectTokenHash);
    _effectTokenHash.clear();

    delete _partyToken;
    _partyToken = nullptr;
    _recreatePartyToken = false;

    _glScene = nullptr;
}

qreal LayerTokens::getIconOrder(int iconType, qreal order)
{
    return (iconType == DMHelper::CampaignType_BattleContentEffect) ? order - 0.5 : order;
}

void LayerTokens::resolveCampaign()
{
    if(_campaign)
        return;

    if(!getLayerScene())
        return;

    _campaign = dynamic_cast<Campaign*>(getLayerScene()->getParentByType(DMHelper::CampaignType_Campaign));
}

void LayerTokens::refreshHealthBar(BattleDialogModelCombatant* combatant)
{
    BattleTokenHealthBar* bar = _healthBarHash.value(combatant, nullptr);
    if(bar)
        bar->update();
    if(combatant && combatant->getCombatantType() == DMHelper::CombatantType_Character)
        combatantConditionChanged(combatant);
}

void LayerTokens::healthBarVisibilityChanged(int mode)
{
    bool visible = showHealthBarInDM(mode);
    QHashIterator<BattleDialogModelCombatant*, BattleTokenHealthBar*> i(_healthBarHash);
    while(i.hasNext())
    {
        i.next();
        if(i.value())
            i.value()->setVisible(visible);
    }
}

void LayerTokens::glHealthBarVisibilityChanged(int mode)
{
    bool show = showHealthBarInPlayer(mode);
    QHashIterator<BattleDialogModelCombatant*, PublishGLBattleToken*> i(_combatantTokenHash);
    while(i.hasNext())
    {
        i.next();
        if(i.value())
            i.value()->setHealthBarEnabled(show);
    }
}
