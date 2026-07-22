#include "RobotWidgets.h"
#include<qfile.h>
#include <QPainter>
#include <QPainterPath>
#include <QIntValidator> 
#include <QTabBar>
#include <QButtonGroup>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLayoutItem>
#include <QSignalBlocker>
#include "../RobotSystem/CppControl/FixationTrackCtrl.h"
#include "../DBControl/Common.h"
#include "../DBControl/ExamItemManager.h"
#include "../DBControl/CurContext.h"
#include "../DBControl/InstrumentDynamicInfoManager.h"
#include "../DBControl/FixationAngleManager.h"
#include "../CppControl/robotic.h"
#include "FixationLampController.h"
#include "SingularityWarningDialog.h"

namespace {
// check和PushButton样式
const QString CHECKBOX_STYLE = R"(
    /* 使能状态样式 */
    QCheckBox{color:#f0f0f0;}
    QCheckBox::indicator{
        width: 24px;
        height: 24px;
        image: url(:/logo/resource/CheckBoxUnChecked.png);
    }
    QCheckBox::indicator:checked{
        width: 24px;
        height: 24px;
        image: url(:/logo/resource/CheckBoxChecked.png);
    }
    /* 失能状态样式 */
    QCheckBox:disabled{color:#808080;}
    QCheckBox::indicator:disabled{
        width: 24px;
        height: 24px;
        image: url(:/logo/resource/DisableCheckBoxUnChecked.png);
    }
    QCheckBox::indicator:checked:disabled{
        width: 24px;
        height: 24px;
        image: url(:/logo/resource/DisableCheckBoxChecked.png);
    }
)";

const QString PRESET_BUTTON_STYLE = R"(
QPushButton {
    border-radius: 4px;
    background-color: #2d99a1;
    color: #f0f0f0;
    border: none;
    transition: background 0.15s, box-shadow 0.2s;
}

QPushButton:hover {
    background-color:  #37b6bd;
}

QPushButton:pressed {
    background-color: #134447;
    outline: 2px solid #37b6bd;  /* 按下时出现高亮边框 */
}

QPushButton:checked {
    background-color: #134447; 
    outline: 2px solid #37b6bd; 
}
QPushButton:disabled {
    background-color: #7bb5b7;      /* 更明显的禁用背景，不与主按钮混淆 */
    color: #e0e0e0;                 /* 字体更浅，禁用更直观 */
    border: none;
}
)";
}

RobotWidgets::RobotWidgets(QWidget* parent)
	: QWidget(parent)
	, m_currentExamId(1)
{
	ui.setupUi(this);
	ui.tabWidget_Item->setCurrentIndex(1); // 默认展示OCT页
	ui.tabWidget_Item->setTabEnabled(0, false); // 标题标签不可选

	// 整数验证器
	QIntValidator* intValidator = new QIntValidator(this);
	intValidator->setRange(0, 999999); // 设置允许的数值范围
	ui.txtBoxSampleIndex->setValidator(intValidator);

    m_octCfgPara = CfgPara::GetInstance();
    m_robotSetting = SettingInfo::GetInstance();
	QString angleX_str = QString::number(m_robotSetting->requiredAngle_pupil[0], 'f', 2); 
	QString angleY_str = QString::number(m_robotSetting->requiredAngle_pupil[1], 'f', 2);
	ui.expectedAngleX_lineEdit->setText(angleX_str);
	ui.expectedAngleY_lineEdit->setText(angleY_str);

	// 获取扫描模式列表
	const QList<ExamItem>& examItems = ExamItemManager::GetInstance()->getExamItemList();
	const int itemsPerColumn = 5; // 每列最多5个

	m_buttonGroup = new QButtonGroup(this);
	m_buttonGroup->setExclusive(true);
	
	// 分别维护OCT和OCTA的计数器
	int octCount = 0;
	int octaCount = 0;
	bool firstButtonSet = false;
	
	for (int i = 0; i < examItems.size(); ++i) {
		const ExamItem& item = examItems[i];
		QRadioButton* tmp = new QRadioButton(this);

		tmp->setText(item.name);
		tmp->setProperty("exam_item_id", item.exam_item_id);
        m_examModeButtons.append(tmp);
		m_buttonGroup->addButton(tmp, item.exam_item_id);
		tmp->setStyleSheet("QRadioButton{color: #f0f0f0;}"
			"QRadioButton::indicator{width:18px;height:18px;border-radius:6px;background-color:transparent;image:url(:/logo/resource/RadioButtonNor.png);}"
			"QRadioButton::indicator:checked{border-radius:6px;background-color:transparent;image:url(:/logo/resource/RadioButtonChecked.png);}"
		);

		// 根据类型判断添加到哪个标签页
		bool isOCTA = ExamItemManager::isOCTA(item);
		QGridLayout* targetLayout = nullptr;
		int currentIndex = 0;
		
		if (isOCTA) {
			targetLayout = ui.layoutCheckItem_OCTA;
			currentIndex = octaCount;
			octaCount++;
		} else {
			targetLayout = ui.layoutCheckItem_OCT;
			currentIndex = octCount;
			octCount++;
		}
		
		int row = currentIndex % itemsPerColumn;
		int column = currentIndex / itemsPerColumn;
		targetLayout->addWidget(tmp, row, column);

		connect(tmp, &QRadioButton::clicked, this, &RobotWidgets::radioButtonClicked);
		
		// 设置第一个按钮为选中状态
		if (!firstButtonSet) {
			tmp->setChecked(true);
			m_octCfgPara->scan_mode = item.mode.toStdString();
			m_curExamItemId = item.exam_item_id;
			ui.tabWidget_Item->setCurrentIndex(isOCTA ? 2 : 1);
            emit tmp->clicked();
			firstButtonSet = true;
		}
	}

	initScenePresetUi();

    connect(ui.btCameraPreview, &QPushButton::toggled, this, &RobotWidgets::slotbtCameraPreviewToggloed);

    m_robotLongMoveTimer = new QTimer(this);

	// 为固视灯按钮组分配明确的ID，确保setLightModeId能正确工作
	ui.BtnGroup_Fixationlamp->setId(ui.radioButton_light_1, 0);  // 哪吒 -> ID 0
	ui.BtnGroup_Fixationlamp->setId(ui.radioButton_light_2, 1);  // 打字机 -> ID 1  
	ui.BtnGroup_Fixationlamp->setId(ui.radioButton_light_3, 2);  // 兔子 -> ID 2
	ui.BtnGroup_Fixationlamp->setId(ui.radioButton_light_4, 3);  // 其他 -> ID 3

	connect(ui.radioButton_light_1, &QRadioButton::toggled, this, &RobotWidgets::on_radioButton_toggled);
	connect(ui.radioButton_light_2, &QRadioButton::toggled, this, &RobotWidgets::on_radioButton_toggled);
	connect(ui.radioButton_light_3, &QRadioButton::toggled, this, &RobotWidgets::on_radioButton_toggled);
	connect(ui.radioButton_light_4, &QRadioButton::toggled, this, &RobotWidgets::on_radioButton_toggled);  

    // 固视灯控制器，负责固始灯板卡交互
    m_fixationLampController = new FixationLampController(this);
    connect(ui.lbFixationLamp, &FixationLampLabel::guidePositionChanged,
            m_fixationLampController, &FixationLampController::onGuidePositionChanged);

	// 期望角度的更新通过setExpectedFixationAngle方法触发UI更新

	connect(ui.lbFixationLamp, &FixationLampLabel::fixationPointChanged,
		this, [this](double currentAngleX, double currentAngleY, double guideAngleX, double guideAngleY) {
			// 更新当前实际角度用于"使用当前角度"按钮确认
			gridXCurActual = currentAngleX;
			gridYCurActual = currentAngleY;
		});

	connect(ui.radioBtn_rbtIsLeft, &QRadioButton::toggled, this, &RobotWidgets::onEyeTypeChanged);
	connect(ui.radioBtn_rbtIsRight, &QRadioButton::toggled, this, &RobotWidgets::onEyeTypeChanged);

	// 确保固视灯类型有默认值：如果没有按钮被选中，设置默认为第一个按钮
	if (ui.BtnGroup_Fixationlamp->checkedId() == -1) {
		qDebug() << "No fixation lamp type selected, setting default (ID 0)";
		setLightModeId(0);
	}
}

RobotWidgets::~RobotWidgets()
{
    delete m_robotLongMoveTimer;
    
    // 清理奇异点检查定时器
    if (m_singularityCheckTimer) {
        m_singularityCheckTimer->stop();
        delete m_singularityCheckTimer;
        m_singularityCheckTimer = nullptr;
    }
    
    // 清理奇异点警告对话框
    if (m_singularityWarningDialog) {
        m_singularityWarningDialog->close();
        delete m_singularityWarningDialog;
        m_singularityWarningDialog = nullptr;
    }
}

// === 场景快设 ===

void RobotWidgets::initScenePresetUi()
{
    QWidget* tab = ui.tabWidget_Item->widget(3);
    if (!tab) return;

    // 清空现有layout
    if (QLayout* oldLayout = tab->layout()) {
        while (QLayoutItem* item = oldLayout->takeAt(0)) {
            if (QWidget* w = item->widget()) {
                w->deleteLater();
            }
            delete item;
        }
        delete oldLayout;
    }

    // 水平布局
    auto* root = new QHBoxLayout(tab);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(6);

    // 左侧：三种模式的RadioButton
    auto* presetOptionsLayout = new QVBoxLayout();
    presetOptionsLayout->setSpacing(15);

    static const QString RADIO_STYLE = R"(
QRadioButton  
{  
    color: #f0f0f0;  
}   

QRadioButton::indicator {  
    width: 18px;  
    height: 18px;  
    border-radius: 6px;  
    background-color: transparent;  
    image: url(:/logo/resource/RadioButtonNor.png);  
}  

QRadioButton::indicator:checked {  
    border-radius: 6px;  
    background-color: transparent;  
    image: url(:/logo/resource/RadioButtonChecked.png);  
}  
)";

    m_scenePresetGroup = new QButtonGroup(tab);
    m_scenePresetGroup->setExclusive(true);

    auto makePresetRadio = [&](const QString& text) {
        auto* r = new QRadioButton(text, tab);
        r->setStyleSheet(RADIO_STYLE);
        return r;
    };

    m_radioPresetPediatric = makePresetRadio("幼儿模式");
    m_radioPresetSurgery   = makePresetRadio("手术模式");
    m_radioPresetNormal    = makePresetRadio("正常模式");

    m_scenePresetGroup->addButton(m_radioPresetPediatric, static_cast<int>(ScenePreset::Pediatric));
    m_scenePresetGroup->addButton(m_radioPresetSurgery,   static_cast<int>(ScenePreset::Surgery));
    m_scenePresetGroup->addButton(m_radioPresetNormal,    static_cast<int>(ScenePreset::Normal));

    presetOptionsLayout->addWidget(m_radioPresetPediatric);
    presetOptionsLayout->addWidget(m_radioPresetSurgery);
    presetOptionsLayout->addWidget(m_radioPresetNormal);
    presetOptionsLayout->addStretch(1);

    root->addLayout(presetOptionsLayout);

    // 右侧：check区域
    QGroupBox* checksBox = new QGroupBox(tab);
    checksBox->setObjectName("groupBox_checks");
    checksBox->setTitle("");
    checksBox->setStyleSheet("QGroupBox{color:#f0f0f0;border:2px solid #4c4d54;border-radius:4px;}");
    root->addWidget(checksBox, 1); // 占据更多空间

    auto* checksLayout = new QGridLayout(checksBox);
    checksLayout->setContentsMargins(10, 10, 10, 10);
    checksLayout->setVerticalSpacing(6);
    checksLayout->setHorizontalSpacing(10);

    m_cbMuteAudio = new QCheckBox("去除提示音", checksBox);
    m_cbFastScan = new QCheckBox("快扫", checksBox);
    m_cbXYReverse = new QCheckBox("x/y扫描反向", checksBox);
    m_cbFixationScan = new QCheckBox("定眼扫描", checksBox);
    m_cbEyeBlinkCheck = new QCheckBox("眼动追踪", checksBox);
    m_btnReversePos = new QPushButton("反转位置", checksBox);
    m_btnReversePos->setStyleSheet(PRESET_BUTTON_STYLE);
    m_btnReversePos->setMinimumHeight(30);

    for (auto* cb : { m_cbMuteAudio, m_cbFastScan, m_cbXYReverse, m_cbFixationScan,m_cbEyeBlinkCheck }) {
        cb->setStyleSheet(CHECKBOX_STYLE);
    }

    // 第一列
    checksLayout->addWidget(m_cbMuteAudio, 0, 0);
    checksLayout->addWidget(m_cbFastScan, 1, 0);
    checksLayout->addWidget(m_cbXYReverse, 2, 0);

    // 第二列
    checksLayout->addWidget(m_cbFixationScan, 0, 1);
    checksLayout->addWidget(m_btnReversePos, 1, 1);
    checksLayout->addWidget(m_cbEyeBlinkCheck, 2, 1);
    // 添加伸展，让控件靠上靠左
    checksLayout->setRowStretch(3, 1);
    checksLayout->setColumnStretch(2, 1);

    // 信号连接
    connect(m_cbFastScan, &QCheckBox::toggled, this, &RobotWidgets::onFastScanToggled);
    connect(m_cbMuteAudio, &QCheckBox::toggled, this, &RobotWidgets::onMuteAudioToggled);
    connect(m_cbXYReverse, &QCheckBox::toggled, this, &RobotWidgets::onXYReverseToggled);
    connect(m_cbFixationScan, &QCheckBox::toggled, this, &RobotWidgets::onFixationScanToggled);
    connect(m_cbEyeBlinkCheck, &QCheckBox::toggled, this, &RobotWidgets::onEyeBlinkToggled);

    connect(m_radioPresetPediatric, &QRadioButton::toggled, this, &RobotWidgets::onScenePresetButtonToggled);
    connect(m_radioPresetSurgery, &QRadioButton::toggled, this, &RobotWidgets::onScenePresetButtonToggled);
    connect(m_radioPresetNormal, &QRadioButton::toggled, this, &RobotWidgets::onScenePresetButtonToggled);

    // 反转位置按钮
    connect(m_btnReversePos, &QPushButton::clicked, this, &RobotWidgets::on_btReversePos_clicked);

    // 默认：正常模式
    m_radioPresetNormal->setChecked(true);
    applyScenePreset(ScenePreset::Normal);
}

void RobotWidgets::onScenePresetButtonToggled(bool checked)
{
    if (!checked) return;
    QAbstractButton* b = qobject_cast<QAbstractButton*>(sender());
    if (!b || !m_scenePresetGroup) return;

    const int id = m_scenePresetGroup->id(b);
    applyScenePreset(static_cast<ScenePreset>(id));
}

void RobotWidgets::applyScenePreset(ScenePreset preset)
{
    auto setVisibleSafe = [](QWidget* w, bool v) { if (w) w->setVisible(v); };

    // 静默设置勾选状态（只用于UI状态切换），但仍需要手动调用对应接口
    auto setCheckedSilent = [](QCheckBox* cb, bool checked) {
        if (!cb) return;
        QSignalBlocker blocker(cb);
        cb->setChecked(checked);
    };

    // check种类固定
    setVisibleSafe(m_cbMuteAudio, true);
    setVisibleSafe(m_cbFastScan, true);
    setVisibleSafe(m_cbXYReverse, true);
    setVisibleSafe(m_cbFixationScan, true);
    setVisibleSafe(m_btnReversePos, true);
    setVisibleSafe(m_cbEyeBlinkCheck, true);

    // 先“取消其他模式”的勾选效果（相当于切到正常模式）
    // 因为block了信号，所以这里需要手动调用对应的业务接口/信号
    setCheckedSilent(m_cbMuteAudio, false);
    onMuteAudioToggled(false);

    setCheckedSilent(m_cbFastScan, false);
    onFastScanToggled(false);

    setCheckedSilent(m_cbXYReverse, false);
    onXYReverseToggled(false);

    setCheckedSilent(m_cbEyeBlinkCheck, false);
    onEyeBlinkToggled(false);

    setCheckedSilent(m_cbFixationScan, false);
    onFixationScanToggled(false);

    // 切换模式时：仅切换“勾选状态”（控件始终显示），并调用对应接口
    switch (preset) {
    case ScenePreset::Pediatric:
        setCheckedSilent(m_cbMuteAudio, true);
        onMuteAudioToggled(true);

        setCheckedSilent(m_cbFastScan, true);
        onFastScanToggled(true);

        setCheckedSilent(m_cbEyeBlinkCheck, false);
        onEyeBlinkToggled(false);
        break;

    case ScenePreset::Surgery:
        setCheckedSilent(m_cbMuteAudio, true);
        onMuteAudioToggled(true);

        setCheckedSilent(m_cbXYReverse, true);
        onXYReverseToggled(true);

        setCheckedSilent(m_cbFixationScan, true);
        onFixationScanToggled(true);

        setCheckedSilent(m_cbEyeBlinkCheck, false);
        onEyeBlinkToggled(false);
        break;

    case ScenePreset::Normal:
        setCheckedSilent(m_cbEyeBlinkCheck, true);
        onEyeBlinkToggled(true);
        break;
    default:
        // 正常模式：相当于取消其他模式下的所有勾选操作
        break;
    }
}

void RobotWidgets::onXYReverseToggled(bool checked)
{
    // checked==true 表示“反向扫描”，forward 应为 false
    emit xyScanDirChanged(!checked);
}

void RobotWidgets::onEyeBlinkToggled(bool checked)
{
    emit isEyeBlinkChecked(checked);
}

void RobotWidgets::onAcquireEnable()
{
    ui.btSysAcq->setEnabled(true);
}

void RobotWidgets::onAcquireDisable()
{
    ui.btSysAcq->setEnabled(false);
}

void RobotWidgets::onFixationScanToggled(bool checked)
{
    emit alignStateChanged(checked);
}

void RobotWidgets::setRobotSystemCtrl(RobotSystemCtrl* ctrl)
{
    m_RobotSystemCtrl = ctrl;
    m_robotLongMoveTimer->setInterval(300);
    connect(m_robotLongMoveTimer, &QTimer::timeout, this, [this](){
            m_RobotSystemCtrl->SendLongMoveEvent();
        });
    
    if (m_RobotSystemCtrl) {
        // 连接奇异点紧急停止信号
        connect(m_RobotSystemCtrl, &RobotSystemCtrl::emergencyStopTriggered,
                this, &RobotWidgets::onSingularityEmergencyStop);
    }
}


void RobotWidgets::setPatientInfo(int currentExamId, const QString& patientId, const QString& name, const QString& sampleIndex, int gender, int age)
{
    m_currentExamId = currentExamId;
	ui.tbNumberCode->setText(patientId);     // 患者编号  
	ui.txtBoxSampleName->setText(name);      // 患者名字  
	ui.txtBoxSampleIndex->setText(sampleIndex); // 检查序号  
    ui.lineEdit_age->setText(QString::number(age));
	if (gender == 0)
		ui.radioButton->setChecked(true);    // 男  
	else if (gender == 1)
		ui.radioButton_2->setChecked(true);  // 女  
}

void RobotWidgets::paintEvent(QPaintEvent* event)
{
    //设置背景色;
    QPainter painter(this);
    QPainterPath pathBack;
    pathBack.setFillRule(Qt::WindingFill);
    pathBack.addRoundedRect(QRect(0, 0, this->width(), this->height()), 3, 3);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.fillPath(pathBack, QBrush(QColor(0x0, 0x0, 0x0)));

    return QWidget::paintEvent(event);
}
void RobotWidgets::on_btEyesTrackMode_toggled(bool checked)
{   
    m_robotSetting->IsHandTrackMode = checked;
}

void RobotWidgets::setActualAngle(double centerX, double centerY)
{
	//ui.ActualAngleX_lineEdit->setText(QString::number(centerX, 'f', 2));
	//ui.ActualAngleY_lineEdit->setText(QString::number(centerY, 'f', 2));
}

void RobotWidgets::on_btUseCurAngle_clicked()
{
	// 使用当前实际角度：设置期望角度（OCT拍摄参数）
	setExpectedFixationAngle(gridXCurActual, gridYCurActual);
	m_robotSetting->requiredAngle_pupil[0] = gridXCurActual;
	m_robotSetting->requiredAngle_pupil[1] = gridYCurActual;

	// 保存期望角度到数据库作为该检测项目和眼别的配置
	saveExpectedAngleToDatabase(gridXCurActual, gridYCurActual);

	qDebug() << "Use current angle clicked - set expected angle to:" << gridXCurActual << gridYCurActual;
}

void RobotWidgets::updateFixationPoint(double angleX, double angleY)
{
	// 将角度传递给固视灯控件
	if (ui.lbFixationLamp) {
		ui.lbFixationLamp->updateCurrentFixationFromPupilAngle(angleX, angleY);
	}
}

void RobotWidgets::updateSampleIndexReadOnly()
{
	const User* cur = CurContext::GetInstance()->curUser();
	if (cur) {
		int lvl = cur->level;
		// 只有级别为1的用户才能编辑序号，其他用户只读
		ui.txtBoxSampleIndex->setReadOnly(lvl != 1);
	}
	else {
		// 如果没有当前用户，设置为只读
		ui.txtBoxSampleIndex->setReadOnly(true);
	}
}

void RobotWidgets::on_radioButton_toggled(bool checked)
{
	if (!checked) return; 

	QRadioButton* button = qobject_cast<QRadioButton*>(sender());

	if (button == ui.radioButton_light_1)
	{
		FixationTrackCtrl::GetInstance()->cottuShow(5);
	}
	else if (button == ui.radioButton_light_2)
	{
		FixationTrackCtrl::GetInstance()->cottuShow(3);
	}
	else if (button == ui.radioButton_light_3)
	{
		FixationTrackCtrl::GetInstance()->cottuShow(4);
	}
	else if (button == ui.radioButton_light_4)
	{
		FixationTrackCtrl::GetInstance()->cottuShow(6);
	}
}
void RobotWidgets::radioButtonClicked()
{
	QRadioButton* button = qobject_cast<QRadioButton*>(sender());
	if (button)
	{
		// 这里可以用 property 取保存的模式标志
		int exam_item_id = button->property("exam_item_id").toInt();
		m_curExamItemId = exam_item_id;
		const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(m_curExamItemId);
		m_octCfgPara->scan_mode = item->mode.toStdString();
		m_octCfgPara->uiNumAscan = item->num_ascan;
		m_octCfgPara->uiNumBscan = item->num_bscan;
		m_octCfgPara->uiNumBscanCfg = item->num_bscan;
		//cslong 20250711 射线扫描使用uiAc,uiBc参数
		m_octCfgPara->uiAc = item->num_ascan;
		m_octCfgPara->uiBc = item->num_bscan; 		
		m_octCfgPara->uiNumBscanRepeat = item->bscan_repeat;
		m_octCfgPara->fXRangeV = item->x_range_v;
		m_octCfgPara->fYRangeV = item->y_range_v;
		m_octCfgPara->fXRangeVCfg = item->x_range_v;
		m_octCfgPara->fYRangeVCfg = item->y_range_v;
		m_octCfgPara->scan_name = item->name.toStdString();//cslong 20250530
		m_octCfgPara->bscan_step = item->bsacn_step;
        m_octCfgPara->fRScatter = item->x_range_v / 2;
		m_robotSetting->m_octBscanStep = item->bsacn_step;

		//加载新的配置清除临时调整配置
		m_octCfgPara->fYOffsetVDynamic = 0;
		m_octCfgPara->fXOffsetVDynamic = 0;

		m_octCfgPara->fXOffsetV = m_octCfgPara->fXOffsetVCfg;
		m_octCfgPara->fYOffsetV = m_octCfgPara->fYOffsetVCfg;

        m_octCfgPara->m_cfgIsChange = 1;

		QString scanName = QString::fromStdString(m_octCfgPara->scan_name);
		bool isOpticNerveOCTA = scanName.contains("视神经OCTA") || scanName.contains("视盘OCTA");
		bool isRetinaOCTA = scanName.contains("视神经OCTA") || scanName.contains("视盘OCTA") || scanName.contains("黄斑OCTA");
		Q_UNUSED(isRetinaOCTA);
		if (isOpticNerveOCTA) {
			// 视盘模式
			m_octCfgPara->pythonModelType = 2;
		}

		CurContext::GetInstance()->setCurExamItem(*item); // 记录当前选中
		// 根据选中的检查项目更新注视角度
		handleExamItemChanged(exam_item_id);
		emit configUpdated();
	}
}

void RobotWidgets::applyFollowUpFixationAngle()
{
	InstrumentDynamicInfo* pDynInfo = CurContext::GetInstance()->curInstrumentDynamicInfo();
	if (!pDynInfo) {
		qWarning() << "Follow mode: No dynamic info available";
		return;
	}

	// 恢复引导角度（用于固视灯控制）
	int guideAngleX = pDynInfo->Guid_fixation_angleX;
	int guideAngleY = pDynInfo->Guid_fixation_angleY;

	// 恢复期望角度（OCT拍摄参数）
	double expectedAngleX = pDynInfo->Expectation_angleX;
	double expectedAngleY = pDynInfo->Expectation_angleY;

	// 设置引导角度到UI（不影响期望角度）
	syncFixationAngleToHardware(guideAngleX, guideAngleY);

	// 设置期望角度到SettingInfo（OCT拍摄参数）
	setExpectedFixationAngle(expectedAngleX, expectedAngleY);

	FixationAngle followAngle;
	followAngle.angle_id = -1;  // 随访模式标识
	followAngle.exam_item_id = getCurrentExamItemId();
	followAngle.eye_type = isLeftEyeChecked() ? 0 : 1;
	followAngle.angle_X = expectedAngleX;  // 保存期望角度
	followAngle.angle_Y = expectedAngleY;  // 保存期望角度
	CurContext::GetInstance()->setCurFixationAngle(followAngle);

	qDebug() << "Follow mode: Applied guide angle" << guideAngleX << guideAngleY
		<< "and expected angle" << expectedAngleX << expectedAngleY;
}

void RobotWidgets::syncFixationAngleToHardware(double angleX, double angleY)
{
	// 该方法现在只设置引导角度，不影响期望角度
	// 期望角度（SettingInfo::gaze_X/Y）专门用于OCT拍摄流程

	// 更新固视灯的引导位置显示（需要临时断开信号避免循环调用）
	if (ui.lbFixationLamp) {
		// 断开信号连接
		disconnect(ui.lbFixationLamp, &FixationLampLabel::guidePositionChanged, nullptr, nullptr);

		// 将角度转换为网格坐标并设置到固视灯
		int gridX = static_cast<int>(angleX / 1.75 + 16);  // DEGREES_PER_GRID = 1.75, GRID_CENTER = 16
		int gridY = static_cast<int>(-angleY / 1.75 + 16); // Y轴取反
		ui.lbFixationLamp->setGuideGazePosition(gridX, gridY);

		// 重新连接信号 - 但不更新文本框（文本框显示期望角度）
		connect(ui.lbFixationLamp, &FixationLampLabel::guidePositionChanged,
			m_fixationLampController, &FixationLampController::onGuidePositionChanged);

		// 手动触发硬件更新，因为setGuideGazePosition时信号被断开了
		if (m_fixationLampController) {
			m_fixationLampController->onGuidePositionChanged(angleX, angleY);
			qDebug() << "Manual hardware update triggered for guide angle:" << angleX << angleY;
		}

		ui.lbFixationLamp->update();
	}

	qDebug() << "Synced guide angle to hardware:" << angleX << angleY << "(UI text boxes unchanged - showing expected angle)";
}


void RobotWidgets::setExpectedFixationAngle(double angleX, double angleY)
{
	// 专门用于设置期望角度（OCT拍摄流程使用参数）
	SettingInfo::GetInstance()->gaze_X = FixationLampController::angleToHardwareGazeX(angleY);
	SettingInfo::GetInstance()->gaze_Y = FixationLampController::angleToHardwareGazeY(angleX);

	// 更新UI文本框显示期望角度
	setFixationAngles(angleX, angleY);

	// 更新固视灯的期望角度显示
	if (ui.lbFixationLamp) {
		ui.lbFixationLamp->updateExpectedGazeFromSettings();
		ui.lbFixationLamp->update();
	}

	qDebug() << "Set expected fixation angle:" << angleX << angleY
		<< "-> hardware:" << SettingInfo::GetInstance()->gaze_X << SettingInfo::GetInstance()->gaze_Y;
}

void RobotWidgets::saveExpectedAngleToDatabase(double angleX, double angleY)
{
	int examItemId = getCurrentExamItemId();
	int eyeType = isLeftEyeChecked() ? 0 : 1;

	// 查找是否已存在该检测项目和眼别的配置
	QList<FixationAngle> existingAngles = FixationAngleManager::GetInstance()
		->getFixationAnglesByExamItemAndEye(examItemId, eyeType);

	FixationAngle angleToSave;
	angleToSave.exam_item_id = examItemId;
	angleToSave.eye_type = eyeType;
	angleToSave.angle_X = angleX;  // 保存期望角度
	angleToSave.angle_Y = angleY;  // 保存期望角度

	bool success = false;
	if (!existingAngles.isEmpty()) {
		// 更新现有记录
		angleToSave.angle_id = existingAngles.first().angle_id;
		success = FixationAngleManager::GetInstance()->updateFixationAngle(angleToSave);
		qDebug() << "Updated FixationAngle record:" << angleToSave.angle_id
			<< "with expected angle:" << angleX << angleY;
	}
	else {
		// 创建新记录
		success = FixationAngleManager::GetInstance()->addFixationAngle(angleToSave);
		qDebug() << "Created new FixationAngle record for exam item:" << examItemId
			<< "eye type:" << eyeType << "with expected angle:" << angleX << angleY;
	}

	if (success) {
		// 更新上下文中的FixationAngle
		CurContext::GetInstance()->setCurFixationAngle(angleToSave);
		qDebug() << "Successfully saved expected angle to database";
	}
	else {
		qWarning() << "Failed to save expected angle to database";
	}
}

void RobotWidgets::loadFixationAngleFromDatabase(int examItemId, int eyeType)
{
	QList<FixationAngle> fixationAngles = FixationAngleManager::GetInstance()
		->getFixationAnglesByExamItemAndEye(examItemId, eyeType);

	if (!fixationAngles.isEmpty()) {
		const FixationAngle& foundAngle = fixationAngles.first();

		// 设置为当前注视角度上下文
		CurContext::GetInstance()->setCurFixationAngle(foundAngle);

		// FixationAngle.angle_X/Y现在保存期望角度，设置到期望角度
		setExpectedFixationAngle(foundAngle.angle_X, foundAngle.angle_Y);

		// 引导角度使用期望角度作为初始值（用户可以通过双击修改）
		syncFixationAngleToHardware(foundAngle.angle_X, foundAngle.angle_Y);

		qDebug() << "Normal mode: Loaded expected angle for exam item" << examItemId
			<< "eye type" << eyeType << "expected angle:" << foundAngle.angle_X << foundAngle.angle_Y;
	}
	else {
		qDebug() << "No fixation angle found for exam item" << examItemId << "eye type" << eyeType;
		// 设置默认值 (0, 0)
		setExpectedFixationAngle(0, 0);
		syncFixationAngleToHardware(0, 0);
	}
}

void RobotWidgets::handleExamItemChanged(int examItemId)
{
	if (CfgPara::GetInstance()->isFollow()) {
		// 随访模式：需要区分两种情况
		// 1. 如果是初始进入随访模式，使用随访数据
		// 2. 如果是在随访过程中切换扫描模式，加载新模式的角度配置

		InstrumentDynamicInfo* pDynInfo = CurContext::GetInstance()->curInstrumentDynamicInfo();
		if (pDynInfo && pDynInfo->record_id > 0) {
			// 检查当前扫描模式是否与随访记录的模式一致
			const ExamRecord* curRecord = CurContext::GetInstance()->curExamRecord();
			if (curRecord && curRecord->mode_id == examItemId) {
				// 模式一致，使用随访数据
				applyFollowUpFixationAngle();
			}
			else {
				// 模式不一致，说明用户切换了扫描模式，加载新模式的角度配置
				int eyeType = isLeftEyeChecked() ? 0 : 1;
				loadFixationAngleFromDatabase(examItemId, eyeType);
				qDebug() << "Follow mode: Switched to different scan mode" << examItemId << "- loading new angle config";
			}
		}
		else {
			// 没有随访数据，使用默认模式加载
			int eyeType = isLeftEyeChecked() ? 0 : 1;
			loadFixationAngleFromDatabase(examItemId, eyeType);
		}
	}
	else {
		// 普通模式：从数据库加载
		int eyeType = isLeftEyeChecked() ? 0 : 1;
		loadFixationAngleFromDatabase(examItemId, eyeType);
	}
}

QPushButton* RobotWidgets::getBtSysAcq()
{
		return ui.btSysAcq;
}

QPushButton* RobotWidgets::getBtbtRobInitPos()
{
	return ui.btRobInitPos;
}

void RobotWidgets::handleEyeTypeChanged()
{
	if (CfgPara::GetInstance()->isFollow()) {
		// 随访模式：检查眼别是否与随访记录一致
		const ExamRecord* curRecord = CurContext::GetInstance()->curExamRecord();
		int currentEyeType = isLeftEyeChecked() ? 0 : 1;

		if (curRecord && curRecord->eye_type == currentEyeType) {
			// 眼别一致，使用随访数据
			applyFollowUpFixationAngle();
			qDebug() << "Follow mode: Eye type matches record - using follow-up data";
		}
		else {
			// 眼别不一致，加载新眼别的角度配置
			loadFixationAngleFromDatabase(getCurrentExamItemId(), currentEyeType);
			qDebug() << "Follow mode: Eye type changed - loading new angle config for eye type" << currentEyeType;
		}
	}
	else {
		// 普通模式：根据新眼别从数据库加载
		int eyeType = isLeftEyeChecked() ? 0 : 1;
		loadFixationAngleFromDatabase(getCurrentExamItemId(), eyeType);
	}
}

void RobotWidgets::on_btFocusFace_toggled(bool checked) {
    if (checked) {
        m_RobotSystemCtrl->SetAnglePos();
    }
    else {
        m_RobotSystemCtrl->doStopRobotPreTrack();
    }    
}
void RobotWidgets::on_btSysAcq_clicked() {
	m_RobotSystemCtrl->SetRobotInitPos();
    emit AcqStart();  
	emit btSysAcqClicked();
}
void RobotWidgets::robotMovePost() {
	m_RobotSystemCtrl->GoInitPos(m_robotSetting->InitPosDataMove);
}
void RobotWidgets::on_btSeat_clicked() {
    m_RobotSystemCtrl->GoInitPos(m_robotSetting->InitPosDataSeat);
}
void RobotWidgets::on_btStand_clicked() {
    m_RobotSystemCtrl->GoInitPos(m_robotSetting->InitPosDataStand);
}
void RobotWidgets::on_btReversePos_clicked()
{
    m_RobotSystemCtrl->GoInitPos(m_robotSetting->InitPosDataReversal);
}

void RobotWidgets::on_btLieFlat_clicked() {
    m_RobotSystemCtrl->GoInitPos(m_robotSetting->InitPosDataLieFlat);
}
void RobotWidgets::on_btLieHalf_clicked()
{
    m_RobotSystemCtrl->GoInitPos(m_robotSetting->InitPosDataLieHalf);
}
void RobotWidgets::on_btRobInitPos_clicked() { 
	m_RobotSystemCtrl->ResetRobot();
	emit btRobInitPosClicked();
}
void RobotWidgets::on_btOpenCamera_clicked() { m_RobotSystemCtrl->OpenCamera(); }
void RobotWidgets::slotbtCameraPreviewToggloed(bool isChecked)
{
	// 相机浏览开关：控制机器人相机预览与慢速提示音
	if (!m_RobotSystemCtrl)
	{
		return;
	}

	if (isChecked)
	{
		// 启动机器人/相机预览
		m_RobotSystemCtrl->Start();
	}
	else
	{
		// 停止机器人/相机预览
		m_RobotSystemCtrl->Stop();

		// 关闭当前音频
		if (FixationTrackCtrl::GetInstance())
		{
			FixationTrackCtrl::GetInstance()->stopAudio();
		}
	}
}


void RobotWidgets::on_btResetCamera_clicked() { m_RobotSystemCtrl->CameraReset(); }

void RobotWidgets::on_btXPos_pressed() { m_RobotSystemCtrl->MoveRelL(0, 1); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btXNeg_pressed() { m_RobotSystemCtrl->MoveRelL(0, 0); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btYPos_pressed() { m_RobotSystemCtrl->MoveRelL(1, 0); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btYNeg_pressed() { m_RobotSystemCtrl->MoveRelL(1, 1); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btZPos_pressed() { m_RobotSystemCtrl->MoveRelL(2, 1); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btZNeg_pressed() { m_RobotSystemCtrl->MoveRelL(2, 0); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btRxPos_pressed() { m_RobotSystemCtrl->MoveRelL(3, 1); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btRxNeg_pressed() { m_RobotSystemCtrl->MoveRelL(3, 0); m_robotLongMoveTimer->start();}
void RobotWidgets::on_btRyPos_pressed() { m_RobotSystemCtrl->MoveRelL(4, 1); m_robotLongMoveTimer->start(); }
void RobotWidgets::on_btRyNeg_pressed() { m_RobotSystemCtrl->MoveRelL(4, 0); m_robotLongMoveTimer->start(); }
void RobotWidgets::on_btRzPos_pressed() { m_RobotSystemCtrl->MoveRelL(5, 1); m_robotLongMoveTimer->start(); }
void RobotWidgets::on_btRzNeg_pressed() { m_RobotSystemCtrl->MoveRelL(5, 0); m_robotLongMoveTimer->start(); }

void RobotWidgets::on_btXPos_released() { m_RobotSystemCtrl->StopLongMove(0, 1); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btXNeg_released() { m_RobotSystemCtrl->StopLongMove(0, 0); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btYPos_released() { m_RobotSystemCtrl->StopLongMove(1, 0); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btYNeg_released() { m_RobotSystemCtrl->StopLongMove(1, 1); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btZPos_released() { m_RobotSystemCtrl->StopLongMove(2, 1); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btZNeg_released() { m_RobotSystemCtrl->StopLongMove(2, 0); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btRxPos_released() { m_RobotSystemCtrl->StopLongMove(3, 1); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btRxNeg_released() { m_RobotSystemCtrl->StopLongMove(3, 0); m_robotLongMoveTimer->stop();}
void RobotWidgets::on_btRyPos_released() { m_RobotSystemCtrl->StopLongMove(4, 1); m_robotLongMoveTimer->stop(); }
void RobotWidgets::on_btRyNeg_released() { m_RobotSystemCtrl->StopLongMove(4, 0); m_robotLongMoveTimer->stop(); }
void RobotWidgets::on_btRzPos_released() { m_RobotSystemCtrl->StopLongMove(5, 1); m_robotLongMoveTimer->stop(); }
void RobotWidgets::on_btRzNeg_released() { m_RobotSystemCtrl->StopLongMove(5, 0); m_robotLongMoveTimer->stop(); }
 
QString RobotWidgets::getPatientId() const {
	return ui.tbNumberCode->text();
}
QString RobotWidgets::getPatientName() const {
	return ui.txtBoxSampleName->text();
}
QString RobotWidgets::getSampleIndex() const {
	return ui.txtBoxSampleIndex->text();
}
int RobotWidgets::getGender() const {
	return ui.radioButton->isChecked() ? 0 : 1; 
}
int RobotWidgets::getAge() const {
	return ui.lineEdit_age->text().toInt();
}

int RobotWidgets::getCurrentExamItemId() const
{
	return m_curExamItemId;
}


bool RobotWidgets::isLeftEyeChecked() const
{
	return ui.radioBtn_rbtIsLeft->isChecked();
}

bool RobotWidgets::isRightEyeChecked() const
{
	return ui.radioBtn_rbtIsRight->isChecked();
}

int RobotWidgets::getCurrentExamId() const
{
    return m_currentExamId;
}

void RobotWidgets::UpDataUI()
{
    int flag;
    m_RobotSystemCtrl->GetRobotState(flag);
    if (flag == systemState::init ||
        flag == systemState::prePos)
    {
        if (!ui.btYPos->isEnabled())
        {
            ui.btYPos->setEnabled(true);
            ui.btXNeg->setEnabled(true);
            ui.btYNeg->setEnabled(true);
            ui.btXPos->setEnabled(true);
            ui.btFocusFace->setEnabled(true);
            ui.btZPos->setEnabled(true);
            ui.btZNeg->setEnabled(true);
            ui.btRxPos->setEnabled(true);
            ui.btRxNeg->setEnabled(true);
            ui.btRyPos->setEnabled(true);
            ui.btRyNeg->setEnabled(true);
			ui.btRzPos->setEnabled(true);
			ui.btRzNeg->setEnabled(true);
            ui.btStand->setEnabled(true);
            ui.btSeat->setEnabled(true);
            ui.btLieHalf->setEnabled(true);
            ui.btLieFlat->setEnabled(true);
        }
    }
    else
    {
        if (ui.btYPos->isEnabled())
        {
            ui.btYPos->setEnabled(false);
            ui.btXNeg->setEnabled(false);
            ui.btYNeg->setEnabled(false);
            ui.btXPos->setEnabled(false);
            ui.btFocusFace->setEnabled(false);
            ui.btZPos->setEnabled(false);
            ui.btZNeg->setEnabled(false);
            ui.btRxPos->setEnabled(false);
            ui.btRxNeg->setEnabled(false);
            ui.btRyPos->setEnabled(false);
            ui.btRyNeg->setEnabled(false);
			ui.btRzPos->setEnabled(false);
			ui.btRzNeg->setEnabled(false);
            ui.btStand->setEnabled(false);
            ui.btSeat->setEnabled(false);
            ui.btLieHalf->setEnabled(false);
            ui.btLieFlat->setEnabled(false);
        }
    }  

    if (m_RobotSystemCtrl->getFacePoseTrackingStatus() == false) {
        ui.btFocusFace->toggled(false);
        ui.btFocusFace->setChecked(false);
        //ui.btFocusFace->setEnabled(true);
    }
}

bool RobotWidgets::isCameraPreviewChecked() const
{
	return ui.btCameraPreview->isChecked();
}
void RobotWidgets::setCameraPreviewChecked(bool checked)
{
	ui.btCameraPreview->setChecked(checked);
	if (checked) {
		emit ui.btOpenCamera->clicked();
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
		emit ui.btCameraPreview->toggled(checked);
	} else {
		// 确保停止相机预览
		emit ui.btCameraPreview->toggled(checked);
	}
}

int RobotWidgets::getLightModeId() const
{
	return ui.BtnGroup_Fixationlamp->checkedId();
}

void RobotWidgets::setLightModeId(int id)
{
	QAbstractButton* b = ui.BtnGroup_Fixationlamp->button(id);
	if (b) {
		b->setChecked(true);
		emit b->clicked();
		qDebug() << "Set light mode ID:" << id << "button found and clicked";
	}
	else {
		qWarning() << "Light mode button not found for ID:" << id << "- setting default (ID 0)";
		// 如果指定ID的按钮不存在，设置默认的第一个按钮
		QAbstractButton* defaultButton = ui.BtnGroup_Fixationlamp->button(0);
		if (defaultButton) {
			defaultButton->setChecked(true);
			emit defaultButton->clicked();
			qDebug() << "Set default light mode (ID 0)";
		}
	}
}

int RobotWidgets::getCheckedExamItemId() const
{
	for (auto btn : m_examModeButtons) {
		if (btn->isChecked())
			return btn->property("exam_item_id").toInt();
	}
	return 0;
}
void RobotWidgets::setCheckedExamItemId(int id)
{
	// 设定选中按钮
	for (auto btn : m_examModeButtons) {
		if (btn->property("exam_item_id").toInt() == id) {
			btn->setChecked(true);
			break;
		}
	}
	// 触发一次
	for (auto btn : m_examModeButtons) {
		if (btn->isChecked()) {
			emit btn->clicked();
			break;
		}
	}
}

void RobotWidgets::setCheckedExamItemIdSilently(int id)
{
	// 仅设置UI状态，不触发点击事件，避免随访模式下的重复设置
	for (auto btn : m_examModeButtons) {
		if (btn->property("exam_item_id").toInt() == id) {
			btn->setChecked(true);
			m_curExamItemId = id;
			const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(id);
			if (item) {
				// 静默更新OCT配置参数，不触发信号
				m_octCfgPara->scan_mode = item->mode.toStdString();
				m_octCfgPara->uiNumAscan = item->num_ascan;
				m_octCfgPara->uiNumBscan = item->num_bscan;
				m_octCfgPara->uiNumBscanCfg = item->num_bscan;
				m_octCfgPara->uiAc = item->num_ascan;
				m_octCfgPara->uiBc = item->num_bscan;
				m_octCfgPara->uiNumBscanRepeat = item->bscan_repeat;
				m_octCfgPara->fXRangeV = item->x_range_v;
				m_octCfgPara->fYRangeV = item->y_range_v;
				m_octCfgPara->fXRangeVCfg = item->x_range_v;
				m_octCfgPara->fYRangeVCfg = item->y_range_v;
				m_octCfgPara->scan_name = item->name.toStdString();
				m_octCfgPara->bscan_step = item->bsacn_step;
				m_robotSetting->m_octBscanStep = item->bsacn_step;

				//加载新的配置清除临时调整配置
				m_octCfgPara->fYOffsetVDynamic = 0;
				m_octCfgPara->fXOffsetVDynamic = 0;

				m_octCfgPara->m_cfgIsChange = 1;
				emit configUpdated();
			}
			break;
		}
	}
}

int RobotWidgets::getStrengthId() const
{
	return ui.buttonGroup__strength->checkedId();
}
void RobotWidgets::setStrengthId(int id)
{
	QAbstractButton* b = ui.buttonGroup__strength->button(id);
	if (b) {
		b->setChecked(true);
		emit b->clicked();
	}
}

double RobotWidgets::getRequireAngleX() const
{
	return ui.expectedAngleX_lineEdit->text().toDouble();
}

double RobotWidgets::getRequireAngleY() const
{
	return ui.expectedAngleY_lineEdit->text().toDouble();
}

void RobotWidgets::onEyeTypeChanged()
{
	if (sender()) {
		// 当眼别改变时，更新注视角度
		handleEyeTypeChanged();
	}
}

double RobotWidgets::getFixationAngleX() const
{
	return ui.expectedAngleX_lineEdit->text().toDouble();
}

double RobotWidgets::getFixationAngleY() const
{
	return ui.expectedAngleY_lineEdit->text().toDouble();
}

void RobotWidgets::setEyeType(int eyeType)
{
	if (eyeType == 0) {
		ui.radioBtn_rbtIsLeft->setChecked(true);
	}
	else if (eyeType == 1) {
		ui.radioBtn_rbtIsRight->setChecked(true);
	}
}

bool RobotWidgets::getMode()
{
	const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(m_curExamItemId);
    return ExamItemManager::isOCTA(*item);
}

void RobotWidgets::setRefractionType(int refractionType)
{
	// 根据屈光不正类型设置对应的单选按钮
	switch (refractionType) {
	case 0: ui.rbAL_N->setChecked(true); break;    // 正常
	case 1: ui.rbAL_M->setChecked(true); break;    // 近视
	case 2: ui.rbAL_W->setChecked(true); break;    // 远视
	case 3: ui.rbAL_Un->setChecked(true); break;   // 未知
	case 4: ui.rbAL_Inf->setChecked(true); break;  // 无穷
	default: ui.rbAL_N->setChecked(true); break;
	}
}

void RobotWidgets::setExamItemByName(const QString& itemName)
{
	for (auto btn : m_examModeButtons) {
		if (btn->text() == itemName) {
			if (!btn->isChecked()) {
				btn->setChecked(true);
			}
			break;
		}
	}
}

void RobotWidgets::setFixationAngles(double angleX, double angleY)
{
	ui.expectedAngleX_lineEdit->setText(QString::number(angleX, 'f', 2));
	ui.expectedAngleY_lineEdit->setText(QString::number(angleY, 'f', 2));
}

FixationLampLabel* RobotWidgets::getFixationLampLabel() const
{
    return ui.lbFixationLamp;
}

void RobotWidgets::onFixationLampAutoAdjusted(double newGuideAngleX, double newGuideAngleY)
{
    // BIT8固视灯自动调节后，同步更新UI的引导角度显示
    qDebug() << "RobotWidgets: Received BIT8 auto-adjustment signal, updating guide angle to:" 
             << newGuideAngleX << newGuideAngleY;
    
    // 1. 使用syncFixationAngleToHardware来同步硬件引导角度（这会更新黄色矩形位置）
    syncFixationAngleToHardware(newGuideAngleX, newGuideAngleY);
    
    // 2. 更新RequireAngleX/Y_lineEdit文本框显示（显示引导角度）
    ui.expectedAngleX_lineEdit->setText(QString::number(newGuideAngleX, 'f', 1));
    ui.expectedAngleY_lineEdit->setText(QString::number(newGuideAngleY, 'f', 1));
    
    qDebug() << "RobotWidgets: BIT8 auto-adjustment UI sync completed";
}

// ===== 奇异点相关代码 =====

void RobotWidgets::onSingularityEmergencyStop(SingularityType type, const QString& message)
{
    // 如果对话框已经显示，不重复创建
    if (m_singularityWarningDialog && m_singularityWarningDialog->isVisible()) {
        return;
    }
    
    // 创建并显示奇异点警告对话框（非模态）
    m_singularityWarningDialog = new SingularityWarningDialog(this);
    
    // 连接远离奇异点按钮的信号
    connect(m_singularityWarningDialog, &SingularityWarningDialog::escapeButtonPressed, 
            this, &RobotWidgets::onEscapeButtonPressed);
    connect(m_singularityWarningDialog, &SingularityWarningDialog::escapeButtonReleased, 
            this, &RobotWidgets::onEscapeButtonReleased);

    // 连接单关节微调按钮信号
    connect(m_singularityWarningDialog, &SingularityWarningDialog::jointStepMinusClicked,
            this, &RobotWidgets::onJointStepMinusClicked);
    connect(m_singularityWarningDialog, &SingularityWarningDialog::jointStepPlusClicked,
            this, &RobotWidgets::onJointStepPlusClicked);
    
    connect(m_singularityWarningDialog, &SingularityWarningDialog::jointStepPlusClicked,
        this, &RobotWidgets::onJointStepPlusClicked);

    connect(m_singularityWarningDialog, &SingularityWarningDialog::singularityRobotArmResetClicked,
        this, &RobotWidgets::on_btRobInitPos_clicked);
    // 获取检测结果的置信度
    double confidence = 0.9; // 默认高置信度
    if (m_RobotSystemCtrl && m_RobotSystemCtrl->m_singularityMonitor) {
        // 可以从监控器获取更详细的信息
        confidence = 0.9;
    }
    
    m_singularityWarningDialog->setSingularityInfo(type, message, confidence);
    
    // 如果是肘关节奇异点或碰撞点，更新按钮文本显示正确的运动方向
    if (type == SingularityType::ELBOW_SINGULARITY) {
        QPushButton* escapeBtn = m_singularityWarningDialog->getEscapeButton();
        if (escapeBtn && m_RobotSystemCtrl && m_RobotSystemCtrl->m_robotic) {
            double joint_angles[6] = {0};
            if (m_RobotSystemCtrl->m_robotic->ReadActPosJ(joint_angles)) {
                double currentJ3 = joint_angles[2];
                QString directionText = (currentJ3 < 0) ? "J3-" : "J3+";
                escapeBtn->setText(QString("点击远离奇异点 (%1)").arg(directionText));
            }
        }
    }
    else if (type == SingularityType::COLLISION_SINGULARITY) {
    }
    
    // 非模态显示对话框
    m_singularityWarningDialog->show();
    
    // 创建定时器，定期检查奇异点状态
    if (!m_singularityCheckTimer) {
        m_singularityCheckTimer = new QTimer(this);
        connect(m_singularityCheckTimer, &QTimer::timeout, 
                this, &RobotWidgets::checkSingularityStatusForDialog);
    }
    
    // 每500ms检查一次
    m_singularityCheckTimer->start(500);
}

void RobotWidgets::checkSingularityStatusForDialog()
{
    // 如果对话框不存在或已关闭，停止定时器并重置监控状态
    if (!m_singularityWarningDialog || !m_singularityWarningDialog->isVisible()) {
        if (m_singularityCheckTimer) {
            m_singularityCheckTimer->stop();
        }
        
        // 对话框被手动关闭时，也要重置监控器状态
        // 否则无法继续监控新的奇异点
        if (m_RobotSystemCtrl && m_RobotSystemCtrl->m_singularityMonitor) {
            m_RobotSystemCtrl->m_singularityMonitor->resetEmergencyStop();
        }
        
        return;
    }
    
    // 检查机器人控制器是否可用
    if (!m_RobotSystemCtrl || !m_RobotSystemCtrl->m_singularityMonitor) {
        return;
    }
    
    // 执行一次奇异点检测
    m_RobotSystemCtrl->checkSingularityStatus();
    
    // 检查当前是否仍在奇异点区域
    // 判断实际的奇异点状态
    SingularityType currentType = m_RobotSystemCtrl->m_singularityMonitor->getCurrentSingularity();
    bool stillInSingularity = (currentType != SingularityType::NONE);
    
    if (!stillInSingularity) {
        // 机器人已脱离奇异点区域
        m_singularityWarningDialog->updateStatusLabel("机器人已脱离奇异点区域，对话框将自动关闭...");
        
        // 延迟1秒后关闭对话框
        QTimer::singleShot(1000, this, [this]() {
            if (m_singularityWarningDialog) {
                m_singularityWarningDialog->close();
                m_singularityWarningDialog->deleteLater();
                m_singularityWarningDialog = nullptr;
            }
            
            // 停止定时器
            if (m_singularityCheckTimer) {
                m_singularityCheckTimer->stop();
            }
            
            // 重置监控器的紧急停止状态
            if (m_RobotSystemCtrl && m_RobotSystemCtrl->m_singularityMonitor) {
                m_RobotSystemCtrl->m_singularityMonitor->resetEmergencyStop();
            }
        });
    } else {
        // 仍在奇异点区域，更新状态
        m_singularityWarningDialog->updateStatusLabel("等待机器人脱离奇异点区域...");
    }
}

void RobotWidgets::onEscapeButtonPressed()
{
    if (!m_RobotSystemCtrl) {
        qWarning() << "RobotWidgets: Robot controller not available!";
        return;
    }
	m_RobotSystemCtrl->m_robotic->XToStandby();
	// 使用std延时3秒
	std::this_thread::sleep_for(std::chrono::seconds(3));
	m_RobotSystemCtrl->m_robotic->SetOverride(1.0); // 速度设置为100%
    // 读取当前关节角度
    double joint_angles[6] = {0};
    if (!m_RobotSystemCtrl->m_robotic->ReadActPosJ(joint_angles)) {
        qWarning() << "RobotWidgets: Failed to read joint positions";
        return;
    }
    
    // 获取当前奇异点类型
    SingularityType currentType = SingularityType::NONE;
    if (m_RobotSystemCtrl->m_singularityMonitor) {
        currentType = m_RobotSystemCtrl->m_singularityMonitor->getCurrentSingularity();
    }
    
    int nAxisId = 2;      // 默认J3关节（肘关节）
    int nDirection = 0;   // 运动方向
    double dDistance = 10.0; // 运动距离（度）
    QString jointName = "J3";
    
    if (currentType == SingularityType::ELBOW_SINGULARITY) {
        // 肘关节奇异点：让J3远离0°
        double currentJ3 = joint_angles[2];
        nAxisId = 2; // J3关节（索引2）
        nDirection = (currentJ3 < 0) ? 0 : 1;
        jointName = "J3";
    }
    else if (currentType == SingularityType::COLLISION_SINGULARITY) {
        // 碰撞点：让J5回到安全区间
        double currentJ5 = joint_angles[4];
        nAxisId = 4; // J5关节（索引4）
        nDirection = (currentJ5 < 0) ? 1 : 0;
        jointName = "J5";
        dDistance = 5.0; // 碰撞点使用较小的步长，更安全
    }
    else {
        qWarning() << "RobotWidgets: Unknown singularity type in escape button handler";
        return;
    }
    
    // 调用机器人控制器，让指定关节远离奇异点
    int nRet = m_RobotSystemCtrl->m_robotic->MoveRelJ(nAxisId, nDirection, dDistance);
    
    if (nRet != 0) {
        qWarning() << "RobotWidgets: MoveRelJ failed with error code:" << nRet;
    }
    
    // 更新按钮文本提示用户正在运动
    if (m_singularityWarningDialog) {
        QPushButton* escapeBtn = m_singularityWarningDialog->getEscapeButton();
        if (escapeBtn) {
            QString directionText = (nDirection == 1) ? QString("%1+").arg(jointName) : QString("%1-").arg(jointName);
            escapeBtn->setText(QString("正在远离奇异点 (%1)...").arg(directionText));
        }
    }
}

void RobotWidgets::onEscapeButtonReleased()
{
    if (!m_RobotSystemCtrl) {
        return;
    }
    
    // 读取当前关节角度，更新按钮文本显示正确的方向提示
    if (m_singularityWarningDialog) {
        QPushButton* escapeBtn = m_singularityWarningDialog->getEscapeButton();
        if (escapeBtn) {
            double joint_angles[6] = {0};
            if (m_RobotSystemCtrl->m_robotic->ReadActPosJ(joint_angles)) {
                // 获取当前奇异点类型
                SingularityType currentType = SingularityType::NONE;
                if (m_RobotSystemCtrl->m_singularityMonitor) {
                    currentType = m_RobotSystemCtrl->m_singularityMonitor->getCurrentSingularity();
                }
                
                QString directionText;
                if (currentType == SingularityType::ELBOW_SINGULARITY) {
                    double currentJ3 = joint_angles[2];
                    directionText = (currentJ3 < 0) ? "J3-" : "J3+";
                }
                else if (currentType == SingularityType::COLLISION_SINGULARITY) {
                    double currentJ5 = joint_angles[4];
                    directionText = (currentJ5 < 0) ? "J5+" : "J5-";
                }
                else {
                    directionText = "";
                }
                
                if (!directionText.isEmpty()) {
                    escapeBtn->setText(QString("点击远离奇异点 (%1)").arg(directionText));
                } else {
                    escapeBtn->setText("点击远离奇异点");
                }
            } else {
                // 读取失败时使用默认文本
                escapeBtn->setText("点击远离奇异点");
            }
        }
    }
}

void RobotWidgets::onJointStepMinusClicked()
{
    if (!m_RobotSystemCtrl || !m_RobotSystemCtrl->m_robotic) {
        qWarning() << "RobotWidgets::onJointStepMinusClicked: robot controller not available";
        return;
    }

    // 当前奇异点类型决定要调的关节
    SingularityType currentType = SingularityType::NONE;
    if (m_RobotSystemCtrl->m_singularityMonitor) {
        currentType = m_RobotSystemCtrl->m_singularityMonitor->getCurrentSingularity();
    }

    int axisId = -1;   // 0~5 对应 J1~J6
    switch (currentType) {
    case SingularityType::WRIST_SINGULARITY:     // 腕关节奇异点：调节 J5
        axisId = 4;
        break;
    case SingularityType::SHOULDER_SINGULARITY:  // 肩关节奇异点：调节 J2
        axisId = 1;
        break;
    case SingularityType::ELBOW_SINGULARITY:     // 肘关节奇异点：调节 J3
        axisId = 2;
        break;
    case SingularityType::COLLISION_SINGULARITY: // 碰撞点：调节 J5
        axisId = 4;
        break;
    default:
        return;
    }

    // 负向 -1°
    int direction = 0;          // 0 负方向, 1 正方向
    double distance = 1.0;      // 1°

    int ret = m_RobotSystemCtrl->m_robotic->MoveRelJ(axisId, direction, distance);
    if (ret != 0) {
        qWarning() << "RobotWidgets::onJointStepMinusClicked: MoveRelJ failed, axis"
                   << axisId << "direction -" << "err =" << ret;
    }
}

void RobotWidgets::onJointStepPlusClicked()
{
    if (!m_RobotSystemCtrl || !m_RobotSystemCtrl->m_robotic) {
        qWarning() << "RobotWidgets::onJointStepPlusClicked: robot controller not available";
        return;
    }

    // 当前奇异点类型决定要调的关节
    SingularityType currentType = SingularityType::NONE;
    if (m_RobotSystemCtrl->m_singularityMonitor) {
        currentType = m_RobotSystemCtrl->m_singularityMonitor->getCurrentSingularity();
    }

    int axisId = -1;   // 0~5 对应 J1~J6
    switch (currentType) {
    case SingularityType::WRIST_SINGULARITY:     // 腕关节奇异点：调节 J5
        axisId = 4;
        break;
    case SingularityType::SHOULDER_SINGULARITY:  // 肩关节奇异点：调节 J2
        axisId = 1;
        break;
    case SingularityType::ELBOW_SINGULARITY:     // 肘关节奇异点：调节 J3
        axisId = 2;
        break;
    case SingularityType::COLLISION_SINGULARITY: // 碰撞点：调节 J5
        axisId = 4;
        break;
    default:
        qWarning() << "RobotWidgets::onJointStepPlusClicked: no active singularity, ignore";
        return;
    }

    // 正向 +1°
    int direction = 1;          // 0 负方向, 1 正方向
    double distance = 1.0;      // 1°

    int ret = m_RobotSystemCtrl->m_robotic->MoveRelJ(axisId, direction, distance);
    if (ret != 0) {
        qWarning() << "RobotWidgets::onJointStepPlusClicked: MoveRelJ failed, axis"
                   << axisId << "direction +" << "err =" << ret;
    }
}

bool RobotWidgets::isFixationScanChecked() const
{
    return m_cbFixationScan ? m_cbFixationScan->isChecked() : false;
}

void RobotWidgets::updateAcquisitionControlsState(bool enabled)
{
    // 更新眼别选择按钮
    ui.radioBtn_rbtIsLeft->setEnabled(enabled);
    ui.radioBtn_rbtIsRight->setEnabled(enabled);
    
    // 更新眼轴选择按钮
    ui.rbAL_Inf->setEnabled(enabled);
    ui.rbAL_N->setEnabled(enabled);
    ui.rbAL_M->setEnabled(enabled);
    ui.rbAL_W->setEnabled(enabled);
    ui.rbAL_Un->setEnabled(enabled);
    
    // 更新固视灯类型按钮
    ui.radioButton_light_1->setEnabled(enabled);
    ui.radioButton_light_2->setEnabled(enabled);
    ui.radioButton_light_3->setEnabled(enabled);
    ui.radioButton_light_4->setEnabled(enabled);
    
    // 更新检测项目按钮
    for (auto* btn : m_examModeButtons) {
        if (btn) {
            btn->setEnabled(enabled);
        }
    }
}

void RobotWidgets::onFastScanToggled(bool checked)
{
	if (checked) {
		// 保存当前的原始值
		const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(m_curExamItemId);
		if (item) {
			m_originalNumAscan = item->num_ascan;
			m_originalNumBscan = item->num_bscan;
		}

		// 强制设置为640
		m_octCfgPara->uiNumAscan = 640;
		m_octCfgPara->uiNumBscan = 640;
		m_octCfgPara->uiNumBscanCfg = m_octCfgPara->uiNumBscan;
		m_octCfgPara->m_cfgIsChange = 1;

		qDebug() << "快扫模式启用: num_ascan = 640, num_bscan = 640";
		emit configUpdated();
	}
	else {
		// 恢复原始值
		const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(m_curExamItemId);
		if (item) {
			m_octCfgPara->uiNumAscan = item->num_ascan;
			m_octCfgPara->uiNumBscan = item->num_bscan;
			m_octCfgPara->uiNumBscanCfg = m_octCfgPara->uiNumBscan;
			m_octCfgPara->m_cfgIsChange = 1;

			qDebug() << "快扫模式禁用: 恢复原始值 num_ascan =" << item->num_ascan
				<< ", num_bscan =" << item->num_bscan;
			emit configUpdated();
		}
	}
}

void RobotWidgets::onMuteAudioToggled(bool checked)
{
	FixationTrackCtrl* fixationCtrl = FixationTrackCtrl::GetInstance();
	if (!fixationCtrl) {
		qWarning() << "FixationTrackCtrl instance not available";
		return;
	}

	if (checked) {
		// 关闭所有提示音 - 停止当前播放的音频
		fixationCtrl->stopAudio();
		fixationCtrl->m_AudioState = false;
		qDebug() << "所有提示音已关闭";
	}
	else {
		// 恢复提示音
		fixationCtrl->m_AudioState = true;
		qDebug() << "提示音已恢复";
	}
}
