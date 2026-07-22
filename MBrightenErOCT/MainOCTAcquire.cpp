#include "MainOCTAcquire.h"
#include "vtkImageData.h"
#include "Controller.h"

#include "OCTImageDialog.h"

#include "../RobotSystem/CppControl/externObj.h"
#include "../RobotSystem/CppControl/robotic.h"
#include "../CppControl/DahengCamera.h"
#include "QFile"
#include "../QtCommon/XmlCfgRecord.h"
#include "../RobotControl/ControlFlow.h"
#include "../Common/Pubh/CfgPara.h"
#include "../Common/Pubh/OCTProcessParams.h"
#include "../DBControl/Common.h"
#include "../DBControl/ExamItemManager.h"
#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/InstrumentDynamicInfoManager.h"
#include "../DBControl/CurContext.h"
#include "../CppControl/FixationTrackCtrl.h"
#include "../common/AcquirePara.h"

#include <vtkImageReader.h>
#include <vtkJPEGReader.h>
#include <vtkPNGReader.h>
#include <QSettings>
#include <SemMgr.h>
#include <QChartView>
#include <QSplineSeries>
#include <QValueAxis>
#include <QMessageBox>
#include <QtXml\QDomDocument> 
#include <QCheckBox>
#include <QMouseEvent>
#include <QWheelEvent>
#include "QImageLable.h"

//#include <QRandomGenerator>

MainOCTAcquire::MainOCTAcquire(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    
    m_octSettinfo = CfgPara::GetInstance();
    qRegisterMetaType<cv::Mat>();
    m_robotSettingInfo = SettingInfo::GetInstance();
    static cv::Mat data = cv::imread("./pupil.png");

    vtkSmartPointer<vtkImageData> imageData = vtkImageData::New();
    m_blinkDialog = new BlinkNoticeDialog(this);

    connect(m_blinkDialog, &BlinkNoticeDialog::userDecision,this, &MainOCTAcquire::handleUserDecision);


    ui.widgetViewPupil->SetData(data);
    static cv::Mat EyeRight = cv::imread("../resources/right_eye.png");
    ui.widgetEyeRightView->SetData(EyeRight);
    static cv::Mat EyeLift = cv::imread("../resources/Left_eye.png");
    ui.widgetEyeLeftView->SetData(EyeLift);
    //IAlgEyeDetect* ddd = NewAlgEyeDetectObj(0);
    m_robotSysCtrl = new RobotSystemCtrl();
    m_octSysCtrl = new OCTSystemCtrl();
    
    //先启动1
    m_comPolarizerA = new MotorCtrl(1);//偏振片A
    m_comPolarizerB = new MotorCtrl(2);//偏振片B
    m_comRefArm = new MotorCtrl(3);//参考臂

    m_octSysCtrl->SetArmCtrl(m_comRefArm, m_comPolarizerA, m_comPolarizerB);
    m_octSysCtrl->SetRobotWidgets(ui.widgetRobotCtrl);  // 设置RobotWidgets指针，用于获取眼别信息

    std::function<int(int, void*)> funcPtr = std::bind(&OCTSystemCtrl::RobotProcess, m_octSysCtrl,
        std::placeholders::_1, std::placeholders::_2);
    m_robotSysCtrl->RegOCTFunc(funcPtr);

    ui.widgetRobotCtrl->setRobotSystemCtrl(m_robotSysCtrl);
    m_robotSysCtrl->OpenCamera();
    m_robotSysCtrl->Start();
    m_robotSysCtrl->GetCamera()->TriggerSoftware(-1);

    m_timerUI = new QTimer(this);
    connect(m_timerUI, &QTimer::timeout, this, &MainOCTAcquire::updateUISlot25MS);
    m_timerUI->start(25); // 每隔25毫秒更新一次

    m_timerFirstPos = new QTimer(this);
    m_timerFirstPos->setSingleShot(true);  // 设置为单次触发
    m_firstPosTimerActive = false;

    m_ArmMoveThread = new ArmMoveThread();
    m_ArmMoveThread->SetOCTSysCtrl(this);

    ui.hSRefArm->setTracking(false);
    ui.hSRefArm->setProperty("flag", 1);
    ui.hSSampArm->setTracking(true);  // 支持拖动时实时响应
    ui.hSSampArm->setProperty("flag", 1);

    // 连接液体透镜控制器滑块值变化信号
    connect(ui.hSSampArm, QOverload<int>::of(&QSlider::valueChanged),
        this, &MainOCTAcquire::on_hSSampArm_valueChanged);

    connect(m_octSysCtrl, &OCTSystemCtrl::NotDrag,
        getRobotWidgets(), &RobotWidgets::onAcquireDisable);
    connect(m_octSysCtrl, &OCTSystemCtrl::CanDrag,
        getRobotWidgets(), &RobotWidgets::onAcquireEnable);

    QDomDocument docSys;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
    int armData = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmMaxPulse");
    ui.hSRefArm->setMaximum(armData);
    // 液体透镜控制器范围设置 (-120 到 120，乘以1000用于滑块精度)
    ui.hSSampArm->setMinimum(-120000);
    ui.hSSampArm->setMaximum(120000);
    // 初始值设为0，并同步到液体透镜控制器
    ui.hSSampArm->setValue(0);
    if (m_octSysCtrl->m_lensCtrl) {
        m_octSysCtrl->m_lensCtrl->SetCurrentValue(0.00f);
    }

    DrawSpLineSeries();
    DrawEysSeries();
    SetFLowCtrl();

   //模式初始化
    modelInit();
    modelConnect();//各模式连接
    
/////////////////////////////////////////////////////////////////////////////////////////////////////////
    /*connect(ui.btOCTLight, &QPushButton::clicked, this, &MainOCTAcquire::on_btOCTLight_clicked);*/
    connect(ui.widgetRobotCtrl, &RobotWidgets::AcqStart, this, &MainOCTAcquire::onAcqStarted);
    connect(ui.btOCTPreview, &QPushButton::toggled, this, &MainOCTAcquire::on_btOCTPreview_toggle);
    connect(ui.btOCTCapture, &QPushButton::toggled, this, &MainOCTAcquire::on_btOCTCapture_toggle);
    connect(m_octSysCtrl, &OCTSystemCtrl::updateAcqState,
        this, [this](QString data) {
            ui.lbOCTState->setText(data);
        });

    connect(m_octSysCtrl, &OCTSystemCtrl::enableBtAllArmStatusSig, this, &MainOCTAcquire::enableBtAllArmStatus);
   // connect(m_octSysCtrl, &RobotSystemCtrl::faceTraceToggleSig, this, &MainOCTAcquire::faceTraceToggleSigHandle);
    // 扫描完成
    connect(m_octSysCtrl, &OCTSystemCtrl::acquireFinished, this, &MainOCTAcquire::onAcquireFinished); // 扫描完成
    connect(m_octSysCtrl, &OCTSystemCtrl::acquireRetested, this, &MainOCTAcquire::onAcquireRetested); // 重新扫描完成
    // 连接机器人系统的采集完成信号到OCT系统的槽函数
    connect(m_robotSysCtrl, &RobotSystemCtrl::acquireCompleted,
        m_octSysCtrl, &OCTSystemCtrl::onAcquireComplete);

    connect(m_octSysCtrl, &OCTSystemCtrl::snapCaptured, this, &MainOCTAcquire::onSnapCaptured); // 仅抓拍
    // 通过实际预览状态来管理
    // connect(m_octSysCtrl, &OCTSystemCtrl::stopPreview, [this] { ui.btOCTPreview->setChecked(false);});
    connect(this, &MainOCTAcquire::actualAngleChanged, ui.widgetRobotCtrl, &RobotWidgets::setActualAngle);
    connect(this, &MainOCTAcquire::actualAngleChanged, ui.widgetRobotCtrl, &RobotWidgets::updateFixationPoint);

    // ===== 场景快设：RobotWidgets -> MainOCTAcquire -> Controller/OCTSystemCtrl =====
    // x/y扫描反向：UI勾选表示反向，因此forward = !checked
    connect(ui.widgetRobotCtrl, &RobotWidgets::xyScanDirChanged, this, [this](bool forward) {
        if (m_octSysCtrl && m_octSysCtrl->m_Controller) {
            m_octSysCtrl->m_Controller->setScanDir(forward);        
            emit configUpdated();
        }
    });

    // 定眼扫描
    connect(ui.widgetRobotCtrl, &RobotWidgets::alignStateChanged, this, [this](bool checked) {
        if (m_octSysCtrl) {
            m_octSysCtrl->ChangeAlignState(checked);
        }
    });

    // 眨眼判断开关/双目稳定性监测
    connect(ui.widgetRobotCtrl, &RobotWidgets::isEyeBlinkChecked, this, [this](bool checked) {
        if (m_octSysCtrl) {
            m_octSysCtrl->setEyeBlinkCheckSwitch(checked);
        }
        });

    // 连接BIT8固视灯自动调节信号
    connect(m_robotSysCtrl, &RobotSystemCtrl::fixationLampAutoAdjusted,
        ui.widgetRobotCtrl, &RobotWidgets::onFixationLampAutoAdjusted);

    // 初始化BIT8固视灯
    FixationTrackCtrl::GetInstance()->lightInit();
    int lightModeId = ui.widgetRobotCtrl->getLightModeId();
    int initPage = (lightModeId == 0 ? 5 : lightModeId == 1 ? 3 : lightModeId == 2 ? 4 : 6);
    FixationTrackCtrl::GetInstance()->cottuShow(initPage);

    connect(m_timerFirstPos, &QTimer::timeout, this, [this]() {
        // 3秒后执行慢速提示音
        if (FixationTrackCtrl::GetInstance() != nullptr)
        {
            FixationTrackCtrl::GetInstance()->audioPlay(2); // slow_beep
        }
        m_firstPosTimerActive = false;  // 重置标志位
        });
    initCfgSetConnections();

    // 初始化光源按钮状态
    initLightState();

    // 设置flow_label的鼠标悬停样式和点击事件
    ui.flow_label->setCursor(Qt::PointingHandCursor);
    ui.flow_label->setToolTip(QStringLiteral("退出随访"));
    ui.flow_label->installEventFilter(this);

    // 初始化时隐藏flow_label
    ui.flow_label->hide();

    // 设置快捷键 Alt+1 / Alt+2 / Alt+3 / Space / Alt+~
    m_shortcutImageXZ = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_1), this);
    m_shortcutImageYZ = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_2), this);
    m_shortcutBaseLabel = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_3), this);
    m_shortcutOCTAcquire = new QShortcut(QKeySequence(Qt::Key_Space), this);
    m_shortcutAutoFocus = new QShortcut(QKeySequence(Qt::Key_Z), this);
    m_shortcutRobotMovePost = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_QuoteLeft), this);
    m_shortcutShowImagePupil = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_0), this);

    connect(m_shortcutImageXZ, &QShortcut::activated, this, &MainOCTAcquire::onShowImageXZDialog);
    connect(m_shortcutImageYZ, &QShortcut::activated, this, &MainOCTAcquire::onShowImageYZDialog);
    connect(m_shortcutBaseLabel, &QShortcut::activated, this, &MainOCTAcquire::baseLabelDoubleClick);
    connect(m_shortcutOCTAcquire, &QShortcut::activated, this, &MainOCTAcquire::on_btOCTAcquire_clicked);
    connect(m_shortcutAutoFocus, &QShortcut::activated, this, &MainOCTAcquire::on_btAllArm_clicked);
    connect(m_shortcutShowImagePupil, &QShortcut::activated, this, &MainOCTAcquire::onShowPupilCap);

    //on_btAllArm_clicked
    connect(m_shortcutRobotMovePost, &QShortcut::activated, this, [this]() {
        if (ui.widgetRobotCtrl) {
            ui.widgetRobotCtrl->robotMovePost();
        }
    });
	connect(m_octSysCtrl, &OCTSystemCtrl::cropSignal,this, &MainOCTAcquire::handleAutoCropMode);

    ui.ImageXZ->installEventFilter(this);
    ui.ImageYZ->installEventFilter(this);
    ui.widgetViewPupil->installEventFilter(this);
    ui.label_base_enface->installEventFilter(this);
    ui.label_base_enface->setEnabled(true);
}


// 单线
void MainOCTAcquire::SingletLineShow()
{
    // 获取检查项信息
    RobotWidgets* widget = getRobotWidgets();
    int curExamItemId = widget->getCurrentExamItemId();
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    if (!item) {
        qWarning() << "SingletLineShow: ExamItem not found for ID:" << curExamItemId;
        return;
    }
    m_singletLine->setFixedLength(item->length_a* (static_cast<qreal>(CfgPara::GetInstance()->qlabel_Width) / CfgPara::GetInstance()->basemap_Width));
    if (item->mode == "single")
    {
        m_singletLine->singlelineReset();
        m_singletLine->show();
    }
    else
    {
        m_singletLine->hide();
    }
}

//辐射扫描
void MainOCTAcquire::RadiationShow()
{
    // 获取检查项信息
    RobotWidgets* widget = getRobotWidgets();
    int curExamItemId = widget->getCurrentExamItemId();
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    if (!item) {
        qWarning() << "RadiationShow: ExamItem not found for ID:" << curExamItemId;
        return;
    }
    if (item->mode == "scatter")
    {   
        m_radiation->setLineCount(item->num_bscan);
        m_radiation->centerAtLabelCenter();
        m_radiation->show();
        //m_radiation->startLineHighlight(6);  //
    }
    else
    {
        m_radiation->hide();
    }
}

void MainOCTAcquire::LineHighlight()
{
    RobotWidgets* widget = getRobotWidgets();
    int curExamItemId = widget->getCurrentExamItemId();
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    if (!m_radiation)
    {
        return;
    }
    else if (item->mode == "scatter")
    {
        m_radiation->startLineHighlight(1);  //
    }
    else
    {
        return;
    }
}

void MainOCTAcquire::enableBtAllArmStatus(bool enable) {
    ui.btAllArm->setEnabled(enable);
}
//void MainOCTAcquire::faceTraceToggleSigHandle(bool toggled) {
//    ui.widgetRobotCtrl->on_btFocusFace_toggled(toggled);
//}
void MainOCTAcquire::changePicture(bool checked)
{   
    if (checked)
    {
        string imgPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName+ "/enface_OS_" + std::to_string(0) + ".tiff";
        cv::Mat mat = cv::imread(imgPath, cv::IMREAD_GRAYSCALE);
        QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        QPixmap pixmap = QPixmap::fromImage(img.copy());
        //m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, QPixmap::fromImage(img));

        //如果路径存在并且图片存在
        if (!mat.empty())
        {
            //就读取文件夹的图片并设置给控件
            QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
            QPixmap pixmap = QPixmap::fromImage(img.copy());
            m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, pixmap);
            setQlabelBackgroundPixmap(ui.label_base_enface, pixmap);
        }
        else
        {
            m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, "../resources/OCTA_left.png");
        }

    }
    else
    {
        string imgPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/enface_OD_" + std::to_string(0) + ".tiff";
        cv::Mat mat = cv::imread(imgPath, cv::IMREAD_GRAYSCALE);
        QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        QPixmap pixmap = QPixmap::fromImage(img.copy());
        //如果路径存在并且图片存在
        if (!mat.empty())
        {
            //就读取文件夹的图片并设置给控件
            QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
            QPixmap pixmap = QPixmap::fromImage(img.copy());
            m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, pixmap);
        }
        else
        {
            //就使用假图
            m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, "../resources/OCTA_right.png");
        }
    }
 
 //   if (checked)
 //   {
 //       cv::Mat mat = cv::imread("../resources/OCTA_left.png", cv::IMREAD_GRAYSCALE);
 //       QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
 //       QPixmap pixmap = QPixmap::fromImage(img.copy());
 //       //m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, QPixmap::fromImage(img));
 //       ui.label_base_enface->setPixmap(pixmap.scaled(ui.label_base_enface->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
 //       ui.label_base_enface->setAlignment(Qt::AlignCenter);
 //       ui.label_base_enface->setScaledContents(true);
 //       //m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, "../resources/OCTA_left.png");
 //   }
 //   else
 //   {
 //       m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, "../resources/OCTA_right.png");
	//}
}

void MainOCTAcquire::showlbEnfacePic(cv::Mat p)
{  
    m_octaChunking->setQlabelBackgroundImageWithMat(ui.label_base_enface, p);
  
}


void MainOCTAcquire::showAcqProcessNotice(unsigned int eye_blink_times, clock_t gap_time,bool clear)
{
    m_blinkDialog->updateProgress(eye_blink_times, gap_time,clear); 
}



void MainOCTAcquire::handleUserDecision(BlinkNoticeDialog::UserAction action)
{
    switch (action) {
    case BlinkNoticeDialog::UserAction::Ignore:
        ControlFlow::m_ignore_eye_blink = true;
        m_blinkDialog->accept();
        break;

    case BlinkNoticeDialog::UserAction::End:
        m_octSysCtrl->m_Controller->m_stop_acq_manual = true;
        m_blinkDialog->accept();
        break;
    }
}

void MainOCTAcquire::drawVerticalLine(QWidget* baseClass, QString type)
{
    if (type == "X") {
        if (m_imageXZVerticalLine) return;  
        m_imageXZVerticalLine = new DraggableVerticalLineWidget(baseClass);
        m_imageXZVerticalLine->setGeometry(0, 0, baseClass->width(), baseClass->height());
		int labelWidth = baseClass->width();
		int labelHeight = baseClass->height();
        m_imageXZVerticalLine->setXRange(0, labelWidth);
        m_imageXZVerticalLine->setYRange(0, labelHeight);
        m_imageXZVerticalLine->setLineX(labelWidth / 2);
        m_imageXZVerticalLine->setLineColor(QColor(252, 91, 21));
        m_imageXZVerticalLine->setDragEnabled(false);
        m_imageXZVerticalLine->setLineVisible(true);
        m_imageXZVerticalLine->setLineStyle(Qt::DotLine);
        m_imageXZVerticalLine->setHighlightOnHover(false);
        m_imageXZVerticalLine->setArrowDirection(DraggableVerticalLineWidget::NoArrow);
        m_imageXZVerticalLine->raise();
    }
    else if (type == "Y") {
        if (m_imageYZVerticalLine) return;
		m_imageYZVerticalLine = new DraggableVerticalLineWidget(baseClass);
        m_imageYZVerticalLine->setGeometry(0, 0, baseClass->width(), baseClass->height());
		int labelWidth = baseClass->width();
		int labelHeight = baseClass->height();
        m_imageYZVerticalLine->setXRange(0, labelWidth);
        m_imageYZVerticalLine->setYRange(0, labelHeight);
        m_imageYZVerticalLine->setLineX(labelWidth / 2);
        m_imageYZVerticalLine->setLineColor(QColor(252, 91, 21));
        m_imageYZVerticalLine->setDragEnabled(false);
        m_imageYZVerticalLine->setLineVisible(true);
        m_imageYZVerticalLine->setLineStyle(Qt::DotLine);
        m_imageYZVerticalLine->setHighlightOnHover(false);
        m_imageYZVerticalLine->setArrowDirection(DraggableVerticalLineWidget::NoArrow);
        m_imageYZVerticalLine->raise();
    }
    else {
        qDebug() << "type error";
    }
}

void MainOCTAcquire::handleAutoCropMode()
{
	// 若当前为6mm且勾选自动裁剪，则自动切换至3mm，赋值逻辑在onRadioButton3mmClicked中完成
	if (ui.radioButton_6mm && ui.radioButton_6mm->isChecked() &&
		ui.autoCropCheckBox && ui.autoCropCheckBox->isChecked())
	{
		if (ui.radioButton_3mm)
		{
			ui.radioButton_3mm->click();
		}
		m_restore6mmAfterAcq = true;
	}
}

// octa初始化分块
void MainOCTAcquire::OctaChunking()
{
    if (m_octaChunking) {
        // 设置Label背景图
        m_octaChunking->setQlabelSizeFromConfig(ui.label_base_enface);
        //m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, "../resources/OCTA_left.png");

        // 获取检查项信息
        RobotWidgets* widget = getRobotWidgets();
        int curExamItemId = widget->getCurrentExamItemId();
        const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
        if (!item) {
            qWarning() << "OctaChunking: ExamItem not found for ID:" << curExamItemId;
            return;
        }

        // 根据mode决定是初始化分块还是清除分块
        if (item && item->mode == "3D" || item->mode == "grid") {
            // 3D模式：正常初始化分块
            int blockCount = item->bsacn_step;
            if (blockCount > 0 && item->width_b > 0 && item->length_a > 0) {
                m_octaChunking->setChunkFrameSize(item->length_a, item->width_b);
                m_octaChunking->initBlockStates(blockCount);
                m_octaChunking->setBlockCount(blockCount);
                m_octaChunking->resetSelectedBlock();
                m_octaChunking->performChunking();
                if (item->exam_item_id == 5) {
                    m_octaChunking->setLineMode(item->num_bscan, true);
                }
                else if (item->mode == "grid") {
                    //double max_len = (item->length_a > item->width_b) ? item->length_a : item->width_b;
                    //m_octaChunking->setChunkFrameSize(max_len, max_len);
                    m_octaChunking->setLineMode(item->num_bscan/2, true,true);
                }
                else {
                    m_octaChunking->setLineMode(2, false);
                }
                
                m_octaChunking->show(); // 显示分块框
            }
            else {
                qWarning() << "[OctaChunking] 3D模式分块参数无效，清除分块";
                m_octaChunking->clearAllChunks(); // 使用清除函数
            }
        }
        else {
            // 非3D模式：调用清除函数
            m_octaChunking->clearAllChunks();
        }
        syncBackupFrameSize();
    }
    else {
        qWarning() << "[OctaChunking] m_octaChunking 对象未初始化，无法处理分块";
    }
}

void MainOCTAcquire::UpdateOctaChunking(bool blockStatus, int sendCurrentBlock)
{
    if (m_octaChunking) {
        RobotWidgets* widget = getRobotWidgets();
        int curExamItemId = widget->getCurrentExamItemId();
        const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
        if (item->mode != "3D")return;

        int blockCount = m_octSettinfo->bscan_step;
        int status = blockStatus ? 1 : 0; //0表示成功 blockstatus为false为成功 true为失败，1表示失败
        QObject* senderObj = sender();
        RobotSystemCtrl* senderRobot = qobject_cast<RobotSystemCtrl*>(senderObj);
        OCTSystemCtrl* senderOct = qobject_cast<OCTSystemCtrl*>(senderObj);
        //仅当信号来自m_robotSysCtrl时，执行
        if (senderRobot != nullptr && senderRobot == m_robotSysCtrl) {
            int truecurrentBlock = m_octaChunking->getCurrentBlock() - 1; // 仅Robot信号源触发此操作
            m_octaChunking->setCurrentBlock(truecurrentBlock);
        }
        else if (senderOct != nullptr && senderOct == m_octSysCtrl) {
            int signalIndex = senderSignalIndex();
            const QMetaObject* octMetaObj = senderOct->metaObject();
            QMetaMethod currentSignal = octMetaObj->method(signalIndex);
            //QString signalSignature = currentSignal.methodSignature();
            static const QMetaMethod processDataStatusSignal = QMetaMethod::fromSignal(&OCTSystemCtrl::ProcessDatastatus);
            static const QMetaMethod blockStatusSignal = QMetaMethod::fromSignal(&OCTSystemCtrl::Blockstatus);
            if (currentSignal == processDataStatusSignal)
            {
                m_octaChunking->setCurrentBlock(sendCurrentBlock - 1);
                status = blockStatus ? 1 : 2; // 2表示处理成功，1表示处理中失败
                m_octaChunking->onlyupdateBlockState(status);
                m_octaChunking->performChunking();
                return;
            }
            else if (currentSignal == blockStatusSignal) {

            }
        }
        else
        {

        }
        m_octaChunking->updateBlockState(status);
        m_octaChunking->performChunking();
    }
}

void MainOCTAcquire::syncBackupFrameSize()
{
    if (!m_octaChunking || !m_octaChunkingBackup) return;

    // 获取原分块的大小
    QSize originalSize = m_octaChunking->geometry().size();
    // 同步备份分块的大小
    m_octaChunkingBackup->setChunkFrameSize(originalSize);
    // 同步位置（使用当前存储的外部偏移量）
    //m_octaChunkingBackup->setChunkFramePosition(m_backupFrameOffset);

     //显示备份分块（原分块显示时才显示）
    if (m_octaChunking->isVisible()) {
        m_octaChunkingBackup->show();
    }
    else {
        m_octaChunkingBackup->hide();
    }
}

void MainOCTAcquire::chunkResetstate()
{

    if (m_octaChunking)
    {
        // 获取检查项信息
        RobotWidgets* widget = getRobotWidgets();
        int curExamItemId = widget->getCurrentExamItemId();
        const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
        int blockCount = item->bsacn_step;
        m_octaChunking->initBlockStates(blockCount);
    }

}

// 2. 接收外部位置参数，实时更新备份分块位置
void MainOCTAcquire::onBackupFramePosUpdated(const QPoint& offset)
{
    if (!m_octaChunkingBackup || !ui.label_base_enface) return;

    // 存储外部传入的偏移量（相对于Label的局部坐标）
    m_backupFrameOffset = offset;
    // 更新备份分块的位置
    m_octaChunkingBackup->setChunkFramePosition(offset);

    //触发重绘（确保位置实时生效）
    m_octaChunkingBackup->performChunking();

    QObject* senderObj = sender();
    if (!senderObj) {
        //qWarning() << "无效的信号发送者";
        return;
    }

    // 判断来源：是当前类（this）发送的信号吗？
    if (senderObj == this) {
        // 处理 backupFramePosUpdated 信号的逻辑（操作A）
        //qDebug() << "来自 MainOCTAcquire 的信号";
        m_octaChunkingBackup->show();

    }
    // 判断来源：是 widget（RobotWidgets 实例）发送的信号吗？
    else if (senderObj == m_octaChunking) {
        // 处理 configUpdated 信号的逻辑（操作B）
       // qDebug() << "来自 m_octaChunking 的信号";
        m_octaChunkingBackup->show();
    }
    else {
        //qWarning() << "未知的信号来源";
    }

}

MainOCTAcquire::~MainOCTAcquire()
{
    delete m_octSysCtrl;
    delete m_robotSysCtrl;
    delete m_timerUI;
    delete m_comRefArm;
    delete m_comPolarizerA;
    delete m_comPolarizerB;
    delete m_shortcutImageXZ;
    delete m_shortcutImageYZ;
    delete m_shortcutBaseLabel;
    delete m_shortcutOCTAcquire;
    delete m_shortcutRobotMovePost;
    saveCurrentSelection(m_currentConfigKey);
}

void MainOCTAcquire::updateUISlot25MS()
{
    static unsigned long long Cnt = 0;

    if (Cnt % 3 == 0) // 100ms
    {
        if (m_robotSysCtrl->m_showUIPupil)
        {
            SemMgr sem(m_robotSysCtrl->m_semShowUI);
            m_robotSysCtrl->UIShowPupilPic();
            ui.widgetViewPupil->SetData(m_robotSysCtrl->m_uiImg[2]);
            m_robotSysCtrl->m_showUIPupil = false;
        }
        if (m_robotSysCtrl->m_showUI)
        {
            {
                SemMgr sem(m_robotSysCtrl->m_semShowUI);
                m_robotSysCtrl->m_showUI = false;
                m_robotSysCtrl->UIShowFacePic(); //处理图片数据
            }
            ui.widgetEyeLeftView->SetData(m_robotSysCtrl->m_uiImg[0]);
            ui.widgetEyeRightView->SetData(m_robotSysCtrl->m_uiImg[1]);
            updateEndPositionUi();
        }

        if (m_octSysCtrl->m_PreviewImageState == 1)
        {
            {
                SemMgr sem(m_octSysCtrl->m_semImageXZ);
                ui.ImageXZ->SetDataWithDialog(m_octSysCtrl->m_imageXZ_preview);
                if (ui.ImageXZ->g_indexImage == 1)
                {
                    OCTImageDialogInstance->SetCVMat(m_octSysCtrl->m_imageXZ_Dialog);
                }
            }
            {
                SemMgr sem(m_octSysCtrl->m_semImageYZ);
                ui.ImageYZ->SetDataWithDialog(m_octSysCtrl->m_imageYZ_preview);
                if (ui.ImageXZ->g_indexImage == 2)
                {
                    OCTImageDialogInstance->SetCVMat(m_octSysCtrl->m_imageYZ_Dialog);
                }
            }
            m_octSysCtrl->m_PreviewImageState = 0;
            {
                // 更新数据
                QList<QPointF> newData;
                // 添加新的数据点到newData
                for (int i = 0; i < m_octSysCtrl->m_SpectrumViewData.size(); ++i)
                {
                    // newData.append(QPointF(i, m_octSysCtrl->m_SpectrumViewData[i] + 32768 / 2));
                    newData.append(QPointF(i, m_octSysCtrl->m_SpectrumViewData[i]));
                }
                m_RawDataSpline->replace(newData);  // 使用新数据集更新系列
            }
        }
        // 预览/采集按钮状态更新
        {
            bool acquiring = (m_octSysCtrl->m_acqState != m_octSysCtrl->ACQ_STATE_IDLE);
            ui.btOCTPreview->setEnabled(!acquiring);
            ui.btOCTAcquire->setEnabled(!acquiring);

            RobotWidgets* widget = getRobotWidgets();
            if (widget) {
                widget->updateAcquisitionControlsState(!acquiring);
            }

            // 采集状态从进行中到空闲，且需要恢复6mm时，恢复选择
            if (m_wasAcquiring && !acquiring && m_restore6mmAfterAcq) {
                if (ui.radioButton_6mm) ui.radioButton_6mm->click();
                m_restore6mmAfterAcq = false;
            }
            m_wasAcquiring = acquiring;
        }

        // 同步预览按钮状态与实际预览运行状态
        bool isPreviewRunning = m_octSysCtrl->IsPreviewRunning();
        if (ui.btOCTPreview->isChecked() != isPreviewRunning) {
            ui.btOCTPreview->blockSignals(true);  // 避免触发toggle信号
            ui.btOCTPreview->setChecked(isPreviewRunning);
            ui.btOCTPreview->blockSignals(false);
        }
    }

    if (Cnt % 4 == 0) // 100ms
    {
        //电机位置更新处理
        ui.edRefCurPos->setText(QString::number(m_octSysCtrl->m_comRefArm->GetCurPos()));
        // 液体透镜控制器值显示 (范围 -120 到 120)
        if (m_octSysCtrl->m_lensCtrl) {
            // 使用液体透镜控制器的实际当前值
            float currentValue = m_octSysCtrl->m_lensCtrl->GetCurrentValue();
            ui.edSampCurPos->setText(QString::number(currentValue, 'f', 2));
            // 同步滑块的值，避免UI不一致
            int sliderValue = static_cast<int>(currentValue * 1000);
            if (ui.hSSampArm->value() != sliderValue) {
                ui.hSSampArm->blockSignals(true); // 防止触发valueChanged信号
                ui.hSSampArm->setValue(sliderValue);
                ui.hSSampArm->blockSignals(false);
            }
        }
        ui.hSRefArm->setValue(m_octSysCtrl->m_comRefArm->GetCurPos());
        //int state;
        //std::string strState = m_robotSysCtrl->GetRobotState(state);
        //ui.lbRobotState->setText(QString::fromStdString(strState));
        int flag = 0;
        if (ui.textMsgInfo->toHtml().length() > 8000)
        {
            ui.textMsgInfo->setPlainText("");
        }
        if (m_octSysCtrl->m_strMsgInfo.length() != 0)
        {
            ui.textMsgInfo->append(QString::fromStdString(m_octSysCtrl->m_strMsgInfo));
            m_octSysCtrl->m_strMsgInfo = "";
            flag = 1;
        }
        if (m_robotSysCtrl->m_strMsgInfo.length() != 0)
        {
            ui.textMsgInfo->append(QString::fromStdString(m_robotSysCtrl->m_strMsgInfo));
            m_robotSysCtrl->m_strMsgInfo = "";
            flag = 1;
        }
        if (flag == 1)
        {
            ui.textMsgInfo->moveCursor(QTextCursor::End);
        }
        int state;
        ui.lbRobotState->setText(QString::fromStdString(m_robotSysCtrl->GetRobotState(state)));

        if (state == firstPos)  // 当前状态是初定位
        {
            if (!m_firstPosTimerActive)  // 定时器未激活
            {
                m_timerFirstPos->start(3000);  // 启动3秒定时器
                m_firstPosTimerActive = true;
            }
        }
        //else  // 当前状态不是初定位
        //{
        //    if (m_firstPosTimerActive)  // 定时器正在运行
        //    {
        //        m_timerFirstPos->stop();        // 停止定时器
        //        m_firstPosTimerActive = false;  // 清零标志位
        //        // 3秒后执行慢速提示音
        //        if (FixationTrackCtrl::GetInstance() != nullptr)
        //        {
        //            FixationTrackCtrl::GetInstance()->audioPlay(2); // slow_beep
        //        }
        //    }
        //}

        ui.widgetRobotCtrl->UpDataUI();

        // 更新眼动曲线数据
        if (m_robotSysCtrl && m_robotSysCtrl->m_ctrlFlow
            && m_xDirSpline && m_yDirSpline)
        {
            m_xDirSpline->clear();
            m_yDirSpline->clear();
            std::vector<PupilInfoPara> aPupilInfo = m_robotSysCtrl->getPupilInfo();
            int Len = aPupilInfo.size();
            int CntData = Len > 60 ? 60 : Len;
            for (int i = 0; i < CntData; ++i)
            {
                const auto& info = aPupilInfo[Len - i - 1];
                m_xDirSpline->append(i, info.centerX);
                m_yDirSpline->append(i, info.centerY);

                /*if (i == 0) {
                    emit actualAngleChanged(m_robotSysCtrl->m_ctrlFlow->m_EulerAngle_pupil[0], m_robotSysCtrl->m_ctrlFlow->m_EulerAngle_pupil[1]);
                }*/
            }
        }
    }

    if (Cnt % 8 == 0) // 200ms
    {
        // 发射当前真实角度信号
        if (m_robotSysCtrl && m_robotSysCtrl->m_ctrlFlow) {
            emit actualAngleChanged(
                m_robotSysCtrl->getPupilAngleX(),
                m_robotSysCtrl->getPupilAngleY()
            );

            // 检查并处理BIT8固视灯自动调节的UI同步
            m_robotSysCtrl->checkAndEmitFixationLampAutoAdjustment();
        }
    }

    Cnt++;
}

void MainOCTAcquire::updateEndPositionUi() {
    // 获取数据
    float eyeX = m_robotSysCtrl->getEyeCenterPrecise()[0];
    float eyeY = m_robotSysCtrl->getEyeCenterPrecise()[1];
    float eyeZ = m_robotSysCtrl->getEyeCenterPrecise()[2] - m_robotSettingInfo->Z_c_o;
    float eulerX = m_robotSysCtrl->getEulerAngle()[0];
    float eulerY = m_robotSysCtrl->getEulerAngle()[1];
    float eulerZ = m_robotSysCtrl->getEulerAngle()[2];

    float dynamicX = m_robotSysCtrl->getDynamicTargetPos()[0];
    float dynamicY = m_robotSysCtrl->getDynamicTargetPos()[1];
    float dynamicZ = m_robotSysCtrl->getDynamicTargetPos()[2];
    float dynamicRX = m_robotSysCtrl->getDynamicTargetPos()[3];
    float dynamicRY = m_robotSysCtrl->getDynamicTargetPos()[4];
    float dynamicRZ = m_robotSysCtrl->getDynamicTargetPos()[5];

    // 更新控件
    ui.tboxEndX->setText(QString::number(eyeX, 'f', 2));
    ui.tboxEndY->setText(QString::number(eyeY, 'f', 2));
    ui.tboxEndZ->setText(QString::number(eyeZ, 'f', 2));
    ui.tboxEndDx->setText(QString::number(eulerX - m_robotSettingInfo->requiredAngle_pupil[0], 'f', 2));
    ui.tboxEndDy->setText(QString::number(eulerY - m_robotSettingInfo->requiredAngle_pupil[1], 'f', 2));
    ui.tboxEndRz->setText(QString::number(eulerZ, 'f', 2));

    ui.tboxRobotX->setText(QString::number(dynamicX, 'f', 2));
    ui.tboxRobotY->setText(QString::number(dynamicY, 'f', 2));
    ui.tboxRobotZ->setText(QString::number(dynamicZ, 'f', 2));
    ui.tboxRobotRx->setText(QString::number(dynamicRX, 'f', 2));
    ui.tboxRobotRy->setText(QString::number(dynamicRY, 'f', 2));
    ui.tboxRobotRz->setText(QString::number(dynamicRZ, 'f', 2));

    RobotWidgets* widget = getRobotWidgets();
    int curExamItemId = widget->getCurrentExamItemId();
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    if (item->mode != "3D") return;
    QString dxText = ui.tboxEndDx->text();
    QString dyText = ui.tboxEndDy->text();
    double dx = dxText.toDouble();
    double dy = dyText.toDouble();
    if (abs(dx) < 0.5 && abs(dy) < 0.5) return;
    QPoint originalOffset = m_octaChunking->getFrameTopLeftOffset();
    int dxInt = originalOffset.x() + qRound(dx);
    int dyInt = originalOffset.y() + qRound(dy);
    //int dxInt = originalOffset.x() + qRound(dx)*5;
    //int dyInt = originalOffset.y() + qRound(dy)*5;
    emit backupFramePosUpdated(QPoint(dxInt, dyInt));
}

void MainOCTAcquire::initCfgSetConnections()
{
    // 左眼右眼选择
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("radioBtn_rbtIsLeft"),
        &QRadioButton::toggled, this, [this](bool) { this->cfgSet(); });

    // 样本编号
    connect(ui.widgetRobotCtrl->findChild<QLineEdit*>("tbNumberCode"),
        &QLineEdit::textChanged, this, [this](const QString&) { this->cfgSet(); });

    // 索引
    connect(ui.widgetRobotCtrl->findChild<QLineEdit*>("txtBoxSampleIndex"),
        &QLineEdit::textChanged, this, [this](const QString&) { this->cfgSet(); });

    // 视力
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_N"),
        &QRadioButton::toggled, this, [this](bool) { this->cfgSet(); });
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_M"),
        &QRadioButton::toggled, this, [this](bool) { this->cfgSet(); });
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_W"),
        &QRadioButton::toggled, this, [this](bool) { this->cfgSet(); });
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_Inf"),
        &QRadioButton::toggled, this, [this](bool) { this->cfgSet(); });
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_Un"),
        &QRadioButton::toggled, this, [this](bool) { this->cfgSet(); });

    // 在MainOCTAcquire的构造函数中添加连接
    connect(ui.radioButton_3mm, &QRadioButton::clicked, this, &MainOCTAcquire::onRadioButton3mmClicked);
    connect(ui.radioButton_6mm, &QRadioButton::clicked, this, &MainOCTAcquire::onRadioButton6mmClicked);
    connect(ui.radioButton_12mm, &QRadioButton::clicked, this, &MainOCTAcquire::onRadioButton12mmClicked);

    loadLastSelection();

    // 自动裁剪复选框状态变化时更新三角形显示
    connect(ui.autoCropCheckBox, &QCheckBox::toggled, this, [this](bool){ updateTriangleDisplay(); });
}

void MainOCTAcquire::loadLastSelection()
{
    QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
    settings.beginGroup("CameraPixelConfig");

    QString lastSelection = settings.value("currentSelection", "3mm").toString();
    m_currentConfigKey = lastSelection;

    settings.endGroup();
    setRadioButtonSelection(lastSelection);
    updateCameraConfig(lastSelection);

    updateTriangleDisplay();
}

void MainOCTAcquire::saveCurrentSelection(const QString& configKey)
{
    QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);

    settings.beginGroup("CameraPixelConfig");
    settings.setValue("currentSelection", configKey);
    settings.endGroup();
    settings.sync(); // 确保立即写入文件
}

void MainOCTAcquire::setRadioButtonSelection(const QString& configKey)
{
    if (configKey == "3mm") {
        ui.radioButton_3mm->setChecked(true);
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 0;
    }
    else if (configKey == "6mm") {
        ui.radioButton_6mm->setChecked(true);
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 1;
    }
    else if (configKey == "12mm") {
		ui.radioButton_12mm->setChecked(true);
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 2;
    }
    else {
        ui.radioButton_3mm->setChecked(true);
        m_currentConfigKey = "3mm";
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 0;
    }
}

void MainOCTAcquire::onRadioButton3mmClicked()
{
    if (ui.radioButton_3mm->isChecked()) {
        m_currentConfigKey = "3mm";
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 0;
        // 先加载3mm配置，确保 start/end 回到配置文件对应默认值
         if (ui.autoCropCheckBox && !ui.autoCropCheckBox->isChecked())
         {
             updateCameraConfig("3mm");
         }

        // 如勾选自动裁剪，再应用当前拖拽范围到 start/end
        if (ui.autoCropCheckBox && ui.autoCropCheckBox->isChecked() && ui.ImageXZ) {
            auto yvals = ui.ImageXZ->getTriangleImageYValues();
            if (CfgPara* cfg = CfgPara::GetInstance()) {
                cfg->apply3mmCrop(yvals.first, yvals.second);
            }
        }
        saveCurrentSelection("3mm");
        emit configUpdated();
        updateTriangleDisplay();
    }
}

void MainOCTAcquire::onRadioButton6mmClicked()
{
    if (ui.radioButton_6mm->isChecked()) {
        m_currentConfigKey = "6mm";
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 1;
        updateCameraConfig("6mm");
        saveCurrentSelection("6mm");
        emit configUpdated();
        updateTriangleDisplay();
    }
}

void MainOCTAcquire::onRadioButton12mmClicked()
{
    if (ui.radioButton_12mm->isChecked()) {
        m_currentConfigKey = "12mm";
		OCTProcessParams* octParams = OCTProcessParams::GetInstance();
		if (octParams)
		    octParams->curMode = 2;
        updateCameraConfig("12mm");
        saveCurrentSelection("12mm");
        emit configUpdated();
        updateTriangleDisplay();
    }
}

void MainOCTAcquire::updateTriangleDisplay()
{
    bool is6mm = ui.radioButton_6mm->isChecked();
    bool autoCrop = ui.autoCropCheckBox->isChecked();
    if (ui.ImageXZ)
        ui.ImageXZ->setShowTriangle(is6mm && autoCrop);
}

void MainOCTAcquire::updateCameraConfig(const QString& configKey)
{
    int idx = 0;
    if (configKey.contains("12")) idx = 2;
    else if (configKey.contains("6")) idx = 1;

    CfgPara* cfg = CfgPara::GetInstance();
    if (!cfg) return;

    cfg->LoadModoeCfg(idx);

    cfg->uiNumPixel = cfg->cameraEndPixel;
    axisX->setRange(0, cfg->cameraEndPixel);
}

void MainOCTAcquire::onAcqStarted()
{
    if (!cfgSet(true))
    {
        return;
    }

    // 非阻塞延时  
    QTimer::singleShot(200, this, [this]() {

        //开启Acq 都开启pre
        // 检查流程控制标志BIT2是否设置  
        //if ((m_robotSettingInfo->FlowCtrlFlag & (1U << 2)) != 0)  // BIT2对应的位置  
        //{
        //	// 启动OCT预览  
        //	//on_btOCTPreview_clicked(); 
  //          m_octSysCtrl->StartPreview();
  //      }
        m_octSysCtrl->StartPreview();
        m_robotSysCtrl->Acq();
        });
}


void MainOCTAcquire::on_btDAQReset_clicked()
{
    m_octSettinfo->m_isResetDAQBoard = true;
}

void MainOCTAcquire::on_collectCancel_clicked()
{
    m_octSettinfo->m_isCollectCancel = true;
}

void MainOCTAcquire::on_btOCTPreview_toggle(bool isChecked)
{
    if (isChecked)
    {
        m_octSysCtrl->StartPreview();
    }
    else
    {
        m_octSysCtrl->StopPreview();
    }

}

void MainOCTAcquire::on_btOCTCapture_toggle(bool isChecked)
{
    m_octSettinfo->isStartCapture = isChecked;
    m_octSettinfo->s_acqCaptureIndex = 0;
}

void MainOCTAcquire::on_btOCTAcquire_clicked()
{
    bool acquiring = (m_octSysCtrl->m_acqState != m_octSysCtrl->ACQ_STATE_IDLE);
    // 避免采集过程中再次触发
    if (!cfgSet(true) || acquiring)
    {
        return;
    }
    handleAutoCropMode();
    //EnfaceAcqParams para;
    //para.index=0;
    //para.scanmode= ACQ_ENFACE_SM;
    //m_octSysCtrl->StartEnfaceOCTAcquire(&para);
    m_octSysCtrl->StartAcquire();
}

void MainOCTAcquire::on_btOCTLight_toggled(bool checked)
{
    if (!m_robotSysCtrl || !m_robotSysCtrl->m_robotic)
    {
        return;
    }

    // 根据按钮状态设置末端数字输出
    // checked = true: 设置为1（开启光源）
    // checked = false: 设置为0（关闭光源）
    int nVal = checked ? 1 : 0;
    //HRIF_SetBoxCO(int state)
    //int nRet = m_robotSysCtrl->m_robotic->SetEndDO(4,nVal);
    int nRet = m_robotSysCtrl->m_robotic->SetBoxCO(4, nVal);
    if (nRet != 0)
    {
        // 设置失败，恢复按钮状态
        ui.btOCTLight->blockSignals(true);
        ui.btOCTLight->setChecked(!checked);
        ui.btOCTLight->blockSignals(false);
        
        QMessageBox::warning(this, QStringLiteral("错误"), 
                           QStringLiteral("设置光源状态失败！"));
    }
}

RobotWidgets* MainOCTAcquire::getRobotWidgets()
{
    return ui.widgetRobotCtrl;
}

void MainOCTAcquire::initLightState()
{
    if (!m_robotSysCtrl || !m_robotSysCtrl->m_robotic)
    {
        return;
    }

    // 读取末端数字输出状态，假设使用bit 0
    int nVal = 0;
    int nRet = m_robotSysCtrl->m_robotic->ReadEndDO(0, nVal);
    
    if (nRet == 0)
    {
        // 根据读取的状态设置按钮
        ui.btOCTLight->blockSignals(true);
        ui.btOCTLight->setChecked(nVal == 1);
        ui.btOCTLight->blockSignals(false);
    }
}

bool MainOCTAcquire::cfgSet(bool bAcq)
{
    // 获取左右眼状态  
    QRadioButton* radioBtn_rbtIsLeft = ui.widgetRobotCtrl->findChild<QRadioButton*>("radioBtn_rbtIsLeft");
    if (radioBtn_rbtIsLeft) {
        m_robotSettingInfo->IsLefeEyeCheck = radioBtn_rbtIsLeft->isChecked();
    }

    // 获取样本编号和索引  
    QLineEdit* lineEditSampleCode = ui.widgetRobotCtrl->findChild<QLineEdit*>("tbNumberCode");
    QLineEdit* spinBoxSampleIndex = ui.widgetRobotCtrl->findChild<QLineEdit*>("txtBoxSampleIndex");

    if (lineEditSampleCode && spinBoxSampleIndex) {
        m_robotSettingInfo->SampleCode = lineEditSampleCode->text().toStdString();
        m_robotSettingInfo->SampleIndex = spinBoxSampleIndex->text().toUInt();

        m_octSettinfo->SampleName = m_robotSettingInfo->SampleCode;
        m_octSettinfo->SampleIndex = m_robotSettingInfo->SampleIndex;

    }

    RobotWidgets* widget = getRobotWidgets();
    if (widget)
    {
        m_robotSettingInfo->requiredAngle_pupil[0] = widget->getRequireAngleX();
        m_robotSettingInfo->requiredAngle_pupil[1] = widget->getRequireAngleY();
        m_octSysCtrl->mode_id = widget->getCurrentExamItemId();
        m_octSysCtrl->IsLefeEyeCheck = m_robotSettingInfo->IsLefeEyeCheck;
        m_octSysCtrl->is_fixed = getRobotWidgets()->isFixationScanChecked();
        if (bAcq)
        {
            AcquirePara::GetInstance()->mode_id = widget->getCurrentExamItemId();
            AcquirePara::GetInstance()->IsLefeEyeCheck = m_robotSettingInfo->IsLefeEyeCheck;
        }
        
    }
    // 设置屈光类型相关的OCT控制器初始位置  
    QRadioButton* rbAL_N = ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_N");
    QRadioButton* rbAL_M = ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_M");
    QRadioButton* rbAL_W = ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_W");
    QRadioButton* rbAL_Inf = ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_Inf");
    QRadioButton* rbAL_Un = ui.widgetRobotCtrl->findChild<QRadioButton*>("rbAL_Un");

    if (rbAL_N && rbAL_N->isChecked()) {
        // 正常  
        m_octSysCtrl->DiopterSet(1);
    }
    else if (rbAL_M && rbAL_M->isChecked()) {
        // 近视  
        m_octSysCtrl->DiopterSet(2);
    }
    else if (rbAL_W && rbAL_W->isChecked()) {
        // 弱视  
        m_octSysCtrl->DiopterSet(3);
    }
    else if (rbAL_Inf && rbAL_Inf->isChecked()) {
        // 幼儿
        m_octSysCtrl->DiopterSet(4);
    }
    else if (rbAL_Un && rbAL_Un->isChecked()) {
        //未知度数
        m_octSysCtrl->DiopterSet(5);
    }


    return true;

}

//画曲线
void MainOCTAcquire::DrawSpLineSeries()
{
#if 0
    //1、创建视图
    //2.创建图表
    QChart* chart = new QChart();
    chart->setAutoFillBackground(false);
    //将图表设置给图表视图
    ui.SpLineView->setChart(chart);

    chart->setBackgroundBrush(QBrush(QColor(55, 55, 55, 200)));
    chart->setMargins(QMargins(0, 0, 0, 0));
    //设置标题
    //chart->setTitle("折线图");
    //chart->legend()->show(); //显示和隐藏图例（默认显示）
    //chart->legend()->setAlignment(Qt::AlignRight); //图例居右显示
    chart->legend()->setVisible(false);

    //添加曲线系列
    m_RawDataSpline = new QSplineSeries(this);
    m_RawDataSpline->setColor(QColor(255, 0, 0)); //设置系列的颜色
    //给曲线系列添加点

    m_RawDataSpline->setUseOpenGL(true);
    //把系列添加到QChart中
    chart->addSeries(m_RawDataSpline);

    //添加完系列之后创建默认的坐标轴,一定要在addSeries之后才能调用
    chart->createDefaultAxes();

    ////获取x轴，就是水平的那一条轴，并设置一些属性
    QValueAxis* axisX = (QValueAxis*)chart->axes(Qt::Horizontal).at(0);
    axisX->setRange(0, 4095); //设置范围
    axisX->setTickCount(5);
    axisX->setMinorTickCount(3);           //设置两个主刻度之间的次刻度的个数
    axisX->setLabelFormat("%i");
    //获取y轴，就竖直的那一条轴，并设置一些属性
    auto axisY = (QValueAxis*)chart->axes(Qt::Vertical).at(0);
    axisY->setRange(0, 0x7fff); //设置范围 0x7fff
    axisY->setTickCount(6);
    axisY->setMinorTickCount(3);           //设置两个主刻度之间的次刻度的个数
    axisY->setLabelFormat("%i");
    //axisY->setVisible(false);
    //把轴附加到系列
    //m_RawDataSpline->attachAxis(axisX);
    //dm_RawDataSpline->attachAxis(axisY);
#endif

    QColor lineColor;
    lineColor.setRgb(118, 120, 129);
    QPen LinePen;
    LinePen.setColor(lineColor);
    LinePen.setWidth(2);

    QColor GridColor;
    GridColor.setRgb(80, 80, 80, 125);
    QPen GridPen;
    GridPen.setColor(GridColor);
    GridPen.setStyle(Qt::DashLine);
    GridPen.setWidth(1);

    // 创建图表
    QChart* chart = new QChart();
    chart->setBackgroundBrush(QColor(20, 20, 20));
    chart->setTitleBrush(QBrush(lineColor));
    chart->setMargins(QMargins(8, 0, 0, 0));
    chart->legend()->setVisible(false);

    ui.SpLineView->setChart(chart);
    ui.SpLineView->setRenderHint(QPainter::Antialiasing);

    m_RawDataSpline = new QSplineSeries(this);
    m_RawDataSpline->setColor(QColor(255, 255, 0));
    m_RawDataSpline->setUseOpenGL(true);
    chart->addSeries(m_RawDataSpline);

    // 设置X轴
    axisX = new QValueAxis;
    axisX->setRange(0, 4095);
    axisX->setTickCount(5);
    axisX->setLabelFormat("%i");
    axisX->setLabelsBrush(lineColor);
    axisX->setLinePen(LinePen);
    axisX->setLinePenColor(lineColor);
    axisX->setGridLinePen(GridPen);
    axisX->setGridLineColor(GridColor);
    axisX->setLabelsVisible(false);


    // 设置Y轴
    QValueAxis* axisY = new QValueAxis;
    axisY->setRange(-32768, 32767);//32768   16383
    axisY->setTickCount(6);
    axisY->setLabelFormat("%i");
    axisY->setLabelsBrush(lineColor);
    axisY->setLinePen(LinePen);
    axisY->setLinePenColor(lineColor);
    axisY->setGridLinePen(GridPen);
    axisY->setGridLineColor(GridColor);
    axisY->setLabelsVisible(false);

    // 将坐标轴添加到图表
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    m_RawDataSpline->attachAxis(axisX);
    m_RawDataSpline->attachAxis(axisY);


}

//画曲线
void MainOCTAcquire::DrawEysSeries()
{
#if 0
    //1、创建视图
    //2.创建图表
    QChart* chart = new QChart();

    chart->setBackgroundBrush(QBrush(QColor(55, 55, 55, 200)));

    //将图表设置给图表视图
    ui.chartEye->setChart(chart);

    chart->setMargins(QMargins(0, 0, 0, 0));
    //设置标题
    //chart->setTitle("折线图");
    //chart->legend()->show(); //显示和隐藏图例（默认显示）
    //chart->legend()->setAlignment(Qt::AlignRight); //图例居右显示
    chart->legend()->setVisible(false);

    //添加曲线系列
    m_EyeDataSpline = new QSplineSeries(this);
    m_EyeDataSpline->setColor(QColor(255, 0, 0)); //设置系列的颜色
    //给曲线系列添加点

    m_EyeDataSpline->setUseOpenGL(true);
    //把系列添加到QChart中
    chart->addSeries(m_EyeDataSpline);

    //添加完系列之后创建默认的坐标轴,一定要在addSeries之后才能调用
    chart->createDefaultAxes();

    ////获取x轴，就是水平的那一条轴，并设置一些属性
    QValueAxis* axisX = (QValueAxis*)chart->axes(Qt::Horizontal).at(0);
    axisX->setRange(0, 60); //设置范围
    axisX->setTickCount(5);

    axisX->setLabelFormat("%i");
    //获取y轴，就竖直的那一条轴，并设置一些属性
    auto axisY = (QValueAxis*)chart->axes(Qt::Vertical).at(0);
    axisY->setRange(-20, 20); //设置范围 0x7fff
    axisY->setTickCount(6);
    //axisY->setMinorTickCount(3);           //设置两个主刻度之间的次刻度的个数
    axisY->setLabelFormat("%i");
    //axisY->setVisible(false);
    //把轴附加到系列
    //m_RawDataSpline->attachAxis(axisX);
    //dm_RawDataSpline->attachAxis(axisY);
#endif
    //QColor lineColor;
    //lineColor.setRgb(118, 120, 129);
    //QPen LinePen;
    //LinePen.setColor(lineColor);
    //LinePen.setWidth(2);

    //QColor GridColor;
    //GridColor.setRgb(80, 80, 80, 125);
    //QPen GridPen;
    //GridPen.setColor(GridColor);
    //GridPen.setStyle(Qt::DashLine);
    //GridPen.setWidth(1);

    //// 创建图表
    //QChart* chart = new QChart();
    //chart->setBackgroundBrush(QColor(20, 20, 20));       
    //chart->setTitleBrush(QBrush(lineColor));    
    //chart->setMargins(QMargins(0, 0, 0, 0));
    //chart->legend()->setVisible(false);

    //ui.chartEye->setChart(chart);
    //ui.chartEye->setRenderHint(QPainter::Antialiasing); 

    //m_EyeDataSpline = new QSplineSeries(this);
    //m_EyeDataSpline->setColor(QColor(255, 255, 0));
    //m_EyeDataSpline->setUseOpenGL(true);
    //chart->addSeries(m_EyeDataSpline);

    //// 设置X轴
    //QValueAxis* axisX = new QValueAxis;
    //axisX->setRange(0,60); 
    //axisX->setTickCount(5);       
    //axisX->setLabelFormat("%i");                                                                                    
    //axisX->setLabelsBrush(lineColor); 
    //axisX->setLinePen(LinePen);
    //axisX->setLinePenColor(lineColor);    
    //axisX->setGridLinePen(GridPen);
    //axisX->setGridLineColor(GridColor);
    //// 设置Y轴
    //QValueAxis* axisY = new QValueAxis;
    //axisY->setRange(-20, 20);  
    //axisY->setTickCount(4);       
    //axisY->setLabelFormat("%i");                                                                                    
    //axisY->setLabelsBrush(lineColor); 
    //axisY->setLinePen(LinePen);
    //axisY->setLinePenColor(lineColor);
    //axisY->setGridLinePen(GridPen);
    //axisY->setGridLineColor(GridColor);

    //// 将坐标轴添加到图表
    //chart->addAxis(axisX, Qt::AlignBottom);
    //chart->addAxis(axisY, Qt::AlignLeft);

    //m_EyeDataSpline->attachAxis(axisX);
    //m_EyeDataSpline->attachAxis(axisY);

    QColor lineColor(118, 120, 129);

    QPen LinePen(lineColor, 2);
    QPen GridPen(QColor(80, 80, 80, 125), 1, Qt::DashLine);

    QChart* chart = new QChart();
    chart->setBackgroundBrush(QColor(20, 20, 20));
    chart->setTitleBrush(QBrush(lineColor));
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->legend()->setVisible(false);

    // 建两条曲线
    m_xDirSpline = new QSplineSeries(this);
    //m_xDirSpline->setName("X方向");
    m_xDirSpline->setColor(QColor(252, 91, 21)); // 黄色
    m_xDirSpline->setUseOpenGL(true);

    m_yDirSpline = new QSplineSeries(this);
    //m_yDirSpline->setName("Y方向");
    m_yDirSpline->setColor(QColor(45, 153, 161)); // 青色
    m_yDirSpline->setUseOpenGL(true);

    chart->addSeries(m_xDirSpline);
    chart->addSeries(m_yDirSpline);

    QFont font;
    font.setPointSize(8); // 刻度字号

    QValueAxis* axisX = new QValueAxis;
    axisX->setRange(0, 60);                // 最近60帧
    axisX->setTickCount(5);
    axisX->setLabelFormat("%i");
    axisX->setLabelsBrush(lineColor);
    axisX->setLinePen(LinePen);
    axisX->setGridLinePen(GridPen);
    axisX->setLabelsFont(font);
    QValueAxis* axisY = new QValueAxis;
    axisY->setRange(-20, 20);
    axisY->setTickCount(5);
    axisY->setLabelFormat("%i");
    axisY->setLabelsBrush(lineColor);
    axisY->setLinePen(LinePen);
    axisY->setGridLinePen(GridPen);
    axisY->setLabelsFont(font);

    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);

    m_xDirSpline->attachAxis(axisX);
    m_xDirSpline->attachAxis(axisY);
    m_yDirSpline->attachAxis(axisX);
    m_yDirSpline->attachAxis(axisY);

    ui.chartEye->setChart(chart);
    ui.chartEye->setRenderHint(QPainter::Antialiasing);
}

void MainOCTAcquire::SetFLowCtrl()
{
    map<int, QString> mapFlag;
    mapFlag.insert(pair<int, QString>(0, QStringLiteral("注视角度判断")));
    mapFlag.insert(pair<int, QString>(1, QStringLiteral("同步OCT对焦")));
    mapFlag.insert(pair<int, QString>(2, QStringLiteral("同步OCT采集")));
    mapFlag.insert(pair<int, QString>(3, QStringLiteral("OCT采集后复位")));
    mapFlag.insert(pair<int, QString>(6, QStringLiteral("失败后重采OCT")));
    mapFlag.insert(pair<int, QString>(8, QStringLiteral("固视灯自动调节")));
    mapFlag.insert(pair<int, QString>(9, QStringLiteral("注视角度跟踪")));

    QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    sizePolicy.setHorizontalStretch(0);
    sizePolicy.setVerticalStretch(0);

    for (auto it = mapFlag.begin(); it != mapFlag.end(); it++)
    {
        QCheckBox* ch = new QCheckBox(this);
        ch->setStyleSheet( // 使能状态样式
            "QCheckBox{color:#f0f0f0;}"
            "QCheckBox::indicator{width: 24px;height: 24px;image: url(:/logo/resource/CheckBoxUnChecked.png);}"
            "QCheckBox::indicator:checked{width: 24px;height: 24px;image: url(:/logo/resource/CheckBoxChecked.png);}"

            // 失能状态样式
            "QCheckBox:disabled{color:#808080;}"
            "QCheckBox::indicator:disabled{width: 24px;height: 24px;image: url(:/logo/resource/DisableCheckBoxUnChecked.png);}"
            "QCheckBox::indicator:checked:disabled{width: 24px;height: 24px;image: url(:/logo/resource/DisableCheckBoxChecked.png);}"
        );
        ch->setText(it->second);
        ch->setProperty("flag", it->first);
        ch->setChecked(((m_robotSettingInfo->FlowCtrlFlag >> it->first) & 0x1) == 1);
        sizePolicy.setHeightForWidth(ch->sizePolicy().hasHeightForWidth());
        ch->setSizePolicy(sizePolicy);
        ui.verticalLayoutFlowCtrl->addWidget(ch);

        connect(ch, &QCheckBox::clicked, this, &MainOCTAcquire::onFlowCtrlClick);
    }
}

void MainOCTAcquire::onFlowCtrlClick()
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
        m_robotSettingInfo->FlowCtrlFlag |= (1U << bitPosition);
    }
    else {
        m_robotSettingInfo->FlowCtrlFlag &= ~(1U << bitPosition);
    }
}
void MainOCTAcquire::showMsgInfo(QString  msg)
{
    m_strMsg = msg + "/n";
}
void MainOCTAcquire::ArmMove()
{
    showMsgInfo("arm move start.");
    enableBtAllArmStatus(false);
    if (m_RamMoveType != ARM_MOVE_TYPE_NONE)
    {
        if (m_RamMoveType == MainOCTAcquire::ARM_MOVE_TYPE_REF) {
            m_octSysCtrl->DoRefArmAdjust();
        }
        else if (m_RamMoveType == MainOCTAcquire::ARM_MOVE_TYPE_SAMP) {
            m_octSysCtrl->DoMotorAdjust();
        }
        else if (m_RamMoveType == MainOCTAcquire::ARM_MOVE_TYPE_All) {
            m_octSysCtrl->DoAutoFocusAdjust();
        }
        else if (m_RamMoveType == MainOCTAcquire::ARM_MOVE_TYPE_MANUAL) {
            m_octSysCtrl->DoDualArmlAdjust(m_RefArmMoveShouldPos, m_SampArmMoveShouldPos);
        }
        else if (m_RamMoveType == MainOCTAcquire::ARM_MOVE_TYPE_ADJUST) {
            m_octSysCtrl->DoAutoRefArmAdjust();
        }
        m_RamMoveType = ARM_MOVE_TYPE_NONE;
    }


    int flag = 0;
    int CurPos = 0;
    int ShoudPos = 0;
    do {
        flag = 0;

        if (m_RefArmMoveShouldState)
        {
            ShoudPos = m_RefArmMoveShouldPos;
            CurPos = m_octSysCtrl->m_comRefArm->GetCurPos();
            if (CurPos != ShoudPos)//
            {
                do
                {
                    if (m_octSysCtrl->m_comRefArm->GotoAbsPos(ShoudPos, 1) != 0) break;
                    ShoudPos = m_RefArmMoveShouldPos;
                    CurPos = m_octSysCtrl->m_comRefArm->GetCurPos();
                } while (CurPos != ShoudPos);//运动过程有位置更新
            }
            else
            {
                flag += 1;
            }
            m_RefArmMoveShouldState = false;
        }
        else
        {
            flag += 1;
        }

        if (m_SampArmMoveShouldState)
        {
            ShoudPos = m_SampArmMoveShouldPos;
            CurPos = m_octSysCtrl->m_comPolarizerA->GetCurPos();
            if (CurPos != ShoudPos)
            {
                do
                {
                    if (0 != m_octSysCtrl->m_comPolarizerA->GotoAbsPos(ShoudPos, 1)) break;
                    ShoudPos = m_SampArmMoveShouldPos;
                    CurPos = m_octSysCtrl->m_comPolarizerA->GetCurPos();
                } while (CurPos != ShoudPos);//运动过程有位置更新
            }
            else
            {
                flag += 1;
            }
            m_SampArmMoveShouldState = false;
        }
        else
        {
            flag += 1;
        }
    } while (flag != 2);   //保证两个轴都没有运动需求

    enableBtAllArmStatus(true);
    showMsgInfo("arm move end.");

}
void MainOCTAcquire::on_btRef_clicked() {

    if (!m_ArmMoveThread->isRunning())
    {
        m_RamMoveType = ARM_MOVE_TYPE_REF;
        m_ArmMoveThread->start();
    }
}
void MainOCTAcquire::on_btSamp_clicked() {
    if (!m_ArmMoveThread->isRunning())
    {
        m_RamMoveType = ARM_MOVE_TYPE_SAMP;
        m_ArmMoveThread->start();
    }
}
void MainOCTAcquire::on_btAllArm_clicked() {
    if (!m_ArmMoveThread->isRunning())
    {
        //// 注意随访时点击自动对焦会失去一键采集时随访对焦的功能
        //CfgPara::GetInstance()->setFollow(false);
        m_RamMoveType = ARM_MOVE_TYPE_All;
        m_ArmMoveThread->start();
    }
}
void MainOCTAcquire::onShowPupilCap() {
    static bool falg = false;
    falg = !falg;
    if (falg)
    {
        QImageLable::drawTextDef info;
        info.str = "Capturing images from multi-view cameras!";
        ui.widgetViewPupil->SetDrawText(0, info);
        m_robotSettingInfo->CaptureCons |= 3;
    }
    else
    {
        ui.widgetViewPupil->delDrawText(0);
        m_robotSettingInfo->CaptureCons = 0;
    }
}
void MainOCTAcquire::on_pbtAddRef_clicked() {
    if (!m_ArmMoveThread->isRunning())
    {
        if (ui.hSRefArm->value() + 1600 * 2 <= ui.hSRefArm->maximum())
        {
            m_RefArmMoveShouldPos = ui.hSRefArm->value() + 1600 * 2;
            m_ArmMoveThread->start();
        }
        m_RefArmMoveShouldState = true;
    }
}
void MainOCTAcquire::on_pbtSubRef_clicked() {
    if (!m_ArmMoveThread->isRunning())
    {
        if (ui.hSRefArm->value() - 1600 * 2 >= ui.hSRefArm->minimum())
        {
            m_RefArmMoveShouldPos = ui.hSRefArm->value() - 1600 * 2;
            m_ArmMoveThread->start();
        }
        m_RefArmMoveShouldState = true;
    }
}
void MainOCTAcquire::on_pbtAddSamp_clicked() {
    // 液体透镜控制器值增加 (步长为1.0，对应滑块值1000)
    if (m_octSysCtrl->m_lensCtrl) {
        float currentValue = m_octSysCtrl->m_lensCtrl->GetCurrentValue();
        float newValue = currentValue + 1.0f;
        m_octSysCtrl->m_lensCtrl->SetCurrentValue(newValue);
        emit lensValueChanged();
    }
}
void MainOCTAcquire::on_pbtSubSamp_clicked() {
    // 液体透镜控制器值减少 (步长为1.0，对应滑块值1000)
    if (m_octSysCtrl->m_lensCtrl) {
        float currentValue = m_octSysCtrl->m_lensCtrl->GetCurrentValue();
        float newValue = currentValue - 1.0f;
        m_octSysCtrl->m_lensCtrl->SetCurrentValue(newValue);
        emit lensValueChanged();
    }
}

void MainOCTAcquire::baseLabelDoubleClick()
{
    //if(!CfgPara::GetInstance()->isEnfaceBigEnabled()){
    //    std::cout<<"PLS Enable Enface Acq first."<<std::endl;
    //    return ;
    //}
    //else
    {
        m_octSettinfo->enface_double_click_event = 1;
        if (m_octSysCtrl->m_enfaceAcqStatus != EnfaceAcq_Doing) {
            if (ControlFlow::m_robotState == systemState::prePos) {
                m_robotSysCtrl->m_ctrlFlow->startEnfaceAccquireCtrlFlow();
            }
            else {                
                if (ControlFlow::m_robotState == exactPos) {
                    m_robotSysCtrl->m_ctrlFlow->ChangeRobotState(enfactAcq, 0);
                }
            }
        }
        else {
            std::cout << "enface already runninig,Wait task end and try again" << std::endl;
        }    
    }

}

void MainOCTAcquire::on_hSSampArm_valueChanged(int value) {
    // 当滑块值改变时，同步更新液体透镜控制器
    if (m_octSysCtrl->m_lensCtrl) {
        float lensValue = value / 1000.00f;
        m_octSysCtrl->m_lensCtrl->SetCurrentValue(lensValue);
        emit lensValueChanged();
    }
}

// 鼠标右键长按：参考臂增加
void MainOCTAcquire::onMouseRefArmIncrease()
{
    std::thread([this]() {
        this->m_comRefArm->StartContinueMove(1);
    }).detach();
}

// 鼠标左键长按：参考臂减少
void MainOCTAcquire::onMouseRefArmDecrease()
{
    std::thread([this]() {
        this->m_comRefArm->StartContinueMove(-1);
    }).detach();
}

// 滚轮向上：样品臂增加
void MainOCTAcquire::onWheelSampArmIncrease()
{
    if (m_octSysCtrl->m_lensCtrl) {
        m_octSysCtrl->m_lensCtrl->StartContinueAdjust(1);
    }
}

// 滚轮向下：样品臂减少
void MainOCTAcquire::onWheelSampArmDecrease()
{
    if (m_octSysCtrl->m_lensCtrl) {
        m_octSysCtrl->m_lensCtrl->StartContinueAdjust(-1);
    }
}

void ArmMoveThread::run()
{

    m_octSysCtrl->ArmMove();
}

void MainOCTAcquire::onAcquireFinished(std::string currentPath)
{
    RobotWidgets* widget = getRobotWidgets();
    if (!widget) return;
    AcquirePara::GetInstance()->currentExamId;
    QString patientId = widget->getPatientId();
    QString name = widget->getPatientName();
    QString sampleIndex = widget->getSampleIndex();
    int gender = widget->getGender();
    int age = widget->getAge();

    // 检查序号加一
    int idx = sampleIndex.toInt();
    ++idx;
    QString newSampleIndex = QString("%1").arg(idx, 3, 10, QLatin1Char('0'));
    int curExamId = widget->getCurrentExamId();
    widget->setPatientInfo(curExamId, patientId, name, newSampleIndex, gender, age);
    //int curExamItemId = widget->getCurrentExamItemId();
    //const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    ExamRecord rec;
    rec.mode_id = AcquirePara::GetInstance()->mode_id;
    rec.exam_id = AcquirePara::GetInstance()->currentExamId;
    rec.exam_time = QDateTime::currentDateTime();
    // 0=左眼, 1=右眼
    rec.eye_type = AcquirePara::GetInstance()->IsLefeEyeCheck ? 0 : 1;
    // 采集完成后的路径
    rec.original_file_path = QString::fromStdString(currentPath);
    // 默认0
    rec.quality_score = 0;

    // 是否固定（依据RobotWidgets勾选状态）
    rec.is_fixed = AcquirePara::GetInstance()->is_fixed;

    // 检查序号
    rec.record_index = AcquirePara::GetInstance()->sampleIndex;
    rec.offset_x = m_octSettinfo->m_scanPicOffsetInfo.at(0);
    rec.offset_y = m_octSettinfo->m_scanPicOffsetInfo.at(1);
    rec.angle_of_rotation = m_octSettinfo->m_scanPicOffsetInfo.at(2);
    if (ExamRecordManager::GetInstance()->addRecord(rec))
    {
        qCritical() << "插入检测记录成功";
    }
    else {
        qCritical() << "插入检测记录失败";
    }
    // ---------------- 添加InstrumentDynamicInfo -------------------
    InstrumentDynamicInfo dinfo;
    dinfo.record_id = rec.record_id;  // 一定要插入ExamRecord后才能获取到ID

    // 引导角度（从UI获取）
    dinfo.Guid_fixation_angleX = widget->getFixationAngleX();
    dinfo.Guid_fixation_angleY = widget->getFixationAngleY();
    // 期望角度（从SettingInfo获取OCT拍摄参数）- 转换为度数
    dinfo.Expectation_angleX = (SettingInfo::GetInstance()->gaze_Y / 14.546 - 16) * 1.75;
    dinfo.Expectation_angleY = (SettingInfo::GetInstance()->gaze_X / 14.546 - 16) * 1.75;
    dinfo.reference_position = ui.edRefCurPos->text();
    dinfo.sample_position = ui.edSampCurPos->text();
    // 电压信息
    dinfo.voltage_a = ExamItemManager::GetInstance()->getExamItemById(rec.mode_id)->x_range_v;
    dinfo.voltage_b = ExamItemManager::GetInstance()->getExamItemById(rec.mode_id)->y_range_v;
    // 记录扫描深度
    dinfo.Scan_depth = m_currentConfigKey;
    bool infoOk = InstrumentDynamicInfoManager::GetInstance()->addInfo(dinfo);
    if (infoOk)
    {
        qCritical() << "插入仪器动态信息成功";
        InstrumentDynamicInfoManager::GetInstance()->reloadFromDB();
    }
    else
    {
        qCritical() << "插入仪器动态信息失败";
    }


    emit updatePatientUi(curExamId);
}

void MainOCTAcquire::onAcquireRetested(std::string currentPath)
{
    RobotWidgets* widget = getRobotWidgets();
    if (!widget) return;

    QString patientId = widget->getPatientId();
    QString name = widget->getPatientName();
    QString sampleIndex = widget->getSampleIndex();
    int gender = widget->getGender();
    int age = widget->getAge();

    int curExamId = widget->getCurrentExamId();
    int curExamItemId = widget->getCurrentExamItemId();
    int recordIndex = sampleIndex.toInt();
    // 检查序号加一
    int idx = sampleIndex.toInt();
    ++idx;
    QString newSampleIndex = QString("%1").arg(idx, 3, 10, QLatin1Char('0'));
    widget->setPatientInfo(curExamId, patientId, name, newSampleIndex, gender, age);
    // 通过exam_id和record_index找到现有记录
    const ExamRecord* existingRecord = ExamRecordManager::GetInstance()->getRecordByExamIdAndIndex(curExamId, recordIndex);
    if (!existingRecord) {
        qCritical() << "重测时未找到原有记录，exam_id:" << curExamId << ", record_index:" << recordIndex;
        return;
    }

    // 创建更新的记录，保持原有的record_id
    ExamRecord updatedRec = *existingRecord;  // 复制原有记录

    // 更新需要变更的字段
    updatedRec.exam_time = QDateTime::currentDateTime();
    updatedRec.eye_type = widget->isLeftEyeChecked() ? 0
        : widget->isRightEyeChecked() ? 1
        : 0;
    updatedRec.original_file_path = QString::fromStdString(currentPath);
    updatedRec.quality_score = 0;  // 重置质控评分
    // 是否固定（依据RobotWidgets勾选状态）
    updatedRec.is_fixed = widget->isFixationScanChecked() ? 1 : 0;
    updatedRec.record_index = sampleIndex.toInt();
    updatedRec.offset_x = m_octSettinfo->m_scanPicOffsetInfo.at(0);
    updatedRec.offset_y = m_octSettinfo->m_scanPicOffsetInfo.at(1);
    updatedRec.angle_of_rotation = m_octSettinfo->m_scanPicOffsetInfo.at(2);

    // 更新数据库中的记录
    if (ExamRecordManager::GetInstance()->updateRecord(updatedRec)) {
        qCritical() << "重测更新检测记录成功";
    }
    else {
        qCritical() << "重测更新检测记录失败";
    }

    // 更新InstrumentDynamicInfo
    InstrumentDynamicInfo dinfo;
    dinfo.record_id = updatedRec.record_id;  // 使用原有的record_id

    // 引导角度（从UI获取）
    dinfo.Guid_fixation_angleX = widget->getFixationAngleX();
    dinfo.Guid_fixation_angleY = widget->getFixationAngleY();
    // 期望角度（从SettingInfo获取OCT拍摄参数）- 转换为度数
    dinfo.Expectation_angleX = (SettingInfo::GetInstance()->gaze_Y / 14.546 - 16) * 1.75;
    dinfo.Expectation_angleY = (SettingInfo::GetInstance()->gaze_X / 14.546 - 16) * 1.75;
    dinfo.reference_position = ui.edRefCurPos->text();
    dinfo.sample_position = ui.edSampCurPos->text();
    // 电压信息
    dinfo.voltage_a = ExamItemManager::GetInstance()->getExamItemById(updatedRec.mode_id)->x_range_v;
    dinfo.voltage_b = ExamItemManager::GetInstance()->getExamItemById(updatedRec.mode_id)->y_range_v;
    // 记录扫描深度
    dinfo.Scan_depth = m_currentConfigKey;
    bool infoOk = InstrumentDynamicInfoManager::GetInstance()->updateInfoByRecordId(updatedRec.record_id, dinfo);
    if (infoOk) {
        qCritical() << "重测更新仪器动态信息成功";
        InstrumentDynamicInfoManager::GetInstance()->reloadFromDB();
    }
    else {
        qCritical() << "重测更新仪器动态信息失败";
    }

    emit updatePatientUi(curExamId);
}

void MainOCTAcquire::onSnapCaptured(std::string currentPath)
{
    RobotWidgets* widget = getRobotWidgets();
    if (!widget) return;

    QString patientId = widget->getPatientId();
    QString name = widget->getPatientName();
    QString sampleIndex = widget->getSampleIndex();
    int gender = widget->getGender();
    int age = widget->getAge();

    int curExamId = widget->getCurrentExamId();
    int curExamItemId = widget->getCurrentExamItemId();

    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    ExamRecord rec;
    rec.mode_id = item->exam_item_id;
    rec.exam_id = curExamId;
    rec.exam_time = QDateTime::currentDateTime();

    // 0=左眼, 1=右眼
    rec.eye_type = widget->isLeftEyeChecked() ? 0
        : widget->isRightEyeChecked() ? 1
        : 0;

    // 抓拍完成后的路径
    rec.original_file_path = QString::fromStdString(currentPath);
    rec.quality_score = 0;
    // 是否固定（依据RobotWidgets勾选状态）
    rec.is_fixed = widget->isFixationScanChecked() ? 1 : 0;
    rec.record_index = sampleIndex.toInt();
    int currentExamId = CurContext::GetInstance()->curExamReportID();
int currentRecordIndex = m_octSettinfo->SampleIndex;

// 检查是否已存在相同的记录
bool isRetest = ExamRecordManager::GetInstance()->hasRecordByExamIdAndIndex(currentExamId, currentRecordIndex);
    if (isRetest)
    {
        return;
    }
    if (ExamRecordManager::GetInstance()->addRecord(rec))
    {
        qCritical() << "插入抓拍检测记录成功";

        // 序号加一（抓拍也需要递增序号）
        int idx = sampleIndex.toInt();
        /*++idx;*/
        QString newSampleIndex = QString("%1").arg(idx, 3, 10, QLatin1Char('0'));
        widget->setPatientInfo(curExamId, patientId, name, newSampleIndex, gender, age);
    }
    else
    {
        qCritical() << "插入抓拍检测记录失败";
    }

    // 添加InstrumentDynamicInfo
    InstrumentDynamicInfo dinfo;
    dinfo.record_id = rec.record_id;
    // 引导角度（从UI获取）
    dinfo.Guid_fixation_angleX = widget->getFixationAngleX();
    dinfo.Guid_fixation_angleY = widget->getFixationAngleY();
    // 期望角度（从SettingInfo获取OCT拍摄参数）- 转换为度数
    dinfo.Expectation_angleX = (SettingInfo::GetInstance()->gaze_Y / 14.546 - 16) * 1.75;
    dinfo.Expectation_angleY = (SettingInfo::GetInstance()->gaze_X / 14.546 - 16) * 1.75;
    dinfo.reference_position = ui.edRefCurPos->text();
    dinfo.sample_position = ui.edSampCurPos->text();
    dinfo.voltage_a = ExamItemManager::GetInstance()->getExamItemById(rec.mode_id)->x_range_v;
    dinfo.voltage_b = ExamItemManager::GetInstance()->getExamItemById(rec.mode_id)->y_range_v;
    // 记录扫描深度
    dinfo.Scan_depth = m_currentConfigKey;
    bool infoOk = InstrumentDynamicInfoManager::GetInstance()->addInfo(dinfo);
    if (infoOk)
    {
        qCritical() << "插入抓拍仪器动态信息成功";
        InstrumentDynamicInfoManager::GetInstance()->reloadFromDB();
    }
    else
    {
        qCritical() << "插入抓拍仪器动态信息失败";
    }

    emit updatePatientUi(curExamId);
}

void MainOCTAcquire::saveSettings()
{
    QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
    settings.beginGroup("MainOCTAcquire");

    RobotWidgets* widget = getRobotWidgets();
    if (widget) {
        settings.setValue("cameraPreview", widget->isCameraPreviewChecked());
        settings.setValue("lightMode", widget->getLightModeId());
        settings.setValue("examMode", widget->getCheckedExamItemId());
        settings.setValue("strengthMode", widget->getStrengthId());
    }
    settings.endGroup();
    saveCurrentSelection(m_currentConfigKey);
}

void MainOCTAcquire::loadSettings()
{
    QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
    settings.beginGroup("MainOCTAcquire");

    RobotWidgets* widget = getRobotWidgets();
    if (widget) {
        widget->setCameraPreviewChecked(settings.value("cameraPreview", false).toBool());
        widget->setLightModeId(settings.value("lightMode", 0).toInt());
        // 只在没有明确业务操作时才从配置文件加载检查项目
        // 按钮跳转、双击跳转、随访跳转都不需要重置检查项目
        if (!CurContext::GetInstance()->curExamItem() && !CfgPara::GetInstance()->isFollow()) {
            widget->setCheckedExamItemId(settings.value("examMode", 0).toInt());
        }
        widget->setStrengthId(settings.value("strengthMode", 0).toInt());

        // 更新固视灯的期望角度显示（从SettingInfo读取）
        if (widget->getFixationLampLabel()) {
            widget->getFixationLampLabel()->updateExpectedGazeFromSettings();
        }

        // 初始化文本框显示期望角度（从SettingInfo转换）
        double expectedAngleX = (SettingInfo::GetInstance()->gaze_Y / 14.546 - 16) * 1.75;
        double expectedAngleY = (SettingInfo::GetInstance()->gaze_X / 14.546 - 16) * 1.75;
        widget->setFixationAngles(expectedAngleX, expectedAngleY);
    }
    settings.endGroup();
    loadLastSelection();
}

void MainOCTAcquire::updateSampleIndexReadOnly()
{
    ui.widgetRobotCtrl->updateSampleIndexReadOnly();
}

void MainOCTAcquire::modelConnect()
{
    // 检查成员对象有效性
    if (!m_octSysCtrl) qWarning() << "chunkConnect: m_octSysCtrl 为空，跳过相关连接";
    if (!m_robotSysCtrl) qWarning() << "chunkConnect: m_robotSysCtrl 为空，跳过相关连接";
    if (!m_octaChunking) qWarning() << "chunkConnect: m_octaChunking 为空，跳过相关连接";
    if (!m_singletLine) qWarning() << "chunkConnect: m_singletLine 为空，跳过相关连接";
    if (!m_radiation) qWarning() << "chunkConnect: m_radiation 为空，跳过相关连接";

    // 分块相关连接
    //RobotWidgets* widget = getRobotWidgets();
    //QPushButton* btSysAcq = widget->getBtSysAcq();
    //QPushButton* btRobInitPos = widget->getBtbtRobInitPos();
    //connect(btSysAcq, &QPushButton::clicked, this, [this]() {
    //    this->chunkResetstate(); //添加一键采集初始化
    //    m_octaChunking->resetCurrentBlock();
    //    m_octaChunking->NotDrag();
    //    m_singletLine->setEditableFalse();
    //    m_radiation->NotDrag();
    //    });
    connect(ui.widgetRobotCtrl, &RobotWidgets::btSysAcqClicked, this, [this]() {
        this->chunkResetstate(); //添加一键采集初始化
        m_octaChunking->resetCurrentBlock();
        //m_octaChunking->NotDrag();
        //m_singletLine->setEditableFalse();
        //m_radiation->NotDrag();
        });
    //connect(widget, &RobotWidgets::configUpdated, this, [this]() {
    //    this->OctaChunking();               // 分块更新
    //    this->syncBackupFrameSize();        // 同步备份帧大小
    //    this->SingletLineShow();            // 线扫显示更新
    //    this->RadiationShow();              // 辐射扫描显示更新
    //    });

    connect(ui.widgetRobotCtrl, &RobotWidgets::configUpdated, this, &MainOCTAcquire::updateCustomWidgetsDisplay);

    connect(m_octSysCtrl, &OCTSystemCtrl::CanDrag, this, [this]() {
        m_octaChunking->CanDrag();
        m_singletLine->setEditableTrue();
        m_radiation->CanDrag();
        });

    connect(m_octSysCtrl, &OCTSystemCtrl::NotDrag, this, [this]() {
        m_octaChunking->NotDrag();
        m_singletLine->setEditableFalse();
        m_radiation->NotDrag();
        });

    //connect(btRobInitPos, &QPushButton::clicked, this, [this]() {
    //    m_octaChunking->CanDrag();
    //    m_singletLine->setEditableTrue();
    //    m_radiation->CanDrag();
    //    });
    connect(ui.widgetRobotCtrl, &RobotWidgets::btRobInitPosClicked, this, [this]() {
        m_octaChunking->CanDrag();
        m_singletLine->setEditableTrue();
        m_radiation->CanDrag();
        m_octSysCtrl->m_acqState = m_octSysCtrl->ACQ_STATE_IDLE;
        });

    connect(m_octSysCtrl, &OCTSystemCtrl::Blockstatus, this, &MainOCTAcquire::UpdateOctaChunking);
    connect(m_octSysCtrl, &OCTSystemCtrl::Blockstatus, this, &MainOCTAcquire::LineHighlight);
    connect(m_robotSysCtrl, &RobotSystemCtrl::Blockstatus, this, &MainOCTAcquire::UpdateOctaChunking);
    connect(m_octSysCtrl, &OCTSystemCtrl::ProcessDatastatus, this, &MainOCTAcquire::UpdateOctaChunking);
    connect(ui.btOCTAcquire, &QPushButton::clicked, m_octaChunking, &OCTAChunking::resetCurrentBlock);
    connect(this, &MainOCTAcquire::backupFramePosUpdated, this, &MainOCTAcquire::onBackupFramePosUpdated);
    connect(ui.widgetRobotCtrl->findChild<QRadioButton*>("radioBtn_rbtIsLeft"),
        &QRadioButton::toggled, this, &MainOCTAcquire::changePicture);

    //connect(m_octaChunking, &OCTAChunking::convert_m_dragPosnDelta, ui.widgetRobotCtrl,&RobotWidgets::setExpectedFixationAngle);
    connect(m_octaChunking, &OCTAChunking::convert_m_dragPosnDelta, this, &MainOCTAcquire::changeOCTXYOffsetV);
    connect(m_singletLine, &SingletLine::convert_m_dragPosnDelta, this, &MainOCTAcquire::changeOCTXYOffsetV);
    connect(m_radiation, &Radiation::convert_m_dragPosnDelta, this, &MainOCTAcquire::changeOCTXYOffsetV);
	connect(m_octSysCtrl,&OCTSystemCtrl::EnfaceAcqDone,this, &MainOCTAcquire::showlbEnfacePic);
    connect(m_singletLine, &SingletLine::convert_m_dragAngle, this, &MainOCTAcquire::changeOCTAngle);

    connect(m_octSysCtrl, &OCTSystemCtrl::AcqProgressNoticeSignal,this, &MainOCTAcquire::showAcqProcessNotice);
  //  connect(m_blinkDialog, &BlinkNoticeDialog::userDecision,this, &MainOCTAcquire::handleUserDecision);
}

void MainOCTAcquire::setQlabelBackgroundPixmap(QLabel* label, QPixmap pixmap)
{
    // 保持比例缩放（不变形）
    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    label->setAlignment(Qt::AlignCenter);
    label->setScaledContents(true); // 适应Label大小
}

void MainOCTAcquire::updateCustomWidgetsDisplay()
{
    // 检查控件是否已初始化
    if (!m_singletLine || !m_radiation || !m_octaChunking) {
        qWarning() << "Custom widgets not initialized, skipping display update";
        return;
    }
    {
        std::lock_guard lockX(m_octSysCtrl->m_cap_x_image_buffer_mutex);
        m_octSysCtrl->m_cap_x_image_buffer.clear();
    }
    {
        std::lock_guard lockY(m_octSysCtrl->m_cap_y_image_buffer_mutex);
        m_octSysCtrl->m_cap_y_image_buffer.clear();
    }
    // 获取当前检测项
    RobotWidgets* widget = getRobotWidgets();
    if (!widget) {
        qWarning() << "RobotWidgets not available, skipping display update";
        return;
    }

    int curExamItemId = widget->getCurrentExamItemId();
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(curExamItemId);
    if (!item) {
        qWarning() << "ExamItem not found for ID:" << curExamItemId << ", skipping display update";
        return;
    }

    // 根据检测项更新所有自定义控件显示
    OctaChunking();        // 更新分块显示（3D模式）
    syncBackupFrameSize(); // 同步备份帧大小
    SingletLineShow();     // 更新单线显示（single模式）
    RadiationShow();       // 更新辐射扫描显示（scatter模式）

    qDebug() << "Custom widgets display updated for exam item:" << item->name << "mode:" << item->mode;
}

void MainOCTAcquire::setEyeType(int eyeType)
{
    ui.widgetRobotCtrl->setEyeType(eyeType);
}

bool MainOCTAcquire::getMode()
{
    return ui.widgetRobotCtrl->getMode();
}

void MainOCTAcquire::modelInit()
{
    //分块部分
    m_octaChunking = new OCTAChunking(ui.label_base_enface, 0, this);
    string imgPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/enface_OS" + std::to_string(0) + ".tiff";
    cv::Mat mat = cv::imread(imgPath, cv::IMREAD_GRAYSCALE);
    QImage  img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
    QPixmap pixmap = QPixmap::fromImage(img.copy());
    if (img.isNull())
    {
        m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, "../resources/OCTA_left.png");
    }
    else
    {
        m_octaChunking->setQlabelBackgroundImage(ui.label_base_enface, pixmap);
    }

    m_octaChunkingBackup = new OCTAChunking(ui.label_base_enface, 0, this);//实际框
    m_octaChunking->raise();
    //m_octaChunking->CanDrag();
    if (m_octaChunkingBackup) {
        m_octaChunkingBackup->NotDrag();
        m_octaChunkingBackup->setBlockCount(0);
        m_octaChunkingBackup->initBlockStates(0);
        m_octaChunkingBackup->setBackupFrameStyle();
        m_octaChunkingBackup->hide();
    }
    OctaChunking();
    //线扫部分
    m_singletLine = new SingletLine(ui.label_base_enface, NULL, this);
    SingletLineShow();

    //辐射扫描
    const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(3);
    m_radiation = new Radiation(ui.label_base_enface, (item->length_a / 2.0) * (static_cast<qreal>(CfgPara::GetInstance()->qlabel_Width) / CfgPara::GetInstance()->basemap_Width), this);
    RadiationShow();
}

bool MainOCTAcquire::eventFilter(QObject* watched, QEvent* event)
{
    //if (watched == ui.ImageXZ || watched == ui.ImageYZ)
    //{
    //    if (event->type() == QEvent::MouseButtonDblClick)
    //    {
    //        if (watched == ui.ImageXZ)
    //        {
    //            ui.ImageXZ->g_indexImage = 1;
    //        }
    //        else
    //        {
    //            ui.ImageXZ->g_indexImage = 2;
    //        }
    //        //如果没有预览显示，显示最后一张
    //        if (m_octSysCtrl->m_PreviewImageState == 0)
    //        {
    //            if (ui.ImageXZ->g_indexImage == 1)
    //            {
    //                SemMgr sem(m_octSysCtrl->m_semImageXZ);
    //                OCTImageDialogInstance->SetCVMat(m_octSysCtrl->m_imageXZ,true);
    //            }                   
    //            if (ui.ImageXZ->g_indexImage == 2)
    //            {
    //                SemMgr sem(m_octSysCtrl->m_semImageYZ);
    //                OCTImageDialogInstance->SetCVMat(m_octSysCtrl->m_imageYZ,true);
    //            }
    //        }
    //        OCTImageDialogInstance->ShowDialog();
    //    }
    //}

    //=========================================
    if (watched == ui.ImageXZ || watched == ui.ImageYZ)
    {
        // 鼠标长按开始
        if (event->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton)
            {
                // 若处于6mm且勾选自动裁剪，并且鼠标靠近可拖拽区域，则不触发参考臂连续移动，交由QImageLable处理拖动
                bool autoCropMode = ui.radioButton_6mm && ui.radioButton_6mm->isChecked() && ui.autoCropCheckBox && ui.autoCropCheckBox->isChecked();
                QImageLable* imgLbl = qobject_cast<QImageLable*>(watched);
                if (!(autoCropMode && imgLbl && imgLbl->is_change_reference()))
                {
                    // 左键按下：启动参考臂连续负向移动
                    if (ui.hSRefArm->value() > ui.hSRefArm->minimum())
                    {
                        onMouseRefArmDecrease();
                        m_refArmMovingByMouse = true;
                    }
                }
            }
            else if (mouseEvent->button() == Qt::RightButton)
            {
                // 右键按下：启动参考臂连续正向移动
                if (ui.hSRefArm->value() < ui.hSRefArm->maximum())
                {
                    onMouseRefArmIncrease();
                    m_refArmMovingByMouse = true;
                }
            }
        }
        // 鼠标释放（长按结束）
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton || mouseEvent->button() == Qt::RightButton)
            {
                // 左键或右键释放：仅当之前由鼠标触发了连续移动时才停止
                if (m_refArmMovingByMouse)
                {
                    m_comRefArm->Stop();
                    m_refArmMovingByMouse = false;
                }
            }
        }
        // 滚轮
        else if (event->type() == QEvent::Wheel)
        {
            QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
            int delta = wheelEvent->angleDelta().y();
            
            if (delta > 0)
            {
                // 滚轮向上：液体透镜增加
                onWheelSampArmIncrease();
                // 延迟停止（滚轮没有释放事件，需要自动停止）
                QTimer::singleShot(100, this, [this]() {
                    if (m_octSysCtrl->m_lensCtrl) {
                        m_octSysCtrl->m_lensCtrl->StopContinueAdjust();
                    }
                });
            }
            else if (delta < 0)
            {
                // 滚轮向下：液体透镜减少
                onWheelSampArmDecrease();
                // 延迟停止（滚轮没有释放事件，需要自动停止）
                QTimer::singleShot(100, this, [this]() {
                    if (m_octSysCtrl->m_lensCtrl) {
                        m_octSysCtrl->m_lensCtrl->StopContinueAdjust();
                    }
                });
            }
            return true;
        }
    }
    //=============================================
    else if (watched == ui.flow_label)
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton)
            {
                onFlowLabelClicked();
                return true;
            }
        }
    }
    else if (watched == ui.widgetViewPupil)
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton)
            {
                if (m_robotSysCtrl)
                {
                    // 获取实际图像尺寸
                    if (m_robotSysCtrl->g_cameraPicShow[2].empty())
                    {
                        return true;
                    }

                    double imageWidth = m_robotSysCtrl->g_cameraPicShow[2].cols;
                    double imageHeight = m_robotSysCtrl->g_cameraPicShow[2].rows;

                    // 计算控件与图像的缩放比例
                    double scaleX = imageWidth / ui.widgetViewPupil->width();
                    double scaleY = imageHeight / ui.widgetViewPupil->height();

                    // 将控件坐标转换为图像坐标
                    double imageX = mouseEvent->position().x() * scaleX;
                    double imageY = mouseEvent->position().y() * scaleY;

                    // 计算相对于图像中心的偏移量
                    double offsetX = imageX - imageWidth / 2.0;
                    double offsetY = imageY - imageHeight / 2.0;

                    m_robotSysCtrl->moveRobotToPixel(offsetX, offsetY);
                    return true;
                }
            }
        }
        else if (event->type() == QEvent::Wheel)
        {
            // 在瞳孔预览区域中使用鼠标中键滚轮进行 Z 轴微调
            if (!m_robotSysCtrl || !m_robotSysCtrl->m_robotic)
            {
                return true;
            }

            QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
            const int delta = wheelEvent->angleDelta().y();
            if (delta == 0)
            {
                return true;
            }

            // 向前滚动视为 Z+，向后滚动视为 Z-
            const int direction = (delta > 0) ? 1 : 0; // 与 btZPos/btZNeg 一致：1=正向(Z+)，0=负向(Z-)

            Robotic* robotic = m_robotSysCtrl->m_robotic;

            // 备份当前速度和加速度
            const double prevVelocityNormal       = robotic->VelocityNormal;
            const double prevAccNormal           = robotic->AccNormal;
            const double prevAngleVelocityNormal = robotic->AngleVelocityNormal;
            const double prevAngleAccNormal      = robotic->AngleAccNormal;

            // 使用精定位配置进行更慢的运动
            robotic->VelocityNormal       = robotic->VelocityPrecise;
            robotic->AccNormal            = robotic->AccPrecise;
            robotic->AngleVelocityNormal  = robotic->AngleVelocityPrecise;
            robotic->AngleAccNormal       = robotic->AngleAccPrecise;

            // 每个滚轮刻度执行一次小步长相对运动（Z 轴，工具坐标系）
            const double stepZ = 1; // 单位：mm，可调整
            robotic->MoveRelAxis(2, direction, stepZ, true);

            // 恢复原来的速度和加速度设置
            robotic->VelocityNormal       = prevVelocityNormal;
            robotic->AccNormal            = prevAccNormal;
            robotic->AngleVelocityNormal  = prevAngleVelocityNormal;
            robotic->AngleAccNormal       = prevAngleAccNormal;

            return true;
        }
    }
    else if (watched == ui.label_base_enface)
    {
		if (event->type() == QEvent::MouseButtonDblClick)
		{
			baseLabelDoubleClick();
			return true;
		}
    }
    return false;
}

void MainOCTAcquire::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);

	if (m_imageXZVerticalLine && ui.ImageXZ) {
		int w = ui.ImageXZ->width();
		int h = ui.ImageXZ->height();
		m_imageXZVerticalLine->setGeometry(0, 0, w, h);
		m_imageXZVerticalLine->setXRange(0, w);
		m_imageXZVerticalLine->setYRange(0, h);
        m_imageXZVerticalLine->setLineX(w / 2);
		m_imageXZVerticalLine->update();   // 强制重绘
	}

	if (m_imageYZVerticalLine && ui.ImageYZ) {
		int w = ui.ImageYZ->width();
		int h = ui.ImageYZ->height();
		m_imageYZVerticalLine->setGeometry(0, 0, w, h);
		m_imageYZVerticalLine->setXRange(0, w);
		m_imageYZVerticalLine->setYRange(0, h);
        m_imageYZVerticalLine->setLineX(w / 2);
		m_imageYZVerticalLine->update();
	}
}

void MainOCTAcquire::showEvent(QShowEvent* event)
{
	QWidget::showEvent(event);
	if (!m_linesInitialized) {
		drawVerticalLine(ui.ImageXZ, "X");
		drawVerticalLine(ui.ImageYZ, "Y");
        m_linesInitialized = true;
	}
}

void MainOCTAcquire::onFlowLabelClicked()
{
    // 清除随访标志位
    CfgPara::GetInstance()->setFollow(false);

    // 更新UI状态
    updateFollowUIState(false);

    qDebug() << "Follow mode disabled by user clicking flow_label";
}

void MainOCTAcquire::changeOCTAngle(float angle)
{
    m_octSysCtrl->m_Controller->setScanPatternAngle(angle);
    m_octSettinfo->m_angle = angle;
    m_octSettinfo->m_cfgIsChange = true;
    //emit configUpdated();
}

void MainOCTAcquire::changeOCTXYOffsetV(float x, float y)
{
    x = -1 * x;
    if ((abs(m_octSettinfo->fXOffsetVCfg + x) + abs(m_octSettinfo->fXRangeV / 2)) < m_octSettinfo->fXMaxV)
    {
        m_octSettinfo->fXOffsetVDynamic = -1 * m_octSettinfo->iXDir * x;
    }
    if ((abs(m_octSettinfo->fYOffsetVCfg + y) + abs(m_octSettinfo->fYRangeV / 2)) < m_octSettinfo->fYMaxV)
    {
        m_octSettinfo->fYOffsetVDynamic = m_octSettinfo->iYDir * y;
    }

    // 计算X偏移量，考虑右眼且exam_item_id==17的情况
    double xOffsetCfg = m_octSettinfo->fXOffsetVCfg;
    RobotWidgets* robotWidgets = ui.widgetRobotCtrl;
    if (robotWidgets != nullptr)
    {
        int examItemId = robotWidgets->getCurrentExamItemId();
        if (robotWidgets->isRightEyeChecked() && examItemId == 17)
        {
            xOffsetCfg = m_octSettinfo->fXOffsetVCfg - 2.0;
        }
    }
    m_octSettinfo->fXOffsetV = xOffsetCfg + m_octSettinfo->fXOffsetVDynamic;
    m_octSettinfo->fYOffsetV = m_octSettinfo->fYOffsetVCfg + m_octSettinfo->fYOffsetVDynamic;
    m_octSysCtrl->m_Controller->setScanPatternOffsetV(m_octSettinfo->fXOffsetV, m_octSettinfo->fYOffsetV);
    m_octSettinfo->m_cfgIsChange = true;
    emit configUpdated();
}
void MainOCTAcquire::updateFollowUIState(bool isFollow)
{
    // 根据随访状态显示/隐藏flow_label
    ui.flow_label->setVisible(isFollow);

    // 查找并更新"同步OCT对焦"CheckBox的状态
    QList<QCheckBox*> checkBoxes = findChildren<QCheckBox*>();
    for (QCheckBox* checkBox : checkBoxes) {
        if (checkBox->text() == QStringLiteral("同步OCT对焦")) {
            // 禁用前先确保不是被勾选的状态
            if (isFollow && checkBox->isChecked()) {
                checkBox->setChecked(false);
                // 更新对应的FlowCtrlFlag (BIT1)
                m_robotSettingInfo->FlowCtrlFlag &= ~(1U << 1);
                qDebug() << "Sync OCT Focus checkbox unchecked before disabling";
            }
            checkBox->setEnabled(!isFollow);  // 随访模式时禁用，非随访模式时启用
            qDebug() << "Sync OCT Focus checkbox enabled:" << !isFollow;
            break;
        }
    }

    qDebug() << "Follow UI state updated - isFollow:" << isFollow;
}

// Alt+1 显示ImageXZ放大对话框
void MainOCTAcquire::onShowImageXZDialog()
{
    if (!OCTImageDialogInstance)
    {
        return;
    }

    OCTImageDialogInstance->initCamera();
    ui.ImageXZ->g_indexImage = 1;

    // 检查图像数据是否有效
    if (m_octSysCtrl->m_imageXZ_Dialog.empty())
    {
        return;
    }

    // 设置图像数据并显示对话框
    SemMgr sem(m_octSysCtrl->m_semImageXZ);
    OCTImageDialogInstance->SetCVMat(m_octSysCtrl->m_imageXZ_Dialog, true);
    OCTImageDialogInstance->ShowDialog();
}

// Alt+2 显示ImageYZ放大对话框
void MainOCTAcquire::onShowImageYZDialog()
{
    if (!OCTImageDialogInstance)
    {
        return;
    }

    OCTImageDialogInstance->initCamera();
    ui.ImageXZ->g_indexImage = 2;

    // 检查图像数据是否有效
    if (m_octSysCtrl->m_imageYZ_Dialog.empty())
    {
        return;
    }

    // 设置图像数据并显示对话框
    SemMgr sem(m_octSysCtrl->m_semImageYZ);
    OCTImageDialogInstance->SetCVMat(m_octSysCtrl->m_imageYZ_Dialog, true);
    OCTImageDialogInstance->ShowDialog();
}
