#pragma once
#ifndef BLINKNOTICEDIALOG_H
#define BLINKNOTICEDIALOG_H

#include <QDialog>

namespace Ui {
    class BlinkNoticeDialog;
}

class BlinkNoticeDialog : public QDialog
{
    Q_OBJECT

public:
    enum class UserAction {
        Ignore,
        End
    };

    explicit BlinkNoticeDialog(QWidget* parent = nullptr);
    ~BlinkNoticeDialog();

    void updateProgress(unsigned int eye_blink_times, clock_t gap_time,bool clear=false);

signals:
    void userDecision(BlinkNoticeDialog::UserAction action);

private slots:
    void on_btIgnoreBlinkAcq_clicked();
    void on_btCompleteAcq_clicked();

private:
    Ui::BlinkNoticeDialog* ui;
};

#endif // BLINKNOTICEDIALOG_H