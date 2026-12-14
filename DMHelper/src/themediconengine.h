#ifndef THEMEDICONENGINE_H
#define THEMEDICONENGINE_H

#include <QIconEngine>
#include <QIcon>

// The icon engine for every PNG icon (QIcon from a .png file, including the icons in .ui files): it keeps the normal
// icon and, for the application icons directly in :/img/data/, the dark mode version from :/img/data/dark/ with the same
// name. Which one is drawn is decided at paint time from the active palette (DMHStyle), so icons follow a switch between
// light and dark without being set again. Icons without a dark version draw the normal icon in both modes.
// Installed as a built-in (static) icon engine plugin for the "png" suffix, see themediconengine.cpp.
class ThemedIconEngine : public QIconEngine
{
public:
    ThemedIconEngine();
    ThemedIconEngine(const ThemedIconEngine& other);
    virtual ~ThemedIconEngine() override;

    // The dark mode version of an application icon, or an empty string if it has none (the DMHelper logo images are
    // excluded and keep their colours)
    static QString darkFileName(const QString& fileName);

    virtual void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override;
    virtual QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override;
    virtual QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override;
    virtual QSize actualSize(const QSize& size, QIcon::Mode mode, QIcon::State state) override;
    virtual QList<QSize> availableSizes(QIcon::Mode mode, QIcon::State state) override;
    virtual void addPixmap(const QPixmap& pixmap, QIcon::Mode mode, QIcon::State state) override;
    virtual void addFile(const QString& fileName, const QSize& size, QIcon::Mode mode, QIcon::State state) override;
    virtual QString key() const override;
    virtual QIconEngine* clone() const override;
    virtual bool isNull() override;

private:
    const QIcon& currentIcon() const;

    QIcon _lightIcon;
    QIcon _darkIcon;
};

#endif // THEMEDICONENGINE_H
