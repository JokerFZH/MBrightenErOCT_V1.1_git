#pragma once
#include "Trajectory.h"
#include "DacCalibration.h"
#include <vector>
#include <functional>

#ifndef _NI_float64_DEFINED_
#define _NI_float64_DEFINED_
typedef double             float64;
#endif

class iAwgTrig
{
public:
    virtual bool SetData(std::vector <double>, char* port) { return true; };

	virtual bool triggerTrajectory(bool isStart = true) { return true; };
	virtual void close() {};
	virtual bool isTrajTaskDone(long long* TrajNum) { return true; };
	virtual void InitTrajTaskDone() {};
	virtual bool triggerStart(bool isTrajectoryStart) { return true; };
	virtual bool triggerStart(double* data, long long len, bool isSync) { return true; };
	virtual bool triggerStop(int flag) { return true; };
	virtual void setSysState(int state) { m_sysState = state; };//设置系统状态
	bool setTrajectory(Trajectory* const traj, int iWorkingModel);
	Trajectory* getTrajectory() { return m_traj; };
	//private function
	virtual bool  createTraj(Trajectory* const traj, int iWorkingModel);
	void SetLogFlag(int flag);
	void setAwgCard(DacCalibration& pDacCali, int iWorkingModel);
	void setAwgCalib(int boardNum = 0, int lowChan = 0, int highChan = 3, int Gain = 10, int Rate = 40000);
	void setSweepBScanInfo(std::vector<unsigned int>& sweepBScanInfo);//   std::vector<unsigned int> m_SweepBScanInfo

	//设置AO 端口的输出电压
	virtual bool setAOPortData(double* data, int portFlag) { return true; };
protected:
	int boardNum;
	int lowChan;
	int highChan;
	int Gain;
	long Rate;
	int m_sysState = 0;
	std::vector< double> awg_input;
	std::vector<double> sqa, xvec, yvec;
	//calibration class for awg
	DacCalibration m_pDacCali;
	bool m_isStart;
	int m_logFlag;
	void Convert2AwgIput(int i, float sqa, float xvec, float yvec);

	void normalizeToRange(std::vector<double>& vec, double range);
	void Convert2AwgIput(std::vector< float64>& awg_input, const std::vector<double>& sqa,
		const std::vector<double>& swt, const std::vector<double>& swt1);
public:
	Trajectory* m_traj;
};

