#pragma once

#include <QDialog>
#include "ui_WaitDialog.h"

class WaitDialog : public QDialog
{
    Q_OBJECT

public:
    WaitDialog(QWidget *parent = nullptr);
    ~WaitDialog();
    void paintEvent(QPaintEvent* event);
private:
    Ui::WaitDialogClass ui;
    QMovie* movie;
};
