#pragma once

#include <QDialog>
#include "ui_SettingDialog.h"
#include "GlobalModel.h"
class SettingDialog : public QDialog
{
    Q_OBJECT

public:
    SettingDialog(QWidget *parent = nullptr);
    ~SettingDialog();
    GlobalModel *m_mode;

public slots:
    void on_btnOK_clicked();
    void on_btnAlgColor_clicked();
    void ShowColorDlg();
private:
    Ui::SettingDialogClass ui;
    double m_dbRed;double m_dbGreen;double m_dbBlue;

    double m_dbAlgColor[3];
};
