#pragma once

#include <string>
#include "common.h"

// params for generating different kinds of trajectories
class TrajectoryCalibration
{
	friend class TrajectoryGenerator;
private:
    float m_fXMaxV; // x max voltage
    float m_fYMaxV;
    float m_fXScaleVM; // [v/mm]
    float m_fYScaleVM; // [v/mm]

    uInt_32 m_uiUpdateRate; //[points/sec]
    float m_fWaveEffi; // wave efficiency, not used
    std::string m_sPhyChannel; // physical channel
    
    float m_fExposureTime;

	float m_fTrajVMax; // trajectory velocity max [v/s]
	float m_fTrajAMax; // trajectory acceleration max [v/(s*s)]

	int m_iPreviewAScan;
	int m_iBackgroundAScan;
	int m_iFundusViewAScan;

	float m_fFundusXOffsetV;
	float m_fFundusYOffsetV;

public:
	int m_logFlag;
    float  m_fBackFly = 0.002;//回车步长
public:
	TrajectoryCalibration() {}

    TrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM, //float fXOffsetV, float fYOffsetV,
                            uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV)
    {
       setTrajectoryCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM,
                            uiUpdateRate, fWaveEffi, sPhyChannel, fExposureTime, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fFundusXOffsetV, fFundusYOffsetV);
    }

	~TrajectoryCalibration() {}

	void setTrajectoryCalibration(float fXMaxV, float fYMaxV, float fXScaleVM, float fYScaleVM,
                            uInt_32 uiUpdateRate, float fWaveEffi, std::string sPhyChannel, float fExposureTime, int iPreviewAScan, int iBackgroundAScan, int iFundusViewAScan, float fFundusXOffsetV, float fFundusYOffsetV)
    {
        m_fXMaxV = fXMaxV;
        m_fYMaxV = fYMaxV;
        m_fXScaleVM = fXScaleVM;
        m_fYScaleVM = fYScaleVM;

        m_uiUpdateRate = uiUpdateRate;
        m_fWaveEffi = fWaveEffi;
        m_sPhyChannel = sPhyChannel;
        
        m_fExposureTime = fExposureTime;

		//m_fTrajVMax = 12000 * 0.5; // cal max change rate to voltage: 120000 volt/s
		//m_fTrajAMax = 6000000; // unit: volt/(s*s), not calculated, just set to a predict safe value, original: 1027718330*0.5; 
		//4737410.1125228921370405556799406

        //  20/2.5um
		m_fTrajVMax = 22000; // cal max change rate to voltage: 120000 volt/s  10000
		//m_fTrajAMax = 60000;
		// revised by Tao 10/01/16
		m_fTrajAMax = 3000000;//30000000  20000000

		m_iPreviewAScan = iPreviewAScan;
		m_iBackgroundAScan = iBackgroundAScan;
		m_iFundusViewAScan = iFundusViewAScan;

		m_fFundusXOffsetV = fFundusXOffsetV;
		m_fFundusYOffsetV = fFundusYOffsetV;
    }
};
