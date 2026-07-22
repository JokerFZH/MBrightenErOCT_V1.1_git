#include "TrajectoryGeneratorScatter.h"
#include <fstream> 
static double pi = 3.1415926;
/*
N_Bscan=13;%
N_Aline=100-1;
R=2;
dir=-1;
for i=1:N_Bscan
S=(pi/2-(i*pi/(N_Bscan+0.001)))*180/pi;
% A=tan(pi/2-(i*pi/(N_Bscan+1)));
A=i*pi/(N_Bscan+0.001);
deta_x=R*cos(A);
deta_y=R*sin(A);

x=dir*deta_x:-1*dir*2*deta_x/N_Aline:-1*dir*deta_x;
yy=dir*deta_y:-1*dir*2*deta_y/N_Aline:-1*dir*deta_y;
dir = dir*-1;
size(x)
y=A*x;
figure(1)

fprintf("%f  %f \n",x(1),yy(1))
plot(x,yy)
 hold on
plot(x(1),yy(1),'.','MarkerSize',20)
 hold on
%  pause(2)
end

*/


void TrajectoryGeneratorScatter::getNewBScanInfo(int iBscanIndex, float& deta_x, float& deta_y)
{
	float A = iBscanIndex * pi / (m_pScanPatt->m_uiBc + 0.001);
	deta_x = m_pScanPatt->m_fR * cos(A);
	deta_y = -m_pScanPatt->m_fR * sin(A);
}

bool readscatterfile(std::string filename, int& snake, int& step) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> snake >> step) {
		return true;
	}
	else {
		return false;
	}
}

#define SWITCH_DIR\
	float tmp = fXstartTmp;\
	fXstartTmp = fXendTmp;\
	fXendTmp = tmp;\
	vxStepTmp = -vxStepTmp;

Trajectory* TrajectoryGeneratorScatter::initTrajV2(int type)
{
	int snake = 0;
	int iopen = 5;
	readscatterfile("c:/tmp/dac_scatter.txt", snake, iopen);
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);


	int BscanRepeat = m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat;

	int iNumAscan = m_pScanPatt->m_uiAc;
	double R = m_pScanPatt->m_fR;
	int BScan = m_pScanPatt->m_uiBc;

	float deta_x;
	float deta_y;
	int dir = 1;


	float beginP2pX = 0;
	float beginP2pY = 0;


	for (int path = 1; path <= BScan; path++)
	{
		getNewBScanInfo(path, deta_x, deta_y);
		trajectoryP2PExcV2(beginP2pX, -dir * deta_x + m_pScanPatt->m_fXc, beginP2pY, -dir * deta_y + m_pScanPatt->m_fYc, 0.0, 0.0, iopen);
		OneAscanV2(dir, deta_x, deta_y, iopen);
		beginP2pX = dir * deta_x + m_pScanPatt->m_fXc;
		beginP2pY = dir * deta_y + m_pScanPatt->m_fYc;
		dir *= -1;

		for (int i = 1; i < BscanRepeat; i++)
		{
			
			//回起点
			trajectoryP2PExcV2(beginP2pX, -dir * deta_x + m_pScanPatt->m_fXc, beginP2pY, -dir * deta_y + m_pScanPatt->m_fYc, 0.0, 0.0, iopen);
			OneAscanV2(dir, deta_x, deta_y, iopen);
			beginP2pX = dir * deta_x + m_pScanPatt->m_fXc;
			beginP2pY = dir * deta_y + m_pScanPatt->m_fYc;
			dir *= -1;
			//扫描
		}
		
		

	}
	trajectoryP2PExc(beginP2pX, 0, beginP2pY, 0);
	GetDacInputData();
	return m_Trajectory;
}


Trajectory* TrajectoryGeneratorScatter::initTraj(int type)
{

	int snake = 0;
	int iopen = 5;
	if (!readscatterfile("c:/tmp/dac_scatter.txt", snake, iopen)) {
		iopen = 20;
	}
	/*if (snake > 0) {
		return initTrajV2(2);
	}*/
	m_Trajectory = new Trajectory();
	m_Trajectory->SetScanPattern(*m_pScanPatt);


	int BscanRepeat = m_pScanPatt->m_uiNumBscanRepeat * m_pScanPatt->m_uiNumBscanAvgRepeat;

	int iNumAscan = m_pScanPatt->m_uiAc;
	double R = m_pScanPatt->m_fR;
	int BScan = m_pScanPatt->m_uiBc;

	float deta_x;
	float deta_y;
	int dir = m_pScanPatt->m_iXDir;


	float beginP2pX = 0;
	float beginP2pY = 0;


	for (int path = 1; path <= BScan; path++)
	{
		getNewBScanInfo(path, deta_x, deta_y);
		if (iopen > 0)
		{
			trajectoryP2PExc(beginP2pX, -dir * deta_x + m_pScanPatt->m_fXc, beginP2pY, -dir * deta_y + m_pScanPatt->m_fYc);
			OneAscanV2(dir, deta_x, deta_y, iopen);
		}			
		else
		{
			trajectoryP2PExc(beginP2pX, -dir * deta_x + m_pScanPatt->m_fXc, beginP2pY, -dir * deta_y + m_pScanPatt->m_fYc);
			OneAscan(dir, deta_x, deta_y);
		}
			

		
		for (int i = 1; i < BscanRepeat; i++)
		{
			beginP2pX = dir * deta_x + m_pScanPatt->m_fXc;
			beginP2pY = dir * deta_y + m_pScanPatt->m_fYc;
			//回起点
			if (iopen > 0)
			{ 
				trajectoryP2PExc(beginP2pX, -dir * deta_x + m_pScanPatt->m_fXc, beginP2pY, -dir * deta_y + m_pScanPatt->m_fYc);
				OneAscanV2(dir, deta_x, deta_y, iopen);
			}
			else
			{
				trajectoryP2PExc(beginP2pX, -dir * deta_x + m_pScanPatt->m_fXc, beginP2pY, -dir * deta_y + m_pScanPatt->m_fYc);
				OneAscan(dir, deta_x, deta_y);
			}
				
			//扫描
			


		}
		beginP2pX = dir * deta_x + m_pScanPatt->m_fXc;
		beginP2pY = dir * deta_y + m_pScanPatt->m_fYc;

		dir *= -1;

	}
	trajectoryP2PExc(beginP2pX, 0, beginP2pY, 0);
	GetDacInputData();
	return m_Trajectory;
}

void TrajectoryGeneratorScatter::OneAscan(int dir, double deta_x, double deta_y)
{
	//x = dir * deta_x:-1 * dir * 2 * deta_x / N_Aline : -1 * dir * deta_x;
	//yy = dir * deta_y:-1 * dir * 2 * deta_y / N_Aline : -1 * dir * deta_y;
	float x, y;

	for (int i = 0; i < m_pScanPatt->m_uiAc; ++i)
	{
		x = -dir * deta_x + i * dir * 2 * deta_x / (m_pScanPatt->m_uiAc - 1);
		y = -dir * deta_y + i * dir * 2 * deta_y / (m_pScanPatt->m_uiAc - 1);

		x += m_pScanPatt->m_fXc;
		y += m_pScanPatt->m_fYc;

		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
	}
}

void TrajectoryGeneratorScatter::OneAscanV2(int dir,double deta_x, double deta_y, int step)
{
	//x = dir * deta_x:-1 * dir * 2 * deta_x / N_Aline : -1 * dir * deta_x;
	//yy = dir * deta_y:-1 * dir * 2 * deta_y / N_Aline : -1 * dir * deta_y;
	float x, y;
	for (int i = 0; i < step; ++i) {
		x = -dir * deta_x - i * 2 * dir * deta_x / (m_pScanPatt->m_uiAc - 1);
		y = -dir * deta_y - i * 2 * dir * deta_y / (m_pScanPatt->m_uiAc - 1);
		x += m_pScanPatt->m_fXc;
		y += m_pScanPatt->m_fYc;
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_FLYBACK;
		tmp.print = 1;
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type, tmp.print);
	}
	int startIdx = m_Trajectory->getTrajactoryLength() - 1;
	int endIdx = m_Trajectory->getTrajactoryLength() - step;


	for (int i = 0; i < step; ++i) {
		m_Trajectory->AddEndPoint();
	}
	for (int i = startIdx; i >= endIdx; i--) {
		m_Trajectory->AddIdxPoint(i);
	}

	for (int i = 0; i < m_pScanPatt->m_uiAc; ++i)
	{		
		x = -dir * deta_x + i * dir * 2 * deta_x / (m_pScanPatt->m_uiAc - 1);
		y= -dir * deta_y + i * dir * 2 * deta_y / (m_pScanPatt->m_uiAc - 1);

		x += m_pScanPatt->m_fXc;
		y += m_pScanPatt->m_fYc;

		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_ACQUIRE;
		if (i == 0 || i == (m_pScanPatt->m_uiAc - 1)) {
			tmp.print = 1;
		}
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type, tmp.print);
	}

	for (int i = m_pScanPatt->m_uiAc; i < m_pScanPatt->m_uiAc + step; ++i) {
		x = -dir * deta_x + i * dir * 2 * deta_x / (m_pScanPatt->m_uiAc - 1);
		y = -dir * deta_y + i * dir * 2 * deta_y / (m_pScanPatt->m_uiAc - 1);
		x += m_pScanPatt->m_fXc;
		y += m_pScanPatt->m_fYc;
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		tmp.type = TP_FLYBACK;
		tmp.print = 1;
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type, tmp.print);
	}
	startIdx = m_Trajectory->getTrajactoryLength() - 1;
	endIdx = m_Trajectory->getTrajactoryLength() - step;
	for (int i = 0; i < step; ++i) {
		m_Trajectory->AddEndPoint();
	}
	for (int i = startIdx; i >= endIdx; i--) {
		m_Trajectory->AddIdxPoint(i);
	}
	/*
	for (int d = 0; d < 2; ++d)
	{
		TrajectoryPoint_t  tmp;
		tmp.x = x;
		tmp.y = y;
		//TP_SLOPE 保证连续调用  OneRasterAscanMoveX会触发启动TP_ACQUIRE信号
		//检测到TP_ACQUIRE 启动抓图，
		tmp.type = TP_SLOPE;
		m_Trajectory->pushBack(tmp.x, tmp.y, tmp.type);
	}*/
}