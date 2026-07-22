#include "OCTScanResultsShow.h"
#include "ui_OCTScanResultsShow.h"

#include "OCTResultShowHead.h"
#include "PrintReportDialog.h"
#include "OCTInfoWidget.h"
#include "MeasureOperaDialog.h"
#include "DenoLayerThread.h"
#include "GenerateEnfaceThread.h"
#include "ProcessingDialog.h"
#include "AlignmentThread.h"
#include "OCTAPrintWidget.h"

#include <vector>
#include <fstream>
#include <iostream>
#include <cassert>
#include <QFileInfo>
#include <sys/stat.h>

#include <QDir>
#include <QFile>
#include <QMouseEvent>
#include <QDirIterator>
#include <QThread>
#include <QDomDocument>
#include <QMessageBox>
#include <QTextCursor>
#include <QDateTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QStandardItem>
#include <QButtonGroup>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "../3D-Viewer/WaitTimeDialog.h"
#include "../DBControl/Common.h"
#include "../DBControl/CurContext.h"
#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/ExamReportManager.h"
//#include "../ImageProcess/LayerSegInference.h"
#include "../ImageProcess/RealTimeDenoised.h"
#include "../Common/Pubh/CfgPara.h"
#include "../QtCommon/XmlCfgRecord.h"

#include <opencv2/opencv.hpp>
#include "../common/AcquirePara.h"
class LoadingOverlayGuard {
    OCTScanResultsShow* m_target;
public:
    explicit LoadingOverlayGuard(OCTScanResultsShow* target) : m_target(target) {
        if (m_target) m_target->showLoadingOverlay();
    }
    ~LoadingOverlayGuard() {
        if (m_target) m_target->hideLoadingOverlay();
    }
};
OCTScanResultsShow::OCTScanResultsShow(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::OCTScanResultsShow())
    , m_measureDialog(nullptr)
    , m_fileCount(0)
    //, p_LayerSegInference(nullptr)
    //, p_RealTimeDenoised(nullptr)
    , m_FlagSame(false)
    , m_FlagLayerLine(false)
    , p_DenoThread(nullptr)
    , p_LayerThread(nullptr)
    , p_AlignmentThread(nullptr)
    , p_AdminDenoThread(nullptr)
    , p_AdminDenoThread2(nullptr)
    , p_AdminLayerThread(nullptr)
    , p_GenerateEnfaceThread(nullptr)
    , p_ProcessingDialog(nullptr)
    , m_IsProcessing(false)
    , m_SuppressSwitchCheck(false)
    , m_AdminDenoFinishedCount(0)
    , m_AdminDenoProcessed1(0)
    , m_AdminDenoProcessed2(0)
    , m_AdminDenoTotalCount(0)
    , m_DenoFinishCount(0)
    , m_LayerFinishCount(0)
    , m_AlignmentFinishCount(0)
    , m_isAdmin(0)
    , m_CurrentHeadBtnId(0)
    , m_IsSwitchingHeadBtn(false)
    , m_IsWaitingForThreadStop(false)
    , m_IsCleaningThread(false)
    , p_CheckThreadTimer(nullptr)
    , p_UserCheckThreadTimer(nullptr)
    , p_FirstLayerComboBox1(nullptr)
    , p_SecondLayerComboBox2(nullptr)
    , m_doubleSliderBinding(DoubleSliderBinding::Left)
    , m_randomSliderBinding(RandomSliderBinding::Last)
    , m_EnableStructDenoise(false)
    , m_EnableStructLayer(false)
    , m_isLeadingLineVisible(false)
    , m_LeadingLine(true)
{
    ui->setupUi(this);

    ui->Btn_TwoPointRange->setFocusPolicy(Qt::NoFocus);
    ui->Btn_Delamination->setFocusPolicy(Qt::NoFocus);
    ui->Btn_Denoising->setFocusPolicy(Qt::NoFocus);
    ui->Btn_ProportScale->setFocusPolicy(Qt::NoFocus);
    ui->Btn_PhysicalScale->setFocusPolicy(Qt::NoFocus);
    ui->Btn_AdaptiveScale->setFocusPolicy(Qt::NoFocus);
    ui->ProcessLogEdit->setFocusPolicy(Qt::NoFocus);
    ui->ProcessLogWidget->setFocusPolicy(Qt::NoFocus);

    QDomDocument docSys;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
    m_isAdmin = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "isAdmin");
    m_isAdmin = 1;

    p_CheckThreadTimer = new QTimer(this);
    connect(p_CheckThreadTimer, &QTimer::timeout, this, &OCTScanResultsShow::slotCheckThreadStatus);

    p_UserCheckThreadTimer = new QTimer(this);
    connect(p_UserCheckThreadTimer, &QTimer::timeout, this, &OCTScanResultsShow::slotUserCheckThreadStatus);

    connect(ui->SingleEyeWidget, &OCTResultShowWidget::signalSingNoDataAvailable, this, &OCTScanResultsShow::slotHandleNoData);

    connect(ui->SingleEyeWidget, &OCTResultShowWidget::signalSingUpdateSliderAndLabel, this, &OCTScanResultsShow::slotUpdateSliderAndLabel);

    connect(ui->SingleEyeWidget, &OCTResultShowWidget::signalPausePlay111, this, &OCTScanResultsShow::slotEnfacePausePlay);

    // 初始化播放控制相关成员变量
    m_playbackTimer = new QTimer(this);
    m_playbackTimer->setInterval(50);
    connect(m_playbackTimer, &QTimer::timeout, this, &OCTScanResultsShow::slotPlaybackTimerTimeout);
    m_currentImageIndex = 0;
    m_totalImageCount = 0;
    m_isPlaying = false;

    // 初始化随机眼和双眼模式的图片数量
    m_randomLastPicCount = 0;
    m_randomNowPicCount = 0;
    m_doubleLeftPicCount = 0;
    m_doubleRightPicCount = 0;

    // 连接播放控制按钮信号
    connect(ui->btnPrevious, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnPreviousClicked);
    connect(ui->btnNext, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnNextClicked);
    connect(ui->btnPlay, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnPlayClicked);
    connect(ui->btnPause, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnPauseClicked);
	// 给播放按钮安装事件过滤器，捕获滚轮事件
	ui->btnPlay->installEventFilter(this);

    // 隐藏暂停和框选按钮
    ui->btnPause->hide();
    //ui->CheckBox_Tailor->hide();

    // 初始化长按功能定时器
    m_previousButtonTimer = new QTimer(this);
    m_previousButtonTimer->setInterval(100);
    m_previousButtonTimer->setSingleShot(false);
    connect(m_previousButtonTimer, &QTimer::timeout, this, &OCTScanResultsShow::slotPreviousButtonTimerTimeout);

    m_nextButtonTimer = new QTimer(this);
    m_nextButtonTimer->setInterval(50);
    m_nextButtonTimer->setSingleShot(false);
    connect(m_nextButtonTimer, &QTimer::timeout, this, &OCTScanResultsShow::slotNextButtonTimerTimeout);

    connect(ui->btnPrevious, &QPushButton::pressed, this, [this]() {
        QTimer::singleShot(400, this, [this]() {
            if (ui->btnPrevious->isDown())
            {
                m_previousButtonTimer->start();
            }
            });
        });
    connect(ui->btnPrevious, &QPushButton::released, this, [this]() {
        m_previousButtonTimer->stop();
        });

    connect(ui->btnNext, &QPushButton::pressed, this, [this]() {
        QTimer::singleShot(400, this, [this]() {
            if (ui->btnNext->isDown())
            {
                m_nextButtonTimer->start();
            }
            });
        });
    connect(ui->btnNext, &QPushButton::released, this, [this]() {
        m_nextButtonTimer->stop();
        });

    InitWidget();

    setFocusPolicy(Qt::StrongFocus);
    setFocus();
}

OCTScanResultsShow::~OCTScanResultsShow()
{
    // 线程只发送停止信号，不等待，不删除
    if (p_CheckThreadTimer)
    {
        p_CheckThreadTimer->stop();
        delete p_CheckThreadTimer;
        p_CheckThreadTimer = nullptr;
    }
    if (p_UserCheckThreadTimer)
    {
        p_UserCheckThreadTimer->stop();
        delete p_UserCheckThreadTimer;
        p_UserCheckThreadTimer = nullptr;
    }

    if (p_AdminDenoThread)
    {
        disconnect(p_AdminDenoThread, nullptr, this, nullptr);
        if (p_AdminDenoThread->isRunning())
        {
            p_AdminDenoThread->RequestStop();
            if (!p_AdminDenoThread->wait(3000))
            {
                qWarning() << "p_AdminDenoThread wait timeout";
                p_AdminDenoThread->EmergencyStop();
                if (!p_AdminDenoThread->wait(1000))
                {
                    qWarning() << "p_AdminDenoThread terminate filed";
                    p_AdminDenoThread->terminate();
                }
            }
        }
        // 只有完全停止时才删除
        try {
            delete p_AdminDenoThread;
        }
        catch (...) {
            qWarning() << "Exception deleting p_AdminDenoThread";
        }
        p_AdminDenoThread = nullptr;
    }

    if (p_AdminDenoThread2)
    {
        disconnect(p_AdminDenoThread2, nullptr, this, nullptr);
        if (p_AdminDenoThread2->isRunning())
        {
            p_AdminDenoThread2->RequestStop();
            if (!p_AdminDenoThread2->wait(3000))
            {
                qWarning() << "p_AdminDenoThread2 wait timeout";
                p_AdminDenoThread2->EmergencyStop();
                if (!p_AdminDenoThread2->wait(1000))
                {
                    qWarning() << "p_AdminDenoThread terminate filed";
                    p_AdminDenoThread2->terminate();
                }
            }
        }
        // 只有完全停止时才删除
        try {
            delete p_AdminDenoThread2;
        }
        catch (...) {
            qWarning() << "Exception deleting p_AdminDenoThread2";
        }
        p_AdminDenoThread2 = nullptr;
    }

    if (p_AdminLayerThread)
    {
        disconnect(p_AdminLayerThread, nullptr, this, nullptr);
        if (p_AdminLayerThread->isRunning())
        {
            p_AdminLayerThread->RequestStop();
            if (!p_AdminLayerThread->wait(3000))
            {
                qWarning() << "p_AdminLayerThread wait timeout";
                p_AdminLayerThread->EmergencyStop();
                if (!p_AdminLayerThread->wait(1000))
                {
                    qWarning() << "p_AdminLayerThread terminate filed";
                    p_AdminLayerThread->terminate();
                }
            }
        }
        // 只有完全停止时才删除
        try {
            delete p_AdminLayerThread;
        }
        catch (...) {
            qWarning() << "Exception deleting p_AdminLayerThread";
        }
        p_AdminLayerThread = nullptr;
    }

    if (p_DenoThread)
    {
        disconnect(p_DenoThread, nullptr, this, nullptr);
        if (p_DenoThread->isRunning())
        {
            p_DenoThread->RequestStop();
            if (!p_DenoThread->wait(3000))
            {
                qWarning() << "p_DenoThread wait timeout";
                p_DenoThread->EmergencyStop();
                if (!p_DenoThread->wait(1000))
                {
                    qWarning() << "p_DenoThread terminate filed";
                    p_DenoThread->terminate();
                }
            }
        }
        // 只有完全停止时才删除
        try {
            delete p_DenoThread;
        }
        catch (...) {
            qWarning() << "Exception deleting p_DenoThread";
        }
        p_DenoThread = nullptr;
    }

    if (p_LayerThread)
    {
        disconnect(p_LayerThread, nullptr, this, nullptr);
        if (p_LayerThread->isRunning())
        {
            p_LayerThread->RequestStop();
            if (!p_LayerThread->wait(3000))
            {
                qWarning() << "p_LayerThread wait timeout";
                p_LayerThread->EmergencyStop();
                if (!p_LayerThread->wait(1000))
                {
                    qWarning() << "p_LayerThread terminate filed";
                    p_LayerThread->terminate();
                }
            }
        }
        // 只有完全停止时才删除
        try {
            delete p_LayerThread;
        }
        catch (...) {
            qWarning() << "Exception deleting p_LayerThread";
        }
        p_LayerThread = nullptr;
    }
    
    // 对齐线程清理
    if (p_AlignmentThread)
    {
        disconnect(p_AlignmentThread, nullptr, this, nullptr);
        if (p_AlignmentThread->isRunning())
        {
            p_AlignmentThread->RequestStop();
            if (!p_AlignmentThread->wait(3000))
            {
                qWarning() << "p_AlignmentThread wait timeout";
                p_AlignmentThread->terminate();
                if (!p_AlignmentThread->wait(1000))
                {
                    qWarning() << "p_AlignmentThread terminate filed";
                }
            }
        }
        // 只有完全停止时才删除
        try {
            delete p_AlignmentThread;
        }
        catch (...) {
            qWarning() << "Exception deleting p_AlignmentThread";
        }
        p_AlignmentThread = nullptr;
    }
    
    if (p_ProcessingDialog)
    {
        try {
            disconnect(p_ProcessingDialog, nullptr, this, nullptr);
            delete p_ProcessingDialog;
        }
        catch (...) {}
        p_ProcessingDialog = nullptr;
    }

    if (p_GenerateEnfaceThread)
    {
        disconnect(p_GenerateEnfaceThread, nullptr, this, nullptr);
        if (p_GenerateEnfaceThread->isRunning())
        {
            p_GenerateEnfaceThread->requestInterruption();
            if (!p_GenerateEnfaceThread->wait(3000))
            {
                qWarning() << "p_GenerateEnfaceThread wait timeout";
                p_GenerateEnfaceThread->terminate();
                p_GenerateEnfaceThread->wait(1000);
            }
        }
        delete p_GenerateEnfaceThread;
        p_GenerateEnfaceThread = nullptr;
    }
    /*if (m_measureDialog)
    {
        m_measureDialog->close();
        m_measureDialog.reset();
    }*/

    delete ui;
}

std::vector<int> OCTScanResultsShow::GetCheckBoxIndex()
{
    return ui->SingleEyeWidget->GetCheckBoxIndex();
}

std::vector<int> OCTScanResultsShow::GetLeftCheckBoxIndexs()
{
    return ui->DoubleEyeWidget->GetLeftCheckedIndexs();
}

std::vector<int> OCTScanResultsShow::GetRightCheckBoxIndex()
{
    return ui->DoubleEyeWidget->GetRightCheckedIndexs();
}

std::vector<int> OCTScanResultsShow::GetLastCheckBoxIndexs()
{
    return ui->RandomEyeWidget->GetLastCheckedIndexs();
}

std::vector<int> OCTScanResultsShow::GetNowCheckBoxIndex()
{
    return ui->RandomEyeWidget->GetNowCheckedIndexs();
}

int OCTScanResultsShow::GetComboxReportIndex()
{
    return ui->ComboBox_Report->currentIndex();
}

Qt::CheckState OCTScanResultsShow::GetCheckBoxAxesDelaminStatus()
{
    return ui->CheckBox_AxesDelamination->checkState();
}

Qt::CheckState OCTScanResultsShow::GetCheckBoxLeadingLineStatus()
{
	return ui->checkBox_LeadingLine->checkState();
}

int OCTScanResultsShow::GetHeadBtnGroupCheckedId()
{
    return ui->ResultShowHead->GetBtnGroupCheckedId();
}

void OCTScanResultsShow::SetPatientInfo(const ExamRecord& rec)
{
    ui->SingleEyeWidget->ClearDisplayTiffWidget();
    //设置随访信息
    if (CfgPara::GetInstance()->isFollow())
    //if (true)
    {
        auto record = CurContext::GetInstance()->curExamRecord();
        if (!record)
        {
            ExamRecord record;
            m_RanDomRecord = record;
        }
        else
        {
            m_RanDomRecord = *record;
        }
        
    }
    else {
		if (rec.original_file_path == m_Record.original_file_path)//对比路径
		{
			m_FlagSame = true;
			//====================
			m_isOkStatus = false;
			backBtnStatus();
			//====================
			return;
		}
    }

    m_FlagSame = false;
    auto eReport = ExamReportManager::GetInstance()->getReportById(rec.exam_id);
    if (!eReport)
    {
        ExamReport report;
        m_Report = report;
    }
    else
    {
        m_Report = *eReport;
    }
    m_Record = rec;

    //ui->ResultShowHead->SetCurrentRecordPath(rec.original_file_path);

    //初始化部分
    m_fileCount = 0;
    QString path = rec.original_file_path + SelectImagePath(rec);
    QDirIterator it(path, QStringList() << "*.tiff", QDir::Files/*, QDirIterator::Subdirectories*/);
    while (it.hasNext())
    {
        it.next();
        if (!it.fileName().contains("10086.tiff"))
            m_fileCount++;
    }
    m_totalImageCount = 0;
    m_currentImageIndex = 0;
    UpdatePlaybackControls();
    UpdateLabelPage();
    QThread::msleep(100);


    //创建文件夹
    MkAllNeedDirAndFiles();

    //初始化检测记录
    QDomDocument doc;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
    auto RecordBase = XmlCfgRecord::GetCfgParaFromNodeInt(doc, "InitRecordBase");
    ui->InfoWidget->SetCaseMode(RecordBase);
    if (RecordBase == 0)
    {
        auto listPatientID = ExamReportManager::GetInstance()->getReportsByPatientId(m_Report.patient_id);
        ui->InfoWidget->InitScanDate(listPatientID);
        //====================
        m_isOkStatus = false;
        backBtnStatus();
        //====================
    }
    else if (RecordBase == 1)
    {
        if (m_Report.identity_card.isEmpty())
        {
            ui->InfoWidget->SetCaseMode(0);
            auto listPatientID = ExamReportManager::GetInstance()->getReportsByPatientId(m_Report.patient_id);
            ui->InfoWidget->InitScanDate(listPatientID);
        }
        else
        {
            auto listIDCard = ExamReportManager::GetInstance()->getReportsByIdentityCard(m_Report.identity_card);
            ui->InfoWidget->InitScanDate(listIDCard);
        }
        //====================
        m_isOkStatus = false;
        backBtnStatus();
        //====================
    }

    if (CfgPara::GetInstance()->isFollow())
    {
        m_isRandomStatus = true;
        ui->ResultShowHead->SetHeadBtnChecked(1);
    }  
    else
    {
        m_isRandomStatus = false;
        ui->ResultShowHead->SetHeadBtnChecked(0);
    }

    //设置内部病人信息
    ui->SingleEyeWidget->SetSingPatientInfo(m_Report, rec);
    //PrintReportDialogInstance->SetPatientInfoDialog(m_Record, m_Report);
    if (!m_measureDialog) {
        m_measureDialog = std::make_unique<MeasureOperaDialog>();
    }
    //m_measureDialog->setMeasureInfo(m_Record);
    ui->InfoWidget->SetPatientInfo(m_Report, rec);
    ui->ResultShowHead->SetHeadPatientInfo(m_Record, m_Report);

    //设置按钮使能
    if (CurrentIsDenois(rec) == 1 || CurrentIsDenois(rec) == 3)
        ui->Btn_Denoising->setEnabled(false);
    else
        ui->Btn_Denoising->setEnabled(true);
}

Qt::CheckState OCTScanResultsShow::Get3DViewCheckedState()
{
    return ui->SingleEyeWidget->Get3DViewCheckedState();
}

QWidget* OCTScanResultsShow::GetViewVolume()
{
    return ui->SingleEyeWidget->GetViewVolume();
}

void OCTScanResultsShow::CheckAndClear3DModel()
{
    /*
    if (ui->SingleEyeWidget)
    {
        ui->SingleEyeWidget->Stop3DThread();
    }
    GOYI_3DViewer* viewer = ui->SingleEyeWidget->Get3DViewer();
    if (viewer)
    {
        viewer->Clear3DScene();
        ui->SingleEyeWidget->Reset3DModeState();
    }
    */
    qDebug() << "开始清理3D模型...";

    // ========== 检查 ui 是否有效 ==========
    if (!ui) {
        return;
    }

    // ========== 检查 SingleEyeWidget ==========
    if (!ui->SingleEyeWidget) {
        qWarning() << "SingleEyeWidget is null, skipping 3D cleanup";
        return;
    }

    // 先停止3D线程，确保没有异步操作在进行
    try {
        ui->SingleEyeWidget->Stop3DThread();
        qDebug() << "3D线程已停止";
    }
    catch (const std::exception& e) {
        qWarning() << "停止3D线程时发生异常:" << e.what();
    }
    catch (...) {
        qWarning() << "停止3D线程时发生未知异常";
    }

    // 获取3D查看器并清理场景
    GOYI_3DViewer* viewer = ui->SingleEyeWidget->Get3DViewer();
    if (viewer) {
        try {
            viewer->Clear3DScene();
            qDebug() << "3D场景已清理";
        }
        catch (const std::exception& e) {
            qWarning() << "清理3D场景时发生异常:" << e.what();
        }
        catch (...) {
            qWarning() << "清理3D场景时发生未知异常";
        }

        // 重置3D模式状态
        try {
            ui->SingleEyeWidget->Reset3DModeState();
            qDebug() << "3D模式状态已重置";
        }
        catch (const std::exception& e) {
            qWarning() << "重置3D模式状态时发生异常:" << e.what();
        }
        catch (...) {
            qWarning() << "重置3D模式状态时发生未知异常";
        }
    }
    else {
        qWarning() << "无法获取3D查看器实例";
    }

    qDebug() << "3D模型清理完成";
}

bool OCTScanResultsShow::checkAndThreadStop()
{
    return EnsureSwitchConfirmed();
}

void OCTScanResultsShow::keyPressEvent(QKeyEvent* event)
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3)
    {
        // OCTA模式下不响应键盘事件
        event->ignore();
        QWidget::keyPressEvent(event);
        return;
    }

    // 处理空格键：播放/暂停
    if (event->key() == Qt::Key_Space)
    {
        // 根据当前播放状态切换
        if (m_isPlaying)
        {
            // 正在播放，执行暂停操作
            slotBtnPauseClicked();
        }
        else
        {
            // 未播放，执行播放操作
            slotBtnPlayClicked();
        }

        // 接受事件，阻止继续传播
        event->accept();
        return;
    }

    // 处理左方向键：上一张
    if (event->key() == Qt::Key_Left)
    {
        slotBtnPreviousClicked();
        event->accept();
        return;
    }

    // 处理右方向键：下一张
    if (event->key() == Qt::Key_Right)
    {
        slotBtnNextClicked();
        event->accept();
        return;
    }

    // 其他按键事件传递给父类处理
    QWidget::keyPressEvent(event);
}

bool OCTScanResultsShow::eventFilter(QObject* obj, QEvent* event)
{
	if (obj == ui->btnPlay && event->type() == QEvent::Wheel)
	{
		QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
		int delta = wheelEvent->angleDelta().y();

		// 阻止滚轮事件继续向上传播，避免误触其他滚动区域
		event->accept();

		if (delta > 0)
		{
			// 滚轮向上（远离用户）→ 上一张
			slotBtnPreviousClicked();
		}
		else if (delta < 0)
		{
			// 滚轮向下（朝向用户）→ 下一张
			slotBtnNextClicked();
		}
		return true; // 已处理，不再传递
	}

	return QWidget::eventFilter(obj, event);
}

void OCTScanResultsShow::InitWidget()
{
    // 移除标题栏
    setWindowFlags(Qt::FramelessWindowHint);
    // 设置背景透明
    setAttribute(Qt::WA_TranslucentBackground);
    ui->btn_reset->setVisible(false);
    if (ui->ProcessLogEdit)
    {
        ui->ProcessLogEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        ui->ProcessLogEdit->setWordWrapMode(QTextOption::WordWrap);
        //ui->ProcessLogEdit->setVisible(false);
    }
    QWidget* logWidget = ui->ProcessLogWidget;

    if (logWidget)
    {
        //logWidget->setVisible(false);
    }
    
    connect(ui->ResultShowHead, &OCTResultShowHead::signalReportPreView, this, &OCTScanResultsShow::slotReportPreView);
    connect(ui->ResultShowHead, &OCTResultShowHead::signalBtnGroupToggled, this, &OCTScanResultsShow::slotBtnGroupToggled);
    connect(ui->InfoWidget, &OCTInfoWidget::signalDisplayBtnToggled, this, &OCTScanResultsShow::slotOCTInfoWidgetToggled);

    connect(ui->Btn_Delamination, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnDelaminationClicked);
    connect(ui->Btn_Denoising, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnDenoisingClicked);

    connect(ui->Btn_TwoPointRange, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnTwoPointRangeClicked);
    connect(ui->InfoWidget, &OCTInfoWidget::signalResetScanModelInfo, this, &OCTScanResultsShow::slotResetScanModelInfo);
    connect(ui->InfoWidget, &OCTInfoWidget::signalDoubleScanModelClicked, this, &OCTScanResultsShow::slotDoubleScanModelClicked);
    connect(ui->Btn_ProportScale, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnProportScaleClicked);
    connect(ui->Btn_PhysicalScale, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnPhysicalScaleClicked);
    connect(ui->Btn_AdaptiveScale, &QPushButton::clicked, this, &OCTScanResultsShow::slotBtnAdaptiveScaleClicked);   
    connect(ui->SingleEyeWidget, &OCTResultShowWidget::signalSingSetSliderTiff, this, &OCTScanResultsShow::slotSetSliderTiff);
    connect(ui->SingleEyeWidget, &OCTResultShowWidget::signalOCTAModeActivated, this, &OCTScanResultsShow::slotOCTAModeActivated);
    connect(ui->RandomEyeWidget, &OCTResultRanDomWidget::signalRandomPicChange, this, &OCTScanResultsShow::slotPicChange);
    connect(ui->RandomEyeWidget, &OCTResultRanDomWidget::singalActiveEyeChange, this, &OCTScanResultsShow::slotRandomEyeActiveChange);
    connect(ui->DoubleEyeWidget, &OCTResultDoubleWidget::singalDoublePicChange, this, &OCTScanResultsShow::slotPicChange);
    connect(ui->DoubleEyeWidget, &OCTResultDoubleWidget::singalActiveEyeChange, this, &OCTScanResultsShow::slotDoubleEyeActiveChange);

    connect(ui->CheckBox_Tailor, &QCheckBox::toggled, this, &OCTScanResultsShow::slotTailorHandle);
    connect(ui->checkBox_LeadingLine, &QCheckBox::toggled,this, &OCTScanResultsShow::slotLeadingLineCheckBoxToggled);
    connect(ui->etdrsShow, &QCheckBox::toggled, this, &OCTScanResultsShow::slotETDRSCheckBoxToggled);
    connect(ui->gridShow, &QCheckBox::toggled, this, &OCTScanResultsShow::slotGridCheckBoxToggled);
    connect(ui->thickMapShow, &QCheckBox::toggled, this, &OCTScanResultsShow::slotThickMapCheckBoxToggled);
    connect(ui->valueShow, &QCheckBox::toggled, this, &OCTScanResultsShow::slotDataCheckBoxToggled);
    connect(ui->autoCalCenter, &QCheckBox::toggled, this, &OCTScanResultsShow::slotautoCalCenterToggled);
    connect(ui->CheckBox_AxesDelamination, &QCheckBox::toggled,this, &OCTScanResultsShow::slotAxesDelaminationToggled);

	connect(ui->InfoWidget, &OCTInfoWidget::signalFollowUpRecordSelected,this, &OCTScanResultsShow::slotFollowUpRecordSelected);
	connect(PrintReportDialogInstance, &PrintReportDialog::signalPreviewContentReady,this, &OCTScanResultsShow::hideLoadingOverlay);
    ui->Btn_PhysicalScale->setVisible(false);
    ui->CheckBox_Tailor->setVisible(false);
    QButtonGroup* scaleButtonGroup = new QButtonGroup(this);
    scaleButtonGroup->addButton(ui->Btn_ProportScale);
    scaleButtonGroup->addButton(ui->Btn_AdaptiveScale);
    scaleButtonGroup->setExclusive(true);
    ui->Btn_ProportScale->setCheckable(true);
    ui->Btn_AdaptiveScale->setCheckable(true);
    ui->Btn_AdaptiveScale->setChecked(true);
    ui->etdrsShow->setCheckable(false);
    ui->gridShow->setCheckable(false); 

    // ========== 加载遮罩信号连接 ==========
    connect(ui->InfoWidget, &OCTInfoWidget::signalRequestShowLoadingOverlay,
        this, &OCTScanResultsShow::showLoadingOverlay);

    // 三个模式子控件里的 ScanStructWidget 重建完成都要关闭遮罩
    auto connectScanFinished = [this](QWidget* eyeWidget) {
        if (!eyeWidget) return;
        ScanStructWidget* scan = eyeWidget->findChild<ScanStructWidget*>();
        if (scan) {
            connect(scan, &ScanStructWidget::signalWorkFinished,
                this, &OCTScanResultsShow::hideLoadingOverlay, Qt::UniqueConnection);
        }
    };
    connectScanFinished(ui->SingleEyeWidget);
    connectScanFinished(ui->DoubleEyeWidget);
    connectScanFinished(ui->RandomEyeWidget);
    // ======================================

}

bool OCTScanResultsShow::CompareString(const QString& s1, const QString& s2)
{
    if (s1.normalized(QString::NormalizationForm_D, QChar::Unicode_Unassigned) == s2.normalized(QString::NormalizationForm_D, QChar::Unicode_Unassigned))
        return true;
    else
        return false;
}

void OCTScanResultsShow::MkAllNeedDirAndFiles()
{
    //根文件夹路径
    auto PathBase = m_Record.original_file_path;
    //创建源目录
    MkdirStruct(PathBase);
    //创建分层文件夹
    const QString DelaminationDirPath = PathBase + "/" + "LayerSeg";
    const QString DelaminationFilePath = DelaminationDirPath + "/" + "layerseg.bin";
    QFile inDe(DelaminationFilePath);
    if (!inDe.exists())
    {
        inDe.open(QIODevice::ReadWrite);
        inDe.close();
    }
    MkdirStruct(DelaminationDirPath);
    //创建去噪文件夹
    const QString DenoisingDirPath = PathBase + "/" + "denoising";
    MkdirStruct(DenoisingDirPath);
    //创建抓拍文件夹
    const QString SnapDirPath = PathBase + "/" + "snap";
    MkdirStruct(SnapDirPath);
    //创建OCT标定目录
    const QString CaptureDirPath = PathBase + "/" + "calibratOCT";
    MkdirStruct(CaptureDirPath);
    //创建3D标定目录
    const QString GatherDirPath = PathBase + "/" + "calibrat3D";
    MkdirStruct(GatherDirPath);
    //创建去噪3D标定目录
    const QString DenoGatherDirPath = PathBase + "/" + "calibratDenoised3D";
    MkdirStruct(DenoGatherDirPath);
    //创建打印文件保存目录
    const QString PrintDirPath = PathBase + "/../" + "printPDF";
    MkdirStruct(PrintDirPath);
    //创建3D渲染截图目录
    const QString Screenshot3DPath = PathBase + "/" + "calibratScreenshot3D";
    MkdirStruct(Screenshot3DPath);
    //创建原始文件夹
    const QString SubDirPath = PathBase + "/" + "original";
    MkdirStruct(SubDirPath);
    //创建采集卡二进制文件
    const QString filebin = PathBase + "/original.bin";
    QFile fbin(filebin);
    if (!fbin.exists())
    {
        fbin.open(QIODevice::ReadWrite);
        fbin.close();
    }
    //创建采集过程信息
    const QString infofile = PathBase + "/info.txt";
    QFile in(infofile);
    if (!in.exists())
    {
        in.open(QIODevice::ReadWrite);
        in.close();
    }
}

void OCTScanResultsShow::MkdirStruct(const QString& dir)
{
    /*
    QDir d(dir);
    if (!d.exists())
        auto s = d.mkpath(dir);     
    */

    QDir d;
    if (!d.exists(dir)) {
        if (d.mkpath(dir)) {
            qDebug() << "成功创建目录:" << dir;
        }
        else {
            qWarning() << "创建目录失败:" << dir;
        }
    }
    else {
        qDebug() << "目录已存在:" << dir;
    }
}

int OCTScanResultsShow::CurrentIsDenois(ExamRecord record)
{
    // 获取基础路径
	QString basePath = record.original_file_path;

	QDir originalDir(basePath + "/original");
	QDir calibrat3DDir(basePath + "/calibrat3D");
	QDir denoisedDir(basePath + "/denoising");
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << record.mode_id;
		return false;
	}
	ExamItem itemImage = *itemPtr;
	if (itemImage.mode == "3D" && itemImage.bscan_repeat == 3) // OCTA
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取两个目录下的TIFF文件数量
			int calibrat3DCount = calibrat3DDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3; // /denoising
			}
			if (originalDir.exists() && calibrat3DDir.exists())
			{
				if (originalCount == calibrat3DCount && calibrat3DCount != 0)
				{
					return 2; // /calibrat
				}
			}
			return 0; // /original
		}
	}
	else if ((itemImage.mode == "3D" && itemImage.bscan_repeat == 1) || itemImage.mode != "3D" || itemImage.name.contains(tr("栅格"))) // 非OCTA
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取两个目录下的TIFF文件数量
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3; // /denoising
			}
		}

		return 0; // /original
	}
	else
	{
		return 0; // /original
	}
}

QString OCTScanResultsShow::SelectImagePath(ExamRecord record)
{
    QString basePath = "";
    if (CurrentIsDenois(record) == 0)
    {
        basePath = "/original";
    }
    else if (CurrentIsDenois(record) == 1)
    {
        basePath = "/calibratDenoised3D";
    }
    else if (CurrentIsDenois(record) == 2)
    {
        basePath = "/calibrat3D";
    }
    else if (CurrentIsDenois(record) == 3)
    {
        basePath = "/denoising";
    }
    return basePath;
}

void OCTScanResultsShow::slotGetPatientInfo(const ExamRecord& rec)
{
    CfgPara::GetInstance()->setFollow(false);
    m_isRandomStatus = false;
    ui->ResultShowHead->SetHeadBtnChecked(0);
    //if (rec.original_file_path == m_Record.original_file_path)//对比路径
    //{
    //    m_FlagSame = true;
    //    return;
    //}

    m_FlagSame = false;
    //设置数据
    auto eReport = ExamReportManager::GetInstance()->getReportById(rec.exam_id);
    if (!eReport)
    {
        ExamReport report;
        m_Report = report;
    }
    else
    {
        m_Report = *eReport;
    }
    m_Record = rec;

    //ui->ResultShowHead->SetCurrentRecordPath(rec.original_file_path);

    //初始化部分
    m_fileCount = 0;
    QString path = rec.original_file_path + SelectImagePath(rec);
    QDirIterator it(path, QStringList() << "*.tiff", QDir::Files/*, QDirIterator::Subdirectories*/);
    while (it.hasNext())
    {
        it.next();
        if (!it.fileName().contains("10086.tiff"))
            m_fileCount++;     
    }
    m_totalImageCount = 0;
    m_currentImageIndex = 0;
    UpdatePlaybackControls();
    UpdateLabelPage();
    QThread::msleep(100);

    //创建文件夹
    MkAllNeedDirAndFiles(); 
    
    //初始化检测记录
    QDomDocument doc;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
    auto RecordBase = XmlCfgRecord::GetCfgParaFromNodeInt(doc, "InitRecordBase");
    ui->InfoWidget->SetCaseMode(RecordBase);
    if (RecordBase == 0)
    {
        auto listPatientID = ExamReportManager::GetInstance()->getReportsByPatientId(m_Report.patient_id);
        ui->InfoWidget->InitScanDate(listPatientID);
    }
    else if (RecordBase == 1)
    {
        if (m_Report.identity_card.isEmpty())
        {
            ui->InfoWidget->SetCaseMode(0);
            auto listPatientID = ExamReportManager::GetInstance()->getReportsByPatientId(m_Report.patient_id);
            ui->InfoWidget->InitScanDate(listPatientID);
        }
        else
        {
            auto listIDCard = ExamReportManager::GetInstance()->getReportsByIdentityCard(m_Report.identity_card);
            ui->InfoWidget->InitScanDate(listIDCard);
        }
    }

    //设置内部病人信息
    ui->SingleEyeWidget->SetSingPatientInfo(m_Report, rec);
    //PrintReportDialogInstance->SetPatientInfoDialog(m_Record, m_Report);
    if (!m_measureDialog) {
        m_measureDialog = std::make_unique<MeasureOperaDialog>();
    }
    //m_measureDialog->setMeasureInfo(m_Record);

    QDate recDate = rec.exam_time.date();
    if (recDate.isValid())
    {
        // 同一天的直接触发，直接选中这一行，tableView2 展示这一天的病例
        if (ui->InfoWidget->SelectDateRowAndLoadData(recDate, rec.exam_id))
        {
            // 等待 tableView_2 数据加载完成后，将 rec 的信息和 tableView_2 中的病例信息进行比较
            QTimer::singleShot(100, this, [this, rec]() {
                // 符合时触发点击逻辑
                ui->InfoWidget->SelectTableView2RowForRecord(rec);
                });
        }
    }

    ui->InfoWidget->SetPatientInfo(m_Report, rec);
    ui->ResultShowHead->SetHeadPatientInfo(m_Record, m_Report);

    //设置按钮使能
    if (CurrentIsDenois(rec) == 1 || CurrentIsDenois(rec) == 3)
        ui->Btn_Denoising->setEnabled(false);
    else
        ui->Btn_Denoising->setEnabled(true);   

    /*QTimer::singleShot(100, this, [this, rec]() {
        ui->InfoWidget->SelectTableView2RowForRecord(rec);
        });*/
}

void OCTScanResultsShow::SaveCheckedFileDatasToJson(const QMap<int, QStringList>& checkedFileDatas,
    const QString& originalPath)
{
    /*if (checkedFileDatas.isEmpty() || originalPath.isEmpty())
        return;*/
    if (originalPath.isEmpty())
        return;

    QList<Print_CheckedFileData> Print_CheckedFileDatas;
    for (QMap<int, QStringList>::const_iterator it = checkedFileDatas.constBegin();
        it != checkedFileDatas.constEnd(); ++it)
    {
        int key = it.key();
        const QStringList& fileList = it.value();
        Print_CheckedFileData print_CheckedFileData;
        print_CheckedFileData.PrintFileName = fileList.at(0);
        print_CheckedFileData.FileIndex = fileList.at(1).toInt();
        print_CheckedFileData.ImageWidth = fileList.at(2).toInt();
        print_CheckedFileData.ImageHeight = fileList.at(3).toInt();
        print_CheckedFileData.OffsetDouble = fileList.at(4).toInt();
        print_CheckedFileData.CropYValue = fileList.at(5).toInt();
        print_CheckedFileData.FirstIndex = fileList.at(6).toInt();
        print_CheckedFileData.SecondIndex = fileList.at(7).toInt();
        print_CheckedFileData.RotationAngle = fileList.at(8).toDouble();
        print_CheckedFileData.CurHighlightIndex = fileList.at(9).toInt();
        print_CheckedFileData.ImageCounts = fileList.at(10).toInt();
        Print_CheckedFileDatas.append(print_CheckedFileData);
    }

    QJsonArray jsonArray;
    for (const auto& item : Print_CheckedFileDatas)
    {
        QJsonObject obj;
        obj["PrintFileName"] = item.PrintFileName;
        obj["FileIndex"] = item.FileIndex;
        obj["ImageWidth"] = item.ImageWidth;
        obj["ImageHeight"] = item.ImageHeight;
        obj["OffsetDouble"] = item.OffsetDouble;
        obj["FirstIndex"] = item.FirstIndex;
        obj["SecondIndex"] = item.SecondIndex;
        obj["RotationAngle"] = item.RotationAngle;
        obj["CurHighlightIndex"] = item.CurHighlightIndex;
        obj["CropYValue"] = item.CropYValue;
        obj["ImageCounts"] = item.ImageCounts;
        jsonArray.append(obj);
    }

    //QJsonObject rootObj;
    //rootObj["CheckedFileDatas"] = jsonArray;

    QString jsonDirPath = originalPath + "/calibratScreenshot3D";
    QDir dir(jsonDirPath);
    if (!dir.exists()) {
        dir.mkpath(jsonDirPath);
    }

    QString jsonFilePath = jsonDirPath + "/tempInfo.json";
    QFile file(jsonFilePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QJsonDocument doc(jsonArray);
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        qDebug() << "tempInfo.json saved to:" << jsonFilePath;
    }
    else
    {
        qWarning() << "Failed to save tempInfo.json to:" << jsonFilePath;
    }
}

void OCTScanResultsShow::slotReportPreView()
{
	showLoadingOverlay();                       // 立即显示“正在生成”
	QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);    // 强制刷新，确保遮罩立刻画出来
    // ========== 根据当前头部按钮模式，分别保存各子界面的勾选文件数据 ==========
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

    if (headID == 0)
    {
        // 单眼模式
        if (ui->SingleEyeWidget) {
            SaveCheckedFileDatasToJson(ui->SingleEyeWidget->getCheckedFileDatas(),m_Record.original_file_path);
            QString path = m_Record.original_file_path  +"/calibratScreenshot3D" + "/tempInfo.json";
            PrintReportDialogInstance->SetCheckBoxIndexFileData(path);
        }
    }
    else if (headID == 1)
    {
        // 随访模式：以前 / 现在，分别保存到各自路径
        SaveCheckedFileDatasToJson(ui->RandomEyeWidget->GetLastCheckedFileDatas(),ui->RandomEyeWidget->GetLastOriginalPath());
        SaveCheckedFileDatasToJson(ui->RandomEyeWidget->GetNowCheckedFileDatas(),ui->RandomEyeWidget->GetNowOriginalPath());
        QString pathLast = ui->RandomEyeWidget->GetLastOriginalPath() + "/calibratScreenshot3D" + "/tempInfo.json";
        QString pathNew = ui->RandomEyeWidget->GetNowOriginalPath() + "/calibratScreenshot3D" + "/tempInfo.json";
        PrintReportDialogInstance->SetCheckBoxIndexFileDataCompare(pathLast, pathNew);
    }
    else if (headID == 2)
    {
        // 双眼模式：左眼 / 右眼，分别保存到各自路径
        SaveCheckedFileDatasToJson(ui->DoubleEyeWidget->GetLeftCheckedFileDatas(),ui->DoubleEyeWidget->GetLeftOriginalPath());
        SaveCheckedFileDatasToJson(ui->DoubleEyeWidget->GetRightCheckedFileDatas(),ui->DoubleEyeWidget->GetRightOriginalPath());
        QString pathLeft = ui->DoubleEyeWidget->GetLeftOriginalPath() + "/calibratScreenshot3D" + "/tempInfo.json";
        QString pathRight = ui->DoubleEyeWidget->GetRightOriginalPath() + "/calibratScreenshot3D" + "/tempInfo.json";
        PrintReportDialogInstance->SetCheckBoxIndexFileDataCompare(pathRight, pathLeft);
    }
    auto eRecord = ExamRecordManager::GetInstance()->getRecordById(m_Record.record_id);
    PrintReportDialogInstance->SetPatientInfoDialog(*eRecord, m_Report);
    // =========================================================================

    ui->ResultShowHead->SetCheckBoxIndex(GetCheckBoxIndex(), GetLeftCheckBoxIndexs(), GetRightCheckBoxIndex(), GetLastCheckBoxIndexs(), GetNowCheckBoxIndex());
    ui->ResultShowHead->SetComboxIndex(GetComboxReportIndex());
    ui->ResultShowHead->SetCheckBoxAxesDelamination(GetCheckBoxAxesDelaminStatus());
    ui->ResultShowHead->GetCheckBoxLeadingLineStatus(GetCheckBoxLeadingLineStatus());
    ui->ResultShowHead->Set3DViewCheckedState(Get3DViewCheckedState());
    ui->ResultShowHead->SetDoubleRecordInfo(ui->DoubleEyeWidget->GetDoublePatientInfo());
    ui->ResultShowHead->SetRanDomRecordInfo(ui->RandomEyeWidget->GetRanDomPatientInfo());

    Qt::CheckState checkboxState = GetCheckBoxAxesDelaminStatus();

    // 传递主界面的分层线数据
    if (checkboxState == Qt::Checked)
    {
        QString fileName = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
        auto LayerLineVec = LayerHandle::GetLayerSegData(fileName.toStdString());
        PrintReportDialogInstance->SetMainWindowLayerLineData(LayerLineVec);
    }
    if (m_infoButtonId == 3)
    {
        OCTAPrintWidget* octaWidget = ui->SingleEyeWidget->GetOCTAPrintWidget();
        if (octaWidget)
        {
            PrintReportDialogInstance->SetOCTAPrintWidget(octaWidget);
        }
    }
}
void OCTScanResultsShow::updateCalcPicUI(int state)
{
    ui->InfoWidget->updateCalcPicUI(state);
}

void OCTScanResultsShow::updateExamUI(int curExamId)
{

    //const ExamRecord* existingRecord = ExamRecordManager::GetInstance()->getRecordByExamIdAndIndex(curExamId,
    //    AcquirePara::GetInstance()->sampleIndex);
    //if (existingRecord) {
    //    slotGetPatientInfo(*existingRecord);
    //}
    auto recordList = ExamRecordManager::GetInstance()->getRecordsByExamId(curExamId);
    if (recordList.size() == 1)
    {
        //==1表示此记录为该患者第一条成功的记录，之前为空，需要刷新病理分析到该记录
        slotGetPatientInfo(recordList.first());
    }

    qCritical() << "原有记录，exam_id:" << curExamId << ", record_index:" << AcquirePara::GetInstance()->sampleIndex;
    
    ui->InfoWidget->updateExamUI(curExamId);
}

void OCTScanResultsShow::slotGetRanDomPatientInfo(int recordIndex, const ExamRecord& record)
{
    auto report = CurContext::GetInstance()->curExamReport();
    auto recordList = ExamRecordManager::GetInstance()->getRecordsByExamId(report.exam_id);
    if (recordList.isEmpty())
    {
        ExamRecord record;
        m_RanDomRecord = record;
    }
    else
    {
        m_RanDomRecord = recordList.at(recordIndex);
    }
}

// 头部按钮切换
void OCTScanResultsShow::slotBtnGroupToggled(int id, bool ischecked)
{
	//====================
	backBtnStatus();
	//====================
	if (!ischecked)
		return;

	m_IsSwitchingHeadBtn = true;

	CleanupModeData(m_CurrentHeadBtnId);

	// 切换到单眼或双眼时，彻底清空随访所有信息
	if (id == 0 || id == 2) {
		ui->RandomEyeWidget->ClearAllFollowUpData();
		ui->InfoWidget->ResetFollowUpState();
		m_RanDomRecord = ExamRecord();
		m_isRandomStatus = false;
		CfgPara::GetInstance()->setFollow(false);
	}

	m_CurrentHeadBtnId = id;

	ui->InfoWidget->SetHeadBtnGroupCheckedId(GetHeadBtnGroupCheckedId());
	ui->InfoWidget->HideBtnRandom3D(id);
	ui->stackedWidget->setCurrentIndex(id);

	if ((id == 1 || id == 2) && m_infoButtonId == 3)
	{
		m_infoButtonId = 0;
		exitOCTAMode();
		ui->widget_play->show();
		ui->label_page->show();
	}

	if (id == 1)
	{
		// 随访模式总是加载当前数据
		ui->stackedWidget->setCurrentIndex(1);
		m_randomSliderBinding = RandomSliderBinding::Last;

		// 进入随访模式时，重置选择状态，允许重新选择以前/现在
		ui->InfoWidget->ResetFollowUpState();

		if (m_isRandomStatus && !m_RanDomRecord.original_file_path.isEmpty())
		{
			ui->RandomEyeWidget->SetRanDomPatientLastInfo(m_RanDomRecord);
			ui->RandomEyeWidget->SetRanDompatientNowInfo(m_Record);
		}
		else {
			ui->RandomEyeWidget->ClearNowDisplay();
			ui->RandomEyeWidget->ClearLastDisplay();
		}

		// 同步图片数量并启用播放控制
		m_randomLastPicCount = ui->RandomEyeWidget->GetLastPicNumber();
		m_randomNowPicCount = ui->RandomEyeWidget->GetNowPicNumber();
		m_totalImageCount = (m_randomSliderBinding == RandomSliderBinding::Last)
			? m_randomLastPicCount : m_randomNowPicCount;
		m_currentImageIndex = 0;
		if (m_totalImageCount > 0)
			m_isOkStatus = true;

		ui->widget_play->show();
		ui->label_page->show();
		UpdatePlaybackControls();
		UpdateLabelPage();
		ui->RandomEyeWidget->SetVerticalLineVisible(m_isLeadingLineVisible);
	}
	else if (id == 2)
	{
		ui->stackedWidget->setCurrentIndex(2);
		m_doubleSliderBinding = DoubleSliderBinding::Left;

		m_doubleLeftPicCount = ui->DoubleEyeWidget->GetLeftPicNumber();
		m_doubleRightPicCount = ui->DoubleEyeWidget->GetRightPicNumber();
		m_totalImageCount = (m_doubleSliderBinding == DoubleSliderBinding::Left)
			? m_doubleLeftPicCount : m_doubleRightPicCount;
		m_currentImageIndex = 0;
		if (m_totalImageCount > 0)
			m_isOkStatus = true;

		ui->widget_play->show();
		ui->label_page->show();
		UpdatePlaybackControls();
		UpdateLabelPage();
		ui->DoubleEyeWidget->SetVerticalLineVisible(m_isLeadingLineVisible);
	}

	m_IsSwitchingHeadBtn = false;
	m_isRandomStatus = false;
	CfgPara::GetInstance()->setFollow(false);
}

void OCTScanResultsShow::slotOCTInfoWidgetToggled(int id, bool isChecked, const QString& oripath)
{
    PrintReportDialogInstance->getIndexId(id);
    if (m_isPlaying)
    {
        slotBtnPauseClicked();
    }

    if (id == 0 || id == 4 || id == 2)
    {
        ui->SingleEyeWidget->ResetShowWidget();
        m_isOkStatus = true;
    }
    else
    {
        m_isOkStatus = false;
    }
    //====================
    backBtnStatus();
    //====================
    m_infoButtonId = id;
    if (id == 5)
    {
        m_isOkStatus = true;
        ui->SingleEyeWidget->SetCrossDualAxisMode(true);
        ui->widget_play->hide();
        ui->label_page->hide();
        ShowRightWidget(true);
        LoadCrossDualAxisModeImages();
        return;
    }
    else
    {
        ui->SingleEyeWidget->SetCrossDualAxisMode(false);
    }

    ui->SingleEyeWidget->SendExamId(m_Record.mode_id);

    if (id == 3 || id == 6)
    {
        setOCTAMode(id);
    }
    else
    {
        exitOCTAMode();
    }

    setGroupAnaQuaShow(id);

    if (!isChecked)
        return;
    ui->ResultShowHead->SetCurrentRecordPath(oripath);
    ui->ResultShowHead->SetCurrentPatient(m_Report.patient_name);
    QDomDocument docSys;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
    auto IsAdmin = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "isAdmin");
    IsAdmin = 1;

    if (id == 0)
    {
        ShowRightWidget(true);
    }
    
    if (m_IsWaitingForThreadStop)
    {
        if (id == 0 && m_isAdmin == 0)
        {
            PrepareStructViewShell();
        }
        slotProcessLog("检测到路径切换请求，将在线程停止后执行");
        m_PendingAction = [this, id, isChecked, oripath]() {
            slotOCTInfoWidgetToggled(id, isChecked, oripath);
            };
        return;
    }

    if (oripath.isEmpty())
    {
        ui->SingleEyeWidget->ClearDisplayTiffWidget();
        return;
    }

    if (CurrentIsDenois(m_Record) == 1 || CurrentIsDenois(m_Record) == 3)
    {
        ui->Btn_Denoising->setEnabled(false);
    }
    else
    {
        ui->Btn_Denoising->setEnabled(true);
    }

    //获取头部按钮选中id
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

    switch (headID)
    {
    case 0:
    {   //单眼
        ui->SingleEyeWidget->SetVerticalLineVisible(m_isLeadingLineVisible);
        ui->stackedWidget->setCurrentIndex(0);
        ui->SingleEyeWidget->SetSingleEyeShow(id);
        if (id == 1)
        {
            ShowRightWidget(true);
            ui->ProcessLogWidget->show();
            m_IsProcessing = false;
            return;
        }
           
        
        if (id == 2)
        {
            ShowRightWidget(true);
            ui->SingleEyeWidget->AddSnapDisplayTiffWidget();

            //------------------------------------------------------------

            QString path = m_Record.original_file_path + "/snap";
            m_fileCount = 0;
            QStringList nameList;
            QDirIterator it(m_Record.original_file_path + "/snap", QStringList() << "*.tiff", QDir::Files/*, QDirIterator::Subdirectories*/);
            while (it.hasNext())
            {
                it.next();
                if (!it.fileName().contains("10086.tiff"))
                {
                    nameList.push_back(it.fileName());
                    m_fileCount++;
                }
            }
            m_totalImageCount = m_fileCount;
            m_currentImageIndex = 0;

            UpdateImageDisplayByIndex(0);
            UpdatePlaybackControls();
            UpdateLabelPage();
            update();
            //QThread::msleep(100);
            
            //---------------------------------------------------------------
        }
        else if (id == 3) //OCTA模式
        {
            showLoadingOverlay();
            QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);

            OCTAPrintWidget* octaWidget = ui->SingleEyeWidget->GetOCTAPrintWidget();
            if (octaWidget)
            {
                octaWidget->LoadPNGImages();
                octaWidget->LoadTIFFImage();

                ui->widget_play->hide();
                ui->label_page->hide();
            }
            m_IsProcessing = false;

            // 延时 300ms 再隐藏，保证遮罩至少能被看到
            QTimer::singleShot(300, this, &OCTScanResultsShow::hideLoadingOverlay);
            return;
        }
        else
        {
            ui->widget_play->show();
            ui->label_page->show();
            const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
            if (!itemPtr) {
                qWarning() << "无效的mode_id，无法获取ExamItem：" << m_Record.mode_id;
                return;
            }
            ExamItem itemImage = *itemPtr;
            if (itemImage.mode != "3D")
            {
                ui->SingleEyeWidget->AddOriginDisplayTiffWidget();
                return;
            }
            // 检查并生成 enface 图像（如果不存在）
            QString enfacePath = m_Record.original_file_path + "/enface0.tiff";
            QFileInfo enfaceFileInfo(enfacePath);

            if (!enfaceFileInfo.exists())
            {
                // enface 文件不存在，需要生成
                QString originalPath = m_Record.original_file_path + "/original";
                QDir originalDir(originalPath);

                if (originalDir.exists())
                {
                    // 先检查路径下是否有数据
                    QStringList filters;
                    filters << "*.tiff" << "*.tif";
                    QStringList fileList = originalDir.entryList(filters, QDir::Files);
                    fileList.removeAll("10086.tiff");

                    if (fileList.isEmpty())
                    {
                        // 路径存在但没有数据，清理界面并更新 labelTiffNum
                        if (m_infoButtonId == 0 && ui->stackedWidget->currentIndex() == 0)
                        {
                            ui->SingleEyeWidget->ClearDisplayTiffWidget();
                            m_fileCount = 0;
                            m_totalImageCount = 0;
                            m_currentImageIndex = 0;
                            UpdatePlaybackControls();
                            UpdateLabelPage();
                            slotProcessLog("没有找到有效的图像文件，请检查该路径");
                        }
                        return;
                    }
                    // 创建或重用线程
                    if (!p_GenerateEnfaceThread)
                    {
                        p_GenerateEnfaceThread = new GenerateEnfaceThread(this);
                        connect(p_GenerateEnfaceThread, &GenerateEnfaceThread::signalEnfaceGenerated,
                            this, &OCTScanResultsShow::slotEnfaceGenerated, Qt::QueuedConnection);
                    }

                    // 设置路径并启动线程
                    p_GenerateEnfaceThread->SetOriginalImagePath(originalPath);
                    p_GenerateEnfaceThread->SetOutputEnfacePath(enfacePath);
                    p_GenerateEnfaceThread->start();

                    slotProcessLog(QString("开始生成 enface 图像..."));
                }
                else
                {
                    slotProcessLog(QString("原始图像路径不存在，无法生成 enface 图像"));
                    if (m_infoButtonId == 0 && ui->stackedWidget->currentIndex() == 0)
                    {
                        ui->SingleEyeWidget->ClearDisplayTiffWidget();
                        m_fileCount = 0;
                        m_totalImageCount = 0;
                        m_currentImageIndex = 0;
                        UpdatePlaybackControls();
                        UpdateLabelPage();
                        slotProcessLog("没有找到有效的图像文件，请检查该路径");
                    }
                }
            }
            else
            {
                slotProcessLog(QString("enface 图像已存在，跳过生成"));

                ui->SingleEyeWidget->AddOriginDisplayTiffWidget();
            }
        }
        
    }
        break;
    case 1:
    {   //随访
        ui->stackedWidget->setCurrentIndex(1);
        m_randomSliderBinding = RandomSliderBinding::Last;
        //-------------------------------------
        QString path = m_Record.original_file_path + "/original";
        m_fileCount = 0;
        QStringList nameList;
        QDirIterator it(m_Record.original_file_path + "/original", QStringList() << "*.tiff", QDir::Files/*, QDirIterator::Subdirectories*/);
        while (it.hasNext())
        {
            it.next();
            if (!it.fileName().contains("10086.tiff"))
            {
                nameList.push_back(it.fileName());
                m_fileCount++;
            }
        }
        m_fileCount = 0;
        m_totalImageCount = 0;
        m_currentImageIndex = 0;
        UpdatePlaybackControls();
        UpdateLabelPage();

        // ------------------------------------------------------------
        // 初始化随机眼模式的图片数量
        m_randomLastPicCount = ui->RandomEyeWidget->GetLastPicNumber();
        m_randomNowPicCount = ui->RandomEyeWidget->GetNowPicNumber();

        // 根据当前绑定状态设置初始索引和总数
        if (m_randomSliderBinding == RandomSliderBinding::Last)
        {
            m_totalImageCount = m_randomLastPicCount;
            m_currentImageIndex = 0;
        }
        else
        {
            m_totalImageCount = m_randomNowPicCount;
            m_currentImageIndex = 0;
        }

        // 显示播放控制控件
        ui->widget_play->show();
        ui->label_page->show();

        UpdatePlaybackControls();
        UpdateLabelPage();
        // ------------------------------------------------------------

        update();
        ui->RandomEyeWidget->SetVerticalLineVisible(m_isLeadingLineVisible);
    }
        break;
    case 2:
    {   //双眼
        ui->stackedWidget->setCurrentIndex(2);
        m_doubleSliderBinding = DoubleSliderBinding::Left;
        //--------------------------------------------
        QString path = m_Record.original_file_path + "/original";
        m_fileCount = 0;
        QStringList nameList;
        QDirIterator it(m_Record.original_file_path + "/original", QStringList() << "*.tiff", QDir::Files/*, QDirIterator::Subdirectories*/);
        while (it.hasNext())
        {
            it.next();
            if (!it.fileName().contains("10086.tiff"))
            {
                nameList.push_back(it.fileName());
                m_fileCount++;
            }
        }
        m_fileCount = 0;
        m_totalImageCount = 0;
        m_currentImageIndex = 0;
        UpdatePlaybackControls();
        UpdateLabelPage();

        // ------------------------------------------------------------
        // 初始化双眼模式的图片数量
        m_doubleLeftPicCount = ui->DoubleEyeWidget->GetLeftPicNumber();
        m_doubleRightPicCount = ui->DoubleEyeWidget->GetRightPicNumber();

        // 根据当前绑定状态设置初始索引和总数
        if (m_doubleSliderBinding == DoubleSliderBinding::Left)
        {
            m_totalImageCount = m_doubleLeftPicCount;
            m_currentImageIndex = 0;
        }
        else
        {
            m_totalImageCount = m_doubleRightPicCount;
            m_currentImageIndex = 0;
        }

        // 显示播放控制控件
        ui->widget_play->show();
        ui->label_page->show();

        UpdatePlaybackControls();
        UpdateLabelPage();
        // ------------------------------------------------------------

        update();
        ui->DoubleEyeWidget->SetVerticalLineVisible(m_isLeadingLineVisible);
    }
        break;
    default:
        break;
    }
    ResetSwitchConfirmFlag();
}

void OCTScanResultsShow::setGroupAnaQuaShow(int id)
{
    if (id == 6) {
        ui->groupBox_analyse->move(4, 524);
        ui->groupBox_quantization->move(4, 615);
        ui->groupBox_analyse->show();
        ui->groupBox_quantization->show();
    } 
    else {
        ui->groupBox_analyse->hide();
        ui->groupBox_quantization->hide();
    }

}

void OCTScanResultsShow::setOCTAMode(int id)
{
    ShowRightWidget(false);
    // OCTA模式：隐藏第二个item（趋势图报告）
    QStandardItemModel* model = qobject_cast<QStandardItemModel*>(ui->ComboBox_Report->model());
    if (!model) {
        qWarning() << "ComboBox model is not QStandardItemModel!";
        return;
    }

    // 2. 获取索引为1的项并检查是否存在
    QStandardItem* item = model->item(1);
    if (!item) {
        qWarning() << "Item at index 1 does not exist!";
        return;
    }
    // 3. 清除项的所有标志（使其不被显示和交互）
    item->setFlags(Qt::NoItemFlags);

    if (p_FirstLayerComboBox1)
    {
        p_FirstLayerComboBox1->hide();
        disconnect(p_FirstLayerComboBox1, nullptr, nullptr, nullptr);
        p_FirstLayerComboBox1->deleteLater();
        p_FirstLayerComboBox1 = nullptr;
    }
    if (p_SecondLayerComboBox2)
    {
        p_SecondLayerComboBox2->hide();
        disconnect(p_SecondLayerComboBox2, nullptr, nullptr, nullptr);
        p_SecondLayerComboBox2->deleteLater();
        p_SecondLayerComboBox2 = nullptr;
    }

    // 1. 定义共享的选项列表（保持不变）
    m_ComboBoxTexts << "ILM" << "IPL" << "OPL" << "ISOS" << "RPE" << "BM";

    // 2. 提取共享的样式表（只定义一次，方便统一修改）
    const QString comboBoxStyle = R"(
    QComboBox {
        color: #f0f0f0;
        border: 2px solid #4c4d54;
        border-radius: 4px;
        background-color: #3f3f3f;
        padding-left: 6px;
        min-height: 20px;
    }
    QComboBox:hover, QComboBox:focus {
        border: 2px solid #2d99a1;
    }
    QComboBox::drop-down {
        border: none;
        background: transparent;
        width: 20px;
    }
    QComboBox::down-arrow {
        image: url(:/OCTScanResultsShow/Resource/ComboxDown.png);
        width: 14px;
        height: 14px;
    }
    QComboBox QAbstractItemView {
        background-color: #343434;
        color: #f0f0f0;
        selection-background-color: #2d99a1;
        selection-color: #ffffff;
        border: 1px solid #2d99a1;
        border-radius: 4px;
    }
    QComboBox QAbstractItemView QScrollBar:vertical {
        background: #343434;
        width: 8px;
        margin: 2px 0 2px 0;
        border: none;
    }
    QComboBox QAbstractItemView QScrollBar::handle:vertical {
        background: #2d99a1;
        border-radius: 4px;
        min-height: 20px;
    }
    QComboBox QAbstractItemView QScrollBar::handle:vertical:pressed {
        background: #134447;
    }
    QComboBox QAbstractItemView QScrollBar::handle:vertical:hover {
        background: #37b6bd;
    }
    QComboBox QAbstractItemView QScrollBar::add-page:vertical,
    QComboBox QAbstractItemView QScrollBar::sub-page:vertical {
        background: #343434;
    }
    QComboBox QAbstractItemView QScrollBar::sub-line:vertical,
    QComboBox QAbstractItemView QScrollBar::add-line:vertical {
        height: 0px;
        background: none;
    }
    QComboBox QAbstractItemView QScrollBar::up-arrow:vertical,
    QComboBox QAbstractItemView QScrollBar::down-arrow:vertical {
        width: 0px;
        height: 0px;
    }
)";

    // 4. 初始化两个下拉框（仅传入不同的默认索引）
    p_FirstLayerComboBox1 = initLayerComboBox(ui->TiffOperaWidget, m_ComboBoxTexts, 0, comboBoxStyle);  // 默认选中第0项（ILM）
    p_SecondLayerComboBox2 = initLayerComboBox(ui->TiffOperaWidget, m_ComboBoxTexts, 5, comboBoxStyle); // 默认选中第5项（BM）
    m_ComboBoxTexts.clear();

    if (id == 6) {
        p_FirstLayerComboBox1->move(4, 400);
        p_SecondLayerComboBox2->move(4, 452);
    } 
    else {
        p_FirstLayerComboBox1->move(4, 220);
        p_SecondLayerComboBox2->move(4, 272);
    }


    if (id == 3) {
        OCTAPrintWidget* octaWidget1 = ui->SingleEyeWidget->GetOCTAPrintWidget();

        if (!octaWidget1) {
            qWarning() << "Failed to get OCTAPrintWidget instance!";
            delete p_FirstLayerComboBox1;
            delete p_SecondLayerComboBox2;
            p_FirstLayerComboBox1 = p_SecondLayerComboBox2 = nullptr;
            return;
        }

        p_FirstLayerComboBox1->show();
        p_SecondLayerComboBox2->show();

        octaWidget1->slotPaintFirstLine(0);
        octaWidget1->slotPaintSecondLine(5);
        connect(p_FirstLayerComboBox1, &QComboBox::currentIndexChanged, octaWidget1, &OCTAPrintWidget::slotPaintFirstLine);
        connect(p_SecondLayerComboBox2, &QComboBox::currentIndexChanged, octaWidget1, &OCTAPrintWidget::slotPaintSecondLine);
    }
    else {
        ThicknessThermodynamic* widget = ui->SingleEyeWidget->GetThicknessWidget();
        if (!widget) {
            qWarning() << "Failed to get ThicknessThermodynamic instance!";
            delete p_FirstLayerComboBox1;
            delete p_SecondLayerComboBox2;
            p_FirstLayerComboBox1 = p_SecondLayerComboBox2 = nullptr;
            return;
        }

        p_FirstLayerComboBox1->show();
        p_SecondLayerComboBox2->show();

        widget->slotPaintFirstLine(0);
        widget->slotPaintSecondLine(5);
        connect(p_FirstLayerComboBox1, &QComboBox::currentIndexChanged, widget, &ThicknessThermodynamic::slotPaintFirstLine);
        connect(p_SecondLayerComboBox2, &QComboBox::currentIndexChanged, widget, &ThicknessThermodynamic::slotPaintSecondLine);
    }


}

void OCTScanResultsShow::exitOCTAMode()
{
    if (p_FirstLayerComboBox1)
    {
        p_FirstLayerComboBox1->hide();
        p_FirstLayerComboBox1->setParent(nullptr);
        disconnect(p_FirstLayerComboBox1, nullptr, nullptr, nullptr);
        p_FirstLayerComboBox1->deleteLater();
        p_FirstLayerComboBox1 = nullptr;
    }
    if (p_SecondLayerComboBox2)
    {
        p_SecondLayerComboBox2->hide();
        p_SecondLayerComboBox2->setParent(nullptr);
        disconnect(p_SecondLayerComboBox2, nullptr, nullptr, nullptr);
        p_SecondLayerComboBox2->deleteLater();
        p_SecondLayerComboBox2 = nullptr;
    }
    ShowRightWidget(true);
    QStandardItemModel* model = qobject_cast<QStandardItemModel*>(ui->ComboBox_Report->model());
    if (!model) {
        qWarning() << "ComboBox model is not QStandardItemModel!";
        return;
    }

    // 2. 获取索引为1的项并检查是否存在
    QStandardItem* item = model->item(1);
    if (!item) {
        qWarning() << "Item at index 1 does not exist!";
        return;
    }

    item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
}

void OCTScanResultsShow::LoadCrossDualAxisModeImages()
{
    QString path = m_Record.original_file_path + SelectImagePath(m_Record);
    m_fileCount = 0;
    QDirIterator it(path, QStringList() << "*.tiff", QDir::Files);
    while (it.hasNext()) {
        it.next();
        if (!it.fileName().contains("10086.tiff")) {
            m_fileCount++;
        }
    }

    m_totalImageCount = m_fileCount / 2;
    m_currentImageIndex = 0;
    UpdateCrossDualAxisModeImages(0);
}

void OCTScanResultsShow::UpdateCrossDualAxisModeImages(int index)
{
    ui->SingleEyeWidget->UpdateCrossDualAxisImages(index);
}

void OCTScanResultsShow::slotBtnDelaminationClicked()
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
	if (headID == 1 || headID == 2)
	{
		slotProcessLog(tr("分层功能在随访模式和双眼对比模式下不可用"));
        ui->Btn_Delamination->setChecked(false);
		return;
	}
    if (headID == 0)
    {
        if (m_infoButtonId != 0)
            return;
        auto path1 = ui->SingleEyeWidget->GetLargeTiffPath();
        if (path1.isEmpty())
        {
            return;
        }
        QFileInfo fileInfo111(path1);
        QString dirPath111 = fileInfo111.path();
        QDir originalDir(dirPath111);

        if (originalDir.exists())
        {
            // 先检查路径下是否有数据
            QStringList filters;
            filters << "*.tiff" << "*.tif";
            QStringList fileList = originalDir.entryList(filters, QDir::Files);
            fileList.removeAll("10086.tiff");
            if (fileList.isEmpty())
            {
                return;
            }
        }

        if (!m_isOkStatus)
            return;
    }
    else if (headID == 1)
    {
        auto path1 = ui->RandomEyeWidget->GetLastTiffPath();
        auto path2 = ui->RandomEyeWidget->GetNowTiffPath();
        if (path1.isEmpty() && path2.isEmpty())
        {
            return;
        }
    }
    else if (headID == 2)
    {
        auto path1 = ui->DoubleEyeWidget->GetLeftTiffPath();
        auto path2 = ui->DoubleEyeWidget->GetRightTiffPath();
        if (path1.isEmpty() && path2.isEmpty())
        {
            return;
        }
    }
    else
    {
        return;
    }
    
    QString fileName = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
    std::vector<std::vector<std::vector<int>>> LayerLineVec = LayerHandle::GetLayerSegData(fileName.toStdString());

    if (LayerLineVec.empty())
    {
        // 【管理员模式：使用独立线程和模态对话框】
        if (p_AdminLayerThread )
        {
            if (p_AdminLayerThread->isRunning())
            {
                return; // 正在处理中
            }
                
            disconnect(p_AdminLayerThread, nullptr, this, nullptr);
            delete p_AdminLayerThread;
            p_AdminLayerThread = nullptr;
        }

        // 创建进度对话框
        if (p_ProcessingDialog)
        {
            delete p_ProcessingDialog;
            p_ProcessingDialog = nullptr;
        }
        p_ProcessingDialog = new ProcessingDialog(this);
        connect(p_ProcessingDialog, &ProcessingDialog::signalCancelRequested,
            this, &OCTScanResultsShow::slotCancelProcess);

        p_ProcessingDialog->setProcessType("分层");
        p_ProcessingDialog->setProgress(0.0);

        // 创建管理员模式专用分层线程
        p_AdminLayerThread = new DenoLayerThread(this, m_Record);
            

        // 连接信号到管理员模式的槽函数（使用参数传递数据）
        connect(p_AdminLayerThread, &DenoLayerThread::signalLayerProgress,
            this, &OCTScanResultsShow::slotAdminLayerProgress, Qt::QueuedConnection);
        connect(p_AdminLayerThread, &DenoLayerThread::signalLayerFinished,
            this, &OCTScanResultsShow::slotAdminLayerFinished, Qt::QueuedConnection);
        connect(p_AdminLayerThread, &DenoLayerThread::signalProcessLog,
            this, &OCTScanResultsShow::slotProcessLog, Qt::QueuedConnection);

        //p_AdminLayerThread->SetExamRecord(m_Record);
        p_AdminLayerThread->SetThreadMode(1);
        p_AdminLayerThread->start();
        ui->Btn_Delamination->setEnabled(false);
        // 模态显示对话框
        QApplication::processEvents();
        p_ProcessingDialog->exec();
    }
    else
    {
        // 已有分层数据，切换显示状态
        m_FlagLayerLine = !m_FlagLayerLine;
        ui->SingleEyeWidget->SetLargeLayerLineFlag(m_FlagLayerLine);
        ui->DoubleEyeWidget->SetDoubleLayerLineFlag(m_FlagLayerLine);
        ui->RandomEyeWidget->SetRanDomLayerLineFlag(m_FlagLayerLine);
        if (m_FlagLayerLine)
        {
            m_LayerLineData = LayerLineVec;
            ui->SingleEyeWidget->SetLayerLine(LayerLineVec);
            ui->Btn_Delamination->setChecked(true);
            //ui->Btn_Delamination->setDisabled(false);
            /*
            ui->Btn_Delamination->setStyleSheet(R"(
            border-radius: 8px;
	        background-color: #134447;
	        color: #f0f0f0;
	        border:2px solid #34b6bd;
        )");
        */
        }
        else
        {
            m_LayerLineData.clear();
            ui->SingleEyeWidget->ClearLayerTrendGraph();
            ui->DoubleEyeWidget->usedClearLayerLine();
            ui->RandomEyeWidget->usedClearLayerLine();
            ui->Btn_Delamination->setChecked(false);
            /*
            ui->Btn_Delamination->setStyleSheet(R"(
            border-radius: 8px;
	        background-color: rgba(45, 153, 161, 1);
	        color: #f0f0f0;
        )");
        */
        }
    }
}

void OCTScanResultsShow::slotBtnDenoisingClicked()
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 0)
    {
        if (m_infoButtonId != 0)
            return;
        auto path1 = ui->SingleEyeWidget->GetLargeTiffPath();
        if (path1.isEmpty())
        {
            return;
        }
        QFileInfo fileInfo111(path1);
        QString dirPath111 = fileInfo111.path();
        QDir originalDir(dirPath111);

        if (originalDir.exists())
        {
            // 先检查路径下是否有数据
            QStringList filters;
            filters << "*.tiff" << "*.tif";
            QStringList fileList = originalDir.entryList(filters, QDir::Files);
            fileList.removeAll("10086.tiff");
            if (fileList.isEmpty())
            {
                return;
            }
        }

        if (!m_isOkStatus)
            return;
    }
    else if (headID == 1)
    {

    }
    else if (headID == 2)
    {
        auto path1 = ui->DoubleEyeWidget->GetLeftTiffPath();
        auto path2 = ui->DoubleEyeWidget->GetRightTiffPath();
        if (path1.isEmpty() && path2.isEmpty())
        {
            return;
        }
    }
    else
    {
        return;
    }

    if (p_AdminDenoThread)
    {
        if (p_AdminDenoThread->isRunning())
        {
            return; // 正在处理中
        }
        disconnect(p_AdminDenoThread, nullptr, this, nullptr);
        delete p_AdminDenoThread;
        p_AdminDenoThread = nullptr;
        QApplication::processEvents();
        QThread::msleep(300);
    }

    if (p_AdminDenoThread2)
    {
        if (p_AdminDenoThread2->isRunning())
        {
            return; // 正在处理中
        }
        disconnect(p_AdminDenoThread2, nullptr, this, nullptr);
        delete p_AdminDenoThread2;
        p_AdminDenoThread2 = nullptr;
        QApplication::processEvents();
        QThread::msleep(300);
    }

    // 创建进度对话框
    if (p_ProcessingDialog)
    {
        delete p_ProcessingDialog;
        p_ProcessingDialog = nullptr;
    }
    p_ProcessingDialog = new ProcessingDialog(this);
    connect(p_ProcessingDialog, &ProcessingDialog::signalCancelRequested,
        this, &OCTScanResultsShow::slotCancelProcess);

    p_ProcessingDialog->setProcessType("去噪");
    p_ProcessingDialog->setProgress(0.0);

    // 获取图像总数
    QString filepath = SelectImagePath(m_Record);
    if (filepath == "/denoising")
    {
        qDebug() << "已经去噪完成";
        return;
    }
    filepath = m_Record.original_file_path + filepath;
    QDir dir(filepath);
    QStringList filters;
    filters << "*.tiff";
    dir.setNameFilters(filters);
    dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);
    dir.setSorting(QDir::Name);
    auto fileList = dir.entryInfoList();
    int totalFileCount = fileList.count();

    if (totalFileCount == 0) {
        slotProcessLog("错误：没有找到可处理的图像文件");
        return;
    }

    // 计算每个线程的处理范围
    int midPoint = totalFileCount / 2;
    int thread1End = midPoint;
    int thread2Start = midPoint;

    slotProcessLog(QString("启动双线程去噪：线程1处理 0-%1，线程2处理 %2-%3")
        .arg(thread1End - 1).arg(thread2Start).arg(totalFileCount - 1));

    // 重置完成计数和进度
    m_AdminDenoFinishedCount = 0;
    m_AdminDenoProcessed1 = 0;
    m_AdminDenoProcessed2 = 0;
    m_AdminDenoTotalCount = totalFileCount;

    //QElapsedTimer timer;
    //timer.start();

    p_AdminDenoThread = new DenoLayerThread(this, m_Record);
    /*connect(p_AdminDenoThread, &DenoLayerThread::signalDenoProgress,
        this, &OCTScanResultsShow::slotAdminDenoProgress, Qt::QueuedConnection);*/
    connect(p_AdminDenoThread, &DenoLayerThread::signalDenoProgressWithCount,
        this, &OCTScanResultsShow::slotAdminDenoProgressWithCount, Qt::QueuedConnection);
    connect(p_AdminDenoThread, &DenoLayerThread::signalDenoFinished,
        this, &OCTScanResultsShow::slotAdminDenoFinished, Qt::QueuedConnection);
    connect(p_AdminDenoThread, &DenoLayerThread::signalProcessLog,
        this, &OCTScanResultsShow::slotProcessLog, Qt::QueuedConnection);

    //p_AdminDenoThread->SetExamRecord(m_Record);
    p_AdminDenoThread->SetThreadMode(0);
    p_AdminDenoThread->SetDenoisingRange(0, thread1End, totalFileCount);

    p_AdminDenoThread2 = new DenoLayerThread(this, m_Record);
    /*connect(p_AdminDenoThread2, &DenoLayerThread::signalDenoProgress,
        this, &OCTScanResultsShow::slotAdminDenoProgress2, Qt::QueuedConnection);*/
    connect(p_AdminDenoThread2, &DenoLayerThread::signalDenoProgressWithCount,
        this, &OCTScanResultsShow::slotAdminDenoProgressWithCount2, Qt::QueuedConnection);
    connect(p_AdminDenoThread2, &DenoLayerThread::signalDenoFinished,
        this, &OCTScanResultsShow::slotAdminDenoFinished2, Qt::QueuedConnection);
    connect(p_AdminDenoThread2, &DenoLayerThread::signalProcessLog,
        this, &OCTScanResultsShow::slotProcessLog, Qt::QueuedConnection);

    //p_AdminDenoThread2->SetExamRecord(m_Record);
    p_AdminDenoThread2->SetThreadMode(0);
    p_AdminDenoThread2->SetDenoisingRange(thread2Start, totalFileCount, totalFileCount);

    ui->Btn_Denoising->setEnabled(false);

    p_AdminDenoThread->start();
    p_AdminDenoThread2->start();

    slotProcessLog("双线程去噪已启动");

    // 模态显示对话框
    p_ProcessingDialog->exec();
    //qint64 elapsedMs = timer.elapsed();
    //qDebug() << "The total time spent on denoising is" << elapsedMs;
}

void OCTScanResultsShow::slotBtnTwoPointRangeClicked()
{
    /*if (!m_isOkStatus)
    {
        return;
    }*/
    QString path = "";
    if (m_infoButtonId == 0 || m_infoButtonId == 4)
    {
        path = ui->SingleEyeWidget->GetLargeTiffPath();
    }
    else if (m_infoButtonId == 3)
    {
        OCTAPrintWidget* octaWidget = ui->SingleEyeWidget->GetOCTAPrintWidget();
        if (!octaWidget)
        {
            return;
        }
        path = octaWidget->GetSelectedImagePath();
    }
    
    if (path.isEmpty())
    {
        return;
    }

    if (!m_measureDialog) {
        m_measureDialog = std::make_unique<MeasureOperaDialog>();
    }
	m_measureDialog->setTiffPath(path, m_Record);
	m_measureDialog->setLeadingLineStatus(ui->checkBox_LeadingLine->checkState(), ui->SingleEyeWidget->GetUnifiedVerticalLineOffX());
    //m_measureDialog->setMeasureInfo(m_Record);
    m_measureDialog->showMeasureDialog();
}

void OCTScanResultsShow::slotBtnProportScaleClicked()
{
    if (!m_isOkStatus)
    {
        return;
    }
    m_LeadingLine = false;
    ui->SingleEyeWidget->SetLargerTiffScaleType(1);
    ui->RandomEyeWidget->SetRanDomScaleType(1);
    ui->DoubleEyeWidget->SetDoubleScaleType(1);
    //PrintReportDialogInstance->SetPrintDialogScale(1);
    ui->checkBox_LeadingLine->setChecked(false);
    ui->checkBox_LeadingLine->setEnabled(false);
}

void OCTScanResultsShow::slotBtnPhysicalScaleClicked()
{
    if (!m_isOkStatus)
    {
        return;
    }
    ui->SingleEyeWidget->SetLargerTiffScaleType(2);
    ui->RandomEyeWidget->SetRanDomScaleType(2);
    ui->DoubleEyeWidget->SetDoubleScaleType(2);
    //PrintReportDialogInstance->SetPrintDialogScale(2);
}

void OCTScanResultsShow::slotBtnAdaptiveScaleClicked()
{
    if (!m_isOkStatus)
    {
        return;
    }
    m_LeadingLine = true;
    ui->SingleEyeWidget->SetLargerTiffScaleType(3);
    ui->RandomEyeWidget->SetRanDomScaleType(3);
    ui->DoubleEyeWidget->SetDoubleScaleType(3);
    //PrintReportDialogInstance->SetPrintDialogScale(3);
    ui->checkBox_LeadingLine->setChecked(m_isLeadingLineVisible);
    ui->checkBox_LeadingLine->setEnabled(true);
}

void OCTScanResultsShow::slotSetSliderTiff(const int& index)
{
    if (m_infoButtonId == 3)
    {
        return;
    }
	auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

	// ========== 双眼/随访模式防递归，索引未变只刷新页码 ==========
	if ((headID == 1 || headID == 2) && m_currentImageIndex == index)
	{
		UpdatePlaybackControls();
		UpdateLabelPage();
		return;
	}
    m_currentImageIndex = index;
    //UpdateImageDisplayByIndex(index);
    UpdatePlaybackControls();
    UpdateLabelPage();
}

void OCTScanResultsShow::slotResetScanModelInfo(int exam_id, int record_id)
{
    /*if(!EnsureSwitchConfirmed())
    {
        return;
    }*/
    CleanupCurrentRecordData();
    auto eReport = ExamReportManager::GetInstance()->getReportById(exam_id);
    auto eRecord = ExamRecordManager::GetInstance()->getRecordById(record_id);
    if (!eReport)
    {
        ExamReport report;
        ExamRecord record;
        m_Report = report;
        m_Record = record;
    }
    else
    {
        m_Report = *eReport;
        m_Record = *eRecord;
    }
	if (m_Record.eye_type == 0)
	{
		m_doubleSliderBinding = DoubleSliderBinding::Left;
	}
	else
	{
		m_doubleSliderBinding = DoubleSliderBinding::Right;
	}
    ui->SingleEyeWidget->SetSingPatientInfo(m_Report, m_Record);
    //PrintReportDialogInstance->SetPatientInfoDialog(m_Record, m_Report);
    if (!m_measureDialog) {
        m_measureDialog = std::make_unique<MeasureOperaDialog>();
    }
    //m_measureDialog->setMeasureInfo(m_Record);
    ui->InfoWidget->SetPatientInfo(m_Report, m_Record);
    ui->ResultShowHead->SetHeadPatientInfo(m_Record, m_Report);

    MkAllNeedDirAndFiles();

    m_fileCount = 0;
    QString path = m_Record.original_file_path + SelectImagePath(m_Record);
    QDirIterator it(path, QStringList() << "*.tiff", QDir::Files/*, QDirIterator::Subdirectories*/);
    while (it.hasNext())
    {
        it.next();
        if (!it.fileName().contains("10086.tiff"))
        {
            m_fileCount++;
        }
    }
   
    m_totalImageCount = m_fileCount;
    m_currentImageIndex = 0;

    //UpdateImageDisplayByIndex(0);
    UpdatePlaybackControls();
    UpdateLabelPage();
}

void OCTScanResultsShow::slotDoubleScanModelClicked(const QString& ScanMode, const QString& Date, const int& EyeInfo)
{
    // ---------- 先查即将加载的新记录是什么模式 ----------
    const ExamItem* newItemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
    QString newMode = newItemPtr ? newItemPtr->mode : "";

    // ---------- 在加载数据前，先把另一边布局同步过来 ----------
    ui->DoubleEyeWidget->SyncOtherSideLayout(EyeInfo, newMode);

    if (EyeInfo == 0)
    {
        m_doubleSliderBinding = DoubleSliderBinding::Left;
        ui->DoubleEyeWidget->SetDoublePatientLeftInfo(m_Record); 
    }
    else
    {
        m_doubleSliderBinding = DoubleSliderBinding::Right;
        ui->DoubleEyeWidget->SetDoublePatientRightInfo(m_Record);
    }

    m_doubleLeftPicCount = ui->DoubleEyeWidget->GetLeftPicNumber();
    m_doubleRightPicCount = ui->DoubleEyeWidget->GetRightPicNumber();

    if (m_doubleSliderBinding == DoubleSliderBinding::Left)
        m_totalImageCount = m_doubleLeftPicCount;
    else
        m_totalImageCount = m_doubleRightPicCount;

    //m_currentImageIndex = 0;
    if (m_totalImageCount > 0)
        m_isOkStatus = true;

    UpdatePlaybackControls();
    UpdateLabelPage();
    ui->DoubleEyeWidget->SetVerticalLineVisible(m_isLeadingLineVisible);
}

void OCTScanResultsShow::slotDenoSliderMaxValue(int maxValue)
{
    //ui->LayerOrDenoSlider->setMinimum(1);
    //ui->LayerOrDenoSlider->setMaximum(maxValue);
}

void OCTScanResultsShow::slotDenoSliderCurValue(int value)
{
    //ui->LayerOrDenoSlider->setValue(value + 1);
}

void OCTScanResultsShow::slotDenoFinished()
{
    if (CurrentIsDenois(m_Record) == 1 || CurrentIsDenois(m_Record) == 3)
        ui->Btn_Denoising->setEnabled(false);
    else
        ui->Btn_Denoising->setEnabled(true);
    
    //更新显示
    ui->SingleEyeWidget->AddOriginDisplayTiffWidget();

    delete p_DenoThread;
    p_DenoThread = nullptr;
}

void OCTScanResultsShow::slotLayerSliderMaxValue(int maxValue)
{
    //ui->LayerOrDenoSlider->setMinimum(1);
    //ui->LayerOrDenoSlider->setMaximum(maxValue);
}

void OCTScanResultsShow::slotLayerSliderCurValue(int value)
{
    //ui->LayerOrDenoSlider->setValue(value + 1);
} 

void OCTScanResultsShow::slotLayerFinish()
{
    auto LayerLineDirVec = p_LayerThread->GetLayerLineDirVec();
    //将分层数据读写进文件
    QString filename = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
    LayerHandle::SaveLayerSegData(LayerLineDirVec, filename.toStdString());

    m_FlagLayerLine = true;

    m_LayerLineData = LayerLineDirVec;
    /*
    ui->SingleEyeWidget->SetLargeLayerLineFlag(true);
    ui->DoubleEyeWidget->SetDoubleLayerLineFlag(true);
    ui->RandomEyeWidget->SetRanDomLayerLineFlag(true);
    */

    //绘制分层线和厚度趋势图
    if (m_FlagLayerLine)
    {
        ui->SingleEyeWidget->SetLayerLine(LayerLineDirVec);
    }
    ui->Btn_Delamination->setEnabled(true);
    ui->Btn_Delamination->setChecked(true);
    /*
    ui->Btn_Delamination->setStyleSheet(R"(
            border-radius: 8px;
	        background-color: #134447;
	        color: #f0f0f0;
	        border:2px solid #34b6bd;
        )");
    */
    delete p_LayerThread;
    p_LayerThread = nullptr;
   
}

void OCTScanResultsShow::slotPicChange(const int& index)
{
    //获取头部按钮选中id
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 1 || headID == 2)
    {
        slotSetSliderTiff(index);
    }
}

void OCTScanResultsShow::slotDoubleEyeActiveChange(bool isLeftEye, int index)
{
    if (m_isPlaying)
    {
        slotBtnPauseClicked();
    }

    m_doubleSliderBinding = isLeftEye ? DoubleSliderBinding::Left : DoubleSliderBinding::Right;

    int newTotalCount = isLeftEye ? ui->DoubleEyeWidget->GetLeftPicNumber() : ui->DoubleEyeWidget->GetRightPicNumber();

    m_currentImageIndex = (index >= 0 && index < newTotalCount) ? index : 0;
    m_totalImageCount = newTotalCount;

    //UpdateImageDisplayByIndex(m_currentImageIndex);
    UpdatePlaybackControls();
    UpdateLabelPage();
}

void OCTScanResultsShow::slotRandomEyeActiveChange(bool isLastEye, int index)
{
    if (m_isPlaying)
    {
        slotBtnPauseClicked();
    }

    m_randomSliderBinding = isLastEye ? RandomSliderBinding::Last : RandomSliderBinding::Now;

    int newTotalCount = isLastEye ? ui->RandomEyeWidget->GetLastPicNumber() : ui->RandomEyeWidget->GetNowPicNumber();

    m_currentImageIndex = (index >= 0 && index < newTotalCount) ? index : 0;;
    m_totalImageCount = newTotalCount;

    //UpdateImageDisplayByIndex(m_currentImageIndex);
    UpdatePlaybackControls();
    UpdateLabelPage();
}

void OCTScanResultsShow::slotEnfaceGenerated(bool success, const QString& enfacePath)
{
    if (success)
    {
        slotProcessLog(QString("enface 图像生成成功"));

        // 触发图像显示更新（ScanStructWidget 会自动检测并显示 enface）
        // 如果当前显示的是结构显示界面，需要刷新显示
        if (m_infoButtonId == 0 && ui->stackedWidget->currentIndex() == 0)
        {
            ui->SingleEyeWidget->SetSingleEyeShow(0);
            UpdateImageDisplay();
        }
    }
    else
    {
        slotProcessLog(QString("enface 图像生成失败"));
        QMessageBox::warning(this, QString("warning"),
            QString("The enface image generation failed. Please check if the original image exists."));

        // 生成失败时，检查数据并清理界面
        if (m_infoButtonId == 0 && ui->stackedWidget->currentIndex() == 0)
        {
            // 检查路径下是否有数据
            // QString path = m_Record.original_file_path + SelectImagePath(m_Record);
            QString path = m_Record.original_file_path + "/original";
            QDir dir(path);
            QStringList filters;
            filters << "*.tiff" << "*.tif";
            QStringList fileList = dir.entryList(filters, QDir::Files);
            fileList.removeAll("10086.tiff");

            if (fileList.isEmpty())
            {
                // 没有数据，清理界面并更新 labelTiffNum
                ui->SingleEyeWidget->ClearDisplayTiffWidget();
                m_fileCount = 0;
                m_totalImageCount = 0;
                m_currentImageIndex = 0;
                UpdatePlaybackControls();
                UpdateLabelPage();
                slotProcessLog("没有找到有效的图像文件，请检查该路径");
            }
        }
    }
}

void OCTScanResultsShow::slotHandleNoData()
{
    m_fileCount = 0;
    m_totalImageCount = 0;
    m_currentImageIndex = 0;
    UpdatePlaybackControls();
    UpdateLabelPage();
    slotProcessLog("没有找到有效的图像文件，请检查该路径");
}

void OCTScanResultsShow::slotEnfacePausePlay()
{
    if (m_isPlaying)
    {
        slotBtnPauseClicked();
    }
}

void OCTScanResultsShow::slotTailorHandle(bool checked)
{
    ui->btn_reset->setVisible(checked);
}

void OCTScanResultsShow::slotETDRSCheckBoxToggled(bool checked)
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 0)
    {
        ui->SingleEyeWidget->SetEtdrs(checked);
    }
    if (checked)
    {
        ui->gridShow->setChecked(false);
    }
}

void OCTScanResultsShow::slotGridCheckBoxToggled(bool checked)
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 0)
    {
        ui->SingleEyeWidget->SetGrid(checked);
    }
    if (checked)
    {
        ui->etdrsShow->setChecked(false);
    }
}

void OCTScanResultsShow::slotDataCheckBoxToggled(bool checked)
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 0)
    {
        ui->SingleEyeWidget->SetData(checked);
    }
}

void OCTScanResultsShow::slotautoCalCenterToggled(bool checked)
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 0)
    {
        ui->SingleEyeWidget->SetAutoCalCenter(checked);
    }
}

void OCTScanResultsShow::slotThickMapCheckBoxToggled(bool checked)
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
    if (headID == 0)
    {
        ui->SingleEyeWidget->SetThickMap(checked);
    }
    if (checked)
    {
        ui->etdrsShow->setCheckable(true);
        ui->gridShow->setCheckable(true);
    }
    else
    {
        ui->etdrsShow->setChecked(false);
        ui->etdrsShow->setCheckable(false);
        ui->gridShow->setChecked(false);
        ui->gridShow->setCheckable(false);
    }
}


void OCTScanResultsShow::slotLeadingLineCheckBoxToggled(bool checked)
{
    if(m_LeadingLine)
        m_isLeadingLineVisible = checked;

    // 获取当前头部按钮选中的模式
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

    if (headID == 0)
    {
        // 单眼模式：控制 LargerTiffWidget 和 AxesDisplayWidget 中的竖线
        ui->SingleEyeWidget->SetVerticalLineVisible(checked);
    }
    else if (headID == 1)
    {
        // 随访模式
        ui->RandomEyeWidget->SetVerticalLineVisible(checked);
    }
    else if (headID == 2)
    {
        // 双眼模式
        ui->DoubleEyeWidget->SetVerticalLineVisible(checked);
    }
}

void OCTScanResultsShow::slotAxesDelaminationToggled(bool checked)
{
    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

    if (checked)
    {
        // ==================== 单眼模式 ====================
        if (headID == 0)
        {
            bool hasImage = !ui->SingleEyeWidget->GetLargeTiffPath().isEmpty();
            if (!hasImage)
            {
                ui->CheckBox_AxesDelamination->blockSignals(true);
                ui->CheckBox_AxesDelamination->setChecked(false);
                ui->CheckBox_AxesDelamination->blockSignals(false);
                ui->Btn_Delamination->setChecked(false);

                slotProcessLog(tr("警告：单眼模式当前没有加载图像，无法显示分层线"));
                QMessageBox::warning(this, QString("警告"),
                    QString(tr("单眼模式：当前没有加载图像，无法显示分层线。")));
                return;
            }

            QString fileName = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
            auto LayerLineVec = LayerHandle::GetLayerSegData(fileName.toStdString());

            if (LayerLineVec.empty())
            {
                ui->CheckBox_AxesDelamination->blockSignals(true);
                ui->CheckBox_AxesDelamination->setChecked(false);
                ui->CheckBox_AxesDelamination->blockSignals(false);
                ui->Btn_Delamination->setChecked(false);

                slotProcessLog(tr("警告：单眼模式未找到分层数据"));
                QMessageBox::warning(this, QString("警告"),
                    QString(tr("单眼模式：未找到分层数据，请先进行分层处理。")));
                return;
            }

            m_FlagLayerLine = true;
            m_LayerLineData = LayerLineVec;
            ui->SingleEyeWidget->SetLargeLayerLineFlag(true);
            ui->SingleEyeWidget->SetLayerLine(LayerLineVec);
            ui->Btn_Delamination->setChecked(true);
            slotProcessLog(tr("单眼模式分层线显示已开启"));
        }
        // ==================== 随访模式 ====================
        else if (headID == 1)
        {
            bool lastHasImage = !ui->RandomEyeWidget->GetLastTiffPath().isEmpty();
            bool nowHasImage = !ui->RandomEyeWidget->GetNowTiffPath().isEmpty();

            // 两个界面都没图，直接阻断
            if (!lastHasImage && !nowHasImage)
            {
                ui->CheckBox_AxesDelamination->blockSignals(true);
                ui->CheckBox_AxesDelamination->setChecked(false);
                ui->CheckBox_AxesDelamination->blockSignals(false);
                ui->Btn_Delamination->setChecked(false);

                slotProcessLog(tr("警告：随访模式当前没有加载图像，无法显示分层线"));
                QMessageBox::warning(this, QString("警告"),
                    QString(tr("随访模式：以前/现在界面均未加载图像，无法显示分层线。")));
                return;
            }

            // 分别检查两个路径下的分层线文件
            QStringList missingList;
            bool lastHasLayer = false;
            bool nowHasLayer = false;

            if (lastHasImage)
            {
                QString lastPath = ui->RandomEyeWidget->GetLastOriginalPath() + "/LayerSeg/layerseg.bin";
                auto lastVec = LayerHandle::GetLayerSegData(lastPath.toStdString());
                lastHasLayer = !lastVec.empty();
                if (!lastHasLayer)
                    missingList << tr("随访（以前）：未找到分层数据");
            }
            else
            {
                missingList << tr("随访（以前）：未加载图像");
            }

            if (nowHasImage)
            {
                QString nowPath = ui->RandomEyeWidget->GetNowOriginalPath() + "/LayerSeg/layerseg.bin";
                auto nowVec = LayerHandle::GetLayerSegData(nowPath.toStdString());
                nowHasLayer = !nowVec.empty();
                if (!nowHasLayer)
                    missingList << tr("随访（现在）：未找到分层数据");
            }
            else
            {
                missingList << tr("随访（现在）：未加载图像");
            }

            // 两个界面都无法显示层线（都没图或都没数据），强制取消勾选
            if ((!lastHasImage || !lastHasLayer) && (!nowHasImage || !nowHasLayer))
            {
                ui->CheckBox_AxesDelamination->blockSignals(true);
                ui->CheckBox_AxesDelamination->setChecked(false);
                ui->CheckBox_AxesDelamination->blockSignals(false);
                ui->Btn_Delamination->setChecked(false);

                QString msg = tr("随访模式：以下界面无法显示分层线：\n") + missingList.join("\n");
                slotProcessLog("警告：" + msg);
                QMessageBox::warning(this, tr("警告"), msg);
                return;
            }

            // 部分缺失：提示清楚哪个界面没有，但不阻断正常显示
            if (!missingList.isEmpty())
            {
                QString msg = tr("随访模式：以下界面无法显示分层线：\n")
                    + missingList.join("\n")
                    + tr("\n\n其余界面将正常显示分层线。");
                slotProcessLog("警告：" + msg);
                QMessageBox::warning(this, QString("警告"), msg);
            }

            m_FlagLayerLine = true;
            ui->RandomEyeWidget->SetRanDomLayerLineFlag(true);   // 内部自动分别加载
            ui->Btn_Delamination->setChecked(true);
            slotProcessLog("随访模式分层线显示已开启");
        }
        // ==================== 双眼模式 ====================
        else if (headID == 2)
        {
            bool leftHasImage = !ui->DoubleEyeWidget->GetLeftTiffPath().isEmpty();
            bool rightHasImage = !ui->DoubleEyeWidget->GetRightTiffPath().isEmpty();

            // 两个界面都没图，直接阻断
            if (!leftHasImage && !rightHasImage)
            {
                ui->CheckBox_AxesDelamination->blockSignals(true);
                ui->CheckBox_AxesDelamination->setChecked(false);
                ui->CheckBox_AxesDelamination->blockSignals(false);
                ui->Btn_Delamination->setChecked(false);

                slotProcessLog(tr("警告：双眼模式当前没有加载图像，无法显示分层线"));
                QMessageBox::warning(this, QString("警告"),
                    QString(tr("双眼模式：左眼/右眼界面均未加载图像，无法显示分层线。")));
                return;
            }

            // 分别检查两个路径下的分层线文件
            QStringList missingList;
            bool leftHasLayer = false;
            bool rightHasLayer = false;

            if (leftHasImage)
            {
                QString leftPath = ui->DoubleEyeWidget->GetLeftOriginalPath() + "/LayerSeg/layerseg.bin";
                auto leftVec = LayerHandle::GetLayerSegData(leftPath.toStdString());
                leftHasLayer = !leftVec.empty();
                if (!leftHasLayer)
                    missingList << tr("双眼（左眼/OS）：未找到分层数据");
            }
            else
            {
                missingList << tr("双眼（左眼/OS）：未加载图像");
            }

            if (rightHasImage)
            {
                QString rightPath = ui->DoubleEyeWidget->GetRightOriginalPath() + "/LayerSeg/layerseg.bin";
                auto rightVec = LayerHandle::GetLayerSegData(rightPath.toStdString());
                rightHasLayer = !rightVec.empty();
                if (!rightHasLayer)
                    missingList << tr("双眼（右眼/OD）：未找到分层数据");
            }
            else
            {
                missingList << tr("双眼（右眼/OD）：未加载图像");
            }

            // 两个界面都无法显示层线，强制取消勾选
            if ((!leftHasImage || !leftHasLayer) && (!rightHasImage || !rightHasLayer))
            {
                ui->CheckBox_AxesDelamination->blockSignals(true);
                ui->CheckBox_AxesDelamination->setChecked(false);
                ui->CheckBox_AxesDelamination->blockSignals(false);
                ui->Btn_Delamination->setChecked(false);

                QString msg = tr("双眼模式：以下界面无法显示分层线：\n") + missingList.join("\n");
                slotProcessLog("警告：" + msg);
                QMessageBox::warning(this, QString("警告"), msg);
                return;
            }

            // 部分缺失：提示清楚哪个界面没有，但不阻断正常显示
            if (!missingList.isEmpty())
            {
                QString msg = tr("双眼模式：以下界面无法显示分层线：\n")
                    + missingList.join("\n")
                    + tr("\n\n其余界面将正常显示分层线。");
                slotProcessLog("警告：" + msg);
                QMessageBox::warning(this, tr("警告"), msg);
            }

            m_FlagLayerLine = true;
            ui->DoubleEyeWidget->SetDoubleLayerLineFlag(true);  // 内部自动分别加载
            ui->Btn_Delamination->setChecked(true);
            slotProcessLog(tr("双眼模式分层线显示已开启"));
        }
    }
    else
    {
        // ==================== 取消勾选：统一清除所有界面 ====================
        m_FlagLayerLine = false;
        m_LayerLineData.clear();

        ui->SingleEyeWidget->SetLargeLayerLineFlag(false);
        ui->SingleEyeWidget->ClearLayerTrendGraph();

        ui->DoubleEyeWidget->SetDoubleLayerLineFlag(false);
        ui->DoubleEyeWidget->usedClearLayerLine();

        ui->RandomEyeWidget->SetRanDomLayerLineFlag(false);
        ui->RandomEyeWidget->usedClearLayerLine();

        ui->Btn_Delamination->setChecked(false);
        slotProcessLog(tr("分层线显示已关闭"));
    }
}

void OCTScanResultsShow::slotFollowUpRecordSelected(bool isLastRecord, const ExamRecord& record)
{
	// 仅在随访模式下响应
	if (ui->ResultShowHead->GetBtnGroupCheckedId() != 1)
		return;

	if (isLastRecord) {
		// 设置"以前"
		m_RanDomRecord = record;
		ui->RandomEyeWidget->SetRanDomPatientLastInfo(record);
        auto eReport = ExamReportManager::GetInstance()->getReportById(record.exam_id);
        PrintReportDialogInstance->SetPatientInfoDialog(record, *eReport);
	}
	else {
		// 设置"现在"（内部会自动校验 mode_id、eye_type、时间）
		bool ok = ui->RandomEyeWidget->SetRanDompatientNowInfo(record);
		if (ok) {
			ui->InfoWidget->LockFollowUpSelection();  // 成功后锁死
		}
	}

	// 同步播放控制参数
	m_randomLastPicCount = ui->RandomEyeWidget->GetLastPicNumber();
	m_randomNowPicCount = ui->RandomEyeWidget->GetNowPicNumber();

	m_totalImageCount = (m_randomSliderBinding == RandomSliderBinding::Last)
		? m_randomLastPicCount : m_randomNowPicCount;
	m_currentImageIndex = 0;
	m_isOkStatus = (m_totalImageCount > 0);

	UpdatePlaybackControls();
	UpdateLabelPage();
}

void OCTScanResultsShow::slotUpdateSliderAndLabel(int maxValue, int curIndex)
{
    if (m_infoButtonId == 3)
    {
        return;
    }

    m_totalImageCount = maxValue + 1;
    m_currentImageIndex = curIndex;

    //UpdateImageDisplayByIndex(curIndex);
    UpdatePlaybackControls();
    UpdateLabelPage();
}

void OCTScanResultsShow::slotOCTAModeActivated()
{
    // 获取OCTAPrintWidget的TIFF文件列表
    OCTAPrintWidget* octaWidget = ui->SingleEyeWidget->GetOCTAPrintWidget();
    if (!octaWidget)
        return;
    
    ui->widget_play->hide();
    ui->label_page->hide();
}

bool OCTScanResultsShow::IsDenoiseComplete()
{
    QString originalPath = m_Record.original_file_path + "/original";
    QString denoisingPath = m_Record.original_file_path + "/denoising";

    QDir originalDir(originalPath);
    QDir denoisingDir(denoisingPath);

    originalDir.setNameFilters(QStringList() << "*.tiff");
    originalDir.setFilter(QDir::Files | QDir::NoDotAndDotDot);

    denoisingDir.setNameFilters(QStringList() << "*.tiff");
    denoisingDir.setFilter(QDir::Files | QDir::NoDotAndDotDot);

    QStringList originalFiles = originalDir.entryList();
    originalFiles.removeAll("10086.tiff");  // 移除特定文件名

    QStringList denoisingFiles = denoisingDir.entryList();

    int originalCount = originalFiles.count();
    int denoisingCount = denoisingFiles.count();

    //return (denoisingCount > 0 && denoisingCount == originalCount);
    return (denoisingCount > 0 && ((originalCount - denoisingCount) < 4));
}

bool OCTScanResultsShow::IsLayerSegComplete()
{
    QString lsyerFile = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
    QFileInfo fileInfo(lsyerFile);

    return (fileInfo.exists() && fileInfo.size() > 0);
}

bool OCTScanResultsShow::CheckAndConfirmSwitch()
{
    // 如果正在等待线程停止，拒绝新的切换请求
    if (m_IsWaitingForThreadStop || m_IsCleaningThread)
    {
        QMessageBox::information(this, "提示", "正在停止当前操作，请稍候...");
        return false;
    }

    if (!m_IsProcessing)
    {
        return true; // 未处于处理状态，直接返回
    }

    QMessageBox msgBox(this);
    msgBox.setWindowTitle("提示");
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setText("正在进行数据处理");
    msgBox.setInformativeText("当前正在进行去噪或分层处理，是否取消当前操作?\n"
        "点击\"确定\"将取消处理并删除未完成数据。");

    QPushButton* okBtn = msgBox.addButton("确定", QMessageBox::AcceptRole);
    QPushButton* cancelBtn = msgBox.addButton("取消", QMessageBox::RejectRole);

    msgBox.setDefaultButton(cancelBtn);
    msgBox.exec();

    if (msgBox.clickedButton() == okBtn)
    {
        // 用户确认取消操作
        slotProcessLog("用户请求取消操作，正在停止线程...");

        // 设置等待标志
        m_IsWaitingForThreadStop = true;

        // 发送停止信号给所有线程（非阻塞）
        if (p_DenoThread && p_DenoThread->isRunning())
        {
            p_DenoThread->RequestStop();
            slotProcessLog("已发送去噪线程停止请求");
        }
        if (p_LayerThread && p_LayerThread->isRunning())
        {
            p_LayerThread->RequestStop();
            slotProcessLog("已发送分层线程停止请求");
        }
        if (p_AlignmentThread && p_AlignmentThread->isRunning())
        {
            p_AlignmentThread->RequestStop();
            slotProcessLog("已发送对齐线程停止请求");
        }
        // 处理管理员模式线程
        if (p_AdminDenoThread && p_AdminDenoThread->isRunning())
        {
            p_AdminDenoThread->RequestStop();
            slotProcessLog("已发送管理员去噪线程停止请求");
        }
        if (p_AdminLayerThread && p_AdminLayerThread->isRunning())
        {
            p_AdminLayerThread->RequestStop();
            slotProcessLog("已发送管理员分层线程停止请求");
        }

        // 启动定时器异步检查线程状态（每200ms检查一次）
        p_CheckThreadTimer->start(200);

        // 显示轻量级进度提示
        if (ui->ProcessLogWidget)
        {
            ui->ProcessLogWidget->setVisible(true);
        }
        if (ui->ProcessLogEdit)
        {
            ui->ProcessLogEdit->setVisible(true);
        }

        return true;
    }

    return false; // 用户取消操作
}

void OCTScanResultsShow::slotProcessLog(const QString& log)
{
    if (ui->ProcessLogEdit)
    {
        QString timestamp = QDateTime::currentDateTime().toString("[hh:mm:ss]");
        ui->ProcessLogEdit->append(timestamp + "：" + log);

        // 自动滚动到底部
        QTextCursor cursor = ui->ProcessLogEdit->textCursor();
        cursor.movePosition(QTextCursor::End);
        ui->ProcessLogEdit->setTextCursor(cursor);
    }
}

void OCTScanResultsShow::slotLayerThreadFinished()
{
    m_LayerFinishCount = 1;
    slotProcessLog("分层线程已完成");

    //slotDenoThreadFinished();
    OnAllProcessingFinished();
}


void OCTScanResultsShow::slotCheckThreadStatus()
{
    if (m_isAdmin == 0 && m_infoButtonId == 0)
        PrepareStructViewShell();
    if (m_infoButtonId == 3)
    {
        ui->ProcessLogWidget->setVisible(false);
        ui->ProcessLogEdit->setVisible(false);
    }
    else
    {
        ui->ProcessLogWidget->setVisible(true);
        ui->ProcessLogEdit->setVisible(true);
    }
    // 检查所有线程是否已经停止
    bool denoStopped = !p_DenoThread || !p_DenoThread->isRunning();
    bool layerStopped = !p_LayerThread || !p_LayerThread->isRunning();
    bool alignmentStopped = !p_AlignmentThread || !p_AlignmentThread->isRunning();
    bool adminDenoStopped = !p_AdminDenoThread || !p_AdminDenoThread->isRunning();
    bool adminLayerStopped = !p_AdminLayerThread || !p_AdminLayerThread->isRunning();

    if (!denoStopped || !layerStopped || !alignmentStopped || !adminDenoStopped || !adminLayerStopped)
    {
        // 线程仍在运行，继续等待
        slotProcessLog("等待线程停止...");
        return;
    }

    // 所有线程已停止，执行清理
    p_CheckThreadTimer->stop();

    slotProcessLog("线程已停止，开始清理资源");

    cleanupAllThreads();

    // 重置状态
    //m_IsProcessing = false;
    m_IsWaitingForThreadStop = false;

    // 恢复按钮状态
    if (m_LayerFinishCount == 1)
    {
        ui->Btn_Delamination->setEnabled(true);
    }
    else
    {
        //ui->Btn_Delamination->setEnabled(false);
    }
    if (CurrentIsDenois(m_Record) == 1 || CurrentIsDenois(m_Record) == 3)
        ui->Btn_Denoising->setEnabled(false);
    else
        ui->Btn_Denoising->setEnabled(true);

    slotProcessLog("==========清理完成==========");

    // 如果有待执行的操作，执行它
    if (m_PendingAction)
    {
        slotProcessLog("执行待执行的操作...");
        auto action = m_PendingAction;
        m_PendingAction = nullptr;
        action();
    }
}

void OCTScanResultsShow::slotUserCheckThreadStatus()
{
    if (m_infoButtonId == 3)
    {
        ui->ProcessLogWidget->setVisible(false);
        ui->ProcessLogEdit->setVisible(false);
    }
    else
    {
        ui->ProcessLogWidget->setVisible(true);
        ui->ProcessLogEdit->setVisible(true);
    }
    // 检查所有线程是否已经停止
    bool denoStopped = !p_DenoThread || !p_DenoThread->isRunning();
    bool layerStopped = !p_LayerThread || !p_LayerThread->isRunning();
    bool alignmentStopped = !p_AlignmentThread || !p_AlignmentThread->isRunning();
    bool adminDenoStopped = !p_AdminDenoThread || !p_AdminDenoThread->isRunning();
    bool adminDenoStopped2 = !p_AdminDenoThread2 || !p_AdminDenoThread2->isRunning();
    bool adminLayerStopped = !p_AdminLayerThread || !p_AdminLayerThread->isRunning();

    if (!denoStopped || !layerStopped || !alignmentStopped || !adminDenoStopped || !adminDenoStopped2 || !adminLayerStopped)
    {
        // 线程仍在运行，继续等待
        slotProcessLog("等待线程停止...");
        return;
    }

    // 所有线程已停止，执行清理
    p_UserCheckThreadTimer->stop();

    slotProcessLog("线程已停止，开始清理资源");

    cleanupAllThreads();

    // 重置状态
    //m_IsProcessing = false;
    m_IsWaitingForThreadStop = false;

    slotProcessLog("==========取消操作清理完成==========");

    // 处理状态重置
    m_IsProcessing = false;
    m_AlignmentFinishCount = 0;
    m_DenoFinishCount = 0;
    m_LayerFinishCount = 0;

    // 按钮状态恢复
    ui->Btn_Delamination->setEnabled(true);
    if (m_FlagLayerLine)
    {
        ui->Btn_Delamination->setChecked(true);
    }
    else
    {
        ui->Btn_Delamination->setChecked(false);
    }
        
    ui->Btn_Denoising->setEnabled(true);

    // 延迟重新检查按钮状态，确保文件清理完成
    QTimer::singleShot(500, this, [this]() {
        // 重新检查文件状态并更新按钮
        if (CurrentIsDenois(m_Record) == 1 || CurrentIsDenois(m_Record) == 3)
            ui->Btn_Denoising->setEnabled(false);
        else
            ui->Btn_Denoising->setEnabled(true);

        });
}

void OCTScanResultsShow::slotAdminDenoProgress(double progress)
{
    if (p_ProcessingDialog)
    {
        p_ProcessingDialog->setProgress(progress);
    }
}

void OCTScanResultsShow::slotAdminDenoProgressWithCount(int processedCount, int totalCount)
{
    m_AdminDenoProcessed1 = processedCount;
    m_AdminDenoTotalCount = totalCount;

    // 计算总进度：两个线程已处理的图像总数 / 总图像数量
    int totalProcessed = m_AdminDenoProcessed1 + m_AdminDenoProcessed2;
    double totalProgress = (totalCount > 0) ?
        (static_cast<double>(totalProcessed) / totalCount * 100.0) : 0.0;
    totalProgress = std::min(totalProgress, 100.0);

    if (p_ProcessingDialog)
    {
        p_ProcessingDialog->setProgress(totalProgress);
    }
}

void OCTScanResultsShow::slotAdminDenoProgress2(double progress)
{
}

void OCTScanResultsShow::slotAdminDenoProgressWithCount2(int processedCount, int totalCount)
{
    m_AdminDenoProcessed2 = processedCount;
    m_AdminDenoTotalCount = totalCount;

    // 计算总进度：两个线程已处理的图像总数 / 总图像数量
    int totalProcessed = m_AdminDenoProcessed1 + m_AdminDenoProcessed2;
    double totalProgress = (totalCount > 0) ?
        (static_cast<double>(totalProcessed) / totalCount * 100.0) : 0.0;
    totalProgress = std::min(totalProgress, 100.0);

    if (p_ProcessingDialog)
    {
        p_ProcessingDialog->setProgress(totalProgress);
    }
}

void OCTScanResultsShow::slotAdminDenoFinished()
{
    m_AdminDenoFinishedCount++;
    slotProcessLog(QString("线程1去噪完成 (完成进度: %1/2)").arg(m_AdminDenoFinishedCount));
    
    // 检查是否两个线程都完成
    if (m_AdminDenoFinishedCount >= 2)
    {
        slotProcessLog("所有去噪线程已完成");
        
        // 关闭进度弹窗
        if (p_ProcessingDialog && p_ProcessingDialog->isVisible())
        {
            p_ProcessingDialog->accept();
        }

        // 延迟删除线程
        if (p_AdminDenoThread)
        {
            disconnect(p_AdminDenoThread, nullptr, this, nullptr);
            QTimer::singleShot(200, this, [this]() {
                if (p_AdminDenoThread) {
                    delete p_AdminDenoThread;
                    p_AdminDenoThread = nullptr;
                }
            });
        }
        
        if (p_AdminDenoThread2)
        {
            disconnect(p_AdminDenoThread2, nullptr, this, nullptr);
            QTimer::singleShot(200, this, [this]() {
                if (p_AdminDenoThread2) {
                    delete p_AdminDenoThread2;
                    p_AdminDenoThread2 = nullptr;
                }
            });
        }

        // 更新按钮状态
        if (CurrentIsDenois(m_Record) == 1 || CurrentIsDenois(m_Record) == 3)
            ui->Btn_Denoising->setEnabled(false);
        else
            ui->Btn_Denoising->setEnabled(true);

        // 更新显示
        ui->SingleEyeWidget->AddOriginDisplayTiffWidget();
        slotProcessLog("去噪处理完成");
    }
}

void OCTScanResultsShow::slotAdminDenoFinished2()
{
    m_AdminDenoFinishedCount++;
    slotProcessLog(QString("线程2去噪完成 (完成进度: %1/2)").arg(m_AdminDenoFinishedCount));

    // 检查是否两个线程都完成
    if (m_AdminDenoFinishedCount >= 2)
    {
        slotProcessLog("所有去噪线程已完成");

        // 关闭进度弹窗
        if (p_ProcessingDialog && p_ProcessingDialog->isVisible())
        {
            p_ProcessingDialog->accept();
        }

        // 延迟删除线程
        if (p_AdminDenoThread)
        {
            disconnect(p_AdminDenoThread, nullptr, this, nullptr);
            QTimer::singleShot(200, this, [this]() {
                if (p_AdminDenoThread) {
                    delete p_AdminDenoThread;
                    p_AdminDenoThread = nullptr;
                }
                });
        }

        if (p_AdminDenoThread2)
        {
            disconnect(p_AdminDenoThread2, nullptr, this, nullptr);
            QTimer::singleShot(200, this, [this]() {
                if (p_AdminDenoThread2) {
                    delete p_AdminDenoThread2;
                    p_AdminDenoThread2 = nullptr;
                }
                });
        }

        // 更新按钮状态
        if (CurrentIsDenois(m_Record) == 1 || CurrentIsDenois(m_Record) == 3)
            ui->Btn_Denoising->setEnabled(false);
        else
            ui->Btn_Denoising->setEnabled(true);

        // 更新显示
        ui->SingleEyeWidget->AddOriginDisplayTiffWidget();
        slotProcessLog("去噪处理完成");
    }
}

void OCTScanResultsShow::slotAdminLayerProgress(double progress)
{
    if (p_ProcessingDialog)
    {
        p_ProcessingDialog->setProgress(progress);
    }
}

void OCTScanResultsShow::slotAdminLayerFinished(const std::vector<std::vector<std::vector<int>>>& layerData)
{
    // 关闭进度对话框
    /*if (p_ProcessingDialog)
    {
        p_ProcessingDialog->accept();
    }*/

    // 将分层数据写入文件
    QString filename = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
    LayerHandle::SaveLayerSegData(layerData, filename.toStdString());
    slotProcessLog("分层数据已保存");

    m_FlagLayerLine = true;
    m_LayerLineData = layerData;

    ui->SingleEyeWidget->SetLargeLayerLineFlag(true);
    ui->DoubleEyeWidget->SetDoubleLayerLineFlag(true);
    ui->RandomEyeWidget->SetRanDomLayerLineFlag(true);

    // 绘制分层线和厚度趋势图
    if (m_FlagLayerLine)
    {
        ui->SingleEyeWidget->SetLayerLine(layerData);
    }

    ui->Btn_Delamination->setEnabled(true);
    ui->Btn_Delamination->setChecked(true);
    /*
    ui->Btn_Delamination->setStyleSheet(R"(
            border-radius: 8px;
	        background-color: #134447;
	        color: #f0f0f0;
	        border:2px solid #34b6bd;
        )");
    */
    if (p_ProcessingDialog && p_ProcessingDialog->isVisible())
    {
        p_ProcessingDialog->accept();
    }

    // 清理线程连接
    if (p_AdminLayerThread)
    {
        disconnect(p_AdminLayerThread, nullptr, this, nullptr);
        delete p_AdminLayerThread;
        p_AdminLayerThread = nullptr;
    }

    //OnAllProcessingFinished();

    slotProcessLog("分层处理完成");
    ui->Btn_Delamination->setEnabled(true);
    ui->Btn_Delamination->setChecked(true);

    if (m_FlagLayerLine && !m_LayerLineData.empty())
    {
        ui->SingleEyeWidget->SetLayerLine(m_LayerLineData);
    }
}

void OCTScanResultsShow::slotCancelProcess()
{
    slotProcessLog("用户取消操作");

    m_IsWaitingForThreadStop = true;

    auto stopThread = [this](auto*& threadPtr, const QString& name) 
    {
        if (!threadPtr || !threadPtr->isRunning())
            return;
        slotProcessLog(QString("已发送%1线程停止请求").arg(name));
        disconnect(threadPtr, nullptr, this, nullptr);
        threadPtr->RequestStop();
    };
    stopThread(p_AlignmentThread, "对齐");
    stopThread(p_DenoThread, "去噪");
    stopThread(p_LayerThread, "分层"); 
    stopThread(p_AdminDenoThread, "去噪线程1");
    stopThread(p_AdminDenoThread2, "去噪线程2");
    stopThread(p_AdminLayerThread, "分层");

    p_UserCheckThreadTimer->start(200);

    slotProcessLog("正在等待线程停止并清理资源");
}

// 更新图像显示（根据去噪完成状态）
void OCTScanResultsShow::UpdateImageDisplay()
{
    // 检查去噪是否完成
    bool denoiseComplete = IsDenoiseComplete();
    ui->SingleEyeWidget->AddOriginDisplayTiffWidget();
}

// 所有处理完成的处理
void OCTScanResultsShow::OnAllProcessingFinished()
{
    slotProcessLog("==========所有处理已完成==========");

    // 清理线程
    if (p_AlignmentThread)
    {
        disconnect(p_AlignmentThread, nullptr, this, nullptr);
        delete p_AlignmentThread;
        p_AlignmentThread = nullptr;
    }

    // 管理员模式
    if (p_ProcessingDialog && p_ProcessingDialog->isVisible())
    {
        p_ProcessingDialog->accept();
    }
    if (p_AdminDenoThread)
    {
        disconnect(p_AdminDenoThread, nullptr, this, nullptr);
        delete p_AdminDenoThread;
        p_AdminDenoThread = nullptr;
    }
    if (p_AdminLayerThread)
    {
        disconnect(p_AdminLayerThread, nullptr, this, nullptr);
        delete p_AdminLayerThread;
        p_AdminLayerThread = nullptr;
    }

    // 恢复按钮状态
    m_IsProcessing = false;
    // -------------------暂时停止自动去噪和分层功能（设为false即可）-------------------
    ui->Btn_Denoising->setEnabled(true);
    // -------------------暂时停止自动去噪和分层功能（设为false即可）-------------------
    ui->Btn_Delamination->setEnabled(true);
    // -------------------暂时停止自动去噪和分层功能（设为false即可）-------------------
    ui->Btn_Delamination->setChecked(false);
    // -------------------暂时停止自动去噪和分层功能（设为false即可）-------------------

    if (m_FlagLayerLine && !m_LayerLineData.empty())
    {
        ui->SingleEyeWidget->SetLayerLine(m_LayerLineData);
    }
    // 更新图像显示为最终结果
    UpdateImageDisplay();

    // 显示结构图像
    ui->stackedWidget->setCurrentIndex(0);
    ui->SingleEyeWidget->SetSingleEyeShow(0);
}

void OCTScanResultsShow::cleanupAllThreads()
{
    m_IsCleaningThread = true;
    // 先发送停止信号给所有线程
    if (p_AdminDenoThread && p_AdminDenoThread->isRunning())
    {
        disconnect(p_AdminDenoThread, nullptr, this, nullptr);
        p_AdminDenoThread->RequestStop();
    }

    if (p_AdminDenoThread2 && p_AdminDenoThread2->isRunning())
    {
        disconnect(p_AdminDenoThread2, nullptr, this, nullptr);
        p_AdminDenoThread2->RequestStop();
    }

    if (p_AdminLayerThread && p_AdminLayerThread->isRunning())
    {
        disconnect(p_AdminLayerThread, nullptr, this, nullptr);
        p_AdminLayerThread->RequestStop();
    }

    if (p_DenoThread && p_DenoThread->isRunning())
    {
        disconnect(p_DenoThread, nullptr, this, nullptr);
        p_DenoThread->RequestStop();
    }

    if (p_LayerThread && p_LayerThread->isRunning())
    {
        disconnect(p_LayerThread, nullptr, this, nullptr);
        p_LayerThread->RequestStop();
    }

    if (p_AlignmentThread && p_AlignmentThread->isRunning())
    {
        disconnect(p_AlignmentThread, nullptr, this, nullptr);
        p_AlignmentThread->RequestStop();
    }

    // 并行等待所有线程停止（而不是串行等待）
    int maxWaitTime = 1500; // 总等待时间（1.5秒）
    int elapsedTime = 0;

    while (elapsedTime < maxWaitTime)
    {
        bool allStopped = true;

        if ((p_AdminDenoThread && p_AdminDenoThread->isRunning()) ||
            (p_AdminDenoThread2 && p_AdminDenoThread2->isRunning()) ||
            (p_AdminLayerThread && p_AdminLayerThread->isRunning()) ||
            (p_DenoThread && p_DenoThread->isRunning()) ||
            (p_LayerThread && p_LayerThread->isRunning()) ||
            (p_AlignmentThread && p_AlignmentThread->isRunning()))
        {
            allStopped = false;
        }

        if (allStopped)
        {
            break;
        }

        //QApplication::processEvents();
        QThread::msleep(50);
        elapsedTime += 50;
    }

    // 如果还有线程在运行，强制终止
    if (p_AdminDenoThread && p_AdminDenoThread->isRunning())
    {
        p_AdminDenoThread->terminate();
        slotProcessLog("警告：去噪线程1未正常停止，已强制终止");
    }
    if (p_AdminDenoThread2 && p_AdminDenoThread2->isRunning())
    {
        p_AdminDenoThread2->terminate();
        slotProcessLog("警告：去噪线程2未正常停止，已强制终止");
    }
    if (p_AdminLayerThread && p_AdminLayerThread->isRunning())
    {
        p_AdminLayerThread->terminate();
        slotProcessLog("警告：管理员分层线程未正常停止，已强制终止");
    }
    if (p_DenoThread && p_DenoThread->isRunning())
    {
        p_DenoThread->terminate();
        slotProcessLog("警告：去噪线程未正常停止，已强制终止");
    }
    if (p_LayerThread && p_LayerThread->isRunning())
    {
        p_LayerThread->terminate();
        slotProcessLog("警告：分层线程未正常停止，已强制终止");
    }
    if (p_AlignmentThread && p_AlignmentThread->isRunning())
    {
        p_AlignmentThread->terminate();
        slotProcessLog("警告：对齐线程未正常停止，已强制终止");
    }

    // 等待一小段时间确保线程真正停止
    if (p_AdminDenoThread || p_AdminDenoThread2 || p_AdminLayerThread || p_DenoThread || p_LayerThread || p_AlignmentThread)
    {
        QThread::msleep(100);
        QApplication::processEvents();
    }

    // 清理线程对象
    if (p_AdminDenoThread)
    {
        delete p_AdminDenoThread;
        p_AdminDenoThread = nullptr;
        slotProcessLog("去噪线程1已清理");
    }

    if (p_AdminDenoThread2)
    {
        delete p_AdminDenoThread2;
        p_AdminDenoThread2 = nullptr;
        slotProcessLog("去噪线程2已清理");
    }

    if (p_AdminLayerThread)
    {
        delete p_AdminLayerThread;
        p_AdminLayerThread = nullptr;
        slotProcessLog("分层线程已清理");
    }

    if (p_DenoThread)
    {
        delete p_DenoThread;
        p_DenoThread = nullptr;
        slotProcessLog("去噪线程已清理");
    }

    if (p_LayerThread)
    {
        delete p_LayerThread;
        p_LayerThread = nullptr;
        slotProcessLog("分层线程已清理");
    }

    if (p_AlignmentThread)
    {
        delete p_AlignmentThread;
        p_AlignmentThread = nullptr;
        slotProcessLog("对齐线程已清理");
    }

    // 清理对话框
    if (p_ProcessingDialog)
    {
        disconnect(p_ProcessingDialog, nullptr, this, nullptr);
        delete p_ProcessingDialog;
        p_ProcessingDialog = nullptr;
    }
    m_IsCleaningThread = false;
}

bool OCTScanResultsShow::ShouldSkipSwitchConfirm() const
{
    return m_SuppressSwitchCheck;
}

bool OCTScanResultsShow::EnsureSwitchConfirmed()
{
    if (m_SuppressSwitchCheck)
    {
        return true;
    }
    if (!CheckAndConfirmSwitch())
    {
        return false;
    }
    m_SuppressSwitchCheck = true;
    return true;
}
void OCTScanResultsShow::ResetSwitchConfirmFlag()
{
    m_SuppressSwitchCheck = false;
}

void OCTScanResultsShow::CleanupScreenshotDirectory(const QString& recordPath)
{
    if (recordPath.isEmpty()) {
        return;
    }

    QString screenshotDir = recordPath + "/calibratScreenshot3D";
    QDir dir(screenshotDir);
    if (!dir.exists()) {
        qDebug() << "Screenshot directory does not exist:" << screenshotDir;
        return;
    }

    // 只删除 .tiff 文件，保留 .jpg（3D截图）
    QStringList filters;
    filters << "*.tiff" << "*.png";
    QFileInfoList tiffFiles = dir.entryInfoList(filters, QDir::Files);

    for (const QFileInfo& fileInfo : tiffFiles) {
        if (QFile::remove(fileInfo.absoluteFilePath())) {
            qDebug() << "Deleted .tiff on cleanup:" << fileInfo.absoluteFilePath();
        }
        else {
            qWarning() << "Failed to delete:" << fileInfo.absoluteFilePath();
        }
    }
}

void OCTScanResultsShow::ShowRightWidget(bool isShow)
{
    if (isShow)
    {
        //ui->CheckBox_Tailor->show();
        ui->btn_reset->setVisible(ui->CheckBox_Tailor->isChecked());
        ui->CheckBox_AxesDelamination->show();
        ui->checkBox_LeadingLine->show();
        //ui->Btn_TwoPointRange->show();
        ui->widget_2->show();
        ui->widget_4->show();
        ui->ProcessLogWidget->show();
        ui->widget_play->show();
        ui->label_page->show();
        UpdatePlaybackControls();
        UpdateLabelPage();
    }
    else
    {
        ui->CheckBox_Tailor->hide();
        ui->btn_reset->hide();
        ui->CheckBox_AxesDelamination->hide();
        ui->checkBox_LeadingLine->hide();
        //ui->Btn_TwoPointRange->hide();
        ui->widget_2->hide();
        ui->widget_4->hide();
        ui->ProcessLogWidget->hide();
        ui->widget_play->hide();
        ui->label_page->hide();
    }
}

void OCTScanResultsShow::CleanupModeData(int mode)
{
    qDebug() << "Cleaning up mode data for mode:" << mode;

    if (mode == 0) {
        // 单眼模式
        if (!m_Record.original_file_path.isEmpty()) {
            CleanupScreenshotDirectory(m_Record.original_file_path);
        }

        if (ui->SingleEyeWidget && ui->SingleEyeWidget->isVisible()) {
            ui->SingleEyeWidget->ResetAllCheckBoxes();
        }

    }
    else if (mode == 1) {
        // 随访模式
        if (!ui->ResultShowHead->m_RanDomRecordVec.empty()) {
            CleanupScreenshotDirectory(ui->ResultShowHead->m_RanDomRecordVec[0].original_file_path);
            if (ui->ResultShowHead->m_RanDomRecordVec.size() > 1) {
                CleanupScreenshotDirectory(ui->ResultShowHead->m_RanDomRecordVec[1].original_file_path);
            }
        }

        if (ui->RandomEyeWidget && ui->RandomEyeWidget->isVisible()) {
            ui->RandomEyeWidget->ResetAllCheckBoxes();
        }

    }
    else if (mode == 2) {
        // 双眼模式
        if (!ui->ResultShowHead->m_DoubleRecordVec.empty()) {
            CleanupScreenshotDirectory(ui->ResultShowHead->m_DoubleRecordVec[0].original_file_path);
            if (ui->ResultShowHead->m_DoubleRecordVec.size() > 1) {
                CleanupScreenshotDirectory(ui->ResultShowHead->m_DoubleRecordVec[1].original_file_path);
            }
        }

        if (ui->DoubleEyeWidget && ui->DoubleEyeWidget->isVisible()) {
            ui->DoubleEyeWidget->ResetAllCheckBoxes();
        }

    }
}

void OCTScanResultsShow::CleanupCurrentRecordData()
{
    int currentMode = m_CurrentHeadBtnId;
    CleanupModeData(currentMode);
}

void OCTScanResultsShow::PrepareStructViewShell()
{
    ui->stackedWidget->setCurrentIndex(0);
    ui->SingleEyeWidget->SetSingleEyeShow(0);
    ui->SingleEyeWidget->ClearDisplayTiffWidget();
    ui->SingleEyeWidget->update();
    if (ui->ProcessLogWidget)
    {
        ui->ProcessLogWidget->setVisible(true);
        ui->ProcessLogEdit->setVisible(true);
    }
    if (ui->ProcessLogEdit)
    {
        ui->ProcessLogEdit->clear();
        slotProcessLog("正在准备结构显示，请稍候...");
    }
}

void OCTScanResultsShow::backBtnStatus()
{
    m_FlagLayerLine = false;
    m_LayerLineData.clear();
    ui->SingleEyeWidget->ClearLayerTrendGraph();
    ui->DoubleEyeWidget->usedClearLayerLine();
    ui->RandomEyeWidget->usedClearLayerLine();
    ui->Btn_Delamination->setChecked(false);
    /*
    ui->Btn_Delamination->setStyleSheet(R"(
            border-radius: 8px;
	        background-color: rgba(45, 153, 161, 1);
	        color: #f0f0f0;
        )");
    */
    ui->SingleEyeWidget->SetLargeLayerLineFlag(m_FlagLayerLine);
    ui->DoubleEyeWidget->SetDoubleLayerLineFlag(m_FlagLayerLine);
    ui->RandomEyeWidget->SetRanDomLayerLineFlag(m_FlagLayerLine);
}

QComboBox* OCTScanResultsShow::initLayerComboBox(QWidget* parent, const QStringList& items, int defaultIndex, const QString comboBoxStyle) {
    QComboBox* combo = new QComboBox(parent);
    combo->addItems(items);                 // 添加选项
    combo->setCurrentIndex(defaultIndex);   // 设置默认选中项
    combo->setMinimumSize(QSize(140, 48));  // 最小尺寸
    combo->setMaximumSize(QSize(140, 48));  // 最大尺寸
    combo->setStyleSheet(comboBoxStyle);    // 应用共享样式
    return combo;
}

void OCTScanResultsShow::slotBtnPreviousClicked()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3 || !m_isOkStatus)
    {
        return;
    }
    if (m_previousButtonTimer && m_previousButtonTimer->isActive())
    {
        m_previousButtonTimer->stop();
    }

    if (m_currentImageIndex > 0)
    {
        m_currentImageIndex--;
        UpdateImageDisplayByIndex(m_currentImageIndex);
		// 保存当前索引到 INI
		auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
		if (headID == 0) ui->SingleEyeWidget->SaveCurrentIndexToIni();
		else if (headID == 1) ui->RandomEyeWidget->SaveCurrentIndexToIni();
		else if (headID == 2) ui->DoubleEyeWidget->SaveCurrentIndexToIni();
        UpdatePlaybackControls();
        UpdateLabelPage();
    }
}

void OCTScanResultsShow::slotBtnNextClicked()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3 || !m_isOkStatus)
    {
        return;
    }
    if (m_nextButtonTimer && m_nextButtonTimer->isActive())
    {
        m_nextButtonTimer->stop();
    }

    int totalCount = GetCurrentModeImageCount();
    if (m_currentImageIndex < totalCount - 1)
    {
        m_currentImageIndex++;
        UpdateImageDisplayByIndex(m_currentImageIndex);
		// 保存当前索引到 INI
		auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
		if (headID == 0) ui->SingleEyeWidget->SaveCurrentIndexToIni();
		else if (headID == 1) ui->RandomEyeWidget->SaveCurrentIndexToIni();
		else if (headID == 2) ui->DoubleEyeWidget->SaveCurrentIndexToIni();
        UpdatePlaybackControls();
        UpdateLabelPage();
    }
}

void OCTScanResultsShow::slotBtnPlayClicked()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3 || !m_isOkStatus)
    {
        return;
    }

    int totalCount = GetCurrentModeImageCount();

    // 如果当前是最后一张，从第一张开始
    if (m_currentImageIndex >= totalCount - 1)
    {
        m_currentImageIndex = 0;
        UpdateImageDisplayByIndex(m_currentImageIndex);
        UpdateLabelPage();
    }
    m_playbackTimer->stop();//  先停掉旧的，清掉堆积事件
    // 开始播放
    m_isPlaying = true;
    m_playbackTimer->start();

    // 切换按钮显示
    ui->btnPlay->hide();
    ui->btnPause->show();

    UpdatePlaybackControls();
}

void OCTScanResultsShow::slotBtnPauseClicked()
{
    if (m_previousButtonTimer)
    {
        m_previousButtonTimer->stop();
    }
    if (m_nextButtonTimer)
    {
        m_nextButtonTimer->stop();
    }
    
    // 停止播放
    m_isPlaying = false;
    m_playbackTimer->stop();

    // 切换按钮显示
    ui->btnPause->hide();
    ui->btnPlay->show();

    UpdatePlaybackControls();

	// 播到哪停到哪，保存最终位置
	auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();
	if (headID == 0) ui->SingleEyeWidget->SaveCurrentIndexToIni();
	else if (headID == 1) ui->RandomEyeWidget->SaveCurrentIndexToIni();
	else if (headID == 2) ui->DoubleEyeWidget->SaveCurrentIndexToIni();
}

void OCTScanResultsShow::slotPlaybackTimerTimeout()
{
	if (!m_isPlaying)
		return;
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3)
    {
        m_playbackTimer->stop();
        return;
    }
    else if (m_infoButtonId == 5)
    {
        int totalCount = GetCurrentModeImageCount();
        if (m_currentImageIndex < totalCount - 1)
        {
            m_currentImageIndex++;
            UpdateCrossDualAxisModeImages(m_currentImageIndex);
            UpdateLabelPage();
        }
        else
        {
            slotBtnPauseClicked();
        }
        return;
    }

    int totalCount = GetCurrentModeImageCount();

    // 如果还没到最后一张，继续下一张
    if (m_currentImageIndex < totalCount - 1)
    {
        m_currentImageIndex++;
        UpdateImageDisplayByIndex(m_currentImageIndex);
        UpdatePlaybackControls();
        UpdateLabelPage();
    }
    else
    {
        // 到达最后一张，停止播放
        slotBtnPauseClicked();
    }
}

void OCTScanResultsShow::UpdateImageDisplayByIndex(int index)
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3)
    {
        return;
    }

    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

    if (headID == 0)
    {
        ui->SingleEyeWidget->ShowImageAt(index);
        //if (m_infoButtonId == 5)
        //{
        //    UpdateCrossDualAxisModeImages(index);
        //    return;
        //}
        //// 单眼模式
        //// 检查是否为平均模式
        //bool isAveragingMode = false;
        //QString imagePath = "";
        //if (!m_Record.original_file_path.isEmpty())
        //{
        //    const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
        //    if (itemPtr != nullptr) {
        //        isAveragingMode = (itemPtr->mode == "single" || itemPtr->mode == "cross" || itemPtr->mode == "scatter" || itemPtr->mode == "grid" || itemPtr->name.contains(tr("栅格")));
        //    }
        //}

        //if (isAveragingMode)
        //{
        //    // 平均模式：使用GetImagePath获取平均图像路径
        //    imagePath = ui->SingleEyeWidget->GetImagePath(index);
        //    if (!imagePath.isEmpty())
        //    {
        //        if (!QFile::exists(imagePath))
        //        {
        //            ui->SingleEyeWidget->AddSingleTiffPic(imagePath);
        //        }
        //        else
        //        {
        //            ui->SingleEyeWidget->AddSingleTiffPic(imagePath);
        //        }
        //    }
        //}
        //else
        //{
        //    QString filePath = m_Record.original_file_path + SelectImagePath(m_Record) + "/" + QString("%1.tiff").arg(index, 4, 10, QLatin1Char('0'));
        //    ui->SingleEyeWidget->AddSingleTiffPic(filePath);
        //    if (m_FlagLayerLine && !m_LayerLineData.empty())
        //    {
        //        if (index >= 0 && index < m_LayerLineData.size())
        //        {
        //            ui->SingleEyeWidget->SetLayerLine(m_LayerLineData);
        //        }
        //    }
        //}
    }
    else if (headID == 1)
    {
        // 随机眼模式：根据绑定状态显示对应图像
        if (m_randomSliderBinding == RandomSliderBinding::Last)
        {
            ui->RandomEyeWidget->ShowLastImageAt(index);
        }
        else
        {
            ui->RandomEyeWidget->ShowNowImageAt(index);
        }
    }
    else if (headID == 2)
    {
        // 双眼模式：根据绑定状态显示对应图像
        if (m_doubleSliderBinding == DoubleSliderBinding::Left)
        {
            ui->DoubleEyeWidget->ShowLeftImageAt(index);
        }
        else
        {
            ui->DoubleEyeWidget->ShowRightImageAt(index);
        }
    }
}

void OCTScanResultsShow::UpdatePlaybackControls()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3 || m_infoButtonId == 6)
    {
        ui->widget_play->hide();
        return;
    }

    // 显示播放控制控件
    ui->widget_play->show();

    // 获取当前模式下的图片总数
    int totalCount = GetCurrentModeImageCount();

    // 更新上一张按钮状态
    if (m_currentImageIndex <= 0)
    {
        ui->btnPrevious->setEnabled(false);
    }
    else
    {
        ui->btnPrevious->setEnabled(true);
    }

    // 更新下一张按钮状态
    if (m_currentImageIndex >= totalCount - 1)
    {
        ui->btnNext->setEnabled(false);
    }
    else
    {
        ui->btnNext->setEnabled(true);
    }

    // 播放时禁用上一张和下一张按钮
    if (m_isPlaying)
    {
        ui->btnPrevious->setEnabled(false);
        ui->btnNext->setEnabled(false);
    }
}

void OCTScanResultsShow::UpdateLabelPage()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3)
    {
        ui->label_page->hide();
        return;
    }

    // 显示并更新label_page
    ui->label_page->show();
    int totalCount = GetCurrentModeImageCount();
    if (totalCount > 0)
    {
        ui->label_page->setText(QString("%1/%2").arg(m_currentImageIndex).arg(totalCount-1));
    }
    else
    {
        ui->label_page->setText("0/0");
    }
}

int OCTScanResultsShow::GetCurrentModeImageCount() const
{
    if (m_infoButtonId == 3)
    {
        return 0;
    }

    auto headID = ui->ResultShowHead->GetBtnGroupCheckedId();

    if (headID == 0)
    {
        if (m_infoButtonId == 5)
        {
            int crossCount = ui->SingleEyeWidget->GetCrossDualAxisImageCount();
            return crossCount > 0 ? crossCount : (m_totalImageCount > 0 ? m_totalImageCount : m_fileCount);
        }
        // 单眼模式
        return m_totalImageCount > 0 ? m_totalImageCount : m_fileCount;
    }
    else if (headID == 1)
    {
        // 随机眼模式：根据绑定状态获取对应的图片数量
        if (m_randomSliderBinding == RandomSliderBinding::Last)
        {
            return ui->RandomEyeWidget->GetLastPicNumber();
        }
        else
        {
            return ui->RandomEyeWidget->GetNowPicNumber();
        }
    }
    else if (headID == 2)
    {
        // 双眼模式：根据绑定状态获取对应的图片数量
        if (m_doubleSliderBinding == DoubleSliderBinding::Left)
        {
            return ui->DoubleEyeWidget->GetLeftPicNumber();
        }
        else
        {
            return ui->DoubleEyeWidget->GetRightPicNumber();
        }
    }

    return 0;
}

void OCTScanResultsShow::slotPreviousButtonTimerTimeout()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3)
    {
        if (m_previousButtonTimer)
        {
            m_previousButtonTimer->stop();
        }
        return;
    }

    // 如果正在播放，先停止播放
    if (m_isPlaying)
    {
        slotBtnPauseClicked();
    }

    // 执行上一张操作
    if (m_currentImageIndex > 0)
    {
        m_currentImageIndex--;
        UpdateImageDisplayByIndex(m_currentImageIndex);
        UpdatePlaybackControls();
        UpdateLabelPage();
    }
    else
    {
        // 到达第一张，停止定时器
        if (m_previousButtonTimer)
        {
            m_previousButtonTimer->stop();
        }
    }
}

void OCTScanResultsShow::slotNextButtonTimerTimeout()
{
    // 判断是否为OCTA模式
    if (m_infoButtonId == 3)
    {
        if (m_nextButtonTimer)
        {
            m_nextButtonTimer->stop();
        }
        return;
    }

    // 如果正在播放，先停止播放
    if (m_isPlaying)
    {
        slotBtnPauseClicked();
    }

    // 执行下一张操作
    int totalCount = GetCurrentModeImageCount();
    if (m_currentImageIndex < totalCount - 1)
    {
        m_currentImageIndex++;
        UpdateImageDisplayByIndex(m_currentImageIndex);
        UpdatePlaybackControls();
        UpdateLabelPage();
    }
    else
    {
        // 到达最后一张，停止定时器
        if (m_nextButtonTimer)
        {
            m_nextButtonTimer->stop();
        }
    }
}

void OCTScanResultsShow::initLoadingOverlay()
{
	if (m_pLoadingOverlay) return;

	m_pLoadingOverlay = new QWidget(this);
	m_pLoadingOverlay->setObjectName("LoadingOverlay");
	m_pLoadingOverlay->setStyleSheet(
		"QWidget#LoadingOverlay {"
		"  background-color: rgba(20, 20, 20, 180);"
		"  border-radius: 8px;"
		"}"
	);

	QVBoxLayout* vlayout = new QVBoxLayout(m_pLoadingOverlay);
	vlayout->setAlignment(Qt::AlignCenter);
	vlayout->setSpacing(10);
	vlayout->setContentsMargins(10, 10, 10, 10);

	m_pLoadingGif = new QLabel(m_pLoadingOverlay);
	m_pLoadingMovie = new QMovie(this);

	QString gifPath = QApplication::applicationDirPath();
	QDir dir(gifPath);
	dir.cdUp(); dir.cdUp(); dir.cd("resources");
	gifPath = dir.absolutePath() + "/run.gif";
	if (!QFile::exists(gifPath))
		gifPath = "../resources/run.gif";

	if (QFile::exists(gifPath)) {
		m_pLoadingMovie->setFileName(gifPath);
		m_pLoadingMovie->setScaledSize(QSize(100, 100));
		m_pLoadingGif->setMovie(m_pLoadingMovie);
	}
	else {
		m_pLoadingGif->setText("...");
		m_pLoadingGif->setStyleSheet("color: #f0f0f0; font-size: 24px;");
	}
	m_pLoadingGif->setFixedSize(100, 100);
	m_pLoadingGif->setAlignment(Qt::AlignCenter);

    m_pLoadingText = new QLabel(tr("加载中..."), m_pLoadingOverlay);
	m_pLoadingText->setStyleSheet("color: #f0f0f0; font-size: 18px;");
	m_pLoadingText->setAlignment(Qt::AlignCenter);

	vlayout->addWidget(m_pLoadingGif, 0, Qt::AlignCenter);
	vlayout->addWidget(m_pLoadingText, 0, Qt::AlignCenter);

	m_pLoadingOverlay->hide();
}

void OCTScanResultsShow::showLoadingOverlay()
{
	if (!m_pLoadingOverlay) initLoadingOverlay();

	m_pLoadingOverlay->resize(this->size());    // 铺满 OCTScanResultsShow
	m_pLoadingOverlay->raise();
	m_pLoadingOverlay->setVisible(true);

	if (m_pLoadingMovie) m_pLoadingMovie->start();

	// 强制刷新，避免被后续阻塞导致显示不出来
	QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
}

void OCTScanResultsShow::hideLoadingOverlay()
{
	if (!m_pLoadingOverlay) return;

	m_pLoadingOverlay->setVisible(false);
	m_pLoadingOverlay->hide();
	if (m_pLoadingMovie) m_pLoadingMovie->stop();
}