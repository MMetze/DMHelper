#include "mapmarkergraphicsitem.h"
#include "mapframe.h"
#include "scaledpixmap.h"
#include "mapcolorizefilter.h"
#include "undomarker.h"
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QStyleOptionGraphicsItem>
#include <QPainter>

// The marker's icon scale at which the icon is exactly the full size given to the item
static constexpr qreal MARKER_FULL_ICON_SCALE = 100.0;
// Images are rendered at this multiple of their scene size so they stay sharp when the view is zoomed in
static constexpr qreal MARKER_RENDER_OVERSAMPLE = 2.0;
static constexpr qreal MARKER_MINIMUM_SIZE = 1.0;
static constexpr qreal MARKER_TITLE_FONT_DIVISOR = 8.0;
static constexpr qreal MARKER_DETAILS_FONT_DIVISOR = 10.0;
static constexpr qreal MARKER_MINIMUM_FONT_SIZE = 1.0;
static constexpr qreal MARKER_DETAILS_LINE_OFFSET = 1.5; // in lines of the details font
static constexpr qreal MARKER_COLORIZE_WEIGHT = 0.33;

//MapMarkerGraphicsItem::MapMarkerGraphicsItem(QGraphicsScene* scene, const MapMarker& marker, qreal initialScale/*, MapFrame& mapFrame*/) :
MapMarkerGraphicsItem::MapMarkerGraphicsItem(QGraphicsScene* scene, UndoMarker* marker, qreal fullSize) :
    QGraphicsItemGroup(),
    _marker(marker),
//    _marker(marker.getID()),
//    _mapFrame(mapFrame),
    _markerIcon(nullptr),
    _title(nullptr),
    _details(nullptr),
    _markerPixmap(),
    _fullSize(fullSize),
    _detailsVisible(false),
    _clicked(false)
{
    _markerIcon = new MapMarkerGraphicsPixmapItem(this);
    scene->addItem(_markerIcon);
    _markerIcon->setFlag(QGraphicsItem::ItemIsMovable);
    _markerIcon->setTransformationMode(Qt::SmoothTransformation);
    _markerIcon->setScale(1.0 / MARKER_RENDER_OVERSAMPLE);
    _markerIcon->setGroup(this);

    _title = new MapMarkerGraphicsSimpleTextItem(this);
    scene->addItem(_title);
    _title->setPen(QPen(Qt::white));
    _title->setGroup(this);

    _details = new MapMarkerGraphicsSimpleTextItem(this);
    scene->addItem(_details);
    _details->setPen(QPen(Qt::white));
    _details->setVisible(_detailsVisible);
    _details->setGroup(this);

    // The group itself is never scaled: setMarker() renders every part at its final size in the scene
    if(_marker)
        setMarker(_marker->getMarker());

    setFlag(QGraphicsItem::ItemIsMovable);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges);

    scene->addItem(this);

    setCursor(Qt::PointingHandCursor);
}

void MapMarkerGraphicsItem::setGroupVisible(bool visible)
{
    if(visible)
    {
        _markerIcon->setVisible(true);
        _title->setVisible(true);
        _details->setVisible(_detailsVisible);
    }
    else
    {
        _markerIcon->setVisible(false);
        _title->setVisible(false);
        _details->setVisible(false);
    }
}

void MapMarkerGraphicsItem::setMarker(const MapMarker& marker)
{
    // Size in scene units, then scale the source image straight down to the render size: scaling it once keeps it sharp
    qreal markerSize = qMax(MARKER_MINIMUM_SIZE, _fullSize * static_cast<qreal>(marker.getIconScale()) / MARKER_FULL_ICON_SCALE);
    int renderSize = qMax(1, qRound(markerSize * MARKER_RENDER_OVERSAMPLE));
    QImage iconScaled = QImage(marker.getIconFile()).scaled(renderSize, renderSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QImage iconColored;
    if((!iconScaled.isNull()) && (marker.isColoredIcon()))
    {
        MapColorizeFilter filter;
        QColor filterColor = marker.getColor();

        filter._r2r = MARKER_COLORIZE_WEIGHT * filterColor.redF();
        filter._g2r = MARKER_COLORIZE_WEIGHT * filterColor.redF();
        filter._b2r = MARKER_COLORIZE_WEIGHT * filterColor.redF();
        filter._r2g = MARKER_COLORIZE_WEIGHT * filterColor.greenF();
        filter._g2g = MARKER_COLORIZE_WEIGHT * filterColor.greenF();
        filter._b2g = MARKER_COLORIZE_WEIGHT * filterColor.greenF();
        filter._r2b = MARKER_COLORIZE_WEIGHT * filterColor.blueF();
        filter._g2b = MARKER_COLORIZE_WEIGHT * filterColor.blueF();
        filter._b2b = MARKER_COLORIZE_WEIGHT * filterColor.blueF();

        iconColored = filter.apply(iconScaled);
    }
    else
    {
        iconColored = iconScaled;
    }
    _markerIcon->setPixmap(QPixmap::fromImage(iconColored));
    _markerIcon->setPos(-markerSize / 2.0, -markerSize);

    _title->setText(marker.getTitle());
    _title->setBrush(QBrush(marker.getColor()));
    QFont titleFont = _title->font();
    titleFont.setPointSizeF(qMax(MARKER_MINIMUM_FONT_SIZE, markerSize / MARKER_TITLE_FONT_DIVISOR));
    _title->setFont(titleFont);

    _details->setText(marker.getDescription());
    _details->setBrush(QBrush(marker.getColor()));
    QFont detailsFont = _details->font();
    detailsFont.setPointSizeF(qMax(MARKER_MINIMUM_FONT_SIZE, markerSize / MARKER_DETAILS_FONT_DIVISOR));
    _details->setFont(detailsFont);
    _details->setPos(0, QFontMetricsF(detailsFont).height() * MARKER_DETAILS_LINE_OFFSET);

    preparePixmap();
}

void MapMarkerGraphicsItem::setDetailsVisible(bool visible)
{
    if(_detailsVisible != visible)
    {
        _detailsVisible = visible;
        _details->setVisible(_detailsVisible);
    }
}

/*
int MapMarkerGraphicsItem::getMarkerId() const
{
    return _marker;
}
*/

void MapMarkerGraphicsItem::drawGraphicsItem(QPainter& painter)
{
    if(!_markerPixmap.isNull())
        painter.drawPixmap(QRectF(_markerIcon->scenePos(), QSizeF(_markerPixmap.size()) * getGraphicsItemPixmapScale()),
                           _markerPixmap,
                           QRectF(_markerPixmap.rect()));
}

QPixmap MapMarkerGraphicsItem::getGraphicsItemPixmap() const
{
    return _markerPixmap;
}

qreal MapMarkerGraphicsItem::getGraphicsItemPixmapScale()
{
    return 1.0 / MARKER_RENDER_OVERSAMPLE;
}

QPointF MapMarkerGraphicsItem::getTopLeft() const
{
    return _markerIcon->pos();
}

UndoMarker* MapMarkerGraphicsItem::getMarker()
{
    return _marker;
}

QVariant MapMarkerGraphicsItem::itemChange(GraphicsItemChange change, const QVariant & value)
{
    if((change == QGraphicsItem::ItemSelectedChange) && (value.toBool() == false))
        setDetailsVisible(false);
    else if((change == QGraphicsItem::ItemPositionHasChanged) && (_marker))
        _marker->moveMapMarker(); //_marker.mapMarkerMoved();

    return QGraphicsItem::itemChange(change, value);
}

void MapMarkerGraphicsItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent * event)
{
    setDetailsVisible(true);
    //_mapFrame.editMapMarker(_marker);
    if(_marker)
        _marker->editMapMarker();

    QGraphicsItem::mouseDoubleClickEvent(event);
}

void MapMarkerGraphicsItem::mouseMoveEvent(QGraphicsSceneMouseEvent * event)
{
    _clicked = false;

    QGraphicsItem::mouseMoveEvent(event);
}

void MapMarkerGraphicsItem::mousePressEvent(QGraphicsSceneMouseEvent * event)
{
    _clicked = true;
    //_mapFrame.setPartySelected(false);
    if(_marker)
        _marker->unsetPartySelected();

    QGraphicsItem::mousePressEvent(event);
}

void MapMarkerGraphicsItem::mouseReleaseEvent(QGraphicsSceneMouseEvent * event)
{
    if(_clicked)
    {
        if((event) && ((event->modifiers() & Qt::ControlModifier) == Qt::ControlModifier) && (_marker))
            _marker->activateMapMarker(); //_mapFrame.activateMapMarker(_marker);
        else
            toggleDetails();
        _clicked = false;
    }

    QGraphicsItem::mouseReleaseEvent(event);
}

void MapMarkerGraphicsItem::toggleDetails()
{
    setDetailsVisible(!_detailsVisible);
}

void MapMarkerGraphicsItem::preparePixmap()
{
    _markerPixmap = QPixmap();
    if((!_markerIcon) || (!_title))
        return;

    // The player view's copy of the marker: the icon plus its title, in scene units, rendered at the same oversampled
    // resolution as the icon (see getGraphicsItemPixmapScale)
    QSizeF iconSize = _markerIcon->boundingRect().size() * _markerIcon->scale();
    QSizeF titleSize = _title->boundingRect().size();
    QSizeF itemSize((iconSize.width() / 2.0) + titleSize.width(),
                    iconSize.height() + titleSize.height());
    QSize pixmapSize = (itemSize * MARKER_RENDER_OVERSAMPLE).toSize().expandedTo(QSize(1, 1));

    _markerPixmap = QPixmap(pixmapSize);
    _markerPixmap.fill(Qt::transparent);

    QPainter itemPainter(&_markerPixmap);
    itemPainter.setRenderHint(QPainter::Antialiasing);
    itemPainter.setRenderHint(QPainter::SmoothPixmapTransform);
    itemPainter.setRenderHint(QPainter::TextAntialiasing);
    itemPainter.scale(MARKER_RENDER_OVERSAMPLE, MARKER_RENDER_OVERSAMPLE);
    itemPainter.drawPixmap(QRectF(QPointF(0.0, 0.0), iconSize), _markerIcon->pixmap(), QRectF(_markerIcon->pixmap().rect()));
    itemPainter.translate(iconSize.width() / 2.0, iconSize.height());
    QStyleOptionGraphicsItem opt;
    _title->paint(&itemPainter, &opt, nullptr);
}

int MapMarkerGraphicsItem::type() const
{
    return Type;
}
