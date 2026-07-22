#ifndef CONTROLLER_h
#define CONTROLLER_h

//*****************************************************************************************
// This class is used as central controller which call the DAC, DAQ, DataProcessor
//	and called by UI
//*****************************************************************************************

#ifdef CONTROLLERAPIDLL_EXPORTS
#define CONTROLLERAPIDLL __declspec(dllexport) 
#else
#define CONTROLLERAPIDLL __declspec(dllimport) 
#endif

//DAQ 数据采集通道数
const int  DAQ_DATA_CHANNELS = 1;
typedef unsigned long      uInt32;

#include <windows.h>
#include "../common/common.h"
#include "Util.h"
#include <map>
#include "../common/DataBuffer.h"
#include "opencv2/opencv.hpp"
#include <shared_mutex>
#include <atomic>
#include <chrono>
#include <algorithm>
// 

typedef __int64            int64;
typedef unsigned char uchar;

class TrajectoryApi;
class Trajectory;
class DacCalibration;
class ProcessorApi;

class DataAcquisitionApi;
class AwgTrigApi;
class ZeroMq;
class Parameters;
class robotic;
#include "../Common/Pubh/CfgPara.h"
using namespace std;
typedef void(__stdcall *pDataCallBack)(void * pData, int iLen, int iWidth, int iHeigh);
typedef int (__stdcall * pFuncGetState)();
typedef int(__stdcall* pFuncGetStatePara)(int);
#ifndef  uint16_t
#define uint16_t unsigned short
#endif // ! uint16_t


#define ONLY_TWO_SYSTEM 0

#ifndef ACQ_ENFACE_BIG
#define ACQ_ENFACE_BIG "ACQ_ENFACE_BIG"
#endif 

#ifndef ACQ_ENFACE_SM
#define ACQ_ENFACE_SM "ACQ_ENFACE_SM"
#endif 

namespace octui
{
	enum WorkingModel_e
	{
		IDLE = 0,
		BACKGROUND,
		ACQUIRE,
		PREVIEW,
		PREVIEWXZ,
		PREVIEWYZ,
		FUNDUS_VIEW,
		PREVIEW_STOP,//结束预览
	};
}



struct ProcessInfo
{
	int  StartIndex;
	int Step;
	string datafile;
	DataBuffer* pBuf;

};

/*!
 * @brief This class is used as central controller which call the DAC, DAQ, DataProcessor and called by UI
 */

class CONTROLLERAPIDLL Controller
{
private:
	TrajectoryApi* m_pTtrajApi;

	Trajectory* m_pAcqTraj;			//!< pointer of acquire trajectory
    Trajectory* m_pPrevTrajXZ;		//!< pointer of XZ preview trajectory
	Trajectory* m_pPrevTrajYZ;		//!< pointer of YZ preview trajectory
    Trajectory* m_pFundusTraj;		//!< pointer of fundus view trajectory
	Trajectory* m_pBackgroundTraj;	//!< pointer of background trajectory
	Trajectory* m_pAcqEnfaceBIGTraj=NULL;
	Trajectory* m_pAcqEnfaceSMTraj = NULL;
	//add by Tao 01/04/2017 to add the cross and single line acquire
	Trajectory* m_pCrossAcqTraj;
	Trajectory* m_pSingleAcqTraj;
	Trajectory* m_pGridAcqTraj;
	Trajectory* m_pEnfaceBigAcqTraj;
	Trajectory* m_pEnfaceSMAcqTraj;

	//add by tao 08/21/2017
	Trajectory* m_pPrevTraj;

	//cslong  Circle 
	Trajectory* m_pCircleAcqTraj;
	Trajectory* m_pCirclePrevTraj;
	Trajectory* m_pSpiralAcqTraj;
	Trajectory* m_pSpiralPrevTraj;

	//scatter scanning
	Trajectory* m_pScatterAcqTraj;

	DacCalibration* m_pDacCali;		

	ProcessorApi* previewPrcsrApi;	//!< pointer of ProcessorApi, used to process preview data
	ProcessorApi* acquirePrcsrApi;	//!< pointer of ProcessorApi, used to process acquire data

	

	Parameters     * m_processPara;
	robotic       * m_robotic;

	int PreviewProIndex;  //多线程处理index


	int batchAscansPre = 0;

	int umAscansPerBscanPre = 0;
	int numBScansPre = 0;
	int avgBscanPre = 0;


	//cslong 
	uInt_32  m_uiAc;// Ascan
	uInt_32  m_uiBc;//Bscan 
	float  m_fRi;//Inner Circle Radius
	float  m_fRo;//Outer Circle Radius
	float  m_fXc;//X of center
	float  m_fYc;//Y of center
	float  m_fPc; //0~2*pi
	float m_uiNs;


	//EOCT 增加
	uInt_32 m_uiLength;


    string scan_mode;
    //色散模式
	bool dispModeGS = false;
    bool interpLinear;
	int dispFrame = 1;
	int dispTests;

	uInt_32 m_uiNumPixel;			//!< number of pixel
	long long m_uiNumAscan;			//!< number of A scan in acquire mode
	uInt_32 m_uiNumBscan;			//!< number of B scan in acquire mode
	uInt_32 m_uiNumBscanRepeat;     //!< number of B scan repeat in acquire mode
	uInt_32 m_uiPackageSize;

	// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
	uInt_32 m_numUsedPixels;
	uInt_32 m_cameraStartPixel;
	uInt_32 m_cameraEndPixel;

	uInt_32 m_uiNumBscanAvgRepeat;
	float m_fExposureTime;

	int m_iPreviewAScan;			//!< number of A scan in preview mode
	int m_iBackgroundAScan;			//!< number of A scan in get background data mode
	int m_iFundusViewAScan;

	//specify when to save the raw image data or not: true:save: false:not save
	uInt32 save_flag;

	std::string m_fAcquireDataSet;	//!< file to save acquire data set
	std::string m_fFundusDataSet;	//!< file to save fundus view data set
	std::string m_fbackground;		//!< file to save background data
	std::string m_fpreviewxz;		//!< file to save preview XZ
	std::string m_fpreviewyz;		//!< file to save preview YZ
	std::string m_fpreview;
	std::vector<unsigned short> m_vData;
	std::vector<unsigned short> m_vBg;
	
	cv::Mat m_matEnfaceSM;

	//当前实际运行的值
	uInt_32 m_aScanCur, m_bScanCur, m_bScanRepeatCur;

	//多包（帧）的对数据进行处理
	std::map<int , std::vector<unsigned short>> m_mapData;

	//Usb       SD
	//Acqiris
	//ATS7371
	string m_DaqBoardType; 
	//acquire  专用 ，提升效率
	DataBuffer *m_pBufAcquire;//获取到的数据
	DataBuffer* m_pBufAcquire_EnfaceSM;//获取到的数据
	DataBuffer *m_pBuf;//获取到的数据
	std::vector<ProcessInfo> m_processInfoVec;
	int m_processInfo_thread_num=0;
	DataBuffer **m_aBufFifo;
	int m_OneAcqTotalStep=1;
	int m_OneAcqIndex=1;

	HANDLE m_hThreadPreviewGetData; //拍照获取图片的线程
	HANDLE hThreadPreviewProBcgr;//
	HANDLE hThreadOneByOneGetData;//抓取图像的，拍图线程 oneByOne模式
	int64   m_dwPara2[2];
	std::vector<unsigned short> m_vDataFream;//

	int returnValue;
	//int runExpCheck(std::exception e);
	void runRetValCheck(bool re, string job);
	//void initGetSettingByMode(octui::WorkingModel_e mode, int& aScan, int& bScan, int& bScanRepeat, std::string& fileName, Trajectory*& traj);
	//Override for acquire different-mode data: 3D, cross, single
	void initGetSettingByMode(octui::WorkingModel_e mode, int& aScan, int& bScan, int& bScanRepeat, std::string& fileName, Trajectory*& traj, std::string scan_mode);
	void initGetSettingByModeAcquire(octui::WorkingModel_e mode, int & aScan, int & bScan, int & bScanRepeat, std::string & fileName, Trajectory *& traj, std::string scan_mode);
	void initByModeAcquire(int aScan, int bScan, int bScanRepeat);
	void initByModeAcquireEnfaceSM(int aScan, int bScan, int bScanRepeat);
	void calculateAndMarkScanPosition(const cv::Mat& enfaceBigImg, const cv::Mat& enfaceSmImg, std::string& scanMode, cv::Mat& outputImg);
	int calcCenterPointOfScanPic(ScanInfo& sm_enface, ScanInfo& current_scan, cv::Point2d& offset);
	void dealloc_mVData();

	pDataCallBack m_pRawCallBackFunc=nullptr;

    CfgPara  *m_cfgIni;
    string m_cfgIniFile;

	long m_BegClockWhenAcqMove = 0;
	long m_EndClockWhenAcqMove = 0;

	//0:正常  1:眨眼   
	pFuncGetState  m_getEyesBlinkState=nullptr;
	pFuncGetState  m_getRobotFocusState = nullptr;


	mutable std::shared_mutex m_sweepInfoMutex;   
	std::atomic<bool> m_DaqRecState{ false };      
public:
	std::atomic<bool> m_acq_doing = false;
	cv::Mat m_matEnfaceBig;
public:
    ZeroMq* m_mqSend;
    ZeroMq* m_mqRecv;
	std::atomic<unsigned int> m_eye_blink_times;
	clock_t m_tStart_acq_time;
	int m_BScanNimOfGroup; //每组有几个bscan
	DataAcquisitionApi* m_daqApi;
	AwgTrigApi* m_AwgTrig;
	DataBuffer *m_pBufFifo;//获取到的数据，存入fifo中
	//add by tao 08/28/2017: flag for logging or not, true log, false no log
	uInt32 m_logFlag;
	string m_strScanMode;
	octui::WorkingModel_e m_enMode;
	std::atomic<bool> m_stop_acq_manual;

	ProcessorApi*  arrayPreviewPrcsrApi[2];//多线程处理

	Controller();
	~Controller();

	void setControllerCalibration(uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, const std::string &fbackground, const std::string &fpreviewxz, const std::string &fpreviewyz, const std::string &fAcquireDataSet, const std::string &fFundusDataSet);
	void resetAcquireDataSet(std::string fAcquireDataSet);
	void setOctaAutoRange(std::string flagPath);
	// Need to init trajectory again after call resetScanPattern, but not needed for setScanPattern.
	//PackageSize   设置为0  不采取包拍图；主要应用与EOCT
	void setScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV, uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime, int PackageSize);
	void setCircleScanPattern(uInt_32 uiAc, uInt_32 uiBc, float fRi, float fRo, float fXc, float fYc, float fPc, uInt_32 uiNs,float fR);
	void resetScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV, uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime);

	void setScanPatternOffsetV(float fXOffsetV, float fYOffsetV);
	void setDir(int XDir, int YDir);

	// Need to init trajectory again after call resetTrajectoryCalibration, but not needed for setTrajectoryCalibration.
	void setTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM, uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV);
	void resetTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM, uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV);
	
	bool initTrajectory(int flag =0);
	
	void setDacCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM, std::string sXChanName, std::string sYChanName, std::string sSwitchChanName, bool bExterClked, std::string sExterClkChanName, uInt_32 ulTrajGenRate,
		double fExposureTime, uInt_32 uiPackageSize, double dbRotationSpeed, double dbLineSpeed);
	void initNIDacCard(int flag);

	void setPrcssrCalibration(int batchFrames, int batchAscans, int prevFreq, bool reslice, int numAscansPerBscan, int numBScans, 
		int avgBscan, int numUsedPixels, int cameraStartPixel, int cameraEndPixel, int numCameraPixels, int numBgFrame,
		int startPixel, int endPixel, int grayLevel, bool interpLinear, bool dispModeGS, int dispFrame, 
		int dispTests, float dispA2, float dispA3,		std::string &fnamePhase, std::string &fnameData, std::string &type, 
		int contrastA, int contrastB, std::string &scan_mode,		float crop_percent, int median_filter_size, float bg_noise,  
		float bg_mask_correct, int h_cutting_num, int t_cutting_num);

	void resetDispersion(bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3);
	//bool getAcquireDataSet(); // get the scan data of the whole sample
	//add by Tao 01/08/2017 @ override for different scan mode: 3D, cross, single
	bool getAcquireDataSet(std::string &scan_mode);
	
	//原来getAcquireDataSet拆分2此执行
	//准备采集：DAQ启动触发采集准备；DAC准备好数据发送
	bool getAcquireDataSetPre(std::string& scan_mode);
    //rawDataFile（文件全路径）  文件是否空，不为空读取rawDataFile文件中的数据
	//DAC发送数据，DAQ采集数据
	bool getAcquireDataSetStart(std::string& scan_mode, int OneAcqTotalStep=1, int OneAcqIndex=1,std::string rawDataFile="");
	bool getAcquireDataSetStartEnfaceSM(std::string& scan_mode, int OneAcqTotalStep = 1, int OneAcqIndex = 1, std::string rawDataFile = "");

	//异步获取数据
	bool  getDataAsynchronousPre(const std::string& scan_mode);
	bool  getDAQData();
	int  sendDACData();
	bool readFlowCtrlfile(std::string filename, int& flow);
	bool getFundusDataSet();
	bool getPreviewXZ();
	bool getPreviewYZ();
	bool getPreviewXZ(std::string fXZName);
	bool getPreviewYZ(std::string fYZName);


	bool getPreviewV3(std::string fYZName, std::string scan_mode);

	bool getBackground(bool dispModeGS, float &a2, float &a3);
	bool Dispersion(float& a2, float& a3);

	bool getPreviewDataV2(octui::WorkingModel_e mode, const std::string &scan_mode);

	//cslong 20220712 单帧获取数据
	bool getAcquireDataOneByOne(octui::WorkingModel_e mode, std::string &scan_mode);

	bool getPreviewDataToBuf();

	bool processPreviewBcgr();
	bool processPreviewBcgr(bool dispModeGS, float &a2, float &a3);
	bool processPreviewBcgrV2(bool dispModeGS, float & a2, float & a3,  int Index);
	uint16_t* GetBcgrData();

	bool processPreviewFrameData(std::string datafile);
	bool processPreviewFrameDataV2(std::string &datafile, uint16_t * mem_data_ptr, int Index);
	bool processPreviewFrameData();
	void setPreviewDataInfo(double* pos, int Index);

	bool ProcessOCTAPost(std::string filesPath, int cutHead = 0, int cutTail = 0);

	bool processAcquireBcgr();

	bool processAcquireFrameData(std::string datafile,int AcqStepTotal =1,int AcqStepIndex = 1, DataBuffer *buf =NULL, bool isAlign =true);
	bool processAcquireEnfaceFrameData(std::string datafile, int AcqStepTotal = 1, int AcqStepIndex = 1, DataBuffer* buf = NULL,int index = 0,bool OU=0);
	bool processAcquireSM_EnfaceFrameData(std::string datafile, int AcqStepTotal = 1, int AcqStepIndex = 1, DataBuffer* buf = NULL, int index = 0, bool OU = 0);
	static void AlgProcessFunc(void* pThis, void* pPara);
	static void AlgEnfaceSMProcessFunc(void* pThis, void* pPara);
	bool processAcquireFrameData();
	cv::Mat adjustEnfacePic(cv::Mat   projection,int resize_flag=1, cv::Size t = cv::Size(400, 400));
	std::vector<unsigned short> getSpectrum();

	void set_save_flag(uInt32 flag);

	void setDaqApi();
	void releaseDaqApi();
	void setlogflag(uInt32 flag);
	void SetFileData_mVData(std::string fname);
	void SetFileData_mVBg(std::string fname);
	bool isTrajTaskDone(long long *TrajNum);
	void InitTrajTaskDone();

	int initiate(int type);
	int calcFrameStep();


	void setDataCallBack(pDataCallBack  func);
	void SetPolar(int flag, int iInnerNum, int iOuterNum, int iDir, int  iScaling);

	void  setRawDataCallBack(pDataCallBack  func);

	uchar * PolarProcess(void * pData, int iWidth, int iHeigh, int &iReWidth, int &iReHeigh);

	int PolarProcess(PolarInfo info);
    int RefreshIni(int flag);

	int SaveDataToFile(std::string filePath, int flag);

	//等待以前抓取图片处理现场结束
	void  waitPreviewProcessFinish();

	//查询Acquire 时振镜运动的时间
	int GetClockWhenAcqMove(long& begin, long& end);








	//圆形扫描模式，配置参数
	void setCircleScanPattern();
	void ResetGraylevel();//重置灰度等级 快设置。

	void ChangeCfg(int Flag);

	int m_verProcess = 1; //0  原始；1 octa版本处理

	//单次连续获取图片数据
    //flag: 0 :首次； 1：再次
	bool getOneConnectPreivew(int flag);
	bool getConnectPreview(int flag, octui::WorkingModel_e mode, const std::string scan_mode);

	bool isOCTA(int bScanRepeat);

	bool getEnfaceAcqData(uint8_t** data, int& w, int& h);
	// 设置扫描方向
	void setScanDir(bool forward);
	void setScanPatternAngle(float angle);
	
	void regGetEyesBlinkState(pFuncGetState func);
	void regGetRobotFocusState(pFuncGetState func);

};


#endif