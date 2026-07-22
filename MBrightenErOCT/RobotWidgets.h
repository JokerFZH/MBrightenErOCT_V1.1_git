#pragma once

#include <QWidget>
#include "ui_RobotWidgets.h"
#include "CfgPara.h"
#include "../DBControl/Common.h"
#include "RobotSystemCtrl.h"
#include "SettingInfo.h"
#include "FixationLampController.h"
#include <QTimer>
#include <QCheckBox>

class SingularityWarningDialog;

class FixationLampLabel;
class RobotWidgets : public QWidget
{
    Q_OBJECT


    void setAllGroupBoxesNoBorder(QWidget* parent) {
        for (QObject* child : parent->children()) {
            QGroupBox* groupBox = qobject_cast<QGroupBox*>(child);
            if (groupBox) {
                groupBox->setStyleSheet("QGroupBox { border: 0px; }");
            }

            QLabel* label = qobject_cast<QLabel*>(child);
            if (label) {
                label->setStyleSheet("QGroupBox { border: 0px; }");
            }

            QWidget* widget = qobject_cast<QWidget*>(child);
            if (widget) {
                setAllGroupBoxesNoBorder(widget);
            }
        }
    }
public:
    RobotWidgets(QWidget *parent = nullptr);
    ~RobotWidgets();
    void setRobotSystemCtrl(RobotSystemCtrl* ctrl);

	void setPatientInfo(
        int currentExamId,
		const QString& patientId,
		const QString& name,
		const QString& sampleIndex,
		int gender,  // 0男 1女 
        int age
        );

	QString getPatientId()    const;
	QString getPatientName()  const;
	QString getSampleIndex()  const;
	int getGender()           const;
	int getAge()              const;
    int getCurrentExamItemId() const;
	bool    isLeftEyeChecked() const;     
	bool    isRightEyeChecked() const;
    int getCurrentExamId() const;
    void UpDataUI();

	bool isCameraPreviewChecked() const;
	void setCameraPreviewChecked(bool checked);
	int getLightModeId() const;           
	void setLightModeId(int id);          
	int getCheckedExamItemId() const;
	void setCheckedExamItemId(int id);
    void setCheckedExamItemIdSilently(int id);  // 静默设置，不触发事件，用于随访模式
	int getStrengthId() const;
	void setStrengthId(int id);

	double getRequireAngleX() const;
    double getRequireAngleY() const;

	// 获取当前注视角度
    double getFixationAngleX() const;
    double getFixationAngleY() const;

    // 随访模式专用
    void applyFollowUpFixationAngle();           // 随访模式：应用随访的注视角度
    float m_MoveRx = 0;
    float m_MoveRy = 0;

    FixationLampLabel* getFixationLampLabel() const;
    void setFixationAngles(double angleX, double angleY);
    void setExpectedFixationAngle(double angleX, double angleY);     // 设置期望角度（OCT拍摄参数）
    void saveExpectedAngleToDatabase(double angleX, double angleY);  // 保存期望角度到FixationAngle数据库
	// 统一的状态同步
	void syncFixationAngleToHardware(double angleX, double angleY); // 同步引导角度到硬件和UI
    void handleExamItemChanged(int examItemId);    // 检查项目改变时的处理

    //提供一个获取按钮的公有方法
    QPushButton* getBtSysAcq();
    QPushButton* getBtbtRobInitPos();

    bool isFixationScanChecked() const;
    
    // 更新采集相关控件的禁用状态（采集中禁用，采集完成或失败时启用）
    void updateAcquisitionControlsState(bool enabled);
    void setEyeType(int eyeType);
    bool getMode();
private:
    Ui::RobotWidgetsClass ui;
    CfgPara *m_octCfgPara;

    // ===== 场景快设( tabWidget_Item->widget(3) ) =====
    enum class ScenePreset {
        Pediatric,
        Surgery,
        Normal
    };

    QButtonGroup* m_scenePresetGroup{nullptr};
    QRadioButton* m_radioPresetPediatric{nullptr};
    QRadioButton* m_radioPresetSurgery{nullptr};
    QRadioButton* m_radioPresetNormal{nullptr};

    QCheckBox*    m_cbMuteAudio{nullptr};      // 去除提示音
    QCheckBox*    m_cbFastScan{nullptr};       // 快扫
    QCheckBox*    m_cbXYReverse{nullptr};      // x/y扫描反向
    QCheckBox*    m_cbFixationScan{nullptr};   // 定眼扫描
    QCheckBox*    m_cbEyeBlinkCheck{ nullptr }; //双目稳定性检测
    QPushButton*  m_btnReversePos{nullptr};    // 反转位置
    

    void initScenePresetUi();
    void applyScenePreset(ScenePreset preset);

    SettingInfo* m_robotSetting;
    std::string m_scanMode;
    RobotSystemCtrl *m_RobotSystemCtrl;
    void paintEvent(QPaintEvent* event);
    QTimer* m_robotLongMoveTimer;
    int m_currentExamId;
    int m_curExamItemId = -1;
    QList<QRadioButton*> m_examModeButtons;
    QButtonGroup* m_buttonGroup;

    FixationLampController *m_fixationLampController{nullptr};

    // 奇异点警告对话框及定时器
    SingularityWarningDialog* m_singularityWarningDialog{nullptr};
    QTimer* m_singularityCheckTimer{nullptr};

    //当前实际的注视角度
    double gridXCurActual;
    double gridYCurActual;
    //去除提示音的checkbox

    // 保存原始扫描参数
    int m_originalNumAscan{ 0 };
    int m_originalNumBscan{ 0 };
	void setRefractionType(int refractionType);
	void setExamItemByName(const QString& itemName);

    void loadFixationAngleFromDatabase(int examItemId, int eyeType); // 普通模式：从数据库加载注视角度
    void handleEyeTypeChanged();                  // 眼别改变时的处理

private slots:
    // 奇异点紧急停止处理槽
    void onSingularityEmergencyStop(SingularityType type, const QString& message);
    
    // 定时器槽：检查奇异点状态
    void checkSingularityStatusForDialog();
    
    // 远离奇异点按钮的槽函数
    void onEscapeButtonPressed();
    void onEscapeButtonReleased();

    // 单关节微调
    void onJointStepMinusClicked();
    void onJointStepPlusClicked();

    //快扫和去除提示音的槽函数
    void onFastScanToggled(bool checked);
    void onMuteAudioToggled(bool checked);

    // 场景快设
    void onScenePresetButtonToggled(bool checked);
    void onXYReverseToggled(bool checked);
    void onFixationScanToggled(bool checked);
    void on_btReversePos_clicked();
    void onEyeBlinkToggled(bool checked);

signals:
    void AcqStart();
	void lightTypeChanged(int type);
    void configUpdated();
	void btRobInitPosClicked();
    void btSysAcqClicked();

    // 场景快设：转发到MainOCTAcquire，由其调用Controller/OCTSystemCtrl
    void xyScanDirChanged(bool forward);
    void alignStateChanged(bool checked);
    void isEyeBlinkChecked(bool checked);
public slots:
	void setActualAngle(double centerX, double centerY);
    void updateFixationPoint(double angleX, double angleY);
    void updateSampleIndexReadOnly();
	// BIT8固视灯自动调节UI同步槽函数
	void onFixationLampAutoAdjusted(double newGuideAngleX, double newGuideAngleY);
    void robotMovePost();
    void on_btFocusFace_toggled(bool checked);
    void onAcquireEnable();
    void onAcquireDisable();

private slots:
    void on_radioButton_toggled(bool checked);
    void radioButtonClicked();
    //void on_btFocusFace_clicked();
    void on_btSysAcq_clicked();
    void on_btSeat_clicked();
    void on_btStand_clicked();
    void on_btLieHalf_clicked();
    void on_btLieFlat_clicked();
    void on_btRobInitPos_clicked();
    void on_btOpenCamera_clicked();
    void slotbtCameraPreviewToggloed(bool isChecked);
    void on_btResetCamera_clicked();

    void on_btXPos_pressed();
    void on_btXNeg_pressed();
    void on_btYPos_pressed();
    void on_btYNeg_pressed();
    void on_btZPos_pressed();
    void on_btZNeg_pressed();
    void on_btRxPos_pressed();
    void on_btRxNeg_pressed();
    void on_btRyPos_pressed();
    void on_btRyNeg_pressed();
	void on_btRzPos_pressed();
	void on_btRzNeg_pressed();

    void on_btXPos_released();
    void on_btXNeg_released();
    void on_btYPos_released();
    void on_btYNeg_released();
    void on_btZPos_released();
    void on_btZNeg_released();
    void on_btRxPos_released();
    void on_btRxNeg_released();
    void on_btRyPos_released();
    void on_btRyNeg_released();
	void on_btRzPos_released();
	void on_btRzNeg_released();
    void on_btEyesTrackMode_toggled(bool checked);

    void onEyeTypeChanged();

    void on_btUseCurAngle_clicked();
    
};
