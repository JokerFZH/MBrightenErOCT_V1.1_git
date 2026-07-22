#pragma once
#ifndef QUICKSETTINGDIALOG_H  
#define QUICKSETTINGDIALOG_H  

#include <QDialog>  
#include <QSlider>  
#include <QLabel>  
#include <QLineEdit>  
#include <QPushButton>  
#include <QTimer>
#include <QMessageBox>
#include "ui_QuickSettingDialog.h"  
#include "../Common/Pubh/CfgPara.h"
#include "MotorCtrl.h"

namespace Ui {
	class QuickSettingDialog;
}

class QuickSettingDialog : public QDialog
{
	Q_OBJECT

public:
	explicit QuickSettingDialog(QWidget* parent = nullptr);
	~QuickSettingDialog();

	// 获取各参数值的方法  
	int getGrayValue() const;
	int getContrastA() const;
	int getContrastB() const;
	double getA2() const;
	double getA3() const;
	// 初始化UI控件  
	void initializeUI();
	void setTitle(QString title);
	void setCurrentMode(bool octa, QString configKey);
	void setRadioButtonChecked(bool isValueMode);
	void setMaxValueText(const QString& text);
	void setMinValueText(const QString& text);
	void loadOCTProcessParams();		// 加载 OCTProcessParams 配置到界面

private slots:
	// 滑动条值变化的槽函数  
	void onGrayValueChanged(int value);
	void onContrastAChanged(int value);
	void onContrastBChanged(int value);

	// 滑动条值变化后保存配置文件
	void onGrayValueSliderReleased();
	void onContrastASliderReleased();
	void onContrastBSliderReleased();

	// 按钮点击的槽函数  
	void onColorDispersionClicked();
	void onCaptureBackgroundClicked();

	// 加减按钮的槽函数
	void onGrayValueMinusClicked();
	void onGrayValuePlusClicked();
	void onContrastAMinusClicked();
	void onContrastAPlusClicked();
	void onContrastBMinusClicked();
	void onContrastBPlusClicked();

	// 偏振片A - 按下和释放（持续运动）
	void onPolarizerAMinusPressed();
	void onPolarizerAMinusReleased();
	void onPolarizerAPlusPressed();
	void onPolarizerAPlusReleased();
	void onPolarizerAResetClicked();

	// 偏振片B - 按下和释放（持续运动）
	void onPolarizerBMinusPressed();
	void onPolarizerBMinusReleased();
	void onPolarizerBPlusPressed();
	void onPolarizerBPlusReleased();
	void onPolarizerBResetClicked();

	// 更新偏振片位置显示
	void updatePolarizerPositions();
	// groupBox 内控件槽函数
	void onRadioButtonToggled(bool checked);			// 数值/百分比模式切换
	void onMaxRatioSliderChanged(int value);			// 高值比率滑块
	void onMinRatioSliderChanged(int value);			// 低值比率滑块
	void onMaxRatioSliderReleased();					// 高值比率滑块释放
	void onMinRatioSliderReleased();					// 低值比率滑块释放
	void onMaxRatioMinusClicked();						// 高值比率减
	void onMaxRatioPlusClicked();						// 高值比率加
	void onMinRatioMinusClicked();						// 低值比率减
	void onMinRatioPlusClicked();						// 低值比率加
	void onSaveValueClicked();							// 保存按钮
	void onLoadParamsClicked();							// 加载配置按钮
	void onOCTParamsDataUpdated();

private:
	Ui::QuickSettingDialog* ui;

	// 连接信号和槽  
	void connectSignalsSlots();

	QTimer* grayMinusTimer;
	QTimer* grayPlusTimer;
	QTimer* contrastAMinusTimer;
	QTimer* contrastAPlusTimer;
	QTimer* contrastBMinusTimer;
	QTimer* contrastBPlusTimer;

	QTimer* saveConfigTimer;
	QTimer* updatePositionTimer;  // 用于更新偏振片位置显示

	// 长按状态标志
	bool isLongPressing;

	void saveConfiguration();

	MotorCtrl* polarizerACtrl;  // 偏振片A(CAN ID = 1)
	MotorCtrl* polarizerBCtrl;  // 偏振片B(CAN ID = 2)

	// groupBox 内定时器
	QTimer* maxRatioMinusTimer;
	QTimer* maxRatioPlusTimer;
	QTimer* minRatioMinusTimer;
	QTimer* minRatioPlusTimer;

	// 当前模式：true=数值模式, false=百分比模式
	bool m_isValueMode;
	bool m_curIsOCTA;
	QString m_configKey;		// "3mm", "6mm", "12mm"
	int m_configIndex;			// 0=3mm, 1=6mm, 2=12mm

	// 验证低值是否低于高值
	bool validateMinMaxValues();  // 返回 true 表示验证通过
	void showValueErrorDialog();  // 显示错误弹窗

signals:
	void grayValueChanged(int grayValue);
	void dispersion();
	void CaptureBackgroundSig();

};

#endif // QUICKSETTINGDIALOG_H