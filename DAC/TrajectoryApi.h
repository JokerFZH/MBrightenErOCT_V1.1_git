#ifndef TRAJECTORYAPI_H
#define TRAJECTORYAPI_H

//*******************************************************
// this file is used for generating dll for Controller
//*******************************************************

#ifdef TRAJECTORYAPIDLL_EXPORTS
#define TRAJECTORYAPIDLL __declspec(dllexport) 
#else
#define TRAJECTORYAPIDLL __declspec(dllimport) 
#endif

#include <string>

#include "common.h"
#include "TrajectoryCalibration.h"
#include "ScanPattern.h"
#include "Trajectory.h"

// Api for Treajectory infomation, called by Controller
class TRAJECTORYAPIDLL TrajectoryApi
{
private:
    TrajectoryCalibration* m_pTrajCali;
    ScanPattern* m_pScanPatt;
    TrajectoryGenerator* m_pTrajGenor;

	TrajectoryGenerator* m_pTrajGenorCircle;
	TrajectoryGenerator* m_pTrajGenorScatter;

	void initTrajGener();

public:
	TrajectoryApi();
	~TrajectoryApi();

    void setTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM,
                                  uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV);
    
    void setScanPattern(float fXRangeV, float fYRangeV, float fXOffsetV, float fYOffsetV,
                        uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBcgrFrame, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime);
	void setCircleScanPattern(uInt_32 uiAc, uInt_32 uiBc, float fRi, float fRo, float fXc, float fYc, float fPc, uInt_32 uiNs, float fR);

	void setOffsetV(float fXOffsetV, float fYOffsetV);
	void setAngle(float angle);
	void SetDir(int XDir, int YDir);
	void SaveFlag(int logFlag);
	void setBackFlyStep(float data);
	ScanPattern* getScanPattern();
    Trajectory* getAcquireTraj();
	Trajectory* getAcquireEnfaceTraj();
    Trajectory* getPreviewTraj(int previewType);
	//Trajectory* getPreviewTraj_Repeated(int previewType);
    Trajectory* getFundusViewTraj();
	Trajectory* getBackgroundTraj();
	//add by Tao 
	Trajectory* getCrossAcquireTraj();
	Trajectory* getSingleAcquireTraj();
	Trajectory* getGridAcquireTraj();
	//cslong  i ÅÄÍ¼
	Trajectory * getCircleTraj(int i );
	//add by tao @08/21/2017 for xz and yz preview
	Trajectory* getBothPreviewTraj();

	Trajectory* getScatterTraj();

	TrajectoryCalibration* getTrajCali();
};

#endif