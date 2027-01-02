#include "combatantwidget.h"
#include "entryswitchprofiler.h"
#include "dmconstants.h"
#include "battledialogmodel.h"
#include <QLineEdit>
#include <QMouseEvent>
#include <QLabel>
#include <QHBoxLayout>
#include <QPainter>

// Row states are painted, not styled: a stylesheet on the row would route every child widget through the stylesheet
// style, which made painting and resizing the initiative list slow. The tints sit on the list background, so the
// row text keeps its normal colour.
static constexpr int ROW_ACCENT_WIDTH = 3;              // the coloured bar on the left of a hovered, selected or active row
static constexpr int ROW_CONTENT_LEFT_MARGIN = 7;       // room for the accent bar plus padding (the frame adds 1 px)
static constexpr int ROW_HOVER_TINT_ALPHA = 40;         // highlight (yellow) over a hovered row
static constexpr int ROW_HOVER_ACCENT_ALPHA = 160;
static constexpr int ROW_SELECTED_TINT_ALPHA = 90;      // highlight over a selected row
static constexpr int ROW_ACTIVE_TINT_ALPHA = 50;        // flame orange over the active combatant's row
static constexpr int ROW_SEPARATOR_ALPHA = 40;          // text colour, faint

CombatantWidget::CombatantWidget(QWidget *parent) :
    QFrame(parent),
    _mouseDown(Qt::NoButton),
    _active(false),
    _selected(false),
    _hover(false),
    _lblIcon(nullptr),
    _lblInitName(nullptr),
    _edtInit(nullptr)
{
    setAttribute(Qt::WA_Hover);
    setContentsMargins(ROW_CONTENT_LEFT_MARGIN, 0, 0, 0);
}

void CombatantWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    // No frame: the separator line and the state tints replace it
    QPainter painter(this);
    const QRect r = rect();
    const QColor highlight = palette().color(QPalette::Highlight);
    const QColor activeColor = palette().color(QPalette::Accent);

    QColor accent;
    if(_active)
    {
        QColor tint(activeColor);
        tint.setAlpha(ROW_ACTIVE_TINT_ALPHA);
        painter.fillRect(r, tint);
        accent = activeColor;
    }

    if(_selected)
    {
        QColor tint(highlight);
        tint.setAlpha(ROW_SELECTED_TINT_ALPHA);
        painter.fillRect(r, tint);
        if(!accent.isValid())
            accent = highlight;
    }
    else if(_hover)
    {
        QColor tint(highlight);
        tint.setAlpha(ROW_HOVER_TINT_ALPHA);
        painter.fillRect(r, tint);
        if(!accent.isValid())
        {
            accent = highlight;
            accent.setAlpha(ROW_HOVER_ACCENT_ALPHA);
        }
    }

    if(accent.isValid())
        painter.fillRect(QRect(r.left(), r.top(), ROW_ACCENT_WIDTH, r.height()), accent);

    QColor separator = palette().color(QPalette::WindowText);
    separator.setAlpha(ROW_SEPARATOR_ALPHA);
    painter.fillRect(QRect(r.left(), r.bottom(), r.width(), 1), separator);
}
void CombatantWidget::installEventFilterRecursive(QObject* filterObj)
{
    EntrySwitchProfiler::Scope profileScope("combatant: event filters");
    if(!filterObj)
        return;

    installEventFilter(filterObj);
    const QObjectList& kids = children();
    for(QObject* child : kids)
    {
        if(QWidget* w = qobject_cast<QWidget*>(child))
        {
            w->installEventFilter(filterObj);
            // Also cover grandchildren (e.g. widgets inside sub-layouts)
            const QObjectList& grandkids = w->children();
            for(QObject* gk : grandkids)
            {
                if(QWidget* gkw = qobject_cast<QWidget*>(gk))
                    gkw->installEventFilter(filterObj);
            }
        }
    }
}

int CombatantWidget::getInitiative() const
{
    return _edtInit ? _edtInit->text().toInt() : 0;
}

bool CombatantWidget::isActive()
{
    return _active;
}

bool CombatantWidget::isSelected()
{
    return _selected;
}

bool CombatantWidget::isHover()
{
    return _hover;
}

bool CombatantWidget::isShown()
{
    return true;
}

bool CombatantWidget::isKnown()
{
    return true;
}

void CombatantWidget::updateData()
{
    return;
}

void CombatantWidget::updateMove()
{
    return;
}

void CombatantWidget::setInitiative(int initiative)
{
    if(_edtInit)
    {
        _edtInit->setText(QString::number(initiative));
        update();
    }
}

void CombatantWidget::initiativeChanged()
{
    if((_edtInit)&&(getCombatant()))
        getCombatant()->setInitiative(_edtInit->text().toInt());
}

void CombatantWidget::setActive(bool active)
{
    if(_active != active)
    {
        _active = active;
        update();
    }
}

void CombatantWidget::setSelected(bool selected)
{
    if(_selected != selected)
    {
        _selected = selected;
        update();
    }
}

void CombatantWidget::setHover(bool hover)
{
    if(_hover != hover)
    {
        _hover = hover;
        update();
    }
}

void CombatantWidget::showEvent(QShowEvent* event)
{
    update();
    QFrame::showEvent(event);
}

void CombatantWidget::enterEvent(QEnterEvent* event)
{
    Q_UNUSED(event);

    _hover = true;
    update();
}

void CombatantWidget::leaveEvent(QEvent* event)
{
    Q_UNUSED(event);

    _mouseDown = Qt::NoButton;
    _hover = false;
    update();
}

void CombatantWidget::mousePressEvent(QMouseEvent* event)
{
    Q_UNUSED(event);

    _mouseDown = event->button();
}

void CombatantWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if(_mouseDown == event->button())
    {
        _mouseDown = Qt::NoButton;
    }
}

void CombatantWidget::loadImage()
{
    if((_lblIcon)&&(getCombatant()))
    {
        _lblIcon->resize(DMHelper::CHARACTER_ICON_WIDTH, DMHelper::CHARACTER_ICON_HEIGHT);
        _lblIcon->setPixmap(getCombatant()->getIconPixmap(DMHelper::PixmapSize_Thumb));
        emit imageChanged(getCombatant());
    }
}

QHBoxLayout* CombatantWidget::createPairLayout(const QString& pairName, const QString& pairValue)
{
    QHBoxLayout* pairLayout = new QHBoxLayout();

    QLabel* nameLabel = new QLabel(pairName + QString(":"), this);
    nameLabel->resize(nameLabel->fontMetrics().boundingRect(nameLabel->text()).width(), nameLabel->height());
    nameLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    QLabel* valueLabel = new QLabel(pairValue, this);
    valueLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    pairLayout->addWidget(nameLabel);
    pairLayout->addWidget(valueLabel);

    return pairLayout;
}

void CombatantWidget::updatePairData(QHBoxLayout* pair, const QString& pairValue)
{
    if((!pair) || (pair->itemAt(1) == nullptr))
        return;

    QLabel* lbl = dynamic_cast<QLabel*>(pair->itemAt(1)->widget());
    if(lbl)
        lbl->setText(pairValue);
}
