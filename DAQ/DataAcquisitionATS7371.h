#pragma once

#include "iDataAcquisition.h"
#include "AlazarApi.h"

#define BUFFER_COUNT 4

class DataAcquisitionATS7371:public iDataAcquisition
{
private:
	HANDLE m_boardHandle;
	BOOL ConfigureBoard();

	DaqCalibration* m_pDaqCali;
	// Globals variables
	//U16* BufferArray[BUFFER_COUNT];
	double m_samplesPerSec;
	U32 m_postTriggerSamples;
	U32 m_bytesPerBuffer;

	int m_AcquisitionMode;

	U16* m_pBuffer;
	//TODO test
	unsigned long long m_CopyDataCnt;
	bool bStartAcquisition;
public:
	DataAcquisitionATS7371(char *) ;
	~DataAcquisitionATS7371() ;
	virtual void setDaqCalibration(DaqCalibration* daqCalibration) ;
	virtual void startAcquire() ;

	virtual bool  IsStartAcquire() ;
	virtual void stopAcquire() ;
	virtual void setAcquireMode(int mode) ;
	virtual void copyData(DataBuffer& pBuf) ;

	virtual void ResetAcquisition() ;
};

