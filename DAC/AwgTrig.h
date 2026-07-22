#pragma once

#include "iAwgTrig.h"

#include <vector>
//#include "cbw.h"
#include "Trajectory.h"
#include "DacCalibration.h"
typedef void* TaskHandle;

#ifndef _NI_float64_DEFINED_
#define _NI_float64_DEFINED_
typedef double             float64;
#endif

class  AwgTrig :public iAwgTrig
{
private:
	//input to array to awg card
	//rearrange to 1-D array, (0,1,2)-(square signal, x, y)
	//std::vector<unsigned short> awg_input;

	std::vector< float64> awg_input;
	
	std::vector<double> sqa, xvec, yvec;
	//calibration class for awg
	DacCalibration m_pDacCali;

	//error hold char[]
	char *m_errBuff;
	TaskHandle	taskHandle;
	bool isStart;
	int m_logFlag;

	Trajectory* m_traj;
public:
	AwgTrig();
	AwgTrig(DacCalibration& pDacCali);
	~AwgTrig();

	//private function
	//bool createTraj(Trajectory* const traj, int iWorkingModel);
	bool triggerTrajectory();
	void close();
	bool isTrajTaskDone(int *TrajNum);
	void InitTrajTaskDone();
	bool triggerStart();
	void SetLogFlag(int flag);

    bool SetData(std::vector <double>, char * port);
};

