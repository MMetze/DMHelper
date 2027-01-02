#include "ribbonframe.h"
#include <QLabel>
#include <QAbstractButton>
#include <QToolButton>
#include <QGuiApplication>
#include <QScreen>

// Height of the ribbon tabs and of their buttons; the icons take 4/5 of it (35 px)
static constexpr int RIBBON_BUTTON_SIZE = 44;
// Tool buttons with a separate menu arrow are this much wider than high (numerator/denominator)
static constexpr int RIBBON_MENU_BUTTON_WIDTH_NUMERATOR = 5;
static constexpr int RIBBON_MENU_BUTTON_WIDTH_DENOMINATOR = 4;
// Labelled button bars outside the ribbon: the bar height is this fraction of the available screen height
static constexpr int RIBBON_SCREEN_HEIGHT_DIVISOR = 15;

RibbonFrame::RibbonFrame(QWidget *parent) :
    QFrame(parent)
{
}

RibbonFrame::~RibbonFrame()
{
}

void RibbonFrame::showEvent(QShowEvent *event)
{
    Q_UNUSED(event);

    int ribbonHeight = getCompactRibbonHeight();
    setMinimumHeight(ribbonHeight);
    setMaximumHeight(ribbonHeight);
    resize(width(), ribbonHeight);
}

void RibbonFrame::setStandardButtonSize(QAbstractButton& button, int frameHeight)
{
    int buttonWidth = frameHeight;
    QToolButton* toolButton = qobject_cast<QToolButton*>(&button);
    if((toolButton) && (toolButton->popupMode() == QToolButton::MenuButtonPopup))
        buttonWidth = frameHeight * RIBBON_MENU_BUTTON_WIDTH_NUMERATOR / RIBBON_MENU_BUTTON_WIDTH_DENOMINATOR;

    setWidgetSize(button, buttonWidth, frameHeight);
    int iconSize = getIconSize(frameHeight, frameHeight);
    button.setIconSize(QSize(iconSize, iconSize));
}

void RibbonFrame::setStandardButtonSize(QLabel& label, QAbstractButton& button, int frameHeight)
{
    QFontMetrics metrics = label.fontMetrics();
    int labelHeight = getLabelHeight(metrics, frameHeight);
    int iconDim = frameHeight - labelHeight;
    int newWidth = qMax(metrics.horizontalAdvance(label.text()), iconDim);

    setWidgetSize(label, newWidth, labelHeight);
    setButtonSize(button, newWidth, iconDim);
}

void RibbonFrame::setLabelHeight(QLabel& label, int frameHeight)
{
    QFontMetrics metrics = label.fontMetrics();
    int labelHeight = getLabelHeight(metrics, frameHeight);

    label.setMinimumHeight(labelHeight);
    label.setMaximumHeight(labelHeight);
}

void RibbonFrame::setLineHeight(QFrame& line, int frameHeight)
{
    int lineHeight = frameHeight * 9 / 10;
    line.setMinimumHeight(lineHeight);
    line.setMaximumHeight(lineHeight);
}

int RibbonFrame::getCompactRibbonHeight()
{
    return RIBBON_BUTTON_SIZE;
}

int RibbonFrame::getRibbonHeight(int defaultHeight)
{
    QScreen* primary = QGuiApplication::primaryScreen();
    if(!primary)
        return defaultHeight;

    QSize screenSize = primary->availableSize();

    return screenSize.height() / RIBBON_SCREEN_HEIGHT_DIVISOR;
}

int RibbonFrame::getLabelHeight(QLabel& label, int frameHeight)
{
    return getLabelHeight(label.fontMetrics(), frameHeight);
}

int RibbonFrame::getLabelHeight(const QFontMetrics& metrics, int frameHeight)
{
    return metrics.height() + (frameHeight / 10);
}

void RibbonFrame::setWidgetSize(QWidget& widget, int w, int h)
{
    widget.setMinimumWidth(w);
    widget.setMaximumWidth(w);
    widget.setMinimumHeight(h);
    widget.setMaximumHeight(h);
}

void RibbonFrame::setButtonSize(QAbstractButton& button, int w, int h)
{
    setWidgetSize(button, w, h);
    int iconSize = getIconSize(w, h);
    button.setIconSize(QSize(iconSize, iconSize));
}

int RibbonFrame::getIconSize(int buttonWidth, int buttonHeight)
{
    return qMin(buttonWidth, buttonHeight) * 4 / 5;
}
