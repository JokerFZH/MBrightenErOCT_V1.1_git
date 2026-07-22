#pragma once

#include "iDataAcquisition.h"
#include "AlazarApi.h"

#define BUFFER_COUNT 4

class DataAcquisitionAcqiris:public iDataAcquisition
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
	int m_AcquireKClockState = 1;
	void SetAcquireKClockState();

	bool IsSetKClock = false;
public:
	DataAcquisitionAcqiris(char * resource) ;
	~DataAcquisitionAcqiris() ;
	virtual void setDaqCalibration(DaqCalibration* daqCalibration) ;
	virtual void startAcquire() ;

	virtual bool  IsStartAcquire() ;
	virtual void stopAcquire() ;
	virtual void setAcquireMode(int mode) ;
	virtual void copyData(DataBuffer& pBuf) ;

	virtual void ResetAcquisition() ;
};

