#include "layerreference.h"
#include "campaign.h"
#include "map.h"
#include "encounterbattle.h"
#include "battledialogmodel.h"
#include <QGraphicsItem>
#include <QPainter>
#include <QDebug>

LayerReference::LayerReference(CampaignObjectBase* referenceObject, Layer* referenceLayer, int order, QObject *parent) :
    Layer{QString(), order, parent},
    _referenceObject(referenceObject),
    _referenceObjectId(),
    _referenceLayer(nullptr),
    _referenceLayerId(),
    _dmMirror(nullptr),
    _dmSharedItem(false),
    _resolving(false)
{
    setReferenceLayer(referenceLayer);
}

LayerReference::~LayerReference()
{
    releaseDMMirror();
    setReferenceLayer(nullptr); // make sure no further destroy messages are propagated
}

void LayerReference::inputXML(const QDomElement &element, bool isImport)
{
    Q_UNUSED(isImport);

    _referenceObjectId = QUuid(element.attribute("objectId"));
    _referenceLayerId = QUuid(element.attribute("layerId"));

    Layer::inputXML(element, isImport);
}

void LayerReference::postProcessXML(Campaign* campaign, const QDomElement &element, bool isImport)
{
    Q_UNUSED(element);
    Q_UNUSED(isImport);

    if(!campaign)
        return;

    // Entries are post-processed in file order: a battle that comes before the entry it refers to finds that entry's
    // layers missing, so the campaign tries again once every entry is read
    if((!resolveReference(campaign, false)) && (hasUnresolvedReference()))
        campaign->addUnresolvedLayerReference(this);
}

bool LayerReference::hasUnresolvedReference() const
{
    return (!_referenceLayer) && (!_referenceObjectId.isNull()) && (!_referenceLayerId.isNull());
}

bool LayerReference::resolveReference(Campaign* campaign, bool reportFailure)
{
    if(!campaign)
        return false;

    if(!_referenceObject)
    {
        if(_referenceObjectId.isNull())
        {
            qDebug() << "[LayerReference] Reference Object and Object ID null for object " << getID().toString();
            return false;
        }

        _referenceObject = campaign->getObjectById(_referenceObjectId);
        if(!_referenceObject)
        {
            qDebug() << "[LayerReference] Not able to find reference object " << _referenceObjectId << " for object " << getID().toString();
            return false;
        }
    }

    if(!_referenceLayer)
    {
        if(_referenceLayerId.isNull())
        {
            qDebug() << "[LayerReference] Reference Layer and Layer ID null for object " << getID().toString();
            return false;
        }

        if(_referenceObject->getObjectType() == DMHelper::CampaignType_Map)
        {
            Map* map = dynamic_cast<Map*>(_referenceObject);
            if(map)
                setReferenceLayer(map->getLayerScene().findLayer(_referenceLayerId));
        }
        else if(_referenceObject->getObjectType() == DMHelper::CampaignType_Battle)
        {
            EncounterBattle* battle = dynamic_cast<EncounterBattle*>(_referenceObject);
            if((battle) && (battle->getBattleDialogModel()))
                setReferenceLayer(battle->getBattleDialogModel()->getLayerScene().findLayer(_referenceLayerId));
        }
        else
        {
            qDebug() << "[LayerReference] Unexpected type of reference object " << _referenceObjectId << " for object " << getID().toString();
            return false;
        }

        if(!_referenceLayer)
        {
            if(reportFailure)
                qDebug() << "[LayerReference] Not able to find reference layer " << _referenceLayerId << " for object " << getID().toString() << " in reference object " << _referenceObjectId;
            return false;
        }
    }

    // A reference to a reference that is resolved late too: resolve that one first, so its position and size are set
    LayerReference* targetReference = dynamic_cast<LayerReference*>(_referenceLayer);
    if((targetReference) && (!_resolving) && (targetReference->hasUnresolvedReference()))
    {
        _resolving = true;
        targetReference->resolveReference(campaign, reportFailure);
        _resolving = false;
    }

    copyReferenceValues();
    return true;
}

QRectF LayerReference::boundingRect() const
{
    return _referenceLayer ? _referenceLayer->boundingRect() : QRectF();
}

QString LayerReference::getName() const
{
    return _referenceLayer ? _referenceLayer->getName() : QString();
}

QImage LayerReference::getLayerIcon() const
{
    QImage linkImage = resourceIcon(QString(":/img/data/icon_linkglow.png"));

    if(!_referenceLayer)
        return linkImage;

    QImage layerIcon = _referenceLayer->getLayerIcon().scaled(linkImage.size());
    QPainter p;
    p.begin(&layerIcon);
        p.drawImage(0, 0, linkImage);
    p.end();

    return layerIcon;
}

bool LayerReference::defaultShader() const
{
    return _referenceLayer ? _referenceLayer->defaultShader() : true;
}

DMHelper::LayerType LayerReference::getType() const
{
    return DMHelper::LayerType_Reference;
}

DMHelper::LayerType LayerReference::getFinalType() const
{
    return getReferencedType();
}

Layer* LayerReference::getFinalLayer()
{
    return getReferenceLayer();
}

Layer* LayerReference::clone() const
{
    LayerReference* newLayer = new LayerReference(_referenceObject, _referenceLayer, _order);

    copyBaseValues(newLayer);
    newLayer->_referenceObjectId = _referenceObjectId;
    newLayer->_referenceLayerId = _referenceLayerId;

    return newLayer;
}

void LayerReference::applyOrder(int order)
{
    // A mirror sits in this reference's own layer stack; a shared item takes the order of whichever stack set it last
    if(_dmMirror)
        _dmMirror->setZValue(order);
    else if(_referenceLayer)
        _referenceLayer->applyOrder(order);
}

void LayerReference::applyPosition(const QPoint& position)
{
    if(_referenceLayer)
        _referenceLayer->applyPosition(position);
}

void LayerReference::applySize(const QSize& size)
{
    if(_referenceLayer)
        _referenceLayer->applySize(size);
}

void LayerReference::applyLayerVisibleDM(bool layerVisible)
{
    if(_dmMirror)
        _dmMirror->setVisible(layerVisible);
    else if(_referenceLayer)
        _referenceLayer->applyLayerVisibleDM(layerVisible);
}

void LayerReference::applyLayerVisiblePlayer(bool layerVisible)
{
    if(_referenceLayer)
        _referenceLayer->applyLayerVisiblePlayer(layerVisible);
}

void LayerReference::applyOpacity(qreal opacity)
{
    if(_referenceLayer)
        _referenceLayer->applyOpacity(opacity);
}

DMHelper::LayerType LayerReference::getReferencedType() const
{
    return _referenceLayer ? _referenceLayer->getType() : DMHelper::LayerType_Unknown;
}

Layer* LayerReference::getReferenceLayer() const
{
    return _referenceLayer;
}

CampaignObjectBase* LayerReference::getReferenceObject() const
{
    return _referenceObject;
}

void LayerReference::replaceReferenceObject(CampaignObjectBase* oldObject, CampaignObjectBase* newObject)
{
    if((oldObject) && (_referenceObject == oldObject))
        _referenceObject = newObject;
}

void LayerReference::clearReference()
{
    releaseDMMirror();
    _dmSharedItem = false;
    disconnect(_referenceLayer, &Layer::layerDestroyed, this, &LayerReference::handleReferenceDestroyed);
    _referenceLayer = nullptr;
    _referenceObject = nullptr;
}

void LayerReference::dmInitialize(QGraphicsScene* scene)
{
    if(_referenceLayer)
    {
        // A mirror of its own where the layer type has one: the referenced layer's own DM item may be in use by the
        // referenced entry in the other pane, and taking it would blank that pane (K26)
        releaseDMMirror();
        _dmMirror = _referenceLayer->dmCreateMirror(scene);
        if(!_dmMirror)
        {
            _referenceLayer->dmInitialize(scene);
            _dmSharedItem = true;
        }
    }

    copyReferenceValues();

    Layer::dmInitialize(scene);
}

void LayerReference::dmUninitialize()
{
    releaseDMMirror();

    // Battles clean up before they are set up too: without this check, that first clean-up would take the layer's
    // item away from the referenced entry in the other pane
    if((_dmSharedItem) && (_referenceLayer))
        _referenceLayer->dmUninitialize();
    _dmSharedItem = false;
}

void LayerReference::releaseDMMirror()
{
    if(!_dmMirror)
        return;

    if(_referenceLayer)
        _referenceLayer->dmDestroyMirror(_dmMirror);
    _dmMirror = nullptr;
}

void LayerReference::dmUpdate()
{
    if(_referenceLayer)
        _referenceLayer->dmUpdate();
}

void LayerReference::playerGLInitialize(PublishGLRenderer* renderer, PublishGLScene* scene)
{
    if(_referenceLayer)
        _referenceLayer->playerGLInitialize(renderer, scene);

    Layer::playerGLInitialize(renderer, scene);
}

void LayerReference::playerGLUninitialize()
{
    if(_referenceLayer)
        _referenceLayer->playerGLUninitialize();
}

bool LayerReference::playerGLUpdate()
{
    return _referenceLayer ? _referenceLayer->playerGLUpdate() : false;
}

void LayerReference::playerGLPaint(QOpenGLFunctions* functions, GLint defaultModelMatrix, const GLfloat* projectionMatrix)
{
    DMH_DEBUG_OPENGL_PAINTGL();

    if(_referenceLayer)
        _referenceLayer->playerGLPaint(functions, defaultModelMatrix, projectionMatrix);
}

void LayerReference::playerGLResize(int w, int h)
{
    if(_referenceLayer)
        _referenceLayer->playerGLResize(w, h);
}

void LayerReference::playerSetShaders(unsigned int programRGB, int modelMatrixRGB, int projectionMatrixRGB, unsigned int programRGBA, int modelMatrixRGBA, int projectionMatrixRGBA, int alphaRGBA)
{
    if(_referenceLayer)
        _referenceLayer->playerSetShaders(programRGB, modelMatrixRGB, projectionMatrixRGB, programRGBA, modelMatrixRGBA, projectionMatrixRGBA, alphaRGBA);
}

bool LayerReference::playerIsInitialized()
{
    return _referenceLayer ? _referenceLayer->playerIsInitialized() : false;
}

void LayerReference::initialize(const QSize& sceneSize)
{
    if(_referenceLayer)
        _referenceLayer->initialize(sceneSize);
}

void LayerReference::uninitialize()
{
    if(_referenceLayer)
        _referenceLayer->uninitialize();
}

void LayerReference::aboutToDelete()
{
    if(_referenceLayer)
        disconnect(_referenceLayer, &Layer::layerDestroyed, this, &LayerReference::handleReferenceDestroyed);
}

void LayerReference::setScale(int scale)
{
    if(_referenceLayer)
        _referenceLayer->setScale(scale);
}

void LayerReference::handleReferenceDestroyed(Layer *layer)
{
    if((layer) && (layer == _referenceLayer))
    {
        clearReference();
        emit referenceDestroyed(this, layer);
    }
}

void LayerReference::internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport)
{
    Q_UNUSED(doc);
    Q_UNUSED(targetDirectory);
    Q_UNUSED(isExport);

    if((_referenceObjectId.isNull()) && (_referenceObject))
        _referenceObjectId = _referenceObject->getID();

    if(!_referenceObjectId.isNull())
        element.setAttribute("objectId", _referenceObjectId.toString());

    if((_referenceLayerId.isNull()) && (_referenceLayer))
        _referenceLayerId = _referenceLayer->getID();

    if(!_referenceLayerId.isNull())
        element.setAttribute("layerId", _referenceLayerId.toString());

    Layer::internalOutputXML(doc, element, targetDirectory, isExport);

    // Reference Layers shouldn't retain size and position, those come from the reference object
    if(element.hasAttribute("x"))
        element.removeAttribute("x");
    if(element.hasAttribute("y"))
        element.removeAttribute("y");
    if(element.hasAttribute("w"))
        element.removeAttribute("w");
    if(element.hasAttribute("h"))
        element.removeAttribute("h");
}

void LayerReference::setReferenceLayer(Layer* layer)
{
    // A mirror belongs to the layer that made it
    if(layer != _referenceLayer)
    {
        releaseDMMirror();
        _dmSharedItem = false;
    }

    if(layer)
    {
        _referenceLayer = layer;
        connect(_referenceLayer, &Layer::layerDestroyed, this, &LayerReference::handleReferenceDestroyed);
    }
    else if(_referenceLayer)
    {
        disconnect(_referenceLayer, &Layer::layerDestroyed, this, &LayerReference::handleReferenceDestroyed);
        _referenceLayer = nullptr;
    }
}

void LayerReference::copyReferenceValues()
{
    if(!_referenceLayer)
        return;

    _position = _referenceLayer->getPosition();
    _size = _referenceLayer->getSize();
}
