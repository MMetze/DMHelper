#include "flowlayout.h"
#include <QWidget>
#include <QStyle>

FlowLayout::FlowLayout(QWidget* parent, int margin, int horizontalSpacing, int verticalSpacing) :
    QLayout(parent),
    _items(),
    _horizontalSpacing(horizontalSpacing),
    _verticalSpacing(verticalSpacing)
{
    setContentsMargins(margin, margin, margin, margin);
}

FlowLayout::~FlowLayout()
{
    QLayoutItem* item;
    while((item = takeAt(0)))
        delete item;
}

void FlowLayout::addItem(QLayoutItem* item)
{
    _items.append(item);
}

int FlowLayout::horizontalSpacing() const
{
    return (_horizontalSpacing >= 0) ? _horizontalSpacing : smartSpacing(QStyle::PM_LayoutHorizontalSpacing);
}

int FlowLayout::verticalSpacing() const
{
    return (_verticalSpacing >= 0) ? _verticalSpacing : smartSpacing(QStyle::PM_LayoutVerticalSpacing);
}

Qt::Orientations FlowLayout::expandingDirections() const
{
    return Qt::Orientations();
}

bool FlowLayout::hasHeightForWidth() const
{
    return true;
}

int FlowLayout::heightForWidth(int width) const
{
    return doLayout(QRect(0, 0, width, 0), true);
}

int FlowLayout::count() const
{
    return _items.size();
}

QLayoutItem* FlowLayout::itemAt(int index) const
{
    return _items.value(index);
}

QSize FlowLayout::minimumSize() const
{
    QSize size;
    for(const QLayoutItem* item : std::as_const(_items))
    {
        if(!item->isEmpty())
            size = size.expandedTo(item->minimumSize());
    }

    const QMargins margins = contentsMargins();
    size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
    return size;
}

void FlowLayout::setGeometry(const QRect& rect)
{
    QLayout::setGeometry(rect);
    doLayout(rect, false);
}

QSize FlowLayout::sizeHint() const
{
    return minimumSize();
}

QLayoutItem* FlowLayout::takeAt(int index)
{
    if((index >= 0) && (index < _items.size()))
        return _items.takeAt(index);

    return nullptr;
}

int FlowLayout::doLayout(const QRect& rect, bool testOnly) const
{
    int left, top, right, bottom;
    getContentsMargins(&left, &top, &right, &bottom);
    const QRect effectiveRect = rect.adjusted(left, top, -right, -bottom);
    int x = effectiveRect.x();
    int y = effectiveRect.y();
    int lineHeight = 0;
    const int spaceX = horizontalSpacing();
    const int spaceY = verticalSpacing();

    for(QLayoutItem* item : std::as_const(_items))
    {
        if(item->isEmpty())
            continue;

        const QSize itemSize = item->sizeHint();
        int nextX = x + itemSize.width() + spaceX;
        if((nextX - spaceX > effectiveRect.right() + 1) && (lineHeight > 0))
        {
            x = effectiveRect.x();
            y = y + lineHeight + spaceY;
            nextX = x + itemSize.width() + spaceX;
            lineHeight = 0;
        }

        if(!testOnly)
            item->setGeometry(QRect(QPoint(x, y), itemSize));

        x = nextX;
        lineHeight = qMax(lineHeight, itemSize.height());
    }

    return y + lineHeight - rect.y() + bottom;
}

int FlowLayout::smartSpacing(QStyle::PixelMetric pm) const
{
    QObject* parentObject = parent();
    if(!parentObject)
        return -1;

    if(parentObject->isWidgetType())
    {
        QWidget* parentWidget = static_cast<QWidget*>(parentObject);
        return parentWidget->style()->pixelMetric(pm, nullptr, parentWidget);
    }

    return static_cast<QLayout*>(parentObject)->spacing();
}
