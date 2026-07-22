#include "BlinkNoticeDialog.h"
#include "ui_BlinkNoticeDialog.h"
BlinkNoticeDialog::BlinkNoticeDialog(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::BlinkNoticeDialog)
{
    ui = new Ui::BlinkNoticeDialog();
    ui->setupUi(this);
    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
    setWindowTitle("BINOCULAR JITTER MONITORING");
}

BlinkNoticeDialog::~BlinkNoticeDialog()
{
    delete ui;
}

void BlinkNoticeDialog::updateProgress(unsigned int eye_blink_times, clock_t gap_time,bool clear)
{
    if (clear) {
        if (isVisible()) {
            ui->blinkNoticeMsg->setText("");
            accept();
        }       
    }
    else {
        QString text = QString("Binocular jitter:%1,Please hold on...").arg(eye_blink_times);
        ui->blinkNoticeMsg->setText(text);
        if (!isVisible()) {
            show();
        }
    }
}

void BlinkNoticeDialog::on_btIgnoreBlinkAcq_clicked()
{
    emit userDecision(UserAction::Ignore);
}

void BlinkNoticeDialog::on_btCompleteAcq_clicked()
{ 
    emit userDecision(UserAction::End);
}