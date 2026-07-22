#pragma once

#include "common.h"
#include <string>

// params for Data Acquisition (Daq) Calibration
class DaqCalibration
{
    //friend class DataAcquisition;
public://private
    unsigned long long m_uiNumPixels;
	unsigned long long m_uiNumAscan;
	unsigned long long m_uiNumBscan;
	uInt_32 m_uiNumBscanRepeat; 
	uInt_32 m_uiNumBscanAvgRepeat;


	//包扫描方式
	uInt_32 m_uiPackageSize;//一个包的大小  对应Line Number 
	uInt_32 m_uiTotalPackages;//总的包个数
	
	// total B scan number == (m_uiNumBscanRepeat * m_uiNumBscanAvgRepeat) * m_uiNumBscan
	std::string m_sCardName;
	float m_fExposureTime;
	bool m_isSnakeScan= false;
	bool m_isRoundScan= false;
public:
	//cslong 
	DaqCalibration();

    DaqCalibration(uInt_32 uiNumPixels, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime, uInt_32 uiPackageSize);

	~DaqCalibration() {};
	void setDaqCalibration(uInt_32 uiNumPixels, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime, uInt_32 uiPackageSize);
	void setSnakeScan(bool isSnake);
	void setRoundScan(bool isRoundScan) { m_isRoundScan  = isRoundScan;}
};

