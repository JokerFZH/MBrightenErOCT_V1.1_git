#pragma once

#include <QWidget>
#include "ui_MainTitleBar.h"
#include "BaseTitleBar.h"
class MainTitleBar : public BaseTitleBar
{
    Q_OBJECT
public:
    MainTitleBar(QWidget *parent = nullptr);
    ~MainTitleBar();
    void InitCtrl();
protected:
    virtual void AddCtrToLayOut();
private:
    Ui::MainTitleBarClass ui;

    QPushButton* m_pButtonMedical;		//病历管理按钮;
    QPushButton* m_pButtonOCT;		//采图按钮;
    QPushButton* m_pButtonAnalysis;		//分析按钮;
};
