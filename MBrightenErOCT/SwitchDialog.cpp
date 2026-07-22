#include "SwitchDialog.h"
#include "../RobotSystem/RobotControl/RobotSystemCtrl.h"
#include "../CppControl/robotic.h"
#include "../DBControl/MaglockLogManager.h"
#include "../DBControl/CurContext.h"
#include "../libs/HansRobot/HR_Pro.h"
#include <QMessageBox>
#include <QDebug>
#include <QDateTime>
#include <QTextCursor>

SwitchDialog::SwitchDialog(QWidget* parent)
    : QDialog(parent)
    , m_robotSystemCtrl(nullptr)
    , m_maglockLogManager(nullptr)
    , m_statusTimer(new QTimer(this))
    , m_autoCloseTimer(new QTimer(this))
    , m_currentMaglockState(0)
{
    ui.setupUi(this);
    
    // 初始化磁锁日志管理器
    m_maglockLogManager = MaglockLogManager::GetInstance();
    
    // 设置定时器，每1秒更新一次状态
    m_statusTimer->setInterval(1000);
    connect(m_statusTimer, &QTimer::timeout, this, &SwitchDialog::updateSwitchStatus);
    
    // 设置自动关闭定时器，10秒后自动关闭（防止电磁阀长时间闭合发烫）
    m_autoCloseTimer->setInterval(10000); // 10秒
    m_autoCloseTimer->setSingleShot(true); // 只触发一次
    connect(m_autoCloseTimer, &QTimer::timeout, this, &SwitchDialog::autoCloseMaglock);
    
    // 初始化按钮文本
    updateButtonText();
    
    // 更新日志显示
    updateLogDisplay();
}

SwitchDialog::~SwitchDialog()
{
    if (m_statusTimer) {
        m_statusTimer->stop();
    }
    if (m_autoCloseTimer) {
        m_autoCloseTimer->stop();
    }
}

void SwitchDialog::setRobotSystemCtrl(RobotSystemCtrl* robotCtrl)
{
    m_robotSystemCtrl = robotCtrl;
}

void SwitchDialog::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    
    // 对话框显示时开始定时器
    if (m_statusTimer) {
        m_statusTimer->start();
    }
    
    // 立即更新一次状态
    updateSwitchStatus();
    updateLogDisplay();
}

void SwitchDialog::on_pushButton_switch_clicked()
{
	if (!m_robotSystemCtrl || !m_robotSystemCtrl->GetRobotic()) {
		QMessageBox::warning(this, "警告", "机器人系统未初始化");
		return;
	}

	bool success = false;
	int newState = 0;

	// 根据当前状态执行相反操作
	if (m_currentMaglockState == 1) {
		// 当前是开启状态，执行关闭操作
		success = m_robotSystemCtrl->GetRobotic()->CloseMaglock();
		newState = 0;
		// 停止自动关闭定时器（手动关闭）
		m_autoCloseTimer->stop();
	}
	else {
		// 当前是关闭状态，执行开启操作
		success = m_robotSystemCtrl->GetRobotic()->OpenMaglock();
		newState = 1;
		// 启动10秒自动关闭定时器（防止电磁阀长时间闭合发烫）
		m_autoCloseTimer->start();
	}

	if (success) {
		// 记录操作
		recordMaglockOperation(newState);

		// 更新状态
		m_currentMaglockState = newState;
		
		// 更新按钮文本
		updateButtonText();
		
		// 更新日志显示
		updateLogDisplay();

		QString stateText = (newState == 1) ? "开启" : "关闭";
		qDebug() << "磁锁状态已" << stateText;
	}
	else {
		QMessageBox::critical(this, "错误", "磁锁状态切换失败");
	}
}

void SwitchDialog::updateSwitchStatus()
{
	if (!m_robotSystemCtrl || !m_robotSystemCtrl->GetRobotic()) {
		return;
	}

	// 读取当前磁锁状态
	int currentState = m_robotSystemCtrl->GetRobotic()->GetMaglockState();

	if (currentState != -1) { // 读取成功
		if (m_currentMaglockState != currentState) {
			m_currentMaglockState = currentState;
			updateButtonText();
		}
	}
	else {
		qDebug() << "读取磁锁状态失败";
	}
}

void SwitchDialog::updateButtonText()
{
    QString buttonText;
    if (m_currentMaglockState == 1) {
        buttonText = "关闭";
    } else {
        buttonText = "开启";
    }
    
    ui.pushButton_switch->setText(buttonText);
}

void SwitchDialog::updateLogDisplay()
{
    if (!m_maglockLogManager) {
        return;
    }
    
    const QVector<MaglockLog> logs = m_maglockLogManager->getAllLogs();
    
    QString logText;
    for (const auto& log : logs) {
        QString stateText = (log.state == 1) ? "开启" : "关闭";
        QString timeText = log.time.toString("yyyy-MM-dd hh:mm:ss");
        logText += QString("[%1] %2 - %3\n")
                      .arg(timeText)
                      .arg(log.username)
                      .arg(stateText);
    }
    
    ui.textEdit->setPlainText(logText);
    
    // 滚动到底部显示最新日志
    ui.textEdit->moveCursor(QTextCursor::End);
}

void SwitchDialog::recordMaglockOperation(int state)
{
    if (!m_maglockLogManager) {
        return;
    }
    
    // 获取当前用户名
    QString username = "系统用户"; // 默认用户名
    User* currentUser = CurContext::GetInstance()->curUser();
    if (currentUser && !currentUser->name.isEmpty()) {
        username = currentUser->name;
    }
    
    // 记录操作
    bool success = m_maglockLogManager->recordMaglockOperation(state, username);
    if (!success) {
        qDebug() << "记录磁锁操作日志失败";
    }
}

void SwitchDialog::autoCloseMaglock()
{
    if (!m_robotSystemCtrl || !m_robotSystemCtrl->GetRobotic()) {
        qDebug() << "自动关闭磁锁失败：机器人系统未初始化";
        return;
    }
    
    // 只有在当前状态为开启时才执行自动关闭
    if (m_currentMaglockState == 1) {
        bool success = m_robotSystemCtrl->GetRobotic()->CloseMaglock();
        if (success) {
            // 记录自动关闭操作
            recordMaglockOperation(0);
            
            // 更新状态
            m_currentMaglockState = 0;
            
            // 更新按钮文本
            updateButtonText();
            
            // 更新日志显示
            updateLogDisplay();
            
            qDebug() << "磁锁已自动关闭（防止电磁阀长时间闭合发烫）";
        } else {
            qDebug() << "自动关闭磁锁失败";
        }
    }
}
