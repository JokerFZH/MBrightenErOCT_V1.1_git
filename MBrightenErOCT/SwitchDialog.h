#pragma once
#include "ui_SwitchDialog.h"
#include <QDialog>
#include <QShowEvent>
#include <QTimer>

// 前向声明
class RobotSystemCtrl;
class MaglockLogManager;

class SwitchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SwitchDialog(QWidget* parent = nullptr);
    ~SwitchDialog();

    // 设置机器人系统控制器
    void setRobotSystemCtrl(RobotSystemCtrl* robotCtrl);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    // 开关按钮点击事件
    void on_pushButton_switch_clicked();
    // 定时器更新状态
    void updateSwitchStatus();
    // 自动关闭磁锁（10秒后）
    void autoCloseMaglock();

private:
    Ui::SwitchDialog ui;
    
    // 机器人系统控制器
    RobotSystemCtrl* m_robotSystemCtrl;
    
    // 磁锁日志管理器
    MaglockLogManager* m_maglockLogManager;
    
    // 状态更新定时器
    QTimer* m_statusTimer;
    
    // 自动关闭定时器（防止电磁阀长时间闭合发烫）
    QTimer* m_autoCloseTimer;
    
    // 当前磁锁状态 (0-关闭, 1-开启)
    int m_currentMaglockState;
    
    void updateButtonText();           // 更新按钮文本
    void updateLogDisplay();           // 更新日志显示
    void recordMaglockOperation(int state); // 记录磁锁操作
};
