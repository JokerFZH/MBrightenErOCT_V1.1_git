#pragma once

#include "DaqCalibration.h"
#include "DataBuffer.h"

// used to acquire data from DAQ card
// the procedure to acquire data from DAQ card
//	1. setDaqCalibration
//	2. startAcquire
//	3. stopAcquire
//	4. copyData
class DataAcquisition
{
private:
    void* m_pSession;
    void* m_pMemory;
	unsigned long *m_ulAscanList;
    //unsigned long m_ulAscanList[20000];
    DaqCalibration* m_pDaqCali;
    //DataBuffer* m_pDataBuf;
    
    void acquireLoop();
    
public:
	DataAcquisition();
    DataAcquisition(DaqCalibration* daqCalibration);
    ~DataAcquisition();
	void setDaqCalibration(DaqCalibration* daqCalibration);
    void startAcquire();
    void stopAcquire();
    void copyData(DataBuffer* pBuf);
};
