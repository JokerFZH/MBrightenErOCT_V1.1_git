#pragma once  
#include <QWidget>  
#include "ui_SignalControl.h"  
#include "../Common/Pubh/CfgPara.h"

class SignalControl : public QWidget {
	Q_OBJECT

public:
	explicit SignalControl(QWidget* parent = nullptr);

private:
	Ui::SignalControl ui;

public:
	// 从界面控件读取值到成员变量  
	void updateFromUI();
	// 将成员变量的值更新到界面控件  
	void updateToUI();

protected:
	void showEvent(QShowEvent* event) override;

public slots:
	void on_btResetDAQ_clicked();
};