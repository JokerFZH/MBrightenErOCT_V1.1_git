#include "SignalControl.h"  

SignalControl::SignalControl(QWidget* parent)
	: QWidget(parent) {
	ui.setupUi(this);

	ui.lineEdit_preExposure->setDisabled(true);
}

// SignalControl.cpp 实现  

void SignalControl::updateFromUI()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;
	// 从界面控件提取数据并更新到配置类中  
	config->fXMaxV = ui.lineEdit_xvoltage->text().toDouble();  // X电压  
	config->fYMaxV = ui.lineEdit_yvoltage->text().toDouble();  // Y电压  
	config->fXScaleVM = ui.lineEdit_xfactor->text().toDouble();  // X因子  
	config->fYScaleVM = ui.lineEdit_yfactor->text().toDouble();  // Y因子  
	config->grabertb = ui.lineEdit_graber->text().toInt();  // Graber  
	config->sPhyChannel = ui.lineEdit_channel->text().toStdString();  // 通道名称  
	config->uiUpdateRate = ui.lineEdit_dacrate->text().toInt();  // DAC更新速率  

	config->fExposureTime = 1.0 / config->uiUpdateRate;
	ui.lineEdit_preExposure->setText(QString::number(config->fExposureTime, 'f', 8));  // 曝光时间  
	//config->fExposureTime = ui.lineEdit_preExposure->text().toDouble();  // 曝光时间  
	config->fWaveEffi = ui.lineEdit_waveform->text().toDouble();  // 波形效率  
	//config->fBackFlyStep = ui.lineEdit_axialResolution->text().toDouble();  // 轴分辨率
	config->fBackFlyStep = ui.lineEdit_fBackFlyStep->text().toDouble();
	config->m_cfgIsChange = true;
}

void SignalControl::updateToUI()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;

	// 将配置信息加载到界面控件  
	ui.lineEdit_xvoltage->setText(QString::number(config->fXMaxV, 'f', 2));  // X电压  
	ui.lineEdit_yvoltage->setText(QString::number(config->fYMaxV, 'f', 2));  // Y电压  
	ui.lineEdit_xfactor->setText(QString::number(config->fXScaleVM, 'f', 2));  // X因子  
	ui.lineEdit_yfactor->setText(QString::number(config->fYScaleVM, 'f', 2));  // Y因子  
	ui.lineEdit_graber->setText(QString::number(config->grabertb));  // Graber  
	ui.lineEdit_channel->setText(QString::fromStdString(config->sPhyChannel));  // 通道名称  
	ui.lineEdit_dacrate->setText(QString::number(config->uiUpdateRate));  // DAC更新速率  
	ui.lineEdit_preExposure->setText(QString::number(config->fExposureTime, 'f', 8));  // 曝光时间  
	ui.lineEdit_waveform->setText(QString::number(config->fWaveEffi, 'f', 2));  // 波形效率  
	//ui.lineEdit_axialResolution->setText(QString::number(config->fBackFlyStep, 'f', 2));  // 轴分辨率  
	ui.lineEdit_fBackFlyStep->setText(QString::number(config->fBackFlyStep, 'f', 2));  // 轴分辨率  
}
void SignalControl::on_btResetDAQ_clicked()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;
	config->m_isResetDAQBoard = true;
}

void SignalControl::showEvent(QShowEvent* event)
{
	updateToUI();
	QWidget::showEvent(event);
}