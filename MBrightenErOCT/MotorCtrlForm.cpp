#include "MotorCtrlForm.h"
#include <QMessageBox.h>
#include <QSettings>
#include <QDomDocument>

#include "../Common/Pubh/CfgPara.h"
#include "../QtCommon/XmlCfgRecord.h"
MotorCtrlForm::MotorCtrlForm(QWidget* parent)
	: QDialog(parent)
	, ui(new Ui::MotorCtrlForm)
{
	ui->setupUi(this);

	initConnections();

	CfgPara* cfg = CfgPara::GetInstance();
	ui->refScrewPitchEdit->setText(QString::number(cfg->m_refScrewPitch));
	ui->sampleScrewPitchEdit->setText(QString::number(cfg->m_polarizerAScrewPitch));
	ui->refStepSizeEdit->setText(QString::number(cfg->m_refStepSize));


	bool ok;
	QDomDocument docSys;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
	int preData = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmMaxPulse");
	ui->leSamMaxPos->setText(QString::number(preData));

	preData = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmMaxPulse");
	ui->leRefMaxPos->setText(QString::number(preData));


	// 读取 是否自动复位电机 配置
	QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
	settings.beginGroup("MotorCtrl");
	bool autoReset = settings.value("autoReset", false).toBool();
	ui->autoReset_checkBox->setChecked(autoReset);
	settings.endGroup();

	ui->sliderLensValue->setTracking(false);
	ui->sliderLensValue->setMinimum(-12000); // -120.00 * 100
	ui->sliderLensValue->setMaximum(12000);  // 120.00 * 100  
	ui->sliderLensValue->setValue(0);        // 初始值为0
	ui->lbLensValue->setText("0.00");
	connect(ui->sliderLensValue, &QSlider::valueChanged, this, &MotorCtrlForm::LensValueChanged);
}

MotorCtrlForm::~MotorCtrlForm()
{
	delete ui;
}

void MotorCtrlForm::initConnections()
{
	//connect(ui->btnRefGoto, &QPushButton::clicked, this, &MotorCtrlForm::on_btnRefGoto_clicked);
	////connect(ui->btnRefPlus, &QPushButton::clicked, this, &MotorCtrlForm::on_btnRefPlus_clicked);
	//connect(ui->btnRefMinus, &QPushButton::clicked, this, &MotorCtrlForm::on_btnRefMinus_clicked);
	//connect(ui->btnRefZero, &QPushButton::clicked, this, &MotorCtrlForm::on_btnRefZero_clicked);
	//connect(ui->btnRefAuto, &QPushButton::clicked, this, &MotorCtrlForm::on_btnRefAuto_clicked);
	//connect(ui->btnRefStop, &QPushButton::clicked, this, &MotorCtrlForm::on_btnRefStop_clicked);

	//connect(ui->btnSamGoto, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSamGoto_clicked);
	////connect(ui->btnSamPlus, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSamPlus_clicked);
	//connect(ui->btnSamMinus, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSamMinus_clicked);
	//connect(ui->btnSamZero, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSamZero_clicked);
	//connect(ui->btnSamAuto, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSamAuto_clicked);
	//connect(ui->btnSamStop, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSamStop_clicked);

	//connect(ui->btnSyncPlus, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSyncPlus_clicked);
	//connect(ui->btnSyncMinus, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSyncMinus_clicked);

	//connect(ui->btnSave, &QPushButton::clicked, this, &MotorCtrlForm::on_btnSave_clicked);
	//connect(ui->cbZeroOnPower, &QCheckBox::stateChanged, this, &MotorCtrlForm::on_cbZeroOnPower_stateChanged);

	connect(this, &MotorCtrlForm::refAutoFinished, this, [this]() {
		ui->btnRefAuto->setEnabled(true);
		});
	connect(this, &MotorCtrlForm::samAutoFinished, this, [this]() {
		ui->btnSamAuto->setEnabled(true);
		});
}

void MotorCtrlForm::on_btnRefGoto_clicked()
{
	if (!m_refArmCtrl) return;
	int pos = ui->leRefGoto->text().toInt();
	if (pos < 0 || pos > m_refArmCtrl->m_maxPulseCnt) {
		QMessageBox::warning(this, "警告", "目标位置参数超范围！");
		return;
	}
	m_refArmCtrl->GotoAbsPos(pos, 0);
}

void MotorCtrlForm::on_btnRefPlus_clicked()
{
	if (!m_refArmCtrl) return;
	int step = ui->leRefStep->text().toInt();
	if (!m_refArmCtrl->CheckRelPos(step)) {
		QMessageBox::warning(this, "警告", "目标位置超范围！");
		return;
	}
	m_refArmCtrl->GotoRelPos(step, 0);
}

void MotorCtrlForm::on_btnRefMinus_clicked()
{
	if (!m_refArmCtrl) return;
	int step = ui->leRefStep->text().toInt();
	if (!m_refArmCtrl->CheckRelPos(-step)) {
		QMessageBox::warning(this, "警告", "目标位置超范围！");
		return;
	}
	m_refArmCtrl->GotoRelPos(-step, 0);
}

void MotorCtrlForm::on_btnRefZero_clicked()
{
	if (!m_refArmCtrl) return;
	m_refArmCtrl->GoZero(0);
}

void MotorCtrlForm::on_btnRefAuto_clicked()
{
	if (m_refAutoRunning) return; // 已开启疲劳测试  

	m_refAutoRunning = true;
	ui->btnRefAuto->setEnabled(false);

	m_refAutoThread = std::thread([this]() {
		while (m_refAutoRunning)
		{
			// 1 -> MAX_PULSE_CNT  
			if (m_refArmCtrl)
				m_refArmCtrl->GotoAbsPos(m_refArmCtrl->m_maxPulseCnt, 1);

			for (int i = 0; i < 100; ++i) {
				if (!m_refAutoRunning) break;
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}

			if (!m_refAutoRunning) break;

			// MAX_PULSE_CNT -> 1  
			if (m_refArmCtrl)
				m_refArmCtrl->GotoAbsPos(3000, 1);

			for (int i = 0; i < 100; ++i) {
				if (!m_refAutoRunning) break;
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
		}
		// 恢复按钮
		emit refAutoFinished();
		});
	m_refAutoThread.detach();
}

void MotorCtrlForm::on_btnRefStop_clicked()
{
	if (!m_refArmCtrl) return;
	ui->btnRefAuto->setEnabled(true);
	m_refAutoRunning = false;
	m_refArmCtrl->Stop();
}

void MotorCtrlForm::on_btnSamGoto_clicked()
{
	if (!m_polarizerACtrl) return;
	int pos = ui->leSamGoto->text().toInt();
	if (pos < 0 || pos > m_polarizerACtrl->m_maxPulseCnt) {
		QMessageBox::warning(this, "警告", "目标位置参数超范围！");
		return;
	}
	m_polarizerACtrl->GotoAbsPos(pos, 0);
}

void MotorCtrlForm::on_btnSamPlus_clicked()
{
	if (!m_polarizerACtrl) return;
	int step = ui->leSamStep->text().toInt();
	if (!m_polarizerACtrl->CheckRelPos(step)) {
		QMessageBox::warning(this, "警告", "目标位置超范围！");
		return;
	}
	m_polarizerACtrl->GotoRelPos(step, 0);
}

void MotorCtrlForm::on_btnSamMinus_clicked()
{
	if (!m_polarizerACtrl) return;
	int step = ui->leSamStep->text().toInt();
	if (!m_polarizerACtrl->CheckRelPos(-step)) {
		QMessageBox::warning(this, "警告", "目标位置超范围！");
		return;
	}
	m_polarizerACtrl->GotoRelPos(-step, 0);
}

void MotorCtrlForm::on_btnSamZero_clicked()
{
	if (!m_polarizerACtrl) return;
	m_polarizerACtrl->GoZero(0);
}

void MotorCtrlForm::on_btnSamAuto_clicked()
{
	if (m_samAutoRunning) return; // 已开启疲劳测试  

	m_samAutoRunning = true;
	ui->btnSamAuto->setEnabled(false);

	m_samAutoThread = std::thread([this]() {
		while (m_samAutoRunning)
		{
			// 1 -> MAX_PULSE_CNT  
			if (m_polarizerACtrl)
				m_polarizerACtrl->GotoAbsPos(m_polarizerACtrl->m_maxPulseCnt, 1);

			for (int i = 0; i < 100; ++i) {
				if (!m_samAutoRunning) break;
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}

			if (!m_samAutoRunning) break;

			// MAX_PULSE_CNT -> 1  
			if (m_polarizerACtrl)
				m_polarizerACtrl->GotoAbsPos(3000, 1);

			for (int i = 0; i < 100; ++i) {
				if (!m_samAutoRunning) break;
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
		}
		// 恢复按钮
		emit samAutoFinished();
		});

	m_samAutoThread.detach();
}

void MotorCtrlForm::on_btnSamStop_clicked()
{
	if (!m_polarizerACtrl) return;
	ui->btnSamAuto->setEnabled(true);
	m_samAutoRunning = false;
	m_polarizerACtrl->Stop();
}

void MotorCtrlForm::on_btnSyncPlus_clicked()
{
	int step = ui->leSyncStep->text().toInt();
	double ratio = ui->refScrewPitchEdit->text().toDouble() / ui->sampleScrewPitchEdit->text().toDouble();

	int m_refSyncStep = step;
	int m_sampSyncStep = static_cast<int>(step * ratio);
 
	if (!m_refArmCtrl->CheckRelPos(m_refSyncStep)) {
		QMessageBox::warning(this, "警告", "参考臂移动超范围！");
		return;
	}
	if (!m_polarizerACtrl->CheckRelPos(m_sampSyncStep)) {
		QMessageBox::warning(this, "警告", "样品臂移动超范围！");
		return;
	}

	m_refArmCtrl->GotoRelPos(m_refSyncStep, 0);
	m_polarizerACtrl->GotoRelPos(m_sampSyncStep, 0);
}

void MotorCtrlForm::on_btnSyncMinus_clicked()
{
	int step = ui->leSyncStep->text().toInt();
	double ratio = ui->refScrewPitchEdit->text().toDouble() / ui->sampleScrewPitchEdit->text().toDouble();

	int m_refSyncStep = -step;
	int m_sampSyncStep = static_cast<int>(-step * ratio);

	if (!m_refArmCtrl->CheckRelPos(m_refSyncStep)) {
		QMessageBox::warning(this, "警告", "参考臂移动超范围！");
		return;
	}
	if (!m_polarizerACtrl->CheckRelPos(m_sampSyncStep)) {
		QMessageBox::warning(this, "警告", "样品臂移动超范围！");
		return;
	}

	m_refArmCtrl->GotoRelPos(m_refSyncStep, 0);
	m_polarizerACtrl->GotoRelPos(m_sampSyncStep, 0);
}

void MotorCtrlForm::on_btnSave_clicked()
{
	CfgPara* cfg = CfgPara::GetInstance();

	bool ok;
	double refScrewPitch = ui->refScrewPitchEdit->text().toDouble(&ok);
	if (ok) {
		cfg->m_refScrewPitch = refScrewPitch;
	}

	double polarizerAScrewPitch = ui->sampleScrewPitchEdit->text().toDouble(&ok);
	if (ok) {
		cfg->m_polarizerAScrewPitch = polarizerAScrewPitch;
	}

	int refStepSize = ui->refStepSizeEdit->text().toInt(&ok);
	if (ok) {
		cfg->m_refStepSize = refStepSize;
	}

	// 保存到配置文件  
	std::string path = "../conf/System.xml";
	CfgPara::GetInstance()->SaveSystemConfigToFile(path);



	QDomDocument docSys;
	QString   syscfgPath = "../conf/System.xml";
	XmlCfgRecord::GetDomDoc(syscfgPath, docSys);
	int curdata = ui->leSamMaxPos->text().toInt(&ok);
	if (ok) {
		int preData = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmMaxPulse");
		if (curdata != preData)
		{
			XmlCfgRecord::SetCfgParaFromNode(docSys,"sampArmMaxPulse", QString::number(curdata));
			m_polarizerACtrl->SetMaxPos(curdata);
		}
	}

	curdata = ui->leRefMaxPos->text().toInt(&ok);
	if (ok) {
		int preData = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmMaxPulse");
		if (curdata != preData)
		{
			XmlCfgRecord::SetCfgParaFromNode(docSys, "refArmMaxPulse", QString::number(curdata));
			m_refArmCtrl->SetMaxPos(curdata);
		}
	}
	XmlCfgRecord::SaveDomDoc(syscfgPath, docSys);


	// 保存 是否自动复位电机
	QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
	settings.beginGroup("MotorCtrl");
	settings.setValue("autoReset", ui->autoReset_checkBox->isChecked());
	settings.endGroup();
}
void MotorCtrlForm::on_cbZeroOnPower_stateChanged(int state)
{

}
void MotorCtrlForm::LensValueChanged(int value)
{
	if (m_lensCtrl) {
		float lensValue = value / 100.00f;
		bool success = m_lensCtrl->SetCurrentValue(lensValue);
		if (success) {
			ui->lbLensValue->setText(QString::number(lensValue, 'f', 2));
		} else {
			// 如果设置失败，恢复滑块的值到当前实际值
			updateLensUI();
		}
	}
}

void MotorCtrlForm::updateLensUI()
{
	if (m_lensCtrl) {
		float currentValue = m_lensCtrl->GetCurrentValue();
		// 更新滑块和标签显示
		ui->sliderLensValue->blockSignals(true);
		ui->sliderLensValue->setValue(static_cast<int>(currentValue * 100));
		ui->sliderLensValue->blockSignals(false);
		ui->lbLensValue->setText(QString::number(currentValue, 'f', 2));
	}
}

void MotorCtrlForm::onLensValueUpdated()
{
	// 当外部改变透镜值时，同步更新UI
	updateLensUI();
}

