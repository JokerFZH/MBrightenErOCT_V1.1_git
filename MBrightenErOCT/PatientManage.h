#pragma once

#include <QWidget>
#include "ui_PatientManage.h"

class PatientManage : public QWidget
{
    Q_OBJECT

public:
    PatientManage(QWidget *parent = nullptr);
    ~PatientManage();

private:
    Ui::PatientManageClass ui;
};
