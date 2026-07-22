#pragma once  
#include <QWidget>  
#include <QIntValidator>
#include "ui_DataProcess.h"  
#include "../Common/Pubh/CfgPara.h"
class DataProcess : public QWidget {
	Q_OBJECT

public:
	explicit DataProcess(QWidget* parent = nullptr);

private:
	Ui::DataProcess ui;
	QIntValidator* m_cropStartValidator = nullptr;
	QIntValidator* m_cropEndValidator = nullptr;

public:
	// 从控件取值到成员变量  
	void updateFromUI();
	// 从成员变量赋值到控件  
	void updateToUI();

protected:
	void showEvent(QShowEvent* event) override;

private:
	CfgPara* m_config;
	void updateCropEndMaxHintAndValidator();
};
