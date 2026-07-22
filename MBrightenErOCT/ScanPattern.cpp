#include "ScanPattern.h"  

ScanPattern::ScanPattern(QWidget* parent)
	: QWidget(parent) {
	ui.setupUi(this);
}

void ScanPattern::updateFromUI()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;

	// ===== 基础扫描参数 =====
	config->uiNumAscan = ui.lineEdit_NoAs->text().toInt();
	config->uiNumBscan = ui.lineEdit_NoBs->text().toInt();
	config->uiNumBscanCfg = config->uiNumBscan;
	config->uiNumPixel = ui.lineEdit_NoPixel->text().toInt();

	// ===== 扫描增强参数 =====
	config->uiNumBscanAvg = ui.lineEdit_bscanaverage->text().toInt();
	config->uiNumBscanRepeat = ui.lineEdit_bscanrepeat->text().toInt();
	config->uiNumBcgrFrame = ui.lineEdit_NoBcgrs->text().toInt();

	// ===== 振镜X轴参数 =====
	//config->fXOffsetV = ui.lineEdit_xoffset->text().toDouble();
	config->fXOffsetVCfg = ui.lineEdit_xoffset->text().toDouble();
	config->fXRangeV = ui.lineEdit_xrange->text().toDouble();
	config->fXRangeVCfg = config->fXRangeV;
	config->iXDirCfg = ui.lineEdit_XDir->text().toInt();

	// ===== 振镜Y轴参数 =====
	//config->fYOffsetV = ui.lineEdit_yoffset->text().toDouble();
	config->fYOffsetVCfg = ui.lineEdit_yoffset->text().toDouble();
	config->fYRangeV = ui.lineEdit_yrange->text().toDouble();
	config->fYRangeVCfg = config->fYRangeV;
	config->iYDirCfg = ui.lineEdit_YDir->text().toInt();

	// ===== 圆形扫描参数 =====
	// 圆心位置
	//config->fXc = ui.lineEdit_Xc->text().toDouble();
	//config->fYc = ui.lineEdit_Yc->text().toDouble();
    config->fXc = config->fXOffsetVCfg;
	config->fYc = config->fYOffsetVCfg;


	// 半径参数
	config->fRi = ui.lineEdit_Ri->text().toDouble();
	config->fRo = ui.lineEdit_Ro->text().toDouble();
	config->fRScatter = ui.lineEdit_R->text().toDouble();

	// 圆形扫描计数
	config->uiAc = ui.lineEdit_Ac->text().toInt();
	config->uiBc = ui.lineEdit_Bc->text().toInt();
	config->uiNs = ui.lineEdit_Ns->text().toInt();

	// 其他参数
	config->fPc = ui.lineEdit_Pc->text().toDouble();

	config->m_cfgIsChange = true;
}

void ScanPattern::updateToUI()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;
	// ===== 基础扫描参数 =====
	ui.lineEdit_NoAs->setText(QString::number(config->uiNumAscan));
	ui.lineEdit_NoBs->setText(QString::number(config->uiNumBscanCfg));
	ui.lineEdit_NoPixel->setText(QString::number(config->uiNumPixel));

	// ===== 扫描增强参数 =====
	ui.lineEdit_bscanaverage->setText(QString::number(config->uiNumBscanAvg));
	ui.lineEdit_bscanrepeat->setText(QString::number(config->uiNumBscanRepeat));
	ui.lineEdit_NoBcgrs->setText(QString::number(config->uiNumBcgrFrame));

	// ===== X轴参数 =====
	ui.lineEdit_xoffset->setText(QString::number(config->fXOffsetVCfg, 'f', 2));
	ui.lineEdit_xrange->setText(QString::number(config->fXRangeV, 'f', 2));
	ui.lineEdit_XDir->setText(QString::number(config->iXDir));

	// ===== Y轴参数 =====
	ui.lineEdit_yoffset->setText(QString::number(config->fYOffsetVCfg, 'f', 2));
	ui.lineEdit_yrange->setText(QString::number(config->fYRangeVCfg, 'f', 2));
	ui.lineEdit_YDir->setText(QString::number(config->iYDir));

	// ===== 圆形扫描参数 =====
	// 圆心位置
	ui.lineEdit_Xc->setText(QString::number(config->fXc, 'f', 2));
	ui.lineEdit_Yc->setText(QString::number(config->fYc, 'f', 2));

	// 半径参数
	ui.lineEdit_Ri->setText(QString::number(config->fRi, 'f', 2));
	ui.lineEdit_Ro->setText(QString::number(config->fRo, 'f', 2));
	ui.lineEdit_R->setText(QString::number(config->fRScatter, 'f', 2));

	// 圆形扫描计数
	ui.lineEdit_Ac->setText(QString::number(config->uiAc));
	ui.lineEdit_Bc->setText(QString::number(config->uiBc));
	ui.lineEdit_Ns->setText(QString::number(config->uiNs));

	// 其他参数
	ui.lineEdit_Pc->setText(QString::number(config->fPc, 'f', 2));
}
void ScanPattern::showEvent(QShowEvent* event)
{
	updateToUI();
	QWidget::showEvent(event);
}
