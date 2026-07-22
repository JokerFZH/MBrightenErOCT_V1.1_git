#include "QuickSettingDialog.h"
#include <QDebug>
#include <thread>
#include "../Common/Pubh/CfgPara.h"
#include "../Common/Pubh/OCTProcessParams.h"

QuickSettingDialog::QuickSettingDialog(QWidget* parent) :
	QDialog(parent),
	ui(new Ui::QuickSettingDialog),
	isLongPressing(false),
	m_isValueMode(false),
	polarizerACtrl(nullptr),
	polarizerBCtrl(nullptr),
	m_curIsOCTA(false),
	m_configIndex(0)
{
	ui->setupUi(this);
	ui->noDisplay->setVisible(false);
	ui->captureBackgroundButton->setVisible(false);

	setFixedSize(sizeHint());
	grayMinusTimer = new QTimer(this);
	grayPlusTimer = new QTimer(this);
	contrastAMinusTimer = new QTimer(this);
	contrastAPlusTimer = new QTimer(this);
	contrastBMinusTimer = new QTimer(this);
	contrastBPlusTimer = new QTimer(this);

	maxRatioMinusTimer = new QTimer(this);
	maxRatioPlusTimer = new QTimer(this);
	minRatioMinusTimer = new QTimer(this);
	minRatioPlusTimer = new QTimer(this);

	saveConfigTimer = new QTimer(this);
	saveConfigTimer->setSingleShot(true);
	saveConfigTimer->setInterval(1000);

	connect(saveConfigTimer, &QTimer::timeout, this, &QuickSettingDialog::saveConfiguration);

	updatePositionTimer = new QTimer(this);
	updatePositionTimer->setInterval(100);
	connect(updatePositionTimer, &QTimer::timeout, this, &QuickSettingDialog::updatePolarizerPositions);
	updatePositionTimer->start();

	polarizerACtrl = new MotorCtrl(1);
	polarizerBCtrl = new MotorCtrl(2);

	initializeUI();
	connectSignalsSlots();
}

QuickSettingDialog::~QuickSettingDialog()
{
	if (maxRatioMinusTimer) {
		maxRatioMinusTimer->stop();
		delete maxRatioMinusTimer;
	}
	if (maxRatioPlusTimer) {
		maxRatioPlusTimer->stop();
		delete maxRatioPlusTimer;
	}
	if (minRatioMinusTimer) {
		minRatioMinusTimer->stop();
		delete minRatioMinusTimer;
	}
	if (minRatioPlusTimer) {
		minRatioPlusTimer->stop();
		delete minRatioPlusTimer;
	}

	if (polarizerACtrl) {
		delete polarizerACtrl;
		polarizerACtrl = nullptr;
	}
	if (polarizerBCtrl) {
		delete polarizerBCtrl;
		polarizerBCtrl = nullptr;
	}
	delete ui;
}

void QuickSettingDialog::initializeUI()
{
	CfgPara* config = CfgPara::GetInstance();

	ui->grayValueSlider->setOrientation(Qt::Horizontal);
	ui->contrastASlider->setOrientation(Qt::Horizontal);
	ui->contrastBSlider->setOrientation(Qt::Horizontal);

	ui->grayValueSlider->setRange(1, 100);
	ui->contrastASlider->setRange(100, 600);
	ui->contrastBSlider->setRange(-400, 0);

	ui->grayValueSlider->setValue(config->grayLevel);
	ui->contrastASlider->setValue(config->contrastA);
	ui->contrastBSlider->setValue(config->contrastB);

	ui->a2LineEdit->setText(QString::number(config->dispA2, 'f', 8));
	ui->a3LineEdit->setText(QString::number(config->dispA3, 'E', 6));

	// groupBox 控件初始化 - 默认百分比模式，由 loadOCTProcessParams 覆盖
	//ui->radioButton->setChecked(false);
	//ui->radioButton_2->setChecked(true);
	//m_isValueMode = false;

	// Slider 范围 0~1000，对应 0.0~100.0
	ui->maxValueSlider->setRange(0, 1000);
	ui->minValueSlider->setRange(0, 1000);

	// 初始化显示 - 默认 0.0，由 loadOCTProcessParams 覆盖
	//ui->label_maxValueRatio->setText("0.0");
	//ui->label_minValueRatio->setText("0.0");
	//ui->lineEdit_maxValue->setText("0.0");
	//ui->lineEdit_minValue->setText("0.0");

	// 更新标签
	onGrayValueChanged(ui->grayValueSlider->value());
	onContrastAChanged(ui->contrastASlider->value());
	onContrastBChanged(ui->contrastBSlider->value());
	//onMaxRatioSliderChanged(ui->maxValueSlider->value());
	//onMinRatioSliderChanged(ui->minValueSlider->value());
}

void QuickSettingDialog::setTitle(QString title)
{
	ui->groupBox->setTitle(title);
}

void QuickSettingDialog::setCurrentMode(bool octa, QString configKey)
{
	m_curIsOCTA = octa;
	m_configKey = configKey;
	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (!octParams) return;
	m_configIndex = octParams->curMode;
	/*if (configKey == "3mm" || configKey == "3") {
		m_configIndex = 0;
	}
	else if (configKey == "6mm" || configKey == "6") {
		m_configIndex = 1;
	}
	else if (configKey == "12mm" || configKey == "12") {
		m_configIndex = 2;
	}
	else {
		m_configIndex = 0;
	}
	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (!octParams) return;
	octParams->curMode = m_configIndex;*/
}

void QuickSettingDialog::setRadioButtonChecked(bool isValueMode)
{
	m_isValueMode = isValueMode;
	if (isValueMode) {
		ui->radioButton->setChecked(true);
		ui->radioButton_2->setChecked(false);
	}
	else {
		ui->radioButton->setChecked(false);
		ui->radioButton_2->setChecked(true);
	}
}

void QuickSettingDialog::setMaxValueText(const QString& text)
{
	ui->lineEdit_maxValue->setText(text);
}

void QuickSettingDialog::setMinValueText(const QString& text)
{
	ui->lineEdit_minValue->setText(text);
}

void QuickSettingDialog::loadOCTProcessParams()
{
	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (!octParams) {
		return;
	}
	octParams->LoadDBInfo();

	// 1. 读取 clip_mode 设置 RadioButton
	int clipMode = 0;
	if (m_curIsOCTA) {
		clipMode = octParams->omag_oct_clip_mode;      // OCTA -> omag_oct_clip_mode
	}
	else {
		clipMode = octParams->oct_clip_mode;           // OCT -> oct_clip_mode
	}

	if (clipMode == 1) {
		ui->radioButton->setChecked(true);
		ui->radioButton_2->setChecked(false);
		m_isValueMode = true;
	}
	else {
		ui->radioButton->setChecked(false);
		ui->radioButton_2->setChecked(true);
		m_isValueMode = false;
	}

	// 2. 读取百分比值（prctile）设置 Slider 和比例标签
	double minPrctile = 0.0;
	double maxPrctile = 0.0;

	if (m_curIsOCTA) {
		minPrctile = octParams->omag_oct_clip_min_prctile;   // OCTA -> omag_oct_
		maxPrctile = octParams->omag_oct_clip_max_prctile;
	}
	else {
		minPrctile = octParams->oct_clip_min_prctile;        // OCT -> oct_
		maxPrctile = octParams->oct_clip_max_prctile;
	}

	int sliderMin = static_cast<int>(minPrctile * 10.0);
	int sliderMax = static_cast<int>(maxPrctile * 10.0);

	// 先阻塞信号，避免互锁和误保存
	ui->maxValueSlider->blockSignals(true);
	ui->minValueSlider->blockSignals(true);

	ui->maxValueSlider->setValue(qBound(0, sliderMax, 1000));
	ui->minValueSlider->setValue(qBound(0, sliderMin, 1000));

	ui->maxValueSlider->blockSignals(false);
	ui->minValueSlider->blockSignals(false);

	ui->label_minValueRatio->setText(QString::number(minPrctile, 'f', 1));
	ui->label_maxValueRatio->setText(QString::number(maxPrctile, 'f', 1));

	// 3. 读取数值（value）设置 lineEdit
	double minValue = 0.0;
	double maxValue = 0.0;

	if (m_curIsOCTA) {
		minValue = octParams->omag_oct_clip_min_value[m_configIndex];   // OCTA -> omag_oct_
		maxValue = octParams->omag_oct_clip_max_value[m_configIndex];
	}
	else {
		minValue = octParams->oct_clip_min_value[m_configIndex];      // OCT -> oct_
		maxValue = octParams->oct_clip_max_value[m_configIndex];
	}

	ui->lineEdit_minValue->setText(QString::number(minValue, 'f', 1));
	ui->lineEdit_maxValue->setText(QString::number(maxValue, 'f', 1));
}

// ====== 验证低值是否低于高值 ======
bool QuickSettingDialog::validateMinMaxValues()
{
	double minValue = ui->lineEdit_minValue->text().toDouble();
	double maxValue = ui->lineEdit_maxValue->text().toDouble();

	return minValue < maxValue;
}

// ====== 显示错误弹窗 ======
void QuickSettingDialog::showValueErrorDialog()
{
	QMessageBox::warning(this,
		tr("参数错误"),
		tr("低值比例必须低于高值比例，请重新设置！"),
		QMessageBox::Ok);
}

void QuickSettingDialog::connectSignalsSlots()
{
	connect(ui->grayValueSlider, &QSlider::valueChanged, this, &QuickSettingDialog::onGrayValueChanged);
	connect(ui->contrastASlider, &QSlider::valueChanged, this, &QuickSettingDialog::onContrastAChanged);
	connect(ui->contrastBSlider, &QSlider::valueChanged, this, &QuickSettingDialog::onContrastBChanged);

	connect(ui->grayValueSlider, &QSlider::sliderReleased, this, &QuickSettingDialog::onGrayValueSliderReleased);
	connect(ui->contrastASlider, &QSlider::sliderReleased, this, &QuickSettingDialog::onContrastASliderReleased);
	connect(ui->contrastBSlider, &QSlider::sliderReleased, this, &QuickSettingDialog::onContrastBSliderReleased);

	connect(ui->colorDispersionButton, &QPushButton::clicked, this, &QuickSettingDialog::onColorDispersionClicked);
	connect(ui->captureBackgroundButton, &QPushButton::clicked, this, &QuickSettingDialog::onCaptureBackgroundClicked);

	connect(ui->grayValueMinusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onGrayValueMinusClicked);
	connect(ui->grayValuePlusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onGrayValuePlusClicked);
	connect(ui->contrastAMinusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onContrastAMinusClicked);
	connect(ui->contrastAPlusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onContrastAPlusClicked);
	connect(ui->contrastBMinusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onContrastBMinusClicked);
	connect(ui->contrastBPlusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onContrastBPlusClicked);

	connect(ui->grayValueMinusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		grayMinusTimer->start(200);
		});
	connect(ui->grayValueMinusBtn, &QPushButton::released, this, [=]() {
		grayMinusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});
	connect(ui->grayValuePlusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		grayPlusTimer->start(200);
		});
	connect(ui->grayValuePlusBtn, &QPushButton::released, this, [=]() {
		grayPlusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	// 原有加减按钮长按（ContrastA）
	connect(ui->contrastAMinusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		contrastAMinusTimer->start(200);
		});
	connect(ui->contrastAMinusBtn, &QPushButton::released, this, [=]() {
		contrastAMinusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});
	connect(ui->contrastAPlusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		contrastAPlusTimer->start(200);
		});
	connect(ui->contrastAPlusBtn, &QPushButton::released, this, [=]() {
		contrastAPlusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	// 原有加减按钮长按（ContrastB）
	connect(ui->contrastBMinusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		contrastBMinusTimer->start(200);
		});
	connect(ui->contrastBMinusBtn, &QPushButton::released, this, [=]() {
		contrastBMinusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});
	connect(ui->contrastBPlusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		contrastBPlusTimer->start(200);
		});
	connect(ui->contrastBPlusBtn, &QPushButton::released, this, [=]() {
		contrastBPlusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	connect(grayMinusTimer, &QTimer::timeout, this, &QuickSettingDialog::onGrayValueMinusClicked);
	connect(grayPlusTimer, &QTimer::timeout, this, &QuickSettingDialog::onGrayValuePlusClicked);
	connect(contrastAMinusTimer, &QTimer::timeout, this, &QuickSettingDialog::onContrastAMinusClicked);
	connect(contrastAPlusTimer, &QTimer::timeout, this, &QuickSettingDialog::onContrastAPlusClicked);
	connect(contrastBMinusTimer, &QTimer::timeout, this, &QuickSettingDialog::onContrastBMinusClicked);
	connect(contrastBPlusTimer, &QTimer::timeout, this, &QuickSettingDialog::onContrastBPlusClicked);

	connect(ui->polarizerAMinusBtn, &QPushButton::pressed, this, &QuickSettingDialog::onPolarizerAMinusPressed);
	connect(ui->polarizerAMinusBtn, &QPushButton::released, this, &QuickSettingDialog::onPolarizerAMinusReleased);
	connect(ui->polarizerAPlusBtn, &QPushButton::pressed, this, &QuickSettingDialog::onPolarizerAPlusPressed);
	connect(ui->polarizerAPlusBtn, &QPushButton::released, this, &QuickSettingDialog::onPolarizerAPlusReleased);
	connect(ui->polarizerAReset, &QPushButton::clicked, this, &QuickSettingDialog::onPolarizerAResetClicked);

	connect(ui->polarizerBMinusBtn, &QPushButton::pressed, this, &QuickSettingDialog::onPolarizerBMinusPressed);
	connect(ui->polarizerBMinusBtn, &QPushButton::released, this, &QuickSettingDialog::onPolarizerBMinusReleased);
	connect(ui->polarizerBPlusBtn, &QPushButton::pressed, this, &QuickSettingDialog::onPolarizerBPlusPressed);
	connect(ui->polarizerBPlusBtn, &QPushButton::released, this, &QuickSettingDialog::onPolarizerBPlusReleased);
	connect(ui->polarizerBReset, &QPushButton::clicked, this, &QuickSettingDialog::onPolarizerBResetClicked);

	// RadioButton 模式切换
	connect(ui->radioButton, &QRadioButton::toggled, this, &QuickSettingDialog::onRadioButtonToggled);
	connect(ui->radioButton_2, &QRadioButton::toggled, this, [=](bool checked) {
		if (checked) {
			m_isValueMode = false;

			// 保存模式到 OCTProcessParams
			OCTProcessParams* octParams = OCTProcessParams::GetInstance();
			if (octParams) {
				if (m_curIsOCTA) {
					octParams->omag_oct_clip_mode = 0;  // OCTA -> omag_oct_clip_mode (百分比模式)
				}
				else {
					octParams->oct_clip_mode = 0;       // OCT -> oct_clip_mode
				}
				octParams->SaveConfigToFile();
			}
		}
		});

	// 高值比率 Slider
	connect(ui->maxValueSlider, &QSlider::valueChanged, this, &QuickSettingDialog::onMaxRatioSliderChanged);
	connect(ui->maxValueSlider, &QSlider::sliderReleased, this, &QuickSettingDialog::onMaxRatioSliderReleased);

	// 低值比率 Slider
	connect(ui->minValueSlider, &QSlider::valueChanged, this, &QuickSettingDialog::onMinRatioSliderChanged);
	connect(ui->minValueSlider, &QSlider::sliderReleased, this, &QuickSettingDialog::onMinRatioSliderReleased);

	// 高值比率加减按钮
	connect(ui->maxValueMinusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onMaxRatioMinusClicked);
	connect(ui->maxValuePlusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onMaxRatioPlusClicked);

	connect(ui->maxValueMinusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		maxRatioMinusTimer->start(200);
		});
	connect(ui->maxValueMinusBtn, &QPushButton::released, this, [=]() {
		maxRatioMinusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	connect(ui->maxValuePlusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		maxRatioPlusTimer->start(200);
		});
	connect(ui->maxValuePlusBtn, &QPushButton::released, this, [=]() {
		maxRatioPlusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	// 低值比率加减按钮
	connect(ui->minValueMinusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onMinRatioMinusClicked);
	connect(ui->minValuePlusBtn, &QPushButton::clicked, this, &QuickSettingDialog::onMinRatioPlusClicked);

	connect(ui->minValueMinusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		minRatioMinusTimer->start(200);
		});
	connect(ui->minValueMinusBtn, &QPushButton::released, this, [=]() {
		minRatioMinusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	connect(ui->minValuePlusBtn, &QPushButton::pressed, this, [=]() {
		isLongPressing = true;
		minRatioPlusTimer->start(200);
		});
	connect(ui->minValuePlusBtn, &QPushButton::released, this, [=]() {
		minRatioPlusTimer->stop();
		if (isLongPressing) saveConfigTimer->start();
		isLongPressing = false;
		});

	// 定时器超时连接
	connect(maxRatioMinusTimer, &QTimer::timeout, this, &QuickSettingDialog::onMaxRatioMinusClicked);
	connect(maxRatioPlusTimer, &QTimer::timeout, this, &QuickSettingDialog::onMaxRatioPlusClicked);
	connect(minRatioMinusTimer, &QTimer::timeout, this, &QuickSettingDialog::onMinRatioMinusClicked);
	connect(minRatioPlusTimer, &QTimer::timeout, this, &QuickSettingDialog::onMinRatioPlusClicked);

	// 保存按钮
	connect(ui->pushButton_save, &QPushButton::clicked, this, &QuickSettingDialog::onSaveValueClicked);

	// 加载配置按钮
	connect(ui->pushButton_load, &QPushButton::clicked, this, &QuickSettingDialog::onLoadParamsClicked);

	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (octParams) {
		octParams->SetDataChangedCallback([this]() {
			QMetaObject::invokeMethod(this, [this]() {
				this->onOCTParamsDataUpdated();
				}, Qt::QueuedConnection);
			});
	}
}

void QuickSettingDialog::saveConfiguration()
{
	std::string path = "../conf/OCT_params_default.xml";
	CfgPara* config = CfgPara::GetInstance();
	if (config) {
		config->SaveOCTConfigToFile(path.c_str());
		emit grayValueChanged(0);
	}
}

void QuickSettingDialog::onGrayValueMinusClicked()
{
	int currentValue = ui->grayValueSlider->value();
	if (currentValue > ui->grayValueSlider->minimum()) {
		ui->grayValueSlider->setValue(currentValue - 1);
		if (!grayMinusTimer->isActive()) {
			saveConfiguration();
		}
	}
}

void QuickSettingDialog::onGrayValuePlusClicked()
{
	int currentValue = ui->grayValueSlider->value();
	if (currentValue < ui->grayValueSlider->maximum()) {
		ui->grayValueSlider->setValue(currentValue + 1);
		if (!grayPlusTimer->isActive()) {
			saveConfiguration();
		}
	}
}

void QuickSettingDialog::onContrastAMinusClicked()
{
	int currentValue = ui->contrastASlider->value();
	if (currentValue > ui->contrastASlider->minimum()) {
		ui->contrastASlider->setValue(currentValue - 1);
		if (!contrastAMinusTimer->isActive()) {
			saveConfiguration();
		}
	}
}

void QuickSettingDialog::onContrastAPlusClicked()
{
	int currentValue = ui->contrastASlider->value();
	if (currentValue < ui->contrastASlider->maximum()) {
		ui->contrastASlider->setValue(currentValue + 1);
		if (!contrastAPlusTimer->isActive()) {
			saveConfiguration();
		}
	}
}

void QuickSettingDialog::onContrastBMinusClicked()
{
	int currentValue = ui->contrastBSlider->value();
	if (currentValue > ui->contrastBSlider->minimum()) {
		ui->contrastBSlider->setValue(currentValue - 1);
		if (!contrastBMinusTimer->isActive()) {
			saveConfiguration();
		}
	}
}

void QuickSettingDialog::onContrastBPlusClicked()
{
	int currentValue = ui->contrastBSlider->value();
	if (currentValue < ui->contrastBSlider->maximum()) {
		ui->contrastBSlider->setValue(currentValue + 1);
		if (!contrastBPlusTimer->isActive()) {
			saveConfiguration();
		}
	}
}

void QuickSettingDialog::onGrayValueChanged(int value)
{
	CfgPara* config = CfgPara::GetInstance();
	if (config) {
		config->grayLevel = value;
	}
	ui->grayValueLabel->setText(QString::number(value));
}

void QuickSettingDialog::onContrastAChanged(int value)
{
	CfgPara* config = CfgPara::GetInstance();
	if (config) {
		config->contrastA = value;
	}
	ui->contrastALabel->setText(QString::number(value));
}

void QuickSettingDialog::onContrastBChanged(int value)
{
	CfgPara* config = CfgPara::GetInstance();
	if (config) {
		config->contrastB = value;
	}
	ui->contrastBLabel->setText(QString::number(value));
}

void QuickSettingDialog::onGrayValueSliderReleased()
{
	std::string path = "../conf/OCT_params_default.xml";
	CfgPara* config = CfgPara::GetInstance();
	config->SaveOCTConfigToFile(path.c_str());
	emit grayValueChanged(0);
}

void QuickSettingDialog::onContrastASliderReleased()
{
	std::string path = "../conf/OCT_params_default.xml";
	CfgPara* config = CfgPara::GetInstance();
	config->SaveOCTConfigToFile(path.c_str());
	emit grayValueChanged(0);
}

void QuickSettingDialog::onContrastBSliderReleased()
{
	std::string path = "../conf/OCT_params_default.xml";
	CfgPara* config = CfgPara::GetInstance();
	config->SaveOCTConfigToFile(path.c_str());
	emit grayValueChanged(0);
}

void QuickSettingDialog::onColorDispersionClicked()
{
	CfgPara* config = CfgPara::GetInstance();
	if (!config) return;
	emit dispersion();
	ui->a2LineEdit->setText(QString::number(config->dispA2, 'f', 8));
	ui->a3LineEdit->setText(QString::number(config->dispA3, 'e', 6));
}

void QuickSettingDialog::onCaptureBackgroundClicked()
{
	emit CaptureBackgroundSig();
}

int QuickSettingDialog::getGrayValue() const
{
	return ui->grayValueSlider->value();
}

int QuickSettingDialog::getContrastA() const
{
	return ui->contrastASlider->value();
}

int QuickSettingDialog::getContrastB() const
{
	return ui->contrastBSlider->value();
}

double QuickSettingDialog::getA2() const
{
	return ui->a2LineEdit->text().toDouble();
}

double QuickSettingDialog::getA3() const
{
	return ui->a3LineEdit->text().toDouble();
}

// 偏振片A
void QuickSettingDialog::onPolarizerAMinusPressed()
{
	if (polarizerACtrl) {
		std::thread([this]() {
			this->polarizerACtrl->StartContinueMove(-1);
			}).detach();
	}
}

void QuickSettingDialog::onPolarizerAMinusReleased()
{
	if (polarizerACtrl) {
		polarizerACtrl->Stop();
	}
}

void QuickSettingDialog::onPolarizerAPlusPressed()
{
	if (polarizerACtrl) {
		std::thread([this]() {
			this->polarizerACtrl->StartContinueMove(1);
			}).detach();
	}
}

void QuickSettingDialog::onPolarizerAPlusReleased()
{
	if (polarizerACtrl) {
		polarizerACtrl->Stop();
	}
}

void QuickSettingDialog::onPolarizerAResetClicked()
{
	if (polarizerACtrl) {
		polarizerACtrl->GoZero(1);
	}
}

// 偏振片B
void QuickSettingDialog::onPolarizerBMinusPressed()
{
	if (polarizerBCtrl) {
		std::thread([this]() {
			this->polarizerBCtrl->StartContinueMove(-1);
			}).detach();
	}
}

void QuickSettingDialog::onPolarizerBMinusReleased()
{
	if (polarizerBCtrl) {
		polarizerBCtrl->Stop();
	}
}

void QuickSettingDialog::onPolarizerBPlusPressed()
{
	if (polarizerBCtrl) {
		std::thread([this]() {
			this->polarizerBCtrl->StartContinueMove(1);
			}).detach();
	}
}

void QuickSettingDialog::onPolarizerBPlusReleased()
{
	if (polarizerBCtrl) {
		polarizerBCtrl->Stop();
	}
}

void QuickSettingDialog::onPolarizerBResetClicked()
{
	if (polarizerBCtrl) {
		polarizerBCtrl->GoZero(1);
	}
}

void QuickSettingDialog::updatePolarizerPositions()
{
	if (polarizerACtrl) {
		int posA = polarizerACtrl->GetCurPos();
		ui->label_PolarizerA_value->setText(QString::number(posA));
	}
	if (polarizerBCtrl) {
		int posB = polarizerBCtrl->GetCurPos();
		ui->label_PolarizerB_value->setText(QString::number(posB));
	}
}

// ====== groupBox 槽函数 ======

void QuickSettingDialog::onRadioButtonToggled(bool checked)
{
	if (checked) {
		m_isValueMode = true;
		ui->radioButton_2->setChecked(false);

		// 保存模式到 OCTProcessParams
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams) {
			if (m_curIsOCTA) {
				octParams->omag_oct_clip_mode = 1;  // OCTA -> omag_oct_clip_mode (数值模式)
			}
			else {
				octParams->oct_clip_mode = 1;       // OCT -> oct_clip_mode
			}
			octParams->SaveConfigToFile();
		}
	}
}

void QuickSettingDialog::onMaxRatioSliderChanged(int value)
{
	// 用低值 Slider 的当前值做互锁判断
	int minSliderValue = ui->minValueSlider->value();
	double minRatio = minSliderValue / 10.0;
	double displayValue = value / 10.0;

	// 如果高值比例 <= 低值比例，限制为比低值比例大 0.1
	if (displayValue <= minRatio) {
		displayValue = minRatio + 0.1;
		if (displayValue > 100.0) displayValue = 100.0;

		int newSliderValue = static_cast<int>(displayValue * 10.0);
		ui->maxValueSlider->blockSignals(true);
		ui->maxValueSlider->setValue(newSliderValue);
		ui->maxValueSlider->blockSignals(false);
	}

	ui->label_maxValueRatio->setText(QString::asprintf("%.1f", displayValue));

	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (octParams) {
		if (m_curIsOCTA) {
			octParams->omag_oct_clip_max_prctile = displayValue;   // OCTA -> omag_oct_
		}
		else {
			octParams->oct_clip_max_prctile = displayValue;        // OCT -> oct_
		}
	}
}
void QuickSettingDialog::onMinRatioSliderChanged(int value)
{
	// 用高值 Slider 的当前值做互锁判断
	int maxSliderValue = ui->maxValueSlider->value();
	double maxRatio = maxSliderValue / 10.0;
	double displayValue = value / 10.0;

	// 如果低值比例 >= 高值比例，限制为比高值比例小 0.1
	if (displayValue >= maxRatio) {
		displayValue = maxRatio - 0.1;
		if (displayValue < 0.0) displayValue = 0.0;

		int newSliderValue = static_cast<int>(displayValue * 10.0);
		ui->minValueSlider->blockSignals(true);
		ui->minValueSlider->setValue(newSliderValue);
		ui->minValueSlider->blockSignals(false);
	}

	ui->label_minValueRatio->setText(QString::asprintf("%.1f", displayValue));

	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (octParams) {
		if (m_curIsOCTA) {
			octParams->omag_oct_clip_min_prctile = displayValue;   // OCTA -> omag_oct_
		}
		else {
			octParams->oct_clip_min_prctile = displayValue;        // OCT -> oct_
		}
	}
}
void QuickSettingDialog::onMaxRatioSliderReleased()
{
	// 保存 clip_mode 和文件
	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (octParams) {
		if (m_curIsOCTA) {
			octParams->omag_oct_clip_mode = m_isValueMode ? 1 : 0;   // OCTA -> omag_oct_
		}
		else {
			octParams->oct_clip_mode = m_isValueMode ? 1 : 0;        // OCT -> oct_
		}
		octParams->SaveConfigToFile();
	}
}

void QuickSettingDialog::onMinRatioSliderReleased()
{
	// 复用 onMaxRatioSliderReleased 逻辑
	onMaxRatioSliderReleased();
}

void QuickSettingDialog::onMaxRatioMinusClicked()
{
	int currentValue = ui->maxValueSlider->value();
	if (currentValue > ui->maxValueSlider->minimum()) {
		int newValue = currentValue - 1;
		double newDisplayValue = newValue / 10.0;

		// 用低值 Slider 做互锁判断
		int minSliderValue = ui->minValueSlider->value();
		double minRatio = minSliderValue / 10.0;

		if (newDisplayValue <= minRatio) {
			newDisplayValue = minRatio + 0.1;
			if (newDisplayValue > 100.0) newDisplayValue = 100.0;

			newValue = static_cast<int>(newDisplayValue * 10.0);
			if (newValue > ui->maxValueSlider->maximum()) {
				newValue = ui->maxValueSlider->maximum();
			}
			showValueErrorDialog();
		}

		ui->maxValueSlider->setValue(newValue);

		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams) {
			// 保存比例值，用 newDisplayValue
			if (m_curIsOCTA) {
				octParams->omag_oct_clip_max_prctile = newDisplayValue;   // OCTA -> omag_oct_
			}
			else {
				octParams->oct_clip_max_prctile = newDisplayValue;        // OCT -> oct_
			}
			octParams->SaveConfigToFile();
		}
	}
}

void QuickSettingDialog::onMaxRatioPlusClicked()
{
	int currentValue = ui->maxValueSlider->value();
	if (currentValue < ui->maxValueSlider->maximum()) {
		int newValue = currentValue + 1;
		double newDisplayValue = newValue / 10.0;
		ui->maxValueSlider->setValue(newValue);

		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams) {
			if (m_curIsOCTA) {
				octParams->omag_oct_clip_max_prctile = newDisplayValue;   // OCTA -> omag_oct_
			}
			else {
				octParams->oct_clip_max_prctile = newDisplayValue;        // OCT -> oct_
			}
			octParams->SaveConfigToFile();
		}
	}
}

void QuickSettingDialog::onMinRatioMinusClicked()
{
	int currentValue = ui->minValueSlider->value();
	if (currentValue > ui->minValueSlider->minimum()) {
		int newValue = currentValue - 1;
		double newDisplayValue = newValue / 10.0;
		ui->minValueSlider->setValue(newValue);
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams) {
			if (m_curIsOCTA) {
				octParams->omag_oct_clip_min_prctile = newDisplayValue;   // OCTA -> omag_oct_
			}
			else {
				octParams->oct_clip_min_prctile = newDisplayValue;        // OCT -> oct_
			}
			octParams->SaveConfigToFile();
		}
	}
}

void QuickSettingDialog::onMinRatioPlusClicked()
{
	int currentValue = ui->minValueSlider->value();
	if (currentValue < ui->minValueSlider->maximum()) {
		int newValue = currentValue + 1;
		double newDisplayValue = newValue / 10.0;

		// 用高值 Slider 做互锁判断
		int maxSliderValue = ui->maxValueSlider->value();
		double maxRatio = maxSliderValue / 10.0;

		if (newDisplayValue >= maxRatio) {
			newDisplayValue = maxRatio - 0.1;
			if (newDisplayValue < 0.0) newDisplayValue = 0.0;

			newValue = static_cast<int>(newDisplayValue * 10.0);
			showValueErrorDialog();
		}

		ui->minValueSlider->setValue(newValue);

		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams) {
			// 保存比例值，用 newDisplayValue
			if (m_curIsOCTA) {
				octParams->omag_oct_clip_min_prctile = newDisplayValue;   // OCTA -> omag_oct_
			}
			else {
				octParams->oct_clip_min_prctile = newDisplayValue;        // OCT -> oct_
			}
			octParams->SaveConfigToFile();
		}
	}
}

void QuickSettingDialog::onSaveValueClicked()
{
	// 先验证低值是否低于高值
	if (!validateMinMaxValues()) {
		showValueErrorDialog();
		return;
	}

	double maxValue = ui->lineEdit_maxValue->text().toDouble();
	double minValue = ui->lineEdit_minValue->text().toDouble();

	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (!octParams) return;

	// 遍历 use_mode_cfg，找到所有与当前 m_configIndex 相同的索引
	for (int i = 0; i < MAX_CFG_MODE; ++i) {
		if (octParams->use_mode_cfg[i] == m_configIndex) {
			// 该索引与当前模式相同，一并更新
			octParams->SetClipValue(i, minValue, maxValue, m_curIsOCTA);
		}
	}

	// 保存模式
	if (m_curIsOCTA) {
		octParams->omag_oct_clip_mode = m_isValueMode ? 1 : 0;   // OCTA -> omag_oct_
	}
	else {
		octParams->oct_clip_mode = m_isValueMode ? 1 : 0;        // OCT -> oct_
	}

	octParams->SaveConfigToFile();
}

void QuickSettingDialog::onLoadParamsClicked()
{
	loadOCTProcessParams();
}
void QuickSettingDialog::onOCTParamsDataUpdated()
{
	if (ui->radioButton->isChecked()) {
		return;
	}
	OCTProcessParams* octParams = OCTProcessParams::GetInstance();
	if (!octParams) return;

	double minValue = 0.0;
	double maxValue = 0.0;

	if (m_curIsOCTA) {
		minValue = octParams->omag_oct_clip_min_value[m_configIndex];   // OCTA -> omag_oct_
		maxValue = octParams->omag_oct_clip_max_value[m_configIndex];
	}
	else {
		minValue = octParams->oct_clip_min_value[m_configIndex];        // OCT -> oct_
		maxValue = octParams->oct_clip_max_value[m_configIndex];
	}

	ui->lineEdit_minValue->setText(QString::number(minValue, 'f', 1));
	ui->lineEdit_maxValue->setText(QString::number(maxValue, 'f', 1));
}