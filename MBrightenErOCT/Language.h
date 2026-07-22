#pragma once  
#include <QWidget>  
#include "ui_Language.h"  

class Language : public QWidget {
	Q_OBJECT

public:
	explicit Language(QWidget* parent = nullptr);

private:
	Ui::Language ui;

public:
	// 从界面控件读取值到成员变量  
	void updateFromUI();
	// 将成员变量的值更新到界面控件  
	void updateToUI();

private:

};