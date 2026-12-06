#include "modeswitch.h"
#include <QPainter>
#include <QPaintEvent>

static const char* const MODE_SWITCH_PREP_LABEL = "PREP";
static const char* const MODE_SWITCH_PLAY_LABEL = "PLAY";
static const char* const MODE_SWITCH_TOOLTIP = "Switch between preparing the game (PREP) and running it at the table (PLAY)";

static constexpr int MODE_SWITCH_TRACK_WIDTH = 36;
static constexpr int MODE_SWITCH_TRACK_HEIGHT = 18;
static constexpr int MODE_SWITCH_KNOB_MARGIN = 3;
static constexpr int MODE_SWITCH_LABEL_SPACING = 6;
static constexpr int MODE_SWITCH_PADDING = 4;
static constexpr qreal MODE_SWITCH_INACTIVE_LABEL_OPACITY = 0.5;

// Mode colours: the track and the active label are drawn in the current mode's colour
static const QColor MODE_SWITCH_PREP_COLOR(128, 64, 160);  // purple
static const QColor MODE_SWITCH_PLAY_COLOR(46, 139, 64);   // green
static const QColor MODE_SWITCH_KNOB_COLOR(Qt::white);

ModeSwitch::ModeSwitch(QWidget *parent) :
    QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setToolTip(tr(MODE_SWITCH_TOOLTIP));
}

ModeSwitch::~ModeSwitch()
{
}

QSize ModeSwitch::sizeHint() const
{
    const QFontMetrics activeMetrics(labelFont(true));
    const int labelWidth = qMax(activeMetrics.horizontalAdvance(tr(MODE_SWITCH_PREP_LABEL)),
                                activeMetrics.horizontalAdvance(tr(MODE_SWITCH_PLAY_LABEL)));
    const int width = MODE_SWITCH_PADDING + labelWidth + MODE_SWITCH_LABEL_SPACING + MODE_SWITCH_TRACK_WIDTH +
                      MODE_SWITCH_LABEL_SPACING + labelWidth + MODE_SWITCH_PADDING;
    const int height = qMax(activeMetrics.height(), MODE_SWITCH_TRACK_HEIGHT) + (2 * MODE_SWITCH_PADDING);
    return QSize(width, height);
}

QSize ModeSwitch::minimumSizeHint() const
{
    return sizeHint();
}

void ModeSwitch::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const bool play = isChecked();
    const QSize hint = sizeHint();
    const int labelWidth = (hint.width() - (2 * MODE_SWITCH_PADDING) - (2 * MODE_SWITCH_LABEL_SPACING) - MODE_SWITCH_TRACK_WIDTH) / 2;
    const int left = (width() - hint.width()) / 2 + MODE_SWITCH_PADDING;

    const QRect prepRect(left, 0, labelWidth, height());
    const QRect trackRect(prepRect.right() + 1 + MODE_SWITCH_LABEL_SPACING, (height() - MODE_SWITCH_TRACK_HEIGHT) / 2,
                          MODE_SWITCH_TRACK_WIDTH, MODE_SWITCH_TRACK_HEIGHT);
    const QRect playRect(trackRect.right() + 1 + MODE_SWITCH_LABEL_SPACING, 0, labelWidth, height());

    // Labels: the active mode is bold, fully opaque and in the mode colour
    const QColor textColor = palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText);
    const QColor modeColor = isEnabled() ? (play ? MODE_SWITCH_PLAY_COLOR : MODE_SWITCH_PREP_COLOR) : textColor;
    painter.setPen(play ? textColor : modeColor);
    painter.setFont(labelFont(!play));
    painter.setOpacity(play ? MODE_SWITCH_INACTIVE_LABEL_OPACITY : 1.0);
    painter.drawText(prepRect, Qt::AlignRight | Qt::AlignVCenter, tr(MODE_SWITCH_PREP_LABEL));
    painter.setPen(play ? modeColor : textColor);
    painter.setFont(labelFont(play));
    painter.setOpacity(play ? 1.0 : MODE_SWITCH_INACTIVE_LABEL_OPACITY);
    painter.drawText(playRect, Qt::AlignLeft | Qt::AlignVCenter, tr(MODE_SWITCH_PLAY_LABEL));
    painter.setOpacity(1.0);

    // Track, filled with the mode colour
    const qreal trackRadius = static_cast<qreal>(MODE_SWITCH_TRACK_HEIGHT) / 2.0;
    painter.setPen(QPen(modeColor.darker(), 1.0));
    painter.setBrush(modeColor);
    painter.drawRoundedRect(QRectF(trackRect), trackRadius, trackRadius);

    // Knob on the side of the active mode
    const int knobDiameter = MODE_SWITCH_TRACK_HEIGHT - (2 * MODE_SWITCH_KNOB_MARGIN);
    const int knobX = play ? trackRect.right() + 1 - MODE_SWITCH_KNOB_MARGIN - knobDiameter
                           : trackRect.left() + MODE_SWITCH_KNOB_MARGIN;
    painter.setBrush(MODE_SWITCH_KNOB_COLOR);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QRect(knobX, trackRect.top() + MODE_SWITCH_KNOB_MARGIN, knobDiameter, knobDiameter));

    if(hasFocus())
    {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(textColor, 1.0, Qt::DotLine));
        painter.drawRect(rect().adjusted(0, 0, -1, -1));
    }
}

QFont ModeSwitch::labelFont(bool active) const
{
    QFont result = font();
    result.setBold(active);
    return result;
}
