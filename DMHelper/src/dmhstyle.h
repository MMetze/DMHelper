#ifndef DMHSTYLE_H
#define DMHSTYLE_H

#include <QProxyStyle>
#include <QPalette>
#include <QPixmap>

class QLabel;

// The application's look: the Fusion style (which follows the palette on every platform) with the DMHelper flame
// palette, light or dark following the system colour scheme. Checked, pressed and hovered buttons are painted in the
// flame colours, so a toggled ribbon button is clearly on.
class DMHStyle : public QProxyStyle
{
    Q_OBJECT

public:
    DMHStyle();

    // Installs the style and the palette for the appearance (DMHelper::Appearance), and follows later colour scheme
    // changes of the desktop while the appearance follows the desktop
    static void applyTheme(int appearance);
    // Follow the desktop, or force light or dark (DMHelper::Appearance)
    static void setAppearance(int appearance);
    static QPalette createPalette(bool dark);
    static bool isDarkScheme();
    // Whether the dark palette is the one in use (for icons and painting that have a dark version)
    static bool isDarkActive();

    // An application image for the active palette: its dark version (see ThemedIconEngine) while dark is active. For
    // pixmaps set in code; label pixmaps set from .ui files are switched automatically.
    static QPixmap themedPixmap(const QString& fileName);

    // The flame colours, for code that paints its own states
    static QColor flameOrange();
    static QColor flameHighlight();
    static QColor flameDark();

    virtual void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget = nullptr) const override;
    virtual void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget = nullptr) const override;
    // Labels showing an application image get the version for the active palette
    virtual void polish(QWidget* widget) override;
    using QProxyStyle::polish;

private:
    // Swaps a label's application image (recognised by its content) for the version for the active palette
    static void updateLabelPixmap(QLabel* label);
    // Paints the flame panel for a checked, pressed or hovered button. Returns false if the state needs no panel.
    static bool drawStatePanel(QPainter* painter, const QRect& rect, QStyle::State state, const QPalette& palette);
    static void updatePalette();
};

#endif // DMHSTYLE_H
