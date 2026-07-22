#include "RobotMoreDetail.h"
#include "../RobotSystem/CppControl/FixationTrackCtrl.h"

#include <map>
#include <QDir>
#include <QMessageBox>
#include <QDebug>
#include <QtCore>
#include <QtMath>
RobotMoreDetail::RobotMoreDetail(QWidget* parent)
	: QDialog(parent)
	, m_camera(nullptr)
	, m_stereoMatch(nullptr)
{
	ui.setupUi(this);

	for (int i = 0; i < 3; ++i)
	{
		m_data[i] = cv::Mat();
	}
	m_settingInfo = SettingInfo::GetInstance();
	showInfo();
	connect(ui.okButton, &QPushButton::clicked, this, &RobotMoreDetail::onOkButtonClicked);
	connect(ui.applyButton, &QPushButton::clicked, this, &RobotMoreDetail::onApplyButtonClicked);
	connect(ui.cancelButton, &QPushButton::clicked, this, &RobotMoreDetail::onCancelButtonClicked);
	connect(ui.btSend, &QPushButton::clicked, this, &RobotMoreDetail::onSendlButtonClicked);
	connect(ui.btCapture, &QPushButton::clicked, this, &RobotMoreDetail::onCaptureButtonClicked);
}
void RobotMoreDetail::showInfo()
{
	std::map<int, QString> mapFlag;
	mapFlag.insert(std::pair<int, QString>(2, QStringLiteral("打印各节点时间信息")));
	mapFlag.insert(std::pair<int, QString>(3, QStringLiteral("打印机器人对位信息")));
	mapFlag.insert(std::pair<int, QString>(4, QStringLiteral("打印机器人伺服点位")));
	mapFlag.insert(std::pair<int, QString>(5, QStringLiteral("保存OCT采图时眼球位置")));
	mapFlag.insert(std::pair<int, QString>(6, QStringLiteral("保存OCT采图时眼球图片")));
	mapFlag.insert(std::pair<int, QString>(7, QStringLiteral("保存各项识别结果到文件")));
	QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
	sizePolicy.setHorizontalStretch(0);
	sizePolicy.setVerticalStretch(0);

	for (auto it = mapFlag.begin(); it != mapFlag.end(); it++)
	{
		QCheckBox* ch = new QCheckBox(this);
		ch->setStyleSheet("QCheckBox{color:#f0f0f0;}"
			"QCheckBox::indicator{width: 16px;height: 16px;image: url(:/logo/resource/CheckBoxUnChecked.png);}"
			"QCheckBox::indicator:checked{width: 16px;height: 16px;image: url(:/logo/resource/CheckBoxChecked.png);}"
		);
		ch->setText(it->second);
		ch->setProperty("flag", it->first);
		m_flagCheckBoxMap[it->first] = ch;
		sizePolicy.setHeightForWidth(ch->sizePolicy().hasHeightForWidth());
		ch->setSizePolicy(sizePolicy);
		ui.vLayoutDebug->addWidget(ch);

		connect(ch, &QCheckBox::clicked, this, &RobotMoreDetail::onDebugFlagClick);
	}
	ui.ckAutoOpenCamera->setChecked((m_settingInfo->FlowCtrlFlag >> 9) & 0x1);
	ui.textBoxdZPupil->setText(QString::number(m_settingInfo->dZPupil));

	ui.textBoxPixelOffset_x->setText(QString::number(m_settingInfo->PixelOffset_x));
	ui.textBoxPixelOffset_y->setText(QString::number(m_settingInfo->PixelOffset_y));
	ui.textBoxZco->setText(QString::number(m_settingInfo->Z_c_o));

	ui.tbVelocityNormal->setText(QString::number(m_settingInfo->VelocityNormal));
	ui.tbAccNormal->setText(QString::number(m_settingInfo->AccNormal));
	ui.tbVelocityPrecise->setText(QString::number(m_settingInfo->VelocityPrecise));
	ui.tbAccPrecise->setText(QString::number(m_settingInfo->AccPrecise));
	ui.tbAngleVelocityPrecise->setText(QString::number(m_settingInfo->AngleVelocityPrecise));
	ui.tbAngleAccPrecise->setText(QString::number(m_settingInfo->AngleAccPrecise));

	ui.textBoxMinXY->setText(QString::number(m_settingInfo->MinXY));
	ui.textBoxMinZ->setText(QString::number(m_settingInfo->MinZ));
	ui.textBoxMinR->setText(QString::number(m_settingInfo->MinR));

}

void RobotMoreDetail::captureProcess()
{
	if (!m_camera || !m_stereoMatch || m_data == nullptr) {
		return;
	}
	emit capturePicSig(m_captureIndex++);
	return;
	bool saveRes = true;
	cv::Mat data;

	QDir().mkpath("./Capture/left");
	QDir().mkpath("./Capture/right");
	QDir().mkpath("./Capture/pupil");

	char fileName[100];

	clock_t clk;
	// --- 左目 ---
	m_camera->GetImageBuff(0, data, clk, true);
	if (ui.ckboxIsFaceRemap && ui.ckboxIsFaceRemap->isChecked()) {
		data = m_stereoMatch->match_remap(data, 0);
	}
	sprintf_s(fileName, "./Capture/left/left%02i.bmp", m_captureIndex);
	if (ui.ckboxIsEyeMatch && ui.ckboxIsEyeMatch->isChecked()) {
		saveRes &= cv::imwrite(fileName, m_data[0]);
	}
	else {
		saveRes &= cv::imwrite(fileName, data);
	}

	// --- 右目 ---
	m_camera->GetImageBuff(1, data, clk, true);
	if (ui.ckboxIsFaceRemap && ui.ckboxIsFaceRemap->isChecked()) {
		data = m_stereoMatch->match_remap(data, 1);
	}
	sprintf_s(fileName, "./Capture/right/right%02i.bmp", m_captureIndex);
	if (ui.ckboxIsEyeMatch && ui.ckboxIsEyeMatch->isChecked()) {
		saveRes &= cv::imwrite(fileName, m_data[1]);
	}
	else {
		saveRes &= cv::imwrite(fileName, data);
	}

	// --- 瞳孔 ---
	m_camera->GetImageBuff(2, data, clk,true);
	sprintf_s(fileName, "./Capture/pupil/pupil%02i.bmp", m_captureIndex);
	if (ui.ckboxIsPupilMatch && ui.ckboxIsPupilMatch->isChecked()) {
		saveRes &= cv::imwrite(fileName, m_data[2]);
	}
	else {
		saveRes &= cv::imwrite(fileName, data);
	}

	m_captureIndex++;

	QStringList res = { " save failed!", " save succeeded!" };
	QString str(fileName);
	QMessageBox msgBox(QMessageBox::Information, "保存结果", str + res[saveRes ? 1 : 0], QMessageBox::Ok, this);

	// 设置样式
	msgBox.setStyleSheet(
		"QLabel {"
		"   color: white;"
		"   font: 16pt '微软雅黑';"
		"}"
		"QPushButton {"
		"   border-radius: 10px;"
		"   background-color: #fc5b15;"
		"   color: #f0f0f0;"
		"   min-width: 40px;"
		"   min-height: 15px;"
		"   padding: 6px 18px;"
		"}"
		"QPushButton:hover {"
		"   border-radius: 10px;"
		"   background-color: #4b29af;"
		"   color: #f0f0f0;"
		"}"
		"QPushButton:checked {"
		"   border-radius: 10px;"
		"   background-color: #4b29af;"
		"   color: #f0f0f0;"
		"}"
		"QPushButton:disabled {"
		"   border-radius: 10px;"
		"   background-color: #1d2133;"
		"   color: #58514c;"
		"}"
		"QMessageBox {"
		"   background-color: #343434;"
		"   border: 2px solid #AAA;"
		"}"
	);

	msgBox.exec();
}

void RobotMoreDetail::onReadData(cv::Mat img[3])
{
	m_data[0] = img[0];
	m_data[1] = img[1];
	m_data[2] = img[2];
}

RobotMoreDetail::~RobotMoreDetail()
{

}

void RobotMoreDetail::initializeUI()
{
	ui.ckboxIsFaceRemap->setChecked(m_settingInfo->IsFaceRemap);
	ui.ckboxIsEyeMatch->setChecked(m_settingInfo->IsEyeMatch);
	ui.ckboxIsPupilMatch->setChecked(m_settingInfo->IsPupilMatch);
	ui.ckboxIsPupilRemap->setChecked(m_settingInfo->IsPupilRemap);

	ui.ckAutoOpenCamera->setChecked((m_settingInfo->FlowCtrlFlag >> 9) & 0x1);
	ui.CamreaLExposureTime->setText(QString::number(m_settingInfo->CamreaLExposureTime));
	ui.CamreaRExposureTime->setText(QString::number(m_settingInfo->CamreaRExposureTime));
	ui.MExposureTime->setText(QString::number(m_settingInfo->CamreaMExposureTime));
	ui.textBoxdZPupil->setText(QString::number(m_settingInfo->dZPupil));
	ui.textBoxPixelOffset_x->setText(QString::number(m_settingInfo->PixelOffset_x));
	ui.textBoxPixelOffset_y->setText(QString::number(m_settingInfo->PixelOffset_y));
	ui.textBoxZco->setText(QString::number(m_settingInfo->Z_c_o));

	ui.textBoxXto->setText(QString::number(m_settingInfo->X_c_o));
	ui.textBoxYto->setText(QString::number(m_settingInfo->Y_c_o));
	ui.textBoxZto->setText(QString::number(m_settingInfo->Z_t_o));

	ui.tbVelocityNormal->setText(QString::number(m_settingInfo->VelocityNormal));
	ui.tbAccNormal->setText(QString::number(m_settingInfo->AccNormal));
	ui.tbVelocityPrecise->setText(QString::number(m_settingInfo->VelocityPrecise));
	ui.tbAccPrecise->setText(QString::number(m_settingInfo->AccPrecise));
	ui.tbAngleVelocityPrecise->setText(QString::number(m_settingInfo->AngleVelocityPrecise));
	ui.tbAngleAccPrecise->setText(QString::number(m_settingInfo->AngleAccPrecise));

	ui.textBoxMinXY->setText(QString::number(m_settingInfo->MinXY));
	ui.textBoxMinZ->setText(QString::number(m_settingInfo->MinZ));
	ui.textBoxMinR->setText(QString::number(m_settingInfo->MinR));

	ui.tbCaptureCons->setText(QString::number(m_settingInfo->CaptureCons));

	for (auto it = m_flagCheckBoxMap.begin(); it != m_flagCheckBoxMap.end(); ++it)
	{
		int flagBit = it.key();
		QCheckBox* ch = it.value();
		if (ch)
		{
			bool checked = (m_settingInfo->FlowCtrlFlag & (1 << flagBit)) != 0;
			ch->setChecked(checked);
		}
	}
}

void RobotMoreDetail::SaveCfg()
{
	m_settingInfo->IsFaceRemap = ui.ckboxIsFaceRemap->isChecked();
	m_settingInfo->IsEyeMatch = ui.ckboxIsEyeMatch->isChecked();
	m_settingInfo->IsPupilMatch = ui.ckboxIsPupilMatch->isChecked();
	m_settingInfo->IsPupilRemap = ui.ckboxIsPupilRemap->isChecked();
	if (ui.ckAutoOpenCamera->isChecked())
	{
		m_settingInfo->FlowCtrlFlag |= (1U << 9);
	}
	else
	{
		m_settingInfo->FlowCtrlFlag &= ~(1U << 9);
	}
	m_settingInfo->PixelOffset_x = ui.textBoxPixelOffset_x->text().toInt();
	m_settingInfo->PixelOffset_y = ui.textBoxPixelOffset_y->text().toInt();
	m_settingInfo->Z_c_o = ui.textBoxZco->text().toFloat();
	m_settingInfo->Z_c_o_orig = ui.textBoxZco->text().toFloat();

	m_settingInfo->X_c_o = ui.textBoxXto->text().toFloat();
	m_settingInfo->Y_c_o = ui.textBoxYto->text().toFloat();
	m_settingInfo->Z_t_o = ui.textBoxZto->text().toFloat();

	m_settingInfo->VelocityNormal = ui.tbVelocityNormal->text().toDouble();
	m_settingInfo->AccNormal = ui.tbAccNormal->text().toDouble();
	m_settingInfo->VelocityPrecise = ui.tbVelocityPrecise->text().toDouble();
	m_settingInfo->AccPrecise = ui.tbAccPrecise->text().toDouble();
	m_settingInfo->AngleVelocityPrecise = ui.tbAngleVelocityPrecise->text().toDouble();
	m_settingInfo->AngleAccPrecise = ui.tbAngleAccPrecise->text().toDouble();

	m_settingInfo->MinXY = ui.textBoxMinXY->text().toDouble();
	m_settingInfo->MinZ = ui.textBoxMinZ->text().toDouble();
	m_settingInfo->MinR = ui.textBoxMinR->text().toDouble();

	m_settingInfo->CaptureCons =   ui.tbCaptureCons->text().toInt();


	m_settingInfo->CamreaLExposureTime = ui.CamreaLExposureTime->text().toInt();
	m_settingInfo->CamreaRExposureTime = ui.CamreaRExposureTime->text().toInt();
	m_settingInfo->CamreaMExposureTime = ui.MExposureTime->text().toInt();
	m_settingInfo->SaveDocDataToFile("");
}
void RobotMoreDetail::onDebugFlagClick()
{
	int bitPosition = 0;
	QCheckBox* button = qobject_cast<QCheckBox*>(sender());
	if (button)
	{
		bitPosition = button->property("flag").toInt();
	}
	else
	{
		return;
	}
	if (button->isChecked()) {
		m_settingInfo->debugFlag |= (1U << bitPosition);
	}
	else {
		m_settingInfo->debugFlag &= ~(1U << bitPosition);
	}
}

void RobotMoreDetail::onCaptureButtonClicked()
{
	captureProcess();
}

void RobotMoreDetail::CameraReady(DahengCamera* camera, stereoMatch* stereoMatch)
{
	m_camera = camera;
	m_stereoMatch = stereoMatch;
}

void RobotMoreDetail::onOkButtonClicked()
{
	SaveCfg();
	// 关闭窗口  
	accept();
}

void RobotMoreDetail::onApplyButtonClicked()
{
	int CamreaMExposureTime = ui.MExposureTime->text().toInt();
	int CamreaLExposureTime = ui.CamreaLExposureTime->text().toInt();
	int CamreaRExposureTime = ui.CamreaRExposureTime->text().toInt();
	m_settingInfo->CamreaLExposureTime = CamreaLExposureTime;
	m_settingInfo->CamreaRExposureTime = CamreaRExposureTime;
	m_settingInfo->CamreaMExposureTime = CamreaMExposureTime;
	
		int exposuretime[3] = {
			CamreaLExposureTime,
			CamreaRExposureTime,
			CamreaMExposureTime,
		};
	emit SetExposureTime(exposuretime);
	
	SaveCfg();
}

//void RobotMoreDetail::SetExposureTime()
//{
//	int MExposureTime = ui.MExposureTime->text().toInt();
//	int ElseExposuretime = ui.ElseExposuretime->text().toInt();
//	m_settingInfo->MCamreaExposureTime = MExposureTime;
//	m_settingInfo->ElseExposuretime = ElseExposuretime;
//
//	int exposuretime[3] = {
//		ElseExposuretime,
//		ElseExposuretime,
//		MExposureTime,
//	};
//	// 通过 RobotSystemCtrl 设置相机曝光时间
//	if (m_robotSysCtrl != nullptr)
//	{
//		DahengCamera* camera = m_robotSysCtrl->GetCamera();
//		if (camera != nullptr)
//		{
//			camera->SetExposureTime(exposuretime);
//		}
//	}
//}

void RobotMoreDetail::onCancelButtonClicked()
{
	reject();
}

void RobotMoreDetail::onSendlButtonClicked()
{
	// 检查输入框是否为空
	if (ui.tbI->text().isEmpty() || ui.tbJ->text().isEmpty()) {
		qWarning() << "RobotMoreDetail: tbI or tbJ is empty, operation cancelled";
		return;
	}

	// 直接将输入作为角度值（度）
	double angleX = ui.tbI->text().toDouble();  // tbI -> angleX
	double angleY = ui.tbJ->text().toDouble();  // tbJ -> angleY

	// 限制角度范围（通常固视灯的有效角度范围）
	double originalAngleX = angleX, originalAngleY = angleY;
	angleX = qBound(-30.0, angleX, 30.0);  // 限制在±30度范围内
	angleY = qBound(-30.0, angleY, 30.0);
	
	if (qAbs(originalAngleX - angleX) > 0.01 || qAbs(originalAngleY - angleY) > 0.01) {
		qWarning() << "RobotMoreDetail: Input angles clamped from (" << originalAngleX << "°," << originalAngleY 
				   << "°) to (" << angleX << "°," << angleY << "°). Valid range is ±30°.";
	}

	// 1. 将角度转换为硬件坐标并更新固视灯硬件位置
	// 使用FixationLampController的转换逻辑
	// angleX -> gridX: gridX = angleX/1.75 + 16
	// angleY -> gridY: gridY = -angleY/1.75 + 16 (Y轴反向)
	double gridX = angleX / 1.75 + 16;
	double gridY = -angleY / 1.75 + 16;
	
	// gridX -> LightY, gridY -> LightX (按照FixationLampController的映射)
	int lightX = static_cast<int>(gridY * 14.546);  // gridY -> LightX
	int lightY = static_cast<int>(gridX * 14.546);  // gridX -> LightY
	
	// 限制硬件坐标范围
	lightX = qBound(36, lightX, 444);
	lightY = qBound(36, lightY, 444);

	FixationTrackCtrl* pCtrl = FixationTrackCtrl::GetInstance();
	pCtrl->m_LightX = lightX;
	pCtrl->m_LightY = lightY;
	pCtrl->lightCtrl();

	qDebug() << "RobotMoreDetail: Set angles (" << angleX << "°," << angleY 
			 << "°) -> hardware coordinates (" << lightX << "," << lightY << ")";

	// 2. 角度值直接使用，无需转换

	// 3. 更新SettingInfo的requiredAngle_pupil（引导角度）
	SettingInfo* settings = SettingInfo::GetInstance();
	settings->requiredAngle_pupil[0] = angleX;
	settings->requiredAngle_pupil[1] = angleY;

	// 4. 同步更新期望角度相关的SettingInfo参数（gaze_X, gaze_Y）
	// 使用FixationLampController的转换逻辑保持一致性
	// angleToHardwareGazeX(angleY) -> gaze_X, angleToHardwareGazeY(angleX) -> gaze_Y
	settings->gaze_X = (angleY / 1.75 + 16) * 14.546;  // angleY -> gaze_X
	settings->gaze_Y = (angleX / 1.75 + 16) * 14.546;  // angleX -> gaze_Y

	qDebug() << "RobotMoreDetail: Updated fixation angles to (" << angleX << "°," << angleY 
			 << "°), gaze coordinates (" << settings->gaze_X << "," << settings->gaze_Y << ")";

	// 5. 发射期望角度更新信号，通知UI同步
	emit expectedAngleUpdated(angleX, angleY);
}
