#pragma once

#ifdef AWGTRIGAPIDLL_EXPORTS
#define AWGTRIGAPIDLL __declspec(dllexport) 
#else
#define AWGTRIGAPIDLL __declspec(dllimport) 
#endif
#include "iAwgTrig.h"



class AWGTRIGAPIDLL AwgTrigApi
{
private:
	iAwgTrig* m_awg;
public:
	AwgTrigApi(std::string boardType) ;
	//AwgTrigApi(DacCalibration pDacCali) ;
	~AwgTrigApi() ;
	void setAwgCard(DacCalibration pDacCali,int flag) { m_awg->setAwgCard(pDacCali, flag); };
	void setAwgCalib(int boardNum = 0, int lowChan = 0, int highChan = 3, int Gain = 10, int Rate = 40000) 
	{
		m_awg->setAwgCalib(boardNum, lowChan, highChan, Gain, Rate);
	};
	bool setTrajectory(Trajectory* const traj, int iWorkingModel)	{return m_awg->setTrajectory(traj, iWorkingModel); }
	std::vector<unsigned long>  getTriggerIndexList() { return m_awg->getTrajectory()->getTriggerIndexList(); };
	//启动运动,包括数据构造，硬件初始配置  triggerTrajectory
	bool triggerTrajectory(bool isStart = true) { return m_awg->triggerTrajectory(isStart); };

	void close() {};
	bool isTrajTaskDone(long long* TrajNum) { return m_awg->isTrajTaskDone(TrajNum); };
	void InitTrajTaskDone() { m_awg->InitTrajTaskDone(); };
	
	//仅仅发送波形数据（数据使用triggerTrajectory中的）
	bool triggerStart(bool isTrajectoryStart=true) { return m_awg->triggerStart(isTrajectoryStart); }

	bool triggerStop(int flag) { return m_awg->triggerStop(flag); }

	void SetLogFlag(int flag) { m_awg->SetLogFlag(flag); };
	bool triggerStart(double* data, long long len, bool isSync)  { return m_awg->triggerStart(data, len, isSync); };
	bool setAOPortData(double* data, int portFlag) { return m_awg->setAOPortData(data, portFlag); };
};

