#ifndef RIBBONFRAME_H
#define RIBBONFRAME_H

#include <QFrame>

class QLabel;
class QAbstractButton;
class PublishButtonRibbon;

class RibbonFrame : public QFrame
{
    Q_OBJECT
public:
    explicit RibbonFrame(QWidget *parent = nullptr);
    virtual ~RibbonFrame() override;

    virtual PublishButtonRibbon* getPublishRibbon() = 0;

    // Ribbon buttons have no label (the name is in the tooltip): a square button filling the ribbon height, wider for
    // tool buttons with a separate menu arrow
    static void setStandardButtonSize(QAbstractButton& button, int frameHeight);
    // A button with a label underneath, for button bars outside the ribbon
    static void setStandardButtonSize(QLabel& label, QAbstractButton& button, int frameHeight);
    static void setLabelHeight(QLabel& label, int frameHeight);
    static void setLineHeight(QFrame& line, int frameHeight);
    // The height of the ribbon tabs
    static int getCompactRibbonHeight();
    // A screen-dependent height for labelled button bars outside the ribbon (dialogs, soundboard)
    static int getRibbonHeight(int defaultHeight = 0);
    static int getLabelHeight(QLabel& label, int frameHeight);
    static int getLabelHeight(const QFontMetrics& metrics, int frameHeight);
    static void setWidgetSize(QWidget& widget, int w, int h);
    static void setButtonSize(QAbstractButton& button, int w, int h);
    static int getIconSize(int buttonWidth, int buttonHeight);

protected:
    virtual void showEvent(QShowEvent *event) override;

};

#endif // RIBBONFRAME_H
