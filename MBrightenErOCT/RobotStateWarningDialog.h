#pragma once
#ifndef ROBOTSTATEWARNINGDIALOG_H  
#define ROBOTSTATEWARNINGDIALOG_H  
#include "ui_RobotStateWarningDialog.h" 
#include "../CustomQtWidgets/BaseDialog.h"
#include <QDialog>  

namespace Ui {
	class RobotStateWarningDialog;
}

// 前向声明，避免循环依赖
class MBrightenErOCT;

class RobotStateWarningDialog : public BaseDialog
{
	Q_OBJECT

public:
	// 机器人状态
	enum robotState
	{
		RS_Ready,                // 就绪
		RS_Move,                 // 运动
		RS_Disabled,             // 去使能
		RS_PowerOff,             // 断电
		RS_ControllerDisconnected, // 控制器断开
		RS_EmergencyStop,        // 急停
		RS_CollisionStop,        // 碰撞停车
		RS_Error                 // 错误
	};
	Q_ENUM(robotState)

		explicit RobotStateWarningDialog(QWidget* parent = nullptr);
	~RobotStateWarningDialog();

	// 设置机器人状态信息
	void setRobotStateInfo(robotState state, const QString& message = "");

	// 更新状态标签（供外部调用）
	void updateStatusLabel(const QString& status);

	// 获取UI控件的指针（供外部访问）
	QPushButton* getRobotEscapeButton() const;

signals:
	// 恢复操作按钮的按下和释放信号
	void robotEscapeButtonPressed();
	void robotEscapeButtonReleased();

private:
	QString getRobotStateName(robotState state);
	QString getRobotStateDescription(robotState state);

	// 根据机器人状态更新UI
	void updateUIForRobotState();

	bool m_escapeButtonClicked;  // 按钮是否已被点击的标志位

private:
	Ui::RobotStateWarningDialog* ui;
	QWidget* m_contentWidget;
	robotState m_robotState;

protected:
	void showEvent(QShowEvent* event) override;

private slots:
	void onRobotEscapeButtonPressed();   // 内部槽函数处理按下
	void onRobotEscapeButtonReleased();  // 内部槽函数处理释放
};

#endif // ROBOTSTATEWARNINGDIALOG_H  

