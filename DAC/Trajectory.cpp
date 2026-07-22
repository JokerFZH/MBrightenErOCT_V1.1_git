#include "Trajectory.h"
#include <cmath>
#include <windows.h>
#include <assert.h>
//#include "DAC_logger.h"
#include "util.h"
#include <fstream>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
#include "../Util/readini.h"
using namespace log4cplus;
using namespace log4cplus::helpers;
static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

#define scale2one(a, b, c) ((a-c)/(b-c))


TrajectoryGenerator::TrajectoryGenerator()
{
#ifdef  __SDM__
	m_fDefStepLen = 0.0005;//0.01
	m_DaqV = 2.5;
#endif //  __SDM__

	
}
TrajectoryGenerator::~TrajectoryGenerator() 
{
	int dd = 0;
}


Trajectory* TrajectoryGenerator::initAcquireTraj(){
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createAcquireTraj();
	GetDacInputData();
    return m_Trajectory;
}
Trajectory* TrajectoryGenerator::initAcquireEnfaceTraj() {
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createAcquireEnfaceTraj();
	GetDacInputData();
	return m_Trajectory;
}

Trajectory* TrajectoryGenerator::initGridAcquireTraj() {
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createGridAcquireTraj();
	GetDacInputData();
	return m_Trajectory;
}


Trajectory* TrajectoryGenerator::initPreviewTraj(int previewType){
	// previewType: 0 for xz preview, 1 for yz preview
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createpPreviewTraj(previewType);

	GetDacInputData();
    return m_Trajectory;
}

//add by tao @08/21/2017: acquire xz and yz at the same time
Trajectory* TrajectoryGenerator::initPreviewTraj()
{
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createBothPreviewTraj();
	GetDacInputData();
	return m_Trajectory;
}

//add by Tao 01/04/2017
Trajectory* TrajectoryGenerator::initCrossAcquireTraj()
{
	//add by tao to add the Cross section mode
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createCrossAcquireTraj();
	GetDacInputData();
	return m_Trajectory;
}

//add by Tao 01/04/2017
Trajectory* TrajectoryGenerator::initSingleAcquireTraj()
{
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createSingleAcquireTraj();
	GetDacInputData();
	return m_Trajectory;
}
/*
Trajectory* TrajectoryGenerator::initPreviewTraj_Repeated(int previewType){
	// previewType: 0 for xz preview, 1 for yz preview
	m_Trajectory = new Trajectory();
	createpPreviewTraj_Repeated(previewType);
	DAC_LOGGER_INFO << __FUNCTION__ << "\t\t initPreviewTraj done";
	return m_Trajectory;
}
*/

Trajectory* TrajectoryGenerator::initFundusViewTraj(){
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createFundusViewTraj();
	GetDacInputData();
    return m_Trajectory;
}

Trajectory* TrajectoryGenerator::initBackgoundTraj(){
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);
	createpBackgroundTraj();
	GetDacInputData();
	return m_Trajectory;
}

//3d 模式调用
bool TrajectoryGenerator::createAcquireTraj()
{
	//float fXstart = - m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	//float fXend = m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	//float fYstart = - m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;	
	//float fYend = m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	//增加方向控制
	float fXstart = -m_pScanPatt->m_iXDir* m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fXend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fYstart = -m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	float fYend = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;



	m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
    m_uiNumBscan = m_pScanPatt->m_uiNumBscan;

	//debug @Tao 09/30/16
	//DAC_LOGGER_DEBUG<<__FUNCTION__<<"fXstart: "<<fXstart<<"fXend: "<<fXend<<"fYstart: "<<fYstart<<"fYend: "<<fYend;

	// add by @Tao 09/30/16: This means the start value of B scan repeat and Bscan average repeat is 1!;
	//bool re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	//bool re = generateTrajectoryAcc(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	
	//round test
	//平滑
	//bool re = generateTrajectory(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	bool re=false;
	//if (m_pScanPatt->m_uiNumBscanRepeat > 10)
	//{
	//	re = generateTrajectoryRound(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	//}
	//else
	{
		//re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat)
	}


	return generateTrajectoryUniDirStepByStepScan(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);

	//OCTA
	if (m_pScanPatt->m_uiNumBscanRepeat == 3 || m_pScanPatt->m_uiNumPixel > 4096)
	{
		re = generateTrajectoryExcV2(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	}
	else
	{
		re = generateTrajectorySnakeScan(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	}

	//


	return re;
}
bool TrajectoryGenerator::createAcquireEnfaceTraj()
{
	//增加方向控制
	float fXstart = -m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fXend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fYstart = -m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	float fYend = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;

	m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
	m_uiNumBscan = m_pScanPatt->m_uiNumBscan;

	return generateTrajectorySnakeScan(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
}

bool TrajectoryGenerator::createGridAcquireTraj()
{
	float fXstart = -m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fXend = m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fYstart = -m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	float fYend = m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;

	m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
	m_uiNumBscan = m_pScanPatt->m_uiNumBscan/2;
	m_bXPriority = true;
	//debug @Tao 09/30/16
	//DAC_LOGGER_DEBUG<<__FUNCTION__<<"fXstart: "<<fXstart<<"fXend: "<<fXend<<"fYstart: "<<fYstart<<"fYend: "<<fYend;

	// add by @Tao 09/30/16: This means the start value of B scan repeat and Bscan average repeat is 1!;
	bool re = generateTrajectoryUniDirStepByStepScan(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);

	m_bXPriority = false;

	// add by @Tao 09/30/16: This means the start value of B scan repeat and Bscan average repeat is 1!;
	re |= generateTrajectoryUniDirStepByStepScan(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);

	return re;
}


bool TrajectoryGenerator::createFundusViewTraj()
{
	float fXstart = - m_pScanPatt->m_fXRangeV / 2 + m_pTrajCali->m_fFundusXOffsetV;
	float fXend = m_pScanPatt->m_fXRangeV / 2 + m_pTrajCali->m_fFundusXOffsetV;
	float fYstart = - m_pScanPatt->m_fYRangeV / 2 + m_pTrajCali->m_fFundusYOffsetV;	
	float fYend = m_pScanPatt->m_fYRangeV / 2 + m_pTrajCali->m_fFundusYOffsetV;

	m_uiNumAscan = m_pTrajCali->m_iFundusViewAScan;
	m_uiNumBscan = m_pTrajCali->m_iFundusViewAScan;
	
	bool re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, 1);
	return re;
}

bool TrajectoryGenerator::createpPreviewTraj(int type)
{
	float fXstart, fXend, fYstart, fYend;
	if(type == 0) {
		//XZ	
		fXstart = -m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
		fXend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
		fYstart = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYOffsetV;
		fYend = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYOffsetV;
		m_bXPriority = true;
	}else{
		//YZ
		fXstart = -m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
		fXend = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
		fYstart = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXOffsetV;
		fYend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXOffsetV;
		m_bXPriority = false;
	}
	printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	m_uiNumAscan = m_pTrajCali->m_iPreviewAScan;
    m_uiNumBscan = 1;
	bool re = generateTrajectoryExcV2(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat);
	//bool re = generateTrajectoryAcc(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat);
	return re;
}

static float degToRad(float deg)
{
	return deg * M_PI / 180.0f;
}
static void rotatePoint(float& x, float& y, float angleRad)
{
	float c = cos(angleRad);
	float s = sin(angleRad);
	float nx = x * c + y * s;
	float ny = -x * s + y * c;

	x = nx;
	y = ny;
}

//add by tao @08/21/2017: acquire xz and yz at the same time
bool TrajectoryGenerator::createBothPreviewTrajCrossPath()
{
	float fXstart, fXend, fYstart, fYend;
	//using the same num of Ascan and Bscan for XZ and YZ
	//cslong  
	//m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
	m_uiNumAscan = m_pTrajCali->m_iPreviewAScan;
	m_uiNumBscan = 1;

	//create cross section trajectory
	//XZ
	//fXstart = -m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	//fXend = m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	//fYstart = m_pScanPatt->m_fYOffsetV;
	//fYend = m_pScanPatt->m_fYOffsetV;
	fXstart = -m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fXend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fYstart = m_pScanPatt->m_fYOffsetV;
	fYend = m_pScanPatt->m_fYOffsetV;
	m_bXPriority = true;
	printf("--------------------XZ cross section line------------------------------");
	printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	bool xz_re = generateTrajectoryExcV3(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat, m_pScanPatt->m_fAngle);
	//bool xz_re = generateTrajectoryExcV2(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat);
	
	

	//YZ
	fXstart = -m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	fXend = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	fYstart = m_pScanPatt->m_fXOffsetV;
	fYend = m_pScanPatt->m_fXOffsetV;
	m_bXPriority = false;
	float angle = -(m_pScanPatt->m_fAngle);
	printf("--------------------YZ cross section line------------------------------");
	printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	bool yz_re = generateTrajectoryExcV3(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat, angle);
	//bool yz_re = generateTrajectoryExcV2(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat);

	return xz_re && yz_re;
	return true;

}
//正常运行 acc 效率高
bool TrajectoryGenerator::createBothPreviewTraj()
{
	//test  
	return createBothPreviewTrajCrossPath();

	if ((m_pTrajCali->m_logFlag & 0x20) != 0)
	{
		return createBothPreviewTrajCrossPath();
	}
	float fXstart, fXend, fYstart, fYend;
	//using the same num of Ascan and Bscan for XZ and YZ
	//cslong  
	m_uiNumAscan = m_pTrajCali->m_iPreviewAScan;
	m_uiNumBscan = 1;

	//create cross section trajectory
	//XZ
	fXstart = -m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fXend = m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fYstart = m_pScanPatt->m_fYOffsetV;
	fYend = m_pScanPatt->m_fYOffsetV;
	m_bXPriority = true;


	double tUpRate = 1.0 / ((double)m_pTrajCali->m_uiUpdateRate);
	double vxPositive = (fXend - fXstart) / (m_uiNumAscan * m_pTrajCali->m_fExposureTime);
	// change by tao @08/16/2017 for change the fly back speed 1->4 times
	double vxNegetive = 7200;//vxPositive;//vxPositive*3.0;   ss 7200
	double aMax = m_pTrajCali->m_fTrajAMax;
	double xt0 = 0, xt1 = 0, xt2 = 0, xt3 = 0, xt4 = 0, xt5 = 0, xt6 = 0; // time for 6 points in x direction in one B scan, more refer to Trajectory analysis in documentation
	double x0 = 0, x1 = 0, x2 = 0, x3 = 0, x4 = 0, x5 = 0, x6 = 0; // x position for 6 points in x direction in one B scan, more refer to Trajectory analysis in documentation


	if (vxPositive > m_pTrajCali->m_fTrajVMax || vxNegetive > m_pTrajCali->m_fTrajVMax)
	{
		throw std::invalid_argument("generateTrajectory velocity is larger than max error");
	}

	infoOneRasterBscanX(fXstart, fXend, vxPositive, vxNegetive, aMax,
		xt0, xt1, xt2, xt3, xt4, xt5, xt6,
		x0, x1, x2, x3, x4, x5, x6);

	double yBase = 0;
	double yGap = (fYend - fYstart) / m_uiNumBscan; // y distance between start points of two B scan
	double yt0, yt1, yt2, yt3; // time for 6 points in one B scan, more refer to Trajectory analysis in documentation
	double y0, y1, y2, y3; // x position for 6 points in y direction in one B scan, more refer to Trajectory analysis in documentation
	double ya = 0; // acceleration in y direction

	infoOneRasterBscanY(yBase, yGap, aMax, xt0, xt3, xt6,
		yt0, yt1, yt2, yt3,
		y0, y1, y2, y3, ya);


	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan

	double t = 0.0;
	float x, y;
	TrajectoryPointType_e type = TP_BAD;
	TrajectoryPoint_t point;

	//release x of one raster B scan
	//this->m_vData.swap(std::vector<uint16_t>());
	this->smooth_point.swap(std::vector<double>());
	while (t <= xt3)
	{
		// calculate x, y and type at time t
		x = getRasterBscanX(fXstart, fXend, vxPositive, vxNegetive, aMax,
			xt0, xt1, xt2, xt3, xt4, xt5, xt6,
			x0, x1, x2, x3, x4, x5, x6,
			t, type);

		y = getRasterBscanY(yBase, yGap, ya,
			yt0, yt1, yt2, yt3,
			y0, y1, y2, y3,
			t);
		point.x = x;
		point.y = y;
		point.type = type;
		OneRasterBscanPoints.push_back(point);
		t += tUpRate;
	}
	normalizeToMinMax(OneRasterBscanPoints, this->smooth_point);

	trajectoryP2P(m_fSafepX, m_fSafepY, x0, fYstart);
	for (int i = 0; i < OneRasterBscanPoints.size(); i++)
	{
		x = OneRasterBscanPoints[i].x;
		y = OneRasterBscanPoints[i].y + fYstart;
		type = OneRasterBscanPoints[i].type;

		if (m_bXPriority) {
			m_Trajectory->pushBack(x, y, type);
		}
		else {
			m_Trajectory->pushBack(y, x, type);
		}
	}
	float yScanEnd = fYstart + m_uiNumBscan * yGap;
	float firstXEnd = x3;
	float firstYEnd = yScanEnd;

	//YZ
	fXstart = -m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	fXend = m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	fYstart = m_pScanPatt->m_fXOffsetV;
	fYend = m_pScanPatt->m_fXOffsetV;
	m_bXPriority = false;

	//generateTrajectoryPreview(fXstart, fXend, fYstart, fYend, 1);
	vxPositive = (fXend - fXstart) / (m_uiNumAscan * m_pTrajCali->m_fExposureTime);
	if (vxPositive > m_pTrajCali->m_fTrajVMax || vxNegetive > m_pTrajCali->m_fTrajVMax)
	{
		throw std::invalid_argument("generateTrajectory velocity is larger than max error");
	}

	infoOneRasterBscanX(fXstart, fXend, vxPositive, vxNegetive, aMax,
		xt0, xt1, xt2, xt3, xt4, xt5, xt6,
		x0, x1, x2, x3, x4, x5, x6);

	yBase = 0;
	yGap = (fYend - fYstart) / m_uiNumBscan; // y distance between start points of two B scan

	infoOneRasterBscanY(yBase, yGap, aMax, xt0, xt3, xt6,
		yt0, yt1, yt2, yt3,
		y0, y1, y2, y3, ya);
	OneRasterBscanPoints.clear();
	t = 0.0;
	//release x of one raster B scan
	//this->m_vData.swap(std::vector<uint16_t>());
	this->smooth_point.swap(std::vector<double>());
	while (t <= xt3)
	{
		// calculate x, y and type at time t
		x = getRasterBscanX(fXstart, fXend, vxPositive, vxNegetive, aMax,
			xt0, xt1, xt2, xt3, xt4, xt5, xt6,
			x0, x1, x2, x3, x4, x5, x6,
			t, type);

		y = getRasterBscanY(yBase, yGap, ya,
			yt0, yt1, yt2, yt3,
			y0, y1, y2, y3,
			t);
		point.x = x;
		point.y = y;
		point.type = type;
		OneRasterBscanPoints.push_back(point);
		t += tUpRate;
	}

	normalizeToMinMax(OneRasterBscanPoints, this->smooth_point);

    trajectoryP2P(firstYEnd,firstXEnd , x0, fYstart);

	for (int i = 0; i < OneRasterBscanPoints.size(); i++)
	{
		x = OneRasterBscanPoints[i].x;
		y = OneRasterBscanPoints[i].y + fYstart;
		type = OneRasterBscanPoints[i].type;

		if (m_bXPriority) {
			m_Trajectory->pushBack(x, y, type);
		}
		else {
			m_Trajectory->pushBack(y, x, type);
		}
	}
	yScanEnd = fYstart + m_uiNumBscan * yGap;
	trajectoryP2P(x3, yScanEnd, m_fSafepX, m_fSafepY);

	return true;
}

//add by Tao 01/04/2017 for cross acquire
bool TrajectoryGenerator::createCrossAcquireTraj()
{
	float fXstart, fXend, fYstart, fYend;
	//using the same num of Ascan and Bscan for XZ and YZ
	m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
	m_uiNumBscan = 1;

	//create cross section trajectory
	//XZ
	fXstart = -m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fXend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fYstart = m_pScanPatt->m_fYOffsetV;
	fYend = m_pScanPatt->m_fYOffsetV;
	m_bXPriority = true;
	printf("--------------------XZ cross section line------------------------------");
	printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	//bool xz_re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat*m_pScanPatt->m_uiNumBscanRepeat );
	//bool xz_re = generateTrajectoryAcc(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat * m_pScanPatt->m_uiNumBscanRepeat);
	bool xz_re = generateTrajectoryExcV2(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat * m_pScanPatt->m_uiNumBscanRepeat);

	//YZ
	fXstart = -m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	fXend = m_pScanPatt->m_iYDir * m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
	fYstart = m_pScanPatt->m_fXOffsetV;
	fYend = m_pScanPatt->m_fXOffsetV;
	m_bXPriority = false;
	printf("--------------------YZ cross section line------------------------------");
	printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	//bool yz_re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat * m_pScanPatt->m_uiNumBscanRepeat);
	//bool yz_re = generateTrajectoryAcc(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat*m_pScanPatt->m_uiNumBscanRepeat );
	bool yz_re = generateTrajectoryExcV2(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanAvgRepeat * m_pScanPatt->m_uiNumBscanRepeat);
	return xz_re&&yz_re;
}

bool dacReadAngleFromFile(std::string filename, int& open, float& angle) 
{
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> open >> angle) {
		return true;
	}
	else {
		return false;
	}
}

//add by Tao 01/04/2017 for single line acquire
bool TrajectoryGenerator::createSingleAcquireTraj()
{
	float fXstart, fXend, fYstart, fYend;
	//using the same num of Ascan and Bscan for XZ and YZ
	m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
	m_uiNumBscan = 1;
	//create single line trajectory
	//XZ
	fXstart = -m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fXend = m_pScanPatt->m_iXDir * m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	fYstart = m_pScanPatt->m_fYOffsetV;
	fYend = m_pScanPatt->m_fYOffsetV;
	m_bXPriority = true;
	printf("--------------------XZ single line------------------------------");
	printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	//bool re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	//bool re = generateTrajectoryAcc(fXstart, fXend, fYstart, fYend, 1*m_pScanPatt->m_uiNumBscanRepeat  * m_pScanPatt->m_uiNumBscanAvgRepeat);
	int aOpen = 1;
	//float aAngle = 0.0;
	//dacReadAngleFromFile("c:\\tmp\\dac_angle.txt", aOpen, aAngle);
	bool re;
	if (aOpen) {
		re = generateTrajectoryAngleSnakeScan(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat, m_pScanPatt->m_fAngle);
	}
	else {
		re = generateTrajectorySnakeScan(fXstart, fXend, fYstart, fYend, 1 * m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat);
	}
	return re;
}
/*
bool TrajectoryGenerator::createpPreviewTraj_Repeated(int type)
{
	float fXstart, fXend, fYstart, fYend;
	if(type == 0) {
		//XZ	
		fXstart = - m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
		fXend = m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
		fYstart = m_pScanPatt->m_fYOffsetV;
		fYend = m_pScanPatt->m_fYOffsetV;
		m_bXPriority = true;
	}else{
		//YZ
		fXstart = - m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
		fXend = m_pScanPatt->m_fYRangeV / 2 + m_pScanPatt->m_fYOffsetV;
		fYstart = m_pScanPatt->m_fXOffsetV;
		fYend = m_pScanPatt->m_fXOffsetV;
		m_bXPriority = false;
	}
	//printf("fXstart: %f, fYstart: %f, fXend: %f, fYend: %f.\n", fXstart, fYstart, fXend, fYend);
	m_uiNumAscan = m_pTrajCali->m_iPreviewAScan;
	m_uiNumBscan = 1;

	bool re = generateTrajectory(fXstart, fXend, fYstart, fYend, m_pScanPatt->m_uiNumBscanAvgRepeat);
	return re;
}

*/
bool TrajectoryGenerator::createpBackgroundTraj()
{
	float fXstart = - m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fXend = m_pScanPatt->m_fXRangeV / 2 + m_pScanPatt->m_fXOffsetV;
	float fYstart = - m_pTrajCali->m_fYMaxV;
	//revised by @Tao 09/30/2016, this is an error
	float fYend = - m_pTrajCali->m_fYMaxV;
	//float fYend =  m_pTrajCali->m_fYMaxV;

	m_uiNumAscan = m_pTrajCali->m_iBackgroundAScan;
	m_uiNumBscan = 1;
	m_bXPriority = true;
	bool re = generateTrajectoryExc(fXstart, fXend, fYstart, fYend, 1);
	//bool re = generateTrajectoryAcc(fXstart, fXend, fYstart, fYend, 1);
	return re;
}


// add all points from end position to safe position
double TrajectoryGenerator::calPoint2PointTime(float startpX, float startpY, float endpX, float endpY, std::vector<PointInfo>& pathSites)
{
	int xdir, ydir;
	if (endpX-startpX >= 0)
		xdir = 1;
	else
		xdir = -1;

	if (endpY-startpY >= 0)
		ydir = 1;
	else
		ydir = -1;

	float maxDelta = max(abs(startpX-endpX), abs(startpY-endpY));
	float vmax = m_pTrajCali->m_fTrajVMax;
	float amax = m_pTrajCali->m_fTrajAMax;

	if (maxDelta <= vmax * vmax / amax)
	{
		// just need to speed up and down
		float x1, y1, t1;
		t1 = sqrt(maxDelta / amax); // 2 * 0.5att == d 
		x1 = (startpX + endpX) / 2;
		y1 = (startpY + endpY) / 2;
		PointInfo site1(x1, y1, t1);
		pathSites.push_back(site1);
		return 2 * t1;

	} else {
		// distance is too large, need speed up, const v, and speed down
		float x1, y1, t1, x2, y2, t2;
		//float d1x = vmax * vmax / (2 * abs(startpX-endpX) / maxDelta * amax); // d = v2/2a
		//float d1y = vmax * vmax / (2 * abs(startpY-endpY) / maxDelta * amax); // d = v2/2a
		t1 = vmax / amax;
		float d1x = 0.5 * abs(startpX-endpX) / maxDelta * amax * t1 * t1; // d=0.5att
		float d1y = 0.5 * abs(startpY-endpY) / maxDelta * amax * t1 * t1; // d=0.5att

		//DAC_LOGGER_DEBUG << __FUNCTION__<<" abs(startpX-endpX): "<<abs(startpX-endpX)<<" abs(startpY-endpY): "<<abs(startpY-endpY)<<" maxDelta: "<<maxDelta;

		float d2x = abs(startpX-endpX) - 2 * d1x;
		float d2y = abs(startpY-endpY) - 2 * d1y;

		if (d2x < 0 || d2y < 0)
		{
			throw std::invalid_argument("calPoint2PointTime with const speed distance error");
		}

		t2 = t1 + max(d2x, d2y) / vmax;

		x1 = startpX + xdir * d1x;
		y1 = startpY + ydir * d1y;
		x2 = startpX + xdir * (d1x + d2x);
		y2 = startpY + ydir * (d1y + d2y);

		//DAC_LOGGER_DEBUG << __FUNCTION__<<" d1x: "<<d1x<<" d1y: "<<d1y<<" d2x: "<<d2x<<" d2y: "<<d2y<<" t1: "<<t1<<" t2: "<<t2;

		PointInfo site1(x1, y1, t1);
		PointInfo site2(x2, y2, t2);
		pathSites.push_back(site1);
		pathSites.push_back(site2);

		return t2 + t1; // t1 + t2-t1 + t1 
	}
}

/*
double TrajectoryGenerator::calSafep2StartpTime(float savepX, float savepY, float startpX, float startpY, double &t1, double &x1, double &y1)

{
	float maxDelta = max(startpX-savepX, startpY-savepY);
	//assert(maxDelta < m_pTrajCali->m_fTrajVMax * m_pTrajCali->m_fTrajVMax / m_pTrajCali->m_fTrajAMax);
	float vmax = m_pTrajCali->m_fTrajVMax;
	float amax = m_pTrajCali->m_fTrajAMax;

	if (maxDelta > vmax * vmax / amax)
	{ // d>v2/a
		DAC_LOGGER_ERROR << __FUNCTION__ << "savepX: " << savepX << "savepY: " << savepY << "startpX: " << startpX << "startpY: " << startpY;
		DAC_LOGGER_ERROR << __FUNCTION__<<"\t\t " << "distance between safe point and start point is two large for just acceleration" << "  maxdelta:" <<maxDelta;
		throw std::invalid_argument("distance between safe point and start point is two large for just acceleration");
	}
	t1 = sqrt(maxDelta / m_pTrajCali->m_fTrajAMax); // 2 * 0.5att == d
	x1 = (savepX + startpX) / 2;
	y1 = (savepY + startpY) / 2;
	return 2 * t1;
}
*/

// add points from point to point, (startpX, startpY) to (endpX, endpY)
void TrajectoryGenerator::trajectoryP2P(float startpX, float startpY, float endpX, float endpY)
{
	int xdir, ydir; // x, y direction
	if (endpX-startpX >= 0)
		xdir = 1;
	else
		xdir = -1;

	if (endpY-startpY >= 0)
		ydir = 1;
	else
		ydir = -1;

	float deltaX = abs(startpX-endpX);
	float deltaY = abs(startpY-endpY);
	float maxDelta = max(deltaX, deltaY);

	std::vector<PointInfo> pathSites; // points where moving mode changes, one point for just acceleration and deceleration, two for acceleration, uniform velocity and deceleration
	double tTotal = calPoint2PointTime(startpX, startpY, endpX, endpY, pathSites);

	//DAC_LOGGER_DEBUG << __FUNCTION__<<" startpX: "<<startpX<<" startpY: "<<startpY<<" endpX: "<<endpX<<" endpY: "<<endpY << " pointCnt:" << pathSites.size();
	
	/*
	for (int i = 0; i < pathSites.size(); i++)
	{
		DAC_LOGGER_DEBUG << __FUNCTION__<<" pathSites[i].x: "<<pathSites[i].x<<" pathSites[i].y: "<<pathSites[i].y;
	}
	*/

	double tUpdate = 1.0/((double)m_pTrajCali->m_uiUpdateRate); // time between two points, time for update one point
	double t = 0.0; // time to track the whole procedure
	float x, y; // x, y position at time t
	while (t < tTotal)
	{
		double ax = (deltaX / maxDelta) * m_pTrajCali->m_fTrajAMax; // acceleration for x direction, if deltaX > deltaY, ax == m_pTrajCali->m_fTrajAMax
		double ay = (deltaY / maxDelta) * m_pTrajCali->m_fTrajAMax; // acceleration for y direction
		if (pathSites.size() == 1)
		{
			// just acceleration and deceleration
			PointInfo site1 = pathSites[0];
			if (t < site1.t)
			{
				// acceleration
				x = startpX + xdir * 0.5 * ax * t * t; // d = 0.5att
				y = startpY + ydir * 0.5 * ay * t * t; // d = 0.5att
			} else if (site1.t <= t && t <= tTotal)
			{
				// deceleration
				x = site1.x + xdir * (ax * site1.t * (t - site1.t) - 0.5 * ax * (t - site1.t) * (t - site1.t)); // x = x1 - (vt - 0.5att)
				y = site1.y + ydir * (ay * site1.t * (t - site1.t) - 0.5 * ay * (t - site1.t) * (t - site1.t)); // x = x1 - (vt - 0.5att)
			} else
			{
				throw std::invalid_argument("trajectoryEndp2Safep time error 1");
			}
		}
		else if (pathSites.size() == 2)
		{
			// acceleration, uniform velocity and deceleration
			PointInfo site1 = pathSites[0];
			PointInfo site2 = pathSites[1];
			if (t <= site1.t)
			{
				// acceleration
				x = startpX + xdir * 0.5 * ax * t * t; // d = 0.5att
				y = startpY + ydir * 0.5 * ay * t * t; // d = 0.5att
			} 
			else if (site1.t < t && t <= site2.t)
			{
				// uniform velocity
				x = site1.x + xdir * ax * site1.t * (t - site1.t); // x = x1 + vt
				y = site1.y + ydir * ay * site1.t * (t - site1.t); // x = x1 + vt
			}
			else if (site2.t < t && t <= tTotal)
			{
				// deceleration
				x = site2.x + xdir * (ax * site1.t * (t - site2.t) - 0.5 * ax * (t - site2.t) * (t - site2.t)); // x = x1 - (vt - 0.5att)
				y = site2.y + ydir * (ay * site1.t * (t - site2.t) - 0.5 * ay * (t - site2.t) * (t - site2.t)); // x = x1 - (vt - 0.5att)
			}
			else
			{
				throw std::invalid_argument("trajectoryEndp2Safep time error 2");
			}
		} else {
			throw std::invalid_argument("trajectoryEndp2Safep pathSites size error");
		}

		// x, y value may exchange for yz preview mode
		if(m_bXPriority){
			m_Trajectory->pushBack(x,y,TP_SLOPE);
		} else {
			m_Trajectory->pushBack(y,x,TP_SLOPE);
		}
		t += tUpdate;
	}
}



std::vector<TrajectoryPoint_t> TrajectoryGenerator::getOneRepeatBscanPoints(std::vector<TrajectoryPoint_t>& OneRasterBscanPoints)
{
	std::vector<TrajectoryPoint_t> OneRepeatBscanPoints = OneRasterBscanPoints;
	for (int i = 0; i < OneRepeatBscanPoints.size(); i++)
	{
		OneRepeatBscanPoints[i].y = 0;
	}
	return OneRepeatBscanPoints;
}


bool TrajectoryGenerator::generateTrajectory(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{
	double tUpRate = 1.0/((double)m_pTrajCali->m_uiUpdateRate);
	double vxPositive = (fXend-fXstart) / (m_uiNumAscan*m_pTrajCali->m_fExposureTime); 
	// change by tao @08/16/2017 for change the fly back speed 1->4 times
	double vxNegetive = 7200;//vxPositive;//vxPositive*3.0;
	double aMax = m_pTrajCali->m_fTrajAMax;
	double xt0=0, xt1=0, xt2=0, xt3=0, xt4=0, xt5=0, xt6=0; // time for 6 points in x direction in one B scan, more refer to Trajectory analysis in documentation
	double x0=0, x1=0, x2=0, x3=0, x4=0, x5=0, x6=0; // x position for 6 points in x direction in one B scan, more refer to Trajectory analysis in documentation


	if (vxPositive > m_pTrajCali->m_fTrajVMax || vxNegetive > m_pTrajCali->m_fTrajVMax)
	{
		throw std::invalid_argument("generateTrajectory velocity is larger than max error");
	}

	infoOneRasterBscanX(fXstart, fXend, vxPositive, vxNegetive, aMax,
		xt0, xt1, xt2, xt3, xt4, xt5, xt6,
		x0, x1, x2, x3, x4, x5, x6);
	
	double yBase = 0;
	double yGap = (fYend - fYstart) / m_uiNumBscan; // y distance between start points of two B scan
	double yt0, yt1, yt2, yt3; // time for 6 points in one B scan, more refer to Trajectory analysis in documentation
	double y0, y1, y2, y3; // x position for 6 points in y direction in one B scan, more refer to Trajectory analysis in documentation
	double ya = 0; // acceleration in y direction

	infoOneRasterBscanY(yBase, yGap, aMax, xt0, xt3, xt6,
		yt0, yt1, yt2, yt3,
		y0, y1, y2, y3, ya);


	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan
	OneRasterBscanPoints = getOneRasterBscanPoints(fXstart, fXend, yBase, yGap, vxPositive, vxNegetive, aMax, tUpRate,
		xt0, xt1, xt2, xt3, xt4, xt5, xt6,
		x0, x1, x2, x3, x4, x5, x6,
		yt0, yt1, yt2, yt3,
		y0, y1, y2, y3, ya);
	normalizeToMinMax(OneRasterBscanPoints, this->smooth_point);

	std::vector<TrajectoryPoint_t> OneRepeatBscanPoints;
	if (BScanTotalRepeatCnt > 1)
	{
		OneRepeatBscanPoints = getOneRepeatBscanPoints(OneRasterBscanPoints);
	}


	trajectoryP2P(m_fSafepX, m_fSafepY, x0, fYstart);

	int numScanCnt = 0;
	double yAscanSatrt;
	float x, y;
	TrajectoryPointType_e type;

	while(numScanCnt < m_uiNumBscan)
	{
		yAscanSatrt = fYstart + numScanCnt * yGap;

		// add repeat scan here
		for(int i = 0; i < BScanTotalRepeatCnt - 1; i++)
		{
			for (int i =0; i < OneRepeatBscanPoints.size(); i++)
			{
				x = OneRepeatBscanPoints[i].x;
				y = OneRepeatBscanPoints[i].y + yAscanSatrt;
				type = OneRepeatBscanPoints[i].type;

				if(m_bXPriority){
					m_Trajectory->pushBack(x,y,type);
				} else {
					m_Trajectory->pushBack(y,x,type);
				}
			}
		}

		// add raster scan here
		for (int i =0; i < OneRasterBscanPoints.size(); i++)
		{
			x = OneRasterBscanPoints[i].x;
			y = OneRasterBscanPoints[i].y + yAscanSatrt;
			type = OneRasterBscanPoints[i].type;

			if(m_bXPriority){
				m_Trajectory->pushBack(x,y,type);
			} else {
				m_Trajectory->pushBack(y,x,type);
			}
		}
		numScanCnt += 1;
	}

	float yScanEnd = fYstart + m_uiNumBscan * yGap; 
	//trajectoryEndp2Safep(x0, yScanEnd);
	trajectoryP2P(x0, yScanEnd, m_fSafepX, m_fSafepY);
	return true;
}

// get all points in one raster B scan
// for more information about params, please refer to Trajectory analysis in documentation
std::vector<TrajectoryPoint_t> TrajectoryGenerator::getOneRasterBscanPoints(double xStart, double xEnd, double yStart, double yEnd, double vxPositive, double vxNegetive, double aMax, double tUpRate,
	double xt0, double xt1, double xt2, double xt3, double xt4, double xt5, double xt6,
	double x0, double x1, double x2, double x3, double x4, double x5, double x6,
	double yt0, double yt1, double yt2, double yt3,
	double y0, double y1, double y2, double y3, double ya)
{
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints;

	double t = 0.0;
	float x, y; 
	TrajectoryPointType_e type = TP_BAD;
	TrajectoryPoint_t point;

	//release x of one raster B scan
	//this->m_vData.swap(std::vector<uint16_t>());
	this->smooth_point.swap(std::vector<double>());
	while(t <= xt6)
	{
		// calculate x, y and type at time t
		x = getRasterBscanX(xStart, xEnd, vxPositive, vxNegetive, aMax,
			xt0, xt1, xt2, xt3, xt4, xt5, xt6,
			x0, x1, x2, x3, x4, x5, x6,
			t, type);

		y = getRasterBscanY(yStart, yEnd, ya,
			yt0, yt1, yt2, yt3,
			y0, y1, y2, y3,
			t);
		point.x = x;
		point.y = y;
		point.type = type;
		OneRasterBscanPoints.push_back(point);


		t += tUpRate;
	}
	return OneRasterBscanPoints;
}

// get y position at time t
// for more information about params, please refer to Trajectory analysis in documentation
double TrajectoryGenerator::getRasterBscanY(double yStart, double yEnd, double ya,
	double yt0, double yt1, double yt2, double yt3,
	double y0, double y1, double y2, double y3,
	double t)
{
	//DAC_LOGGER_DEBUG << "	yStart:"<< yStart<<"	yEnd:"<<yEnd<<"	ya:"<<ya;
	if(abs(yStart - yEnd) < 1e-7)
		return yStart;

	double y;
	if (yt0 <= t && t <= yt1)
	{
		// 1 y motionless
		y = yStart;
	}
	else if (yt1 < t && t <= yt2)
	{
		// 2 speed up
		y = 0.5 * ya * (t-yt1) * (t-yt1); // y = o.5att
	}
	else if (yt2 < t && t <= yt3)
	{
		// 3 speed down
		y = y2 + ya * (yt2 - yt1) * (t-yt2) - 0.5 * ya * (t-yt2) * (t-yt2); // y = y0 + vt - o.5att
	}
	
	if (yt0 > t || t > yt3)
	{
		throw std::invalid_argument("getRasterBscanY time error");
	}
	if (y0 > y || y > y3)
	{
		throw std::invalid_argument("getRasterBscanY y value error");
	}
	return y;
}

// get x position at time t
// for more information about params, please refer to Trajectory analysis in documentation
double TrajectoryGenerator::getRasterBscanX(double xStart, double xEnd, double vxPositive, double vxNegetive, double aMax,
	double xt0, double xt1, double xt2, double xt3, double xt4, double xt5, double xt6,
	double x0, double x1, double x2, double x3, double x4, double x5, double x6,
	double t, TrajectoryPointType_e &type)
{
	if(abs(xEnd - xStart) < 1e-7)
		return xStart;
	
	double x;
	if (xt0 <= t && t <= xt1)
	{
		// 1 postive direction speed up
		type = TP_RAMP;
		x = x0 + 0.5 * aMax * (t-xt0) * (t-xt0);
		
		
	}
	else if (xt1 < t && t <= xt2)
	{
		// 2 postive direction constant speed
		//TDD cslong
		if (t< xt1+  0.00020*40)
		{
		    type = TP_ACQUIRE;
		}
		else
		{
			type = TP_ACQUIRE;//TP_RAMP
		}
		x = x1 + vxPositive * (t-xt1);
	}
	else if (xt2 < t && t <= xt3)
	{
		// 3 postive direction speed down
		type = TP_RAMP;
		x = x2 + vxPositive * (t-xt2) - 0.5 * aMax * (t-xt2) * (t-xt2);
	}
	else if (xt3 < t && t <= xt4)
	{
		// 4 negative direction speed up
		type = TP_FLYBACK;
		x = x3 - 0.5 * aMax * (t-xt3) * (t-xt3);
	}
	else if (xt4 < t && t <= xt5)
	{
		// 5 negative direction constant speed
		type = TP_FLYBACK;
		x = x4 - vxNegetive * (t-xt4);
	}
	else if (xt5 < t && t <= xt6)
	{
		// 6 negative direction speed down
		type = TP_FLYBACK;
		x = x5 -  ( vxNegetive * (t-xt5) - 0.5 * aMax * (t-xt5) * (t-xt5) );
	}
	else
	{
		type = TP_BAD;
		throw std::invalid_argument("getRasterBscanX time error!");
	}

	if (xt0 > t || (t > xt6 + 0.00001))
	{
		throw std::invalid_argument("getRasterBscanX time error");
	}
	//cslong +0.00001 解决 double计算精度
	if ((x0-0.01 > x) || (x > x3+0.00001))
	{
		//throw std::invalid_argument("getRasterBscanX x value error");
	}
	this->smooth_point.push_back(x);
	//TDD cslong cel test
	//x = smooth_x(t, xt0, xt6);
	return x;
}

// get X value of turning points of one raster  b scan
// for more information about params, please refer to Trajectory analysis in documentation
void TrajectoryGenerator::infoOneRasterBscanX(double xStart, double xEnd, double vPositive, double vNegetive, double aMax,
	double &t0, double &t1, double &t2, double &t3, double &t4, double &t5, double &t6,
	double &x0, double &x1, double &x2, double &x3, double &x4, double &x5, double &x6)
{

	// 1 postive direction speed up
	// changed by tao for test the smooth angle in 20171110
	double deltaT0 = vPositive / aMax;
	double deltaX0 = (vPositive * vPositive) / (2 * aMax);
	t0 = 0;
	x0 = xStart - deltaX0;
	t1 = t0 + deltaT0;
	x1 = xStart;
	

	// 2 postive direction constant speed
	double deltaT1 = (xEnd - xStart) / vPositive;
	double deltaX1 = xEnd - xStart;
	t2 = t1 + deltaT1;
	x2 = xEnd;

	// 3 postive direction speed down
	double deltaT2 = deltaT0;
	double deltaX2 = deltaX0;
	t3 = t2 + deltaT2;
	x3 = x2 + deltaX2;

	double deltaXSum = deltaX0 + deltaX1 + deltaX2;

	// 4 negative direction speed up
	double deltaT3 = vNegetive / aMax;
	double deltaX3 = (vNegetive * vNegetive) / (2 * aMax);
	t4 = t3 + deltaT3;
	x4 = x3 - deltaX3;

	// 5 negative direction constant speed
	double deltaT4 = (deltaXSum - 2*deltaX3) / vNegetive;
	double deltaX4 = deltaXSum - 2*deltaX3;
	t5 = t4 + deltaT4;
	x5 = x4 - deltaX4;

	// 6 negative direction speed down
	double deltaT5 = deltaT3;
	double deltaX5 = deltaX3;
	t6 = t5 + deltaT5;
	x6 = x5 - deltaX5;

	//assert(abs(x6 - x0) < 1e-6);
	if (abs(x6 - x0) > 1e-6)
	{
		throw std::invalid_argument("infoOneRasterBscanX x value error");
	}



}

// get y value of turning points of one raster  b scan
// for more information about params, please refer to Trajectory analysis in documentation
void TrajectoryGenerator::infoOneRasterBscanY(double yStart, double yEnd, double aMax, double xt0, double xt3, double xt6,
	double &t0, double &t1, double &t2, double &t3,
	double &y0, double &y1, double &y2, double &y3,
	double &a)
{
	// at x accelerate ramp start point
	t0 = xt0;
	y0 = yStart;

	// at x decelerate ramp end point
	t1 = xt3;
	y1 = yStart;

	// at end of one ascan point 
	t3 = xt6;
	y3 = yEnd;

	// at center of flyback point, largest y speed
	a = (yEnd - yStart) / ((0.5 * (t3 - t1)) * (0.5 * (t3 - t1)));  // a = d / (t * t)
	t2 = (t1 + t3) / 2;
	y2 = (y1 + y3) / 2;

	if (a > aMax)
	{
		throw std::invalid_argument("infoOneRasterBscanY a value error");
	}

	/*
	DAC_LOGGER_DEBUG << __FUNCTION__<<"\t\t xStart:"<<yStart<<" xEnd:"<<yEnd <<" aMax: "<<aMax << " a: " <<a;
	DAC_LOGGER_DEBUG << __FUNCTION__<<"\t\t t0:"<<t0<<" t1:"<<t1<<" t2:"<<t2<<" t3:"<<t3;
	DAC_LOGGER_DEBUG << __FUNCTION__<<"\t\t y0:"<<y0<<" y1:"<<y1<<" y2:"<<y2<<" y3:"<<y3;
	*/
}

//step  0.8   62.5        25 ;    move        80  wait  120       total:225         562.5
//step: 0.5   100         40 ;                 70        110      total:220         550
//      0.3               66;                  70        100      total:236
//step: 0.2   250        100 ;                 70        80       total:250         625       (erro:60、70；60,80;)
//单向扫描
bool TrajectoryGenerator::generateTrajectoryExc(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{

	if (abs(fXend) > m_MaxXStep)
	{
		if (fXend > 0)  fXend = m_MaxXStep;
		else fXend = -m_MaxXStep;
	}

	if (abs(fYend) > m_MaxYStep)
	{
		if (fYend > 0)  fYend = m_MaxYStep;
		else fYend = -m_MaxYStep;
	}

	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	float vxStep = (fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float vyStep = (fYend - fYstart) / (NumBStep);  //一次A轴 扫描的电压梯度
	//double tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan

	if (abs(vyStep) < 0.0001)
	{
		vyStep = abs(fYstart / NumAStep);
	}
	
	double MoreXLen = NumAStep / 4;
	//MoreXLen = MoreXLen > NumAStep / 4 ? NumAStep / 4 : MoreXLen;
	if (MoreXLen > m_MoreXLen)
	{
		MoreXLen = m_MoreXLen;
	}
	else if (MoreXLen  < 10)
	{
		MoreXLen = 10;
	}



	if (vxStep * MoreXLen >= 1.0)
	{
		MoreXLen = 1.0 / vxStep;
	}
	//test  dddddddddddddddd
	MoreXLen = 70;

	float fXendTmp, fXstartTmp, vxStepTmp;
	fXstartTmp = fXstart;
	fXendTmp = fXend;
	vxStepTmp = vxStep;
#define SWITCH_DIR\
	float tmp = fXstartTmp;\
	fXstartTmp = fXendTmp;\
	fXendTmp = tmp;\
	vxStepTmp = -vxStepTmp;
	//trajectoryP2PExc(0, fXstart, 0, fYstart);
	 
	//X轴路径
	//1路径:         11111  <----
	//2路径:       22 <---
	//3路径:       33  -->
	//4路径:         4444444444  --->
	//5路径:         5555555555  <-----
	//2路径:       22  <--
	//+3路径:      33  --->    (3D 模式时，运动Y轴)
	//               444444   ---> 
	//........
	//6路径:         66666   ---> 0

	//1+2   test
	//trajectoryP2PExc(0, fXstartTmp - vxStepTmp * MoreXLen, 0, fYstart);
	trajectoryP2PExc(0, fXstartTmp, 0, fYstart);

	int yIndexPri;
	for (int yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{
		//第一次不需要移动Y轴
		if (yIndex == 0)
		{
			yIndexPri = 0; //3路径
		}
		else
		{
			yIndexPri = yIndex-1;   //+3路径
		}
		int  testcnt = 50;
		//test  dddddddddddddddd
		for (int temp = 0; temp < testcnt; temp++)
		{
			TrajectoryPoint_t  tmp;
			tmp.x = fXstartTmp - vxStepTmp * MoreXLen;
			tmp.y = fYstart + vyStep * yIndexPri;
			tmp.type = TP_FLYBACK;
			if (m_bXPriority) {
				m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
			}
			else {
				m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
			}
            //m_Trajectory->AddEndPoint();
			temp++;
		}

		//3    or  +3   启动运动
		trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart + vyStep * yIndexPri, fYstart + vyStep * yIndex, abs(vxStep));
		
		if (BScanTotalRepeatCnt == 1   && (yIndex == m_uiNumBscan -1))
		{
			//4+5   启动运动拍图	   X 扫描  
			OneRasterAscanX(fXstart, fXend, vxStep, fYstart + vyStep * yIndex,false);
			//2 路径
			trajectoryP2PExc(fXend, 0, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex);
		}
		else
		{
			//4+5   启动运动拍图	   X 扫描  
			OneRasterAscanX(fXstart, fXend, vxStep, fYstart + vyStep * yIndex);
			//2 路径  test
			//trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex);
		}
		
		for (int i = 1; i < BScanTotalRepeatCnt; i++)
		{
			//test  dddddddddddddddd
			for (int temp = 0; temp < testcnt; temp++)
			{
				TrajectoryPoint_t  tmp;
				tmp.x = fXstartTmp - vxStepTmp * MoreXLen;
				tmp.y = fYstart + vyStep * yIndex;
				tmp.type = TP_FLYBACK;
				if (m_bXPriority) {
					m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
				}
				else {
					m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
				}
                //m_Trajectory->AddEndPoint();
				temp++;
			}

			//3 启动运动
			trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));

			if ((i == BScanTotalRepeatCnt - 1) && (yIndex == m_uiNumBscan - 1))
			{
				//4+5 启动运动拍图			
				OneRasterAscanX(fXstartTmp, fXendTmp, vxStepTmp, fYstart + vyStep * yIndex,false);

				//2  
				trajectoryP2PExc(fXendTmp, 0, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex);
			}
			else
			{
				//4+5 启动运动拍图			
				OneRasterAscanX(fXstartTmp, fXendTmp, vxStepTmp, fYstart + vyStep * yIndex);
				//2    test
				//trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex);
			}
			
		}
	}
	//6路径
	//trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, 0, fYend, 0);
	trajectoryP2PExc(0, 0, fYend, 0);
	return true;
}

bool TrajectoryGenerator::generateTrajectoryExcV2(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{

	if (abs(fXend) > m_MaxXStep)
	{
		if (fXend > 0)  fXend = m_MaxXStep;
		else fXend = -m_MaxXStep;
	}

	if (abs(fYend) > m_MaxYStep)
	{
		if (fYend > 0)  fYend = m_MaxYStep;
		else fYend = -m_MaxYStep;
	}

	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	float vxStep = (fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float vyStep = (fYend - fYstart) / (NumBStep);  //一次A轴 扫描的电压梯度
	//double tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan

	if (abs(vyStep) < 0.0001)
	{
		vyStep = abs(fYstart / NumAStep);
	}

	double MoreXLen = NumAStep / 4;
	//MoreXLen = MoreXLen > NumAStep / 4 ? NumAStep / 4 : MoreXLen;
	if (MoreXLen > m_MoreXLen)
	{
		MoreXLen = m_MoreXLen;
	}
	else if (MoreXLen < 10)
	{
		MoreXLen = 10;
	}



	if (vxStep * MoreXLen >= 1.0)
	{
		MoreXLen = 1.0 / vxStep;
	}
	//test  dddddddddddddddd
	MoreXLen = 20;

	float fXendTmp, fXstartTmp, vxStepTmp;
	fXstartTmp = fXstart;
	fXendTmp = fXend;
	vxStepTmp = vxStep;
#define SWITCH_DIR\
	float tmp = fXstartTmp;\
	fXstartTmp = fXendTmp;\
	fXendTmp = tmp;\
	vxStepTmp = -vxStepTmp;
	//trajectoryP2PExc(0, fXstart, 0, fYstart);

	//X轴路径
	//1路径:         11111  <----
	//2路径:       22 <---
	//3路径:       33  -->
	//4路径:         4444444444  --->
	//5路径:         5555555555  <-----
	//2路径:       22  <--
	//+3路径:      33  --->    (3D 模式时，运动Y轴)
	//               444444   ---> 
	//........
	//6路径:         66666   ---> 0

	//1+2   test
	trajectoryP2PExc(0, fXstartTmp - vxStepTmp * MoreXLen, 0, fYstart);
	//trajectoryP2PExc(0, fXstartTmp, 0, fYstart);
	
	int yIndexNext;
	for (int yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{


		for (int i = 0; i < BScanTotalRepeatCnt; i++)
		{
			waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, 5);
			//3 启动运动
			trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));

			//4+5   启动运动拍图	   X 扫描  
			OneRasterAscanX(fXstart, fXend, vxStep, fYstart + vyStep * yIndex, false);

			trajectoryP2PExc(fXend, fXend + vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));
			waitTraj(fXend + vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, 5);

			if ((i == BScanTotalRepeatCnt - 1) && (yIndex == m_uiNumBscan - 1))
			{
				//2  
				trajectoryP2PExc(fXend + vxStepTmp * MoreXLen, 0, fYstart + vyStep * yIndex, 0);   //到  0，0 
			}
			else if (i != BScanTotalRepeatCnt - 1) //重复
			{
				trajectoryP2PExc(fXend + vxStepTmp * MoreXLen, fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * (yIndex));
			}
			else   //到下行
			{
				//2 路径
				trajectoryP2PExc(fXend + vxStepTmp * MoreXLen, fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * (yIndex+1));
			}
		}
	}
	//6路径
	//trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, 0, fYend, 0);
	//trajectoryP2PExc(0, 0, fYend, 0);
	return true;
}


//可以分布重复扫描数据
//起始为运动起步电压：需要手动运动到起步电压
bool TrajectoryGenerator::generateTrajectoryUniDirStepByStepScan(double fXstart, double fXend, double fYstart, double fYend, int BScanTotalRepeatCnt)
{
	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	double vxStep = ((double)fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	double vyStep = ((double)fYend - fYstart) / (NumBStep);  //一次B轴 扫描的电压梯度
	//double tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan


	//float fXendTmp, fXstartTmp, vxStepTmp;
	//fXstartTmp = fXstart;
	//fXendTmp = fXend;
	//vxStepTmp = vxStep;
	uInt_32  AscanXNum = m_uiNumAscan;
/*
	if (vyStep < 0.0001)
	{
		vyStep = abs(fYstart / NumAStep);
	}*/
	int yIndexNext;
	int MoreXLen = 30;
	int waitCnt = 20;
	for (int yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{


		for (int i = 0; i < BScanTotalRepeatCnt; i++)
		{
			waitTraj(fXstart - vxStep * MoreXLen, fYstart + vyStep * yIndex, waitCnt);
			trajectoryP2PExc(fXstart - vxStep * MoreXLen, fXstart, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));
			OneRasterAscanX(fXstart, fXend, vxStep, fYstart + vyStep * yIndex, false);
			trajectoryP2PExc(fXend, fXend + vxStep * 30, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));//不运行存在，拍图位置不正确的情况
			waitTraj(fXend + vxStep * 30, fYstart + vyStep * yIndex, 5);

			//if ((i == BScanTotalRepeatCnt - 1) && (yIndex == m_uiNumBscan - 1))
			//{
			//	//2  
			//	trajectoryP2PExc(fXend + vxStepTmp * MoreXLen, 0, fYstart + vyStep * yIndex, 0);   //到  0，0 
			//}
			if (i != BScanTotalRepeatCnt - 1) //重复
			{
				trajectoryP2PExc(fXend , fXstart - vxStep * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * (yIndex));
			}
			else   //到下行
			{
				//2 路径
				trajectoryP2PExc(fXend , fXstart - vxStep * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * (yIndex + 1));
			}
		}
	}
	return true;
}


bool TrajectoryGenerator::generateTrajectoryExcV3(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt, float fAngle)
{
	if (abs(fXend) > m_MaxXStep)
	{
		if (fXend > 0)  fXend = m_MaxXStep;
		else fXend = -m_MaxXStep;
	}

	if (abs(fYend) > m_MaxYStep)
	{
		if (fYend > 0)  fYend = m_MaxYStep;
		else fYend = -m_MaxYStep;
	}
	//ab扫描到cd
	float ax = fXstart;
	float ay = fYstart;
	float bx = fXend;
	float by = fYstart;
	float cx = fXstart, cy = fYend;
	float dx = fXend, dy = fYend;

	float rad = degToRad(fAngle);
	rotatePoint(ax, ay, rad);
	rotatePoint(bx, by, rad);
	rotatePoint(cx, cy, rad);
	rotatePoint(dx, dy, rad);

	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	float abXStep = (bx - ax) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float abYStep = (by - ay) / (NumAStep);  //一次A轴 扫描的电压梯度
	float acXStep = (cx - ax) / NumBStep;
	float acYStep = (cy - ay) / NumBStep;
	//double tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan

	if (abs(abYStep) < 0.0001)
	{
		abYStep = abs(fYstart / NumAStep);
	}

	double MoreXLen = 20;

	float fXendTmp, fXstartTmp, vxStepTmp;
	fXstartTmp = ax;
	fXendTmp = bx;
	vxStepTmp = abXStep;
	float fYendTmp, fYstartTmp, vyStepTmp;
	fYstartTmp = ay;
	fYendTmp = by;
	vyStepTmp = abYStep;

	trajectoryP2PExc(0, fXstartTmp - vxStepTmp * MoreXLen, 0, fYstartTmp);

	int yIndexNext;
	for (int yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{

		for (int i = 0; i < BScanTotalRepeatCnt; i++)
		{
			waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstartTmp, 5);
			//3 启动运动
			trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstartTmp, fYstartTmp, abs(abXStep));

			//4+5   启动运动拍图	   X 扫描  
			OneRasterAscanXY(fXstartTmp, fXendTmp, abXStep, fYstartTmp, fYendTmp, abYStep, false);

			trajectoryP2PExc(fXendTmp, fXendTmp + vxStepTmp * MoreXLen, fYendTmp, fYendTmp, abs(abXStep));
			waitTraj(fXendTmp + vxStepTmp * MoreXLen, fYendTmp, 5);

			if ((i == BScanTotalRepeatCnt - 1) && (yIndex == m_uiNumBscan - 1))
			{
				//2  
				trajectoryP2PExc(fXendTmp + vxStepTmp * MoreXLen, 0, fYendTmp, 0);   //到  0，0 
			}
			else if (i != BScanTotalRepeatCnt - 1) //重复
			{
				trajectoryP2PExc(fXendTmp + vxStepTmp * MoreXLen, fXstartTmp - vxStepTmp * MoreXLen, fYendTmp, fYstartTmp);
			}
			else   //到下行
			{
				fXstartTmp = ax + acXStep * (yIndex + 1);
				fYstartTmp = ay + acYStep * (yIndex + 1);
				//2 路径
				trajectoryP2PExc(fXendTmp + vxStepTmp * MoreXLen, fXstartTmp - vxStepTmp * MoreXLen, fYendTmp, fYstartTmp);

				fXendTmp = bx + acXStep * (yIndex + 1);
				fYendTmp = by + acYStep * (yIndex + 1);
			}
		}
	}
	return true;
}

bool TrajectoryGenerator::generateTrajectoryAngleSnakeScan(float fXstart, float fXend, float fYstart, 
	float fYend, int BScanTotalRepeatCnt, float fAngle)
{

	float outXstart = fXstart;
	float outYstart = fYstart;
	float outXend = fXend;
	float outYend = fYend;

	float rad = degToRad(fAngle);

	rotatePoint(outXstart, outYstart, rad);

	rotatePoint(outXend, outYend, rad);

	return generateTrajectorySingleSnakeScan(outXstart, outXend, outYstart, outYend, BScanTotalRepeatCnt);

}

bool TrajectoryGenerator::OneRasterAscanMoveXY(float fXstart, float fXend, float vxStep, float fYstart, float fYend, float vyStep)
{
	TrajectoryPoint_t  tmp;
	for (int i = 0; i < m_uiNumAscan; ++i)
	{		
		tmp.x = fXstart + vxStep * i;
		tmp.y = fYstart + vyStep * i;
		tmp.type = TP_ACQUIRE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	//Frame period > 10ns + (Line number + 1)*Line period
	//停留2个曝光时间进行下一个拍图 
	for (int d = 0; d < 2; ++d)
	{
		//TP_SLOPE 保证连续调用  OneRasterAscanMoveX会触发启动TP_ACQUIRE信号
		//检测到TP_ACQUIRE 启动抓图，
		tmp.type = TP_SLOPE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	return true;
}

bool TrajectoryGenerator::generateTrajectorySingleSnakeScan(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{

	if (abs(fXend) > m_MaxXStep)
	{
		if (fXend > 0)  fXend = m_MaxXStep;
		else fXend = -m_MaxXStep;
	}

	if (abs(fYend) > m_MaxYStep)
	{
		if (fYend > 0)  fYend = m_MaxYStep;
		else fYend = -m_MaxYStep;
	}

	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	float vxStep = (fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float vyStep = (fYend - fYstart) / (NumAStep);  //一次A轴 扫描的电压梯度
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan



	trajectoryP2PExc(0, fXstart, 0, fYstart);

	double MoreXLen = 5;
	float fXendTmp, fXstartTmp, vxStepTmp;
	float fYendTmp, fYstartTmp, vyStepTmp;
	fXstartTmp = fXstart;
	fXendTmp = fXend;
	vxStepTmp = vxStep;
	fYstartTmp = fYstart;
	fYendTmp = fYend;
	vyStepTmp = vyStep;
#define SWITCH_DIR\
	float tmp = fXstartTmp;\
	fXstartTmp = fXendTmp;\
	fXendTmp = tmp;\
	vxStepTmp = -vxStepTmp;\
    tmp = fYstartTmp;\
	fYstartTmp = fYendTmp;\
	fYendTmp = tmp;\
	vyStepTmp = -vyStepTmp;

	int testcnt = 10;
	trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp * MoreXLen, fYstart, fYstart, abs(vxStep));

	waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstart, testcnt);

	trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart, fYstart, abs(vxStep));
	int yIndexNext;

	OneRasterAscanMoveXY(fXstartTmp, fXendTmp, vxStepTmp, fYstartTmp, fYendTmp, vyStepTmp);
	SWITCH_DIR;

	for (int i = 1; i < BScanTotalRepeatCnt; i++)
	{
		trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp * MoreXLen, fYstartTmp, fYstartTmp, abs(vxStep));

		waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstartTmp, testcnt);
		trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstartTmp, fYstartTmp, abs(vxStep));

		OneRasterAscanMoveXY(fXstartTmp, fXendTmp, vxStepTmp, fYstartTmp, fYendTmp, vyStepTmp);
		SWITCH_DIR;
	}
	trajectoryP2PExc(fXstartTmp, 0, fYstartTmp, 0);
	return true;
}


//双向扫描   蛇形扫描
bool TrajectoryGenerator::generateTrajectorySnakeScan(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{

	if (abs(fXend) > m_MaxXStep)
	{
		if (fXend > 0)  fXend = m_MaxXStep;
		else fXend = -m_MaxXStep;
	}

	if (abs(fYend) > m_MaxYStep)
	{
		if (fYend > 0)  fYend = m_MaxYStep;
		else fYend = -m_MaxYStep;
	}

	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	float vxStep = (fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float vyStep = (fYend - fYstart) / (NumBStep);  //一次A轴 扫描的电压梯度
	//double tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan

	if (abs(vyStep) < 0.0001)
	{
		vyStep = abs(fYstart / NumAStep);
	}


	trajectoryP2PExc( 0, fXstart, 0, fYstart);

	double MoreXLen = 5;
	float fXendTmp, fXstartTmp, vxStepTmp;
	fXstartTmp = fXstart;
	fXendTmp = fXend;
	vxStepTmp = vxStep;
#define SWITCH_DIR\
	float tmp = fXstartTmp;\
	fXstartTmp = fXendTmp;\
	fXendTmp = tmp;\
	vxStepTmp = -vxStepTmp;

	int testcnt = 10;
	trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp* MoreXLen, fYstart, fYstart,abs(vxStep));

	waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstart, testcnt);

	trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart, fYstart, abs(vxStep));
	int yIndexNext;
	for (int yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{
		
		//OneRasterAscanX(fXstart, fXend, vxStep, fYstart + vyStep * yIndex);
		OneRasterAscanMoveX(fXstartTmp, fXendTmp, vxStepTmp, fYstart + vyStep * yIndex);
		SWITCH_DIR;


		for (int i = 1; i < BScanTotalRepeatCnt; i++)
		{
			trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));

			waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, testcnt);
			trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, abs(vxStep));

			OneRasterAscanMoveX(fXstartTmp, fXendTmp, vxStepTmp, fYstart + vyStep * yIndex);
			SWITCH_DIR;
		}
		yIndexNext = yIndex+1;
		if (yIndexNext < m_uiNumBscan)
		{
			//运动Y轴
			trajectoryP2PExc(fXstartTmp, fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, fYstart + vyStep * yIndexNext, abs(vxStep));
			waitTraj(fXstartTmp - vxStepTmp * MoreXLen, fYstart + vyStep * yIndex, testcnt);
			trajectoryP2PExc(fXstartTmp - vxStepTmp * MoreXLen, fXstartTmp, fYstart + vyStep * yIndexNext, fYstart + vyStep * yIndexNext, abs(vxStep));
		}

	}
	trajectoryP2PExc(fXstartTmp , 0, fYend, 0);
	return true;
}

bool TrajectoryGenerator::trajectoryP2PExc(double fXstart, double fXend, double fYstart, double fYend, double fDefStepLen, double fMinMs)
{
	if (fDefStepLen < 0.00001)
	{

		fDefStepLen = m_pTrajCali->m_fBackFly;
	}
	///////////////X、Y 等时间移动
	int StepTotal;
	double MaxLen = 0;
	double dbXStep = fDefStepLen, dbYStep= fDefStepLen;
	if (abs(fXstart - fXend) > abs(fYstart - fYend))
	{
		MaxLen = abs(fXstart - fXend);
		StepTotal = ceil(MaxLen / fDefStepLen);
		dbYStep = abs(fYstart - fYend) / StepTotal;
	}
	else
	{
		MaxLen = abs(fYstart - fYend);
		StepTotal = ceil(MaxLen / fDefStepLen);
		dbXStep = abs(fXstart - fXend) / StepTotal;
	}

	int iXDir = fXend > fXstart ? 1 : -1;
	iXDir = fXend == fXstart ? 0 : iXDir;
	int iYDir = fYend > fYstart ? 1 : -1;
	iYDir = fYend == fYstart ? 0 : iYDir;
	dbXStep = dbXStep * iXDir;
	dbYStep = dbYStep * iYDir;

	double x, y;
	x = fXstart;
	y = fYstart;
	int cnt = 1;
	for ( cnt = 1; cnt <= StepTotal;++cnt)
	{
		x = fXstart + cnt * dbXStep;
		if ((iXDir > 0 && x >= fXend)
			|| (iXDir < 0 && x <= fXend)
			|| (iXDir == 0))
		{
			x = fXend;//点到点运动必须精确到目标点
		}
		y = fYstart + cnt * dbYStep;
		if ((iYDir > 0 && y >= fYend)
			|| (iYDir < 0 && y <= fYend)
			|| (iYDir == 0))
		{
			y = fYend;//点到点运动必须精确到目标点
		}

		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_FLYBACK;
		if (cnt == 1 || cnt == StepTotal) {
			tmp.print = 1;
		}
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type, tmp.print);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type, tmp.print);
		}

	}
	if(fabs(y - fYend) > 1e-6 || fabs(x - fXend) > 1e-6)
	{
		TrajectoryPoint_t  tmp;
		tmp.x = fXend;
		tmp.y = fYend;
		tmp.type = TP_FLYBACK;
		tmp.print = 1;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type, tmp.print);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type, tmp.print);
		}
		cnt++;
	}

	int minStepNum = 1;

	if (fMinMs > 0.0001)
	{
		minStepNum = fMinMs / (m_pTrajCali->m_fExposureTime*1000);
		//m_pTrajCali->m_fExposureTime   m_fExposureTime
		//cnt = fMinUs / 2.5;
	}
	//预留相机拍图间隔时间
	//存在拍图期间都是高电平的需求。故需要保证TP_FLYBACK间隔时间（圆重复扫描，起始点是同一个）
	while (cnt < minStepNum)
	{
		m_Trajectory->AddEndPoint();
		cnt++;
	}
/*   
    //////////////////////////X、Y 等步长移动
	int iXDir = fXend > fXstart ? 1 : -1;
	iXDir = fXend == fXstart ? 0 : iXDir;
	int iYDir = fYend > fYstart ? 1 : -1;
	iYDir = fYend == fYstart ? 0 : iYDir;

    float  StepLen = fDefStepLen;
	float dbXStep = StepLen * iXDir;
	float dbYStep = StepLen * iYDir;

	float x,y;
	x = fXstart;
	y = fYstart;
	int cnt = 1;
	bool bFinshX = iXDir == 0 ? true:false;
	bool bFinshY = iYDir == 0 ? true:false;
	while (!bFinshX || !bFinshY )
	{
		x = fXstart + cnt * dbXStep;
		if ((iXDir > 0 && x >= fXend)
			|| (iXDir < 0 && x <= fXend)
			||(iXDir == 0))
		{
			x = fXend;//点到点运动必须精确到目标点
			bFinshX = true;
		}
		
		y = fYstart + cnt * dbYStep;
		if ((iYDir > 0 && y >= fYend)
			|| (iYDir < 0 && y <= fYend)
			|| (iYDir == 0))
		{
			y = fYend;//点到点运动必须精确到目标点
			bFinshY = true;
		}

		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_FLYBACK;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
		cnt++;
	}
	while (cnt<10)
	{  
		m_Trajectory->AddEndPoint();
		cnt++;
	}
*/
	return true;
}

bool TrajectoryGenerator::trajectoryP2PExcV2(float fXstart, float fXend, float fYstart, float fYend, float fDefStepLen, float fMinMs, int step)
{
	if (fDefStepLen < 0.00001)
	{

		fDefStepLen = m_pTrajCali->m_fBackFly;
	}
	///////////////X、Y 等时间移动
	int StepTotal;
	float MaxLen = 0;
	float dbXStep = fDefStepLen, dbYStep = fDefStepLen;
	if (abs(fXstart - fXend) > abs(fYstart - fYend))
	{
		MaxLen = abs(fXstart - fXend);
		StepTotal = ceil(MaxLen / fDefStepLen);
		dbYStep = abs(fYstart - fYend) / StepTotal;
	}
	else
	{
		MaxLen = abs(fYstart - fYend);
		StepTotal = ceil(MaxLen / fDefStepLen);
		dbXStep = abs(fXstart - fXend) / StepTotal;
	}

	int iXDir = fXend > fXstart ? 1 : -1;
	iXDir = fXend == fXstart ? 0 : iXDir;
	int iYDir = fYend > fYstart ? 1 : -1;
	iYDir = fYend == fYstart ? 0 : iYDir;
	dbXStep = dbXStep * iXDir;
	dbYStep = dbYStep * iYDir;

	float x, y;
	x = fXstart;
	y = fYstart;
	if (StepTotal / 8 < step) {
		step = StepTotal / 8;
	}
	int cnt = 1;
	for (cnt = 1; cnt <= StepTotal+step; ++cnt)
	{
		x = fXstart + cnt * dbXStep;
		/*if ((iXDir > 0 && x >= fXend)
			|| (iXDir < 0 && x <= fXend)
			|| (iXDir == 0))
		{
			x = fXend;//点到点运动必须精确到目标点
		}*/
		y = fYstart + cnt * dbYStep;
		/*if ((iYDir > 0 && y >= fYend)
			|| (iYDir < 0 && y <= fYend)
			|| (iYDir == 0))
		{
			y = fYend;//点到点运动必须精确到目标点
		}*/

		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_FLYBACK;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}

	}
	int startIdx = m_Trajectory->getTrajactoryLength() - 2;
	int endIdx = m_Trajectory->getTrajactoryLength() - step - 1;
	for (int i = step; i > 0; i--) {
		m_Trajectory->AddEndPoint();
	}

	for (int i = startIdx; i >= endIdx; i--) {
		m_Trajectory->AddIdxPoint(i);
	}
	cnt += 2 * step;
	if (fabs(m_Trajectory->getIdxPoint(endIdx).y - fYend) > 1e-6 || fabs(m_Trajectory->getIdxPoint(endIdx).x - fXend) > 1e-6)
	{
		TrajectoryPoint_t  tmp;
		tmp.x = fXend;
		tmp.y = fYend;
		tmp.type = TP_FLYBACK;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
		cnt++;
	}
	
	

	int minStepNum = 1;

	if (fMinMs > 0.0001)
	{
		minStepNum = fMinMs / (m_pTrajCali->m_fExposureTime * 1000);
		//m_pTrajCali->m_fExposureTime   m_fExposureTime
		//cnt = fMinUs / 2.5;
	}
	//预留相机拍图间隔时间
	//存在拍图期间都是高电平的需求。故需要保证TP_FLYBACK间隔时间（圆重复扫描，起始点是同一个）
	while (cnt < minStepNum)
	{
		m_Trajectory->AddEndPoint();
		cnt++;
	}

	return true;
}
//单向扫描
bool TrajectoryGenerator::OneRasterAscanX(double fXstart,double fXend,double vxStep,double fYstart,bool IsFlyBack)
{
	double x = fXstart;
	double y = fYstart;
	for (int i = 0; i < m_uiNumAscan; ++i)
	{

		if ((x >= fXend && vxStep > 0)
			|| (x <= fXend && -vxStep > 0)
			|| (vxStep == 0))
		{
			//x = x;
		}
		else
		{
			x = fXstart + vxStep * i;
		}
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	if (IsFlyBack)
	{
		//回到起始位置
		trajectoryP2PExc(fXend, fXstart, fYstart, fYstart);
	}
	return true;
}

//单向扫描
bool TrajectoryGenerator::OneRasterAscanXY(double fXstart, double fXend, double vxStep, 
	double fYstart, double fYend, double vyStep, bool IsFlyBack)
{
	float x = fXstart;
	float y = fYstart;
	for (int i = 0; i < m_uiNumAscan; ++i)
	{

		if ((x >= fXend && vxStep > 0)
			|| (x <= fXend && -vxStep > 0)
			|| (vxStep == 0))
		{
		}
		else
		{
			x = fXstart + vxStep * i;
		}

		if ((y >= fYend && vyStep > 0)
			|| (y <= fYend && -vyStep > 0)
			|| (vyStep == 0))
		{
		}
		else
		{
			y = fYstart + vyStep * i;
		}
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	if (IsFlyBack)
	{
		//回到起始位置
		trajectoryP2PExc(fXend, fYend, fXstart, fYstart);
	}
	return true;
}

bool TrajectoryGenerator::OneRasterAscanX(double fXstart, double dXStepV, uInt_32 StepNum, double fYstart)
{
	float x = fXstart;
	float y = fYstart;
	for (int i = 0; i < StepNum; ++i)
	{

	    x = fXstart + dXStepV * i;

		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	return true;
}


bool TrajectoryGenerator::OneRasterAscanMoveX(float fXstart, float fXend, float vxStep, float fYstart)
{
	//int tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	float x = fXstart;
	float y = fYstart;
	float decV = 0.1;
	double fVStep = 0.1 / (float)m_uiNumAscan;
	fVStep = vxStep > 0 ? fVStep : fVStep;
	for (int i = 0; i < m_uiNumAscan; ++i)
	{
		
		if ((x >= fXend && vxStep >0) 
			|| (x <= fXend && -vxStep > 0)
			|| (vxStep == 0))
		{
			//x = x;
		}
		else
		{
			x = fXstart + vxStep * i;
		}
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	//Frame period > 10ns + (Line number + 1)*Line period
	//停留2个曝光时间进行下一个拍图 
	for (int d = 0; d < 2; ++d)
	{
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		//TP_SLOPE 保证连续调用  OneRasterAscanMoveX会触发启动TP_ACQUIRE信号
		//检测到TP_ACQUIRE 启动抓图，
		tmp.type = TP_SLOPE;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
	}
	return true;
}
#include <fstream>

#include <iostream>  

bool TrajectoryGenerator::GetAscanPathPre(float fStart, float fEnd, bool isStopEnd,std::vector <double> &path)
{
	path.clear();
	//相同点位
	if (abs(fStart - fEnd) < 0.0001)
	{
		path.push_back(fEnd);
		return true;
	}

    int dir = fEnd > fStart ? 1 : -1;
    double accStep = m_accMinStep *dir ;
    
    int accNum = 0;
    double accCurStep = fStart;
    double curData = fStart;


    //加速度
    do
    {
        accStep = accStep * m_acc;
        if (abs(accStep) > abs(m_fAccPreMoveStep))
        {
            break;
        }
		curData = curData + accStep;
        path.push_back(curData);
        //std::cout << curData <<"   ";
    } while (true);
    //std::cout << "aaaaaaaaaaaaaaaaa" << std::endl;

	double totalAccLen = curData - fStart;
	if (!isStopEnd)
	{
		totalAccLen = 0;
	}
	else
	{
		int dd = 90;
	}


	double diffData = 0;
    //正常运行
    do
    {
        curData = curData+m_fAccPreMoveStep*dir;

		diffData = fEnd - totalAccLen;
        if ((dir >0 &&  curData > diffData)
            || (dir < 0 && curData < diffData))
        {
            break;
        }
        path.push_back(curData);
       // std::cout << curData << "   ";
    } while (true);
	curData = curData - m_fAccPreMoveStep * dir;  //退回一步

	diffData = (fEnd - curData) - totalAccLen;
    //std::cout <<  "endddddddddddddddd"<<std::endl;
    //减速度
    //std::cout << curData << "   ";
    while (abs(accStep) > abs(m_accMinStep))
    {
        accStep = accStep / m_acc;

		//insert difference
		if (isStopEnd)
		{
			if (abs(diffData) > abs(accStep))
			{
				curData += diffData;
				path.push_back(curData);
				diffData = 0; //only insert to ones
			}
			if ((dir > 0 && curData + accStep > fEnd) ||
				(dir < 0 && curData + accStep < fEnd)
				)
			{
				break;
			}
		}
		
        curData = curData+ accStep;
        path.push_back(curData);
       // std::cout << curData << "   ";
    }

	//ensure  stop at end point
	if (isStopEnd)
	{
		path.push_back(fEnd);
	}
    return 0;
}


bool TrajectoryGenerator::GetPathPic(float fStart, float fStep, int NumAscan, std::vector <double> &path, int &indexAcc)
{
	path.clear();
    int dir = fStep > 0 ? 1 : -1;
    double accStep = m_accMinStep * dir;

    double curData = 0;
    //加速度
    do
    {
        accStep = accStep * m_acc;
        if (abs(accStep) > abs(fStep))
        {
            break;
        }
        curData = accStep + fStart;
        path.push_back(curData);
		//std::cout << curData << "   " << accStep << std::endl;;
    } while (true);
    //std::cout << "aaaaaaaaaaaaaaaaa" << std::endl;

    indexAcc = path.size();
    //正常运行
    for(int i = 1; i <= NumAscan;++i)
    {
        curData += fStep * dir;
        path.push_back(curData);
        //std::cout << curData << "   "<<fStep * dir<<std::endl;
    } 
    //std::cout <<"start: "<< path[indexAcc] << std::endl;
    while (accStep > m_accMinStep)
    {
        accStep = accStep / m_acc;
        curData += accStep;
        path.push_back(curData);
       // std::cout << curData << "   ";
    }
    return 0;

}

void TrajectoryGenerator::CatPath(std::vector <double> &pathTotal, std::vector <double> &path)
{
    pathTotal.insert(pathTotal.end(), path.begin(), path.end());
}




bool TrajectoryGenerator::generateTrajectoryAcc(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{
	//m_uiNumAscan = m_pScanPatt->m_uiNumAscan;
	//m_uiNumBscan = m_pScanPatt->m_uiNumBscan;
	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	float vxStep = (fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float vyStep = (fYend - fYstart) / (NumBStep);  //一次A轴 扫描的电压梯度



	std::vector <double> pathAAcq;
	std::vector <double> pathABack;
	std::vector <double> pathB;
	
	int indexDcc;

	GetAscanPathPre(0, fXstart,false,pathABack);//A
	GetAscanPathPre(0, fYstart, true,pathB); //B
	MergeXYPath(pathABack, pathB);
	double stateXPos = pathABack[pathABack.size() - 1];

	int indexAcc;

	int yIndexPri;
	double curYPoint = fYstart;
	int yIndex;
	for (yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{

		for (int i = 0; i < BScanTotalRepeatCnt; i++)
		{

			//A轴运动采集规划数据  
			//stateXPos  保证每次其实采集点位一致
			GetPathPic(stateXPos, vxStep, m_uiNumAscan, pathAAcq, indexAcc);
			//A+B+camera  规划数据
			MergeXYPath(pathAAcq, fYstart + vyStep * yIndex, indexAcc, indexAcc + m_uiNumAscan);

			if ((i == BScanTotalRepeatCnt - 1) && (yIndex == m_uiNumBscan-1))
			{
				//最后一次A直接到0 
				//A B 轴回退规划数据
				GetAscanPathPre(pathAAcq[pathAAcq.size() - 1], 0, true, pathABack);//A
				GetAscanPathPre(fYstart + vyStep * yIndex, 0, true, pathB);//B
				MergeXYPath(pathABack, pathB);
			}
			else
			{
				//A轴回退规划数据
				GetAscanPathPre(pathAAcq[pathAAcq.size() - 1], fXstart, false, pathABack);//X
				//A+B+camera  规划数据
				MergeXYPath(pathABack, fYstart + vyStep * yIndex, 0xffff, 0xffff);
			}
		}
	}

	//GetAscanPathPre(pathABack[pathABack.size() - 1], 0, true, pathABack);//A
	//GetAscanPathPre(NumBStep * (yIndex-1), 0, true, pathB);//B
	//MergeXYPath(pathABack, pathB);

	return true;
}


bool TrajectoryGenerator::waitTraj(double x, double y, int cnt)
{
	for (int temp = 0; temp < cnt; temp++)
	{
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_FLYBACK;
		if (m_bXPriority) {
			m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
		}
		else {
			m_Trajectory->pushBack(tmp.y, tmp.x, tmp.type);
		}
		temp++;
	}

	return true;
}

void TrajectoryGenerator::MergeXYPath(const std::vector <double>& Xpath, const std::vector <double>& Ypath)
{
	int maxCnt = Xpath.size();
	if (Ypath.size() > Xpath.size())
	{
		maxCnt = Ypath.size();
	}
	TrajectoryPointType_e tmp;
	int XMaxIndex = Xpath.size() - 1;
	int YMaxIndex = Ypath.size() - 1;
	double x;
	double y;
	for (int i = 0; i < maxCnt; ++i)
	{
		x = i > XMaxIndex ? Xpath[XMaxIndex] : Xpath[i];
		y = i > YMaxIndex ? Ypath[YMaxIndex] : Ypath[i];
		if (m_bXPriority)
		{
			m_Trajectory->pushBack(x, y, TP_FLYBACK);
		}
		else
		{
			m_Trajectory->pushBack(y, x, TP_FLYBACK);
		}
	}
}
void TrajectoryGenerator::MergeXYPath(const std::vector <double>& Xpath, double YPoint, int beginAcqIndex, int endAcqIndex)
{
	for (int i = 0; i < Xpath.size(); ++i)
	{
		if (i < beginAcqIndex || i >= endAcqIndex)
		{
			if (m_bXPriority)
			{
				m_Trajectory->pushBack(Xpath[i], YPoint, TP_FLYBACK);
			}
			else
			{
				m_Trajectory->pushBack(YPoint, Xpath[i], TP_FLYBACK);
			}
		}
		else
		{
			if (m_bXPriority)
			{
				m_Trajectory->pushBack(Xpath[i], YPoint, TP_ACQUIRE);
			}
			else
			{
				m_Trajectory->pushBack(YPoint, Xpath[i], TP_ACQUIRE);
			}
		}
	}
}
bool readNumFromFile(std::string filename, int& picNum) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> picNum) {
		return true;
	}
	else {
		return false;
	}
}
void TrajectoryGenerator::GetDacInputData()
{
	size_t traj_len = m_Trajectory->getTrajactoryLength();
	this->m_Trajectory->dacInputData.swap(std::vector< double>());
	this->m_Trajectory->m_TriggerIndexList.swap(std::vector< unsigned long>());
	std::deque<TrajectoryPoint_t>& trajPoints = m_Trajectory->getTrajactoryPoints();


	//一次性申请足够内存
    this->m_Trajectory->dacInputData.reserve(traj_len * 3);
	this->m_Trajectory->dacInputData.resize(traj_len * 3);


	if (this->m_Trajectory->dacInputData.capacity() < this->m_Trajectory->dacInputData.size()
		|| this->m_Trajectory->dacInputData.size() < traj_len * 3)
	{
		int  ddd = 90;
	}

	float ch0Val = 0.0;

	int offIndex = 40;
	TrajectoryPoint_t traj_point;
	readNumFromFile("c:\\tmp\\dac_off_index.txt", offIndex);
	LOG4CPLUS_INFO(_logger,"dac_off_index:" << offIndex);
	unsigned int sqaState = 0;

	for (int i = 0; i < traj_len; i++)
	{
		traj_point = trajPoints[i];
		ch0Val = 0.0;

		TrajectoryPointType_e ty = TP_FLYBACK;
		if (i >= offIndex)
		{
			ty = trajPoints[i- offIndex].type;
		}
		//ty = trajPoints[i].type;
		if (ty == TP_ACQUIRE)
		{
			//ch0Val = 5.0;//5
			sqaState = (sqaState << 1) | 0x1;
		}
		else
		{
			//ch0Val = 0.0;//0
			sqaState = (sqaState << 1);
		}
		//开始拍图，只连续发送8个时钟周期
		//
		if (((sqaState & 0x1) == 0x1) && ((sqaState & 0xff) < 0xff))
		{
			ch0Val = 1.5;//5
		}
		else
		{
			ch0Val = 0;
		}

		if (sqaState == 1)//启动记录一次
		{
			this->m_Trajectory->AddTriggerIndex(i);
		}

		this->m_Trajectory->dacInputData[i * 3] = (ch0Val);

		if ((m_pTrajCali->m_logFlag & 0x40) != 0)
		{
			this->m_Trajectory->dacInputData[i * 3 + 1] = (traj_point.y);
			this->m_Trajectory->dacInputData[i * 3 + 2] = (traj_point.x);
		}
		else
		{
			this->m_Trajectory->dacInputData[i * 3 + 1] = (traj_point.x);
			this->m_Trajectory->dacInputData[i * 3 + 2] = (traj_point.y);
		}

		if (abs(traj_point.x) > m_pTrajCali->m_fXMaxV || abs(traj_point.y) > m_pTrajCali->m_fYMaxV)
		{

			LOG4CPLUS_WARN(_logger, "X Y output signal should smaller than Max. index:" << i << " X:" << m_Trajectory->m_MaxClacX << "  "
				<< this->m_pTrajCali->m_fXMaxV << " Y: " << m_Trajectory->m_MaxClacY << "  " << this->m_pTrajCali->m_fYMaxV);
			
			throw std::invalid_argument("X Y output signal should smaller than Max");
		}

	}
}



//单向两次来回扫描
bool TrajectoryGenerator::generateTrajectoryRound(float fXstart, float fXend, float fYstart, float fYend, int BScanTotalRepeatCnt)
{
	ReadIni ini("../conf/config.ini");
	double endMs = ini.GetFloat("DAC", "EndBackFlyMs", 1.5);
	double headMs = ini.GetFloat("DAC", "HeadBackFlyMs", 1.5);

	int NumAStep = m_uiNumAscan == 1 ? 1 : m_uiNumAscan - 1;
	int NumBStep = m_uiNumBscan == 1 ? 1 : m_uiNumBscan - 1;
	float vxStep = (fXend - fXstart) / (NumAStep);  //一次A轴 扫描的电压梯度 
	float vyStep = (fYend - fYstart) / (NumBStep);  //一次B轴 扫描的电压梯度
	//double tUpRate = 1.0 / ((double)m_pTrajCali->m_fExposureTime);   //根据曝光时间计算 数据卡的更新频率
	std::vector<TrajectoryPoint_t> OneRasterBscanPoints; // all points for one raster B scan


	float fXendTmp, fXstartTmp, vxStepTmp;
	fXstartTmp = fXstart;
	fXendTmp = fXend;
	vxStepTmp = vxStep;
	uInt_32  AscanXNum = m_uiNumAscan / 2;

	if (vyStep < 0.0001)
	{
		vyStep = abs(fYstart / NumAStep);
	}
	trajectoryP2PExc(0, fXstart, 0, fYstart);

	for (int yIndex = 0; yIndex < m_uiNumBscan; yIndex++)
	{
		for (int i = 0; i < BScanTotalRepeatCnt; i++)
		{
			if (i > 0)
			{
				trajectoryP2PExc(fXend + (-vxStep * 2 * AscanXNum), fXstart, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, vxStep, headMs);
			}
			//4+5   启动运动拍图	   X 扫描  
			OneRasterAscanX(fXstart, vxStep*2, AscanXNum, fYstart + vyStep * yIndex);
			trajectoryP2PExc(fXstart+(vxStep * 2*AscanXNum), fXend, fYstart + vyStep * yIndex, fYstart + vyStep * yIndex, vxStep, endMs);
			OneRasterAscanX(fXend, -vxStep * 2, AscanXNum, fYstart + vyStep * yIndex);
		} 
		trajectoryP2PExc(fXend + (-vxStep * 2 * (AscanXNum-1)), fXstart, fYstart + vyStep * yIndex, fYstart + vyStep * (yIndex+1), vxStep, headMs);
	}
	trajectoryP2PExc(fXstart, 0, fYend, 0);

	return true;
}
