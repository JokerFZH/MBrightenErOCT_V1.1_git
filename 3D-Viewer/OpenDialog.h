#pragma once

#include <QDialog>
#include "ui_OpenDialog.h"

class OpenDialog : public QDialog
{
    Q_OBJECT

public:
    OpenDialog(QWidget *parent = nullptr);
    ~OpenDialog();

    QString GetFileName();
    bool IsAuto();

    void GetSpacing(double& x, double& y, double& z);
private:
    Ui::OpenDialogClass ui;
public slots:
    void on_btnOpen_clicked();

    void on_btnOK_clicked();
    void on_btnCancel_clicked();

    void on_rbtnAuto_toggled(bool);
};
