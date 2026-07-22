#include "Controller.h"
#include <ctime>
#include "../libs/NI_DAC/include/NIDAQmx.h"
#include <fstream>
#include "DataAcquisitionApi.h"
#include "TrajectoryApi.h"
#include "Trajectory.h"
#include "AwgTrigApi.h"
#include "DacCalibration.h"
#include "ProcessorApi.h"
#include "ProcessorWrapper.h"
#include "../Common/common.h"
//#include "DataBuffer.h"
#include "../Util/readini.h"
#include <fstream>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
#include "process.h"
#include "../Common/ZeroMq.h"
#include "../Common/Pubh/tinyxml.h"
#include "../Common/Pubh/CfgPara.h"
#include "Parameters.h"
#include "../ImageProcess/EnfaceMatch.h"
#include <locale>
#include <codecvt>

// 
class ExamRecordManager;

// 将 std::string 转换为 std::wstring
static std::wstring stringToWstring(const std::string& str) {
	std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
	return converter.from_bytes(str);
}

using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

//#define LOG4CPLUS_INFO(logger, logEvent)  
//
//#define LOG4CPLUS_TRACE(logger, logEvent)
//
//#define LOG4CPLUS_DEBUG(logger, logEvent)

#define DELETEOBJ(OBJ)\
    if (OBJ != NULL) {delete OBJ; OBJ = NULL;}

unsigned __stdcall ThreadPreviewGetData(LPVOID param);


// 将 LPCWSTR 转换为 std::string (UTF-8 编码)
static std::string LPCWSTRToString(const LPCWSTR wideString) {
	if (wideString == nullptr) {
		return "";
	}

	// 获取所需的多字节字符长度
	int multiByteLen = WideCharToMultiByte(CP_UTF8, 0, wideString, -1, nullptr, 0, nullptr, nullptr);
	if (multiByteLen == 0) {
		return ""; // 转换失败
	}

	// 分配多字节缓冲区
	std::string multiByteString(multiByteLen - 1, '\0');

	// 执行转换
	WideCharToMultiByte(CP_UTF8, 0, wideString, -1, &multiByteString[0], multiByteLen, nullptr, nullptr);

	return multiByteString;
}



enum acqOctRbtState {
	rbt_init = 0,
	rbt_moving,
	rbt_done,
};


Controller::Controller()
{

	try
	{
		m_cfgIni = CfgPara::GetInstance();
		LOG4CPLUS_INFO(_logger, " Controller::Controller");
		//LPWSTR 
		WCHAR buf[256];
		int i = 256;
		GetCurrentDirectory(i, buf);
		std::wstring str(buf);
		str += L"/../conf/config.ini";
		ReadIni ini(LPCWSTRToString(str.c_str()));
		m_DaqBoardType = ini.GetString("DAQ", "BoardType", "Usb");
		m_daqApi = new DataAcquisitionApi(m_DaqBoardType);
		LOG4CPLUS_INFO(_logger, L"Controller DAQ BoardType " << stringToWstring(m_DaqBoardType));



		m_pTtrajApi = new TrajectoryApi();
		m_pDacCali = new DacCalibration();

		std::string  dacBdType =  ini.GetString("DAC", "BoardType", "NI-PCI-6711");
		this->m_AwgTrig = new AwgTrigApi(dacBdType);

		acquirePrcsrApi = new ProcessorApi();
		arrayPreviewPrcsrApi[0] = new ProcessorApi();
		arrayPreviewPrcsrApi[1] = new ProcessorApi();
		previewPrcsrApi = arrayPreviewPrcsrApi[0];

		ProcessorApi::setBoardType(m_DaqBoardType);
		m_processPara = new Parameters();

		returnValue = 0;
		this->save_flag = false;
		this->m_logFlag = 0;
		m_pBuf = NULL;
		m_pBufFifo = NULL;

		m_hThreadPreviewGetData = NULL;

		PreviewProIndex = 0;
		hThreadPreviewProBcgr = NULL;
		//cslong 升级vs
		m_pBufAcquire = NULL;
		m_pBufAcquire_EnfaceSM =  NULL;
		m_pBuf = NULL;

		m_pAcqTraj = NULL;			//!< pointer of acquire trajectory
		m_pPrevTrajXZ = NULL;		//!< pointer of XZ preview trajectory
		m_pPrevTrajYZ = NULL;		//!< pointer of YZ preview trajectory
		m_pFundusTraj = NULL;		//!< pointer of fundus view trajectory
		m_pBackgroundTraj = NULL;	//!< pointer of background trajectory
		m_pCrossAcqTraj = NULL;
		m_pSingleAcqTraj = NULL;
		m_pGridAcqTraj = NULL;
		m_pPrevTraj = NULL;
		m_pCircleAcqTraj = NULL;
		m_pCirclePrevTraj = NULL;
		m_pSpiralAcqTraj = NULL;
		m_pSpiralPrevTraj = NULL;
		m_pScatterAcqTraj = NULL;
		hThreadOneByOneGetData = NULL;

#if ONLY_TWO_SYSTEM
			//启动zmq 代理
		static ZeroMq* m_mq = new ZeroMq(m_cfgIni->m_DataPub, m_cfgIni->m_DataSub);
		// if (m_mqSend == NULL)
		{
			m_mqSend = new ZeroMq("PUB", "tcp://127.0.0.1:" + to_string(m_cfgIni->m_DataPub));
		}
#endif
		m_aBufFifo = new DataBuffer * [DAQ_DATA_CHANNELS];
		for (int i = 0; i < DAQ_DATA_CHANNELS; ++i)
		{
			m_aBufFifo[i] = NULL;
		}

	}
	catch (exception ex)
	{
		int dddd;
	}
}

Controller::~Controller()
{
	if (hThreadOneByOneGetData != NULL)
	{
		WaitForSingleObject(hThreadOneByOneGetData, INFINITE);
	}
	waitPreviewProcessFinish();

	if (arrayPreviewPrcsrApi[0])
	{
		delete arrayPreviewPrcsrApi[0];
		arrayPreviewPrcsrApi[0] = NULL;
	}
	if (arrayPreviewPrcsrApi[1])
	{
		delete arrayPreviewPrcsrApi[1];
		arrayPreviewPrcsrApi[1] = NULL;
	}
	if(m_pTtrajApi != NULL) { delete m_pTtrajApi; m_pTtrajApi = NULL; }
	if(m_pDacCali != NULL) { delete m_pDacCali; m_pDacCali = NULL; }
	if(m_AwgTrig != NULL) { delete m_AwgTrig; m_AwgTrig = NULL; }

	if(m_pAcqTraj != NULL) { delete m_pAcqTraj; m_pAcqTraj = NULL; }
	if(m_pPrevTrajXZ != NULL) { delete m_pPrevTrajXZ; m_pPrevTrajXZ = NULL; }
	if(m_pPrevTrajYZ != NULL) { delete m_pPrevTrajYZ; m_pPrevTrajYZ = NULL; }
	if(m_pFundusTraj != NULL) { delete m_pFundusTraj; m_pFundusTraj = NULL; }
	if (m_pGridAcqTraj != NULL) { delete m_pGridAcqTraj; m_pGridAcqTraj = NULL; }
	
	if(m_pCrossAcqTraj != NULL) { delete m_pCrossAcqTraj; m_pCrossAcqTraj = NULL; }
	if (m_pSingleAcqTraj != NULL) { delete m_pSingleAcqTraj; m_pSingleAcqTraj = NULL; }
	if(m_pBackgroundTraj != NULL) { delete m_pBackgroundTraj; m_pBackgroundTraj = NULL; }

	if (m_pPrevTraj != NULL) { delete m_pPrevTraj; m_pPrevTraj = NULL; }
	if (m_pCircleAcqTraj != NULL) { delete m_pCircleAcqTraj; m_pCircleAcqTraj = NULL; }
	if (m_pCirclePrevTraj != NULL) { delete m_pCirclePrevTraj; m_pCirclePrevTraj = NULL; }
	if (m_pSpiralAcqTraj != NULL) { delete m_pSpiralAcqTraj; m_pSpiralAcqTraj = NULL; }
	if (m_pSpiralPrevTraj != NULL) { delete m_pSpiralPrevTraj; m_pSpiralPrevTraj = NULL; }

	if(acquirePrcsrApi != NULL) { delete acquirePrcsrApi; acquirePrcsrApi = NULL; }

	
	if (m_daqApi != NULL) { delete m_daqApi; m_daqApi = NULL; }

	if (m_pBuf != NULL) { delete m_pBuf; m_pBuf = NULL; }

	if (m_pBufFifo != NULL) { delete m_pBufFifo; m_pBufFifo = NULL; }
	if (m_processPara != NULL) { delete m_processPara; m_processPara = NULL; }
}

void Controller::setScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV, uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime, int PackageSize)
{
	// init setting
	// pay attention here, the unit of range value should be voltage rather than mm
	m_pTtrajApi->setScanPattern(fXRangeV, fYRangeV, fXOffsetV, fYOffsetV, uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat,fExposureTime);

	m_fExposureTime = fExposureTime;

	m_uiNumAscan = uiNumAscan;
	m_uiNumBscan = uiNumBscan;
	m_uiPackageSize = PackageSize;
	if (abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
	{
		m_pTtrajApi->setBackFlyStep(m_cfgIni->fBackFlyStep);
		m_pAcqTraj = NULL;
		m_pCrossAcqTraj = NULL;
		m_pSingleAcqTraj = NULL;
		this->m_pPrevTraj = NULL;
		this->m_pGridAcqTraj = NULL;
		this->m_pCircleAcqTraj = NULL;
		this->m_pCirclePrevTraj = NULL;
		this->m_pSpiralAcqTraj = NULL;
		this->m_pSpiralPrevTraj = NULL;

	}
}

void Controller::setCircleScanPattern(uInt_32 uiAc, uInt_32 uiBc, float fRi, float fRo, float fXc, float fYc, float fPc, uInt_32 uiNs, float fR)
{
	m_pTtrajApi->setCircleScanPattern(uiAc, uiBc, fRi, fRo, fXc, fYc, fPc, uiNs,fR);
	m_uiAc = uiAc;// Ascan
	m_uiBc = uiBc;//Bscan 
	m_fRi = fRi;//Inner Circle Radius
	m_fRo = fRo;//Outer Circle Radius
	m_fXc = fXc;//X of center
	m_fYc = fYc;//Y of center
	m_fPc = fPc; //0~2*pi
	m_uiNs = uiNs;
}
// click apply, reset scan pattern params, should update trajectory
void Controller::resetScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV, uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime)
{
	setScanPattern(fXRangeV, fYRangeV, fXOffsetV, fYOffsetV, uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime, m_uiPackageSize);
	initTrajectory();
}

void Controller::setScanPatternAngle(float angle)
{
	m_pTtrajApi->setAngle(angle);
}

void Controller::setScanPatternOffsetV(float fXOffsetV, float fYOffsetV)
{
	m_pTtrajApi->setOffsetV(fXOffsetV, fYOffsetV);
}
void Controller::setDir(int XDir, int YDir)
{
	m_pTtrajApi->SetDir(XDir, YDir);
}

// 选择正向或反向扫描方向
void Controller::setScanDir(bool forward)
{
	if (forward)
	{
		//setDir(m_cfgIni->iXDir, m_cfgIni->iYDir);
		m_cfgIni->iXDir = m_cfgIni->iXDirCfg;
		m_cfgIni->iYDir = m_cfgIni->iYDirCfg;
		
	}
	else
	{
		//setDir(-m_cfgIni->iXDir, -m_cfgIni->iYDir);
		m_cfgIni->iXDir = -1 * m_cfgIni->iXDirCfg;;
		m_cfgIni->iYDir = -1 * m_cfgIni->iYDirCfg;
	}
}

void Controller::setControllerCalibration(uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, const std::string &fbackground, const std::string &fpreviewxz, const std::string &fpreviewyz, const std::string &fAcquireDataSet, const std::string &fFundusDataSet)
{
	m_uiNumPixel = uiNumPixel;
	m_uiNumAscan = uiNumAscan;
	m_uiNumBscan = uiNumBscan;

	m_uiNumBscanRepeat = uiNumBscanRepeat;

	m_uiNumBscanAvgRepeat = uiNumBscanAvgRepeat;

	m_iPreviewAScan = iPreviewAScan;
	m_iBackgroundAScan = iBackgroundAScan;
	m_iFundusViewAScan = iFundusViewAScan;

	m_fbackground = fbackground;
	m_fpreviewxz = fpreviewxz;
	m_fpreviewyz = fpreviewyz;
	//note by tao @ 08/21/2017, in the future, it`s better to change the parameter to fpreview
	m_fpreview = fpreviewxz;
	
	m_fAcquireDataSet = fAcquireDataSet;
	m_fFundusDataSet = fFundusDataSet;

    m_cfgIni->fpreviewxz = fpreviewxz;
    m_cfgIni->fpreviewyz = fpreviewyz;

}

void Controller::setOctaAutoRange(std::string flagPath) {
	acquirePrcsrApi->setOctaAutoRangeFlag(flagPath, &acquirePrcsrApi->m_octa_do_auto_range);
	LOG4CPLUS_INFO(_logger, "octa mode is:" << acquirePrcsrApi->m_octa_do_auto_range);
}
// reset the path where to save the acquire data, which user defined in the main page in UI
void Controller::resetAcquireDataSet(std::string fAcquireDataSet)
{
	m_fAcquireDataSet = fAcquireDataSet;
}

void Controller::setTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM, uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV)
{
	// init setting
	m_pTtrajApi->setTrajectoryCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM, uiUpdateRate, fWaveEffi, sPhyChannel, fExposureTime, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fFundusXOffsetV, fFundusYOffsetV);
	m_fExposureTime = fExposureTime;

}



// click apply, reset trajectory calibration params, should update trajectory
void Controller::resetTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM, uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV)
{
	m_fExposureTime = fExposureTime;
	
    m_uiLength = 0;//SDcot  没有使用

	setTrajectoryCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM, uiUpdateRate, fWaveEffi, sPhyChannel, fExposureTime, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fFundusXOffsetV, fFundusYOffsetV);
	initTrajectory();
}

bool Controller::initTrajectory(int flag)
{
	//cslong  使用时在构造
	return true;
	clock_t start = clock(), end;

	m_pAcqTraj = m_pTtrajApi->getAcquireTraj();
	m_pPrevTrajXZ = m_pTtrajApi->getPreviewTraj(0);
	m_pPrevTrajYZ = m_pTtrajApi->getPreviewTraj(1);
	m_pFundusTraj = m_pTtrajApi->getFundusViewTraj();
	m_pBackgroundTraj = m_pTtrajApi->getBackgroundTraj();
	this->m_pCrossAcqTraj = m_pTtrajApi->getCrossAcquireTraj();
	this->m_pSingleAcqTraj = m_pTtrajApi->getSingleAcquireTraj();
	this->m_pPrevTraj = m_pTtrajApi->getBothPreviewTraj();
	this->m_pGridAcqTraj = m_pTtrajApi->getGridAcquireTraj();

	this->m_pCircleAcqTraj = m_pTtrajApi->getCircleTraj(3);
	this->m_pCirclePrevTraj = m_pTtrajApi->getCircleTraj(2);

	this->m_pSpiralAcqTraj = m_pTtrajApi->getCircleTraj(1);
	this->m_pSpiralPrevTraj = m_pTtrajApi->getCircleTraj(0);

	end = clock();
	int tmpTime = end - start;
	return true;
}


void Controller::setDacCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM,
	std::string sXChanName, std::string sYChanName, std::string sSwitchChanName, bool bExterClked, std::string sExterClkChanName, uInt_32 ulTrajGenRate,
	double fExposureTime, uInt_32 uiPackageSize, double uiRotationSpeed,
	double uiLineSpeed)
{
	m_pDacCali->setDacCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM, sXChanName, sYChanName, sSwitchChanName, bExterClked, sExterClkChanName, ulTrajGenRate);

	m_uiLength = 0;//SDcot  没有使用
	//m_pDacCali->setDacCalibrationEoct(m_uiNumAscan, m_uiNumBscan, m_uiLength, m_fExposureTime,m_uiPackageSize, uiRotationSpeed, uiLineSpeed);
}

void Controller::initNIDacCard(int flag)
{
	m_AwgTrig->setAwgCard(*this->m_pDacCali, flag);
}

// add by tao   @ 06/24/2017: to set the prcssor which processes the data in the memory
void Controller::setPrcssrCalibration(int batchFrames, int batchAscans, int prevFreq, bool reslice, int numAscansPerBscan, int numBScans, int avgBscan, int numUsedPixels, int cameraStartPixel, int cameraEndPixel, int numCameraPixels, int numBgFrame,
	int startPixel, int endPixel, int grayLevel, bool interpLinear, bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3,
	std::string &fnamePhase, std::string &fnameData, std::string &type, int contrastA, int contrastB, std::string &scan_mode,
	float crop_percent, int median_filter_size, float bg_noise, float bg_mask_correct,int h_cutting_num, int t_cutting_num)
{
    this->scan_mode = scan_mode;
    this->dispModeGS = dispModeGS;
    this->interpLinear = interpLinear;
    this->dispFrame = dispFrame;
    this->dispTests = dispTests;
    m_cfgIni->interpLinear = interpLinear;
	if (type == "preview")
	{
		if (scan_mode == "circle" || scan_mode == "spiral")
		{
			numAscansPerBscan = m_uiAc;
			numBScans = 1;
		}
		if ((batchAscansPre != batchAscans) || (umAscansPerBscanPre != numAscansPerBscan)
			|| (numBScansPre != numBScans) || (avgBscanPre != avgBscan))
		{
			//10 开始 preview
			initiate(10);
			batchAscansPre = batchAscans;
			umAscansPerBscanPre = numAscansPerBscan;
			numBScansPre = numBScans;
			avgBscanPre = avgBscan;
		}
		else
		{
			waitPreviewProcessFinish();
			PreviewProIndex = 0;

		}
		m_processPara->init(
			batchFrames, batchAscans, prevFreq, reslice,
			numAscansPerBscan, numBScans, avgBscan,
			numCameraPixels, numUsedPixels, cameraStartPixel, cameraEndPixel,  numBgFrame,
			startPixel, endPixel,
			0.5/*alpha*/, grayLevel,
			contrastA, contrastB,
			interpLinear, dispModeGS,
			dispFrame, dispTests,
			dispA2, dispA3,
			fnamePhase, fnameData,
			crop_percent, median_filter_size,
			bg_noise, bg_mask_correct, /*framesIndex, framesStep,*/-1, 1, h_cutting_num, t_cutting_num, /*m_uiNumBscanRepeat*/ 1,
			m_cfgIni->flat
		);

		arrayPreviewPrcsrApi[0]->setParameters(m_processPara);
		arrayPreviewPrcsrApi[1]->setParameters(m_processPara);
	}
	else if (type == "acquire")
	{
		//revised by Tao for different mode: 3D, cross, single
		if (scan_mode == "single")
		{
			numBScans = 1;
			batchFrames = 1;
		}
		else if (scan_mode == "cross")
		{
			numBScans = 2;
			batchFrames = 1;
		}
		else if (scan_mode == "circle" || scan_mode == "spiral" || scan_mode == "scatter")
		{
			numAscansPerBscan = m_uiAc;
			numBScans = m_uiBc;
		}
		else if (scan_mode == "3D")
		{
			//numBScans *= m_uiNumBscanRepeat;
		}
		numBScans *= m_uiNumBscanRepeat;


		m_processPara->init(
			batchFrames, batchAscans, prevFreq, reslice,
			numAscansPerBscan, numBScans, avgBscan,
			numCameraPixels, numUsedPixels, cameraStartPixel, cameraEndPixel, numBgFrame,
			startPixel, endPixel,
			0.5/*alpha*/, grayLevel,
			contrastA, contrastB,
			interpLinear, dispModeGS,
			dispFrame, dispTests,
			dispA2, dispA3,
			fnamePhase, fnameData,
			crop_percent, median_filter_size,
			bg_noise, bg_mask_correct, /*framesIndex, framesStep,*/-1, 1, h_cutting_num, t_cutting_num, m_uiNumBscanRepeat,
			m_cfgIni->flat
		);

		acquirePrcsrApi->setParameters(m_processPara);
	}
	else
	{
		//CTR_LOGGER_ERROR << __FUNCTION__ << "\t\t setPrcssrCalibration type error ";
	}
}



void Controller::resetDispersion(bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3)
{
	arrayPreviewPrcsrApi[0]->resetDispersion(dispModeGS, dispFrame, dispTests, dispA2, dispA3);
	arrayPreviewPrcsrApi[1]->resetDispersion(dispModeGS, dispFrame, dispTests, dispA2, dispA3);


	acquirePrcsrApi->resetDispersion(dispModeGS, dispFrame, dispTests, dispA2, dispA3);
}

void Controller::runRetValCheck(bool re, string job)
{
	if (re == false)
	{
		//CTR_LOGGER_ERROR << __FUNCTION__ << "\t\t" << job << " error.";
	}
}


//static unsigned __stdcall Manage::ProcessFunc(void* pThis)
//获取fifo中没有处理过的数据，如果fifo没有数据，返回false
unsigned __stdcall  getAcquireDataOneByOneThread(LPVOID param)
{
	clock_t start = clock(), end;
	Controller *obj = (Controller *)param;
	if (obj == NULL)
	{
		return -1;
	}
	obj->getAcquireDataOneByOne(octui::ACQUIRE, obj->m_strScanMode);

	//
	return 0;
}


//扫描方式 扫描时抛出数据
////创建独立线程进行数据采集，再数据采集的同时可以进行数据处理

bool Controller::getAcquireDataSet(std::string &scan_mode)
{

	LOG4CPLUS_TRACE(_logger, "Begin start  getAcquireDataSet by thread ");
	//先清空变量
	m_strScanMode = scan_mode;
	m_enMode = octui::ACQUIRE;

	m_BegClockWhenAcqMove = 0;
	m_EndClockWhenAcqMove = 0;

	int aScan, bScan, bScanRepeat;
	std::string fileName;
	Trajectory* traj;
	LOG4CPLUS_TRACE_METHOD(_logger, LOG4CPLUS_TEXT("initGetSettingByModeAcquire"));
	{
		initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);
	}
	LOG4CPLUS_TRACE(_logger, LOG4CPLUS_TEXT("initByModeAcquire"));
	{
		initByModeAcquire(aScan, bScan, bScanRepeat);
	}
	LOG4CPLUS_TRACE(_logger, " start  CreateThread getAcquireDataOneByOneThread ");
	//hThreadOneByOneGetData = CreateThread(NULL, 0, getAcquireDataOneByOneThread, this, 0, NULL);
	hThreadOneByOneGetData =(HANDLE) _beginthreadex(NULL, 0, getAcquireDataOneByOneThread, this, 0, NULL);
	//在中m_pBufAcquire数据
	//m_pBufAcquire->getFrameData()
	return true;
}

bool Controller::getAcquireDataSetPre(std::string& scan_mode)
{
	LOG4CPLUS_TRACE(_logger, "Begin start  getAcquireDataSet by thread ");
	//先清空变量
	m_strScanMode = scan_mode;
	m_enMode = octui::ACQUIRE;

	m_BegClockWhenAcqMove = 0;
	m_EndClockWhenAcqMove = 0;

	waitPreviewProcessFinish();

	clock_t start0 = clock();
	clock_t start, end;
	int aScan, bScan, bScanRepeat;
	std::string fileName;
	Trajectory* traj;
	initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);
	if (scan_mode == ACQ_ENFACE_SM) {
		initByModeAcquireEnfaceSM(aScan, bScan, bScanRepeat);
	}
	else {
		initByModeAcquire(aScan, bScan, bScanRepeat);
	}
	
	ofstream logger("../log/timing.log", ofstream::app);
	if ((m_logFlag & 0x2) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for initGetSettingByMode: " << end - start0 << "ms" << std::endl;
		start = end;
	}

	start = clock();
	m_AwgTrig->setTrajectory(traj, m_enMode);

	if ((m_logFlag & 0x2) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for setTrajectory: " << end - start << "ms" << std::endl;
		start = end;
	}

	m_daqApi->setAcquireMode(m_enMode);
	m_daqApi->setDaqCalibration(m_uiNumPixel, aScan, bScan, bScanRepeat, m_uiNumBscanAvgRepeat, m_fExposureTime, m_uiPackageSize);

	m_BegClockWhenAcqMove = clock();
	m_daqApi->startDataAcquire();
	if ((m_logFlag & 0x2) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for start acquire: " << end - start << "ms" << std::endl;
		start = end;
	}
	m_AwgTrig->triggerTrajectory(false);


	return true;
}
bool Controller::getAcquireDataSetStart(std::string& scan_mode, int OneAcqTotalStep, int OneAcqIndex,std::string rawDataFile)
{
	try
	{
		m_OneAcqTotalStep = OneAcqTotalStep;
		m_OneAcqIndex = OneAcqIndex;

		if (rawDataFile != "")
		{
			m_pBufAcquire->InitLen();
			ifstream is;
			is.open(rawDataFile, ios::in | ios::binary);

			long long Len = m_pBufAcquire->PicHight() * m_pBufAcquire->PicWidth();//   m_uiNumPixel* m_uiNumAscan* m_uiNumBscan* m_uiNumBscanAvgRepeat* m_uiNumBscanRepeat;
			is.read(reinterpret_cast<char*>(m_pBufAcquire->GetOriginalDataPoint()), Len * 2);
			m_pBufAcquire->SetIndexFrame(m_pBufAcquire->PicWidth());
			m_pBufAcquire->Success(true);
		}
		else
		{
			clock_t start0 = clock();
			clock_t start, end;

			ofstream logger("../log/timing.log", ofstream::app);
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for trigger trajectory: " << end - start << "ms" << std::endl;
				start = end;
			}
			
			m_cfgIni->m_triggerIndex = m_AwgTrig->getTriggerIndexList();
			m_cfgIni->m_acqStartTime = clock();

			LOG4CPLUS_INFO(_logger, "triggerStart time:" << clock());
			m_AwgTrig->triggerStart(false);
			if (scan_mode == ACQ_ENFACE_SM) {
				m_daqApi->copyData(*m_pBufAcquire_EnfaceSM);
			}
			else {
				m_daqApi->copyData(*m_pBufAcquire);
			}
			
				
			//SDMOCT 增加数据处理
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for copy data: " << end - start << "ms" << std::endl;
				start = end;
			}
			m_EndClockWhenAcqMove = clock();

			m_daqApi->stopDataAcquire();

			m_AwgTrig->triggerStop(m_enMode);
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for stop acqiuring: " << end - start << "ms" << std::endl;
				start = end;
			}

			start = clock();
			long tp = clock();
			if (m_cfgIni->getMemRawAddr() != NULL)
			{
				memcpy(m_cfgIni->getMemRawAddr() + m_pBufAcquire->getSize() * 2 * (m_OneAcqIndex - 1)
					, m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize() * 2);

				if (m_enMode == octui::ACQUIRE && ((m_logFlag & (1 << 8)) != 0 || (m_logFlag & (1 << 1)) != 0))
				{
					Util::saveFrameData2BinFile(m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize(),
						m_fAcquireDataSet + ".bin");
					string fbackground = m_fAcquireDataSet.substr(0, m_fAcquireDataSet.size() - 3) + "000.bin";
					if (!std::ifstream(fbackground))
					{
						Util::saveFrameData2BinFile(this->m_vBg, fbackground);
					}
				}
			}
			else
			{
				//逻辑必须保存
				if (m_OneAcqTotalStep != m_OneAcqIndex)
				{
					Util::saveFrameData2BinFile(m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize(),
						m_fAcquireDataSet + ".bin");
					string fbackground = m_fAcquireDataSet.substr(0, m_fAcquireDataSet.size() - 3) + "000.bin";
					if (!std::ifstream(fbackground))
					{
						Util::saveFrameData2BinFile(this->m_vBg, fbackground);
					}
				}
				else
				{
					if (m_enMode == octui::ACQUIRE && ((m_logFlag & (1 << 8)) != 0 || (m_logFlag & (1 << 1)) != 0))
					{
						Util::saveFrameData2BinFile(m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize(),
							m_fAcquireDataSet + ".bin");
						string fbackground = m_fAcquireDataSet.substr(0, m_fAcquireDataSet.size() - 3) + "000.bin";
						if (!std::ifstream(fbackground))
						{
							Util::saveFrameData2BinFile(this->m_vBg, fbackground);
						}
					}
				}
			}


			LOG4CPLUS_TRACE(_logger, "MemRaw copy cost time:" << (clock() - tp));
		}
		LOG4CPLUS_TRACE(_logger, "getAcquireDataOneByOne  END" << (int)m_enMode << "  " << scan_mode.c_str());
	}
	catch (std::exception& ex)
	{
		LOG4CPLUS_ERROR(_logger, "getAcquireData  " << ex.what());
		m_daqApi->stopDataAcquire();
		m_AwgTrig->close();

		return false;
	}
	return true;
}


bool Controller::getAcquireDataSetStartEnfaceSM(std::string& scan_mode, int OneAcqTotalStep, int OneAcqIndex, std::string rawDataFile)
{
	try
	{
		m_OneAcqTotalStep = OneAcqTotalStep;
		m_OneAcqIndex = OneAcqIndex;

		if (rawDataFile != "")
		{
			m_pBufAcquire_EnfaceSM->InitLen();
			ifstream is;
			is.open(rawDataFile, ios::in | ios::binary);

			long long Len = m_pBufAcquire_EnfaceSM->PicHight() * m_pBufAcquire_EnfaceSM->PicWidth();//   m_uiNumPixel* m_uiNumAscan* m_uiNumBscan* m_uiNumBscanAvgRepeat* m_uiNumBscanRepeat;
			is.read(reinterpret_cast<char*>(m_pBufAcquire_EnfaceSM->GetOriginalDataPoint()), Len * 2);
			m_pBufAcquire_EnfaceSM->SetIndexFrame(m_pBufAcquire_EnfaceSM->PicWidth());
			m_pBufAcquire_EnfaceSM->Success(true);
		}
		else
		{
			clock_t start0 = clock();
			clock_t start, end;

			ofstream logger("../log/timing.log", ofstream::app);
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for trigger trajectory: " << end - start << "ms" << std::endl;
				start = end;
			}

			m_cfgIni->m_triggerIndex = m_AwgTrig->getTriggerIndexList();
			m_cfgIni->m_acqStartTime = clock();

			LOG4CPLUS_INFO(_logger, "triggerStart time:" << clock());
			m_AwgTrig->triggerStart(false);
			m_daqApi->copyData(*m_pBufAcquire_EnfaceSM);

			//SDMOCT 增加数据处理
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for copy data: " << end - start << "ms" << std::endl;
				start = end;
			}
			m_EndClockWhenAcqMove = clock();

			m_daqApi->stopDataAcquire();

			m_AwgTrig->triggerStop(m_enMode);
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for stop acqiuring: " << end - start << "ms" << std::endl;
				start = end;
			}

			start = clock();
			long tp = clock();
			if (m_cfgIni->getMemRawAddr() != NULL)
			{
				memcpy(m_cfgIni->getMemRawAddr() + m_pBufAcquire_EnfaceSM->getSize() * 2 * (m_OneAcqIndex - 1)
					, m_pBufAcquire_EnfaceSM->GetOriginalDataPoint(), m_pBufAcquire_EnfaceSM->getSize() * 2);

				if (m_enMode == octui::ACQUIRE && ((m_logFlag & (1 << 8)) != 0 || (m_logFlag & (1 << 1)) != 0))
				{
					Util::saveFrameData2BinFile(m_pBufAcquire_EnfaceSM->GetOriginalDataPoint(), m_pBufAcquire_EnfaceSM->getSize(),
						m_fAcquireDataSet + ".bin");
					string fbackground = m_fAcquireDataSet.substr(0, m_fAcquireDataSet.size() - 3) + "000.bin";
					if (!std::ifstream(fbackground))
					{
						Util::saveFrameData2BinFile(this->m_vBg, fbackground);
					}
				}
			}
			else
			{
				//逻辑必须保存
				if (m_OneAcqTotalStep != m_OneAcqIndex)
				{
					Util::saveFrameData2BinFile(m_pBufAcquire_EnfaceSM->GetOriginalDataPoint(), m_pBufAcquire_EnfaceSM->getSize(),
						m_fAcquireDataSet + ".bin");
					string fbackground = m_fAcquireDataSet.substr(0, m_fAcquireDataSet.size() - 3) + "000.bin";
					if (!std::ifstream(fbackground))
					{
						Util::saveFrameData2BinFile(this->m_vBg, fbackground);
					}
				}
				else
				{//m_pBufAcquire
					if (m_enMode == octui::ACQUIRE && ((m_logFlag & (1 << 8)) != 0 || (m_logFlag & (1 << 1)) != 0))
					{
						Util::saveFrameData2BinFile(m_pBufAcquire_EnfaceSM->GetOriginalDataPoint(), m_pBufAcquire_EnfaceSM->getSize(),
							m_fAcquireDataSet + ".bin");
						string fbackground = m_fAcquireDataSet.substr(0, m_fAcquireDataSet.size() - 3) + "000.bin";
						if (!std::ifstream(fbackground))
						{
							Util::saveFrameData2BinFile(this->m_vBg, fbackground);
						}
					}
				}
			}


			LOG4CPLUS_TRACE(_logger, "MemRaw copy cost time:" << (clock() - tp));
		}
		LOG4CPLUS_TRACE(_logger, "getAcquireDataOneByOne  END" << (int)m_enMode << "  " << scan_mode.c_str());
	}
	catch (std::exception& ex)
	{
		LOG4CPLUS_ERROR(_logger, "getAcquireData  " << ex.what());
		m_daqApi->stopDataAcquire();
		m_AwgTrig->close();

		return false;
	}
	return true;
}

//异步获取数据
bool  Controller::getDataAsynchronousPre(const std::string& scan_mode)
{
	//先清空变量
	m_strScanMode = scan_mode;
	m_enMode = octui::ACQUIRE;

	m_BegClockWhenAcqMove = 0;
	m_EndClockWhenAcqMove = 0;

	waitPreviewProcessFinish();

	clock_t start0 = clock();
	clock_t start, end;
	int aScan, bScan, bScanRepeat;
	std::string fileName;
	Trajectory* traj;
	initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);
	if (scan_mode == ACQ_ENFACE_SM) {
		initByModeAcquireEnfaceSM(aScan, bScan, bScanRepeat);
	}
	else {
		initByModeAcquire(aScan, bScan, bScanRepeat);
	}

	ofstream logger("../log/timing.log", ofstream::app);
	if ((m_logFlag & 0x2) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for initGetSettingByMode: " << end - start0 << "ms" << std::endl;
		start = end;
	}

	start = clock();
	m_AwgTrig->setTrajectory(traj, m_enMode);

	if ((m_logFlag & 0x2) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for setTrajectory: " << end - start << "ms" << std::endl;
		start = end;
	}

	m_daqApi->setAcquireMode(m_enMode);
	bScan = bScan *1;//足够的bacan数量
	m_daqApi->setDaqCalibration(m_uiNumPixel, aScan, bScan, bScanRepeat, m_uiNumBscanAvgRepeat, m_fExposureTime, m_uiPackageSize);
	m_daqApi->startDataAcquire();
	m_BegClockWhenAcqMove = clock();
	if ((m_logFlag & 0x2) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for start acquire: " << end - start << "ms" << std::endl;
		start = end;
	}
	{
		std::lock_guard<std::shared_mutex> lock(m_sweepInfoMutex);
		m_cfgIni->m_SweepBScanInfo.clear();
		m_cfgIni->m_SweepBScanInfo.push_back(0);//默认增加一个头
	}
    //std::thread *daqSendTh = new std::thread(&Controller::sendDACData, this);

	//getDAQData();
	m_DaqRecState = true;

	//OCTState = 0;
	return true;
}

bool  Controller::getDAQData()
{
	bool bSuccess = false;
	m_pBufAcquire->InitLen();
	const int MaxBNum = m_uiNumBscan * m_uiNumBscanRepeat;

	int recBNum = 0;//接收的所有BScan数量
	int recBNumLogic = 0;//接收的BScan数量，逻辑数量,recBNum/m_uiNumBscanRepeat
	__int64 recActualFrame = 0;//单次从daq获取是实际帧数
	int acqSuccessPicFrame = 0;// 获取成功的BSCAN数,去除眨眼重复后的
	__int64 recmaxFrame = 0;
	__int64  totalFrame;// = m_cfgIni->m_SweepBScanInfo.size() - 1;//可以收到的总计帧数
	int  totalValieBscan; //m_cfgIni->m_SweepBScanInfo[0]
	int  lastValieBscan = 0;
	int tempRep = 0;
	clock_t preClock = clock();
	int temp = 0;
	int OneAcqBStartNum = 0;
	std::vector<int> infoCopy;
	int oneGroupReceiveFrame = 0;


	for (;;)
	{
		{
			std::shared_lock<std::shared_mutex> lock(m_sweepInfoMutex);
			infoCopy = m_cfgIni->m_SweepBScanInfo;
		}
		//if (CfgPara::GetInstance()->m_isCollectCancel) {
		//	m_pBufAcquire->Success(false);
		//	m_daqApi->stopDataAcquire();
		//	m_AwgTrig->triggerStop(m_enMode);
		//	m_DaqRecState = false;
		//	LOG4CPLUS_WARN(_logger, "getDAQData task end by user cancel.");
		//	return false;
		//}
		totalFrame = (infoCopy.size() - 1) * m_uiNumBscanRepeat;
		totalValieBscan = infoCopy[0];
		if (totalFrame == recBNum)
		{
			if (m_uiNumBscan == totalValieBscan) {
				LOG4CPLUS_INFO(_logger, "data send and receive done " << recActualFrame << ":" << totalFrame << ":" << recBNum);
				break; //收完了
			}
			//15 秒没有数据退出采集
			if (clock() - preClock > 1000 * 15)
			{
				LOG4CPLUS_ERROR(_logger, "15 秒没有数据退出采集");
				break;
			}
			if (CfgPara::GetInstance()->m_isCollectCancel) {
				m_pBufAcquire->Success(false);
				m_daqApi->stopDataAcquire();
				m_AwgTrig->triggerStop(m_enMode);
				m_DaqRecState = false;
				LOG4CPLUS_WARN(_logger, "getDAQData task end by user cancel after totalFrame == recBNum");
				return false;
			}
			Sleep(1);
			continue;
		}
		if (totalValieBscan == m_uiNumBscan  //已经发送完成
			&& totalFrame > recBNum
			&& (clock() - preClock > 1000 * 5))           //模拟卡已经发送完数据，但是5秒没有收数据
		{
			LOG4CPLUS_ERROR(_logger, "模拟卡已经发送完数据，但是5秒没有收数据");
			break;
		}
		//int curEndBscan = min(lastValieBscan + m_BScanNimOfGroup, totalValieBscan);
		recActualFrame = 0;
		recBNumLogic = recBNum / m_uiNumBscanRepeat;
		temp = recBNum % m_uiNumBscanRepeat;
		acqSuccessPicFrame = recBNumLogic == 0 ? 0 : infoCopy[recBNumLogic];
		OneAcqBStartNum = acqSuccessPicFrame * m_uiNumBscanRepeat + temp;
		unsigned short* pBuf = m_pBufAcquire->getFrameData();

		int oneFrameBegin = recBNum % (m_BScanNimOfGroup * m_uiNumBscanRepeat);

		int curGroupFrame = m_BScanNimOfGroup * m_uiNumBscanRepeat - oneFrameBegin;

		m_daqApi->getData(pBuf + (OneAcqBStartNum)*m_uiNumAscan * m_uiNumPixel, curGroupFrame, recActualFrame);
		if (recActualFrame == 0)
		{
			if (CfgPara::GetInstance()->m_isCollectCancel) {
				m_pBufAcquire->Success(false);
				m_daqApi->stopDataAcquire();
				m_AwgTrig->triggerStop(m_enMode);
				m_DaqRecState = false;
				LOG4CPLUS_WARN(_logger, "getDAQData task end by user cancel after recActualFrame=0.");
				return false;
			}
			int t = 0;
			t = infoCopy[0];

			//20 秒没有数据退出采集
			if (clock() - preClock > 1000 * 20)
			{
                LOG4CPLUS_ERROR(_logger, "20 秒没有数据退出采集2");
				break;
			}
			Sleep(1);
			continue;
		}
		else {
			preClock = clock();
			recBNum += recActualFrame;
			recBNumLogic = recBNum / m_uiNumBscanRepeat;
			acqSuccessPicFrame = recBNumLogic == 0 ? 0 : infoCopy[recBNumLogic];
			if (acqSuccessPicFrame <= totalValieBscan)
			{
				m_pBufAcquire->SetIndexFrame(acqSuccessPicFrame * m_uiNumBscanRepeat);
			}
		}

	}
	int t_tmp = 0;
	{
		std::shared_lock<std::shared_mutex> lock(m_sweepInfoMutex);
		t_tmp = m_cfgIni->m_SweepBScanInfo[0];
	}
	//接收完成所有数据
	if (t_tmp == m_uiNumBscan  //已经发送完成
		&& totalFrame == recBNum                       //已经接收完成
		)
	{
		m_pBufAcquire->SetIndexFrame(m_uiNumBscan * m_uiNumBscanRepeat);
		m_pBufAcquire->Success(true);
		m_daqApi->stopDataAcquire();

		if (m_enMode == octui::ACQUIRE && ((m_logFlag & (1 << 8)) != 0 || (m_logFlag & (1 << 1)) != 0))
		{
			Util::saveFrameData2BinFile(m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize(),
				m_fAcquireDataSet + ".bin");
		}

		return true;
	}
	else
	{
		m_pBufAcquire->Success(false);
		m_daqApi->stopDataAcquire();
		m_DaqRecState = false;
		return false;
	}
}

bool Controller::readFlowCtrlfile(std::string filename, int& flow) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> flow) {
		return true;
	}
	else {
		return false;
	}
}

int  Controller::sendDACData()
{
	//if (m_getRobotFocusState == NULL || m_getEyesBlinkState == NULL) { 
	//	LOG4CPLUS_ERROR(_logger, "reg m_getRobotFocusState or m_getEyesBlinkState  error! ");
	//	return -1; 
	//}
	m_tStart_acq_time = clock();
	const int MAX_WAIT_ROBOT_TIME = 1000 * 20;//10秒

	int aScan, bScan, bScanRepeat;
	std::string fileName;
	Trajectory* traj;
	initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);

	m_AwgTrig->setAOPortData(traj->dacInputData.data(),3);

    int  OneBScanCnt = (traj->dacInputData.size() / 3)/(bScan* bScanRepeat);
	double oneBScanMs = (1000.0 *m_fExposureTime)* OneBScanCnt;
	int CheckCycleMs = 400;
	int CheckCycleBsacnNum = CheckCycleMs / oneBScanMs;
	int cnt = traj->dacInputData.size() / 3;
	int i = 40;
	for( ; i >= 1; i--)
	{
		//bScan 数量少，直接一次
		if (i>bScan)
		{
			i = 1;
			break;
		}
		else if (bScan %i != 0)
		{
			continue;
		}

		if (scan_mode == "3D" && bScanRepeat == 1)//常规3D扫描模式,蛇形扫描模式。必须偶数分配
		{
			if ((bScan / i) % 2 != 0)
			{
				continue;
			}
		}
		if(oneBScanMs*(bScan/(float)i) < CheckCycleMs)
		{
			continue;
		}
		else
		{
			break;
		}
	}
	int TotalGroup = i;
	int BScanNimOfGroup;
	//if (bScan == 1 || bScanRepeat == 1|| TotalGroup==0) {
	if (bScan == 1 || TotalGroup == 0) {
		TotalGroup = 1;
	}	
	BScanNimOfGroup = bScan / TotalGroup;
	m_BScanNimOfGroup = BScanNimOfGroup;
	long long oneGroupBufSize = long long(aScan) * bScan * bScanRepeat * 4096 / (TotalGroup * 1024);
	int flowCtrl = 1400;
	readFlowCtrlfile("c:/tmp/flowctrl.txt", flowCtrl);
	int oneGroupTimeMs = oneGroupBufSize / flowCtrl;
	clock_t flowClock = 0;
	i = 0;
	m_AwgTrig->setTrajectory(traj, m_enMode);
	long long ongGropuLen = long long(traj->dacInputData.size()/ TotalGroup);
	clock_t wClock;
	int   testCnt = 0;
	int totalCnt = 0;
	for (;;)
	{

		//等待机器人状态OK
		wClock = clock();
		while (true)
		{
			if (m_stop_acq_manual) {
				m_daqApi->stopDataAcquire();
				m_AwgTrig->triggerStop(m_enMode);
				m_acq_doing = false;
				LOG4CPLUS_INFO(_logger, "current acq was stop by manule");
				return 1;
			}
			if (m_getRobotFocusState() == acqOctRbtState::rbt_done)
			{
				LOG4CPLUS_INFO(_logger, "robot focus state rbt_done.");
				break;
			}
			if ((clock() - wClock) > MAX_WAIT_ROBOT_TIME)
			{
				std::lock_guard<std::shared_mutex> lock(m_sweepInfoMutex);
				m_cfgIni->m_SweepBScanInfo[0] = -1;  //异常结束
				LOG4CPLUS_WARN(_logger, "robot focus state not rbt_done until time out.");
				m_acq_doing = false;
				return 1;//机器人对焦状态不对
			}

			if (!m_DaqRecState)
			{
				LOG4CPLUS_WARN(_logger,"DAQ mode receive data state is error!");
				m_acq_doing = false;
				return 2;
			}
		}
		if (CfgPara::GetInstance()->m_isCollectCancel)
		{
			m_acq_doing = false;			
			LOG4CPLUS_WARN(_logger, "sendDACData task canceled by user.");
			m_daqApi->stopDataAcquire();
			m_AwgTrig->triggerStop(m_enMode);
			return 2;
		}
		if (!m_DaqRecState)
		{
			LOG4CPLUS_WARN(_logger, "DAQ mode receive data state is error!");
		}
		{
			std::lock_guard<std::shared_mutex> lock(m_sweepInfoMutex);
			for (int j = 1; j <= bScan / TotalGroup; j++)
			{
				m_cfgIni->m_SweepBScanInfo.push_back(i * BScanNimOfGroup + j);
			}
		}
		while (flowClock != 0 && (clock() - flowClock) < oneGroupTimeMs) {
			Sleep(1);
		}
		flowClock = clock();
		if (!m_AwgTrig->triggerStart(&traj->dacInputData.data()[i * ongGropuLen], ongGropuLen, true))
		{
			LOG4CPLUS_WARN(_logger, "DAC  m_AwgTrig->triggerStart error!");
			m_acq_doing = false;
			return 1;
		}
		
		//
		//if ((++testCnt % 3) != 2) 
		if (m_getEyesBlinkState() == 0   )//下一组   ，没有眨眼
		{
			std::lock_guard<std::shared_mutex> lock(m_sweepInfoMutex);
			m_cfgIni->m_SweepBScanInfo[0] = (i+1)* BScanNimOfGroup;
			++i;
		}
		else
		{
			++m_eye_blink_times;
			LOG4CPLUS_INFO(_logger,"acq group:" << TotalGroup << " current:" << i << " blink times:" << m_eye_blink_times);
		}
		if (i >= TotalGroup)
		{
			break;
		}
	}
	m_acq_doing = false;
	return 0;
}
bool Controller::getFundusDataSet()
{
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting fundus data start --------------------------------------";
	octui::WorkingModel_e mode = octui::FUNDUS_VIEW;
	bool re = getPreviewDataV2(mode, "3D");
	runRetValCheck(re, "get fundus data");
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting end data start --------------------------------------";
	return re;
}

bool Controller::getPreviewXZ()
{
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview xz start --------------------------------------";
	octui::WorkingModel_e mode = octui::PREVIEWXZ;
	bool re = getPreviewDataV2(mode, "single");
	runRetValCheck(re, "get preview xz data");
	re = processPreviewFrameData();
	runRetValCheck(re, "process preview xz data");
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview xz end --------------------------------------";
	return re;
}

bool Controller::getPreviewYZ()
{
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview yz start --------------------------------------";
	octui::WorkingModel_e mode = octui::PREVIEWYZ;
	bool re = getPreviewDataV2(mode, "single");
	runRetValCheck(re, "get preview yz data");
	re = processPreviewFrameData();
	runRetValCheck(re, "process preview yz data");
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview yz end --------------------------------------";
	return re;
}

bool Controller::getPreviewXZ(std::string fXZName)
{
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview xz start --------------------------------------";
	octui::WorkingModel_e mode = octui::PREVIEWXZ;
	ofstream outfile("preview_timing.txt", ofstream::app);
	clock_t start = clock();
	bool re = getPreviewDataV2(mode, "single");
	clock_t end  = clock();
	outfile<<__FUNCTION__<<"\t"<<"time for acquisition:	"<<end-start<<"ms"<<endl;
	runRetValCheck(re, "get preview xz data");
	re = processPreviewFrameData(fXZName + ".bin");
	start = clock();
	outfile<<__FUNCTION__<<"\t"<<"time for processing:	"<<start-end<<"ms"<<endl;
	outfile.clear();
	outfile.close();
	runRetValCheck(re, "process preview xz data");
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview xz end --------------------------------------";
	return re;
}

bool Controller::getPreviewYZ(std::string fYZName)
{
	ofstream outfile("preview_timing.txt", ofstream::app);
	clock_t start = clock();
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview yz start --------------------------------------";
	octui::WorkingModel_e mode = octui::PREVIEWYZ;
	bool re = getPreviewDataV2(mode, "single");
	clock_t end  = clock();
	outfile<<__FUNCTION__<<"\t"<<"time for acquisition:	"<<end-start<<"ms"<<endl;
	runRetValCheck(re, "get preview yz data");
	re = processPreviewFrameData(fYZName + ".bin");
	start = clock();
	outfile<<__FUNCTION__<<"\t"<<"time for processing:	"<<start-end<<"ms"<<endl;
	outfile.clear();
	outfile.close();
	runRetValCheck(re, "process preview yz data");
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview yz end --------------------------------------";
	return re;
}





//获取fifo中没有处理过的数据，如果fifo没有数据，返回false
unsigned __stdcall  ThreadProcessPreviewBcgr(LPVOID param)
{
	octui::WorkingModel_e mode = octui::PREVIEW;
	

	clock_t start = clock(), end;
	Controller *obj = (Controller *)((int64 *)param)[0];
	int  Index =(int) ((int64*)param)[1];
	if (obj == NULL)
	{
		return -1;
	}
	string scan_mode = obj->m_strScanMode;
	ofstream logger("../log/timing.log", ofstream::app);
	bool re;
	re = obj->getPreviewDataV2(mode, scan_mode);

	if (!re)
	{
		LOG4CPLUS_WARN(_logger,"obj->getPreviewDataV2  error!");
		logger.close();
		return 0;
	}

	if ((obj->m_logFlag&0x02) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "total getDataV2 time:	" << end - start << std::endl;
		//std::cout << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "total getDataV2 time:	" << end - start << std::endl;
		start = end;
	}

	start = clock();
	float a2, a3;

	//更新后，不需要单独处理background，在出图是直接处理
	if(obj->m_verProcess == 0)
	{
		re = obj->processPreviewBcgrV2(false, a2, a3, Index);
	}
	
	if ((obj->m_logFlag & 0x02) != 0)
	{
		end = clock();
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for process bg:	" << end - start << std::endl;
		start = end;
	}
	logger.close();
	return 0;
}


//再v2基础上优化   processPreviewBcgr多线程处理
bool Controller::getPreviewV3(std::string fYZName, std::string scan_mode)
{
	try
	{
		m_strScanMode = scan_mode;
		octui::WorkingModel_e mode = octui::PREVIEW;

		//停止预览模式
		if (m_strScanMode == "stop")
		{
			return m_AwgTrig->triggerStop((int)octui::PREVIEW_STOP);
		}
		
		ofstream logger("../log/timing.log", ofstream::app);
		clock_t start = clock(), end;

		static int64 dwPara[2] = { (int64)this, PreviewProIndex };
		dwPara[0] = (int64)this;
		dwPara[1] = PreviewProIndex;
		if (hThreadPreviewProBcgr == NULL)
		{
			if (m_hThreadPreviewGetData != NULL)
			{
				WaitForSingleObject(m_hThreadPreviewGetData, INFINITE);
			}
			ThreadProcessPreviewBcgr(dwPara);
		}
		else
		{
			WaitForSingleObject(hThreadPreviewProBcgr, INFINITE);
		}
		
		if (this->m_vData.size() == 0)
		{
			return false;
		}


		vector<unsigned short> tmp((int)this->m_vData.size());
		memcpy(&tmp[0], &(m_vData[0]), 2 * this->m_vData.size());

		int tmpPreviewProIndex = PreviewProIndex;
		PreviewProIndex = (PreviewProIndex + 1) % 2;
		m_dwPara2[0] = (int64)this;
		m_dwPara2[1] = PreviewProIndex;

		double data[1];
		data[0] = m_pBuf->getClock();
		//在线程前先调用，保证m_pBuf 信息正确
		setPreviewDataInfo(data, tmpPreviewProIndex);

		hThreadPreviewProBcgr = (HANDLE)_beginthreadex(NULL, 0, ThreadProcessPreviewBcgr, m_dwPara2, 0, NULL);
		//WaitForSingleObject(hThreadPreviewProBcgr, INFINITE);

		if ((m_logFlag&0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "ThreadProcessPreviewBcgr time:	" << end - start << std::endl;
			start = end;
		}
		bool re;
		if (m_verProcess == 0)
		{
			re = processPreviewFrameDataV2(fYZName + ".bin", &tmp[0], tmpPreviewProIndex);
		}
		else
		{
			
			arrayPreviewPrcsrApi[tmpPreviewProIndex]->setDataPath(fYZName);
			//OCTA   浏览固定的是2张图片
			bool re = arrayPreviewPrcsrApi[tmpPreviewProIndex]->processFrameDataOCTA(0,2, fYZName, "preview_" + m_strScanMode,(int16_t*) (& tmp[0]));
		}
		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "processPreviewFrameDataV2  time:	" << end - start << std::endl;
			start = end;
		}
		logger.close();

		runRetValCheck(re, "process preview data");
		return re;
	}
	catch (std::exception &ex)
	{
		return false;
	}
}

bool Controller::Dispersion(float& a2, float& a3)
{
	getConnectPreview(0, octui::PREVIEW, m_cfgIni->scan_mode);
	this->m_vData.resize(m_pBuf->getSize());
	memcpy(&this->m_vData[0], m_pBuf->getFrameData(), m_pBuf->getSize() * sizeof(uint16_t));

	bool returnValue = processPreviewBcgr(true, a2, a3);

	return returnValue;
}
bool Controller::getBackground(bool dispModeGS, float &a2, float &a3)
{
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting backgrdound start --------------------------------------";
	octui::WorkingModel_e mode = octui::BACKGROUND;
	//bool re = getData(mode, "single");
	bool re = getPreviewDataV2(mode, "single");
	runRetValCheck(re, "get background data");
	if (dispModeGS)
	{
		re = processPreviewBcgr(dispModeGS, a2, a3);
		runRetValCheck(re, "process background data");
	}
	runRetValCheck(re, "process background data");
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting backgrdound end --------------------------------------";
	return re;
}


// @ override 
// the ascan bscan number are different for the different mode
void Controller::initGetSettingByMode(octui::WorkingModel_e mode, int& aScan, int& bScan, int& bScanRepeat, std::string& fileName, Trajectory*& traj, std::string scan_mode)
{
	if (mode == octui::ACQUIRE)
	{
		aScan = m_uiNumAscan;

		fileName = m_fAcquireDataSet;
		bScanRepeat = m_uiNumBscanRepeat;
		bScan = m_uiNumBscan;

		if(scan_mode == "cross")
		{
			if (m_pCrossAcqTraj == NULL ||
				m_pCrossAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pCrossAcqTraj);
				this->m_pCrossAcqTraj = m_pTtrajApi->getCrossAcquireTraj();
			}

			bScan = 2;
			traj = this->m_pCrossAcqTraj;
		}
		else if(scan_mode == "single")
		{
			if (m_pSingleAcqTraj == NULL ||
				m_pSingleAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pSingleAcqTraj);
				this->m_pSingleAcqTraj = m_pTtrajApi->getSingleAcquireTraj();
			}

			bScan = 1;
			traj = this->m_pSingleAcqTraj;
		}
		else if (scan_mode == "circle")
		{
			if (m_pCircleAcqTraj == NULL ||
				m_pCircleAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pCircleAcqTraj);
				this->m_pCircleAcqTraj = m_pTtrajApi->getCircleTraj(3);
			}

			traj = this->m_pCircleAcqTraj;
			aScan = m_uiAc;
			bScan = m_uiBc;
		}
		else if (scan_mode == "spiral")
		{
			if (m_pSpiralAcqTraj == NULL ||
				m_pSpiralAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pSpiralAcqTraj);
				this->m_pSpiralAcqTraj = m_pTtrajApi->getCircleTraj(1);
			}

			traj = this->m_pSpiralAcqTraj;
			aScan = m_uiAc;
			bScan = m_uiBc;
		}
		else if (scan_mode == "scatter")
		{
			if (m_pScatterAcqTraj == NULL ||
				m_pScatterAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pScatterAcqTraj);
				this->m_pScatterAcqTraj = m_pTtrajApi->getScatterTraj();
			}

			traj = this->m_pScatterAcqTraj;
			aScan = m_uiAc;
			bScan = m_uiBc;
		}
		else if (scan_mode == "grid")
		{
			if (m_pGridAcqTraj == NULL ||
				m_pGridAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pGridAcqTraj);
				this->m_pGridAcqTraj = m_pTtrajApi->getGridAcquireTraj();
			}
			bScanRepeat = m_uiNumBscanRepeat;//*2
			traj = this->m_pGridAcqTraj;
		}
		else
		{
			if (m_pAcqTraj == NULL ||
				m_pAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				
				DELETEOBJ(m_pAcqTraj);
				this->m_pAcqTraj = m_pTtrajApi->getAcquireTraj();
			}

			traj = m_pAcqTraj;
		}
	}
	else if (mode == octui::PREVIEWXZ)
	{
		if (m_pPrevTrajXZ == NULL ||
			m_pPrevTrajXZ->IsChange(*m_pTtrajApi->getScanPattern()) ||
			abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
		{
			DELETEOBJ(m_pPrevTrajXZ);
			this->m_pPrevTrajXZ = m_pTtrajApi->getPreviewTraj(0);
		}

		aScan = m_iPreviewAScan;
		bScan = 1;  // m_uiNumBscan = 1 in PREVIEWXZ
		fileName = m_fpreviewxz;
		traj = m_pPrevTrajXZ;
		bScanRepeat = 1;
	}
	else if (mode == octui::PREVIEWYZ)
	{
		if (m_pPrevTrajYZ == NULL ||
			m_pPrevTrajYZ->IsChange(*m_pTtrajApi->getScanPattern()) ||
			abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
		{
			DELETEOBJ(m_pPrevTrajYZ);
			this->m_pPrevTrajYZ = m_pTtrajApi->getPreviewTraj(1);
		}

		aScan = m_iPreviewAScan;
		bScan = 1; // m_uiNumBscan = 1 in PREVIEWYZ
		fileName = m_fpreviewyz;
		traj = m_pPrevTrajYZ;
		bScanRepeat = 1;
	}
	else if (mode == octui::BACKGROUND)
	{
		if (m_pBackgroundTraj == NULL ||
			m_pBackgroundTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
			abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
		{
			DELETEOBJ(m_pBackgroundTraj);
			this->m_pBackgroundTraj = m_pTtrajApi->getBackgroundTraj();
		}

		aScan = m_iBackgroundAScan;
		bScan = 1;  // m_uiNumBscan = 1 in BACKGROUND
		fileName = m_fbackground;
		traj = m_pBackgroundTraj;
		bScanRepeat = 1;
	}
	else if (mode == octui::PREVIEW) 
	{
		bScan = 2;
		aScan = m_iPreviewAScan;
		fileName = m_fpreview;
		bScanRepeat = 1;

		if (scan_mode == "spiral")
		{
			if (m_pSpiralPrevTraj == NULL ||
				m_pSpiralPrevTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pSpiralPrevTraj);
				this->m_pSpiralPrevTraj = m_pTtrajApi->getCircleTraj(0);
			}

			traj = this->m_pSpiralPrevTraj;
			aScan = m_uiAc;
			bScan = 1;
		}
		else if(scan_mode == "circle")
		{
			if (m_pCirclePrevTraj == NULL ||
				m_pCirclePrevTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pCirclePrevTraj);
				this->m_pCirclePrevTraj = m_pTtrajApi->getCircleTraj(2);
			}

			traj = this->m_pCirclePrevTraj;
			aScan = m_uiAc;
			bScan = 1;
		}
		else
		{
			if (m_pPrevTraj == NULL ||
				m_pPrevTraj->IsChange(*m_pTtrajApi->getScanPattern()) ||
				abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pPrevTraj);
				this->m_pPrevTraj = m_pTtrajApi->getBothPreviewTraj();
			}

			traj = m_pPrevTraj;
		}
	}


	if (m_DaqBoardType == "Teledyne_Adq7")
	{
		for (int i = 0; i < DAQ_DATA_CHANNELS; ++i)
		{
			if (m_aBufFifo[i] != NULL)
			{
				//delete m_pBufFifo;
				m_aBufFifo[i]->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
			}
			else
			{
				m_aBufFifo[i] = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
				m_aBufFifo[i]->setBoardType(m_DaqBoardType);
			}
			m_aBufFifo[i]->scanMode(m_strScanMode);
		}
	}
	else
	{
		if (m_pBuf != NULL)
		{
			//delete m_pBuf; 
			m_pBuf->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);

		}
		else
		{
			m_pBuf = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
			m_pBuf->setBoardType(m_DaqBoardType);
		}

		if (m_pBufFifo != NULL)
		{
			//delete m_pBufFifo;
			m_pBufFifo->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
		}
		else
		{
			m_pBufFifo = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
			m_pBufFifo->setBoardType(m_DaqBoardType);
		}
		m_pBufFifo->scanMode(m_strScanMode);
	}
	m_aScanCur = aScan;
	m_bScanCur = bScan;
	m_bScanRepeatCur = bScanRepeat;
}

bool dacReadAngleFromFile(std::string filename, int& open, float& angle)
{
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> open >> angle) {
		return true;
	}
	else {
		return false;
	}
}

void Controller::initGetSettingByModeAcquire(octui::WorkingModel_e mode, int& aScan, int& bScan, int& bScanRepeat, std::string& fileName, Trajectory*& traj, std::string scan_mode)
{
	if (mode == octui::ACQUIRE)
	{
		aScan = m_uiNumAscan;

		fileName = m_fAcquireDataSet;
		bScanRepeat = m_uiNumBscanRepeat;
		bScan = m_uiNumBscan;

		if (scan_mode == "cross")
		{
			if (m_pCrossAcqTraj == NULL ||
				m_pCrossAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()))
			{
				DELETEOBJ(m_pCrossAcqTraj);
				this->m_pCrossAcqTraj = m_pTtrajApi->getCrossAcquireTraj();
			}

			bScan = 2;
			traj = this->m_pCrossAcqTraj;
		}
		else if (scan_mode == "single")
		{
			int aOpen = 0;
			if (m_pSingleAcqTraj == NULL ||
				m_pSingleAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()))
				//fabs(oldAngle - aAngle) > 1e-6f )
			{
				DELETEOBJ(m_pSingleAcqTraj);
				this->m_pSingleAcqTraj = m_pTtrajApi->getSingleAcquireTraj();
			}

			bScan = 1;
			traj = this->m_pSingleAcqTraj;
		}
		else if (scan_mode == "circle")
		{
			if (m_pCircleAcqTraj == NULL ||
				m_pCircleAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()))
			{
				DELETEOBJ(m_pCircleAcqTraj);
				this->m_pCircleAcqTraj = m_pTtrajApi->getCircleTraj(3);
			}

			traj = this->m_pCircleAcqTraj;
			aScan = m_uiAc;
			bScan = m_uiBc;
		}
		else if (scan_mode == "spiral")
		{
			if (m_pSpiralAcqTraj == NULL ||
				m_pSpiralAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()))
			{
				DELETEOBJ(m_pSpiralAcqTraj);
				this->m_pSpiralAcqTraj = m_pTtrajApi->getCircleTraj(1);
			}

			traj = this->m_pSpiralAcqTraj;
			aScan = m_uiAc;
			bScan = m_uiBc;
		}
		else if (scan_mode == "scatter")
		{
			if (m_pScatterAcqTraj == NULL ||
				m_pScatterAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()))
			{
				DELETEOBJ(m_pScatterAcqTraj);
				this->m_pScatterAcqTraj = m_pTtrajApi->getScatterTraj();
			}

			traj = this->m_pScatterAcqTraj;
			aScan = m_uiAc;
			bScan = m_uiBc;
		}
		else if (scan_mode == "grid")
		{
			if (m_pGridAcqTraj == NULL ||
				m_pGridAcqTraj->IsChange(*m_pTtrajApi->getScanPattern()))
			{
				DELETEOBJ(m_pGridAcqTraj);
				this->m_pGridAcqTraj = m_pTtrajApi->getGridAcquireTraj();
			}
			bScanRepeat = m_uiNumBscanRepeat;//*2;
			traj = this->m_pGridAcqTraj;
		}
		else if(scan_mode ==ACQ_ENFACE_BIG){
			if (m_pAcqEnfaceBIGTraj == NULL ||
				m_pAcqEnfaceBIGTraj->IsChange(*m_pTtrajApi->getScanPattern())
				|| abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pAcqEnfaceBIGTraj);
				this->m_pAcqEnfaceBIGTraj = m_pTtrajApi->getAcquireEnfaceTraj();
			}

			traj = m_pAcqEnfaceBIGTraj;
		}
		else if (scan_mode == ACQ_ENFACE_SM) {
			if (m_pAcqEnfaceSMTraj == NULL ||
				m_pAcqEnfaceSMTraj->IsChange(*m_pTtrajApi->getScanPattern())
				|| abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pAcqEnfaceSMTraj);
				this->m_pAcqEnfaceSMTraj = m_pTtrajApi->getAcquireEnfaceTraj();
			}
			traj = m_pAcqEnfaceSMTraj;		
		}
		else
		{
			if (m_pAcqTraj == NULL ||
				m_pAcqTraj->IsChange(*m_pTtrajApi->getScanPattern())
				|| abs(m_pTtrajApi->getTrajCali()->m_fBackFly - m_cfgIni->fBackFlyStep) > 0.00001)
			{
				DELETEOBJ(m_pAcqTraj);
				this->m_pAcqTraj = m_pTtrajApi->getAcquireTraj();
			}

			traj = m_pAcqTraj;
		}
	}
	else if (mode == octui::BACKGROUND)
	{
		if (m_pBackgroundTraj == NULL ||
			m_pBackgroundTraj->IsChange(*m_pTtrajApi->getScanPattern()))
		{
			DELETEOBJ(m_pBackgroundTraj);
			this->m_pBackgroundTraj = m_pTtrajApi->getBackgroundTraj();
		}

		aScan = m_iBackgroundAScan;
		bScan = 1;  // m_uiNumBscan = 1 in BACKGROUND
		fileName = m_fbackground;
		traj = m_pBackgroundTraj;
		bScanRepeat = 1;
	}


	m_aScanCur = aScan;
	m_bScanCur = bScan;
	m_bScanRepeatCur = bScanRepeat;

}
void Controller::initByModeAcquire(int aScan, int bScan, int bScanRepeat)
{
	//if (m_uiPackageSize != 0)
	//{
	//	bScan = bScan / (m_uiPackageSize / aScan);

	//	aScan = m_uiPackageSize;
	//	
	//}
	waitPreviewProcessFinish();

	if (m_DaqBoardType == "Teledyne_Adq7")
	{
		for (int i = 0; i < DAQ_DATA_CHANNELS; ++i)
		{
			if (m_aBufFifo[i] != NULL)
			{
				//delete m_pBufFifo;
				m_aBufFifo[i]->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
			}
			else
			{
				m_aBufFifo[i] = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
				m_aBufFifo[i]->setBoardType(m_DaqBoardType);
			}
			m_aBufFifo[i]->scanMode(m_strScanMode);
		}
	}
	else
	{
		if (m_pBufAcquire != NULL)
		{
			//delete m_pBuf; 
			m_pBufAcquire->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);

		}
		else
		{
			m_pBufAcquire = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);

			m_pBufAcquire->setBoardType(m_DaqBoardType);
		}
		m_pBufAcquire->scanMode(m_strScanMode);

	}
}

void Controller::initByModeAcquireEnfaceSM(int aScan, int bScan, int bScanRepeat)
{
	//if (m_uiPackageSize != 0)
	//{
	//	bScan = bScan / (m_uiPackageSize / aScan);

	//	aScan = m_uiPackageSize;
	//	
	//}
	waitPreviewProcessFinish();

	if (m_DaqBoardType == "Teledyne_Adq7")
	{
		for (int i = 0; i < DAQ_DATA_CHANNELS; ++i)
		{
			if (m_aBufFifo[i] != NULL)
			{
				//delete m_pBufFifo;
				m_aBufFifo[i]->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
			}
			else
			{
				m_aBufFifo[i] = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);
				m_aBufFifo[i]->setBoardType(m_DaqBoardType);
			}
			m_aBufFifo[i]->scanMode(m_strScanMode);
		}
	}
	else
	{
		if (m_pBufAcquire_EnfaceSM != NULL)
		{
			//delete m_pBuf; 
			m_pBufAcquire_EnfaceSM->Init(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);

		}
		else
		{
			m_pBufAcquire_EnfaceSM = new DataBuffer(m_uiNumPixel, aScan, bScan, bScanRepeat * m_uiNumBscanAvgRepeat, m_uiPackageSize);

			m_pBufAcquire_EnfaceSM->setBoardType(m_DaqBoardType);
		}
		m_pBufAcquire_EnfaceSM->scanMode(m_strScanMode);

	}
}

//cslong  
//1、 数据采集卡直接发送波形，
//2、相机 直接获取数据
bool Controller::getPreviewDataV2(octui::WorkingModel_e mode, const std::string &scan_mode)
{

	static int aScan= 0, bScan, bScanRepeat;
	static std::string fileName;
	static Trajectory * traj;

	clock_t start, end;
	ofstream logger("../log/timing.log", ofstream::app);
	try
	{

		clock_t start1 = clock();
		start = clock();
		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for setTrajectory: " << end - start << "ms" << std::endl;
			start = end;
		}
		//1步：
        //首次调用
		bool state = m_daqApi->IsStartDataAcquire();

		// ATS7371  每次 启动 抓图后需要停止(state  == false)  ||
		//顾不能将IsStartDataAcquire加入判断条件
		if (  (aScan == 0) || (m_hThreadPreviewGetData == NULL))
		{
			if (m_hThreadPreviewGetData)
			{
				WaitForSingleObject(m_hThreadPreviewGetData, INFINITE);
			}
			//初始化，并进行一次采集。
			initGetSettingByMode(mode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);
			m_AwgTrig->setTrajectory(traj, mode);
			m_daqApi->setAcquireMode(mode);
			//SDOCT 不是 包采集方式，uiPackageSize 设置为0
			m_daqApi->setDaqCalibration(m_uiNumPixel, aScan, bScan, bScanRepeat, m_uiNumBscanAvgRepeat, m_fExposureTime, 0);//m_uiPackageSize = aScan
			m_daqApi->startDataAcquire();
		    m_AwgTrig->triggerTrajectory();

			if (m_verProcess == 0)
			{
				m_daqApi->copyData(*m_pBufFifo);

				//调用GPU处理
				previewPrcsrApi->RawDataTransform(m_pBufFifo->getFrameData(),
					m_pBufFifo->PicWidth(), m_pBufFifo->PicHight(), m_DaqBoardType);
			}
			else
			{
				m_daqApi->copyData(*m_pBuf);
			}
			m_daqApi->stopDataAcquire();

		}
		else
		{
            if (m_pBuf == NULL)
            {
                int ddd = 90;
                LOG4CPLUS_ERROR(_logger, "m_pBuf == NULL");
            }

			//等待上次采集完成
			if ((m_logFlag & 0x2) != 0)
			{
				end = clock();
				start = end;
			}
			if (m_hThreadPreviewGetData)
			{
				WaitForSingleObject(m_hThreadPreviewGetData, INFINITE);
			}
		}

		//快速结束预览
		if (m_strScanMode == "stop")
		{
			return 0;
		}
		//采图时间长,
		if (m_verProcess == 0)
		{
			//2步：拷贝采集数据
			m_pBuf->setData(*m_pBufFifo);

			//3步：启动采集
			//ThreadPreviewGetData(this);  //测试使用
			m_hThreadPreviewGetData = (HANDLE)_beginthreadex(NULL, 0, ThreadPreviewGetData, this, 0, NULL);
		}

		if ((m_logFlag & 0x2) != 0)
        {
            end = clock();
            logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for   fast copy data: " << end - start << "ms" << std::endl;
            start = end;
        }

		
		if (mode == octui::BACKGROUND)
		{
			//this->m_vBg.swap(std::vector<uint16_t>());
			this->m_vBg.resize(m_pBuf->getSize());
			memcpy(&this->m_vBg[0], m_pBuf->getFrameData(), m_pBuf->getSize() * sizeof(uint16_t));
			//this->m_vBg = m_pBuf->getFrameData();
			//std::cout<<"	m_vBg size:"<<this->m_vBg.size()<<std::endl;
			std::string fileName ="H_" +std::to_string(m_pBuf->PicHight())+ ".bin";
			Util::saveFrameData2BinFile(this->m_vBg, this->m_fbackground+ "//"+fileName);
		}
		else
		{
			this->m_vData.resize(m_pBuf->getSize());
			memcpy(&this->m_vData[0], m_pBuf->getFrameData(), m_pBuf->getSize() * sizeof(uint16_t));


			if (m_pRawCallBackFunc != nullptr) {
				m_pRawCallBackFunc(&m_vData[0], 0, m_uiNumPixel, 1);
			}
		}
		start = clock();
		//if(mode == octui::ACQUIRE && this->save_flag)
		if (mode == octui::ACQUIRE && ((m_logFlag&(1<<8)) !=0 || (m_logFlag & (1 << 1)) != 0))
		{
			//Util::saveFrameData2BinFile(pBuf->getFrameData(), fileName + ".bin");
			Util::saveFrameData2BinFile(this->m_vData, fileName + ".bin");
			string  fbackground = fileName.substr(0, fileName.size()-3) + "000.bin";
			if (!std::ifstream(fbackground))
			{
				Util::saveFrameData2BinFile(this->m_vBg, fbackground);
			}
		}

		if ((this->m_logFlag &0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for save data: " << end - start << "ms" << std::endl;
			start = end;
		}
		
	} 
	catch (std::exception &ex)
	{
		m_daqApi->stopDataAcquire();
		m_AwgTrig->close();

		//if (daqApi != NULL) { delete daqApi; daqApi = NULL; }
		//throw std::invalid_argument("controller get data error");
		return false;
	}
	logger.close();
	return true;
}

bool Controller::getAcquireDataOneByOne(octui::WorkingModel_e mode, std::string &scan_mode)
{
	try
	{
		LOG4CPLUS_TRACE(_logger, "getAcquireDataOneByOne " << (int)mode << "  " << scan_mode.c_str());
		m_strScanMode = scan_mode;
		m_enMode = mode;

		//getDataV2 正在多线程获取数据
		waitPreviewProcessFinish();

		clock_t start0 = clock();
		clock_t start, end;
		int aScan, bScan, bScanRepeat;
		std::string fileName;
		Trajectory * traj;
		initGetSettingByModeAcquire(mode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);
		initByModeAcquire(aScan, bScan, bScanRepeat);
		ofstream logger("../log/timing.log", ofstream::app);
		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for initGetSettingByMode: " << end - start0 << "ms" << std::endl;
			start = end;
		}

		start = clock();
		m_AwgTrig->setTrajectory(traj, mode);

		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for setTrajectory: " << end - start << "ms" << std::endl;
			start = end;
		}

		m_daqApi->setAcquireMode(mode);
		m_daqApi->setDaqCalibration(m_uiNumPixel, aScan, bScan, bScanRepeat, m_uiNumBscanAvgRepeat, m_fExposureTime, m_uiPackageSize);

		m_BegClockWhenAcqMove = clock();
		m_daqApi->startDataAcquire();
		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for start acquire: " << end - start << "ms" << std::endl;
			start = end;
		}


		m_AwgTrig->triggerTrajectory();

		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for trigger trajectory: " << end - start << "ms" << std::endl;
			start = end;
		}


		m_daqApi->copyData(*m_pBufAcquire);
		//SDMOCT 增加数据处理
		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for copy data: " << end - start << "ms" << std::endl;
			start = end;
		}
		m_EndClockWhenAcqMove = clock();

		m_daqApi->stopDataAcquire();

		m_AwgTrig->triggerStop(mode);
		if ((m_logFlag & 0x2) != 0)
		{
			end = clock();
			logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for stop acqiuring: " << end - start << "ms" << std::endl;
			start = end;
		}

		start = clock();
		//if (mode == octui::ACQUIRE && this->save_flag)
		if (mode == octui::ACQUIRE && ((m_logFlag & (1 << 8)) != 0 || (m_logFlag & (1 << 1)) != 0) )
		{			
			Util::saveFrameData2BinFile(m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize(),
				fileName + ".bin");
			string fbackground = fileName.substr(0, fileName.size() - 3) + "000.bin";
			if (!std::ifstream(fbackground))
			{
				Util::saveFrameData2BinFile(this->m_vBg, fbackground);
			}
		}

		if (m_cfgIni->getMemRawAddr() != NULL)
		{
			memcpy(m_cfgIni->getMemRawAddr()+ m_pBufAcquire->getSize() * 2* (m_OneAcqTotalStep-1)
				, m_pBufAcquire->GetOriginalDataPoint(), m_pBufAcquire->getSize() * 2);
		}

		LOG4CPLUS_TRACE(_logger, "getAcquireDataOneByOne  END" << (int)mode << "  " << scan_mode.c_str());
	}
	catch (std::exception &ex)
	{
		LOG4CPLUS_ERROR(_logger, "getAcquireData  " << ex.what());
		m_daqApi->stopDataAcquire();
		m_AwgTrig->close();

		return false;
	}
	return true;
}

bool Controller::getPreviewDataToBuf()
{
    /**********************
    3D-SS   OCT 差异
    **********************/
	if (m_daqApi == nullptr)
	{
		return -1;
	}

    m_daqApi->startDataAcquire();

	//else
	//{
	//	//只清空数据缓存
	//	m_daqApi->ResetAcquisition();
	//}
	//cslong 使用  triggerStart 不申请新任务发送
	//m_AwgTrig->triggerTrajectory();
	m_AwgTrig->triggerStart();
    //快速结束预览
    if (m_strScanMode == "stop")
    {
        return 0;
    }	
	m_daqApi->copyData(*m_pBufFifo);


	//调用GPU处理
	previewPrcsrApi->RawDataTransform(m_pBufFifo->getFrameData(),
		m_pBufFifo->PicWidth(), m_pBufFifo->PicHight(), m_DaqBoardType);

	m_daqApi->stopDataAcquire();

	return 0;

}




//获取fifo中没有处理过的数据，如果fifo没有数据，返回false
unsigned __stdcall ThreadPreviewGetData(LPVOID param)
{
	clock_t start= clock(), end;
	Controller *obj = (Controller *)param;
	if (obj == NULL)
	{
		return -1;
	}
	obj->getPreviewDataToBuf();

	return 0;
}



// process the background without update the a2, and a3
bool Controller::processPreviewBcgr()
{
	float a2, a3;
	return processPreviewBcgr(false, a2, a3);
}

// processBackground, dispModeGS: true->update dispersion params a2,a3
//								  false->no updating
bool Controller::processPreviewBcgr(bool dispModeGS, float &a2, float &a3)
{
	if (m_vData.size() == 0) return false;
	bool re;
	if ((m_logFlag & (0x1 << 3)) != 0)
	{
		if (m_vBg.size() == 0)
		{
			std::string fileName = "H_" + std::to_string(m_pBuf->PicHight())  + ".bin";
			SetFileData_mVBg(this->m_fbackground + "//" + fileName);
		}
		re = previewPrcsrApi->processBg(dispModeGS, a2, a3, &(this->m_vBg[0]));
	}
	else
	{
		re = previewPrcsrApi->processBg(dispModeGS, a2, a3, &(this->m_vData[0]));
	}
	 
	return re;
}

//多线程处理调用
bool Controller::processPreviewBcgrV2(bool dispModeGS, float &a2, float &a3,int Index)
{
	bool re = 0;
	if ((m_logFlag & (0x1 << 3)) != 0)
	{
		if (m_vBg.size() == 0)
		{
			std::string fileName = "H_" + std::to_string(m_pBuf->PicHight()) +".bin";
			SetFileData_mVBg(this->m_fbackground + "//" + fileName);
		}
		re = arrayPreviewPrcsrApi[Index]->processBg(dispModeGS, a2, a3, &(this->m_vBg[0]));
	}

	else
	{
		re = arrayPreviewPrcsrApi[Index]->processBg(dispModeGS, a2, a3, &(this->m_vData[0]));
	}
	return re;
}

uint16_t*  Controller::GetBcgrData()
{
	static cv::Mutex readData;
	//cv::AutoLock lk(readData);
	if (m_vBg.size() == 0)
	{
		std::string fileName = "H_" + std::to_string(m_pBuf->PicHight()) + ".bin";
		SetFileData_mVBg(this->m_fbackground + "//" + fileName);
	}
	return  m_vBg.data();
}

bool Controller::processPreviewFrameData(std::string datafile)
{
	previewPrcsrApi->setDataPath(datafile);
	//bool re = previewPrcsrApi->processFrameData(datafile, "preview");
	bool re = previewPrcsrApi->processFrameData(&(this->m_vData[0]), "preview");
	return re;
}

//多线程调用
bool Controller::processPreviewFrameDataV2(std::string &datafile, uint16_t *mem_data_ptr,int Index)
{
	arrayPreviewPrcsrApi[Index]->setDataPath(datafile);
	bool re = arrayPreviewPrcsrApi[Index]->processFrameData(mem_data_ptr, "preview_"+ m_strScanMode);
	return re;
}

//设置采集数据时的位置信息，配合机器人使用
void Controller::setPreviewDataInfo(double *info, int Index)
{
	arrayPreviewPrcsrApi[Index]->SetInfo(info);
}

bool Controller::ProcessOCTAPost(std::string filesPath, int cutHead , int cutTail )
{
	return acquirePrcsrApi->ProcessOCTAPost(filesPath,cutHead, cutTail);
}
bool Controller::processPreviewFrameData()
{
	bool re = previewPrcsrApi->processFrameData(&(this->m_vData[0]), "preview");
	return re;
}



bool Controller::processAcquireBcgr()
{
	float a2, a3;
	clock_t start = clock();
	//SetFileData_mVBg("G:\\c++\\SDOCT-SerialPort-origin\\SDOCT_Controller-ver-0.2.10\\SDOCT_Controller\\test\\testOK\\fAcquireData000.bin");
	//SetFileData_mVData("G:\\c++\\SDOCT-SerialPort-origin\\SDOCT_Controller-ver-0.2.10\\SDOCT_Controller\\test\\testOK\\fAcquireDataSet.bin");
	bool re = acquirePrcsrApi->processBg(false, a2, a3, &(this->m_vData[0])); // set first param false, not no update a2, a3

	if ((m_logFlag & 0x2) != 0)
	{
		ofstream logger("../log/timing.log", ofstream::app);
		logger.open("../log/timing.log", ofstream::app);
		logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time for process acq bg:	" << clock() - start << std::endl;
		logger.clear();
		logger.close();
	}
	return re;
}

#include "../common/pubh/ThreadsPool.h"


void Controller::AlgProcessFunc(void* pThis, void* pPara)
{
	Controller* obj = (Controller*)pThis;
	ProcessInfo* _para = (ProcessInfo*)pPara;
	if (CfgPara::GetInstance()->m_isCollectCancel) {
		LOG4CPLUS_TRACE(_logger, "user cancel AlgProcessFunc,start index,step,mode: " << _para->StartIndex << ", " << _para->Step << ", " << "acquire_" << obj->m_strScanMode.c_str());
		return;
	}
	LOG4CPLUS_TRACE(_logger, "Begin AlgProcessFunc index:" << _para->StartIndex);
	std::vector<uint16_t> buffer;
	uint16_t* tt = _para->pBuf->GetTranDataPoint(buffer, _para->StartIndex, _para->Step);
	bool res = false;
	if (obj->m_verProcess == 1)
	{
		//ProcessorWrapper* octPrcssr = new ProcessorWrapper();
		res = obj->acquirePrcsrApi->processFrameDataOCTA(_para->StartIndex, _para->Step, _para->datafile, "acquire_" + obj->m_strScanMode, (int16_t*)&buffer[0]);		
	}
	else if (obj->m_verProcess == 0)
	{
		float a2, a3;
		ProcessorWrapper* octPrcssr = new ProcessorWrapper();
		uint16_t* pBgData = NULL;
		if ((obj->m_logFlag & (0x1 << 3)) != 0)
		{
			pBgData = obj->GetBcgrData();
		}

		obj->acquirePrcsrApi->processBg(false, a2, a3, pBgData, &buffer[0], _para->Step, octPrcssr);
		LOG4CPLUS_TRACE(_logger, "process  AlgProcessFunc  Bg end index:" << _para->StartIndex);
		res = obj->acquirePrcsrApi->processFrameData(_para->StartIndex, _para->Step, _para->datafile, "acqui e_" + obj->m_strScanMode, octPrcssr);
		buffer.swap(std::vector<uint16_t>());
		delete octPrcssr;
	}
#if ONLY_TWO_SYSTEM
	if (_para->StartIndex == 0)
	{
		string str = MqMsg::CmdString + "/" + CMDID_DATA_ACQUIRE + "/start";
		obj->m_mqSend->Send(str);
	}
#endif
	LOG4CPLUS_TRACE(_logger, "End AlgProcessFunc index:" << _para->StartIndex << "  res:" << res);

}


void Controller::AlgEnfaceSMProcessFunc(void* pThis, void* pPara)
{

	Controller* obj = (Controller*)pThis;
	ProcessInfo* _para = (ProcessInfo*)pPara;
	LOG4CPLUS_TRACE(_logger, "Begin AlgSMEnfaceProcessFunc index:" << _para->StartIndex);
	std::vector<uint16_t> buffer;
	uint16_t* tt = _para->pBuf->GetTranDataPoint(buffer, _para->StartIndex, _para->Step);
	bool res = false;
	if (obj->m_verProcess == 1)
	{
		//ProcessorWrapper* octPrcssr = new ProcessorWrapper();
		res = obj->acquirePrcsrApi->processFrameDataEnfaceSM(_para->StartIndex, _para->Step, _para->datafile, "acquire_ACQ_ENFACE_SM" , (int16_t*)&buffer[0]);
	}
	else if (obj->m_verProcess == 0)
	{
		float a2, a3;
		ProcessorWrapper* octPrcssr = new ProcessorWrapper();
		uint16_t* pBgData = NULL;
		if ((obj->m_logFlag & (0x1 << 3)) != 0)
		{
			pBgData = obj->GetBcgrData();
		}

		obj->acquirePrcsrApi->processBg(false, a2, a3, pBgData, &buffer[0], _para->Step, octPrcssr);
		LOG4CPLUS_TRACE(_logger, "process  AlgSMEnfaceProcessFunc  Bg end index:" << _para->StartIndex);
		res = obj->acquirePrcsrApi->processFrameData(_para->StartIndex, _para->Step, _para->datafile, "acqui e_" + obj->m_strScanMode, octPrcssr);
		buffer.swap(std::vector<uint16_t>());
		delete octPrcssr;
	}
	LOG4CPLUS_TRACE(_logger, "End AlgSMEnfaceProcessFunc index:" << _para->StartIndex << "  res:" << res);

}

int Controller::calcFrameStep() {
	//double enface_sample = 3276800;// 800 * 4096 
	//uInt_32 bscan = 0;
	//int high_pixs = m_cfgIni->endPixel - m_cfgIni->startPixel + 1;
	//double current = static_cast<double>(m_uiNumAscan) * m_uiNumPixel;
	//double b = enface_sample * 20/current;
	//int steps = static_cast<int> (b);
	//size_t gpu_free_size=0;
	//size_t gpu_total_size=0;
	//cudaMemGetInfo(&gpu_free_size, &gpu_total_size);
	////17102864384 16G
	//if (gpu_total_size < 16000000000)
	//{
	//	steps/=2;
	//}
	//if (isOCTA(m_uiNumBscanRepeat)) {
	//	steps = (steps / 3) * 3;
	//}
	//if (high_pixs > 2208) {
	//	steps /= 2;
	//}
	//if (steps < 2) {
	//	steps = 1;
	//}
	return 20;
}
bool Controller::processAcquireFrameData(std::string datafile, int AcqStepTotal, int AcqStepIndex, DataBuffer* buf, bool isAlign)
{
	try
	{
		m_OneAcqTotalStep = AcqStepTotal;
		m_OneAcqIndex = AcqStepIndex;

		//如果外部buf为null，使用采集到的buf数据
		DataBuffer* processBuf = m_pBufAcquire;
		if (buf != NULL)
		{
			processBuf = buf;
		}

		//最大8个，降低cpu占用率
		ThreadsPool::Manage<ProcessInfo, -1>  m_threadPool;//ProcessInfo, 20

		m_enMode = octui::ACQUIRE;
		int aScan, bScan, bScanRepeat;
		std::string fileName;
		Trajectory* traj;

		initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, m_strScanMode);

		float a2, a3;
		//Sleep(100);
		acquirePrcsrApi->setDataPath(datafile);

        int MaxTryCnt = 4000;//MaxTryCnt*10  ms等待最长拍图实际，如果未等到，结束处理返回失败
        int tryCnt = 0;

        int OneBscanTotalRepeat = bScanRepeat * m_uiNumBscanAvgRepeat; //一个bscan 扫描的总次数
        int totalbScanNum = bScan * OneBscanTotalRepeat;

		int threadNum = 3;
		if (m_OneAcqTotalStep >= 1 && OneBscanTotalRepeat > 1)
		{
			threadNum =2;
			if (aScan > 1000)
			{
				threadNum = 1;
			}
		}

		int  ProcessFramesSteps = 12;//40
		threadNum = 5;
		int high_pixs = m_cfgIni->endPixel - m_cfgIni->startPixel + 1;
		if (isOCTA(bScanRepeat))
		{
			if (high_pixs > 2000)
			{
				threadNum = 3;
			}
			else
			{
				threadNum = 7;
			}
		}
		else
		{
			if (high_pixs > 2000)
			{
				ProcessFramesSteps = 10;
			}
			else
			{
				ProcessFramesSteps = 20;
			}
		}

		if (OneBscanTotalRepeat > ProcessFramesSteps)
		{
			ProcessFramesSteps = ProcessFramesSteps;
		}
		else
		{
			ProcessFramesSteps -= (ProcessFramesSteps % OneBscanTotalRepeat);//保证同一个B轴在同一个处理系列里面

		}

		//启动的资源大于需要的总资源
		if (threadNum * ProcessFramesSteps > totalbScanNum)
		{
			threadNum = totalbScanNum / ProcessFramesSteps;
		}




		m_threadPool.Create(threadNum);
        m_threadPool.RegProcessFun(Controller::AlgProcessFunc, this);

		clock_t start = clock();

		//if (m_OneAcqTotalStep > 1 && OneBscanTotalRepeat > 1)
		//{
		//	ProcessFramesSteps = bScanRepeat;//OCAT 
		//}
		//else
		//{
		//	if (aScan > 1000)
		//	{
		//		ProcessFramesSteps = 5;
		//	}
		//}

		//ProcessFramesSteps = calcFrameStep();

		//ProcessFramesSteps = 40;

        LOG4CPLUS_TRACE_METHOD(_logger, LOG4CPLUS_TEXT("process Acquire Data"));
        {
			CreateDirectory(stringToWstring(datafile + "/octa_mask_img").c_str(), NULL);
			acquirePrcsrApi->processOCTAPre(isOCTA(bScanRepeat),AcqStepTotal, AcqStepIndex);
			bool task_cancel = false;
            int frameIndex = 0;
            for (frameIndex = 0; frameIndex < totalbScanNum; frameIndex += ProcessFramesSteps)
            {
                tryCnt = 0;
                bool finishFlg = false;
				if (task_cancel) {
					LOG4CPLUS_WARN(_logger, "processAcquireFrameData already canceled by user.");
					break;
				}
                do
                {
					if (CfgPara::GetInstance()->m_isCollectCancel) {
						LOG4CPLUS_WARN(_logger, "processAcquireFrameData step 1 task canceled by user.");
						task_cancel = true;
						break;
					}
                    //处理数据帧数小于ProcessFramesSteps时，自动调节ProcessFramesSteps
                    if ((frameIndex + ProcessFramesSteps) > totalbScanNum)
                    {
                        if (totalbScanNum % ProcessFramesSteps != 0)
                        {
                            ProcessFramesSteps = totalbScanNum % ProcessFramesSteps;
                        }
                    }

                    if (!processBuf->Success())
                    {
                        tryCnt = MaxTryCnt;
                        break;
                    }

					//一次性处理ProcessFramesSteps帧
                    if ((frameIndex + ProcessFramesSteps) <= processBuf->GetFramesNum())
                    {
						acquirePrcsrApi->waitGpuFree();
                        ProcessInfo info;
                        info.StartIndex = frameIndex;
                        info.datafile = datafile;
                        info.Step = ProcessFramesSteps;
						info.pBuf = processBuf;
                        m_threadPool.push(info);
						LOG4CPLUS_TRACE(_logger, " Thread indexframe:" << frameIndex << " step: " << ProcessFramesSteps);
                        finishFlg = true;
                    }
                    else
                    {
                        tryCnt++;
                        Sleep(10);
                    }
                } while (tryCnt < MaxTryCnt && !finishFlg &&!task_cancel);

                if (tryCnt >= MaxTryCnt)
                    break;
            }
			bool lstInfo_cleared = false;
			//等待所有处理线程都完成
			while (m_threadPool.IsWork())
			{
				if (CfgPara::GetInstance()->m_isCollectCancel) {
					//LOG4CPLUS_TRACE(_logger, "user cancel AlgProcessFunc,start index,step,mode: " );
					if (!lstInfo_cleared) {
						m_threadPool.clear_lstInfo();
						lstInfo_cleared = true;
						LOG4CPLUS_WARN(_logger, "thread pool data cleared by user cancel." );
					}					
				}
				//LOG4CPLUS_DEBUG(_logger, "TEST:" << clock()<< "info: " << m_threadPool.m_lstInfo.size());
				Sleep(10);
			}
			//LOG4CPLUS_DEBUG(_logger, " thread pool done");
			//threadPoolPtr = NULL;
            if (tryCnt >= MaxTryCnt)
            {
                LOG4CPLUS_WARN(_logger, "获取图片数据超时：" << frameIndex);
                return false;
            }
			if (CfgPara::GetInstance()->m_isCollectCancel) {
				m_processInfoVec.clear();
				LOG4CPLUS_WARN(_logger, "processAcquireFrameData m_processInfoVec clear after user cancel." );
				return false;
			}

			if (m_OneAcqTotalStep == 1)
			{
				CreateDirectory(stringToWstring(datafile + "/../octa").c_str(), NULL);
				CreateDirectory(stringToWstring(datafile + "/../denoising").c_str(), NULL);
				bool isDenoising = false;
				if (m_strScanMode == "3D" && (bScanRepeat ==1 || bScanRepeat ==3))
				{
					isDenoising = true;
				}
				acquirePrcsrApi->ProcessOCTAEnd(datafile + "/..", isOCTA(bScanRepeat), isAlign, isDenoising, false);
			}
			else
			{
				CreateDirectory(stringToWstring(datafile + "/../../octa").c_str(), NULL);
				acquirePrcsrApi->ProcessOCTAEnd(datafile + "/../..", isOCTA(bScanRepeat), isAlign,false,false);
			}

		
			if ((m_logFlag & 0x2) != 0)
			{
				ofstream logger("../log/timing.log", ofstream::app);
				clock_t end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time Controller::processAcquireFrameData: " << end - start << "ms" << std::endl;
				logger.close();
			}
#if ONLY_TWO_SYSTEM
            m_mqSend->Send(MqMsg::CmdString + "/" + CMDID_DATA_ACQUIRE +"/end");
#endif
            if (hThreadOneByOneGetData != NULL)
            {
                WaitForSingleObject(hThreadOneByOneGetData, INFINITE);
            }
			LOG4CPLUS_TRACE(_logger, "End Controller::processAcquireFrameData");
        }
		if(!m_processInfoVec.empty()){
			acquirePrcsrApi->processEnfaceSMPre(acquirePrcsrApi->m_AcqStepTotal_EnfaceSM, acquirePrcsrApi->m_AcqStepNum_EnfaceSM);
			clock_t t1=clock();
			LOG4CPLUS_INFO(_logger,"process sm enface start");
			ThreadsPool::Manage<ProcessInfo, -1>  threadPoolEnface;//ProcessInfo, 20
			threadPoolEnface.Create(2);
			threadPoolEnface.RegProcessFun(Controller::AlgEnfaceSMProcessFunc, this);
			for (size_t i = 0; i < m_processInfoVec.size(); i++)
			{
				threadPoolEnface.push(m_processInfoVec.at(i));
			}
			while (threadPoolEnface.IsWork())
			{
				Sleep(1);
			}
			m_processInfoVec.clear();
			LOG4CPLUS_INFO(_logger, "process sm enface end:" << clock()-t1<<"ms");

			uint8_t* data = 0; int w = 0; int h = 0;
			acquirePrcsrApi->getEnfaceSM(&data, w, h);
			cv::Mat img(h, w, CV_8UC1, data);
			//cv::imwrite(m_fAcquireDataSet + "/../sm_before.tiff", img);
			cv::Mat adjedImg = adjustEnfacePic(img,3,cv::Size(200,100));
			cv::imwrite(m_fAcquireDataSet + "/../enface_sm.png", adjedImg);
			m_matEnfaceSM = adjedImg.clone();
			std::string bigEnfacePic;
			if (m_matEnfaceBig.empty()) {
				int eye_flag = CfgPara::GetInstance()->eyeFlag;
				if (eye_flag==1)
				{
					bigEnfacePic = m_fAcquireDataSet + "/../../enface_OS_0.tiff" ;
				}
				else
				{
					bigEnfacePic = m_fAcquireDataSet + "/../../enface_OD_0" + ".tiff";
				}
				m_matEnfaceBig = cv::imread(bigEnfacePic);
			}
			if (m_matEnfaceBig.empty()) {
				LOG4CPLUS_WARN(_logger, "Big enface empty for:"<< CfgPara::GetInstance()->SampleName.c_str()<<" "<< CfgPara::GetInstance()->SampleIndex);
				return true;
			}
			else {
				//locateSmallInLarge(const cv::Mat& largeImg, const cv::Mat& smallImg, cv::Point2d& topLeft)
				cv::Mat out;
				calculateAndMarkScanPosition(m_matEnfaceBig, m_matEnfaceSM, m_strScanMode, out);
			}
			
		}
        return true;
    }
    catch (std::exception & ex)
    {
        LOG4CPLUS_ERROR(_logger, "processAcquireFrameData error!" << ex.what());
        return false;

    }

}

int Controller::calcCenterPointOfScanPic(ScanInfo& sm_enface, ScanInfo& current_scan, cv::Point2d& offset) {
	double scale_x = sm_enface.a_scan_num / sm_enface.x_range;
	double scale_y = sm_enface.b_scan_num / sm_enface.y_range;
	int x_dir = CfgPara::GetInstance()->iXDir;
	int y_dir = CfgPara::GetInstance()->iYDir;
	if (0) {
		int widget_size_x = 261;
		int widget_size_y = 261;
		int big_enface_x = 400;
		int big_enface_y = 400;
		offset.x = (current_scan.x_offset) * scale_x * x_dir / big_enface_x * widget_size_x;
		offset.y = (current_scan.y_offset) * scale_y * y_dir / big_enface_y * widget_size_y;
		//转换为控件比例
	}
	offset.x = (current_scan.x_offset) * scale_x * x_dir;
	offset.y = (current_scan.y_offset) * scale_y * y_dir;
	//if (current_scan.scan_mode == "single") {
	//	offset.y = (current_scan.y_offset) * scale_y;
	//}
	//else {
	//	offset.y = (current_scan.y_range / 2 + current_scan.y_offset) * scale_y;
	//}
	return 0;
}

void Controller::calculateAndMarkScanPosition(const cv::Mat& enfaceBig, const cv::Mat& enfaceSm, std::string& scanMode, cv::Mat& outputImg) {
	if (enfaceBig.empty() || enfaceSm.empty()) {
		std::cerr << "Error: Input images are empty!" << std::endl;
		return;
	}

	CfgPara* octSettinfo = CfgPara::GetInstance();
	if (octSettinfo == nullptr) {
		std::cerr << "Error: Failed to get configuration instance!" << std::endl;
		return;
	}

	//ScanInfo big_enface_info = { 17,17,
	//	octSettinfo->fXOffsetVCfg,octSettinfo->fYOffsetVCfg,
	//	400,400,
	//	"BIG_ENFACE" };
	ScanInfo sm_enface_info = {
		octSettinfo->smEnface_fXRangeV,octSettinfo->smEnface_fYRangeV,
		octSettinfo->smEnface_fXOffsetV,octSettinfo->smEnface_fYOffsetV,
		200,100,
		"SM_ENFACE"};
	ScanInfo current_scan_info = {
		octSettinfo->fXRangeV,octSettinfo->fYRangeV,
		octSettinfo->fXOffsetV- octSettinfo->fXOffsetVCfg,octSettinfo->fYOffsetV- octSettinfo->fYOffsetVCfg,
		octSettinfo->uiNumAscan,octSettinfo->uiNumBscan,
		octSettinfo->scan_mode
		};

	double unkonwn_pos = 100000.0;
	cv::Point2d smCenter2BigCenter = {-1,-1};
	cv::Point2d center_point_scan_pic={ -1,-1 };
	cv::Point2d offset_final= { unkonwn_pos,unkonwn_pos };

	double degree;
	double similarValue;
	degree = static_cast<double>(octSettinfo->m_angle);
	calcCenterPointOfScanPic(sm_enface_info, current_scan_info, center_point_scan_pic);
	int ret = calcOffsetFromSMCenter2BigCenter(m_matEnfaceBig, m_matEnfaceSM, smCenter2BigCenter, degree, similarValue);
	if (ret!=0) {
		//if (CfgPara::GetInstance()->isEnfaceMatchResultVerify()) {
			CfgPara::GetInstance()->m_scanPicOffsetInfo.clear();
			offset_final.x = center_point_scan_pic.x ;
			offset_final.y = center_point_scan_pic.y ;
			CfgPara::GetInstance()->m_scanPicOffsetInfo.push_back(offset_final.x);
			CfgPara::GetInstance()->m_scanPicOffsetInfo.push_back(offset_final.y);
			CfgPara::GetInstance()->m_scanPicOffsetInfo.push_back(degree);
		//}
		LOG4CPLUS_INFO(_logger, "scan center with big enface scale x,y:" << center_point_scan_pic.x << "," << center_point_scan_pic.y);
		LOG4CPLUS_INFO(_logger, "Warning:sm enface and big enface match fail,similar value: " << similarValue);
		return;
	}	
	
	
	offset_final.x = center_point_scan_pic.x + smCenter2BigCenter.x;
	offset_final.y = center_point_scan_pic.y + smCenter2BigCenter.y;

	CfgPara::GetInstance()->m_scanPicOffsetInfo.clear();
	CfgPara::GetInstance()->m_scanPicOffsetInfo.push_back(offset_final.x);
	CfgPara::GetInstance()->m_scanPicOffsetInfo.push_back(offset_final.y);
	CfgPara::GetInstance()->m_scanPicOffsetInfo.push_back(degree);
	
	LOG4CPLUS_INFO(_logger, "acquire info:" << CfgPara::GetInstance()->SampleName.c_str() << " index:" << CfgPara::GetInstance()->SampleIndex);
	LOG4CPLUS_INFO(_logger, "smCenter2BigCenter x,y,similarvalue:" << smCenter2BigCenter.x << "," << smCenter2BigCenter.y <<"," << similarValue);
	LOG4CPLUS_INFO(_logger, "scan center with big enface scale x,y:" << center_point_scan_pic.x << "," << center_point_scan_pic.y);
	LOG4CPLUS_INFO(_logger, "final offset x,y,angle:"<< offset_final.x <<","<< offset_final.y<<degree);
	
}

cv::Mat Controller::adjustEnfacePic(cv::Mat   projection,int resize_flag, cv::Size s)
{
	// 自适应调整对比度
	cv::Mat adjustedProjection_ori = projection.clone();
	cv::Mat adjustedProjection;
	if (resize_flag == 1) {
		cv::resize(adjustedProjection_ori, adjustedProjection, cv::Size(adjustedProjection_ori.rows, adjustedProjection_ori.rows));
	}
	else if (resize_flag == 2) {
		cv::resize(adjustedProjection_ori, adjustedProjection, cv::Size(adjustedProjection_ori.cols, adjustedProjection_ori.cols));
	}
	else if (resize_flag == 3) {
		cv::resize(adjustedProjection_ori, adjustedProjection, s);
	}
	else {
		adjustedProjection = adjustedProjection_ori;
	}
	

	double low_val, high_val;
	cv::Mat sorted;
	cv::sort(adjustedProjection.reshape(1, 1), sorted, cv::SORT_ASCENDING);
	int total = adjustedProjection.total();
	bool is_small = (adjustedProjection.rows * adjustedProjection.cols) < 30000;
	double low_p = is_small ? 0.000005 : 0.02; 
	double high_p = is_small ? 0.995 : 0.98;  

	int low_idx = std::max(0, static_cast<int>(low_p * total));
	int high_idx = std::min(total - 1, static_cast<int>(high_p * total));

	low_val = sorted.at<uchar>(0, low_idx);
	high_val = sorted.at<uchar>(0, high_idx);
	LOG4CPLUS_INFO(_logger, "resize_flag:" << resize_flag << " low_val:" << low_val << " high_val:" << high_val);

	// 线性拉伸到 [0, 255]
	cv::Mat stretched;
	adjustedProjection.convertTo(stretched, CV_32F);
	stretched = (stretched - low_val) * (255.0 / (high_val - low_val));
	cv::threshold(stretched, stretched, 0, 0, cv::THRESH_TOZERO);
	cv::threshold(stretched, stretched, 255, 255, cv::THRESH_TRUNC);
	stretched.convertTo(adjustedProjection, CV_8U);

	return adjustedProjection;
}

bool Controller::processAcquireEnfaceFrameData(std::string datafile, int AcqStepTotal , int AcqStepIndex , DataBuffer* buf , int index, bool OU)
{
	try
	{
		m_OneAcqTotalStep = AcqStepTotal;
		m_OneAcqIndex = AcqStepIndex;

		//如果外部buf为null，使用采集到的buf数据
		DataBuffer* processBuf = m_pBufAcquire;
		if (buf != NULL)
		{
			processBuf = buf;
		}

		//最大8个，降低cpu占用率
		ThreadsPool::Manage<ProcessInfo, -1>  m_threadPool;//ProcessInfo, 20

		m_enMode = octui::ACQUIRE;
		int aScan, bScan, bScanRepeat;
		std::string fileName;
		Trajectory* traj;

		initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, m_strScanMode);

		float a2, a3;
		//Sleep(100);
		acquirePrcsrApi->setDataPath(datafile);
		int MaxTryCnt = 4000;//MaxTryCnt*10  ms等待最长拍图实际，如果未等到，结束处理返回失败
		int tryCnt = 0;

		int OneBscanTotalRepeat = bScanRepeat * m_uiNumBscanAvgRepeat; //一个bscan 扫描的总次数
		int totalbScanNum = bScan * OneBscanTotalRepeat;


		//AScan 800 Bscan 400  size:4906     gpu:16G(5060TI)   8*20 最优
		int threadNum = 4;
		size_t gpu_free_size = 0;
		size_t gpu_total_size = 0;
		//cudaMemGetInfo(&gpu_free_size, &gpu_total_size);
		////17102864384 16G
		//if (gpu_total_size < 16000000000)
		//{
		//	threadNum = 4;
		//}
		clock_t end;
		m_threadPool.Create(threadNum);
		m_threadPool.RegProcessFun(Controller::AlgProcessFunc, this);
		clock_t start = clock();
		int  ProcessFramesSteps = 20;//40
		//ProcessFramesSteps=calcFrameStep();
		LOG4CPLUS_TRACE_METHOD(_logger, LOG4CPLUS_TEXT("process Acquire Data"));
		{
			CreateDirectory(stringToWstring(datafile + "/octa_mask_img").c_str(), NULL);
			acquirePrcsrApi->processOCTAPre(isOCTA(bScanRepeat),AcqStepTotal, AcqStepIndex);

			int frameIndex = 0;
			for (frameIndex = 0; frameIndex < totalbScanNum; frameIndex += ProcessFramesSteps)
			{
				tryCnt = 0;

				bool finishFlg = false;
				do
				{
					//处理数据帧数小于ProcessFramesSteps时，自动调节ProcessFramesSteps
					if ((frameIndex + ProcessFramesSteps) > totalbScanNum)
					{
						if (totalbScanNum % ProcessFramesSteps != 0)
						{
							ProcessFramesSteps = totalbScanNum % ProcessFramesSteps;
						}
					}

					if (!processBuf->Success())
					{
						tryCnt = MaxTryCnt;
						break;
					}

					//一次性处理ProcessFramesSteps帧
					if ((frameIndex + ProcessFramesSteps) <= processBuf->GetFramesNum())
					{
						ProcessInfo info;
						info.StartIndex = frameIndex;
						info.datafile = datafile;
						info.Step = ProcessFramesSteps;
						info.pBuf = processBuf;					
						m_threadPool.push(info);
						LOG4CPLUS_TRACE(_logger, " Thread indexframe:" << frameIndex << " step: " << ProcessFramesSteps);
						finishFlg = true;
					}
					else
					{
						tryCnt++;
						Sleep(10);
						//end = clock();
						//LOG4CPLUS_WARN(_logger, "11:" << end - start << "ms");
					}
				} while (tryCnt < MaxTryCnt && !finishFlg);

				if (tryCnt >= MaxTryCnt)
					break;
			}

			//等待所有处理线程都完成
			while (m_threadPool.IsWork())
			{
				Sleep(10);
				//end = clock();
				//LOG4CPLUS_WARN(_logger, "time Controller::processEnfaceAcquireFrameData before adj enface pic:" << end - start << "ms");

			}

			if (tryCnt >= MaxTryCnt)
			{
				LOG4CPLUS_WARN(_logger, "获取图片数据超时：" << frameIndex);
				return false;
			}
				//CreateDirectory(stringToWstring(datafile + "/../octa").c_str(), NULL);
			uint8_t* data=0; int w=0; int h=0;
			acquirePrcsrApi->getEnface(&data,w,h);

		
			cv::Mat img(h, w,CV_8UC1, data);
		//	{
		//		std::string enfaceStoreName = datafile + "/bg_before_" + std::to_string(index) + ".tiff";
		//		cv::imwrite(enfaceStoreName, img);
		//	}
			cv::Mat adjedImg= adjustEnfacePic(img);
			m_matEnfaceBig= adjedImg.clone();
			if (OU)
			{
				std::string enfaceStoreName = datafile + "/enface_OS_" + std::to_string(index) + ".tiff";
				cv::imwrite(enfaceStoreName, adjedImg);
			}
			else
			{
				std::string enfaceStoreName = datafile + "/enface_OD_" + std::to_string(index) + ".tiff";
				cv::imwrite(enfaceStoreName, adjedImg);
			}
			//std::string enfaceStoreName = datafile + "/enface_" + std::to_string(index) + ".tiff";
			//cv::imwrite(enfaceStoreName, adjedImg);

			if ((m_logFlag & 0x2) != 0)
			{
				ofstream logger("../log/timing.log", ofstream::app);
				clock_t end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time Controller::processEnfaceAcquireFrameData: " << end - start << "ms" << std::endl;
				logger.close();
			}
#if ONLY_TWO_SYSTEM
			m_mqSend->Send(MqMsg::CmdString + "/" + CMDID_DATA_ACQUIRE + "/end");
#endif
			if (hThreadOneByOneGetData != NULL)
			{
				WaitForSingleObject(hThreadOneByOneGetData, INFINITE);
			}
			LOG4CPLUS_TRACE(_logger, "End Controller::processAcquireFrameData");
		}
		return true;
	}
	catch (std::exception& ex)
	{
		LOG4CPLUS_ERROR(_logger, "processAcquireFrameData error!" << ex.what());
		return false;

	}

}



bool Controller::processAcquireSM_EnfaceFrameData(std::string datafile, int AcqStepTotal, int AcqStepIndex, DataBuffer* buf, int index, bool OU)
{
	try
	{
		m_OneAcqTotalStep = AcqStepTotal;
		m_OneAcqIndex = AcqStepIndex;

		//如果外部buf为null，使用采集到的buf数据
		DataBuffer* processBuf = m_pBufAcquire_EnfaceSM;
		if (buf != NULL)
		{
			processBuf = buf;
		}

		//最大8个，降低cpu占用率
	//	ThreadsPool::Manage<ProcessInfo, -1>  m_threadPool;//ProcessInfo, 20

		m_enMode = octui::ACQUIRE;
		int aScan, bScan, bScanRepeat;
		std::string fileName;
		Trajectory* traj;

		initGetSettingByModeAcquire(m_enMode, aScan, bScan, bScanRepeat, fileName, traj, m_strScanMode);

		float a2, a3;
		//Sleep(100);
		//acquirePrcsrApi->setDataPath(datafile);
		int MaxTryCnt = 4000;//MaxTryCnt*10  ms等待最长拍图实际，如果未等到，结束处理返回失败
		int tryCnt = 0;

		int OneBscanTotalRepeat = bScanRepeat * m_uiNumBscanAvgRepeat; //一个bscan 扫描的总次数
		int totalbScanNum = bScan * OneBscanTotalRepeat;
		acquirePrcsrApi->snapshot_enface_para(1);
		//AScan 800 Bscan 400  size:4906     gpu:16G(5060TI)   8*20 最优
		int threadNum = 4;
		//size_t gpu_free_size = 0;
		//size_t gpu_total_size = 0;
		//cudaMemGetInfo(&gpu_free_size, &gpu_total_size);
		////17102864384 16G
		//if (gpu_total_size < 16000000000)
		//{
		//	threadNum = 4;
		//	m_processInfo_thread_num=4;
		//}
		clock_t end;
		//m_threadPool.Create(threadNum);
		//m_threadPool.RegProcessFun(Controller::AlgProcessFunc, this);
		clock_t start = clock();
		int  ProcessFramesSteps = 20;
		//ProcessFramesSteps = calcFrameStep();
		LOG4CPLUS_TRACE_METHOD(_logger, LOG4CPLUS_TEXT("process Acquire Data"));
		{
			CreateDirectory(stringToWstring(datafile + "/octa_mask_img").c_str(), NULL);
			//acquirePrcsrApi->processOCTAPre(AcqStepTotal, AcqStepIndex);

			int frameIndex = 0;
			for (frameIndex = 0; frameIndex < totalbScanNum; frameIndex += ProcessFramesSteps)
			{
				tryCnt = 0;

				bool finishFlg = false;
				do
				{
					//处理数据帧数小于ProcessFramesSteps时，自动调节ProcessFramesSteps
					if ((frameIndex + ProcessFramesSteps) > totalbScanNum)
					{
						if (totalbScanNum % ProcessFramesSteps != 0)
						{
							ProcessFramesSteps = totalbScanNum % ProcessFramesSteps;
						}
					}

					if (!processBuf->Success())
					{
						tryCnt = MaxTryCnt;
						break;
					}

					//一次性处理ProcessFramesSteps帧
					if ((frameIndex + ProcessFramesSteps) <= processBuf->GetFramesNum())
					{
						ProcessInfo info;
						info.StartIndex = frameIndex;
						info.datafile = datafile;
						info.Step = ProcessFramesSteps;
						info.pBuf = processBuf;
						m_processInfoVec.push_back(info);
						//m_threadPool.push(info);
						LOG4CPLUS_TRACE(_logger, " Thread indexframe:" << frameIndex << " step: " << ProcessFramesSteps);
						finishFlg = true;
					}
					else
					{
						tryCnt++;
						Sleep(10);
						//end = clock();
						//LOG4CPLUS_WARN(_logger, "11:" << end - start << "ms");
					}
				} while (tryCnt < MaxTryCnt && !finishFlg);

				if (tryCnt >= MaxTryCnt)
					break;
			}

			////等待所有处理线程都完成
			//while (m_threadPool.IsWork())
			//{
			//	Sleep(10);
			//	//end = clock();
			//	//LOG4CPLUS_WARN(_logger, "time Controller::processEnfaceAcquireFrameData before adj enface pic:" << end - start << "ms");

			//}

			if (tryCnt >= MaxTryCnt)
			{
				LOG4CPLUS_WARN(_logger, "获取图片数据超时：" << frameIndex);
				return false;
			}
			////CreateDirectory(stringToWstring(datafile + "/../octa").c_str(), NULL);
			//uint8_t* data = 0; int w = 0; int h = 0;
			//acquirePrcsrApi->getEnface(&data, w, h);


			//cv::Mat img(h, w, CV_8UC1, data);
			//cv::Mat adjedImg = adjustEnfacePic(img);
			//if (OU)
			//{
			//	std::string enfaceStoreName = datafile + "/enface_OS_" + std::to_string(index) + ".tiff";
			//	cv::imwrite(enfaceStoreName, adjedImg);
			//}
			//else
			//{
			//	std::string enfaceStoreName = datafile + "/enface_OD_" + std::to_string(index) + ".tiff";
			//	cv::imwrite(enfaceStoreName, adjedImg);
			//}
			////std::string enfaceStoreName = datafile + "/enface_" + std::to_string(index) + ".tiff";
			////cv::imwrite(enfaceStoreName, adjedImg);

			if ((m_logFlag & 0x2) != 0)
			{
				ofstream logger("../log/timing.log", ofstream::app);
				clock_t end = clock();
				logger << __FUNCTION__ << "\t" << Util::currentDateTime() << "\t" << "time Controller::processEnfaceAcquireFrameData: " << end - start << "ms" << std::endl;
				logger.close();
			}
#if ONLY_TWO_SYSTEM
			m_mqSend->Send(MqMsg::CmdString + "/" + CMDID_DATA_ACQUIRE + "/end");
#endif
			if (hThreadOneByOneGetData != NULL)
			{
				WaitForSingleObject(hThreadOneByOneGetData, INFINITE);
			}
			LOG4CPLUS_TRACE(_logger, "End Controller::processAcquireFrameData");
		}
		return true;
	}
	catch (std::exception& ex)
	{
		LOG4CPLUS_ERROR(_logger, "processAcquireFrameData error!" << ex.what());
		return false;

	}
}


bool Controller::processAcquireFrameData()
{
	bool re = acquirePrcsrApi->processFrameData(&(this->m_vData[0]), "acquire");
	std::cout<<"clear the stored data"<<std::endl;
	this->dealloc_mVData();
	return re;
}

// return the raw data, which needed to be shown as spectrum in the third page of the UI
std::vector<unsigned short> Controller::getSpectrum()
{
	return m_vData;
}

void Controller::dealloc_mVData()
{
	this->m_vData.swap(std::vector<uint16_t>());
}



void Controller::set_save_flag(uInt32 flag)
{
	this->save_flag = flag;
}

void Controller::setDaqApi()
{
	this->m_daqApi->setDaqCalibration(m_uiNumPixel, m_iBackgroundAScan, 1, 1, 1, m_fExposureTime, m_uiPackageSize);
}

void Controller::releaseDaqApi()
{
		delete m_daqApi; m_daqApi = NULL;
}

void Controller::setlogflag(uInt32 flag)
{ 
	this->m_logFlag = flag; 
	m_AwgTrig->SetLogFlag(flag);
	m_pTtrajApi->SaveFlag(flag);
	previewPrcsrApi->SetLogFlag(flag);
}


void Controller::SetFileData_mVData(std::string fname)
{
	this->m_vData.swap(std::vector<uint16_t>());
	Util::readBin2Vec(this->m_vData, fname);
}

void Controller::SetFileData_mVBg(std::string fname)
{
	this->m_vBg.swap(std::vector<uint16_t>());
	Util::readBin2Vec(this->m_vBg, fname);
}
bool Controller::isTrajTaskDone(long long *TrajNum)
{
	return m_AwgTrig->isTrajTaskDone(TrajNum);
}
void Controller::InitTrajTaskDone()
{
	m_AwgTrig->InitTrajTaskDone();
}

//等待以前抓取图片处理现场结束
void   Controller::waitPreviewProcessFinish()
{
	//线程 hThreadPreviewProBcgr  中启动 m_hThreadPreviewGetData线程

	//1
	if (m_hThreadPreviewGetData)
	{
		WaitForSingleObject(m_hThreadPreviewGetData, INFINITE);
	}
	//2
	if (hThreadPreviewProBcgr)
	{
		WaitForSingleObject(hThreadPreviewProBcgr, INFINITE);
	}
	//3
	//再次获取一下在1步介绍后，2步启动的线程
	if (m_hThreadPreviewGetData)
	{
		WaitForSingleObject(m_hThreadPreviewGetData, INFINITE);
	}
	if (hThreadPreviewProBcgr)
	{
		WaitForSingleObject(hThreadPreviewProBcgr, INFINITE);
	}
	hThreadPreviewProBcgr = NULL;
	m_hThreadPreviewGetData = NULL;
}

//10 开始 preview
//20 重置DAQ 配置
int Controller::initiate(int type = 0)
{
	if (type == 10)
	{
		waitPreviewProcessFinish();
		PreviewProIndex = 0;
	}
	else if (type == 20)
	{ 
		m_daqApi->ResetAcquisition();
	}
	return 0;
}

void Controller::setDataCallBack(pDataCallBack  func)
{
	previewPrcsrApi->setDataCallBack(func);
}
void Controller::regGetEyesBlinkState(pFuncGetState func)
{
	m_getEyesBlinkState = func;
}

void Controller::regGetRobotFocusState(pFuncGetState func)
{
	m_getRobotFocusState = func;
}

void Controller::SetPolar(int flag, int iInnerNum, int iOuterNum, int iDir, int  iScaling)
{
	PolarInfo info;
	info.PolarFalg = flag;
	info.PolarInnerNum = iInnerNum;
	info.PolarOuterNum = iOuterNum;
	info.Dir = iDir;
	info.Scaling = iScaling;
	previewPrcsrApi->SetPolar(info);
}

void Controller::setRawDataCallBack(pDataCallBack  func)
{
	m_pRawCallBackFunc = func;
}

unsigned char * Controller::PolarProcess(void * pData, int iWidth, int iHeigh, int &iReWidth, int &iReHeigh)
{
	return previewPrcsrApi->PolarProcess(pData, iWidth, iHeigh, iReWidth, iReHeigh);
}


int Controller::PolarProcess(PolarInfo info)
{
	return previewPrcsrApi->SetPolar(info);
}


int Controller::GetClockWhenAcqMove(long& begin, long& end)
{
	begin = m_BegClockWhenAcqMove;
	end = m_EndClockWhenAcqMove;
	return 0;
}

int Controller::RefreshIni(int flag)
{
    if (flag == 0x100)
    {
        //TiXmlDocument doc;
        //doc.LoadFile(m_cfgIniFile.c_str());
        //m_cfgIni->grayLevel = doc.GetNodeChildValueDouble("Config/DataProcess/grayLevel/Data");

        //m_cfgIni->contrastA = doc.GetNodeChildValueInt("Config/DataProcess/contrastA/Data");
        //m_cfgIni->contrastB = doc.GetNodeChildValueInt("Config/DataProcess/contrastB/Data");


        //m_cfgIni->dispA2 = doc.GetNodeChildValueDouble("Config/DataProcess/dispA2/Data");
        //m_cfgIni->dispA3 = doc.GetNodeChildValueDouble("Config/DataProcess/dispA3/Data");


        int prevFreq = 1;
        bool reslice = false;
        int iPreviewAScanBatch = 20;
        //int iPreviewAScan = 800;

        //int iBackgroundAScan = 1000;
        //int iFundusViewAScan = 200;

        string strBin = m_cfgIni->fpreviewxz + ".bin";
        string str = "preview";
        setPrcssrCalibration(1, iPreviewAScanBatch, prevFreq, reslice,
			m_cfgIni->uiNumAscan, 2, m_cfgIni->uiNumBscanAvg, m_cfgIni->uiNumPixel,
            m_cfgIni->cameraStartPixel, m_cfgIni->cameraEndPixel, m_cfgIni->uiNumPixel, m_cfgIni->uiNumBcgrFrame,
            m_cfgIni->startPixel, m_cfgIni->endPixel, m_cfgIni->grayLevel, m_cfgIni->interpLinear,
            dispModeGS, dispFrame, dispTests, m_cfgIni->dispA2, m_cfgIni->dispA3, m_cfgIni->fnamePhase, strBin, str,
            m_cfgIni->contrastA, m_cfgIni->contrastB, scan_mode,
            m_cfgIni->crop_percent, m_cfgIni->median_filter_size, 30, 0.2,
            m_cfgIni->h_cutting_num, m_cfgIni->t_cutting_num);


        str = "acquire";
        setPrcssrCalibration(m_cfgIni->batchFrames, m_cfgIni->batchAscans, prevFreq, reslice,
            m_cfgIni->uiNumAscan, m_cfgIni->uiNumBscan, m_cfgIni->uiNumBscanAvg, m_cfgIni->uiNumPixel,
            m_cfgIni->cameraStartPixel, m_cfgIni->cameraEndPixel, m_cfgIni->uiNumPixel, m_cfgIni->uiNumBcgrFrame,
            m_cfgIni->startPixel, m_cfgIni->endPixel, m_cfgIni->grayLevel, m_cfgIni->interpLinear, dispModeGS,
            dispFrame, dispTests, m_cfgIni->dispA2, m_cfgIni->dispA3, m_cfgIni->fnamePhase, strBin, str,
            m_cfgIni->contrastA, m_cfgIni->contrastB, scan_mode, m_cfgIni->crop_percent,
            m_cfgIni->median_filter_size, 30, 0.2,
            m_cfgIni->h_cutting_num, m_cfgIni->t_cutting_num);
    }
    //else if (flag == 0x0)
    //{
    //    LoadConfingFile("");
    //}
    return 0;
}

int Controller::SaveDataToFile(std::string filePath, int flag)
{
	return acquirePrcsrApi->SaveDataToFile(filePath, flag);
}


void Controller::setCircleScanPattern()
{
	setCircleScanPattern(m_cfgIni->uiAc, m_cfgIni->uiBc, m_cfgIni->fRi, m_cfgIni->fRo, m_cfgIni->fXc, m_cfgIni->fYc, m_cfgIni->fPc, m_cfgIni->uiNs, m_cfgIni->fRScatter);
}


void Controller::ResetGraylevel()
{
	std::string strType = "preview";
	setPrcssrCalibration(m_cfgIni->batchFrames, m_cfgIni->batchAscans, m_cfgIni->prevFreq, m_cfgIni->reslice,
		m_cfgIni->iPreviewAScan, 2, m_cfgIni->uiNumBscanAvg,
		m_cfgIni->uiNumPixel, m_cfgIni->cameraStartPixel, m_cfgIni->cameraEndPixel,
		m_cfgIni->uiNumPixel, m_cfgIni->uiNumBcgrFrame,
		m_cfgIni->startPixel, m_cfgIni->endPixel, m_cfgIni->grayLevel, m_cfgIni->interpLinear,
		dispModeGS, dispFrame, m_cfgIni->dispTests, m_cfgIni->dispA2, m_cfgIni->dispA3,
		m_cfgIni->fnamePhase, m_cfgIni->fpreviewxz + ".bin", strType,
		m_cfgIni->contrastA, m_cfgIni->contrastB, m_cfgIni->scan_mode,
		m_cfgIni->crop_percent, m_cfgIni->median_filter_size,
		m_cfgIni->bg_noise, m_cfgIni->bg_mask_correct, m_cfgIni->h_cutting_num, m_cfgIni->t_cutting_num);

	////add by Tao 01/08/2017
	//setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, uiNumAscan, uiNumBscan, uiNumBscanAvg, numUsedPixels, cameraStartPixel, cameraEndPixel, uiNumPixel, uiNumBcgrFrame,
	//	startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, dispTests, dispA2, dispA3,
	//	fnamePhase, fbackground + ".bin", fpreviewxz + ".bin", "acquire", contrastA, contrastB, scan_mode, crop_percent, median_filter_size, bg_noise, bg_mask_correct,
	//	h_cutting_num, t_cutting_num);
	strType = "acquire";
	setPrcssrCalibration(m_cfgIni->batchFrames, m_cfgIni->batchAscans, m_cfgIni->prevFreq, m_cfgIni->reslice,
		m_cfgIni->iPreviewAScan, m_cfgIni->uiNumBscan, m_cfgIni->uiNumBscanAvg,
		m_cfgIni->uiNumPixel, m_cfgIni->cameraStartPixel, m_cfgIni->cameraEndPixel,
		m_cfgIni->uiNumPixel, m_cfgIni->uiNumBcgrFrame,
		m_cfgIni->startPixel, m_cfgIni->endPixel, m_cfgIni->grayLevel, m_cfgIni->interpLinear,
		dispModeGS, dispFrame, m_cfgIni->dispTests, m_cfgIni->dispA2, m_cfgIni->dispA3,
		m_cfgIni->fnamePhase, m_cfgIni->fpreviewxz + ".bin", strType,
		m_cfgIni->contrastA, m_cfgIni->contrastB, m_cfgIni->scan_mode,
		m_cfgIni->crop_percent, m_cfgIni->median_filter_size,
		m_cfgIni->bg_noise, m_cfgIni->bg_mask_correct, m_cfgIni->h_cutting_num, m_cfgIni->t_cutting_num);
}
void Controller::ChangeCfg(int flag)
{
	m_cfgIni->iBackgroundAScan = m_cfgIni->uiNumAscan;
	m_cfgIni->iPreviewAScan = m_cfgIni->uiNumAscan;

	m_cfgIni->fnamePhase = "../calibration/" + std::to_string(m_cfgIni->uiNumPixel) + "_calibration_file.txt";

	setlogflag(m_cfgIni->m_log);
	//controller = gcnew ControllerWrapper::ControllerAccess();
	setScanPattern(m_cfgIni->fXRangeV, m_cfgIni->fYRangeV, m_cfgIni->fXOffsetV, m_cfgIni->fYOffsetV, 
		m_cfgIni->uiNumPixel, m_cfgIni->uiNumAscan, m_cfgIni->uiNumBscan, m_cfgIni->uiNumBcgrFrame, 
		m_cfgIni->uiNumBscanRepeat, m_cfgIni->uiNumBscanAvg, m_cfgIni->fExposureTime, 0);

	setTrajectoryCalibration(m_cfgIni->fXMaxV, m_cfgIni->fYMaxV, m_cfgIni->fXScaleVM, m_cfgIni->fYScaleVM, 
		m_cfgIni->uiUpdateRate, m_cfgIni->fWaveEffi, m_cfgIni->sPhyChannel, m_cfgIni->fExposureTime, 
		m_cfgIni->iPreviewAScan, m_cfgIni->iBackgroundAScan, m_cfgIni->iFundusViewAScan, m_cfgIni->fFundusXOffsetV, m_cfgIni->fFundusYOffsetV);

	std::string m_current_acquired_img_file = "";
	setControllerCalibration(m_cfgIni->uiNumPixel, m_cfgIni->uiNumAscan, m_cfgIni->uiNumBscan, 
		m_cfgIni->uiNumBcgrFrame, m_cfgIni->uiNumBscanRepeat, m_cfgIni->uiNumBscanAvg, m_cfgIni->iPreviewAScan,
		m_cfgIni->iBackgroundAScan, m_cfgIni->iFundusViewAScan, m_cfgIni->fbackground, m_cfgIni->fpreviewxz,
		m_cfgIni->fpreviewyz, m_current_acquired_img_file, m_cfgIni->fFundusDataSet);


	setDacCalibration(m_cfgIni->fXMaxV, m_cfgIni->fYMaxV, m_cfgIni->fXScaleVM, m_cfgIni->fYScaleVM, 
		m_cfgIni->sXChanName, m_cfgIni->sYChanName, m_cfgIni->sSwitchChanName, m_cfgIni->bExterClked, m_cfgIni->sExterClkChanName, m_cfgIni->uiUpdateRate,
		m_cfgIni->fExposureTime, 0, 0, 0);


	//circle scan 20210920
	setCircleScanPattern(m_cfgIni->uiAc, m_cfgIni->uiBc, m_cfgIni->fRi, m_cfgIni->fRo, m_cfgIni->fXc, m_cfgIni->fYc, m_cfgIni->fPc, m_cfgIni->uiNs, m_cfgIni->fRScatter);



	std::string strType = "preview";
	setPrcssrCalibration(m_cfgIni->batchFrames, m_cfgIni->batchAscans, m_cfgIni->prevFreq, m_cfgIni->reslice,
		m_cfgIni->iPreviewAScan, 2, m_cfgIni->uiNumBscanAvg,
		m_cfgIni->uiNumPixel, m_cfgIni->cameraStartPixel, m_cfgIni->cameraEndPixel,
		m_cfgIni->uiNumPixel, m_cfgIni->uiNumBcgrFrame,
		m_cfgIni->startPixel, m_cfgIni->endPixel, m_cfgIni->grayLevel, m_cfgIni->interpLinear,
		dispModeGS, dispFrame, m_cfgIni->dispTests, m_cfgIni->dispA2, m_cfgIni->dispA3,
		m_cfgIni->fnamePhase, m_cfgIni->fpreviewxz + ".bin", strType,
		m_cfgIni->contrastA, m_cfgIni->contrastB, m_cfgIni->scan_mode,
		m_cfgIni->crop_percent, m_cfgIni->median_filter_size,
		m_cfgIni->bg_noise, m_cfgIni->bg_mask_correct, m_cfgIni->h_cutting_num, m_cfgIni->t_cutting_num);

	////add by Tao 01/08/2017
	//setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, uiNumAscan, uiNumBscan, uiNumBscanAvg, numUsedPixels, cameraStartPixel, cameraEndPixel, uiNumPixel, uiNumBcgrFrame,
	//	startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, dispTests, dispA2, dispA3,
	//	fnamePhase, fbackground + ".bin", fpreviewxz + ".bin", "acquire", contrastA, contrastB, scan_mode, crop_percent, median_filter_size, bg_noise, bg_mask_correct,
	//	h_cutting_num, t_cutting_num);
	strType = "acquire";
	setPrcssrCalibration(m_cfgIni->batchFrames, m_cfgIni->batchAscans, m_cfgIni->prevFreq, m_cfgIni->reslice,
		m_cfgIni->iPreviewAScan, m_cfgIni->uiNumBscan, m_cfgIni->uiNumBscanAvg,
		m_cfgIni->uiNumPixel, m_cfgIni->cameraStartPixel, m_cfgIni->cameraEndPixel,
		m_cfgIni->uiNumPixel, m_cfgIni->uiNumBcgrFrame,
		m_cfgIni->startPixel, m_cfgIni->endPixel, m_cfgIni->grayLevel, m_cfgIni->interpLinear,
		dispModeGS, dispFrame, m_cfgIni->dispTests, m_cfgIni->dispA2, m_cfgIni->dispA3,
		m_cfgIni->fnamePhase, m_cfgIni->fpreviewxz + ".bin", strType,
		m_cfgIni->contrastA, m_cfgIni->contrastB, m_cfgIni->scan_mode,
		m_cfgIni->crop_percent, m_cfgIni->median_filter_size,
		m_cfgIni->bg_noise, m_cfgIni->bg_mask_correct, m_cfgIni->h_cutting_num, m_cfgIni->t_cutting_num);

		initTrajectory(0);
		initNIDacCard(0);
		SetPolar(0, 50, 50, 1, 100);
		setDir(m_cfgIni->iXDir,m_cfgIni->iYDir);

		acquirePrcsrApi->setOCTImgCorrection(CfgPara::GetInstance()->IsOCTImgCorrection, CfgPara::GetInstance()->OCTImgCorrectionPara);

}


bool Controller::getConnectPreview(int flag, octui::WorkingModel_e mode, const std::string scan_mode)
{
	clock_t  pre = clock();
	//CTR_LOGGER_TRACE << __FUNCTION__ << "\t\tgetting preview xz start --------------------------------------";
	if (m_daqApi == nullptr)
	{
		return false;
	}
	static int aScan = 0, bScan=1, bScanRepeat=1;
	static std::string fileName;
	//捕获数据
	if (flag == 0)
	{

		Trajectory* traj;
		//初始化，并进行一次采集。
		initGetSettingByMode(mode, aScan, bScan, bScanRepeat, fileName, traj, scan_mode);
		m_AwgTrig->setTrajectory(traj, mode);
		m_daqApi->setAcquireMode(mode);
		//SDOCT 不是 包采集方式，uiPackageSize 设置为0
		m_daqApi->setDaqCalibration(m_uiNumPixel, aScan, bScan, bScanRepeat, m_uiNumBscanAvgRepeat, m_fExposureTime, 0);//m_uiPackageSize = aScan
		m_daqApi->startDataAcquire();
		m_AwgTrig->triggerTrajectory();
		m_daqApi->copyData(*m_pBuf);
		m_daqApi->stopDataAcquire();
	}
	else if (flag == 1)
	{
		m_daqApi->startDataAcquire();
		m_AwgTrig->triggerStart();
		m_daqApi->copyData(*m_pBuf);
		m_daqApi->stopDataAcquire();
	}
	//std::string fYZName = "";
	//固定获取1张图片
	m_strScanMode = scan_mode;
	bool re = previewPrcsrApi->processOCTAPre(false);
	re = previewPrcsrApi->processFrameDataOCTA(0, bScan, fileName, "preview_" + m_strScanMode, (int16_t*)m_pBuf->GetOriginalDataPoint());
	re = previewPrcsrApi->ProcessOCTAEnd("",false, false,false,false);
	if (m_pRawCallBackFunc != nullptr) {
		m_pRawCallBackFunc(m_pBuf->GetOriginalDataPoint(), 0, m_uiNumPixel, 1);
	}
	//std::cout << " getOneConnectPreivew  clock:   " << clock() - pre << std::endl;
	return true;
}



bool Controller::getOneConnectPreivew(int flag)
{
	return getConnectPreview(flag, octui::PREVIEWXZ, "single");
}

bool Controller::isOCTA(int bScanRepeat)
{
	if ((bScanRepeat == 3) && (m_strScanMode == "3D"))
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool Controller::getEnfaceAcqData(uint8_t** data, int& w, int& h){
	acquirePrcsrApi->getEnface(data,w,h);
	return true;
}