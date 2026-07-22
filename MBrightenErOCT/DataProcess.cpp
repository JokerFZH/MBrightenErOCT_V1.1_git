#include "DataProcess.h"  
#include <limits>

DataProcess::DataProcess(QWidget* parent)
	: QWidget(parent) {
	ui.setupUi(this);
	// Validators
	m_cropStartValidator = new QIntValidator(1, std::numeric_limits<int>::max(), this);
	ui.lineEdit_cropStart->setValidator(m_cropStartValidator);
	m_cropEndValidator = new QIntValidator(this);
	updateCropEndMaxHintAndValidator();
}


void DataProcess::updateFromUI() 
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;

	// 从界面控件提取数据并更新到配置类  
	//config->dispA2 = ui.lineEdit_lambda0->text().toDouble();
	//config->dispA3 = ui.lineEdit_lambdak->text().toDouble();
	config->dispA2 = ui.lineEdit_DispA2->text().toDouble();
	config->dispA3 = ui.lineEdit_DispA3->text().toDouble();
	

	config->grayLevel = ui.lineEdit_grayLevel->text().toInt();
	config->cameraEndPixel = ui.lineEdit_camEndPixel->text().toInt();
	config->contrastA = ui.lineEdit_contrastA->text().toInt();
	config->contrastB = ui.lineEdit_contrastB->text().toInt();
	config->crop_percent = ui.lineEdit_cropping_percent->text().toDouble();
	config->batchAscans = ui.lineEdit_Abatch->text().toInt();
	config->batchFrames = ui.lineEdit_Bbatch->text().toInt();
	config->median_filter_size = ui.lineEdit_median_filter->text().toInt();
	config->h_cutting_num = ui.lineEdit_H_cutting_num->text().toInt();
	config->t_cutting_num = ui.lineEdit_T_cutting_num->text().toInt();
	config->startPixel = ui.lineEdit_cropStart->text().toInt();
	config->endPixel = ui.lineEdit_cropEnd->text().toInt();
	config->cameraStartPixel = ui.lineEdit_camStartPixel->text().toInt();
	config->bg_noise = ui.lineEdit_noise->text().toDouble();
	config->bg_mask_correct = ui.lineEdit_bg_mask_correct->text().toDouble();
	config->uiPolarInnerNum = ui.lineEdit_Inner1Num->text().toInt();
	config->uiPolarOuterNum = ui.lineEdit_Outer0Num->text().toInt();

	// 更新特殊控件的数据  
	config->uiPolarDir = ui.checkBox_PolarDir->isChecked();
	config->uiPolarScaling = ui.spinBox_PolarScale->value();
	config->m_cfgIsChange = true;
}

void DataProcess::updateToUI()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;

	// 从配置赋值到控件  
	ui.lineEdit_lambda0->setText(QString::number(0, 'f', 2));
	ui.lineEdit_lambdak->setText(QString::number(0, 'f', 2));
	ui.lineEdit_DispA2->setText(QString::number(config->dispA2, 'f', 8));
	ui.lineEdit_DispA3->setText(QString::number(config->dispA3, 'E', 6));

	ui.lineEdit_grayLevel->setText(QString::number(config->grayLevel));
	ui.lineEdit_camEndPixel->setText(QString::number(config->cameraEndPixel));
	ui.lineEdit_contrastA->setText(QString::number(config->contrastA));
	ui.lineEdit_contrastB->setText(QString::number(config->contrastB));
	ui.lineEdit_cropping_percent->setText(QString::number(config->crop_percent, 'f', 2));
	ui.lineEdit_Abatch->setText(QString::number(config->batchAscans));
	ui.lineEdit_Bbatch->setText(QString::number(config->batchFrames));
	ui.lineEdit_median_filter->setText(QString::number(config->median_filter_size));
	ui.lineEdit_H_cutting_num->setText(QString::number(config->h_cutting_num));
	ui.lineEdit_T_cutting_num->setText(QString::number(config->t_cutting_num));
	ui.lineEdit_cropStart->setText(QString::number(config->startPixel));
	ui.lineEdit_cropEnd->setText(QString::number(config->endPixel));
	ui.lineEdit_camStartPixel->setText(QString::number(config->cameraStartPixel));
	ui.lineEdit_noise->setText(QString::number(config->bg_noise, 'f', 2));
	ui.lineEdit_bg_mask_correct->setText(QString::number(config->bg_mask_correct, 'f', 2));
	ui.lineEdit_Inner1Num->setText(QString::number(config->uiPolarInnerNum));
	ui.lineEdit_Outer0Num->setText(QString::number(config->uiPolarOuterNum));
 
	ui.checkBox_PolarDir->setChecked(config->uiPolarDir);
	ui.spinBox_PolarScale->setValue(config->uiPolarScaling);

	// 更新 cropEnd 上限和提示
	updateCropEndMaxHintAndValidator();

	ui.lineEdit_usedPixels->setText(QString::number(config->cameraEndPixel - config->cameraStartPixel + 1));
}

void DataProcess::updateCropEndMaxHintAndValidator()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;

	int maxVal = 2048; // default for 3mm
	// 根据当前相机像素范围判断扫描深度，并设置最大值
	if (config->cameraEndPixel <= 4096) {
		maxVal = 2048; // 3mm
	}
	else if (config->cameraEndPixel <= 4096) {
		maxVal = 2048; // 6mm
	}
	else {
		maxVal = 3072; // 12mm 及以上按 12mm 限制
	}

	if (!m_cropEndValidator) {
		m_cropEndValidator = new QIntValidator(this);
	}
	m_cropEndValidator->setRange(1, maxVal);
	ui.lineEdit_cropEnd->setValidator(m_cropEndValidator);

	// 更新占位提示（placeholderText）
	ui.lineEdit_cropEnd->setPlaceholderText(QString("Max:  %1").arg(maxVal));

	// 若当前数值超过最大值，则回退到最大值
	bool ok = false;
	int curVal = ui.lineEdit_cropEnd->text().toInt(&ok);
	if (ok && curVal > maxVal) {
		ui.lineEdit_cropEnd->setText(QString::number(maxVal));
	}
}

void DataProcess::showEvent(QShowEvent* event) 
{
	updateToUI();
	QWidget::showEvent(event);
}

