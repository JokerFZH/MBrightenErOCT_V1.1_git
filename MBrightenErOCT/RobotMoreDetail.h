#pragma once

#include <QDialog>
#include "ui_RobotMoreDetail.h"
#include "SettingInfo.h"
#include "../CppControl/DahengCamera.h"
#include "opencv2/imgcodecs.hpp"
#include "../RobotSystem/CppControl/stereoMatch.h"
#include "../RobotSystem/RobotControl/RobotSystemCtrl.h"

class RobotMoreDetail : public QDialog
{
	Q_OBJECT

public:
	RobotMoreDetail(QWidget* parent = nullptr);
	~RobotMoreDetail();

public:
	void initializeUI();

private:
	SettingInfo* m_settingInfo;
	Ui::RobotMoreDetailClass ui;
	RobotSystemCtrl* m_robotSysCtrl;

	QMap<int, QCheckBox*> m_flagCheckBoxMap;
	DahengCamera* m_camera;
	stereoMatch* m_stereoMatch;
	int m_captureIndex = 0;
	cv::Mat m_data[3];
private:
	void SaveCfg();
	void onOkButtonClicked();
	void onCancelButtonClicked();
	void onSendlButtonClicked();
	void showInfo();
	void captureProcess();
	void onApplyButtonClicked();
	//void SetExposureTime();

public:
	void CameraReady(DahengCamera* camera, stereoMatch* stereoMatch);

public slots:
	void onReadData(cv::Mat img[3]);
signals:
	void SetExposureTime(int exposuretime[3]);
	void capturePicSig(int index);
	void expectedAngleUpdated(double angleX, double angleY); // 期望角度更新信号
private slots:
	void onDebugFlagClick();
	void onCaptureButtonClicked();
};
