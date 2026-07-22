#pragma once
#include "Trajectory.h"
#include "ScanPattern.h"


class TrajectoryGeneratorCircle :public TrajectoryGenerator
{
public:
	//TrajectoryGeneratorCircle() { TrajectoryGenerator(); };
	TrajectoryGeneratorCircle() {};
	TrajectoryGeneratorCircle(TrajectoryCalibration* pTrajCali, ScanPattern* pScanPatt)
	{
		TrajectoryGenerator(pTrajCali, pScanPatt);
	}

	//type 0  spiral prevew
	//type 1  spiral Acquire
	virtual Trajectory * initTraj(int type);
private:
	void  createSpiralAcquire();
	void  createSpiralPreview();
	void TrajPonitToPoint(float x1, float y1, float x2, float y2);
	void SpiralTrajOnePath();
	void GetSpiralPoint(int index, float &x, float &y);
	void GetCirclePoint(int index, float r, float &x, float &y);
	void CircleTrajOnePath(float fR);
	void CircleTrajAllPath(int type);
	void SpiralTraj(int type);
};

