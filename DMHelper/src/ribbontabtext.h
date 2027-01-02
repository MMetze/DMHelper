#ifndef RIBBONTABTEXT_H
#define RIBBONTABTEXT_H

#include "ribbonframe.h"

namespace Ui {
class RibbonTabText;
}

// The text entry controls. The tab itself is never shown: ControlGroupManager places its controls in the toolbox
// (font, style, width, edit, tools) and in the text ribbon tab (animation). This class keeps their signals and slots.
class RibbonTabText : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabText(QWidget *parent = nullptr);
    virtual ~RibbonTabText() override;

    bool isPasteRich() const;

    // The control groups (nullptr: a separator line)
    QList<QWidget*> getFontControls() const;
    QList<QWidget*> getStyleControls() const;
    QList<QWidget*> getWidthControls() const;
    QList<QWidget*> getEditControls() const;
    QList<QWidget*> getToolControls() const;
    QList<QWidget*> getAnimationControls() const;

public slots:
    void setAnimation(bool checked);

    void setColor(const QColor& color);
    void setFontFamily(const QString& fontFamily);
    void setFontSize(int fontSize);
    void setFontBold(bool fontBold);
    void setFontItalics(bool fontItalics);
    void setFontUnderline(bool fontUnderline);
    void setAlignment(Qt::Alignment alignment);
    void setPasteRich(bool pasteRich);

    void setWidth(int width);
    void setSpeed(int speed);

    void setPlaying(bool playing);

    void setHyperlinkActive(bool active);

    void setTranslationActive(bool active);
    void setCodeView(bool active);
    void showCodeView(bool visible);

signals:
    // Animation
    void animationClicked(bool checked);
    void speedChanged(int speed);
    void widthChanged(int width);
    void rewindClicked();
    void playPauseClicked(bool playing);

    // Text
    void colorChanged(const QColor& color);
    void fontFamilyChanged(const QString& fontFamily);
    void fontSizeChanged(int fontSize);
    void fontBoldChanged(bool fontBold);
    void fontItalicsChanged(bool fontItalics);
    void fontUnderlineChanged(bool fontUnderline);
    void alignmentChanged(Qt::Alignment alignment);
    void pasteRichChanged(bool pasteRich);
    void hyperlinkClicked();
    void checkboxClicked();

    // Tools
    void translateTextClicked(bool checked);
    void codeViewClicked(bool checked);

private:
    Ui::RibbonTabText *ui;
};

#endif // RIBBONTABTEXT_H
