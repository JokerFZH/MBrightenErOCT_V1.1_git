#pragma once

#include <QWidget>
#include "ui_MainOCTAcquire.h"
#include "../RobotSystem/RobotControl/RobotSystemCtrl.h"
#include "Controller.h"
#include <qtimer.h>
#include <qsplineseries.h>
#include "OCTSystemCtrl.h"
#include <QTcpSocket> 
#include <QThread>
#include <QValueAxis>
#include "MotorCtrl.h"
#include <QLabel>
#include <QShortcut>
#include "OCTAChunking.h"
#include "SingletLine.h"
#include "Radiation.h"

#include "lensCtrl.h"
#include "BlinkNoticeDialog.h"
#include "../OCTScanResultsShow/DraggableVerticalLineWidget.h"

class ArmMoveThread;
class MainOCTAcquire : public QWidget
{
    Q_OBJECT

public:
    MainOCTAcquire(QWidget *parent = nullptr);
    ~MainOCTAcquire();

    RobotSystemCtrl* m_robotSysCtrl;
    OCTSystemCtrl* m_octSysCtrl;

    void ArmMove();
    void showMsgInfo(QString  msg);
    RobotWidgets* getRobotWidgets();
    bool cfgSet(bool bAcq = false);
    void initLightState(); // 初始化光源按钮状态

	void saveSettings();
	void loadSettings();
    void updateSampleIndexReadOnly();
    void updateFollowUIState(bool isFollow); // 更新随访标签

    MotorCtrl* m_comRefArm; // 参考臂
    MotorCtrl* m_comPolarizerA; // 偏振片A
    MotorCtrl* m_comPolarizerB; // 偏振片B

	void modelInit();//模式初始化
	void modelConnect(); // 各模式连接
    void setQlabelBackgroundPixmap(QLabel* label, QPixmap pixmap);//设置enface图片
    // 更新自定义控件显示（根据当前检测项）
    void updateCustomWidgetsDisplay();
    void setEyeType(int eyeType);
    bool getMode();


protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
	void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    Ui::MainOCTAcquireClass ui;
    void initCfgSetConnections();
    void DrawSpLineSeries();
    void DrawEysSeries();
    void SetFLowCtrl();
    void updateEndPositionUi();
    QSplineSeries* m_RawDataSpline;
    QSplineSeries *m_EyeDataSpline;
	QSplineSeries* m_xDirSpline;
	QSplineSeries* m_yDirSpline;
    BlinkNoticeDialog* m_blinkDialog;
    QValueAxis* axisX;

    QTimer* m_timerUI;

    CfgPara* m_octSettinfo;
    SettingInfo* m_robotSettingInfo;

    QTimer* m_timerFirstPos;  // 用于初定位状态的延迟执行
    bool m_firstPosTimerActive;  // 标记定时器是否激活

    // 快捷键：放大显示图像
    QShortcut* m_shortcutImageXZ;  // Alt+1 显示ImageXZ
    QShortcut* m_shortcutImageYZ;  // Alt+2 显示ImageYZ
    QShortcut* m_shortcutBaseLabel;  // Alt+3 生成实时enface
    QShortcut* m_shortcutOCTAcquire;  // 空格快捷键  采集
    QShortcut* m_shortcutRobotMovePost; // Alt+~ 机器人post移动
    QShortcut* m_shortcutAutoFocus; // z
    QShortcut* m_shortcutShowImagePupil; // Alt+0   显示瞳孔相机中的text ；抓取多目相机图像
    QString m_strMsg;

    enum ARM_MOVE_TYPE {
        ARM_MOVE_TYPE_NONE = -1,
        ARM_MOVE_TYPE_REF = 0,//相干
        ARM_MOVE_TYPE_SAMP = 1,//归位到初始位置
        ARM_MOVE_TYPE_All = 2,//自动对焦
        ARM_MOVE_TYPE_MANUAL = 3,//两个轴运动到指定位置
        ARM_MOVE_TYPE_ADJUST = 4,//自动OCT对焦全流程
    } m_RamMoveType = ARM_MOVE_TYPE_NONE;

    bool m_RefArmMoveShouldState = false;
    bool m_SampArmMoveShouldState = false;

    long m_RefArmMoveShouldPos = 0;
    long m_SampArmMoveShouldPos = 0;
    ArmMoveThread *m_ArmMoveThread;
    QString m_currentConfigKey;
     
     //OCTA分块显示类
	Radiation* m_radiation;
    OCTAChunking* m_octaChunking = nullptr;
    OCTAChunking* m_octaChunkingBackup = nullptr;
	DraggableVerticalLineWidget* m_imageXZVerticalLine = nullptr;
	DraggableVerticalLineWidget* m_imageYZVerticalLine = nullptr;
    SingletLine* m_singletLine;
    QPoint m_backupFrameOffset; // 备份分块相对于Label的偏移量（外部传入）
    //unique_ptr<OCTAChunking> m_octaChunking;  // 独占所有权
    //unique_ptr<SingletLine> m_singletLine;    // 独占所有权

     bool m_CameraStute = true;

    // 临时切换到3mm后，在采集完成后恢复6mm
    bool m_restore6mmAfterAcq = false;
    bool m_wasAcquiring = false;
    bool m_refArmMovingByMouse = false;
    bool m_linesInitialized = false;

public  slots:
        void changePicture(bool checked);//左右眼图片切换
        void enableBtAllArmStatus(bool b);
        QString getCurrentScanDepth() const { return m_currentConfigKey; }
        //void faceTraceToggleSigHandle(bool toggled);
private slots:
        void updateUISlot25MS();
        void on_btOCTPreview_toggle(bool isChecked);
        void on_btOCTCapture_toggle(bool isChecked);

        void on_btOCTAcquire_clicked();
        void onFlowCtrlClick();

        void onMouseRefArmIncrease();  // 鼠标右键长按：参考臂增加
        void onMouseRefArmDecrease();  // 鼠标左键长按：参考臂减少
        void onWheelSampArmIncrease(); // 滚轮向上：样品臂增加
        void onWheelSampArmDecrease(); // 滚轮向下：样品臂减少

        void onShowImageXZDialog();    // Alt+1 显示ImageXZ放大对话框
        void onShowImageYZDialog();    // Alt+2 显示ImageYZ放大对话框

        void on_btRef_clicked();
        void on_btSamp_clicked();
        void on_btAllArm_clicked();
        void onShowPupilCap();
        //void on_btArmManueMove_clicked();
        //void on_btArmAdjust_clicked();
        void on_pbtAddRef_clicked();
        void on_pbtSubRef_clicked();
        void on_pbtAddSamp_clicked();
        void on_pbtSubSamp_clicked();
        void baseLabelDoubleClick();
        void on_hSSampArm_valueChanged(int value);

       // void on_hSRefArm_sliderReleased();


        void onAcquireFinished(std::string currentPath);
        void onAcquireRetested(std::string currentPath);
        void onSnapCaptured(std::string currentPath);
        void on_btOCTLight_toggled(bool checked);

        void onAcqStarted();

        void on_btDAQReset_clicked();
        void on_collectCancel_clicked();

		void onRadioButton3mmClicked();
		void onRadioButton6mmClicked();
		void onRadioButton12mmClicked();
		void updateCameraConfig(const QString& configKey);
		void loadLastSelection();
		void saveCurrentSelection(const QString& configKey);
		void setRadioButtonSelection(const QString& configKey);

        void onFlowLabelClicked();
        //OCT 振镜中心偏移
        void changeOCTXYOffsetV(float x, float y);
        void changeOCTAngle(float angle);

        // 根据6mm选中与自动裁剪复选框更新ImageXZ三角形显示
        void updateTriangleDisplay();


        	//分块显示相关
    void UpdateOctaChunking(bool Blockstatus,int currentBlock);
    void OctaChunking(); 
    void onBackupFramePosUpdated(const QPoint& offset);//接收外部位置参数的槽函数（外部通过信号触发）
    void syncBackupFrameSize();// 同步备份分块的大小（与原分块保持一致）
	void chunkResetstate();


	void SingletLineShow();
	void RadiationShow();
    void LineHighlight();

    
	void handleAutoCropMode(); // 裁剪
    void showlbEnfacePic(cv::Mat p);
    void showAcqProcessNotice(unsigned int eye_blink_times, clock_t gap_time,bool clear);
    void handleUserDecision(BlinkNoticeDialog::UserAction action);
    void drawVerticalLine(QWidget* baseClass,QString type);
signals:
    void updatePatientUi(int curExamID);
	void actualAngleChanged(double centerX, double centerY);
    void configUpdated();
    void lensValueChanged(); // 液体透镜值改变信号
	void backupFramePosUpdated(const QPoint& offset); // 备份分块位置更新信号
};

class ArmMoveThread : public QThread
{
    Q_OBJECT
public:
    void SetOCTSysCtrl(MainOCTAcquire* octSysCtrl)
    {
        m_octSysCtrl = octSysCtrl;
    }
private:
    MainOCTAcquire* m_octSysCtrl;
protected:
    void run();
};

