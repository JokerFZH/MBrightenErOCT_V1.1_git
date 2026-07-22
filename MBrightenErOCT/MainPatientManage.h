#pragma once

#include <QWidget>
#include "ui_MainPatientManage.h"

class MainPatientManage : public QWidget
{
    Q_OBJECT

public:
    MainPatientManage(QWidget *parent = nullptr);
    ~MainPatientManage();

private:
    Ui::MainPatientManageClass ui;
};
