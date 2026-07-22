
#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_MBrightenErOCT.h"
#include "baseWindow.h"
#include "../Controller/Controller.h"
#include <QStackedWidget>
#include <QMenu>

#include "MainPatientManage.h"
#include "MainOCTAcquire.h"
#include "RobotMoreDetail.h"
#include "UserSettingDialog.h"

#include <vtkOpenGLRenderWindow.h>
#include "vtkInteractorStyleTrackballCamera.h"
#include <vtkAutoInit.h>
#include <QVTKOpenGLNativeWidget.h>

#include "OCTConfigDialog.h"
#include "QuickSettingDialog.h"  
#include "../PatientManagement/PatientManager.h"
#include "MotorCtrlForm.h"
#include "../OCTScanResultsShow/OCTScanResultsShow.h"
#include "../DBControl/CurContext.h"
#include "../DBControl/ExamRecordManager.h"
#include "LoginSetting.h"
#include "RobotAdvancedSettingDialog.h"
#include "StorageConfiguration.h"
#include "SwitchDialog.h"
#include "../Migration/UI/MigrationMonitorWidget.h"
#include "../Migration/UI/MigrationWarningDialog.h"
#include "RobotStateWarningDialog.h"

class GOYI_3DViewer;
class OCTScanResultsShow;

class MBrightenErOCT : public BaseWindow
{
    Q_OBJECT

public:
    MBrightenErOCT(QWidget* parent = nullptr);
    ~MBrightenErOCT();
    virtual void NewTitleBar();

    // 机器人状态机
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
        void setRobotState(robotState state);

private:
    Ui::MBrightenErOCTClass ui;

    //MainPatientManage* m_mainPatienManage;
    PatientManager* m_patienManage;
    MainOCTAcquire* m_mainOCTAcquire;
    //GOYI_3DViewer   *m_3DVirwer;
    OCTScanResultsShow* p_OCtResultShowWidget;
    QPushButton* ButtonPatientManage;		//病历管理按钮;
    QPushButton* ButtonOCT;		//采图按钮;
    QPushButton* ButtonAnalysis;		//分析按钮;
    //QPushButton* ButtonReport;		//分析按钮;
    QLabel* lbOCTFrameRate;
    QLabel* lbCameraFrameRate;       // 相机帧率显示（左、中、右）
    QLabel* lbRobotFrameRate;
    QLabel* m_lbRobotStateIcon;      // 标题栏RobotState
    QLabel* m_lbRobotStateText;      // 标题栏RobotState文字
    int   m_isShowRealRate=0;//是否显示真实的帧率

    QStackedWidget* stackedWidgetMain;

    // 创建菜单
    QMenu* menuMore;
    // 菜单项
    QAction* m_actionOCTConfig;       // OCT配置
    QAction* m_actionOCTQuickSetting; // OCT快设
    QAction* m_actionMotorControl;    // 电机控制
    QAction* m_actionRobotConfig;     // 机器人配置
    QAction* m_actionRobotAdvanced;   // 机器人高级设置
    QAction* m_actionStorageConfig;   // 数据备份设置
    QAction* m_actionSwitchControl;   // 电磁锁控制
    QAction* m_actionMigrationMonitor; // 数据迁移监控
    QAction* m_actionDebugTest; // 调试测试
    QTimer* m_timer;
    unsigned long long m_timerCnt = 0;

    QuickSettingDialog* m_quickSettingDialog;
    OCTConfigDialog* m_OCTConfigDialog;
    MotorCtrlForm* m_refArmCtrlForm;
    UserSettingDialog* m_userSettingDialog;
    LoginSetting* m_loginSettingDialog;
    RobotMoreDetail* m_robotMoreDetail;
    RobotAdvancedSettingDialog* m_robotAdvancedSettingDialog;
    StorageConfiguration* m_storageConfigDialog;
    SwitchDialog* m_switchDialog;
    MigrationMonitorWidget* m_migrationMonitorWidget;
    MigrationWarningDialog* m_migrationWarningDialog;
    RobotStateWarningDialog* m_robotStateWarningDialog;

private:
    int calcAge(const QDate& birth, const QDate& now = QDate::currentDate());
    void moveDialogByRatio(QDialog* dialog, double xRatio, double yRatio); // 指定弹窗生成位置
    int m_lastIndex = 0;
    void updateOCTButtonState();
    void updateMenuVisibility(); // 根据用户权限更新菜单项可见性
    void setRobotStateUI(const QString& text);

public slots:
    // 迁移监控
    void onCapacityThresholdReached(qint64 usedSpaceGB, qint64 thresholdGB);
    void onScheduledMigrationDue(const QDateTime& lastMigrationTime);
    void ExposureTime(int exposuretime[3]);

private slots:
    void onPatientSelectionChanged(bool hasSelection);
    void on_ButtonPatientManage_clicked()
    {
		if (stackedWidgetMain->currentWidget() == m_patienManage)
		{
			ButtonPatientManage->setChecked(true);		//病历管理按钮;
			return;
		}
        // 切换界面是检查线程是否停止
        if (stackedWidgetMain->currentWidget() == p_OCtResultShowWidget)
        {
            if (!p_OCtResultShowWidget->checkAndThreadStop())
            {
                return;
            }
        }
        stackedWidgetMain->setCurrentWidget(m_patienManage);

		ButtonPatientManage->setChecked(true);		//病历管理按钮;
    }
    void on_ButtonOCT_clicked()
	{
		if (stackedWidgetMain->currentWidget() == m_mainOCTAcquire)
		{
			ButtonOCT->setChecked(true);;		        //采图按钮;
			return;
		}
        // 切换界面是检查线程是否停止
        if (stackedWidgetMain->currentWidget() == p_OCtResultShowWidget)
        {
            if (!p_OCtResultShowWidget->checkAndThreadStop())
            {
                return;
            }
        }
        // 与双击跳转的逻辑，确保一致性
        const ExamReport& report = CurContext::GetInstance()->curExamReport();
        onPatientTableItemSelected(report.exam_id);
		stackedWidgetMain->setCurrentWidget(m_mainOCTAcquire);

		ButtonOCT->setChecked(true);;		        //采图按钮;
    }
    void on_ButtonAnalysis_clicked()
	{
		if (stackedWidgetMain->currentWidget() == p_OCtResultShowWidget)
		{
			ButtonAnalysis->setChecked(true);;		    //分析按钮;
			return;
		}
        //获取默认值
        stackedWidgetMain->setCurrentWidget(p_OCtResultShowWidget);
        auto report = CurContext::GetInstance()->curExamReport();
        auto recordList = ExamRecordManager::GetInstance()->getRecordsByExamId(report.exam_id);
        if (recordList.isEmpty())
        {
            ExamRecord record;
            p_OCtResultShowWidget->SetPatientInfo(record);
        }
        else
        {
            auto record = recordList.last();
            p_OCtResultShowWidget->SetPatientInfo(record);
        }

		ButtonAnalysis->setChecked(true);;		    //分析按钮;
    }
    void on_ButtonReport_clicked()
    {
        stackedWidgetMain->setCurrentIndex(3);
    }

    void onButtonMoreClicked()
    {
        // 更新菜单项的可见性
        updateMenuVisibility();
        // 在按钮的位置显示菜单
        QPoint pos = m_titleBar->mapToGlobal(QPoint(m_titleBar->GetMorePos().x(), m_titleBar->height()));
        menuMore->exec(pos);
    }
    void onButtonAdmClicked();
    void showUserSettingDialog();
    void onMenuRobotMoreDetailClicked();

    void showSwitchUserDialog();
    void onMenuOCTConfigTriggered();
    void onMenuOCTQuickSettingTriggered();
    void onMenuRefArmCtrlFormTriggered();
    void onMenuRobotAdvancedSettingTriggered();
    void Timer100MSProcessSlot();
    void showResultWidget();

    void onPatientTableItemDoubleClicked(int examId);
    void onPatientTableItemSelected(int num);
    void onStackedIndexChanged(int index);
    void onMenuStorageConfigTriggered();
    void onMenuSwitchDialogTriggered();
    void onMenuMigrationMonitorTriggered();
    void onMenumDebugTestTriggered();

protected:
    void keyPressEvent(QKeyEvent* event) override;   // 按键按下
    void keyReleaseEvent(QKeyEvent* event) override; // 按键释放
    void closeEvent(QCloseEvent* event) override;    // 关闭事件处理
};
