#include "TrajectoryGeneratorCircle.h"

#define max(a,b)            (((a) > (b)) ? (a) : (b))
#define PI  3.1415927

Trajectory * TrajectoryGeneratorCircle::initTraj(int type) 
{ 
		m_Trajectory = new Trajectory();
		m_Trajectory->SetScanPattern(*m_pScanPatt);
		if (type == 0)
		{ 
			createSpiralPreview();
		}
		else if (type == 1)
		{
			createSpiralAcquire();

		}
		else if (type == 2)//circle preview 
		{
			CircleTrajAllPath(0);
		}
		else if (type == 3) //circle Acquire
		{
			CircleTrajAllPath(1); 
		}
		GetDacInputData();
		return m_Trajectory;
};


void TrajectoryGeneratorCircle::createSpiralPreview()
{
	SpiralTraj(0);
}
void TrajectoryGeneratorCircle::createSpiralAcquire()
{
	SpiralTraj(1);
}

//Spiral   螺旋扫描
void TrajectoryGeneratorCircle::SpiralTraj(int type)
{

	int BscanRepeat = m_pScanPatt->m_uiNumBscanRepeat* m_pScanPatt->m_uiNumBscanAvgRepeat;;
	int Bc = m_pScanPatt->m_uiBc;
	if (type == 0)//preview
	{
		BscanRepeat = 1;
		Bc = 1;
	}

	float xScanStart;
	float yScanStart;
	float xScanEnd;
	float yScanEnd;
	GetSpiralPoint(1, xScanStart, yScanStart);
	GetSpiralPoint(m_pScanPatt->m_uiAc, xScanEnd, yScanEnd);

	TrajPonitToPoint(0, 0, xScanStart, yScanStart);
	for (int i = 0; i < Bc; ++i)
	{
		for (int j = 0; j < BscanRepeat; ++j)
		{
			SpiralTrajOnePath();
			if (i < (Bc - 1))
			{
				TrajPonitToPoint(xScanEnd, yScanEnd, xScanStart, yScanStart);
			}
			else
			{
				TrajPonitToPoint(xScanEnd, yScanEnd, 0, 0);
			}
		}
	}

}
void TrajectoryGeneratorCircle::TrajPonitToPoint(float fXstart, float fYstart,float fXend,float fYend)
{
	if(fXstart == fXend && fYstart == fYend)
	{
		for (int i = 0; i < 10; ++i)
		{
			TrajectoryPoint_t  tmp;
			tmp.x = fXstart;
			tmp.y = fYend;
			tmp.type = TP_FLYBACK;
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		return;
	}
	trajectoryP2PExc(fXstart, fXend, fYstart, fYend);

}
void TrajectoryGeneratorCircle::SpiralTrajOnePath()
{
	float x = 0;
	float y = 0;
	for (int i = 1; i <= m_pScanPatt->m_uiAc; ++i)
	{
		GetSpiralPoint(i, x, y);
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
	}
}

void TrajectoryGeneratorCircle::GetSpiralPoint(int index, float &x, float &y)
{
	x = (m_pScanPatt->m_fRi + ((m_pScanPatt->m_fRo - m_pScanPatt->m_fRi)*(index - 1) / m_pScanPatt->m_uiAc))
		*cos(m_pScanPatt->m_uiNs*2 * PI*(index - 1) / m_pScanPatt->m_uiAc + m_pScanPatt->m_fPc) + m_pScanPatt->m_fXc;
	y = (m_pScanPatt->m_fRi + ((m_pScanPatt->m_fRo - m_pScanPatt->m_fRi)*(index - 1) / m_pScanPatt->m_uiAc))
		*sin(m_pScanPatt->m_uiNs * 2 * PI*(index - 1) / m_pScanPatt->m_uiAc + m_pScanPatt->m_fPc) + m_pScanPatt->m_fYc;
}

/////////////////////////////////////////////////////////////////////////////////////// Circular scanning processing

// obtain the point position P(X,Y) in a circle
void TrajectoryGeneratorCircle::GetCirclePoint(int index, float r,float &x, float &y) 
{
	x = r*cos( 2 * PI*(index - 1) / m_pScanPatt->m_uiAc + m_pScanPatt->m_fPc) + m_pScanPatt->m_fXc;
	y = r * sin(2 * PI*(index - 1) / m_pScanPatt->m_uiAc + m_pScanPatt->m_fPc) + m_pScanPatt->m_fYc;;
}

// obtain all the points in a circle 
void TrajectoryGeneratorCircle::CircleTrajOnePath(float fR)
{
	float x = 0;
	float y = 0;
	for (int i = 1; i <= m_pScanPatt->m_uiAc; ++i)
	{
		GetCirclePoint(i, fR, x, y);
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
	}
}
//Circle  园扫描
// calculate all the radius of the scannning circles
//type 0 :preview
//type 1 :Acquire
void TrajectoryGeneratorCircle::CircleTrajAllPath(int type)
{
	float Ro = m_pScanPatt->m_fRo;
	float Ri = m_pScanPatt->m_fRi;
	int BScan = m_pScanPatt->m_uiBc;

	
	float StepLen = 0;
	if (BScan == 1)
	{
		StepLen = (Ro - Ri);
	}
	else
	{
		StepLen = (Ro - Ri)/(BScan - 1);
	}

	int BscanRepeat = m_pScanPatt->m_uiNumBscanRepeat* m_pScanPatt->m_uiNumBscanAvgRepeat;
	if (type == 0)//preview
	{
		BScan = 1;
		StepLen = 1;
		Ro = Ri;
		BscanRepeat = 1;
	}
	//到起点
	float x = 0, y = 0;
	GetCirclePoint(1, Ri, x, y);
	TrajPonitToPoint(0, 0, x, y);
	for (int i = 0; i < BScan; ++i)
	{
		float r = Ri + StepLen * i;

		GetCirclePoint(m_pScanPatt->m_uiAc, r, x, y);
		for (int j = 0; j < BscanRepeat;++j)
		{
			CircleTrajOnePath(r);
			//启动一个TP_FLYBACK，启动拍照信号
			TrajPonitToPoint(x,y,x,y);
		}
		
		//第i 到 i+1
		if (i + 1 < BScan)
		{

			float x2 = 0, y2 = 0;
			GetCirclePoint(1, Ri + StepLen * (i+1), x2, y2);
			TrajPonitToPoint(x, y, x2, y2);//move
		}
	}
	GetCirclePoint(m_pScanPatt->m_uiAc, Ro, x, y);
	TrajPonitToPoint(x, y, 0, 0);
}