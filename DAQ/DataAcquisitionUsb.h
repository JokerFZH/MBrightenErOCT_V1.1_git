#pragma once


#include "inc\CamCmosOctUsb3.h"
#include "DaqCalibration.h"
#include "../Common/DataBuffer.h"
#include "iDataAcquisition.h"
//#define MAX_TIMEOUT_ACQ_IN_MS				0xFFFFFFFF  // 3000 ms			 // Note set to 0xFFFFFFFF for INFINITE timeout
#define MAX_TIMEOUT_ACQ_IN_MS				1000*3  // 3000 ms			 // Note set to 0xFFFFFFFF for INFINITE timeout

// used to acquire data from DAQ card
// the procedure to acquire data from DAQ card
//	1. setDaqCalibration
//	2. startAcquire
//	3. stopAcquire
//	4. copyData
class DataAcquisitionUsb:public iDataAcquisition
{
private:
    void* m_pSession;
    void* m_pMemory;
	int m_AcquisitionMode;
	//unsigned long *m_ulAscanList;
    //unsigned long m_ulAscanList[20000];
    DaqCalibration* m_pDaqCali;
    //DataBuffer* m_pDataBuf;
    
    //void acquireLoop();

	long  m_MaxTimeOut; 
//
	int nError;
	unsigned long g_ulNbCameras;
	tCameraInfo m_CameraInfo;
	CAM_HANDLE g_hCamera ;
    

	unsigned long ulNBImageAcquired;
	char pcMessage[260];
	bool  m_log;
public:
	DataAcquisitionUsb(char *);
    //DataAcquisitionUsb(DaqCalibration* daqCalibration);
    ~DataAcquisitionUsb();
	void setDaqCalibration(DaqCalibration* daqCalibration);
    void startAcquire();

	bool  IsStartAcquire();
    void stopAcquire();
	void setAcquireMode(int mode);
    void copyData(DataBuffer& pBuf);

	void ResetAcquisition();

	void InitVameraAndOpen();

	static bool  bStartAcquisition;

};

// Local Exception class to manage errors
class CMyException
{
public:
	CMyException(const char * pcMsg, int nError)
	{
		::strcpy_s(m_pcMsg, sizeof(m_pcMsg), pcMsg);
		m_nError = nError;
	}
	
	void ShowReason()
	{
		if (m_nError == CAM_ERR_SUCCESS)
			printf("%s\n", m_pcMsg);
		else
		{
			char pcErrText[512];
			size_t iSize =  sizeof(pcErrText);
			if (USB3_GetErrorText(m_nError, pcErrText, &iSize) != CAM_ERR_SUCCESS)
				pcErrText[0] = '\0';

			printf("%s error : %d (%s)\n", m_pcMsg, m_nError, pcErrText);
		}
	}

public:
	char m_pcMsg[512];
	int m_nError;
};