#pragma once

//***********************************************
// this file is used for Trajectory
//   and TrajectoryGenerator
//***********************************************

#include <string>
#include <vector>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <deque>
#include "common.h"
#include "TrajectoryCalibration.h"
#include "ScanPattern.h"
//#include "DAC_logger.h"

// enum for working model, acquiring different kinds of data
/*enum WorkingModel_e
{
    IDLE = 0,
	BACKGROUND,
    ACQUIRE,
	PREVIEW,
    PREVIEWXZ,
	PREVIEWYZ,
    FUNDUS_VIEW
};*/

// enum for trajectory point type, more refer to Trajectory analysis in documentation
enum TrajectoryPointType_e : uint8_t
{
    TP_ACQUIRE = 0,  //获得
    TP_BACKGROUND, //背景
    TP_FLYBACK,   //飞回来
	TP_SLOPE,  //坡
	TP_RAMP,  //斜坡
    TP_BAD,    //坏的
	TP_WAITSTATE  //等待
};

// struct for trajectory point
struct TrajectoryPoint_t
{
    float x;
    float y;
    TrajectoryPointType_e type;
	char print = 0;
};



// class for different kinds of trajectories
class Trajectory
{
    friend class TrajectoryGenerator;
private: 

	float m_MaxClacX = 0;
	float m_MaxClacY = 0;
	ScanPattern m_cali;

	std::vector<unsigned long> m_TriggerIndexList;//trigger 点对应index
public:
	std::deque <TrajectoryPoint_t> m_vTrajPoint; // vector to save all points in the trajectory
	//dac 直接输入数据 （DAq x Y）     channel 0 channel 1 channel 2 channel 0 channel 1 channel 2 ……
	std::vector< double> dacInputData;

	void SetScanPattern(ScanPattern &cali) {
		m_cali = cali;
	}
	bool IsChange(ScanPattern &cali) {
		if (m_cali == cali) { return false; }
		else { return true; };
	}
    size_t getTrajactoryLength() { return m_vTrajPoint.size(); }
    std::deque<TrajectoryPoint_t> getTrajactoryPoints() { return m_vTrajPoint; }
	void pushBack(float x, float y, TrajectoryPointType_e type, char print=0)
	{	
		TrajectoryPoint_t e;
		e.x = x;
		e.y = y;
		e.type = type;
		e.print = print;

			if ( abs(x) > 10  || abs(y)>10)
			{
				int i = 10;
			}
			if (abs(x) > m_MaxClacX)
			{
				m_MaxClacX = x;
			}
			if (abs(y) > m_MaxClacY)
			{
				m_MaxClacY = y;
			}
		m_vTrajPoint.push_back(e);
	}
	void AddEndPoint()
	{
		m_vTrajPoint.push_back(m_vTrajPoint[m_vTrajPoint.size()-1]);
	}
	void AddIdxPoint(int idx)
	{
		m_vTrajPoint.push_back(m_vTrajPoint[idx]);
	}
	TrajectoryPoint_t getIdxPoint(int idx)
	{
		return m_vTrajPoint[idx];
	}
	std::vector<unsigned long>  getTriggerIndexList() { return  m_TriggerIndexList; };
	void AddTriggerIndex(unsigned long long index)
	{
		m_TriggerIndexList.push_back(index);
	}
	// print counts of different types for points in the trajectory
	// only used for debugging
    void printTrajectory()
	{
		int cquCnt = 0;
		int bgrCnt = 0;
		int flybkCnt = 0;
		int badCnt = 0;
		int rampCnt = 0;
		int slopeCnt = 0;
		for(std::deque<TrajectoryPoint_t>::iterator iter=m_vTrajPoint.begin(); iter!=m_vTrajPoint.end(); ++iter) {
			switch((*iter).type) {
			case TP_ACQUIRE:
				cquCnt++;
				break;
			case TP_BACKGROUND:
				bgrCnt++;
				break;
			case TP_FLYBACK:
				flybkCnt++;
				break;
			case TP_RAMP:
				rampCnt++;
				break;
			case TP_SLOPE:
				slopeCnt++;
				break;
			case TP_BAD:
				badCnt++;
				break;
			}
		}
		std::cout<<"DEBUG: "<<__FUNCTION__<<" Trajectory total size: "<<m_vTrajPoint.size()<<"\n";
		std::cout<<"DEBUG: "<<__FUNCTION__<<" TP_ACQUIRE size: "<<cquCnt<<"\n";
		std::cout<<"DEBUG: "<<__FUNCTION__<<" TP_BACKGROUND size: "<<bgrCnt<<"\n";
		std::cout<<"DEBUG: "<<__FUNCTION__<<" TP_FLYBACK size: "<<flybkCnt<<"\n";
		std::cout<<"DEBUG: "<<__FUNCTION__<<" TP_RAMP size: "<<rampCnt<<"\n";
		std::cout<<"DEBUG: "<<__FUNCTION__<<" TP_SLOPE size: "<<slopeCnt<<"\n";
		std::cout<<"DEBUG: "<<__FUNCTION__<<" TP_BAD size: "<<badCnt<<"\n";
	}
};

// point info information for trajectory generator, track x position, y position and time on the point
struct PointInfo
{
	float x; // [v]
	float y; // [v]
	float t; // time

	PointInfo(float _x, float _y, float _t) : x(_x), y(_y), t(_t) {}
};

// class for trajectory generation
class TrajectoryGenerator
{
public:
	TrajectoryGenerator();
    TrajectoryGenerator(TrajectoryCalibration* pTrajCali, ScanPattern* pScanPatt)
    {
        setTrajectoryGenerator(pTrajCali, pScanPatt);
    }

	void setTrajectoryGenerator(TrajectoryCalibration* pTrajCali, ScanPattern* pScanPatt)
    {
        m_pTrajCali = pTrajCali;
        m_pScanPatt = pScanPatt;
		m_bXPriority = true;

		// change by tao @ 08/16/2017:
		//  change safe point to (0, 0)
		//m_fSafepX = -pScanPatt->m_fXRangeV / 2 + pScanPatt->m_fXOffsetV - 2;
		//m_fSafepY = -pScanPatt->m_fYRangeV / 2 + pScanPatt->m_fYOffsetV - 2;
		//m_fSafepX = std::min(m_fSafepX, m_fSafepY);
		//m_fSafepY = m_fSafepX;
		m_fSafepX = 0.0;
		m_fSafepY = 0.0;

		m_MaxXStep = 10.0;
		m_MaxYStep = 10.0;
		
#ifdef  __SDM__
		m_fDefStepLen = 0.03;
		m_MoreXLen = 50;
#else

		m_MoreXLen = 30;     //起始图像没有出现模糊  30   100
#endif //  __SDM__


    }

	~TrajectoryGenerator();
    //Trajectory *getTrajectory(WorkingModel_e model);
    Trajectory *initAcquireTraj();
	Trajectory* initAcquireEnfaceTraj();
	Trajectory* initGridAcquireTraj();
    Trajectory *initPreviewTraj(int previewType);
	Trajectory *initPreviewTraj();
	Trajectory *initCrossAcquireTraj();
	Trajectory *initSingleAcquireTraj();
	//Trajectory *initPreviewTraj_Repeated(int previewType);
    Trajectory *initFundusViewTraj();
	Trajectory *initBackgoundTraj();
    

	void GetDacInputData();
	//cslong 提取接口 封装为接口
	virtual Trajectory * initTraj(int type) { return NULL; };


	//使用加减速度，进行电压调整
	//m_fAccPreMoveStep ：最大运动电压步长（速度）
	//faccCnt    加急速度 次数（时间）
    //获取到拍图位置的路径（有：加  正常  减）
	//isStopEnd: true   停止在fEnd点                      点到点绝对运动
	//           false  fEnd点后启动减速运动              点到点拍图运动Ascan（）
    bool GetAscanPathPre(float fStatr, float fEnd, bool isStopEnd, std::vector <double> &path);




    bool GetPathPic(float fStatr, float fStep, int NumAscan, std::vector <double> &path, int &indexDcc);

    void CatPath(std::vector <double> &Xpath, std::vector <double> &path);

	void MergeXYPath(const std::vector <double>& Xpath, const std::vector <double>& Ypath);

	//YPoint  Y轴电压
	//数据捕获范围  beginAcqIndex <= X< endAcqIndex
	//beginAcqIndex  启动数据捕获的X的点位索引       等于开始捕获             
	//endAcqIndex    停止数据捕获的X的点位索引       等于停止捕获
	void MergeXYPath(const std::vector <double>& Xpath, double YPoint,int beginAcqIndex,int endAcqIndex = 0xffff);
protected:
	Trajectory* m_Trajectory;
	ScanPattern* m_pScanPatt;
private:
    TrajectoryCalibration* m_pTrajCali;


	//acc dacc ,准备过程运动的电压步长
	double m_fAccPreMoveStep= 0.0035;
	double m_accMinStep = 0.00004;
	double m_acc = 1.2;


	uInt_32 m_uiNumAscan;
    uInt_32 m_uiNumBscan;

	std::vector<double> smooth_point;

	int m_ulNumRepeats;
	bool m_bXPriority; // used for telling preview model, true for XZ, false for YZ

	float m_fSafepX; // x for safe position
	float m_fSafepY; // y for safe position

	float m_MaxXStep;
	float m_MaxYStep;

	//图像起始位置不清楚，糊状
	//初步定位：A轴快速到起始位置时，由于起始惯性，刚运动拍图时，运动的距离不是理论的连续均匀步长
	//          故多走一段距离，运动稳定后再拍图
	//多走的次数
	int m_MoreXLen;
	

	float  m_DaqV;//daq 触发电压（相机捕获trg）
	// creation for 5 kinds of trajectories (preview trajectory including xz preview and yz preview)
	bool createAcquireTraj();
	bool createAcquireEnfaceTraj();
	bool createGridAcquireTraj();
	bool createFundusViewTraj();
	bool createpPreviewTraj(int type);
	//add by tao @08/21/2017: acquire xz and yz at the same time
	bool createBothPreviewTraj();
	bool createBothPreviewTrajCrossPath();
	//add by Tao to add cross section and single acquire model
	bool createCrossAcquireTraj();
	bool createSingleAcquireTraj();
	//bool createpPreviewTraj_Repeated(int type);
	bool createpBackgroundTraj();

	bool generateTrajectory(float fXstart, float fXend, float fYstart, float fYend, int BScanRepeatCnt);

	//double calSafep2StartpTime(float savepX, float savepY, float startpX, float startpY, double &t1, double &x1, double &y1);
	double calPoint2PointTime(float startpX, float startpY, float endpX, float endpY, std::vector<PointInfo>& pathSites);
	void trajectoryP2P(float startpX, float startpY, float endpX, float endpY);
	void infoOneRasterBscanX(double xStart, double xEnd, double veloPositive, double veloNegetive, double aMax,
		double &t0, double &t1, double &t2, double &t3, double &t4, double &t5, double &t6,
		double &x0, double &x1, double &x2, double &x3, double &x4, double &x5, double &x6);

	void infoOneRasterBscanY(double yStart, double yEnd, double aMax, double xt0, double xt3, double xt6,
		double &t0, double &t1, double &t2, double &t3,
		double &y0, double &y1, double &y2, double &y3, double &a);

	std::vector<TrajectoryPoint_t> getOneRasterBscanPoints(double xStart, double xEnd, double yStart, double yEnd, double vxPositive, double vxNegetive, double aMax, double tUpRate,
		double xt0, double xt1, double xt2, double xt3, double xt4, double xt5, double xt6,
		double x0, double x1, double x2, double x3, double x4, double x5, double x6,
		double yt0, double yt1, double yt2, double yt3,
		double y0, double y1, double y2, double y3, double ya);

	std::vector<TrajectoryPoint_t> getOneRepeatBscanPoints(std::vector<TrajectoryPoint_t>& OneRasterBscanPoints);

	double getRasterBscanX(double xStart, double xEnd, double vxPositive, double vxNegetive, double aMax,
		double xt0, double xt1, double xt2, double xt3, double xt4, double xt5, double xt6,
		double x0, double x1, double x2, double x3, double x4, double x5, double x6,
		double t, TrajectoryPointType_e &type);

	double getRasterBscanY(double yStart, double yEnd, double ya,
		double yt0, double yt1, double yt2, double yt3,
		double y0, double y1, double y2, double y3,
		double t);

	bool generateTrajectoryAngleSnakeScan(float fXstart, float fXend, float fYstart,
		float fYend, int BScanTotalRepeatCnt, float fAngle);
	bool OneRasterAscanMoveXY(float fXstart, float fXend, float vxStep, float fYstart, float fYend, float vyStep);
	bool generateTrajectorySingleSnakeScan(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt);
	bool generateTrajectorySnakeScan(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt);

	bool generateTrajectoryExc(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt);
	bool generateTrajectoryExcV2(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt);
	bool generateTrajectoryExcV3(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt, float fAngle);
	//可以分布重复扫描数据
	//起始为运动起步电压：需要手动运动到起步电压
	bool generateTrajectoryUniDirStepByStepScan(double fXstart, double fXend, double fYstart, double fYend, int BScanTotalRepeatCnt);
	//ascanX  需要来、回两次扫描
	bool generateTrajectoryRound(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt);

	//完成X轴拍图 x轴运动
	bool OneRasterAscanX(double fXstart, double fXend, double vxStep, double fYstart, bool IsFlyBack = true);

	bool OneRasterAscanXY(double fXstart, double fXend, double vxStep,
		double fYstart, double fYend, double vyStep, bool IsFlyBack = true);

	//完成X轴拍图 x轴运动
	bool OneRasterAscanX(double fXstart,  double dXStepV, uInt_32 StepNum, double fYstart);


	bool OneRasterAscanMoveX(float fXstart, float fXend, float vxStep, float fYstart);

	//构造x、y轴电压轨迹，启、停过程采用加减速方案
	bool generateTrajectoryAcc(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt);

	bool waitTraj(double x, double y,int cnt);
protected:
	bool trajectoryP2PExc(double fXstart, double fXend, double fYstart, double fYend, double fDefStepLen = 0.0, double fMinMs =0);
	bool trajectoryP2PExcV2(float fXstart, float fXend, float fYstart, float fYend, float fDefStepLen, float fMinMs, int step);
};



