#pragma once  
#include <QWidget>  
#include "ui_StorageSettings.h"  

class	CfgPara;
class StorageSettings : public QWidget {
	Q_OBJECT

public:
	explicit StorageSettings(QWidget* parent = nullptr);

private:
	Ui::StorageSettings ui;
	CfgPara* m_config;
public:
	// 从界面控件读取值到成员变量  
	void updateFromUI();
	// 将成员变量的值更新到界面控件  
	void updateToUI();

protected:
	void showEvent(QShowEvent* event) override;

private slots:
		void onFlowCtrlClick();
private:

};