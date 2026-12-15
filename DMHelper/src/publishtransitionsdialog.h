#ifndef PUBLISHTRANSITIONSDIALOG_H
#define PUBLISHTRANSITIONSDIALOG_H

#include <QDialog>

namespace Ui {
class PublishTransitionsDialog;
}

// The campaign's player's window transition between published entries (DMHelper::PublishTransition)
class PublishTransitionsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PublishTransitionsDialog(int transitionType, int durationMs, QWidget *parent = nullptr);
    ~PublishTransitionsDialog();

    int getTransitionType() const;
    int getTransitionDuration() const;

private slots:
    void updateDurationEnabled();

private:
    Ui::PublishTransitionsDialog *ui;
};

#endif // PUBLISHTRANSITIONSDIALOG_H
