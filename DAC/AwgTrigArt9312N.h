#pragma once
#include "iAwgTrig.h"



typedef void* TaskHandle;
class AwgTrigArt9312N :
    public iAwgTrig
{


	//error hold char[]
	char* m_errBuff;
	TaskHandle	taskHandle=NULL;

public:
	AwgTrigArt9312N();
	AwgTrigArt9312N(DacCalibration& pDacCali);
	~AwgTrigArt9312N();


	bool isTrajTaskDone(long long* TrajNum);
	void InitTrajTaskDone();
	void close();
	bool triggerTrajectory(bool isStart = true);
	bool triggerStart(bool isTrajectoryStart);
	virtual bool triggerStart(double* data, long long len, bool isSync);

	virtual bool setAOPortData(double* data, int portFlag);
};

