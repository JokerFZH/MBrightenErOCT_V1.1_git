#pragma once
#ifndef SINGULARITYWARNINGDIALOG_H  
#define SINGULARITYWARNINGDIALOG_H  
#include "ui_SingularityWarningDialog.h" 
#include "../DBControl/Common.h"
#include "../CustomQtWidgets/BaseDialog.h"
#include "../RobotSystem/RobotControl/RobotSingularityDetector.h"
#include <QDialog>  

namespace Ui {
	class SingularityWarningDialog;
}

class SingularityWarningDialog : public BaseDialog
{
	Q_OBJECT

public:
	explicit SingularityWarningDialog(QWidget* parent = nullptr);
	~SingularityWarningDialog();
	
	// 设置奇异点信息
	void setSingularityInfo(SingularityType type, const QString& message, double confidence);
	
	// 更新状态标签（供外部调用）
	void updateStatusLabel(const QString& status);
	
	// 获取UI控件的指针（供RobotWidgets访问）
	QPushButton* getEscapeButton() const;
	QPushButton* getJointMinusButton() const;
	QPushButton* getJointPlusButton() const;

signals:
	// 远离奇异点按钮的按下和释放信号
	void escapeButtonPressed();
	void escapeButtonReleased();

	// 单关节微调按钮点击信号（根据当前奇异点类型决定具体关节）
	void jointStepMinusClicked();
	void jointStepPlusClicked();
	void singularityRobotArmResetClicked();

private:
	QString getSingularityTypeName(SingularityType type);
	QString getConfidenceDescription(double confidence);
	
	// 根据奇异点类型更新UI
	void updateUIForSingularityType();

	bool m_escapeButtonClicked;  // 按钮是否已被点击的标志位

private:
	Ui::SingularityWarningDialog* ui;
	QWidget* m_contentWidget;
	SingularityType m_singularityType;
	double m_confidence;
	double m_j5Angle;  // 存储J5关节角度，用于碰撞点判断方向

private slots:
	void onEscapeButtonPressed();   // 内部槽函数处理按下
	void onEscapeButtonReleased();  // 内部槽函数处理释放
	void onJointMinusButtonClicked();
	void onJointPlusButtonClicked();
	void onSingularityRobotArmResetClicked();
};

#endif // SINGULARITYWARNINGDIALOG_H  
