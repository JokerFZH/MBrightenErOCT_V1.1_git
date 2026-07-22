#include <iostream>
#include <string>

#include "Controller.h"
#include "Util.h"

#include "common.h"
#include "DataAcquisitionApi.h"

#include "common.h"
#include "TrajectoryApi.h"
#include "Trajectory.h"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <ctime>
#include <cstdio>


using namespace Gdiplus;
#pragma comment (lib,"Gdiplus.lib")


using namespace std;


// trajectory calibration params...
float fXMaxV = 8;
float fYMaxV = 8;
float fXScaleVM = 1.53; // [v/mm]
float fYScaleVM = 1.53; // [v/mm]


float fWaveEffi = 0.85;
std::string sPhyChannel = "Dev1";


float fExposureTime = 0.000025;
uInt_32 uiUpdateRate = 1/fExposureTime; //[points/sec]

int iPreviewAScan = 1000;
int iBackgroundAScan = 2000;
int iFundusViewAScan = 100;  //100   old
int iFundusViewBScan = 150; 
// scan pattern params...
float fXRangeV = 5;
float fYRangeV = 5;
float fXOffsetV = 0;
float fYOffsetV = 0;

uInt_32 uiNumPixel = 2048;   //2048
uInt_32 uiNumAscan = 800;
uInt_32 uiNumBscan = 600;
uInt_32 uiNumBcgrFrame = 1; // background frames0
uInt_32 uiNumBscanRepeat = 1;
uInt_32 uiNumBscanAvgRepeat = 1; //原来5

//dac calibration
std::string sXChanName = "Dev1/ao1";
std::string sYChanName = "Dev1/ao2";
std::string sSwitchChanName = "Dev1/ao0";
bool bExterClked = false;
std::string sExterClkChanName = "PFI5";
unsigned long ulTrajGenRate = 1/fExposureTime;
float fFundusXOffsetV = 2 * fXScaleVM;
float fFundusYOffsetV = 2 * fYScaleVM;

// data process calibration
int batchFrames = 1;					// batch frames. Lowers preview frequency. Lower numbers are fine ~2.
int batchAscans = 20 ;					// batch A-scans to increase occupancy on GPU. 10 or 20 gets decent results.
int prevFreq = 1;						// 1 means show every frame, 2 means show every other frame, 4 means show 1 in 4 frames, etc. Higher is better, has an decent impact on speed.
bool reslice = false;					// reslice into fundus view								


int numAscansPerBscan = uiNumAscan;
int numBScans = uiNumBscan;
int numCameraPixels = uiNumPixel;
int cameraEndPixel = 2048;
int cameraStartPixel = 100;
int numUsedPixels = cameraEndPixel - cameraStartPixel + 1;
int numBgFrame = 0;


int startPixel = 50;
int endPixel = 900;

//add by Tao 11/17/2016
//int contrastA = 484;
//int contrastB = -84;
int contrastA = 550;
int contrastB = -50;
float alpha = 1.5;


int grayLevel = 25;
bool interpLinear = true;

bool dispModeGS = false; // not used as switch any more since hard coded in Contoller::resetDispersionParams, but should be kept to init GPU code
int dispFrame = 1;
int dispTests = 100;
float dispA2 = -0.06969713;
float dispA3 = 2.71268E-06;

float crop_percent = 0.0; // original value 0.1 2021.08.21
int median_filter_size = 1;

std::string fnamePhase = "..\\calibration\\2048_calibration_file.txt";

std::string fAcquireDataSet = "../test/fAcquireDataSet";;
std::string fbackground = "../test/background";
std::string fpreviewxz = "../test/previewxz";
std::string fpreviewyz = "../test/previewyz";
std::string fFundusDataSet = "../test/fundusDataSet";

std::string scan_mode = "single";

// cslong 原来没有 暂时定义为 1
float bg_noise = 30;
float bg_mask_correct = 0.2;



int uiAc =1500;// Ascan
int uiBc =1;//Bscan 
float fRi = 2;//Inner Circle Radius
float fRo = 2;//Outer Circle Radius
float  fXc=0;//X of center
float  fYc=0;//Y of center
float  fPc=0; //0~2*pi
float  uiNs = 4;
float fR = 2;
int PackageSize = 64000;

uInt_32 uiRotationSpeed = 100;
uInt_32 uiLineSpeed = 100;

int h_cutting_num = 0;
int t_cutting_num = 0;
int main()
{
	bool returnValue;

	//std::remove("../log/sdoct_0.log");
	//freopen("sdoct_0.log", "w", stdout);
	// you need to set parmas for different kinds of calibration (which can be considered as a contain of params)

	Controller* controller = new Controller();


	controller->setScanPattern(fXRangeV, fYRangeV, fXOffsetV, fYOffsetV, uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime, PackageSize);
	controller->setTrajectoryCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM, uiUpdateRate, fWaveEffi, sPhyChannel, fExposureTime, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fFundusXOffsetV, fFundusYOffsetV);
	controller->setControllerCalibration(uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fbackground, fpreviewxz, fpreviewyz, fAcquireDataSet, fFundusDataSet);
	controller->setDacCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM, sXChanName, sYChanName, sSwitchChanName, bExterClked, sExterClkChanName, ulTrajGenRate,
		fExposureTime, PackageSize, uiRotationSpeed, uiLineSpeed);

	//cslong
	controller->setCircleScanPattern(uiAc, uiBc, fRi, fRo, fXc, fYc, fPc, uiNs,fR);

	string strMode = "preview";
	controller->setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, numAscansPerBscan, /*numBScans*/ 2, 
		uiNumBscanAvgRepeat,numUsedPixels,cameraStartPixel,cameraEndPixel, numCameraPixels, numBgFrame,
		startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, 
		dispTests, dispA2, dispA3,		fnamePhase, fpreviewyz+".bin", strMode,
		contrastA, contrastB, scan_mode, crop_percent, median_filter_size,bg_noise, bg_mask_correct, h_cutting_num, t_cutting_num);

	strMode = "fundus";
	controller->setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, iFundusViewAScan, /*numBScans  iFundusViewAScan*/   iFundusViewBScan, uiNumBscanAvgRepeat,numUsedPixels,cameraStartPixel,cameraEndPixel, numCameraPixels, numBgFrame,
		startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, dispTests, dispA2, dispA3,
		fnamePhase, fFundusDataSet+".bin", strMode, contrastA, contrastB, scan_mode, crop_percent, median_filter_size,bg_noise, bg_mask_correct, h_cutting_num, t_cutting_num);

	strMode = "acquire";
	controller->setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, numAscansPerBscan, numBScans, uiNumBscanAvgRepeat,numUsedPixels,cameraStartPixel,cameraEndPixel, numCameraPixels, numBgFrame,
		startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, dispTests, dispA2, dispA3,
		fnamePhase, fAcquireDataSet+".bin", strMode,contrastA, contrastB, scan_mode, crop_percent, median_filter_size,bg_noise, bg_mask_correct, h_cutting_num, t_cutting_num);

	strMode = "circle";
	controller->setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, numAscansPerBscan, uiBc, uiNumBscanAvgRepeat, numUsedPixels, cameraStartPixel, cameraEndPixel, numCameraPixels, numBgFrame,
		startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, dispTests, dispA2, dispA3,
		fnamePhase, fAcquireDataSet + ".bin", strMode, contrastA, contrastB, scan_mode, crop_percent, median_filter_size, bg_noise, bg_mask_correct, h_cutting_num, t_cutting_num);


    controller->SetPolar( 0, 50, 50, 1, 100);
	controller->setlogflag(true);
	controller->set_save_flag(true);
	// should check the result value in the following steps
	cout<<"set params done\n";
	returnValue = controller->initTrajectory();
	if (true != returnValue)
	{
		cout<<"initTrajectory error\n";
		//system("pause");
		return -1;
	}

	controller->initNIDacCard(0);
    float a2, a3;
	controller->setDaqApi();

	returnValue = controller->getBackground(false, a2, a3);

	for (int j = 0;j < 0;j++)
	{

		//returnValue = controller->getBackground(false, a2, a3);
		//if (true != returnValue)
		//{
		//	cout<<"get bcgr error\n";
		//	//system("pause");
		//	return -1;

		//}



		returnValue = controller->getPreviewV3(fpreviewxz, "single");
		if (true != returnValue)
		{
			cout<<"get bcgr error\n";
			//system("pause");
			return -1;
		}

		std::cout<<"DEBUG:   test  test  : "<<j<<endl;
	}
	//TDDD cslong 暂时屏蔽
	//controller->processPreviewBcgr();

	int i = 0;
	std::clock_t start = std::clock();
	//returnValue = controller->getPreview(fpreviewxz, "single");
	while (i < 100) // the while loop is used to output the trajectory continuously for monitoring in the Oscilloscope
	{
		i++;
		start = std::clock();
		//returnValue = controller->getPreviewXZ();
		//controller->processPreviewFrameData(fpreviewxz+".bin");
		//returnValue = controller->getPreviewYZ();
		//controller->processPreviewFrameData(fpreviewyz+".bin");
		returnValue = controller->getPreviewV3(fpreviewxz, "single");
		std::cout<<"DEBUG: "<<__FUNCTION__<< "    "<<(std::clock() - start) / (double)(CLOCKS_PER_SEC / 1000) << "  ms    i = " << i<<std::endl;
		//Sleep(50);

	}
	//controller->getFundusDataSet();  //运动  获取数据  
	//controller->processFundusBcgr();  //fundusPrcsrApi->processBg(false, a2, a3, &(this->m_vData[0]));
	//controller->processFundusFrameData();  //fundusPrcsrApi->processFrameData(&(this->m_vData[0]), "fundus");
	/*while(true)
	{
		controller->getFundusDataSet();
		controller->processFundusBcgr();
		controller->processFundusFrameData();
	}*/
	int flag = 1;
	//cin>>flag;
	//OneTimeOCT
	while(flag == 1)
	{
		string strMode = "acquire";
		cin>>scan_mode;  //cross (2)  single  (1)  3D
	   controller->setPrcssrCalibration(batchFrames, batchAscans, prevFreq, reslice, numAscansPerBscan, numBScans, uiNumBscanAvgRepeat,numUsedPixels,cameraStartPixel,cameraEndPixel, numCameraPixels, numBgFrame,
		startPixel, endPixel, grayLevel, interpLinear, dispModeGS, dispFrame, dispTests, dispA2, dispA3,
		fnamePhase, fAcquireDataSet+".bin", strMode,contrastA, contrastB, scan_mode, crop_percent, median_filter_size,bg_noise, bg_mask_correct, h_cutting_num, t_cutting_num);

		returnValue = controller->getAcquireDataSet(scan_mode);
		//cin>>flag;
		std::cout<<"INFO: "<<"getAcquireDataSet Done."<<std::endl;

		//controller->processAcquireBcgr();
		//cin>>flag;
		std::cout<<"INFO: "<<"processAcquireBcgr Done."<<std::endl;
		//controller->processAcquireFrameData();
		//controller->processAcquireFrameData(fAcquireDataSet+".bin");
		//cin>>flag;
		std::cout<<"INFO: "<<"processAcquireFrameData Done."<<std::endl;

		// testing the fundus view procedure
		//returnValue = controller->getFundusDataSet();
		//controller->processFundusBcgr();
		//controller->processFundusFrameData(fFundusDataSet+".bin");
		std::cout<<"INFO: "<<"All Done."<<std::endl;
		//system("pause");
		//cin>>flag;
	}
	delete controller; controller = NULL;
	return 0;
}
