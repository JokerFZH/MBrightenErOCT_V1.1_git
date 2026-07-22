#pragma once  
#include <QWidget>  
#include "ui_ScanPattern.h"  
#include "../Common/Pubh/CfgPara.h"

class RobotSystemCtrl;

class ScanPattern : public QWidget {
	Q_OBJECT

public:
	explicit ScanPattern(QWidget* parent = nullptr);
private:
	Ui::ScanPattern ui;

public:
	// 从界面控件读取值到成员变量  
	void updateFromUI();
	// 将成员变量的值更新到界面控件  
	void updateToUI();

protected:
	void showEvent(QShowEvent* event) override;

private:
};