#include "OCTSystemCtrl.h"
#include <chrono>

#include <thread>
#include "opencv.hpp"
#include "qdir.h"
#include "../common/pubh/UtilTool.h"
#include "../ImageProcess/ImageQuality.h"
#include "../ImageProcess/ImageProcess.h"
#include "../libs/tiff/include/tiff.h"
#include "../QtCommon/XmlCfgRecord.h"
#include "../DBControl/Common.h"
#include "../DBControl/CurContext.h"
#include "../Common/Pubh/cmd.h"
#include "../DBControl/ExamRecordManager.h"
#include "../RobotSystem/CppControl/FixationTrackCtrl.h" 
#include "../common/AcquirePara.h"
#include "RobotWidgets.h"
#include <SemMgr.h>
#include <iostream>
#include <filesystem>
#include <chrono>
#include <QDomDocument>
#include <QMessageBox>
//#include <QDebug>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
namespace fs = std::filesystem;

static log4cplus::Logger g_octLogger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("OCTSystemCtrl"));

#ifndef ACQ_ENFACE_BIG
#define ACQ_ENFACE_BIG "ACQ_ENFACE_BIG"
#endif 

#ifndef ACQ_ENFACE_SM
#define ACQ_ENFACE_SM "ACQ_ENFACE_SM"
#endif 

OCTSystemCtrl* g_OCTSysytemCtrl;


static int acq_manual_mode = 0;
//判断是否需要重新对焦或采集
bool IfNeedRequireAgain(std::vector <PupilInfoPara>& data)
{
	if (data.empty())
	{
		return false;  // 空数据不需要重采
	}
	int requirewrongnumX = 0;
	int requirewrongnumY = 0;
	int requirewrongnumZ = 0;
	bool IsNeedRequireOCT = false;

	// 改进的眨眼检测：基于真实时间戳
	double blinkStartTime = -1.0;  // 眨眼开始时间
	const double BLINK_DURATION_THRESHOLD = 0.1;  // 眨眼持续时间阈值(秒)
	const int BLINK_CONFIDENCE_FRAMES = 3;  // 连续多少帧确认眨眼开始
	const double ANGLE_ZERO_THRESHOLD = 0.01;  // 角度零值阈值

	int consecutiveZeroFrames = 0;

	for (int i = 0; i < data.size(); ++i)
	{
		if(data[i].state!=0)
		//centerX是否超出范围
		if (fabs(data[i].centerX) > 1.5)
		{
			requirewrongnumX++;
			if (requirewrongnumX >= 2)
			{
				IsNeedRequireOCT = true;
				break;
			}
		}
		else
		{
			requirewrongnumX = 0;
		}
		//centerY是否超出范围
		if (fabs(data[i].centerY) > 1.5)
		{
			requirewrongnumY++;
			if (requirewrongnumY >= 2)
			{
				IsNeedRequireOCT = true;
				break;
			}
		}
		else
		{
			requirewrongnumY = 0;
		}

		//centerZ是否超出范围
		if (fabs(data[i].centerZ) > 2)
		{
			requirewrongnumZ++;
			if (requirewrongnumZ >= 2)
			{
				IsNeedRequireOCT = true;
				break;
			}
		}
		else
		{
			requirewrongnumZ = 0;
		}
		// 眨眼角度检测
		bool isBlinking = false;  
		if (CfgPara::GetInstance()->m_eye_blink_check > 0)
		{
			bool isAngleZero = (fabs(data[i].AngleX) < ANGLE_ZERO_THRESHOLD && fabs(data[i].AngleY) < ANGLE_ZERO_THRESHOLD);

			if (isAngleZero)
			{
				consecutiveZeroFrames++;
				// 连续多帧检测到角度，认为眨眼开始
				if (consecutiveZeroFrames >= BLINK_CONFIDENCE_FRAMES && !isBlinking)
				{
					blinkStartTime = data[i].time;
					isBlinking = true;
					consecutiveZeroFrames = 0;  // 重置计数器
				}

				// 如果已经在眨眼状态，检查持续时间
				if (isBlinking && blinkStartTime >= 0)
				{
					double blinkDuration = data[i].time - blinkStartTime;
					if (blinkDuration >= BLINK_DURATION_THRESHOLD)
					{
						IsNeedRequireOCT = true;
					}
				}
			}
			else
			{
				// 角度恢复正常，重置眨眼检测
				consecutiveZeroFrames = 0;
				blinkStartTime = -1.0;
				isBlinking = false;
			}
			if (IsNeedRequireOCT)
			{
				break;
			}
		}
	}
	return IsNeedRequireOCT;
}
void AnalysisPupilStability(const std::vector <PupilInfoPara>& data)
{
	CfgPara* m_octSettinfo = CfgPara::GetInstance();

	std::string m_current_acquired_img_path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;

	QDir dir(QString::fromUtf8(m_current_acquired_img_path.c_str()));
	if (!fs::exists(m_current_acquired_img_path))
	{
		fs::create_directories(m_current_acquired_img_path);
	}

	std::ostringstream oss;
	oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;

	std::string m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str();

	//if ((m_settingInfo->debugFlag & BIT5) != 0)
	{
		clock_t time = clock();
		std::cout << "AnalysisPupilStability sampleName: " << m_octSettinfo->SampleName << "  " << std::to_string(m_octSettinfo->SampleIndex) << std::endl;
		std::ofstream logger(m_current_acquired_img_file + "/pupilInfo_" +std::to_string(clock()) + ".log", std::ofstream::app);
		std::cout << "AnalysisPupilStability: " << m_current_acquired_img_file << "/pupilInfo.log" << std::endl;
		for (int i = 0; i < data.size(); ++i)
		{
			logger << time << "\t" << data[i].time << "\t"
				<< data[i].state << "\t" << data[i].centerX << "\t"
				<< data[i].centerY << "\t" << data[i].centerZ << "\t"
				<< data[i].AngleX << "\t" << data[i].AngleY << "\t" << std::endl;
		}
		logger << m_octSettinfo->m_acqStartTime << " " << m_octSettinfo->uiNumBscanRepeat << " " << ((float)(m_octSettinfo->fExposureTime * 1000 * 1000));
		for (int i = 0; i < m_octSettinfo->m_triggerIndex.size(); ++i)
		{
			logger << " " << m_octSettinfo->m_triggerIndex[i];
		}
		logger << std::endl;
		logger.close();
	}
}

//需要考虑多线程互斥
static int n = 0;
int GetEyesBlinkState()
{
	if (ControlFlow::m_ignore_eye_blink) {
		ControlFlow::m_scanningPupilInfo.clear();
		return 0;
	}
	bool isEyeBlink = IfNeedRequireAgain(ControlFlow::m_scanningPupilInfo);
	AnalysisPupilStability(ControlFlow::m_scanningPupilInfo);
	//if (n % 2 == 1) {
	//	isEyeBlink = true;
	//}
	//n++;
	//isEyeBlink = true;
	int eyeBlinkFlag = 0;
	if (isEyeBlink) {
		//ControlFlow::m_needReAcqFlag = 1;
		eyeBlinkFlag = 1;
		ControlFlow::m_AcqOctRobtState = acqOctRbtState::rbt_init;
		ControlFlow::m_scanningPupilInfo.clear();
	}
	else {
		//do nothing
		ControlFlow::m_scanningPupilInfo.clear();
	}
	return eyeBlinkFlag;
}



int GetRbtFocusState()
{
	if (acq_manual_mode == 1) {
		return  acqOctRbtState::rbt_done;
	}
	return ControlFlow::m_AcqOctRobtState;
}

void ProcessDataFiFoFunc(void* pData, int iLen, int width, int hight)
{
	g_OCTSysytemCtrl->ProcessPicture(pData, iLen, width, hight);
}

void  RawDataCallBackFunc(void* pData, int iLen, int width, int hight)
{
	g_OCTSysytemCtrl->ProcessRAWData(pData, iLen, width, hight);
}
void MergeFilesSyncTask::run()
{
	g_OCTSysytemCtrl->MergeFilesSync();

}
typedef cv::Mat(__stdcall *pFuncGetPic)(int flag, bool& res);
typedef bool (__stdcall* pFuncSetLens)(float data);
/**
 * @brief Guizar-Sicairos 亚像素配准（相位相关 + 二次插值）
 * @param ref   参考图像（CV_64F，已归一化到 [0,1]）
 * @param img   待配准图像（CV_64F，已归一化到 [0,1]）
 * @param usfac 上采样因子（典型 50–200）
 * @return      (dx, dy)，单位：像素
 */
cv::Point2d dftregistration_subpixel(
	const cv::Mat& ref,
	const cv::Mat& img,
	int usfac = 100
);

/**
 * @brief Guizar-Sicairos 局部峰值二次插值
 * @param CC         相关矩阵（实数，ifft 后）
 * @param usfac      上采样因子
 * @param row_shift  整像素行偏移
 * @param col_shift  整像素列偏移
 * @return           (dx, dy)，亚像素位移
 */
cv::Point2d dftups(
	const cv::Mat& CC,
	int usfac,
	int row_shift,
	int col_shift
);

/**
 * @brief 二次多项式拟合（y = ax^2 + bx + c）
 * @param x  3 个自变量点
 * @param y  3 个因变量点
 * @return   (a, b, c)
 */
cv::Vec3d polyfit(
	const cv::Vec3d& x,
	const cv::Vec3d& y
);

/**
 * @brief 计算两幅图像的相关系数（等价 MATLAB corr2）
 * @param A  图像 A（CV_64F）
 * @param B  图像 B（CV_64F）
 * @return   Pearson 相关系数
 */
double corr2(
	const cv::Mat& A,
	const cv::Mat& B
);
cv::Mat GetPic(int flag, bool& res)
{
	g_OCTSysytemCtrl->GetPic(flag, res);
	return g_OCTSysytemCtrl->m_imageXZ;
}

bool SetLensValue(float value)
{
	return g_OCTSysytemCtrl->SetLensValue(value);
}

OCTSystemCtrl::OCTSystemCtrl()
{
	g_OCTSysytemCtrl = this;
    m_Controller = new Controller();
	//m_imageProcess = new ImageQuality();
	//p_RealTimeDenoised = new RealTimeDenoised();
	m_focusPro = new AutoFocusProcess();
	m_octSettinfo = CfgPara::GetInstance();
	m_robotWidgets = nullptr;

	pool.setMaxThreadCount(4);
	m_Controller->setDataCallBack(ProcessDataFiFoFunc);

	m_Controller->setRawDataCallBack(RawDataCallBackFunc);
	m_Controller->regGetEyesBlinkState(GetEyesBlinkState);
	m_Controller->regGetRobotFocusState(GetRbtFocusState);

	m_threadPrivew = nullptr;

	m_semImageXZ = CreateSemaphore(NULL, 1, 1, NULL);
	m_semImageYZ = CreateSemaphore(NULL, 1, 1, NULL);

	QDomDocument docSys;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
	m_productVer = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "version");

	ChangeCfg(0);
}

OCTSystemCtrl::~OCTSystemCtrl()
{
	if (nullptr != m_lensCtrl)
	{
		delete m_lensCtrl;
	}
	if (m_Controller != NULL) {
		delete m_Controller;
		m_Controller = NULL;
	}
	if (m_focusPro)
	{
		delete m_focusPro;
		m_focusPro = NULL;
	}
}

bool OCTSystemCtrl::CopyAndSaveAsPng(const std::string& inputPath,const std::string& outputPath,int compressionLevel) 
{
	if (inputPath.empty() || outputPath.empty()) {
		LOG4CPLUS_INFO(g_octLogger, "inputPath or outputPath is empty");
		return false;
	}
	cv::Mat img = cv::imread(inputPath, cv::IMREAD_UNCHANGED);
	if (img.empty()) {
		LOG4CPLUS_INFO(g_octLogger, "load image is eempty " );
		return false;
	} 
	return SaveMatAsPng(img, outputPath, compressionLevel);
}

bool OCTSystemCtrl::SaveMatAsPng(const cv::Mat& srcImage,const std::string& outputPath,	int compressionLevel) {
	if (srcImage.empty()) {
		LOG4CPLUS_INFO(g_octLogger, "Input Mat is empty!");
		return false;
	}

	if (compressionLevel < 0) compressionLevel = 0;
	if (compressionLevel > 9) compressionLevel = 9;

	std::vector<int> params;
	params.push_back(cv::IMWRITE_PNG_COMPRESSION);
	params.push_back(compressionLevel);

	bool success = cv::imwrite(outputPath, srcImage, params);
	if (!success) {
		LOG4CPLUS_INFO(g_octLogger, "save file to png fail");
	}
	return success;
}
void OCTSystemCtrl::SetArmCtrl(MotorCtrl* ref, MotorCtrl* sampA, MotorCtrl* sampB)
{
	QDomDocument docSys;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
	int RefArmPort = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "RefArmPort");
	int SampArmPort = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "SampArmPort");
	m_comRefArm = ref;
	m_comPolarizerA = sampA;
	m_comPolarizerB = sampB;

	m_comRefArm->EnableMotor();
	m_comRefArm->SetMotorAcceleration();
	if (!m_comRefArm->canWrapper->isOpened())
	{
		showMsgInfo("参考臂连接异常！");
	}
	m_comRefArm->EnablePositionFeedback();

	int data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmMaxPulse");
	m_comRefArm->m_maxPulseCnt = data;
	data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmCalibrationPulse");
	m_comRefArm->CalibrationPulse = data;
	data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmAcc");
	m_comRefArm->m_acc = data;
	data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "refArmSpeed");
	m_comRefArm->m_speedMove = data;
	float data_float = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "refScrewPitch");
	m_comRefArm->m_ScrewPitch = data_float;

	m_comPolarizerA->EnableMotor();
	m_comPolarizerA->SetMotorAcceleration();
	m_comPolarizerB->EnableLimitSwitch();
	if (!m_comPolarizerA->canWrapper->isOpened())
	{
		showMsgInfo("偏振片A连接异常！");
	}
	m_comPolarizerA->EnablePositionFeedback();

	std::this_thread::sleep_for(std::chrono::milliseconds(1000));//等一秒 ，查询电机坐标位置
	int refPos = m_comRefArm->GetCurPos();
	int sampPosA = m_comPolarizerA->GetCurPos();
	int maxNum = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmMaxPulse");
	m_comPolarizerA->m_maxPulseCnt = maxNum;
	data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmCalibrationPulse");
	m_comPolarizerA->CalibrationPulse = data;
	data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmAcc");
	m_comPolarizerA->m_acc = data;
	data = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmSpeed");
	m_comPolarizerA->m_speedMove = data;
	data_float = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "polarizerAScrewPitch");
	m_comPolarizerA->m_ScrewPitch = data_float;

	// 初始化偏振片B
	m_comPolarizerB->EnableMotor();
	m_comPolarizerB->SetMotorAcceleration();
	m_comPolarizerB->EnableLimitSwitch();
	if (!m_comPolarizerB->canWrapper->isOpened())
	{
		showMsgInfo("偏振片B连接异常！");
	}
	m_comPolarizerB->EnablePositionFeedback();

	int sampPosB = m_comPolarizerB->GetCurPos();
	m_comPolarizerB->m_maxPulseCnt = maxNum;
	m_comPolarizerB->CalibrationPulse = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmCalibrationPulse");
	m_comPolarizerB->m_acc = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmAcc");
	m_comPolarizerB->m_speedMove = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "sampArmSpeed");
	m_comPolarizerB->m_ScrewPitch = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "polarizerAScrewPitch");

	if (refPos == 0)
	{

		// 读取配置文件中的自动复位电机设置
		QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
		settings.beginGroup("MotorCtrl");
		bool autoReset = settings.value("autoReset", false).toBool();
		settings.endGroup();

		if (autoReset)
		{
			m_comRefArm->GoZero(0);
		}
		else
		{
			if (QMessageBox::Yes == QMessageBox::question(nullptr, "提示", "是否复位电机?"))
			{
				m_comRefArm->GoZero(0);
			}
		}
	}


	m_lensCtrl = new lensCtrl();
	int lensCtrlPort = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "LensCtrlComPort");
	bool lensOpened = m_lensCtrl->open(lensCtrlPort, 115200, 0, 8, 1, 1);
	if (lensOpened)
	{
		LOG4CPLUS_INFO(g_octLogger, "Lens controller opened on COM" << lensCtrlPort);
	}
	else
	{
		LOG4CPLUS_ERROR(g_octLogger, "Failed to open lens controller on COM" << lensCtrlPort);
	}
	bool lensStarted = m_lensCtrl->Start();
	if (lensStarted)
	{
		LOG4CPLUS_INFO(g_octLogger, "Lens controller Start command succeeded");
	}
	else
	{
		LOG4CPLUS_ERROR(g_octLogger, "Lens controller Start command failed");
	}
	//m_lensCtrl->SetCurrentValue(12.0);

}

void OCTSystemCtrl::SetRobotWidgets(RobotWidgets* robotWidgets)
{
	m_robotWidgets = robotWidgets;
}

// 计算X偏移量，考虑右眼和exam_item_id==17的硬件决定的特殊情况
static double calculateXOffsetV(double fXOffsetVCfg, double fXOffsetVDynamic, RobotWidgets* robotWidgets)
{
	double xOffsetCfg = fXOffsetVCfg;
	
	// 判断是否需要减去2：右眼且exam_item_id==17
	if (robotWidgets != nullptr)
	{
		int examItemId = robotWidgets->getCurrentExamItemId();
		if (robotWidgets->isRightEyeChecked() && examItemId == 17)
		{
			xOffsetCfg = fXOffsetVCfg - 2.0;
		}
	}
	
	return xOffsetCfg + fXOffsetVDynamic;
}

void OCTSystemCtrl::StartPreview()
{

	if (m_octSettinfo->m_isCollectCancel) {
		m_octSettinfo->m_isCollectCancel = false;
	}
	// 只有在空闲状态才能开始预览
	if (m_acqState != ACQ_STATE_IDLE)
	{
		showMsgInfo("acquire is running!");
		return;
	}

	//// 如果已有预览线程在运行，先停止它
	StopPreview();
	//readAvgPicNum("c:/tmp/n.txt",m_previewAVGNum);
	std::string octa_mode_conf_path = "c:\\tmp\\octa_mode.txt";
	m_Controller->setOctaAutoRange(octa_mode_conf_path);
	
	// 启动新的预览线程
	m_StartPreview = true;
	m_StopPreview = false;
	m_threadPrivew = new std::thread(&OCTSystemCtrl::OCTPreview, this);
	m_threadPrivewXAvg = new std::thread(&OCTSystemCtrl::previewXAvgImgsTask, this);
	m_threadPrivewYAvg = new std::thread(&OCTSystemCtrl::previewYAvgImgsTask, this);
}
void OCTSystemCtrl::StopPreview()
{
	// 如果已有预览线程在运行，先停止它
	if (m_threadPrivew != nullptr)
	{
		m_StopPreview = true;  // 通知线程停止
		if (m_threadPrivew->joinable()) {
			m_threadPrivew->join();  // 等待线程结束
		}
		delete m_threadPrivew;
		m_threadPrivew = nullptr;
	}

	if (m_threadPrivewXAvg != nullptr)
	{
		if (m_threadPrivewXAvg->joinable()) {
			m_threadPrivewXAvg->join();  // 等待线程结束
		}
		delete m_threadPrivewXAvg;
		m_threadPrivewXAvg = nullptr;
	}

	if (m_threadPrivewYAvg != nullptr)
	{
		if (m_threadPrivewYAvg->joinable()) {
			m_threadPrivewYAvg->join();  // 等待线程结束
		}
		delete m_threadPrivewYAvg;
		m_threadPrivewYAvg = nullptr;
	}
	m_cap_x_image_buffer.clear();
	m_cap_y_image_buffer.clear();

	m_imageXZDeque.clear();
	m_imageYZDeque.clear();
	if (!m_imageXZCurrentSum.empty()) {
		m_imageXZCurrentSum.setTo(0);
	}
	if (!m_imageYZCurrentSum.empty()) {
		m_imageYZCurrentSum.setTo(0);
	}
	//if (!m_imageXZ_Dialog.empty()) {
	//	m_imageXZ_Dialog.setTo(0);
	//}
	//if (!m_imageYZ_Dialog.empty()) {
	//	m_imageYZ_Dialog.setTo(0);
	//}
}

cv::Mat OCTSystemCtrl::GetPic(int flag,bool &res)
{
	res = false;

	if (m_octSettinfo->m_cfgIsChange != 0)
	{
		ChangeCfg(0);
		m_octSettinfo->m_cfgIsChange = 0;
	}
	m_octSettinfo->fXOffsetV = calculateXOffsetV(m_octSettinfo->fXOffsetVCfg, m_octSettinfo->fXOffsetVDynamic, m_robotWidgets);
	m_octSettinfo->fYOffsetV = m_octSettinfo->fYOffsetVCfg + m_octSettinfo->fYOffsetVDynamic;
	m_Controller->setScanPatternOffsetV(m_octSettinfo->fXOffsetV, m_octSettinfo->fYOffsetV);

	if (flag == 0)
	{
		//主动停止preview
		StopPreview();

		m_Controller->initiate(10);
		m_Controller->getOneConnectPreivew(0);
	}
	else
	{
		m_Controller->getOneConnectPreivew(1);
	}

	res = true;

	return m_imageXZ;
}

bool OCTSystemCtrl::SetLensValue(float value)
{
	return m_lensCtrl->SetCurrentValue(value);
}

bool OCTSystemCtrl::IsPreviewRunning() const
{
    // 预览运行中的条件：
    // 1. 预览线程存在且正在运行
    // 2. 没有停止预览标志
    return (m_threadPrivew != nullptr && !m_StopPreview);
}

//para == null 为调试按键出发采集
void OCTSystemCtrl::StartAcquire(char* para)
{
	//if (m_acqState != ACQ_STATE_IDLE)  // 只有空闲状态才能开始采集
	//{
	//	return;
	//}
	emit NotDrag();
	emit cropSignal();  // 发送裁剪信号
	//0:总步数
	//1:当前步数   0：一次完成所用的总步数 ：1 开始；
	//2:多步重叠电压
	static int threadPara[3];
	if (m_octSettinfo->m_isCollectCancel) {
		m_octSettinfo->m_isCollectCancel = false;
	}
	threadPara[0] = 1;
	threadPara[1] = 1;
	//if (m_threadAcq != nullptr)
	//{
	//	if (m_threadAcq->joinable()) {
	//		m_threadAcq->join();
	//	}
	//	delete m_threadAcq;
	//}
	m_acqState = ACQ_STATE_RUNNING;
	StopPreview();
	//m_threadAcq = new std::thread(&OCTSystemCtrl::AcquireProcess, this);

	if (m_robotWidgets->isLeftEyeChecked()) {
		m_octSettinfo->eyeFlag = 1;
	}
	else {
		m_octSettinfo->eyeFlag = 2;
	}
	AcquirePara::GetInstance()->saveAcquirePara(CurContext::GetInstance()->curExamReportID(), 
		m_octSettinfo->SampleIndex);

	//para[0] 一次采集完成
	if (para == NULL || !m_octSettinfo->getIsSleepOCTAcq())
	{
		//m_threadAcq = new std::thread(&OCTSystemCtrl::AcquireProcessV2, this);
		acq_manual_mode = 1;
		m_threadAcq = new std::thread(&OCTSystemCtrl::AcquireProcessMultScan, this, threadPara);
	}
	else
	{
		//m_threadAcq = new std::thread(&OCTSystemCtrl::AcquireProcessStepByStep, this, threadPara);
		//AcquireProcessMultScan
		acq_manual_mode = 0;
		m_threadAcq = new std::thread(&OCTSystemCtrl::AcquireProcessMultScan, this, threadPara);
	}

}
void OCTSystemCtrl::StartEnfaceOCTAcquire(EnfaceAcqParams* para) {

	EnfaceAcqParams enfaceAcqParas;
	if(para){
		enfaceAcqParas.index = para->index;
		enfaceAcqParas.scanmode = para->scanmode;
	}
	else{
		enfaceAcqParas.index = 0;
		enfaceAcqParas.scanmode = ACQ_ENFACE_BIG;
	}
	if (m_threadEnfaceAcq && m_threadEnfaceAcq->joinable()) {
		m_threadEnfaceAcq->join();
		delete m_threadEnfaceAcq;
		m_threadEnfaceAcq = nullptr;
	}

	if(enfaceAcqParas.scanmode== ACQ_ENFACE_BIG){
		if (m_enfaceAcqStatus == EnfaceAcq_Doing) {
			std::cout << "enface acq task is running,wait it end." << endl;
			return;
		}
		if (m_octSettinfo->enface_double_click_event == 1)
		{
			m_threadEnfaceAcq = new std::thread(&OCTSystemCtrl::AcquireEnfaceOCTProcess, this, enfaceAcqParas);
			m_octSettinfo->enface_double_click_event = 0;
		}
		else {
			int haveBigEnface = GetBigEnfacePicStatus();
			if (haveBigEnface) {
				showMsgInfo("EnfacePic already exists.");
				m_enfaceAcqStatus = EnfaceAcq_Done;
			}
			else {
				m_threadEnfaceAcq = new std::thread(&OCTSystemCtrl::AcquireEnfaceOCTProcess, this, enfaceAcqParas);
			}
		}
	}
	else if (enfaceAcqParas.scanmode == ACQ_ENFACE_SM) {
		//m_threadEnfaceAcq = new std::thread(&OCTSystemCtrl::AcquireEnfaceOCTProcess, this, enfaceAcqParas);
		AcquireEnfaceSMOCTProcess(enfaceAcqParas);
	}
	

}

int OCTSystemCtrl::GetEnfaceOCTAcquireStatus(int* para) {
	para[0] = m_enfaceAcqStatus;
	return 0;
}

int OCTSystemCtrl::GetBigEnfacePicStatus() {
	string bigEnfacePic ="";
	bool OU= m_robotWidgets->isLeftEyeChecked();
	if (OU)
	{
		bigEnfacePic = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/enface_OS_0"  + ".tiff";
	}
	else
	{
		bigEnfacePic= m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/enface_OD_0" + ".tiff";
	}
	QDir dir(QString::fromUtf8(bigEnfacePic.c_str()));
	if (fs::exists(bigEnfacePic))
	{
		return 1;
	}
	else{
		return 0;
	}
}

bool OCTSystemCtrl::SetEnfaceAcqParemeter(int mode){
	//m_octSettinfo->scan_mode = "big_enface";

	switch (mode)
	{

	case 0:
		m_octSettinfo->scan_mode = ACQ_ENFACE_BIG;
		m_octSettinfo->fXRangeV = m_octSettinfo->fXRangeV_CFG_BG_ENFACE;
		m_octSettinfo->fYRangeV = m_octSettinfo->fYRangeV_CFG_BG_ENFACE;
		m_octSettinfo->uiNumAscan = 800;
		m_octSettinfo->uiNumBscan = 400;
		m_octSettinfo->uiNumBscanRepeat = 1;
		m_octSettinfo->fXOffsetV = m_octSettinfo->fXOffsetVCfg;
		m_octSettinfo->fYOffsetV = m_octSettinfo->fYOffsetVCfg;
		break;
	case 1:
		m_octSettinfo->scan_mode = ACQ_ENFACE_SM;
		m_octSettinfo->fXRangeV = m_octSettinfo->fXRangeV_CFG_BG_ENFACE/2;
		m_octSettinfo->smEnface_fXRangeV = m_octSettinfo->fXRangeV;
		m_octSettinfo->fYRangeV = m_octSettinfo->fYRangeV_CFG_BG_ENFACE/4;
		m_octSettinfo->smEnface_fYRangeV = m_octSettinfo->fYRangeV;
		m_octSettinfo->uiNumAscan = 400;
		m_octSettinfo->smEnface_uiNumAscan = m_octSettinfo->uiNumAscan;
		m_octSettinfo->uiNumBscan = 100;
		m_octSettinfo->smEnface_uiNumBscan = m_octSettinfo->uiNumBscan;
		m_octSettinfo->uiNumBscanRepeat = 1;
		m_octSettinfo->smEnface_uiNumBscanRepeat = m_octSettinfo->uiNumBscanRepeat;
		m_octSettinfo->fXOffsetV = m_octSettinfo->fXOffsetVCfg;//+ m_octSettinfo->fXOffsetVDynamic;
		m_octSettinfo->fYOffsetV = m_octSettinfo->fYOffsetVCfg;// + m_octSettinfo->fXOffsetVDynamic;
		m_octSettinfo->smEnface_fXOffsetV = m_octSettinfo->fXOffsetV;
		m_octSettinfo->smEnface_fYOffsetV = m_octSettinfo->fYOffsetV;
		break;
	default:
		break;
	}
	return true;
}

void OCTSystemCtrl::AcquireEnfaceOCTProcess(EnfaceAcqParams enfaceAcqParas)
{
	try
	{
		m_acqState = ACQ_STATE_RUNNING;
		m_enfaceAcqStatus = EnfaceAcq_Doing;
		bool returnValue;
		m_octSettinfo->snapShotOctSetting();
		//主动停止preview
		StopPreview();
		//所用执行线程都执行完成，避免与preview完成冲突
		m_Controller->initiate(10);
		SetEnfaceAcqParemeter();
		ChangeCfg(0);
		m_acqPreIsDone = true;

		//std::string scan_mode = "big_enface";

		returnValue = m_Controller->getAcquireDataSetPre(m_octSettinfo->scan_mode);
		if (!returnValue)
		{
			m_acqState = ACQ_STATE_ERROR;
			LOG4CPLUS_ERROR(g_octLogger, "enface getAcquireDataSetPre fail" << returnValue);
		}

		std::thread th([&]() {
			returnValue = m_Controller->getAcquireDataSetStart(m_octSettinfo->scan_mode, 1, 1);

			if (!returnValue)
			{
				m_acqState = ACQ_STATE_ERROR;
				LOG4CPLUS_ERROR(g_octLogger, "enface getAcquireDataSetStart fail" << returnValue);
			}
			else {
				//
			}
			});
		string imgPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;

		QDir dir(QString::fromUtf8(imgPath.c_str()));
		if (!fs::exists(imgPath))
		{
			fs::create_directories(imgPath);
		}

		m_bProcessAcquireFrameDataRes = m_Controller->processAcquireEnfaceFrameData(imgPath, 1, 1, nullptr, enfaceAcqParas.index, m_robotWidgets->isLeftEyeChecked());

		m_acqPreIsDone = false;
		m_octSettinfo->recoverOctSettingWithSnapshot();
		m_octSettinfo->m_cfgIsChange = 1;
		//ChangeCfg(0);
		m_Controller->m_strScanMode = m_octSettinfo->scan_mode;

		if (m_bProcessAcquireFrameDataRes)
		{
			showMsgInfo("Enface data acquire done.");
			//uint8* data = 0;
			//int w, h;
			//m_Controller->getEnfaceAcqData(&data, w, h);
			//cv::Mat img(h, w, CV_8UC1, data);
			//cv::Mat adjedImg = m_Controller->adjustEnfacePic(img.clone());
			emit EnfaceAcqDone(m_Controller->m_matEnfaceBig);
		}
		else
		{
			m_enfaceAcqStatus = EnfaceAcq_Err;
			showMsgInfo("Enface data acquire err.");
		}
		th.join();
		m_acqState = ACQ_STATE_IDLE;
		if (m_enfaceAcqStatus != EnfaceAcq_Err) {
			m_enfaceAcqStatus = EnfaceAcq_Done;
		}
		StartPreview();
	}
	catch (std::exception& ex) {
		showMsgInfo(ex.what());
		m_acqState = ACQ_STATE_ERROR;
		m_enfaceAcqStatus = EnfaceAcq_Err;
		LOG4CPLUS_ERROR(g_octLogger, "enface ACQ EXCEPTION" << ex.what());
	}
}
void OCTSystemCtrl::AcquireEnfaceSMOCTProcess(EnfaceAcqParams enfaceAcqParas)
{
	try
	{
		int enface_mode=0;
		if (enfaceAcqParas.scanmode == ACQ_ENFACE_BIG) {
			enface_mode=0;
			LOG4CPLUS_INFO(g_octLogger,"ACQ BIG ENFACE SHOULD NOT STEP IN HERE!!");
			return ;
		}
		else {
			enface_mode=1;
		}
		m_acqState = ACQ_STATE_RUNNING;
		m_enfaceAcqStatus = EnfaceAcq_Doing;
		bool returnValue;
		m_octSettinfo->snapShotOctSetting();
		//主动停止preview
		StopPreview();
		//所用执行线程都执行完成，避免与preview完成冲突
		m_Controller->initiate(10);
		SetEnfaceAcqParemeter(enface_mode);	
		ChangeCfg(0);
		m_acqPreIsDone = true;
		
		//std::string scan_mode = "big_enface";

		returnValue = m_Controller->getAcquireDataSetPre(m_octSettinfo->scan_mode);
		if (!returnValue)
		{
			m_acqState = ACQ_STATE_ERROR;
			LOG4CPLUS_ERROR(g_octLogger, "enface getAcquireDataSetPre fail" << returnValue);
		}

		std::thread th([&]() {
			returnValue = m_Controller->getAcquireDataSetStartEnfaceSM(m_octSettinfo->scan_mode, 1, 1);

			if (!returnValue)
			{
				m_acqState = ACQ_STATE_ERROR;
				LOG4CPLUS_ERROR(g_octLogger, "enface getAcquireDataSetStart fail" << returnValue);
			}
			else {
				//
			}
		});
		string imgPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;

		QDir dir(QString::fromUtf8(imgPath.c_str()));
		if (!fs::exists(imgPath))
		{
			fs::create_directories(imgPath);
		}
		
		m_bProcessAcquireFrameDataRes = m_Controller->processAcquireSM_EnfaceFrameData(imgPath,1,1,nullptr,enfaceAcqParas.index, m_robotWidgets->isLeftEyeChecked());

		m_acqPreIsDone = false;
		m_octSettinfo->recoverOctSettingWithSnapshot();
		m_octSettinfo->m_cfgIsChange = 1;
		//ChangeCfg(0);
		m_Controller->m_strScanMode = m_octSettinfo->scan_mode;

		if (m_bProcessAcquireFrameDataRes)
		{
			//showMsgInfo("SM Enface data acquire done.");
			if(enface_mode==0){
			//	uint8* data = 0;
			//	int w, h;
			//	m_Controller->getEnfaceAcqData(&data, w, h);
			//	cv::Mat img(h, w, CV_8UC1, data);
			//	cv::Mat adjedImg = m_Controller->adjustEnfacePic(img.clone());
			//	emit EnfaceAcqDone(adjedImg);
			}
			else if(enface_mode == 1)
			{
				//uint8* data = 0;
				//int w, h;
				//m_Controller->getEnfaceAcqData(&data, w, h);
				//cv::Mat img(h, w, CV_8UC1, data);
				//cv::Mat adjedImg = m_Controller->adjustEnfacePic(img.clone());
				//string file_name= imgPath+"/" +"enface_sm.png";
				//cv::imwrite(file_name, adjedImg);
			}
			else{
			//current no this mode.
			}

		}
		else
		{
			m_enfaceAcqStatus = EnfaceAcq_Err;
			//showMsgInfo("SM Enface data acquire err.");
			LOG4CPLUS_ERROR(g_octLogger, "SM Enface data acquire err.");
		}
		th.join();
		m_acqState = ACQ_STATE_IDLE;
		if(m_enfaceAcqStatus!= EnfaceAcq_Err){
			m_enfaceAcqStatus = EnfaceAcq_Done;
		}
		//StartPreview();
	}
	catch (std::exception& ex) {
		showMsgInfo(ex.what());
		m_acqState = ACQ_STATE_ERROR;
		m_enfaceAcqStatus= EnfaceAcq_Err;
		LOG4CPLUS_ERROR(g_octLogger, "enface ACQ EXCEPTION" << ex.what());
	}
}
void OCTSystemCtrl::AcquireProcessV2()
{
/*	if (CfgPara::GetInstance()->isEnfaceSMEnabled()) {
		EnfaceAcqParams para;
		para.index = 0;
		para.scanmode = ACQ_ENFACE_SM;
		AcquireEnfaceSMOCTProcess(para);
	}*/	
	//int cmd[3];
	//for (int i = 1; i <= m_octSettinfo->bscan_step; ++i)
	//{
	//	cmd[0] = m_octSettinfo->bscan_step;
	//	cmd[1] = i;
	//	PreAcquireProcess(cmd);
	//	AcquireProcessStepByStep(cmd);
	//}



     //主动停止preview
	 StopPreview();

	m_OneAcqTotalStep = 1;
	m_OneAcqIndex = 1;


	//所用执行线程都执行完成，避免与preview完成冲突
	m_Controller->initiate(10);

	//监控物理运动是否完成
	m_Controller->InitTrajTaskDone();

	double  fYRangeV = m_octSettinfo->fYRangeVCfg;
	float overLen = 0.0;
	if (!m_isAlign)
	{
		*m_octSettinfo->isSleepOCTAcq = false;
	}
	else
	{
		*m_octSettinfo->isSleepOCTAcq = true;
	}
	if (m_octSettinfo->getIsSleepOCTAcq())
	{
		overLen = m_octSettinfo->stepAcqOverLen;//重叠高度
	}
	int TotalStep = m_OneAcqTotalStep;  //扫描次数
	float stepLen = (fYRangeV + (TotalStep - 1) * overLen) / TotalStep;//扫描高度

	//float m_i = -fYRangeV / 2 + (m_OneAcqIndex - 1) * overLen + stepLen / 2;
	float m_i = -fYRangeV / 2 + stepLen / 2 + (stepLen - overLen) * (m_OneAcqIndex - 1);
	m_octSettinfo->fYOffsetV = m_i + m_octSettinfo->fYOffsetVCfg + m_octSettinfo->fYOffsetVDynamic;
	m_octSettinfo->fYRangeV = stepLen;

	m_octSettinfo->fXOffsetV = calculateXOffsetV(m_octSettinfo->fXOffsetVCfg, m_octSettinfo->fXOffsetVDynamic, m_robotWidgets);
	m_octSettinfo->uiNumBscan = (m_octSettinfo->uiNumBscanCfg + m_OneAcqTotalStep - 1) / m_OneAcqTotalStep;
	ChangeCfg(1);

	m_current_acquired_img_path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;



	std::ostringstream oss;
	oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
	//m_current_acquired_img_file = m_current_acquired_img_path + "/" + m_octSettinfo->SampleName + "_" + stScanType + oss.str();

	if (m_OneAcqTotalStep == 1)
	{
		m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original";
	}
	else
	{
		m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original" + "/" + std::to_string(m_OneAcqIndex);
	}

	m_Controller->resetAcquireDataSet(m_current_acquired_img_file);//保留bin文件使用




	m_Controller->getDataAsynchronousPre("3D");
	
	//m_Controller->sendDACData();
	std::thread t1(&OCTSystemCtrl::asysSendDACData, this);
	bool returnValue = m_Controller->getDAQData();
	showMsgInfo("copy acq data finish: Daq:" + QString((returnValue == true ? "TRUE" : "FALSE")).toStdString() + " DAC:" + QString(m_asysSendDACDataState == 0 ? "TRUE" : "FALSE").toStdString());
	onAcquireComplete();
}
void OCTSystemCtrl::asysSendDACData()
{
	m_asysSendDACDataState = m_Controller->sendDACData();
}

void OCTSystemCtrl::eye_blink_task_handler()
{
	if (!do_eye_blink_check_switch) {
		LOG4CPLUS_INFO(g_octLogger, "the eye blink check disable.");
		return;
	}
	clock_t t1 = clock();
	while (m_Controller->m_acq_doing)
	{
		clock_t gap = clock()-t1;
		int show_notice = 0;
		clock_t max_gap = 10000;
		if (ControlFlow::m_ignore_eye_blink) {
			LOG4CPLUS_INFO(g_octLogger, "User has been ignore eye blink.");
			break;
		}
		if (m_Controller->m_eye_blink_times > 3)   {
			emit AcqProgressNoticeSignal(m_Controller->m_eye_blink_times, m_Controller->m_eye_blink_times, false);
		}
		if (m_Controller->m_stop_acq_manual) {
			emit AcqProgressNoticeSignal(m_Controller->m_eye_blink_times, m_Controller->m_eye_blink_times, true);
			return;
		}
		if (m_Controller->m_stop_acq_manual) {
			emit AcqProgressNoticeSignal(m_Controller->m_eye_blink_times, m_Controller->m_eye_blink_times, true);
			return;
		}
		Sleep(50);
	}
	emit AcqProgressNoticeSignal(m_Controller->m_eye_blink_times, m_Controller->m_eye_blink_times, true);
}

void OCTSystemCtrl::AcquireProcess()
{
	try
	{
		//主动停止preview
		StopPreview();
		if (m_octSettinfo->m_cfgIsChange != 0)
		{
			ChangeCfg(1);
			m_octSettinfo->m_cfgIsChange = 0;
		}
		m_octSettinfo->fXOffsetV = calculateXOffsetV(m_octSettinfo->fXOffsetVCfg, m_octSettinfo->fXOffsetVDynamic, m_robotWidgets);
		m_octSettinfo->fYOffsetV = m_octSettinfo->fYOffsetVCfg + m_octSettinfo->fYOffsetVDynamic;
		m_Controller->setScanPatternOffsetV(m_octSettinfo->fXOffsetV, m_octSettinfo->fYOffsetV);

		std::string scan_mode = m_octSettinfo->scan_mode;
		//Monitor::Enter(this);
	    m_current_acquired_img_path =   m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;

		QDir dir(QString::fromUtf8(m_current_acquired_img_path.c_str()));
		if (!fs::exists(m_current_acquired_img_path))
		{
			fs::create_directories(m_current_acquired_img_path);
		}
		

		std::ostringstream oss;
		oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
		//m_current_acquired_img_file = m_current_acquired_img_path + "/" + m_octSettinfo->SampleName + "_" + stScanType + oss.str();
	
		  // 获取当前的exam_id和record_index
		int currentExamId = CurContext::GetInstance()->curExamReportID();  // 需要您提供获取当前exam_id的方法
		int currentRecordIndex = m_octSettinfo->SampleIndex;

		// 检查是否已存在相同的记录
		bool isRetest = ExamRecordManager::GetInstance()->hasRecordByExamIdAndIndex(currentExamId, currentRecordIndex);

		m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original";
		
		//保存序列图
		if (fs::exists(m_current_acquired_img_file))
		{
			fs::remove_all(m_current_acquired_img_file);
		}
		fs::create_directories(m_current_acquired_img_file);

		std::ofstream file(m_current_acquired_img_path + "/" + oss.str() + "/info.txt");  // 默认覆盖模式
		if (file.is_open())
		{
			oss.str("");
			oss.clear();
			oss << "_" << m_octSettinfo->fXRangeV << "x" << m_octSettinfo->fYRangeV
				<< "_P" << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;

			if (scan_mode == "circle" || scan_mode == "spiral")
			{
				oss.clear();
				oss << "_" << m_octSettinfo->fRi << "x" << m_octSettinfo->fRo
					<< "_P" << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
			}
			else if (scan_mode == "scatter")
			{
				oss.clear();
				oss << "_" << m_octSettinfo->uiAc << "x" << m_octSettinfo->uiBc << "-" << m_octSettinfo->fRScatter
					<< "_P" << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
			}
			file << scan_mode<< oss.str();  // 写入字符串
			file.close();
		}

		if (scan_mode == "3D")
		{
			std::string  strYImage = m_current_acquired_img_file + "/10086.tiff";
			if (fs::exists(m_current_acquired_img_file))
			{
				if (!m_imageYZ.empty())
				{
					cv::imwrite(strYImage, m_imageYZ);
				}
			}
			else
			{

			}
		}

		//所用执行线程都执行完成，避免与preview完成冲突
		m_Controller->initiate(10);

		//监控物理运动是否完成
		m_Controller->InitTrajTaskDone();
		std::thread t1(&OCTSystemCtrl::AcquireTrjIsDone, this);

		//std::thread t2(&OCTSystemCtrl::MergeFilesSync, this); 
		MergeFilesSyncTask* task = new MergeFilesSyncTask();
		task->setAutoDelete(true);
		pool.start(task);


		m_Controller->resetAcquireDataSet(m_current_acquired_img_file);//保留bin文件使用
		bool returnValue = m_Controller->getAcquireDataSet(scan_mode);
		if (!returnValue)
		{
			m_acqState = ACQ_STATE_ERROR;
			return;
		}
		//存储current_acquired_img_file 结果图片
		std::string strPath = m_current_acquired_img_file + ".bin";

		m_bProcessAcquireFrameDataRes = m_Controller->processAcquireFrameData(strPath);
		const ExamRecord* curRecord = CurContext::GetInstance()->curExamRecord();
		ExamRecordManager::GetInstance()->updateScanPicOffSetInfo(curRecord->record_id, CfgPara::GetInstance()->m_scanPicOffsetInfo);
		if (m_bProcessAcquireFrameDataRes)
		{
			showMsgInfo("Process acquire data finish!");
			m_acqState |= ACQ_STATE_STEP_DATA_DONE;
		}
		else
		{
			m_acqState = ACQ_STATE_ERROR;
		}
		t1.join();
		m_acqState = ACQ_STATE_PROCESS_ALL_FINISH;
		// 根据是否重测发送不同的信号
		if (isRetest) {
			emit acquireRetested(fs::path(m_current_acquired_img_file).parent_path().string());// 扫描完序号要加一,去除"/original"
		}
		else {
			emit acquireFinished(fs::path(m_current_acquired_img_file).parent_path().string());// 扫描完序号要加一,去除"/original"
		}
	}
	catch (std::exception& ex) {
		showMsgInfo(ex.what());
		m_acqState = ACQ_STATE_ERROR;
	}

}

int OCTSystemCtrl::PreAcquireProcess(int* para)
{
	//if (m_octSettinfo->scan_name.find("OCTA") < 0)
	//{
	//	return 0;
	//}

	//主动停止preview
	StopPreview();
	if (para != NULL)
	{
		m_OneAcqTotalStep = para[0];//总步数
		m_OneAcqIndex = para[1];//当前步数
	}
	else
	{
		m_OneAcqTotalStep = 1;
		m_OneAcqIndex = 1;
	}

	//所用执行线程都执行完成，避免与preview完成冲突
	m_Controller->initiate(10);

	//监控物理运动是否完成
	m_Controller->InitTrajTaskDone();

	double  fYRangeV = m_octSettinfo->fYRangeVCfg;
	float overLen =0.0;
	if (!m_isAlign)
	{
		*m_octSettinfo->isSleepOCTAcq = false;
	}
	else
	{
		*m_octSettinfo->isSleepOCTAcq = true;
	}
	if (m_octSettinfo->getIsSleepOCTAcq())
	{
		overLen = m_octSettinfo->stepAcqOverLen;//重叠高度
	}
	int TotalStep = m_OneAcqTotalStep;  //扫描次数
	float stepLen = (fYRangeV + (TotalStep - 1) * overLen) / TotalStep;//扫描高度

	//float m_i = -fYRangeV / 2 + (m_OneAcqIndex - 1) * overLen + stepLen / 2;
	float m_i =  - fYRangeV / 2 + stepLen / 2 + (stepLen - overLen) * (m_OneAcqIndex - 1);
	m_octSettinfo->fYOffsetV = m_i+ m_octSettinfo->fYOffsetVCfg+ m_octSettinfo->fYOffsetVDynamic;
	m_octSettinfo->fYRangeV = stepLen;

	m_octSettinfo->fXOffsetV = calculateXOffsetV(m_octSettinfo->fXOffsetVCfg, m_octSettinfo->fXOffsetVDynamic, m_robotWidgets);
    m_octSettinfo->uiNumBscan = (m_octSettinfo->uiNumBscanCfg + m_OneAcqTotalStep - 1) / m_OneAcqTotalStep;
	ChangeCfg(1);

	m_current_acquired_img_path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;



	std::ostringstream oss;
	oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
	//m_current_acquired_img_file = m_current_acquired_img_path + "/" + m_octSettinfo->SampleName + "_" + stScanType + oss.str();

	if (m_OneAcqTotalStep == 1)
	{
		m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original";
	}
	else
	{
		m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original" + "/" + std::to_string(m_OneAcqIndex);
	}

	m_Controller->resetAcquireDataSet(m_current_acquired_img_file);//保留bin文件使用
	bool returnValue = m_Controller->getAcquireDataSetPre(m_octSettinfo->scan_mode);
	if (!returnValue)
	{
		m_acqState = ACQ_STATE_ERROR;
	}

	m_acqPreIsDone = true;
	return 0;
}
bool OCTSystemCtrl::readNumFromFile(std::string filename, int& num) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> num) {
		return true;
	}
	else {
		return false;
	}
}
void OCTSystemCtrl::AcquireProcessMultScan(int* para)
{
	if (CfgPara::GetInstance()->isEnfaceSMEnabled()) {
		EnfaceAcqParams para;
		para.index = 0;
		para.scanmode = ACQ_ENFACE_SM;
		unsigned int m_acqState_pre = m_acqState;
		AcquireEnfaceSMOCTProcess(para);
		m_acqState = m_acqState_pre;
	}

	//if (!m_acqPreIsDone)
	//{
	//	PreAcquireProcess(para);
	//}
	StopPreview();

	m_OneAcqTotalStep = 1;
	m_OneAcqIndex = 1;

	readNumFromFile("c:\\tmp\\eye_blink_check.txt", m_octSettinfo->m_eye_blink_check);//是否检查角度
	ControlFlow::m_ignore_eye_blink = false;//是否忽略眨眼
	if (!do_eye_blink_check_switch) {
		ControlFlow::m_ignore_eye_blink = true;
	}
	m_Controller->m_stop_acq_manual = false;
	//所用执行线程都执行完成，避免与preview完成冲突
	m_Controller->initiate(10);

	//监控物理运动是否完成
	m_Controller->InitTrajTaskDone();

	double  fYRangeV = m_octSettinfo->fYRangeVCfg;
	float overLen = 0.0;
	if (!m_isAlign)
	{
		*m_octSettinfo->isSleepOCTAcq = false;
	}
	else
	{
		*m_octSettinfo->isSleepOCTAcq = true;
	}
	if (m_octSettinfo->getIsSleepOCTAcq())
	{
		overLen = m_octSettinfo->stepAcqOverLen;//重叠高度
	}
	int TotalStep = m_OneAcqTotalStep;  //扫描次数
	float stepLen = (fYRangeV + (TotalStep - 1) * overLen) / TotalStep;//扫描高度

	//float m_i = -fYRangeV / 2 + (m_OneAcqIndex - 1) * overLen + stepLen / 2;
	float m_i = -fYRangeV / 2 + stepLen / 2 + (stepLen - overLen) * (m_OneAcqIndex - 1);
	m_octSettinfo->fYOffsetV = m_i + m_octSettinfo->fYOffsetVCfg + m_octSettinfo->fYOffsetVDynamic;
	m_octSettinfo->fYRangeV = stepLen;

	m_octSettinfo->fXOffsetV = calculateXOffsetV(m_octSettinfo->fXOffsetVCfg, m_octSettinfo->fXOffsetVDynamic, m_robotWidgets);
	m_octSettinfo->uiNumBscan = (m_octSettinfo->uiNumBscanCfg + m_OneAcqTotalStep - 1) / m_OneAcqTotalStep;
	ChangeCfg(1);

	m_current_acquired_img_path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;



	std::ostringstream oss;
	oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
	//m_current_acquired_img_file = m_current_acquired_img_path + "/" + m_octSettinfo->SampleName + "_" + stScanType + oss.str();


	m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original";
	


	m_Controller->resetAcquireDataSet(m_current_acquired_img_file);//保留bin文件使用
	//bool returnValue = m_Controller->getAcquireDataSetPre(m_octSettinfo->scan_mode);
	//if (!returnValue)
	//{
	//	m_acqState = ACQ_STATE_ERROR;
	//}

	m_acqPreIsDone = true;

	QDir dir(QString::fromUtf8(m_current_acquired_img_path.c_str()));
	if (!fs::exists(m_current_acquired_img_path))
	{
		fs::create_directories(m_current_acquired_img_path);
	}

	string rawDataFile = "";
	if ((m_octSettinfo->m_log & (1 << 2)) != 0)
	{
		rawDataFile = m_current_acquired_img_file + ".bin";
	}
	else
	{
		//保存序列图
		if (fs::exists(m_current_acquired_img_file))
		{
			fs::remove_all(m_current_acquired_img_file);
		}
	}
	fs::create_directories(m_current_acquired_img_file);



	m_OneAcqTotalStep = 1;
	m_OneAcqIndex = 1;

	int index = m_OneAcqIndex;
	std::string scan_mode = m_octSettinfo->scan_mode;

	// 开始采集图像提示音（快速）
	if (FixationTrackCtrl::GetInstance() != nullptr)
	{
		FixationTrackCtrl::GetInstance()->audioPlay(3); // quick_beep
	}
	//bool returnValue = m_Controller->getAcquireDataSetStart(scan_mode, m_OneAcqTotalStep, m_OneAcqIndex, rawDataFile);
	//bool returnValue = m_Controller->getDataAsynchronousPre(scan_mode);
	showMsgInfo("start acq: " + scan_mode +" "+ to_string(m_OneAcqTotalStep) + "_" + to_string(m_OneAcqIndex));
	m_Controller->m_acq_doing = true;
	m_Controller->m_eye_blink_times = 0;
	bool returnValue = m_Controller->getDataAsynchronousPre(scan_mode);
	std::thread monitor_eye_blink_task(&OCTSystemCtrl::eye_blink_task_handler, this);
	//m_Controller->sendDACData();
	std::thread t1(&OCTSystemCtrl::asysSendDACData, this);
	returnValue  = m_Controller->getDAQData();

	showMsgInfo("copy acq data finish: Daq:" +   QString((returnValue==true?"TRUE":"False")).toStdString() + " DAC:" + QString(m_asysSendDACDataState == 0 ? "TRUE" : "False").toStdString() +
		" " + to_string(m_OneAcqTotalStep) + "_" + to_string(m_OneAcqIndex));
	if (!returnValue)
	{
		t1.join();
		m_Controller->m_acq_doing = false;
		monitor_eye_blink_task.join();
		m_acqState = ACQ_STATE_ERROR;
		emit Blockstatus(FALSE, m_OneAcqIndex);
		emit m_robotWidgets->btRobInitPosClicked();
		m_bProcessAcquireFrameDataRes = false;
		emit ProcessDatastatus(m_bProcessAcquireFrameDataRes ? FALSE : TRUE, 1);
		std::thread([this]() {
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));

			qDebug() << "独立线程中延迟执行audioPlay stop";

			if (FixationTrackCtrl::GetInstance() != nullptr)
			{
				qDebug() << "调用audioPlay(5)";
				FixationTrackCtrl::GetInstance()->stopAudio();
				qDebug() << "audioPlay(5)完成";
			}
			}).detach(); // 分离线程，让它独立运行
		return;
	}
	else
	{
		//m_acqState |= ACQ_STATE_MOTION_DONE;
		emit Blockstatus(FALSE, m_OneAcqIndex);
	}
	m_acqState |= ACQ_STATE_MOTION_DONE;
	
	std::string strPath = m_current_acquired_img_file ;
	//m_bProcessAcquireFrameDataRes = m_Controller->processAcquireFrameData(strPath, m_OneAcqTotalStep, m_OneAcqIndex);



	//m_bProcessAcquireFrameDataRes = true;

	//showMsgInfo("Pro acq data finish:" + to_string(m_bProcessAcquireFrameDataRes) +
	//	" " + to_string(m_OneAcqTotalStep) + "_" + to_string(m_OneAcqIndex));
	//if (m_bProcessAcquireFrameDataRes)
	//{
	//	m_acqState = ACQ_STATE_PROCESS_ALL_FINISH;
	//}
	//else
	//{
	//	m_acqState = ACQ_STATE_ERROR;
	//}
	m_acqPreIsDone = false;
	if (m_OneAcqTotalStep == m_OneAcqIndex)
	{
		m_octSettinfo->uiNumBscan = m_octSettinfo->uiNumBscanCfg;
		m_octSettinfo->fYRangeV = m_octSettinfo->fYRangeVCfg;
		m_octSettinfo->m_cfgIsChange = true;
	}
	t1.join();
	m_Controller->m_acq_doing = false;
	monitor_eye_blink_task.join();
	if (acq_manual_mode==1) {
		if (FixationTrackCtrl::GetInstance() != nullptr)
		{
			FixationTrackCtrl::GetInstance()->audioPlay(4); // stop
		}
		onAcquireComplete();
	}	
	acq_manual_mode = 0;
}


void OCTSystemCtrl::AcquireProcessStepByStep(int* para)
{
	if (CfgPara::GetInstance()->isEnfaceSMEnabled()) {
		EnfaceAcqParams para;
		para.index = 0;
		para.scanmode = ACQ_ENFACE_SM;
		unsigned int m_acqState_pre = m_acqState;
		AcquireEnfaceSMOCTProcess(para);
		m_acqState = m_acqState_pre;
	}

	if (!m_acqPreIsDone)
	{
		PreAcquireProcess(para);
	}

	QDir dir(QString::fromUtf8(m_current_acquired_img_path.c_str()));
	if (!fs::exists(m_current_acquired_img_path))
	{
		fs::create_directories(m_current_acquired_img_path);
	}

	string rawDataFile = "";
	if ((m_octSettinfo->m_log & (1 << 2)) != 0)
	{
		rawDataFile = m_current_acquired_img_file + ".bin";
	}
	else
	{
		//保存序列图
		if (fs::exists(m_current_acquired_img_file))
		{
			fs::remove_all(m_current_acquired_img_file);
		}
	}
	fs::create_directories(m_current_acquired_img_file);


	if (para != NULL)
	{
		m_OneAcqTotalStep = para[0];//总步数
		m_OneAcqIndex = para[1];//当前步数
	}

	int index = m_OneAcqIndex;
	std::string scan_mode = m_octSettinfo->scan_mode;

	//if (scan_mode != "3D") {return;}
	//PreAcquireProcess(); 

	std::thread t1(&OCTSystemCtrl::AcquireTrjIsDone, this);
	// 开始采集图像提示音（快速）
	if (FixationTrackCtrl::GetInstance() != nullptr)
	{
		FixationTrackCtrl::GetInstance()->audioPlay(3); // quick_beep
	}
	bool returnValue = m_Controller->getAcquireDataSetStart(scan_mode, m_OneAcqTotalStep, m_OneAcqIndex, rawDataFile);

	showMsgInfo("copy acq data finish:"+ to_string(returnValue) +
		" " + to_string(m_OneAcqTotalStep) + "_" + to_string(m_OneAcqIndex));
	if (!returnValue)
	{
		m_acqState = ACQ_STATE_ERROR;
		emit Blockstatus(TRUE, m_OneAcqIndex);
		return;
	}
	else
	{
		//m_acqState |= ACQ_STATE_MOTION_DONE;
		emit Blockstatus(FALSE, m_OneAcqIndex);
	}

	//分布采集不进行图像处理
	//if (m_OneAcqTotalStep > 1 &&  rawDataFile == "")
	//{
	//	m_bProcessAcquireFrameDataRes = true;
	//}
	//else
	//{
	//	MergeFilesSyncTask* task = new MergeFilesSyncTask();
	//	task->setAutoDelete(true);
	//	pool.start(task);

	//	std::string strPath = m_current_acquired_img_file ;
	//	m_bProcessAcquireFrameDataRes = m_Controller->processAcquireFrameData(strPath, m_OneAcqTotalStep, m_OneAcqIndex);
	//}
	m_bProcessAcquireFrameDataRes = true;

	showMsgInfo("Pro acq data finish:" + to_string(m_bProcessAcquireFrameDataRes) +
		" " + to_string(m_OneAcqTotalStep) + "_" + to_string(m_OneAcqIndex));
	if (m_bProcessAcquireFrameDataRes)
	{
		m_acqState = ACQ_STATE_PROCESS_ALL_FINISH;
	}
	else
	{
		m_acqState = ACQ_STATE_ERROR;
	}
	m_acqPreIsDone = false;
	if (m_OneAcqTotalStep == m_OneAcqIndex)
	{
	//// 获取当前的exam_id和record_index
	//int currentExamId = CurContext::GetInstance()->curExamReportID();  // 需要您提供获取当前exam_id的方法
	//int currentRecordIndex = m_octSettinfo->SampleIndex;
	//// 检查是否已存在相同的记录
	//bool isRetest = ExamRecordManager::GetInstance()->hasRecordByExamIdAndIndex(currentExamId, currentRecordIndex);
	//	if (m_OneAcqTotalStep == 1)
	//	{
	//		if (isRetest)
	//		{
	//			emit acquireRetested(fs::path(m_current_acquired_img_file).parent_path().string()); // 扫描完序号要加一,去除"/original"
	//		}
	//		else
	//		{
	//			emit acquireFinished(fs::path(m_current_acquired_img_file).parent_path().string()); // 扫描完序号要加一,去除"/original"
	//		}
	//	}
	//	else
	//	{
	//		if (isRetest)
	//		{
	//			emit acquireRetested(fs::path(m_current_acquired_img_file).parent_path().parent_path().string()); // 扫描完序号要加一,去除"/original"
	//		}
	//		else
	//		{
	//			emit acquireFinished(fs::path(m_current_acquired_img_file).parent_path().parent_path().string()); // 扫描完序号要加一,去除"/original"
	//		}
	//		//仅 ==0 没有调用，才调用
	//		if ((m_octSettinfo->m_log & (1 << 2)) == 0)
	//		{
	//			AcquireProcessDataFile();
	//		}
	//		
	//	}
		m_octSettinfo->uiNumBscan = m_octSettinfo->uiNumBscanCfg;
		m_octSettinfo->fYRangeV = m_octSettinfo->fYRangeVCfg;
		m_octSettinfo->m_cfgIsChange = true;
	}
	t1.join();
}

void OCTSystemCtrl::onAcquireComplete()
{

	std::thread ([this]{
		// 获取当前的exam_id和record_index
		int currentExamId = AcquirePara::GetInstance()->currentExamId;
		int currentRecordIndex = AcquirePara::GetInstance()->sampleIndex;
		// 检查是否已存在相同的记录
		bool isRetest = ExamRecordManager::GetInstance()->hasRecordByExamIdAndIndex(currentExamId, currentRecordIndex);
		m_acqState = ACQ_STATE_CALC;
		emit updateCalcPic(1);
		//没有选择 only acq data
		if ((m_octSettinfo->m_log & (1 << 1)) == 0)
		{
			AcquireProcessDataFile();
		}
		if (!m_bProcessAcquireFrameDataRes)
		{
			showMsgInfo("Data process fail.Please try again.");
			//LOG4CPLUS_INFO(g_octLogger, "process acquire frame data fail.");
			m_acqState = ACQ_STATE_IDLE;
			emit CanDrag();
			emit updateCalcPic(2);
			return;
		}
		std::ostringstream oss;
		oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
		std::string current_index_folder = m_current_acquired_img_path + "/" + oss.str();
		bool is_left_eye = m_robotWidgets->isLeftEyeChecked();
		std::string inputPath = "";		
		string enface_big_file = "";
		if (is_left_eye) {
			enface_big_file = "enface_OS_0.tiff";
		}
		else {
			enface_big_file = "enface_OD_0.tiff";
			
		}
		inputPath = current_index_folder + "/../" + enface_big_file;
		if (!fs::exists(inputPath)) {
			//inputPath = is_left_eye? "../resources/OCTA_left.png":"../resources/OCTA_right.png";
			//LOG4CPLUS_INFO(g_octLogger, "enface pic not find and will use default pic instead." << inputPath.c_str());
			LOG4CPLUS_INFO(g_octLogger, "enface pic not find." << inputPath.c_str());
		}
		else {
			CopyAndSaveAsPng(inputPath, current_index_folder + "/enface_merge.png");
		}

		//CopyAndSaveAsPng(inputPath, current_index_folder +"/enface_merge.png");

		m_acqState = ACQ_STATE_IDLE;
		emit CanDrag();
		if (m_OneAcqTotalStep == 1)
		{
			if (isRetest)
			{
				emit acquireRetested(fs::path(m_current_acquired_img_file).parent_path().string()); // 扫描完序号要加一,去除"/original"
			}
			else
			{
				emit acquireFinished(fs::path(m_current_acquired_img_file).parent_path().string()); // 扫描完序号要加一,去除"/original"
			}
		}
		else
		{
			////仅 ==0 没有调用，才调用
			//if ((m_octSettinfo->m_log & (1 << 2)) == 0)
			//{
			//	AcquireProcessDataFile();
			//}
			if (isRetest)
			{
				emit acquireRetested(fs::path(m_current_acquired_img_file).parent_path().parent_path().string()); // 扫描完序号要加一,去除"/original"
			}
			else
			{
				emit acquireFinished(fs::path(m_current_acquired_img_file).parent_path().parent_path().string()); // 扫描完序号要加一,去除"/original"
			}
		}
		}).detach();

}

void OCTSystemCtrl::AcquireProcessDataFile()
{
	//showMsgInfo("End Acquire Process DataFile!");
	//return;
	DataBuffer readData[2];
	
	int copyIndex = 0;
	int processIndex = (copyIndex + 1) % 2;
	//强相关：从最后一次开始计算，少一次数据拷贝
	for (int i = m_OneAcqTotalStep; i > 0 ; --i)
	{
		//m_OneAcqIndex = i + 1;
		m_OneAcqIndex = i;
		m_current_acquired_img_path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;
		std::ostringstream oss;
		oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
		//m_current_acquired_img_file = m_current_acquired_img_path + "/" + m_octSettinfo->SampleName + "_" + stScanType + oss.str();

		if (m_OneAcqTotalStep == 1)
		{
			m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original";
		}
		else
		{
			m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str() + "/original" + "/" + std::to_string(m_OneAcqIndex);
		}

		showMsgInfo("Beg process stepNum:"+ std::to_string(m_OneAcqIndex));
		if (i >= 2)
		{
			//预拷贝数据
			std::thread th([&](){
				DataBuffer* buf = &readData[copyIndex];
				//拷贝上step的数据
				int  OneAcqIndex = m_OneAcqIndex -1;
				std::ostringstream oss;
				oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
			std::string current_acquired_img_file = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;
				if (m_OneAcqTotalStep == 1)
				{
					current_acquired_img_file = current_acquired_img_file + "/" + oss.str() + "/original";
				}
				else
				{
					current_acquired_img_file = current_acquired_img_file + "/" + oss.str() + "/original" + "/" + std::to_string(OneAcqIndex);
				}


				//numPixels, uInt_32 numAscan, uInt_32 numBscan, uInt_32 uiNumBscanTotalRepeat, uInt_32 uiPackageSize)
				int StepBscan = m_octSettinfo->uiNumBscan / m_OneAcqTotalStep;
				buf->Init(m_octSettinfo->uiNumPixel, m_octSettinfo->uiNumAscan, StepBscan, m_octSettinfo->uiNumBscanRepeat,0);
				
				//管理的虚拟内存
				char* memSlefAddr = m_octSettinfo->getMemRawAddr();
				unsigned long long Len = m_octSettinfo->uiNumPixel * m_octSettinfo->uiNumAscan * StepBscan * m_octSettinfo->uiNumBscanRepeat;
				if (memSlefAddr == NULL)
				{
					string rawDataFile = "";
					rawDataFile = current_acquired_img_file + ".bin";
					ifstream is;
					is.open(rawDataFile, ios::in | ios::binary);
					
					is.read(reinterpret_cast<char*>(buf->GetOriginalDataPoint()), Len * 2);
					is.close();
					if ((this->m_octSettinfo->m_log & (1 << 8)) == 0)
					{
						remove(rawDataFile.c_str());
					}
				}
				else
				{
					memcpy(reinterpret_cast<char*>(buf->GetOriginalDataPoint()),
						memSlefAddr + Len * 2 * (i-2),Len * 2);
				}

				buf->SetIndexFrame(StepBscan * m_octSettinfo->uiNumBscanRepeat);
				buf->Success(true);
			});

			//最后一次使用m_Controller中的保留内存，赋值null
			DataBuffer* addr = (i == m_OneAcqTotalStep ? NULL : &readData[processIndex]);
			std::string strPath = m_current_acquired_img_file ;
			if (!m_octSettinfo->m_isCollectCancel) {
				m_bProcessAcquireFrameDataRes = m_Controller->processAcquireFrameData(strPath, m_OneAcqTotalStep, m_OneAcqIndex, addr, m_isAlign);
			}
			else {
				m_bProcessAcquireFrameDataRes = false;
				LOG4CPLUS_WARN(g_octLogger, "AcquireProcessDataFile task canceled by user.");
			}
			//LOG4CPLUS_WARN(g_octLogger, "111:" << clock());
			if (m_bProcessAcquireFrameDataRes)
			{
				m_acqState = ACQ_STATE_PROCESS_ALL_FINISH;
			}
			else
			{
				m_acqState = ACQ_STATE_ERROR;
			}
			//LOG4CPLUS_WARN(g_octLogger, "222: " << clock() <<" res: " << m_bProcessAcquireFrameDataRes);
			emit ProcessDatastatus(m_bProcessAcquireFrameDataRes ? FALSE : TRUE,i);
			th.join();
			//LOG4CPLUS_WARN(g_octLogger, "th thread done: " << clock());
		}
		else  //==1 不需要预拷贝数据
		{
			std::string strPath = m_current_acquired_img_file ;
			DataBuffer* addr = (i == m_OneAcqTotalStep ? NULL : &readData[processIndex]);
			if (!m_octSettinfo->m_isCollectCancel) {
				m_bProcessAcquireFrameDataRes = m_Controller->processAcquireFrameData(strPath, m_OneAcqTotalStep, m_OneAcqIndex, addr, m_isAlign);
			}
			else {
				m_bProcessAcquireFrameDataRes = false;
			}
			
			if (m_bProcessAcquireFrameDataRes)
			{
				m_acqState = ACQ_STATE_PROCESS_ALL_FINISH;
			}
			else
			{
				m_acqState = ACQ_STATE_ERROR;
			}
			emit ProcessDatastatus(m_bProcessAcquireFrameDataRes ? FALSE : TRUE, 1);
		}
		copyIndex = (copyIndex + 1) % 2;
		processIndex = (copyIndex + 1) % 2;

	}
	showMsgInfo("End Acquire Process DataFile!");
}

void OCTSystemCtrl::OCTPreview()
{
	std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;

	clock_t start = clock(), end;
	bool retValCheck = false;
	//std::chrono::time_point<std::chrono::steady_clock> start_time1 = std::chrono::steady_clock::now();
	do
	{
		try
		{
			if (*app_exit == true) {
				break;
			}
			if (m_StartPreview)
			{
				m_Controller->initiate(10);
			}
			if (m_octSettinfo->m_cfgIsChange != 0)
			{
				ChangeCfg(0);
				m_octSettinfo->m_cfgIsChange = 0;
				m_StartPreview = true;
			}
			m_octSettinfo->fXOffsetV = calculateXOffsetV(m_octSettinfo->fXOffsetVCfg, m_octSettinfo->fXOffsetVDynamic, m_robotWidgets);
			m_octSettinfo->fYOffsetV = m_octSettinfo->fYOffsetVCfg + m_octSettinfo->fYOffsetVDynamic;
			m_Controller->setScanPatternOffsetV(m_octSettinfo->fXOffsetV, m_octSettinfo->fYOffsetV);
			


			if (m_octSettinfo->m_isResetDAQBoard)
			{
				m_Controller->initiate(20);
				m_octSettinfo->m_isResetDAQBoard = false;
			}
			if (m_resetGray)
			{
				m_Controller->ResetGraylevel();
				m_resetGray = false;
			}

			if (m_StartPreview)
			{
				m_Controller->setCircleScanPattern();
				
			}
			//bool returnValue = m_Controller->getPreviewV3(m_octSettinfo->fpreviewxz, m_octSettinfo->scan_mode);

			bool returnValue = m_Controller->getConnectPreview(m_StartPreview? 0:1, octui::PREVIEW,m_octSettinfo->scan_mode);
			if (m_octRetinalStart == 1)
			{
				m_lstPos.push_back(clock());
				m_focusPro->ProcessData(m_imageXZ);
			}

			m_StartPreview = false;

			if (!returnValue)
			{

			}
		}
		catch (std::exception& ex)
		{
			return;
		}
	} while (!m_StopPreview);
}
/* flag: 拍图过程填1*/
void OCTSystemCtrl::ChangeCfg(int flag)
{	
	if (flag == 1)
	{
		AcquirePara::GetInstance()->mode_id = mode_id;
		AcquirePara::GetInstance()->IsLefeEyeCheck = IsLefeEyeCheck;
		AcquirePara::GetInstance()->is_fixed = is_fixed;
	}

	m_Controller->ChangeCfg(flag);
}

bool OCTSystemCtrl::readAvgPicNum(std::string filename, int& picNum) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> picNum) {
		return true;
	}
	else {
		return false;
	}
}
cv::Mat OCTSystemCtrl::PreviewPicAvgProcess(std::deque<cv::Mat>& pic_buffer,cv::Mat& currentSum,const cv::Mat& pic)
{
	//return pic.clone();
	//size_t start = clock();
	if (pic.empty() || m_previewAVGNum <= 1) {
		return pic;
	}

	cv::Size size = pic.size();
	int channels = pic.channels();
	int type = pic.type();
	int float_type = CV_32FC(channels);  


	if (currentSum.empty() ||
		currentSum.size() != size ||
		currentSum.channels() != channels ||
		currentSum.type() != float_type) {  

		currentSum = cv::Mat::zeros(size, float_type);
		pic_buffer.clear();
	}


	cv::Mat float_frame;
	pic.convertTo(float_frame, float_type);  
	if (pic_buffer.size() >= static_cast<size_t>(m_previewAVGNum)) {

		cv::subtract(currentSum, pic_buffer.front(), currentSum);
		pic_buffer.pop_front();
	}
	cv::add(currentSum, float_frame, currentSum);
	pic_buffer.push_back(float_frame);  

	double scale = 1.0 / static_cast<double>(pic_buffer.size());
	cv::Mat avg_float;
	currentSum.convertTo(avg_float, float_type, scale);

	cv::Mat result;
	avg_float.convertTo(result, type);
	//size_t end = clock();
	//LOG4CPLUS_TRACE(g_octLogger, "PreviewPicProcess time" << end - start);
	return result;
}

cv::Mat OCTSystemCtrl::PreviewPicAvgProcessv1(std::deque<cv::Mat>& pic_buffer, cv::Mat& currentSum, const cv::Mat& pic)
{
	//size_t start=clock();
	if (pic.empty() || m_previewAVGNum <= 1) {
		return pic;
	}

	int rows = pic.rows;
	int cols = pic.cols;
	int total = rows * cols;

	if (currentSum.empty() || currentSum.size() != pic.size() || currentSum.type() != CV_32S) {
		currentSum = cv::Mat::zeros(rows, cols, CV_32S);
		pic_buffer.clear();
	}

	cv::Mat result(rows, cols, pic.type());
	const uint8_t* new_ptr = pic.ptr<uint8_t>(0);          // 新帧
	int32_t* sum_ptr = currentSum.ptr<int32_t>(0);         // 累加器
	uint8_t* out_ptr = result.ptr<uint8_t>(0);             // 输出

	const uint8_t* old_ptr = nullptr;
	bool window_full = (pic_buffer.size() >= static_cast<size_t>(m_previewAVGNum));


	if (window_full) {
		old_ptr = pic_buffer.front().ptr<uint8_t>(0);
	}

	int count = window_full ? m_previewAVGNum : static_cast<int>(pic_buffer.size() + 1);
#pragma omp parallel  for
	for (int i = 0; i < total; ++i) {
		int32_t new_val = static_cast<int32_t>(new_ptr[i]);

		if (window_full) {
			int32_t old_val = static_cast<int32_t>(old_ptr[i]);
			sum_ptr[i] = sum_ptr[i] - old_val + new_val;
		}
		else {
			sum_ptr[i] += new_val;
		}
		out_ptr[i] = static_cast<uint8_t>((sum_ptr[i] + count / 2) / count);
	}
	if (window_full) {
		pic_buffer.pop_front();
	}
	pic_buffer.push_back(pic);
	//size_t end=clock();
	//LOG4CPLUS_TRACE(g_octLogger,"PreviewPicProcessv1 time" << end-start);
	return result;
}

void OCTSystemCtrl::previewYAvgImgsTask() {
	cv::Mat avg_img;
	std::deque<cv::Mat> imagesY;
	//std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;
	while (true)
	{
		if (m_StartPreview = true)
		{
			if (m_cap_y_image_buffer.size() >= m_octSettinfo->cap_imgs_avg_num) {
				{
					std::lock_guard lock(m_cap_y_image_buffer_mutex);
					imagesY.clear();
					for (const auto& img : m_cap_y_image_buffer) {
						imagesY.push_back(img.clone());
					}
				}
				
				avg_img = fuseImagesPhaseAligned(imagesY);
				if (!avg_img.empty())
				{
					avg_img.copyTo(m_imageYZ_preview);
					avg_img.setTo(0);
				}
			}
			else {

			}
		}
		else {
			break;
		}
		if (m_StopPreview) {
			break;
		}
		Sleep(1);
	}
}

void OCTSystemCtrl::previewXAvgImgsTask() {
	cv::Mat avg_img;
	std::deque<cv::Mat> imagesX;
	//std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;

	while (true)
	{	
		//if (*app_exit = true) {
		//	break;
		//}
		if (m_StartPreview = true)
		{
			if (m_cap_x_image_buffer.size() >= m_octSettinfo->cap_imgs_avg_num) {
				{
					std::lock_guard lock(m_cap_x_image_buffer_mutex);
					imagesX.clear();
					for (const auto& img : m_cap_x_image_buffer) {
						imagesX.push_back(img.clone());
					}
				}
				avg_img = fuseImagesPhaseAligned(imagesX);
				if (!avg_img.empty())
				{
					avg_img.copyTo(m_imageXZ_preview);
					avg_img.setTo(0);
				}
			}
			else {

			}
		}
		else {
			break;
		}
		if (m_StopPreview) {
			break;
		}
		Sleep(1);
	}
}
cv::Mat OCTSystemCtrl::fuseImagesPhaseAligned(const std::deque<cv::Mat>& images)
{
	//size_t start = clock();
	
	if (images.empty()) {
		return cv::Mat();
	}
	// ---------- 基本信息 ----------
	const cv::Mat& ref = images[0];
	cv::Size size = ref.size();
	int channels = ref.channels();
	int type = ref.type();



	// ---------- 参考帧（32F） ----------
	cv::Mat ref32;
	ref.convertTo(ref32, CV_32F);

	// ---------- Hanning 窗 ----------
	cv::Mat hann;
	cv::createHanningWindow(hann, size, CV_32F);

	// ---------- 累加器 ----------
	cv::Mat acc = cv::Mat::zeros(size, CV_32FC(channels));
	//cv::Mat maxImg;
	bool isFirst = true;
	int validCount = 0;

	// ---------- 遍历帧 ----------
	for (size_t i = 0; i < images.size(); ++i)
	{
		cv::Mat img32;
		images[i].convertTo(img32, CV_32F);

		cv::Mat aligned = img32;

		// ---------- phaseCorrelate 对齐（跳过参考帧） ----------
		if (i > 0)
		{
			cv::Point2d shift =
				cv::phaseCorrelate(ref32.mul(hann), img32.mul(hann));


			
			// ---------- 位移筛选（防错帧） ----------
			if (std::abs(shift.x) > 200 || std::abs(shift.y) > 200) {
				shift.x = 0;
				shift.y = 0;
			}
			else if (std::abs(shift.x) > 50 || std::abs(shift.y) > 50) {
				//shift.x = 0;
				//shift.y = 0;
				continue;   // 丢弃异常帧
			}

			cv::Mat M = (cv::Mat_<double>(2, 3) <<
				1, 0, -shift.x,
				0, 1, -shift.y);

			cv::warpAffine(img32, aligned, M, size,
				cv::INTER_LINEAR, cv::BORDER_REFLECT101);
		}

		// ---------- 累加 ----------
		acc += aligned;
		++validCount;

		// ---------- max ----------
		//if (isFirst) {
		//	maxImg = aligned.clone();
		//	isFirst = false;
		//}
		//else {
		//	cv::max(maxImg, aligned, maxImg);
		//}
	}

	if (validCount < 2) {
		return cv::Mat();
	}

	// ---------- 平均 ----------
	acc /= static_cast<float>(validCount);

	// ---------- avg + max 融合 ----------
	cv::Mat result;
	//cv::addWeighted(acc, 0.35f, maxImg, 0.65f, 0.0, result);
	//result.convertTo(result, type);
	acc.convertTo(result, type);
	//LOG4CPLUS_DEBUG(g_octLogger, "avg time：" << clock()-start);
	return result;
}

cv::Mat OCTSystemCtrl::fuseImagesPhaseAlignedv1(const std::deque<cv::Mat>& images_in, int dirx)
{
	if (images_in.size() < 2) {
		return cv::Mat();
	}

	std::deque<cv::Mat> images;
	{
		std::lock_guard<std::mutex> lock(
			dirx == 1 ? m_cap_x_image_buffer_mutex : m_cap_y_image_buffer_mutex
		);
		for (const auto& img : images_in) {
			images.push_back(img.clone());
		}
	}

	const cv::Size size = images[0].size();
	const int type = images[0].type();
	const int channels = images[0].channels();

	// ---------- 转为 32F ----------
	std::vector<cv::Mat> imgs32;
	imgs32.reserve(images.size());
	for (const auto& img : images) {
		cv::Mat tmp;
		img.convertTo(tmp, CV_32F);
		imgs32.push_back(std::move(tmp));
	}

	// ---------- 计算每帧相对于全局参考的位移 ----------
	std::vector<cv::Point2d> shifts;
	shifts.reserve(imgs32.size());

	// 使用第一帧作为初始参考
	cv::Mat ref = imgs32[0].clone();
	cv::Mat hann;
	cv::createHanningWindow(hann, size, CV_32F);

	for (size_t i = 0; i < imgs32.size(); ++i) {
		cv::Point2d shift = cv::phaseCorrelate(ref.mul(hann), imgs32[i].mul(hann));
		shifts.push_back(shift);
	}

	// ---------- 异常位移剔除 + 中值滤波平滑 ----------
	const double MAX_SHIFT = 15.0;   // 像素
	const double OUTLIER_THRESH = 20.0;

	// 先剔除极端异常
	for (auto& s : shifts) {
		if (std::abs(s.x) > OUTLIER_THRESH || std::abs(s.y) > OUTLIER_THRESH) {
			s.x = s.y = 0; // 或标记为无效
		}
	}

	// 中值滤波平滑位移（窗口大小=3）
	if (shifts.size() >= 3) {
		std::vector<cv::Point2d> smoothed = shifts;
		for (size_t i = 1; i < shifts.size() - 1; ++i) {
			std::vector<double> xs = { shifts[i - 1].x, shifts[i].x, shifts[i + 1].x };
			std::vector<double> ys = { shifts[i - 1].y, shifts[i].y, shifts[i + 1].y };
			std::nth_element(xs.begin(), xs.begin() + 1, xs.end());
			std::nth_element(ys.begin(), ys.begin() + 1, ys.end());
			smoothed[i].x = xs[1];
			smoothed[i].y = ys[1];
		}
		shifts = std::move(smoothed);
	}

	// ---------- 对齐所有帧到统一坐标系 ----------
	std::vector<cv::Mat> aligned_imgs;
	aligned_imgs.reserve(imgs32.size());
	int validCount = 0;

	for (size_t i = 0; i < imgs32.size(); ++i) {
		auto& s = shifts[i];
		// 再次过滤过大位移（平滑后仍可能超限）
		if (std::abs(s.x) > MAX_SHIFT || std::abs(s.y) > MAX_SHIFT) {
			continue; // 丢弃异常帧
		}

		cv::Mat M = (cv::Mat_<double>(2, 3) << 1, 0, -s.x, 0, 1, -s.y);
		cv::Mat warped;
		cv::warpAffine(imgs32[i], warped, M, size,
			cv::INTER_LINEAR, cv::BORDER_REFLECT101);
		aligned_imgs.push_back(warped);
		++validCount;
	}

	if (validCount < 2) {
		return cv::Mat();
	}

	// ---------- 融合：加权平均 + 最大值 ----------
	cv::Mat avg = cv::Mat::zeros(size, CV_32FC(channels));
	//cv::Mat maxImg = aligned_imgs[0].clone();

	for (const auto& img : aligned_imgs) {
		avg += img;
		//cv::max(maxImg, img, maxImg);
	}
	avg /= static_cast<float>(validCount);

	//// 可调融合权重：avg 保留低噪底，max 保留高对比结构
	//cv::Mat fused;
	//cv::addWeighted(avg, 0.6f, maxImg, 0.4f, 0.0f, fused);

	// ---------- 转回原始类型 ----------
	cv::Mat result;
	avg.convertTo(result, type);
	return result;
}

double matchTemplateCorr(const cv::Mat& I1, const cv::Mat& I2)
{
	CV_Assert(I1.size() == I2.size());
	CV_Assert(I1.type() == CV_64F && I2.type() == CV_64F);

	cv::Scalar mean1, std1;
	cv::Scalar mean2, std2;

	cv::meanStdDev(I1, mean1, std1);
	cv::meanStdDev(I2, mean2, std2);

	if (std1[0] < 1e-12 || std2[0] < 1e-12)
		return 0.0;

	cv::Mat I1z = I1 - mean1[0];
	cv::Mat I2z = I2 - mean2[0];

	double numerator = cv::sum(I1z.mul(I2z))[0];
	double denominator = std1[0] * std2[0] * I1.total();

	return numerator / denominator;
}

bool OCTSystemCtrl::cacheXImgs(cv::Mat& mat,bool isready){
	if (!isready)
	{
		LOG4CPLUS_DEBUG(g_octLogger, "cap x pic status:" << isready);
		return false;
	}

	{
		std::lock_guard<std::mutex> lock(m_cap_x_image_buffer_mutex);
		if (!m_cap_x_image_buffer.empty() &&
			m_cap_x_image_buffer.front().size() != mat.size()) {
			m_cap_x_image_buffer.clear();
		}
		m_cap_x_image_buffer.push_back(mat.clone());

		if (m_cap_x_image_buffer.size() > static_cast<size_t>(m_octSettinfo->cap_imgs_avg_num)) {
			m_cap_x_image_buffer.pop_front();
		}
	}
	return true;
}

bool OCTSystemCtrl::cacheYImgs(cv::Mat& mat, bool isready) {
	if (!isready)
	{
		LOG4CPLUS_DEBUG(g_octLogger, "cap y pic status:" << isready);
		return false;
	}
	else{
		std::lock_guard<std::mutex> lock(m_cap_y_image_buffer_mutex);
		if (!m_cap_y_image_buffer.empty() &&
			m_cap_y_image_buffer.front().size() != mat.size()) {
			m_cap_y_image_buffer.clear();
		}
		m_cap_y_image_buffer.push_back(mat.clone());

		if (m_cap_y_image_buffer.size() > static_cast<size_t>(m_octSettinfo->cap_imgs_avg_num)) {
			m_cap_y_image_buffer.pop_front();
		}
	}

	return true;
}

void OCTSystemCtrl::ProcessPicture(void* pData, int iLen, int width, int hight)
{
	if (pData == NULL) return;
	
	if (iLen == 1)
	{
		{//必须 SemMgr 生命周期
			SemMgr sem(m_semImageYZ);
			cv::Mat mat(hight, width, CV_8UC1, pData);
#if 0
			if (m_previewAVGNum >= 1) {
				//avg1 = PreviewPicProcess(m_imageXZDeque, m_imageXZCurrentSum, mat.clone());
				avg1 = PreviewPicProcessv1(m_imageXZDeque, m_imageXZCurrentSum, mat.clone());
				avg1.copyTo(m_imageXZ);
			}
			else {
				mat.copyTo(m_imageXZ);
			}	
#else
			mat.copyTo(m_imageXZ);
			cacheXImgs(mat, 1);	
#endif			
			mat.copyTo(m_imageXZ_Dialog);
		}
		if (m_octSettinfo->scan_mode == "circle" || m_octSettinfo->scan_mode == "spiral")
		{
			m_PreviewImageState = 1;
			m_iViewDataFrameCnt++;
		}
		if ((m_octSettinfo->m_log & (1 << 10)) != 0)
		{
			std::vector<cv::Mat> iImgs;
			std::vector<cv::Mat> ResImgs;
			iImgs.push_back(m_imageXZ);
			p_RealTimeDenoised->RunSession(iImgs, ResImgs, 1);
			//m_imageXZClone = ResImgs[0];
			cv::cvtColor(ResImgs[0], m_imageXZClone, cv::COLOR_BGR2GRAY);
			cv::imwrite("C:/Users/admin/Desktop/testttt/11.png", m_imageXZClone);


			//unsigned int curTimeClock = clock();
			//cv::imwrite("C:/Users/admin/Desktop/testttt/xz/" + std::to_string(curTimeClock) + ".png", m_imageXZ);
			//cv::imwrite("C:/Users/admin/Desktop/testttt/yz/" + std::to_string(curTimeClock) + ".png", m_imageYZ);
		}

		if (m_octSettinfo->isStartCapture)
		{
			unsigned int curTimeClock = clock();

			int catchValueRes = 1;
			catchValueRes = m_focusPro->CatchValueData(m_imageXZ);

			if (catchValueRes == 0)
			{
				if (m_SaveFlowPictureTime == curTimeClock / 500)
				{
					m_SaveFlowPictureCnt++;
				}
				else
				{
					m_SaveFlowPictureCnt = 1;
					m_SaveFlowPictureTime = curTimeClock / 500;


				}
				if (m_SaveFlowPictureCnt <= 3)
				{
					std::string strPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;
					std::ostringstream oss;
					oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
					strPath += "/" + oss.str() + "/snap";
					//保存序列图
					if (!fs::exists(strPath))
					{
						fs::create_directories(strPath);
					}

					std::ostringstream oss1;
					oss1 << std::setw(4) << std::setfill('0') << m_octSettinfo->s_acqCaptureIndex;
					strPath += "/" + oss1.str() + ".tiff";
					if (m_octSettinfo->s_acqCaptureIndex > 999999) {
						m_octSettinfo->s_acqCaptureIndex = 0;
					}
					else {
						++m_octSettinfo->s_acqCaptureIndex;
					}
					cv::imwrite(strPath, m_imageXZ);
						//// 获取当前的exam_id和record_index
						//int currentExamId = CurContext::GetInstance()->curExamReportID();
						//int currentRecordIndex = m_octSettinfo->SampleIndex;

						//// 检查是否已存在相同的记录
						//bool isRetest = ExamRecordManager::GetInstance()->hasRecordByExamIdAndIndex(currentExamId, currentRecordIndex);

						//// 不是重测才发送仅抓拍信号
						//if (!isRetest)
						//{
							std::string snapPath = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;
							std::ostringstream pathOss;
							pathOss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
							snapPath += "/" + pathOss.str();

							emit snapCaptured(snapPath);
						//}
				}
			}
		}
	}
	else if (iLen == 2)
	{
		{//必须 SemMgr 生命周期
			SemMgr sem(m_semImageYZ);
			cv::Mat mat(hight, width, CV_8UC1, pData);
#if 0
			if (m_previewAVGNum >= 1) {
				//avg2 = PreviewPicProcess(m_imageYZDeque, m_imageYZCurrentSum, mat.clone());
				avg2 = PreviewPicProcessv1(m_imageYZDeque, m_imageYZCurrentSum, mat.clone());
				avg2.copyTo(m_imageYZ);
			}
			else {
				mat.copyTo(m_imageYZ);
			}	
#else
			//mat.copyTo(m_imageYZ);
			cacheYImgs(mat,1);
#endif
			mat.copyTo(m_imageYZ);
			mat.copyTo(m_imageYZ_Dialog);
		}

		m_PreviewImageState = 1;
		m_iViewDataFrameCnt++;
	}
	else if (iLen == 3)
	{
		if (m_octRetinalStart == 1)
		{

			long* clk = (long*)pData;
			m_lstPos.push_back(clk[0]);
			//m_lstPos.push_back(clock() - 200);

			//pin_ptr<System::Byte> p = &xz_Image_bytes[0];
			//unsigned char* pDataTmp = p;
			//cv::Mat mat(Image_bytes_h, Image_bytes_w, CV_8UC1, pDataTmp);
			m_focusPro->ProcessData(m_imageXZ);
		}

	}
}

void OCTSystemCtrl::ProcessRAWData(void* pData, int iLen, int iWidth, int iHeigh)
{
	SemMgr sem(m_semSpectrumViewData);
	if (m_SpectrumViewData.size() != iWidth)
	{
		m_SpectrumViewData.resize(iWidth);
	}
	memcpy(&m_SpectrumViewData[0], pData, iWidth * sizeof(short));
}

void OCTSystemCtrl::AcquireTrjIsDone()
{
	int begin = clock();
	int i = 0;
	long long  TrajNum = 0;
	 
	for (i = 0; i < 1000; i++)
	{
		if (this->m_Controller->isTrajTaskDone(&TrajNum))
		{
			int len = TrajNum * m_octSettinfo->fExposureTime * 1000 + 50;
			std::this_thread::sleep_for(std::chrono::milliseconds(len));
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));;//10000 最多10秒
	}
	m_acqState |= ACQ_STATE_MOTION_DONE;

	//if (Waitting::acquirStep != 1)
	//{
	//	Waitting::acquirStep = 1;
	//}
	//if (m_log)
	//{
	//	ofstream logger("../log/timing.log", ofstream::app);
	//	logger << __FUNCTION__ << "\t" << "begin ：" << begin << "  ready time(*10ms): " << i << " TrajNum: " << TrajNum << "  sleep time(dac cost):  " << TrajNum * this->fExposureTime * 1000 + 50 << std::endl;
	//	logger.close();
	//}
		// 采集完成一次，先停止，OCTA拍摄多次
	if (FixationTrackCtrl::GetInstance() != nullptr && m_acqState == ACQ_STATE_MOTION_DONE)
	{
		FixationTrackCtrl::GetInstance()->audioPlay(2);
	}
}

void OCTSystemCtrl::showMsgInfo(std::string msg)
{
	if (m_strMsgInfo.size() == 0)
	{
		m_strMsgInfo = "OCT " + QTime::currentTime().toString("mm:ss").toStdString() + " " + msg + "\n";
	}
	else
	{
		m_strMsgInfo += "OCT " + QTime::currentTime().toString("mm:ss").toStdString() + " " + msg + "\n";
	}
}

void OCTSystemCtrl::MergeFilesSync()
{
	try
	{
		int sampNum = m_octSettinfo->SampleIndex;
		int uiNumBscan =  m_octSettinfo->uiNumBscan;
		std::string scan_mode = m_octSettinfo->scan_mode;

		string  path = m_current_acquired_img_file;
		//ImageProcess imageWrapper(path + ".tiff");
		//imageWrapper.MergeFilesByStep("init", path + ".tiff", m_octSettinfo->is_compression == true ? 5 : 0);
		int ShowPicCnt = 0;
		int m_AcqShouleFileNum = uiNumBscan;
		if (scan_mode == "single")
		{
			m_AcqShouleFileNum = 1;
		}
		else if (scan_mode == "cross")
		{
			m_AcqShouleFileNum = 2;
		}
		else if ((scan_mode == "circle") || (scan_mode == "spiral") || (scan_mode == "scatter"))
		{
			m_AcqShouleFileNum = m_octSettinfo->uiBc;
		}
		//cslong 20221117 
		m_AcqShouleFileNum = m_AcqShouleFileNum * m_octSettinfo->uiNumBscanRepeat;

		//OCTA
		if (scan_mode == "3D" && m_octSettinfo->bscan_step != 1)
		{
			m_AcqShouleFileNum = m_AcqShouleFileNum / m_octSettinfo->uiNumBscanRepeat;
		}

		//System::IO::File::Copy("../resources/run.gif", path + ".gif", true);
		//m_UpdateThumbnail = true;

		int tryCnt = 0;
		while (true)
		{
			tryCnt++;
			try
			{

				std::this_thread::sleep_for(std::chrono::milliseconds(100));
				std::vector<std::string> arrFile;
				for (const auto& entry : std::filesystem::directory_iterator(path)) {
					if (entry.is_regular_file()) {
						arrFile.push_back(entry.path().string());
					}
				}

				for (const auto& file : arrFile) {
					std::string strName = file.substr(file.find_last_of("\\/") + 1, 4);
					int fileNum = std::stoi(strName);
					if (fileNum == ShowPicCnt) {
						std::string str = path + "\\" + strName + ".tiff";
						//imageWrapper.MergeFilesByStep(str, "", m_octSettinfo->is_compression ? 5 : 0);
						ShowPicCnt++;
						tryCnt = 0;
						emit updateAcqState("Acq pic:  "+ QString::number(sampNum) + "-" + QString::number(ShowPicCnt));
					}
				}

				if (m_acqState == ACQ_STATE_ERROR)
				{
					return;
				}
				if (tryCnt > (10 * 20)) {   //20s 没有处理一张图片，证明异常
					showMsgInfo("GetFiles timeout !  ");
					//m_acqState = ACQ_STATE_ERROR;
					emit updateAcqState("Acq pic:" + QString::number(sampNum) + " timeout!");
					return;
				}
				if (m_AcqShouleFileNum == ShowPicCnt)
				{
					break;
				}
			}
			catch (std::exception ex)
			{
				int dd = 90;
			}
		}

		if (m_AcqShouleFileNum == ShowPicCnt)
		{
			//m_acqState |= (1 << 2);
			////imageWrapper.MergeFilesByStep("", path + ".tiff", m_octSettinfo->is_compression == true ? 5 : 0);
			//m_acqState |= (1 << 3);
			//if (m_3DRegistrator && scan_mode == "3D")
			//{
			//	showMsgInfo("Begin 3D registrator.");
			//	std::vector<cv::Mat> registrated_volume_img;
			//	//m_3DReg->get_registrated_volume_img(msclr::interop::marshal_as<std::string>(path),registrated_volume_img);
			//	m_3DReg->get_registrated_volume_img(path,
			//		registrated_volume_img, static_cast<int>(m_octSettinfo->uiNumAscan));
			//	path += "_reg";

			//	if (fs::exists(path))
			//	{
			//		fs::remove_all(path);
			//	} 
			//	fs::create_directory(path);


			//	for (int i = 0; i < registrated_volume_img.size(); ++i)
			//	{
			//		ostringstream oss;

			//		oss.clear();
			//		oss << path<< std::setw(4) << std::setfill('0') << i;
			//		std::string pathIndex = oss.str();

			//		vector<int> para;
			//		para.push_back(TIFFTAG_COMPRESSION);//TIFFTAG_COMPRESSION, COMPRESSION_NONE); 
			//		para.push_back(COMPRESSION_LZW);
			//		cv::imwrite(pathIndex, registrated_volume_img[i], para);
			//	}
			//}
		}
		else {
			showMsgInfo("MergeFilesSync  error！！");
		}

		//m_acqState |= (1 << 4);
	}
	catch (std::exception &ex) {
		showMsgInfo("MergeFilesSync " + std::string(ex.what()));

		//m_acqState = -1;
	}
}

void OCTSystemCtrl::DispersionFunc()
{
	//主动停止preview
	StopPreview();

	float a2, a3;
	bool returnValue = m_Controller->Dispersion(a2, a3);
	if (returnValue == false)
	{
		return ;
	}
	{
		m_Controller->resetDispersion(dispModeGS, dispFrame, dispTests, a2, a3); // update the value of a2 and a3
		//m_Controller->SaveParaToFile("DataProcess/dispA2/Data", dispA2.ToString());
		//m_Controller->SaveParaToFile("DataProcess/dispA3/Data", dispA3.ToString());
		m_octSettinfo->dispA2 = a2;
		m_octSettinfo->dispA3 = a3;
		m_octSettinfo->SaveOCTConfigToFile();
	}
	StartPreview();
}
void OCTSystemCtrl::RefreshBcgrBtnFunc()
{
	//主动停止preview
	StopPreview();
	dispModeGS = false;
	getBackground();
}
bool OCTSystemCtrl::getBackground()
{
	float a2, a3;
	m_Controller->initiate(10);
	bool returnValue = m_Controller->getBackground(dispModeGS, a2, a3);

	if (returnValue == false)
	{
		return false;
	}
	if (dispModeGS)
	{
		m_Controller->resetDispersion(dispModeGS, dispFrame, dispTests, a2, a3); // update the value of a2 and a3
		dispModeGS = false;
		//m_Controller->SaveParaToFile("DataProcess/dispA2/Data", dispA2.ToString());
		//m_Controller->SaveParaToFile("DataProcess/dispA3/Data", dispA3.ToString());
		m_octSettinfo->dispA2 = a2;
		m_octSettinfo->dispA3 = a3;
		m_octSettinfo->SaveOCTConfigToFile();
	}
}

bool OCTSystemCtrl::DoDualArmlAdjust(int shouldRef, int shouldSamp)
{
	m_comRefArm->GotoAbsPos(shouldRef, 0);
	m_comPolarizerA->GotoAbsPos(shouldSamp, 0);
	std::this_thread::sleep_for(std::chrono::milliseconds(200));
	m_comRefArm->WaitLastAbsPosArrived();
    m_comPolarizerA->WaitLastAbsPosArrived();
	return true;
}

void OCTSystemCtrl::onGrayValueChanged(int grayLevel)
{
	//调用重置方法  
	m_resetGray = true;
}


void OCTSystemCtrl::DiopterSet(int flag)
{
	// 1：远视， 2：近视， 3：高度近视， 4：婴儿， 5：未知
	if (flag == 1) 
	{
		// 眼轴短5mm
		m_focusRefBeginPos = m_comRefArm->CalibrationPulse + 10000;
		m_focusPolarizerABeginPos = m_comPolarizerA->CalibrationPulse;
	}
	else if (flag == 2)
	{
		// CalibrationPulse对应眼轴25mm
		m_focusRefBeginPos = m_comRefArm->CalibrationPulse;
		m_focusPolarizerABeginPos = m_comPolarizerA->CalibrationPulse;
	}
	else if (flag == 3)
	{
		// 眼轴长5mm
		m_focusRefBeginPos = m_comRefArm->CalibrationPulse - 10000;
		m_focusPolarizerABeginPos = m_comPolarizerA->CalibrationPulse;
	}
	else if (flag == 4)
	{
		// 婴儿从15mm-25mm
		m_focusRefBeginPos = m_comRefArm->CalibrationPulse + 20000;
		m_focusPolarizerABeginPos = m_comPolarizerA->CalibrationPulse; 
		m_focusRefDistance = 10000;
		m_needRefFind = true;
	}
	else if (flag == 5)
	{
		// 成人从20mm-30mm
		m_focusRefBeginPos = m_comRefArm->CalibrationPulse + 10000;
		m_focusPolarizerABeginPos = m_comPolarizerA->CalibrationPulse;
		m_focusRefDistance = 15000;
		m_needRefFind = true;
	}
}

float OCTSystemCtrl::getContrastOnLensValue(float elec_value)
{
	clock_t t1 = clock();
	// step 1: 下发电控透镜的电流elec_value
	bool result = g_OCTSysytemCtrl->SetLensValue(elec_value);

	// step 2: 等待透镜调整完成返回
	if (!result) {
		return -1; // Error in setting lens current
	}
	clock_t t2 = clock();

	// step 3: 获取当前图像，计算对比度
	bool resGetPic = false;
	cv::Mat previewImg = GetPic(1, resGetPic);
	clock_t t3 = clock();

	float contrast_value = m_focusPro->calculateContrast(previewImg);
	clock_t t4 = clock();
	std::cout << ">>>LensConsum: " << std::to_string(t2 - t1) <<
		" GetPicConsum: " << std::to_string(t3 - t2) <<
		" CalContraConsum: " << std::to_string(t4 - t3) << std::endl;

	// 保存预览图
	if ((m_octSettinfo->m_log & (1 << 7)) != 0)
	{
		string str = "../data/focusPic/" + std::to_string(clock()) +
			"_" + std::to_string(elec_value) + ".png";
		cv::imwrite(str, previewImg);
	}

	return contrast_value;
}

bool OCTSystemCtrl::DoMotorAdjust()
{
	showMsgInfo("归位-进行中");
	m_comRefArm->GotoAbsPos(m_focusRefBeginPos, 0);
	//m_comPolarizerA->GotoAbsPos(m_focusPolarizerABeginPos, 0);
	std::this_thread::sleep_for(std::chrono::milliseconds(200));

	m_comRefArm->WaitLastAbsPosArrived();
	//m_comPolarizerA->WaitLastAbsPosArrived();

	// 设置液体透镜初始值
	bool result = g_OCTSysytemCtrl->SetLensValue(-20.0);
	if (!result) {
		return false;
	}

	showMsgInfo("归位-完成");

	return true;
}


bool OCTSystemCtrl::DoRefArmFind()
{
	if (m_needRefFind == false) return false;

	showMsgInfo("眼轴匹配-进行中");

	//1:到起始位置
	m_lstPos.clear();
	m_focusPro->ClearRes();

	m_comRefArm->GotoAbsPos(m_focusRefBeginPos, 1);
	//m_comPolarizerA->GotoAbsPos(m_focusPolarizerABeginPos, 1);
	int curRefPos = m_comRefArm->GetCurPos();
	m_focusPro->SetSaveFlag((m_octSettinfo->m_log & (1 << 7)) != 0 ? true : false);

	//2:开始运动
	//参考臂从正常往高度近视走一遍，样本臂不动
	m_octRetinalStart = 1;
	m_comRefArm->GotoAbsPos(m_focusRefBeginPos - m_focusRefDistance, 1);
	m_octRetinalStart = 0;	// 不再存图了

	//3:计算结果，识别到眼底存在的图像的下标。然后运动到相应位置
	int Index;
	long long axisClk;
	double index_radio;
	if (!m_focusPro->GetRetinaIndex(Index, index_radio))
	{
		if (Index < m_lstPos.size())
		{
			axisClk = m_lstPos[Index];
			int refPos = m_focusRefBeginPos;
			if(m_comRefArm->getPos(axisClk, refPos))
			{
				//4：电机开始运动，让图像中存在眼底
				//showMsgInfo("======> " + refPos);
				m_comRefArm->GotoAbsPos(refPos, 1);
				/*showMsgInfo("begin: " + std::to_string(m_focusRefBeginPos) + "  move: " + std::to_string(refPos - curRefPos));*/
				showMsgInfo("眼轴匹配-完成");
				return true;
			}
		}
	}

	//m_octRetinalStart = 3;
	showMsgInfo("眼轴匹配-失败");
	return false;

}


bool OCTSystemCtrl::DoAutoFocusAdjust()
{
	showMsgInfo("自动对焦-进行中");
	emit enableBtAllArmStatusSig(false);
	// 液体透镜对焦
	if (m_productVer == 100003) 
	{
		float left = -80;
		float right = 80;
		int maxIterations = 10; // 越大精度越高
		float epsilon = 2.0;	// 越小精度越高

		// 先发一次flag=0，停止预览动作
		bool resGetPic = false;
		GetPic(0, resGetPic);

		while (maxIterations > 0 && (right - left) > epsilon) {
			// 检查中断标志
			if (m_shouldStopFocus) {
				std::cout << "自动对焦已中断" << std::endl;
				emit enableBtAllArmStatusSig(true);
				StartPreview();  // 恢复预览
				return false;
			}
			
			float mid_1 = left + (right - left) / 3.0;
			float mid_2 = right - (right - left) / 3.0;

			float contrast_1 = getContrastOnLensValue(mid_1);
			float contrast_2 = getContrastOnLensValue(mid_2);

			if (contrast_1 < contrast_2) {
				left = mid_1;
			}
			else {
				right = mid_2;
			}
			maxIterations--;
		}
		// 设置最终电压
		float mid_value = left + (right - left) / 2.0;
		if (g_OCTSysytemCtrl->SetLensValue(mid_value)) {
			//对焦完成
			showMsgInfo("LensValue: " + std::to_string(mid_value));
			showMsgInfo("自动对焦-完成");
			emit enableBtAllArmStatusSig(true);
			// 重新打开图像预览
			StartPreview();

			return true;
		}
	}
	// 电机对焦
	else
	{
		//1:到起始位置
		m_lstPos.clear();
		m_focusPro->ClearRes();
		if (!m_needRefFind) {
			m_comRefArm->GotoAbsPos(m_focusRefBeginPos, 1);
		}
		m_comPolarizerA->GotoAbsPos(m_focusPolarizerABeginPos, 1);
		int curRefPos = m_comRefArm->GetCurPos();
		int curSampPos = m_comPolarizerA->GetCurPos();
		m_focusPro->SetSaveFlag((m_octSettinfo->m_log & (1 << 7)) != 0 ? true : false);

		if (m_productVer == 100001)
		{
			m_focusSampEndPos = 3200;
			//2:开始对焦运动
			// minDistanceInRange由两个电机的最小能走距离限制
			int minDistanceInRange = min(m_comRefArm->m_maxPulseCnt - curRefPos, m_focusPolarizerABeginPos - m_focusSampEndPos);
			// 一直减样本臂，同时加参考臂
			m_octRetinalStart = 1;
			m_comPolarizerA->GotoAbsPos(curSampPos - minDistanceInRange, 0);
			m_comRefArm->GotoAbsPos(curRefPos + minDistanceInRange, 1);
			m_octRetinalStart = 0;	// 不再存图了

			//3:计算结果，并运动到对焦位置
			int focusIndex;
			long focusClk;
			double index_radio;
			if (!m_focusPro->GetFocusIndex(focusIndex, index_radio)) {
				int refPos = curRefPos;
				int sampPos = curSampPos;
				if (focusIndex < m_lstPos.size())
				{
					if (m_comRefArm->getPos(index_radio, minDistanceInRange, refPos))
					{
						m_comRefArm->GotoAbsPos(curRefPos + refPos, 0);
						m_comPolarizerA->GotoAbsPos(curSampPos - refPos, 1);
					}
				}
				//对焦完成
				showMsgInfo("begin: " + std::to_string(curRefPos) + "  move: " + std::to_string(refPos));
				showMsgInfo("自动对焦-完成");
				return true;
			}
		}
		else  if (m_productVer == 100000)
		{
			m_focusSampEndPos = m_comPolarizerA->m_maxPulseCnt;
			int refMotorStep = 1600;
			int samMotorStep = int((float)refMotorStep * m_comPolarizerA->m_ScrewPitch / m_comRefArm->m_ScrewPitch);
			std::cout << "m_comPolarizerA->m_ScrewPitch " << m_comPolarizerA->m_ScrewPitch << "m_comRefArm->m_ScrewPitch " << m_comRefArm->m_ScrewPitch << std::endl;
			//2:开始对焦运动
			// minDistanceInRange由两个电机的最小能走(物理)距离限制
			double minDistanceInRange = min(double(m_comRefArm->m_maxPulseCnt - curRefPos) / refMotorStep, double(m_focusSampEndPos - curSampPos) / samMotorStep);
			std::cout << "minDistanceInRange " << minDistanceInRange << "m_focusSampEndPos " << m_focusSampEndPos << "samMotorStep " << samMotorStep << std::endl;

			// 一直减样本臂，同时加参考臂
			m_octRetinalStart = 1;
			m_comRefArm->GotoAbsPosNF(curRefPos + int(minDistanceInRange * refMotorStep), 0);
			m_comPolarizerA->GotoAbsPosNF(curSampPos + int(minDistanceInRange * samMotorStep), 1);
			m_octRetinalStart = 0;	// 不再存图了
			m_comRefArm->WaitLastAbsPosArrived();

			//3:计算结果，并运动到对焦位置
			int focusIndex;
			long long focusClk;
			double index_radio;
			if (!m_focusPro->GetFocusIndex(focusIndex, index_radio, false)) {
				int targetRefPos = 0;
				int targetSamPos = 0;

				std::map<long long, int>   posMap = m_comRefArm->GetCurPosMap();
				if (focusIndex < m_lstPos.size())
				{
					focusClk = m_lstPos[focusIndex];
					if (m_comRefArm->getPos(focusClk, targetRefPos) && m_comPolarizerA->getPos(focusClk, targetSamPos))
					{
						m_comRefArm->GotoAbsPosNF(targetRefPos, 0);
						m_comPolarizerA->GotoAbsPosNF(targetSamPos, 1);
						m_comRefArm->WaitLastAbsPosArrived();
					}
				}


				//std::ostringstream oss;
				//for (auto iter = posMap.begin(); iter != posMap.end(); ++iter)
				//{
				//	oss << (*iter).first << "  " << (*iter).second << endl;

				//}
				//// 以追加模式写入文件
				//std::string fileName = "log/Ref" + to_string(targetRefPos) + ".txt";
				//std::ofstream file(fileName, std::ios::app);
				//if (file.is_open()) {
				//	file << oss.str() << std::endl;
				//	file.close();
				//}

				//std::ostringstream oss1;
				//for (int i = 0;i < m_lstPos.size();++i)
				//{
				//	oss1 << i<<" "<<m_lstPos[i] << endl;
				//}
				//// 以追加模式写入文件
				//std::string fileName1 = "log/Pic" + to_string(targetRefPos) + ".txt";
				//std::ofstream file1(fileName1, std::ios::app);
				//if (file1.is_open()) {
				//	file1 << oss1.str() << std::endl;
				//	file1.close();
				//}

				//对焦完成
				/*showMsgInfo("begin: " + std::to_string(curRefPos) +
					"  move: " + std::to_string(targetRefPos- curRefPos) +
					" FocusIndex: " + std::to_string(focusIndex) +
					" FocusClk: " + std::to_string(focusClk));*/
				showMsgInfo("自动对焦-完成");
				return true;
			}
		}
		else  if (m_productVer == 100002)
		{
			m_focusSampEndPos = 3200;
			//2:开始对焦运动
			// minDistanceInRange由两个电机的最小能走距离限制
			double minDistanceInRange = min(double(m_comRefArm->m_maxPulseCnt - curRefPos) / 1600.0, double(m_focusPolarizerABeginPos - m_focusSampEndPos) / 1260.0);
			// 一直减样本臂，同时加参考臂
			m_octRetinalStart = 1;
			m_comPolarizerA->GotoAbsPosNF(curSampPos - int(minDistanceInRange * 1260), 0);
			m_comRefArm->GotoAbsPosNF(curRefPos + int(minDistanceInRange * 1600), 1);
			m_octRetinalStart = 0;	// 不再存图了

			//3:计算结果，并运动到对焦位置
			int focusIndex;
			long long focusClk;
			double index_radio;
			if (!m_focusPro->GetFocusIndex(focusIndex, index_radio)) {
				int targetRefPos = 0;
				int targetSamPos = 0;

				std::map<long long, int>   posMap = m_comRefArm->GetCurPosMap();
				if (focusIndex < m_lstPos.size())
				{
					focusClk = m_lstPos[focusIndex];
					if (m_comRefArm->getPos(focusClk, targetRefPos) && m_comPolarizerA->getPos(focusClk, targetSamPos))
					{
						m_comRefArm->GotoAbsPosNF(targetRefPos, 0);
						m_comPolarizerA->GotoAbsPosNF(targetSamPos, 1);
						m_comRefArm->WaitLastAbsPosArrived();
					}
				}
				//对焦完成
				showMsgInfo("自动对焦-完成");
				return true;
			}

		}
	}
	
	showMsgInfo("自动对焦-失败");
	return false;
}


bool OCTSystemCtrl::DoRefArmAdjust()
{
	showMsgInfo("相干对位-进行中");

	//1:清空识别结果
	m_lstPos.clear();
	m_focusPro->ClearRes();
	m_focusPro->SetSaveFlag((m_octSettinfo->m_log & (1 << 7)) != 0 ? true : false);
	int curRefPos = m_comRefArm->GetCurPos();

	//2：获取350ms内眼底的位置，用于后续计算平均位置
	m_octRetinalStart = 1;
	std::this_thread::sleep_for(std::chrono::milliseconds(350));
	m_octRetinalStart = 0;	// 不再存图了

	//3:识别眼底与理想位置的差距
	int focusPosError = 0;
	double radio = -10;
	if (!m_focusPro->GetPosError(radio, focusPosError))
	{
		//4：电机开始运动，将眼底对焦在理想位置
		m_comRefArm->GotoAbsPos(curRefPos + focusPosError, 1);

		//眼底对位完成
		//showMsgInfo("begin: " + std::to_string(curRefPos) + "  move: " + std::to_string(focusPosError));
		showMsgInfo("相干对位-完成");
		return true;
	}
	else
	{
		showMsgInfo("相干对位-失败");
		return false;
	}
}

bool OCTSystemCtrl::DoFollowAdjust()
{
	showMsgInfo("随访对焦-进行中");

	// 获取随访时用到的位置
	InstrumentDynamicInfo* pDynInfo = CurContext::GetInstance()->curInstrumentDynamicInfo();
	if (!pDynInfo) {
		showMsgInfo("随访对焦-获取动态信息失败");
		return false;
	}

	// 参考臂位置 和 液体透镜电压值
	int refPos = pDynInfo->reference_position.toInt();
	float lensValue = pDynInfo->sample_position.toFloat();

	// 电机运动到随访位置
	m_comRefArm->GotoAbsPosNF(refPos, 0);
	m_comRefArm->WaitLastAbsPosArrived();
	
	// 设置液体透镜电压
	bool result = SetLensValue(lensValue);
	if (!result) {
		showMsgInfo("随访对焦-设置液体透镜失败");
		return false;
	}
	
	m_octRetinalStart = 0;	// 不再存图了

	showMsgInfo("随访对焦-完成");
	return true;
}

bool OCTSystemCtrl::DoAutoRefArmAdjust()
{
	// 重置中断标志
	m_shouldStopFocus = false;
	
	showMsgInfo("-----全自动开始------");
	emit enableBtAllArmStatusSig(false);
	// 随访状态 - 最高优先级
	if (CfgPara::GetInstance()->isFollow())
	{
		if (DoFollowAdjust())
		{
			m_octRetinalStart = 2;
			showMsgInfo("全自动调整-成功");
			emit enableBtAllArmStatusSig(true);
			return true;
		}
		else
		{
			m_octRetinalStart = 3;
			showMsgInfo("全自动调整-失败");
			emit enableBtAllArmStatusSig(true);
			return false;
		}
	}

	// 检查中断
	if (m_shouldStopFocus) {
		m_octRetinalStart = 3;
		std::cout << "对焦已中断（参考臂调整前）" << std::endl;
		emit enableBtAllArmStatusSig(true);
		return false;
	}
	
	// 非随访状态，执行正常的自动调整流程
	if (!DoRefArmAdjust()) {
		// 直接识别一次，成功就跳过眼轴匹配，否则归位，准备匹配
		if (!DoMotorAdjust()) {
			m_octRetinalStart = 3;
			emit enableBtAllArmStatusSig(true);
			return false;
		}	
	}
	else
	{
		m_needRefFind = false;
	}
	
	// 检查中断
	if (m_shouldStopFocus) {
		m_octRetinalStart = 3;
		std::cout << "对焦已中断（眼轴匹配前）" << std::endl;
		emit enableBtAllArmStatusSig(true);
		return false;
	}
	
	if (m_needRefFind) {
		if (!DoRefArmFind()) {
			
		}
		
		// 检查中断
		if (m_shouldStopFocus) {
			m_octRetinalStart = 3;
			std::cout << "对焦已中断（眼轴匹配后）" << std::endl;
			emit enableBtAllArmStatusSig(true);
			return false;
		}
		
		// 眼轴匹配后识别两次，还是识别失败那就是眼轴匹配确认失败
		// 确认失败的话就再进行第二次眼轴匹配
		if (!DoRefArmAdjust()) {
			if (!DoRefArmAdjust()) {
				//showMsgInfo("全自动-确认眼轴匹配失败");

				if (!DoRefArmFind()) {
					showMsgInfo("全自动-二次眼轴匹配失败");
					m_octRetinalStart = 3;
					emit enableBtAllArmStatusSig(true);
					return false;
				}
			}
		}
	}
	
	// 检查中断
	if (m_shouldStopFocus) {
		m_octRetinalStart = 3;
		std::cout << "对焦已中断（自动对焦前）" << std::endl;
		emit enableBtAllArmStatusSig(true);
		return false;
	}
	
	if (!DoAutoFocusAdjust())
	{
		m_octRetinalStart = 3;
		emit enableBtAllArmStatusSig(true);
		return false;
	}

	// 检查中断
	if (m_shouldStopFocus) {
		m_octRetinalStart = 3;
		std::cout << "对焦已中断（最终调整前）" << std::endl;
		emit enableBtAllArmStatusSig(true);
		return false;
	}

	if (!DoRefArmAdjust())
	{
		if (!DoRefArmAdjust())
		{
			m_octRetinalStart = 3;
			emit enableBtAllArmStatusSig(true);
			return false;
		}
	}

	m_octRetinalStart = 2;
	showMsgInfo("全自动调整-成功");
	emit enableBtAllArmStatusSig(true);
	return true;

}

void OCTSystemCtrl::StopFocusProcess()
{
	std::lock_guard<std::mutex> lock(m_focusThreadMutex);
	
	// 设置中断标志
	m_shouldStopFocus = true;
	
	std::cout << "正在停止对焦..." << std::endl;
	
	// 等待对焦线程结束
	if (m_threadAdjust && m_threadAdjust->joinable())
	{
		m_threadAdjust->join();
		delete m_threadAdjust;
		m_threadAdjust = nullptr;
	}
	
	// 重置状态
	m_octRetinalStart = 3;  // 标记为失败
	
	std::cout << "对焦已中断" << std::endl;
}

void OCTSystemCtrl::ChangeAlignState(bool checked)
{
	if (checked)
	{
		m_isAlign = false;
	}
	else
	{
		m_isAlign = true;
	}
}

void OCTSystemCtrl::setEyeBlinkCheckSwitch(bool checked)
{
	do_eye_blink_check_switch = checked;
}

int OCTSystemCtrl::RobotProcess(int index, void* para) {
	if  (index == OCT_PRE_ACQ_CMD)
	{ 
		return 0;
		//return PreAcquireProcess((char *)para);
	}
	else if (index == OCT_START_ACQ_CMD)
	{
		StartAcquire((char*)para);
	}
	else if (index == OCT_STATE_ACQ_CMD)
	{
		if (m_acqState == ACQ_STATE_RUNNING)  //采集运行中异步流程还未启动
		{
			((short*)para)[1] = 0;
			((short*)para)[2] = 0;

		}
		else if (m_acqState == ACQ_STATE_ERROR)  //采图出错
		{
			((short*)para)[1] = -1;
			((short*)para)[2] = 1;
		}
		else
		{
			if (m_octSettinfo->bscan_step == 1)
			{
				if (m_acqState == ACQ_STATE_MOTION_DONE)   
				{
					((short*)para)[1] = 1;  //完成
					((short*)para)[2] = 0;
				}
				else//完成
				{
					((short*)para)[1] = 1;
					((short*)para)[2] = 1;
				}
			}
			else
			{
				if (m_acqState == ACQ_STATE_MOTION_DONE)   
				{
					((short*)para)[1] = 0;  
					((short*)para)[2] = 1;
				}
				else//完成
				{
					((short*)para)[1] = 1;
					((short*)para)[2] = 1;
				}
			}
		}
	}
	else if (index == OCT_FOCUS_START_CMD) {
		// 先保存当前值再赋对焦固定值
		m_backupNumAscan = m_octSettinfo->uiNumAscan;
		m_backupXRangeV = m_octSettinfo->fXRangeV;
		m_backupBscanRepeat = m_octSettinfo->uiNumBscanRepeat;

		m_octSettinfo->uiNumAscan = 400;
		m_octSettinfo->fXRangeV = 5;
		m_octSettinfo->uiNumBscanRepeat = 1;
		m_octSettinfo->m_cfgIsChange = 1;
		m_octRetinalStart = 0;
		m_shouldStopFocus = false;  // 重置中断标志
		//this->m_AcquireBtn->BeginInvoke(gcnew Action(this, &OCTCtrl::DoAutoRefArmAdjust_Action));
		m_threadAdjust = new std::thread(&OCTSystemCtrl::DoAutoRefArmAdjust, this);
	}
	//结束OCT眼底初定位流程
	else if (index == OCT_FOCUS_STATE_CMD) {

		if (m_octRetinalStart == 1 || m_octRetinalStart == 0)  //对焦完成 进行中
		{
			((short*)para)[1] = 1;
		}
		else
		{
			if (m_octRetinalStart == 2)  //对焦完成
			{
				((short*)para)[1] = 0;
			}
			else
			{
				((short*)para)[1] = 2;  //失败
			}

			m_octSettinfo->uiNumAscan = m_backupNumAscan;
			m_octSettinfo->fXRangeV = m_backupXRangeV;
			m_octSettinfo->uiNumBscanRepeat = m_backupBscanRepeat;
			m_octSettinfo->m_cfgIsChange = 1;
		}


	}
	// 中断对焦命令
	else if (index == OCT_FOCUS_STOP_CMD) {
		StopFocusProcess();
		return 0;
	}
	else if (index == OCT_START_ENFACE_ACQ_CMD) {
		StartEnfaceOCTAcquire((EnfaceAcqParams*)para);
	}
	else if (index == OCT_START_ENFACE_QUERY_CMD) {
		GetEnfaceOCTAcquireStatus((int*)para);
	}
	return 0;
}


