#pragma once
#include "Trajectory.h"

//scatter scanning
//É¢×´É¨Ãè

class TrajectoryGeneratorScatter :
    public TrajectoryGenerator
{
public:
	//TrajectoryGeneratorCircle() { TrajectoryGenerator(); };
	TrajectoryGeneratorScatter() {};
	TrajectoryGeneratorScatter(TrajectoryCalibration* pTrajCali, ScanPattern* pScanPatt)
	{
		TrajectoryGenerator(pTrajCali, pScanPatt);
	}

	//type 0  spiral prevew
	//type 1  spiral Acquire
	virtual Trajectory* initTraj(int type);
	Trajectory* initTrajV2(int type);
private:
	void getNewBScanInfo(int iBscanIndex, float& deta_x, float& deta_y);

	void OneAscan(int dir, double deta_x, double deta_y);
	void OneAscanV2(int dir, double deta_x, double deta_y, int step = 5);
};

