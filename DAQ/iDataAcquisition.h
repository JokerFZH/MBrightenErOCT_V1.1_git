#pragma once
//#include "DataBuffer.h"
//#include "DaqCalibration.h"


class  DataBuffer;
class  DaqCalibration;
class iDataAcquisition
{
private:

public:
	iDataAcquisition() {};
	iDataAcquisition(char * resource) {};
	//DataAcquisitionUsb(DaqCalibration* daqCalibration);
	virtual ~iDataAcquisition() {};
	virtual void setDaqCalibration(DaqCalibration* daqCalibration) {
		m_pDaqCali = daqCalibration;
	};
	virtual void startAcquire() { };

	virtual bool  IsStartAcquire() { return true; };
	virtual void stopAcquire() { };
	virtual void setAcquireMode(int mode) { int m_AcquisitionMode = mode; }
	virtual void copyData(DataBuffer& pBuf);
	virtual void getData(void* pBuf, __int64 maxFrame, __int64& recActualFrame) {};
	virtual void ResetAcquisition() { };
protected:
	DaqCalibration* m_pDaqCali;
	int m_AcquisitionMode= 3;
};

