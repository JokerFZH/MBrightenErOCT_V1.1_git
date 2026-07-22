#include "MBrightenErOCT.h"
#include "MainTitleBar.h"
#include "GOYI_3DViewer.h"
#include <QStackedWidget>
#include "../QtCommon/XmlCfgRecord.h"
#include "WaitingSpinnerWidget.h"
#include "../ExtSysIntegration/DicomIntegration.h"
#include "../OCTScanResultsShow/OCTScanResultsShow.h"
#include "../DBControl/ExamReportManager.h"
#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/CurContext.h"
#include "../RobotSystem/CppControl/FixationTrackCtrl.h"
#include"LoginWidget.h"
#include "../Common/Pubh/CfgPara.h"
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
#include <QCloseEvent>
#include <QMessageBox>
#include <QTimer>
#include "../RobotSystem/CppControl/robotic.h"
#include "DebugTest.h"

static log4cplus::Logger _logger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("log"));

MBrightenErOCT::MBrightenErOCT(QWidget* parent)
	: BaseWindow(parent)
	, m_robotAdvancedSettingDialog(nullptr)
	, m_migrationWarningDialog(nullptr)
	, m_robotStateWarningDialog(nullptr)
{
	log4cplus::initialize();
	log4cplus::PropertyConfigurator config(LOG4CPLUS_TEXT("log4cplus.properties"));
	config.configure();

	WaitingSpinnerWidget* spinner = new WaitingSpinnerWidget();
	ui.setupUi(this);

	SettingInfo::GetInstance()->LoadData();
	CfgPara::GetInstance()->LoadDBInfo();

	QDomDocument docSys;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
	int st = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "stdCoutRdbuf");
	if (st == 1)
	{
		// 打开目标文件
		static std::ofstream outFile("./log/stdout.txt");
		std::cout.rdbuf(outFile.rdbuf());
		std::cerr.rdbuf(outFile.rdbuf());
	}
	int enfaceAcqSwith= XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "enfaceAcqSwitch");
	CfgPara::GetInstance()->enfaceAcqSwith= enfaceAcqSwith;
	m_isShowRealRate = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "isShowRealRate",0);
	CfgPara::GetInstance()->isSleepOCTAcq = &SettingInfo::GetInstance()->isSleepOCTAcq;

	LOG4CPLUS_INFO(_logger, "Load config file end!");
	m_mainOCTAcquire = new MainOCTAcquire(this);
	stackedWidgetMain = new QStackedWidget(this);
    m_patienManage = new PatientManager(this);
    //m_3DVirwer = new  GOYI_3DViewer(this);
    p_OCtResultShowWidget = new  OCTScanResultsShow(this);
	m_OCTConfigDialog = new OCTConfigDialog(this);
    m_userSettingDialog = new UserSettingDialog(this);
	m_quickSettingDialog = new QuickSettingDialog(this);
    m_refArmCtrlForm = new MotorCtrlForm(this);
    m_robotMoreDetail = new RobotMoreDetail(this);
	m_loginSettingDialog = new LoginSetting(this);
	m_storageConfigDialog = new StorageConfiguration(this);
	m_storageConfigDialog->setAttribute(Qt::WA_DeleteOnClose, false);
	m_switchDialog = new SwitchDialog(this);
	m_switchDialog->setAttribute(Qt::WA_DeleteOnClose, false);
	m_switchDialog->setRobotSystemCtrl(m_mainOCTAcquire->m_robotSysCtrl);
	connect(m_robotMoreDetail, &RobotMoreDetail::SetExposureTime, this, &MBrightenErOCT::ExposureTime);//连接相机曝光时间
	// 初始化迁移监控窗口
	m_migrationMonitorWidget = new MigrationMonitorWidget(this);
	m_migrationMonitorWidget->setAttribute(Qt::WA_DeleteOnClose, false);
	m_userSettingDialog->setAttribute(Qt::WA_DeleteOnClose, false);
    m_robotMoreDetail->CameraReady(m_mainOCTAcquire->m_robotSysCtrl->GetCamera(), m_mainOCTAcquire->m_robotSysCtrl->GetStereoMatch());
    connect(m_mainOCTAcquire->m_robotSysCtrl, &RobotSystemCtrl::dataReady, m_robotMoreDetail, &RobotMoreDetail::onReadData);
	connect(m_robotMoreDetail, &RobotMoreDetail::capturePicSig,m_mainOCTAcquire->m_robotSysCtrl, &RobotSystemCtrl::CameraCapturePic);
	
	connect(m_robotMoreDetail, &RobotMoreDetail::expectedAngleUpdated, 
			m_mainOCTAcquire->getRobotWidgets(), &RobotWidgets::setExpectedFixationAngle);
	
	connect(m_mainOCTAcquire->getRobotWidgets(), &RobotWidgets::configUpdated, m_OCTConfigDialog, &OCTConfigDialog::updateAllPagesToUI); // 点击扫描模式刷新OCT配置界面
	connect(m_mainOCTAcquire, &MainOCTAcquire::configUpdated, m_OCTConfigDialog, &OCTConfigDialog::updateAllPagesToUI); // 点击OCT深度刷新OCT配置界面

	 m_refArmCtrlForm->setRefArmCtrl(m_mainOCTAcquire->m_octSysCtrl->m_comRefArm);
	 m_refArmCtrlForm->setPolarizerACtrl(m_mainOCTAcquire->m_octSysCtrl->m_comPolarizerA);
	 m_refArmCtrlForm->setlensCtr(m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl);
	 
	 // 液体透镜值变化，外部窗口与主界面同步
	 connect(m_mainOCTAcquire, &MainOCTAcquire::lensValueChanged,
	         m_refArmCtrlForm, &MotorCtrlForm::onLensValueUpdated);
    NewTitleBar();
    //showMaximized();
    m_titleBar->SetMax();

    m_titleBar->setTitleIcon(":/logo/resource/logo-pic-2.png");
    m_titleBar->setTitleContent(QStringLiteral("牧光医疗@MyBright"));
    //m_titleBar->setButtonType(MIN_BUTTON);
    m_titleBar->SetTopVisible(false);
    m_titleBar->setTitleWidth(this->width());




    //spinner->setRoundness(70.0);
    //spinner->setMinimumTrailOpacity(15.0);
    //spinner->setTrailFadePercentage(70.0);
    //spinner->setNumberOfLines(12);
    //spinner->setLineLength(100);
    //spinner->setLineWidth(50);
    //spinner->setInnerRadius(100);
    //spinner->setRevolutionsPerSecond(1);
    //spinner->setColor(QColor(81, 4, 71));

    //spinner->start();


    stackedWidgetMain->addWidget(m_patienManage);
    stackedWidgetMain->addWidget(m_mainOCTAcquire);
    stackedWidgetMain->addWidget(p_OCtResultShowWidget);
    //stackedWidgetMain->addWidget(m_3DVirwer);

   ui.verticalLayout->addWidget(stackedWidgetMain);

    stackedWidgetMain->setCurrentIndex(0);
    m_titleBar->raise();
    QMetaObject::connectSlotsByName(this);

    m_timer = new QTimer(this);

    connect(m_timer, &QTimer::timeout, this, &MBrightenErOCT::Timer100MSProcessSlot);

    connect(m_titleBar, &BaseTitleBar::signalButtonUserClicked, this, &MBrightenErOCT::onButtonAdmClicked);
    m_timer->start(100);

	connect(m_patienManage, &PatientManager::requestShowResultWidget,
		this, &MBrightenErOCT::showResultWidget);

	connect(m_patienManage, &PatientManager::examItemDoubleClicked,
		this, &MBrightenErOCT::onPatientTableItemDoubleClicked); //双击跳转
	connect(m_patienManage, &PatientManager::followUpAnalysisRequested,
		this, [this](int recordIndex, const ExamRecord& record) {
			// 直接切换到扫描页面，随访逻辑在 PatientTree 中完成
			stackedWidgetMain->setCurrentWidget(m_mainOCTAcquire);

			// 更新随访UI状态（显示flow_label，禁用同步OCT对焦）
			m_mainOCTAcquire->updateFollowUIState(true);
			m_mainOCTAcquire->setEyeType(record.eye_type);
			// 随访模式：根据记录设置对应的检测项UI状态
			RobotWidgets* widget = m_mainOCTAcquire->getRobotWidgets();
			if (widget) {
				// 静默设置检测项UI与记录的mode_id一致，避免重复触发applyFollowUpFixationAngle
				widget->setCheckedExamItemIdSilently(record.mode_id);
				//随访模式更新检测项目对应ui显示
				m_mainOCTAcquire->updateCustomWidgetsDisplay();
				// 随访模式需要手动应用注视角度
				widget->applyFollowUpFixationAngle();
			}

			// 执行硬件调整
			m_mainOCTAcquire->m_octSysCtrl->DoFollowAdjust();
		});//随访跳转

	connect(m_patienManage, &PatientManager::examIdSelected,
		this, &MBrightenErOCT::onPatientTableItemSelected);

    connect(m_patienManage, &PatientManager::examRecordActivated, p_OCtResultShowWidget, &OCTScanResultsShow::slotGetPatientInfo);
    connect(m_patienManage, &PatientManager::followUpAnalysisRequested, p_OCtResultShowWidget, &OCTScanResultsShow::slotGetRanDomPatientInfo);

    connect(m_mainOCTAcquire, &MainOCTAcquire::updatePatientUi, m_patienManage, &PatientManager::updateTreeUI);
	connect(m_mainOCTAcquire, &MainOCTAcquire::updatePatientUi, p_OCtResultShowWidget, &OCTScanResultsShow::updateExamUI);

	connect(stackedWidgetMain, &QStackedWidget::currentChanged,
		this, &MBrightenErOCT::onStackedIndexChanged);
	connect(m_patienManage, &PatientManager::patientSelectionStateChanged,
		this, &MBrightenErOCT::onPatientSelectionChanged);

	connect(m_loginSettingDialog, &LoginSetting::switchUserRequested,
		this, &MBrightenErOCT::showSwitchUserDialog);
	connect(m_loginSettingDialog, &LoginSetting::logoutRequested,
		this, &MBrightenErOCT::showSwitchUserDialog);

	connect(m_loginSettingDialog, &LoginSetting::userSettingRequested,
		this, &MBrightenErOCT::showUserSettingDialog);

	updateOCTButtonState();
	updateMenuVisibility(); // 初始化菜单项权限显示
    //DicomIntegration dicom;
    //dicom.SaveFile();
    //spinner->stop();
}
void MBrightenErOCT::NewTitleBar()
{
    ButtonPatientManage = new QPushButton;
    ButtonOCT = new QPushButton;
    ButtonAnalysis = new QPushButton;
    //ButtonReport = new QPushButton;

    ButtonPatientManage->setText(QStringLiteral("患者管理"));
    ButtonOCT->setText(QStringLiteral("OCT拍图"));
    ButtonAnalysis->setText(QStringLiteral("病理分析"));
    //ButtonReport->setText(QStringLiteral("报告"));
   // m_pButtonMedical->setText("病历管理");
    //m_pButtonOCT->setText("OCT拍图");
    //m_pButtonAnalysis->setText("病历分析");

    ButtonPatientManage->setFixedSize(QSize(BUTTON_WIDTH*3, BUTTON_HEIGHT));
    ButtonOCT->setFixedSize(QSize(BUTTON_WIDTH*3, BUTTON_HEIGHT));
    ButtonAnalysis->setFixedSize(QSize(BUTTON_WIDTH*3, BUTTON_HEIGHT));
    //ButtonReport->setFixedSize(QSize(BUTTON_WIDTH * 3, BUTTON_HEIGHT));

    ButtonPatientManage->setObjectName("ButtonPatientManage");
    ButtonOCT->setObjectName("ButtonOCT");
    ButtonAnalysis->setObjectName("ButtonAnalysis");
    //ButtonReport->setObjectName("ButtonReport");


   // ButtonPatientManage->setAutoFillBackground(true);
    //m_pButtonMedical->setStyleSheet("QPushButton {"
    //    "color: white;"          // 文本颜色
    //    "}");
     //ButtonPatientManage->setStyleSheet("background-color:#fc5b15;color: #f0f0f0;");
     ButtonPatientManage->setStyleSheet("QPushButton{background-color:#2d99a1;color: #f0f0f0;border-radius:4px;}"
         "QPushButton:hover{background-color:#37b6bd;color: #f0f0f0;border-radius:4px;}"
		 "QPushButton:pressed{background-color:#fc5b15;color: #f0f0f0;border-radius:4px;}"
		 "QPushButton:checked{background-color:#fc5b15;color: #f0f0f0;border-radius:4px;}"
         "QPushButton:disabled{background-color:#7bb5b7;color:#e0e0e0;border:none;}");

    //ButtonOCT->setStyleSheet("background-color:#fc5b15;color: #f0f0f0;");
	 ButtonOCT->setStyleSheet("QPushButton{background-color:#2d99a1;color: #f0f0f0;border-radius:4px;}"
		 "QPushButton:hover{background-color:#37b6bd;color: #f0f0f0;border-radius:4px;}"
		 "QPushButton:pressed{background-color:#fc5b15;color: #f0f0f0;border-radius:4px;}"
		 "QPushButton:checked{background-color:#fc5b15;color: #f0f0f0;border-radius:4px;}"
		 "QPushButton:disabled{background-color:#7bb5b7;color: #e0e0e0;border-radius:4px;}");
    //+ButtonAnalysis->setAutoFillBackground(true);
    ButtonAnalysis->setStyleSheet("QPushButton{background-color:#2d99a1;color: #f0f0f0;border-radius:4px;}"
		"QPushButton:hover{background-color:#37b6bd;color: #f0f0f0;border-radius:4px;}"
		"QPushButton:pressed{background-color:#fc5b15;color: #f0f0f0;border-radius:4px;}"
		"QPushButton:checked{background-color:#fc5b15;color: #f0f0f0;border-radius:4px;}"
        "QPushButton:disabled{background-color:#7bb5b7;color:#e0e0e0;border:none;}");

	ButtonPatientManage->setCheckable(true);	//病历管理按钮;
	ButtonOCT->setCheckable(true);				//采图按钮;
	ButtonAnalysis->setCheckable(true);			//分析按钮;

    lbOCTFrameRate =  new QLabel(this);
    lbRobotFrameRate = new QLabel(this);
	lbCameraFrameRate = new QLabel(this);

   // m_titleBar->layoutAppend->addStretch();
    m_titleBar->layoutAppend->addWidget(ButtonPatientManage);
    m_titleBar->layoutAppend->addWidget(ButtonOCT);
    m_titleBar->layoutAppend->addWidget(ButtonAnalysis);
    m_titleBar->layoutAppend->addStretch();
    //m_titleBar->layoutAppend->addWidget(ButtonReport);
    m_titleBar->layoutAppend->addWidget(lbOCTFrameRate);
	// 在 OCT 帧率右侧添加机器人状态与文字
	m_titleBar->layoutAppend->addSpacing(8);
	m_lbRobotStateIcon = new QLabel(this);
	m_lbRobotStateIcon->setFixedSize(QSize(24, 24));
	m_lbRobotStateIcon->setScaledContents(true);
	m_lbRobotStateIcon->setAlignment(Qt::AlignCenter);
	QPixmap px("../resources/robot.jpg");
	m_lbRobotStateIcon->setPixmap(px.scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	m_lbRobotStateText = new QLabel(this);
	m_lbRobotStateText->setStyleSheet(
		"QLabel {"
		"color: #f0f0f0;"
		"font-size: 18px;"
		"font-weight: bold;"
		"}"
	);
	m_titleBar->layoutAppend->addWidget(m_lbRobotStateIcon);
	m_titleBar->layoutAppend->addWidget(m_lbRobotStateText);
	// 在 OCT 帧率机器人状态右侧添加相机帧率显示
	m_titleBar->layoutAppend->addSpacing(20);
	m_titleBar->layoutAppend->addWidget(lbCameraFrameRate);
	m_titleBar->layoutAppend->addWidget(lbRobotFrameRate);

	lbOCTFrameRate->setStyleSheet(
		"QLabel {"
		"color: #f0f0f0;"      // 文本颜色
		"font-size: 12pt;"     // 字体大小
		"font-weight: bold;"   // 可选：设置为粗体
		"}"
	);
	
	lbCameraFrameRate->setStyleSheet(
		"QLabel {"
		"color: #f0f0f0;"      // 文本颜色
		"font-size: 12pt;"     // 字体大小
		"font-weight: bold;"   // 可选：设置为粗体
		"}"
	);

    // 创建菜单
    menuMore = new QMenu(this);
    connect(m_titleBar, SIGNAL(signalButtonMoreClicked()), this, SLOT(onButtonMoreClicked()));

    // 添加菜单项
   // 将您当前的menuMore样式表替换为以下增强版本  
	menuMore->setStyleSheet(
		"QMenu {"
		"    background-color: #141414;"
		"    color: #f0f0f0;"
		"}"
		"QMenu::item {"
		"    padding: 5px 30px 5px 30px;"
		"}"
		"QMenu::item:selected {"
		"    background-color: #343434;"
		"}"
	);
	m_actionOCTConfig = menuMore->addAction("OCT配置");           // OCT配置
	m_actionOCTQuickSetting = menuMore->addAction("OCT快设");     // OCT快设  
	m_actionMotorControl = menuMore->addAction("电机控制");       // 电机控制
	m_actionRobotConfig = menuMore->addAction(QStringLiteral("机器人配置"));  // 机器人配置
	m_actionRobotAdvanced = menuMore->addAction("机器人高级设置"); // 机器人高级设置
	m_actionStorageConfig = menuMore->addAction("数据备份设置");   // 数据备份设置
	m_actionSwitchControl = menuMore->addAction("电磁锁控制");    // 电磁锁控制
	m_actionMigrationMonitor = menuMore->addAction("数据迁移监控");  // 数据迁移监控
	m_actionDebugTest = menuMore->addAction("专家应用中心"); ; // 调试测试
	//用户点击  调试  执行一个动作，就会触发一个信号
	connect(m_actionOCTConfig, &QAction::triggered, this, &MBrightenErOCT::onMenuOCTConfigTriggered);
	connect(m_actionOCTQuickSetting, &QAction::triggered, this, &MBrightenErOCT::onMenuOCTQuickSettingTriggered);
	connect(m_actionMotorControl, &QAction::triggered, this, &MBrightenErOCT::onMenuRefArmCtrlFormTriggered);
	connect(m_actionRobotConfig, &QAction::triggered, this, &MBrightenErOCT::onMenuRobotMoreDetailClicked);
	connect(m_actionRobotAdvanced, &QAction::triggered, this, &MBrightenErOCT::onMenuRobotAdvancedSettingTriggered);
	connect(m_actionStorageConfig, &QAction::triggered, this, &MBrightenErOCT::onMenuStorageConfigTriggered);
	connect(m_actionSwitchControl, &QAction::triggered, this, &MBrightenErOCT::onMenuSwitchDialogTriggered);
	connect(m_actionMigrationMonitor, &QAction::triggered, this, &MBrightenErOCT::onMenuMigrationMonitorTriggered);
	connect(m_actionDebugTest, &QAction::triggered, this, &MBrightenErOCT::onMenumDebugTestTriggered);

	connect(m_quickSettingDialog, &QuickSettingDialog::grayValueChanged, m_mainOCTAcquire->m_octSysCtrl, &OCTSystemCtrl::onGrayValueChanged);
	connect(m_quickSettingDialog, &QuickSettingDialog::dispersion, m_mainOCTAcquire->m_octSysCtrl, &OCTSystemCtrl::DispersionFunc);
	connect(m_quickSettingDialog, &QuickSettingDialog::CaptureBackgroundSig, m_mainOCTAcquire->m_octSysCtrl, &OCTSystemCtrl::RefreshBcgrBtnFunc);
	
	connect(m_mainOCTAcquire->m_octSysCtrl, &OCTSystemCtrl::updateCalcPic, p_OCtResultShowWidget, &OCTScanResultsShow::updateCalcPicUI);

	// 依据OCT采集状态禁用/启用 顶部“患者管理”“病理分析”按钮
	if (m_mainOCTAcquire && m_mainOCTAcquire->m_octSysCtrl) {
		bool acquiring = (m_mainOCTAcquire->m_octSysCtrl->m_acqState != OCTSystemCtrl::ACQ_STATE_IDLE);
		if (ButtonPatientManage) ButtonPatientManage->setEnabled(!acquiring);
		if (ButtonAnalysis) ButtonAnalysis->setEnabled(!acquiring);
		// 采集开始：禁用；采集完成：启用
		connect(m_mainOCTAcquire->m_octSysCtrl, &OCTSystemCtrl::NotDrag, this, [this]() {
			if (ButtonPatientManage) ButtonPatientManage->setEnabled(false);
			if (ButtonAnalysis) ButtonAnalysis->setEnabled(false);
		});
		connect(m_mainOCTAcquire->m_octSysCtrl, &OCTSystemCtrl::CanDrag, this, [this]() {
			if (ButtonPatientManage) ButtonPatientManage->setEnabled(true);
			if (ButtonAnalysis) ButtonAnalysis->setEnabled(true);
		});
	}

	// 初始化机器人状态为 就绪
	setRobotState(RS_Ready);
	ButtonPatientManage->setChecked(true);
}
MBrightenErOCT::~MBrightenErOCT()
{
	m_mainOCTAcquire->m_octSysCtrl->StopPreview();
	CfgPara::GetInstance()->m_app_exit = true;	
	QSharedMemory sharedMemory("MyBright-oct");
	sharedMemory.detach(); //	
	auto FixationTrackCtrlPtr = FixationTrackCtrl::GetInstance();
	if (nullptr != FixationTrackCtrlPtr) {
		delete FixationTrackCtrlPtr;
	}
}

void MBrightenErOCT::onPatientSelectionChanged(bool hasSelection)
{
	updateOCTButtonState();
}

void MBrightenErOCT::updateOCTButtonState()
{
	bool hasSelection = m_patienManage->hasPatientSelection();

	// 禁用/启用OCT按钮
	if (ButtonOCT) {
		ButtonOCT->setEnabled(hasSelection);
	}
}

void MBrightenErOCT::updateMenuVisibility()
{
	const User* cur = CurContext::GetInstance()->curUser();
	int userLevel = 3; // 默认为普通用户
	
	if (cur) {
		userLevel = cur->level;
	}
	
	// 根据用户权限设置菜单项可见性
	if (userLevel == 1) {
		// 超级管理员：显示所有功能
		m_actionOCTConfig->setVisible(true);
		m_actionOCTQuickSetting->setVisible(true);
		m_actionMotorControl->setVisible(true);
		m_actionRobotConfig->setVisible(true);
		m_actionRobotAdvanced->setVisible(true);
		m_actionStorageConfig->setVisible(true);
		m_actionSwitchControl->setVisible(true);
		m_actionMigrationMonitor->setVisible(true);
	}
	else if (userLevel == 2) {
		// 管理员：显示部分功能
		m_actionOCTConfig->setVisible(true);
		m_actionOCTQuickSetting->setVisible(true);
		m_actionMotorControl->setVisible(true);
		m_actionRobotConfig->setVisible(false);
		m_actionRobotAdvanced->setVisible(false);
		m_actionStorageConfig->setVisible(true);
		m_actionSwitchControl->setVisible(true);
		m_actionMigrationMonitor->setVisible(true);
	}
	else {
		// 普通用户：只显示数据备份设置
		m_actionOCTConfig->setVisible(false);
		m_actionOCTQuickSetting->setVisible(false);
		m_actionMotorControl->setVisible(false);
		m_actionRobotConfig->setVisible(false);
		m_actionRobotAdvanced->setVisible(false);
		m_actionStorageConfig->setVisible(true);
		m_actionSwitchControl->setVisible(false);
		m_actionMigrationMonitor->setVisible(false);
	}
}

void MBrightenErOCT::onMenuRobotMoreDetailClicked()
{
	m_robotMoreDetail->setWindowTitle("机器人配置");
	m_robotMoreDetail->initializeUI();
	m_robotMoreDetail->show();
}

void MBrightenErOCT::showSwitchUserDialog()
{
	// 隐藏登录设置对话框
	if (m_loginSettingDialog && m_loginSettingDialog->isVisible())
	{
		m_loginSettingDialog->hide();
	}

	LoginWidget* dlg = new LoginWidget(LoginWidget::Switch, this);
	dlg->setAttribute(Qt::WA_DeleteOnClose);
	connect(dlg, &LoginWidget::loginSuccess, this, [this]() {
		this->updateButtonVisibility(); // 更新用户名显示
		this->updateMenuVisibility(); // 更新菜单项权限显示
		m_mainOCTAcquire->updateSampleIndexReadOnly(); // 检测序号设置权限
		});
	dlg->show();
}

void MBrightenErOCT::moveDialogByRatio(QDialog* dialog, double xRatio, double yRatio)
{
	if (!dialog) return;

	QRect parentRect = this->geometry();
	QRect dlgRect = dialog->frameGeometry();

	int parent_x = parentRect.x();
	int parent_y = parentRect.y();

	int pw = parentRect.width();
	int ph = parentRect.height();

	int cx = parent_x + static_cast<int>(pw * xRatio);
	int cy = parent_y + static_cast<int>(ph * yRatio);

	int dlg_x = cx - dlgRect.width() / 2;
	int dlg_y = cy - dlgRect.height() / 2;

	// 如果是 BaseDialog，使用动态位置设置
	BaseDialog* baseDialog = qobject_cast<BaseDialog*>(dialog);
	if (baseDialog) {
		baseDialog->setDialogPosition(QPoint(dlg_x, dlg_y));
	}
	else {
		dialog->move(dlg_x, dlg_y);
	}
}

void MBrightenErOCT::onButtonAdmClicked()
{
	if (!m_loginSettingDialog)
	{
		m_loginSettingDialog = new LoginSetting(this);
		m_loginSettingDialog->setAttribute(Qt::WA_DeleteOnClose, false);

		connect(m_loginSettingDialog, &LoginSetting::userSettingRequested,
			this, &MBrightenErOCT::showUserSettingDialog);
	}

	if (!m_loginSettingDialog->isVisible())
	{
		m_loginSettingDialog->updateUserAvatar();
		m_loginSettingDialog->updateCurrentUserLabel();
		moveDialogByRatio(m_loginSettingDialog, 0.76, 0.22);
		m_loginSettingDialog->show();
	}

	m_loginSettingDialog->raise();
	m_loginSettingDialog->activateWindow();
}

void MBrightenErOCT::showUserSettingDialog()
{
	const User* cur = CurContext::GetInstance()->curUser();
	if (cur) {
		if (cur->level == 3)
			m_userSettingDialog->setDialogSize(QSize(430, 650));
		else
			m_userSettingDialog->setDialogSize(QSize(700, 650));
	}
	if (!m_userSettingDialog->isVisible())
	{
		moveDialogByRatio(m_userSettingDialog, 0.5, 0.5);
		m_userSettingDialog->show();
	}

	// 非模态显示  
	m_userSettingDialog->updateCurrentUserLabel();
	m_userSettingDialog->updateControlVisibility();
	m_userSettingDialog->loadUserTableFromDB();
	m_userSettingDialog->raise();
	m_userSettingDialog->activateWindow();

	// 隐藏登录设置对话框
	if (m_loginSettingDialog && m_loginSettingDialog->isVisible())
	{
		m_loginSettingDialog->hide();
	}
}

void MBrightenErOCT::onMenuOCTConfigTriggered()
{
    m_OCTConfigDialog->setWindowTitle("OCT配置");
    m_OCTConfigDialog->initializeUI();
    m_OCTConfigDialog->show();
}

void MBrightenErOCT::onMenuOCTQuickSettingTriggered()
{
	m_quickSettingDialog->setWindowTitle("OCT快设");
    m_quickSettingDialog->initializeUI();
	bool curMode = m_mainOCTAcquire->getMode();
	QString mode;
	if (curMode) {
		mode = tr("OCTA");
	}
	else {
		mode = tr("OCT");
	}
	m_quickSettingDialog->setTitle(mode +tr(" 高/低值设置"));
	m_quickSettingDialog->setCurrentMode(curMode, m_mainOCTAcquire->getCurrentScanDepth());
	m_quickSettingDialog->loadOCTProcessParams();
	m_quickSettingDialog->show();
}
void MBrightenErOCT::onMenuRefArmCtrlFormTriggered()
{
	m_refArmCtrlForm->setWindowTitle("电机控制");
	m_refArmCtrlForm->show();
}

void MBrightenErOCT::onMenuRobotAdvancedSettingTriggered()
{
	if (!m_robotAdvancedSettingDialog) {
		m_robotAdvancedSettingDialog = new RobotAdvancedSettingDialog(this);
		m_robotAdvancedSettingDialog->setAttribute(Qt::WA_DeleteOnClose, false);
	}

	if (!m_robotAdvancedSettingDialog->isVisible()) {
		moveDialogByRatio(m_robotAdvancedSettingDialog, 0.5, 0.5);
		m_robotAdvancedSettingDialog->show();
	}

	m_robotAdvancedSettingDialog->raise();
	m_robotAdvancedSettingDialog->activateWindow();
}

void MBrightenErOCT::onMenuStorageConfigTriggered()
{
	if (!m_storageConfigDialog) {
		m_storageConfigDialog = new StorageConfiguration(this);
		m_storageConfigDialog->setAttribute(Qt::WA_DeleteOnClose, false);
	}

	if (!m_storageConfigDialog->isVisible()) {
		moveDialogByRatio(m_storageConfigDialog, 0.5, 0.5);
		m_storageConfigDialog->show();
	}

	m_storageConfigDialog->raise();
	m_storageConfigDialog->activateWindow();
}

void MBrightenErOCT::Timer100MSProcessSlot()
{

	m_timerCnt++;
	//if (m_timerCnt % 10 == 0)
	//{
	//	static QTime pre = QTime::currentTime();
	//	QTime cur = QTime::currentTime();
	//	int elapsedTime = pre.msecsTo(cur);
	//	if (elapsedTime != 0)
	//	{
	//		pre = cur;
	//		float rate = m_mainOCTAcquire->m_octSysCtrl->m_iViewDataFrameCnt / (float)(elapsedTime / 1000.0);
	//		lbOCTFrameRate->setText(QString::number(rate, 'f', 1));
	//		m_mainOCTAcquire->m_octSysCtrl->m_iViewDataFrameCnt = 0;
	//	}

	//}
	// 500ms
	if (m_timerCnt % 5 == 0)
	{
		// 根据 OCT 采集状态动态更新顶部按钮可用状态
		if (m_mainOCTAcquire && m_mainOCTAcquire->m_octSysCtrl)
		{
			static unsigned int lastAcqState = 0xFFFFFFFF; // 初始化为不可能值，确保首次刷新
			unsigned int cur = m_mainOCTAcquire->m_octSysCtrl->m_acqState;
			if (cur != lastAcqState)
			{
				bool acquiring = (cur != OCTSystemCtrl::ACQ_STATE_IDLE);
				if (ButtonPatientManage)
				{
					ButtonPatientManage->setEnabled(!acquiring);					
				}
				if (!acquiring)
				{
					m_mainOCTAcquire->getRobotWidgets()->onAcquireEnable();
				}
				bool analysis = (cur == OCTSystemCtrl::ACQ_STATE_IDLE || cur == OCTSystemCtrl::ACQ_STATE_CALC);
				if (ButtonAnalysis) ButtonAnalysis->setEnabled(analysis);
				lastAcqState = cur;
			}
		}
	}
	// 机器人帧率计算和显示  
	if (m_timerCnt % 2 == 0)  // 每500ms更新一次  
	{
		static QTime preRobot = QTime::currentTime();
		static unsigned long long frameCntPre = 0;

		//QTime curRobot = QTime::currentTime();
		//int elapsedTime = preRobot.msecsTo(curRobot);

		//if (elapsedTime != 0)
		//{
		//	unsigned long long intervalFrame = m_mainOCTAcquire->m_robotSysCtrl->m_iFrameNum - frameCntPre;
		//	float rate = intervalFrame / (float)(elapsedTime / 1000.0);

		//	// 更新标题栏的机器人帧率显示  
		//	m_titleBar->setRobotFrameRate(rate);

		//	preRobot = curRobot;
		//	frameCntPre = m_mainOCTAcquire->m_robotSysCtrl->m_iFrameNum;
		//}
		
		// 相机帧率计算和显示（每500ms更新一次，与机器人帧率同步）
		static QTime preCamera = QTime::currentTime();
		static unsigned long long frameCntPreCamera[3] = {0, 0, 0};
		
		QTime curCamera = QTime::currentTime();
		int elapsedTimeCamera = preCamera.msecsTo(curCamera);
		
		if (elapsedTimeCamera != 0 && m_mainOCTAcquire && m_mainOCTAcquire->m_robotSysCtrl)
		{
			static unsigned long long  frameOCTPre = 0;
			unsigned long long intervalFrameOCT = m_mainOCTAcquire->m_octSysCtrl->m_iViewDataFrameCnt - frameOCTPre;
			frameOCTPre = m_mainOCTAcquire->m_octSysCtrl->m_iViewDataFrameCnt;
			static float rateOCT = 0;
			if (m_isShowRealRate)
			{
				rateOCT = intervalFrameOCT / (float)(elapsedTimeCamera / 1000.0);
			}
			else
			{
				rateOCT = intervalFrameOCT > 0.001 ? (((int)rateOCT) % 9 + 1) : 0;
			}
			DahengCamera* camera = m_mainOCTAcquire->m_robotSysCtrl->GetCamera();
			if (camera)
			{
				// 获取当前帧数（左、右、中央相机：index 0=左, 1=右, 2=中）
				unsigned long long frameCnt[3];
				for (int i = 0; i < 3; i++) {
					frameCnt[i] = camera->m_frameCount[i].load();
				}


				// 计算每个相机的帧率
				unsigned long long intervalFrameL = frameCnt[0] - frameCntPreCamera[0];
				unsigned long long intervalFrameR = frameCnt[1] - frameCntPreCamera[1];
				unsigned long long intervalFrameM = frameCnt[2] - frameCntPreCamera[2];

				static float rateL=0, rateR=0, rateM=0;
				if (m_isShowRealRate)
				{
					rateL = intervalFrameL / (float)(elapsedTimeCamera / 1000.0);
					rateR = intervalFrameR / (float)(elapsedTimeCamera / 1000.0);
					rateM = intervalFrameM / (float)(elapsedTimeCamera / 1000.0);
					// 显示格式：L 左相机帧率 | M 中间相机帧率 | R 右相机帧率
					QString frameRateText = QString("O %1 | L %2 | M %3 | R %4")
						.arg(rateOCT,0,'f',1)
						.arg(rateL, 0, 'f', 1)
						.arg(rateM, 0, 'f', 1)
						.arg(rateR, 0, 'f', 1);
					lbCameraFrameRate->setText(frameRateText);
				}
				else
				{
					rateL = (intervalFrameL) > 0.001 ? (((int)rateL) % 9 + 1) : 0;
					rateR = (intervalFrameR ) > 0.001 ? (((int)rateR) % 9 + 1) : 0;
					rateM = (intervalFrameM ) > 0.001 ? (((int)rateM) % 9 + 1) : 0;
					// 显示格式：L 左相机帧率 | M 中间相机帧率 | R 右相机帧率
					QString frameRateText = QString("O %1 | L %2 | M %3 | R %4")
						.arg(rateOCT, 0, 'f', 0)
						.arg(rateL, 0, 'f', 0)
						.arg(rateM, 0, 'f', 0)
						.arg(rateR, 0, 'f', 0);
					lbCameraFrameRate->setText(frameRateText);
				}

				preCamera = curCamera;
				for (int i = 0; i < 3; i++) {
					frameCntPreCamera[i] = frameCnt[i];
				}
			}
		}
	}
	// 机器人状态读取并更新（拉取式，每500ms）
	int robotStateReadEnabled = CfgPara::GetInstance()->robotStateRead;
	if (m_timerCnt % 5 == 0 && robotStateReadEnabled == 1)
	{
		if (m_mainOCTAcquire && m_mainOCTAcquire->m_robotSysCtrl && m_mainOCTAcquire->m_robotSysCtrl->m_robotic)
		{
			::robotState st = ::RS_Ready;  
			int ret = m_mainOCTAcquire->m_robotSysCtrl->m_robotic->ReadRobotState(st);
			if (ret == 0)
			{
				// 两个枚举值相同，可以直接隐式转换
				setRobotState(static_cast<robotState>(st));
			}
			else
			{
				// 读取失败，显示错误状态
				setRobotState(RS_Error);
			}
		}
	}
}

void MBrightenErOCT::setRobotStateUI(const QString& text)
{
	if (m_lbRobotStateText) {
		m_lbRobotStateText->setText(text);
	}
}

void MBrightenErOCT::setRobotState(robotState state)
{
	switch (state)
	{
	case RS_Ready:
		setRobotStateUI(QStringLiteral("就绪"));
		break;
	case RS_Move:
		setRobotStateUI(QStringLiteral("运动"));
		break;
	case RS_Disabled:
		setRobotStateUI(QStringLiteral("去使能"));
		break;
	case RS_PowerOff:
		setRobotStateUI(QStringLiteral("断电"));
		break;
	case RS_ControllerDisconnected:
		setRobotStateUI(QStringLiteral("控制器断开"));
		break;
	case RS_EmergencyStop:
		setRobotStateUI(QStringLiteral("急停"));
		break;
	case RS_CollisionStop:
		setRobotStateUI(QStringLiteral("碰撞停车"));
		break;
	case RS_Error:
		setRobotStateUI(QStringLiteral("错误"));
		break;
	default:
		setRobotStateUI(QStringLiteral("错误"));
		break;
	}

	// 检查是否需要弹出警告窗口
	if (state == RS_EmergencyStop || state == RS_Disabled || state == RS_PowerOff ||
		state == RS_ControllerDisconnected || state == RS_CollisionStop || state == RS_Error) { 
		// 如果弹窗已经显示，就不再弹出（避免重复弹出）
		if (m_robotStateWarningDialog && m_robotStateWarningDialog->isVisible()) {
			// 弹窗已显示，只更新状态信息
			QString message = "";
			RobotStateWarningDialog::robotState dialogState = static_cast<RobotStateWarningDialog::robotState>(state);
			m_robotStateWarningDialog->setRobotStateInfo(dialogState, message);
		}
		else {
			// 弹窗未显示，创建并显示
			if (!m_robotStateWarningDialog) {
				m_robotStateWarningDialog = new RobotStateWarningDialog(this);
				m_robotStateWarningDialog->setAttribute(Qt::WA_DeleteOnClose, false);
			}

			// 设置状态信息并显示窗口
			QString message = "";
			RobotStateWarningDialog::robotState dialogState = static_cast<RobotStateWarningDialog::robotState>(state);
			m_robotStateWarningDialog->setRobotStateInfo(dialogState, message);

			// 先断开旧连接，避免重复绑定造成多次触发
			disconnect(m_robotStateWarningDialog, &RobotStateWarningDialog::robotEscapeButtonPressed, nullptr, nullptr);
			disconnect(m_robotStateWarningDialog, &RobotStateWarningDialog::robotEscapeButtonReleased, nullptr, nullptr);

			Robotic* robotic = nullptr;
			if (m_mainOCTAcquire && m_mainOCTAcquire->m_robotSysCtrl) {
				robotic = m_mainOCTAcquire->m_robotSysCtrl->m_robotic;
			}

			// 统一使用 XToStandby 接口处理所有状态
			connect(m_robotStateWarningDialog, &RobotStateWarningDialog::robotEscapeButtonPressed,
				this, [this, robotic]() {
					// 统一调用 XToStandby 接口
					int ret = robotic ? robotic->XToStandby() : -1;
					std::this_thread::sleep_for(std::chrono::milliseconds(500));
					robotic->XToStandby();
					QString tip;
					if (!robotic) {
						tip = QStringLiteral("机器人对象未初始化，无法执行操作。");
					}
					else if (ret == 0) {
						tip = QStringLiteral("正在恢复机器人就绪状态，请稍候...");
					}
					else {
						tip = QStringLiteral("指令发送失败，请检查连接。");
					}
					if (m_robotStateWarningDialog) {
						m_robotStateWarningDialog->updateStatusLabel(tip);
					}
				});
			connect(m_robotStateWarningDialog, &RobotStateWarningDialog::robotEscapeButtonReleased,
				this, [this]() {
					if (m_robotStateWarningDialog) {
						m_robotStateWarningDialog->updateStatusLabel(QStringLiteral("指令已下发，正在检测状态..."));
					}
				});

			moveDialogByRatio(m_robotStateWarningDialog, 0.5, 0.5);
			m_robotStateWarningDialog->setModal(true);
			m_robotStateWarningDialog->show();
			m_robotStateWarningDialog->raise();
			m_robotStateWarningDialog->activateWindow();
		}
	}
	else if (state == RS_Ready) {
		if (m_robotStateWarningDialog && m_robotStateWarningDialog->isVisible()) {
			m_robotStateWarningDialog->setRobotStateInfo(RobotStateWarningDialog::RS_Ready);
			m_robotStateWarningDialog->updateStatusLabel(QStringLiteral("机器人已恢复，窗口即将关闭…"));

			QTimer::singleShot(1500, this, [this]() {
				if (m_robotStateWarningDialog) {
					m_mainOCTAcquire->m_robotSysCtrl->m_robotic->SetOverride(1.0); // 设置机器人速度为100%
					m_robotStateWarningDialog->close();
				}
				});
		}
	}
}

void MBrightenErOCT::showResultWidget()
{
	stackedWidgetMain->setCurrentWidget(p_OCtResultShowWidget);
}

void MBrightenErOCT::onPatientTableItemDoubleClicked(int nmm)
{
	onPatientTableItemSelected(nmm);
	stackedWidgetMain->setCurrentWidget(m_mainOCTAcquire);
}

void MBrightenErOCT::onPatientTableItemSelected(int num)
{
	auto* widget = m_mainOCTAcquire->getRobotWidgets();
	if (!widget) return;

	const ExamReport& report = CurContext::GetInstance()->curExamReport();

	// 按钮跳转也应设置为非随访模式
	CfgPara::GetInstance()->setFollow(false);
	// 更新随访UI状态（隐藏flow_label，启用同步OCT对焦）
	m_mainOCTAcquire->updateFollowUIState(false);
	CfgPara::GetInstance()->m_curPatientName = report.patient_name.toStdString();

	auto records = ExamRecordManager::GetInstance()->getRecordsByExamId(report.exam_id);
	int maxRecordIndex = ExamRecordManager::GetInstance()->getMaxRecordIndexByExamId(report.exam_id);
	QString sampleIndex = QString("%1")
		.arg(maxRecordIndex + 1, 3, 10, QLatin1Char('0'));
	int age = calcAge(report.birth);

	widget->setPatientInfo(
		report.exam_id,
		report.patient_id,
		report.patient_name,
		sampleIndex,
		report.gender,
		age
	);
}

// 如果不是通过随访跳转，而是普通切换，则仍是正常初始化
void MBrightenErOCT::onStackedIndexChanged(int index)
{
	int indexOfMainOCTAcquire = 1;
	RobotWidgets* widget = m_mainOCTAcquire->getRobotWidgets();

	// 离开扫描页面时保存设置并关闭相机预览
	if (m_lastIndex == indexOfMainOCTAcquire && index != indexOfMainOCTAcquire) {
		m_mainOCTAcquire->saveSettings();
		if (widget)
			widget->setCameraPreviewChecked(false);
	}

	// 进入扫描页面时加载设置
	if (index == indexOfMainOCTAcquire) {
		m_mainOCTAcquire->loadSettings();

		if (widget) {
			bool isLeftEye = widget->isLeftEyeChecked();
			m_mainOCTAcquire->changePicture(isLeftEye);
		}
	}
	m_lastIndex = index;

	// 按钮状态切换
	switch (index)
	{
	case 0:
	{
		// 状态设置	    
		ButtonPatientManage->setChecked(true);		//病历管理按钮;
		ButtonOCT->setChecked(false);				//采图按钮;
		ButtonAnalysis->setChecked(false);;			//分析按钮;
		break;
	}
	case 1:
	{
		// 状态设置	    
		ButtonPatientManage->setChecked(false);		//病历管理按钮;
		ButtonOCT->setChecked(true);				//采图按钮;
		ButtonAnalysis->setChecked(false);;			//分析按钮;
		break;
	}
	case 2:
	{
		// 状态设置	    
		ButtonPatientManage->setChecked(false);		//病历管理按钮;
		ButtonOCT->setChecked(false);				//采图按钮;
		ButtonAnalysis->setChecked(true);;			//分析按钮;
		break;
	}
	default:
		break;
	}
}
int MBrightenErOCT::calcAge(const QDate& birth, const QDate& now)
{
	if (!birth.isValid()) return 0;
	int age = now.year() - birth.year();
	if (now.month() < birth.month() ||
		(now.month() == birth.month() && now.day() < birth.day())) {
		age--;
	}
	return age;
}

void MBrightenErOCT::keyPressEvent(QKeyEvent* event)
{
	// 忽略自动重复的按键事件
	if (event->isAutoRepeat() == true)
	{
		QWidget::keyReleaseEvent(event);
		return;
	}

	// A - Rx轴正向移动
	if (event->key() == Qt::Key_A) {
		m_mainOCTAcquire->m_robotSysCtrl->StartMoveRx(1, true);
	}
	// D - Rx轴负向移动
	else if (event->key() == Qt::Key_D) {
		m_mainOCTAcquire->m_robotSysCtrl->StartMoveRx(-1, true);
	}
	// W - Yx轴正向移动	
	else if (event->key() == Qt::Key_W) {
		m_mainOCTAcquire->m_robotSysCtrl->StartMoveYx(1, true);
	}
	// S - Yx轴负向移动
	else if (event->key() == Qt::Key_S) {
		m_mainOCTAcquire->m_robotSysCtrl->StartMoveYx(-1, true);
	}
	// Z - 参考臂负向移动
	else if (event->key() == Qt::Key_Z) {
		std::thread([this]() {
			this->m_mainOCTAcquire->m_comRefArm->StartContinueMove(-1);
			}).detach();
	}
	// X - 参考臂正向移动
	else if (event->key() == Qt::Key_X) {
		std::thread([this]() {
			this->m_mainOCTAcquire->m_comRefArm->StartContinueMove(1);
			}).detach();
	}
	// C - 液体透镜减小
	else if (event->key() == Qt::Key_C) {
		if (m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl) {
			m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl->StartContinueAdjust(-1);
		}
	}
	// V - 液体透镜增加
	else if (event->key() == Qt::Key_V) {
		if (m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl) {
			m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl->StartContinueAdjust(1);
		}
	}

	QWidget::keyPressEvent(event);
}

void MBrightenErOCT::keyReleaseEvent(QKeyEvent* event)
{
	// 按键触发的keyPressEvent事件,isAutoRepeat返回false;自动触发的keyPressEvent事件,isAutoRepeat返回true
	// 松键触发的keyReleaseEvent事件,isAutoRepeat返回true;自动触发的keyReleaseEvent事件,isAutoRepeat返回false
	// 忽略自动重复的按键事件
	if (event->isAutoRepeat() == true)
	{
		QWidget::keyReleaseEvent(event);
		return;
	}

	// A键或D键释放 - 停止Rx轴移动
	if (event->key() == Qt::Key_A || event->key() == Qt::Key_D) {
		m_mainOCTAcquire->m_robotSysCtrl->StartMoveRx(1, false);
	}
	// W键或S键释放 - 停止Yx轴移动
	else if (event->key() == Qt::Key_W || event->key() == Qt::Key_S) {
		m_mainOCTAcquire->m_robotSysCtrl->StartMoveYx(1, false);
	}
	// Z键或X键释放 - 停止参考端口移动
	else if (event->key() == Qt::Key_Z || event->key() == Qt::Key_X)
	{
		m_mainOCTAcquire->m_comRefArm->Stop();
	}
	// C键或V键释放 - 停止液体透镜调节
	else if (event->key() == Qt::Key_C || event->key() == Qt::Key_V) {
		if (m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl) {
			m_mainOCTAcquire->m_octSysCtrl->m_lensCtrl->StopContinueAdjust();
		}
	}

	QWidget::keyReleaseEvent(event);
}

void MBrightenErOCT::onMenuSwitchDialogTriggered()
{
	if (!m_switchDialog->isVisible())
	{
		m_switchDialog->setWindowTitle("电磁锁控制");
		moveDialogByRatio(m_switchDialog, 0.5, 0.5);
		m_switchDialog->show();
	}
	
	m_switchDialog->raise();
	m_switchDialog->activateWindow();
}

void MBrightenErOCT::onMenuMigrationMonitorTriggered()
{
	if (!m_migrationMonitorWidget->isVisible())
	{
		m_migrationMonitorWidget->setWindowTitle("数据迁移监控");
		moveDialogByRatio(m_migrationMonitorWidget, 0.5, 0.5);
		m_migrationMonitorWidget->show();
	}
	
	m_migrationMonitorWidget->raise();
	m_migrationMonitorWidget->activateWindow();
}
void MBrightenErOCT::onMenumDebugTestTriggered()
{
	DebugTest* dbg = new DebugTest();
	dbg->setOCTCtrl(m_mainOCTAcquire->m_octSysCtrl->m_Controller);
	dbg->show();
}

void MBrightenErOCT::closeEvent(QCloseEvent* event)
{
	// 检查OCT预览是否正在运行
	bool octPreviewRunning = m_mainOCTAcquire->m_octSysCtrl->IsPreviewRunning();
	
	// 检查相机预览是否正在运行
	bool cameraPreviewRunning = false;
	RobotWidgets* robotWidget = m_mainOCTAcquire->getRobotWidgets();
	if (robotWidget) {
		cameraPreviewRunning = robotWidget->isCameraPreviewChecked();
	}

	// 如果有预览正在运行，需要先停止
	if (octPreviewRunning || cameraPreviewRunning) {
		// 暂时忽略关闭事件，先停止预览
		event->ignore();
		
		// 记录日志信息
		QString message = "检测到";
		if (octPreviewRunning && cameraPreviewRunning) {
			message += "OCT预览和相机预览";
		} else if (octPreviewRunning) {
			message += "OCT预览";
		} else {
			message += "相机预览";
		}
		message += "正在运行，正在停止预览...";
		
		LOG4CPLUS_INFO(_logger, message.toStdString().c_str());
		
		// 停止OCT预览
		if (octPreviewRunning) {
			LOG4CPLUS_INFO(_logger, "Stopping OCT preview before exit...");
			m_mainOCTAcquire->m_octSysCtrl->StopPreview();
		}
		
		// 停止相机预览
		if (cameraPreviewRunning && robotWidget) {
			LOG4CPLUS_INFO(_logger, "Stopping camera preview before exit...");
			robotWidget->setCameraPreviewChecked(false);
		}
		
		// 延迟关闭，给预览停止一些时间
		QTimer::singleShot(500, this, [this]() {
			// 再次检查状态，如果仍在运行则强制退出
			bool octStillRunning = m_mainOCTAcquire->m_octSysCtrl->IsPreviewRunning();
			RobotWidgets* robotWidget = m_mainOCTAcquire->getRobotWidgets();
			bool cameraStillRunning = robotWidget ? robotWidget->isCameraPreviewChecked() : false;
			
			if (octStillRunning || cameraStillRunning) {
				LOG4CPLUS_WARN(_logger, "Preview still running after stop attempt, waiting additional time...");
				// 再等待一段时间后强制退出
				QTimer::singleShot(1500, this, [this]() {
					LOG4CPLUS_WARN(_logger, "Force closing application...");
					QApplication::quit();
				});
			} else {
				LOG4CPLUS_INFO(_logger, "All previews stopped successfully, exiting application...");
				QApplication::quit();
			}
		});
		
		return;
	}
	
	// 如果没有预览运行，正常关闭
	LOG4CPLUS_INFO(_logger, "Application closing normally...");
	event->accept();
}

// ==================== 迁移监控信号槽实现 ====================

void MBrightenErOCT::onCapacityThresholdReached(qint64 usedSpaceGB, qint64 thresholdGB)
{
	qDebug() << "[MBrightenErOCT] Capacity threshold reached:" << usedSpaceGB << "GB /" << thresholdGB << "GB";

	// 使用专门的迁移警告对话框
	if (!m_migrationWarningDialog) {
		m_migrationWarningDialog = new MigrationWarningDialog(this);
		m_migrationWarningDialog->setAttribute(Qt::WA_DeleteOnClose, false);
		
		// 连接对话框的迁移请求信号
		connect(m_migrationWarningDialog, &MigrationWarningDialog::migrationRequested,
			this, [this]() {
				// 打开迁移监控窗口
				if (m_migrationMonitorWidget) {
					m_migrationMonitorWidget->show();
					m_migrationMonitorWidget->raise();
					m_migrationMonitorWidget->activateWindow();
				}
			});
	}

	// 设置容量警告信息（将 GB 转换为字节）
	qint64 usedBytes = usedSpaceGB * 1024LL * 1024LL * 1024LL;
	qint64 thresholdBytes = thresholdGB * 1024LL * 1024LL * 1024LL;
	double usagePercent = (usedSpaceGB * 100.0) / thresholdGB;
	
	m_migrationWarningDialog->setCapacityWarning(usedBytes, thresholdBytes, usagePercent);
	
	// 显示对话框
	moveDialogByRatio(m_migrationWarningDialog, 0.5, 0.5);
	m_migrationWarningDialog->show();
	m_migrationWarningDialog->raise();
	m_migrationWarningDialog->activateWindow();
}

void MBrightenErOCT::onScheduledMigrationDue(const QDateTime& lastMigrationTime)
{
	qDebug() << "[MBrightenErOCT] Scheduled migration due:" << lastMigrationTime;

	// 使用专门的迁移警告对话框
	if (!m_migrationWarningDialog) {
		m_migrationWarningDialog = new MigrationWarningDialog(this);
		m_migrationWarningDialog->setAttribute(Qt::WA_DeleteOnClose, false);
		
		// 连接对话框的迁移请求信号
		connect(m_migrationWarningDialog, &MigrationWarningDialog::migrationRequested,
			this, [this]() {
				// 打开迁移监控窗口
				if (m_migrationMonitorWidget) {
					m_migrationMonitorWidget->show();
					m_migrationMonitorWidget->raise();
					m_migrationMonitorWidget->activateWindow();
				}
			});
	}

	auto* config = CfgPara::GetInstance();
	int migrationDays = config->autoMigrationDays;
	
	// 计算距上次迁移的时间（小时）
	QDateTime now = QDateTime::currentDateTime();
	double hoursSinceLastMigration = lastMigrationTime.secsTo(now) / 3600.0;
	int scheduledIntervalHours = migrationDays * 24;
	
	// 设置定时迁移警告信息
	m_migrationWarningDialog->setScheduledWarning(lastMigrationTime, scheduledIntervalHours, hoursSinceLastMigration);
	
	// 显示对话框
	moveDialogByRatio(m_migrationWarningDialog, 0.5, 0.5);
	m_migrationWarningDialog->show();
	m_migrationWarningDialog->raise();
	m_migrationWarningDialog->activateWindow();
}

void MBrightenErOCT::ExposureTime(int exposuretime[3])
{
	m_mainOCTAcquire->m_robotSysCtrl->setcamaraExposureTime(exposuretime);
}
