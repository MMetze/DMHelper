#ifndef MODESWITCH_H
#define MODESWITCH_H

#include <QAbstractButton>

// The PREP / PLAY switch in the bottom-right corner of the main window. A checkable button drawn as a sliding
// toggle with a label on each side; checked means PLAY. The active side's label is highlighted so the current
// mode is always visible.
class ModeSwitch : public QAbstractButton
{
    Q_OBJECT

public:
    explicit ModeSwitch(QWidget *parent = nullptr);
    virtual ~ModeSwitch() override;

    virtual QSize sizeHint() const override;
    virtual QSize minimumSizeHint() const override;

protected:
    virtual void paintEvent(QPaintEvent* event) override;

private:
    QFont labelFont(bool active) const;
};

#endif // MODESWITCH_H
