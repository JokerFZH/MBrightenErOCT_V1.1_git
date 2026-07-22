#include "DaqCalibration.h"

#include "common.h"
#include <string>
#include <fstream>
#include <iostream>
using namespace std;


// params for Data Acquisition (Daq) Calibration
//cslong 
DaqCalibration::DaqCalibration() 
{
	m_uiNumPixels = 0;
	m_uiNumAscan = 0;
	m_uiNumBscan = 0;
	m_uiNumBscanRepeat = 0; 
	m_uiNumBscanAvgRepeat = 0;
	m_sCardName = "img0";
	m_fExposureTime = 0.000025;
	m_uiPackageSize = 0;
	m_uiTotalPackages = 0;
	std::cout << "DaqCalibration::DaqCalibration" << std::endl;
};
DaqCalibration::DaqCalibration(uInt_32 uiNumPixels, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime, uInt_32  uiPackageSize)
{
    setDaqCalibration(uiNumPixels, uiNumAscan, uiNumBscan, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime, uiPackageSize);
}

void DaqCalibration::setDaqCalibration(uInt_32 uiNumPixels, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime,uInt_32 uiPackageSize)
{
	//std::cout << "DaqCalibration::setDaqCalibration" << std::endl;
	m_uiNumPixels = uiNumPixels;
	m_uiNumAscan = uiNumAscan;
	m_uiNumBscan = uiNumBscan;
	m_uiNumBscanRepeat = uiNumBscanRepeat;
	m_uiNumBscanAvgRepeat = uiNumBscanAvgRepeat;

	m_fExposureTime = fExposureTime;

	m_uiPackageSize = uiPackageSize;

	if (m_uiPackageSize!= 0)
	{
		m_uiTotalPackages = m_uiNumAscan * m_uiNumBscan / m_uiPackageSize;
	}
	else
	{
		m_uiTotalPackages = 0;
	}

	m_sCardName = "img0"; // it should be used defined
}	

void DaqCalibration::setSnakeScan(bool isSnakeScan)
{
    m_isSnakeScan = isSnakeScan;
}