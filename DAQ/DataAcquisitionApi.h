#pragma once

//*******************************************************
// this file is used for generating dll for Controller
//*******************************************************

#ifdef DATAACQUIRISITIONAPIDLL_EXPORTS
#define TDATAACQUIRISITIONDLL __declspec(dllexport) 
#else
#define TDATAACQUIRISITIONDLL __declspec(dllimport) 
#endif

#include "common.h"
#include "String"

class DaqCalibration;
class iDataAcquisition;
class DataBuffer;
using namespace std;
class  DataAcquisitionApi
{
private:
	DaqCalibration* m_pDaqCali;
	iDataAcquisition* m_pDaq;
	void generateDaq();
	
public:
	TDATAACQUIRISITIONDLL DataAcquisitionApi(std::string boardType,const char * resource = "");
	TDATAACQUIRISITIONDLL ~DataAcquisitionApi(void);
	TDATAACQUIRISITIONDLL void setDaqCalibration(uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat, float fExposureTime, uInt_32 uiPackageSize);
	TDATAACQUIRISITIONDLL void startDataAcquire();
	TDATAACQUIRISITIONDLL bool IsStartDataAcquire();
	TDATAACQUIRISITIONDLL void stopDataAcquire();
	TDATAACQUIRISITIONDLL void copyData(DataBuffer& pBuf);
	TDATAACQUIRISITIONDLL void getData(void* pBuf, __int64 maxFrame, __int64& recActualFrame);
	TDATAACQUIRISITIONDLL void ResetAcquisition();

	TDATAACQUIRISITIONDLL void setAcquireMode(int mode);
    TDATAACQUIRISITIONDLL void setSnakeScan(bool isSanke);
    TDATAACQUIRISITIONDLL void setRoundScan(int isRound);
};

