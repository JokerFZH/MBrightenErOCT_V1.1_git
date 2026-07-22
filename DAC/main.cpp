//***********************************************
// this file is used for debugging DAC project
// to debug this project
//	1: DAC->Proerties->General
//		Target Extension, change .dll to .exe
//		Configuration Type, change .dll to .exe
//	2: DAC->Set as StartUp project
//	3: Remove UI project, Controller project and ControllerWrap project
//	3: Start Debugging
//	4: build error window, click "No" Button
//***********************************************

#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <cstdlib>
#include "common.h"
#include "TrajectoryApi.h"
#include "Trajectory.h"
#include "AwgTrig.h"
//#include "cbw.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>


using namespace Gdiplus;
using namespace std;
#pragma comment (lib,"Gdiplus.lib")

// calibration params...
float fXMaxV = 8;
float fYMaxV = 8;
float fXScaleVM = 1.53; // [v/mm]
float fYScaleVM = 1.53; // [v/mm]




float fWaveEffi = 0.85;
std::string sPhyChannel = "Dev1";

float fExposureTime = 0.000005;//0.0001005  0.000025
uInt_32 uiUpdateRate = 1/fExposureTime; //[points/second]  40000   20000

float fFundusXOffsetV = 0 * fXScaleVM;
float fFundusYOffsetV = 0 * fYScaleVM;

// scan pattern params...
float fXRangeV = 2;   //×î´óX µçÑ¹ ²î£¨+ -£©
float fYRangeV = 2;
float fXOffsetV =0;
float fYOffsetV = 0;

uInt_32 uiNumPixel = 2048;
uInt_32 uiNumAscan = 800;
uInt_32 uiNumBscan = 800;
uInt_32 uiNumBcgrFrame = 1; // background frames
uInt_32 uiNumBscanRepeat = 1;
uInt_32 uiNumBscanAvgRepeat = 1;

//dac calinration
std::string sXChanName = "Dev1/ao1";
std::string sYChanName = "Dev1/ao2";
std::string sSwitchChanName = "Dev1/ao0";
bool bExterClked = false;
std::string sExterClkChanName = "PFI5";
unsigned long ulTrajGenRate = uiUpdateRate;

int iPreviewAScan = 800;
int iBackgroundAScan = 800;
int iFundusViewAScan = 800;

//normalize to -10 ~ 10
void normalizeTo10(std::vector<double>& vec)
{
	double max = *max_element(vec.begin(), vec.end());
	double min = *min_element(vec.begin(), vec.end());
	std::cout << max <<"	"<< min << std::endl;
	for (size_t i = 0; i < vec.size(); ++i)
	{
		//vec[i] = (vec[i] / max)*10;
		vec[i] = ((vec[i]-min) / (max-min)) * 20 - 10 ;
	}
}


void smooth(std::vector<unsigned short>& awg_input, std::vector<double>& sqa, std::vector<double>& swt, std::vector<double>&swt1)
//void smooth(unsigned int *awg_input, std::vector<double>& sqa, std::vector<double>& swt, std::vector<double>&swt1)
{
	for (size_t i = 0; i < sqa.size(); ++i)
	{
		awg_input.push_back(static_cast<unsigned short>(floor(sqa[i] * (32768 - 5000) / 9.07) + 32768));
		awg_input.push_back(static_cast<unsigned short>(floor(swt[i] * (32768 - 5000) / 9.07) + 32768));
		awg_input.push_back(static_cast<unsigned short>(floor(swt1[i] * (32768 - 5000) / 9.07) + 32768));
		//awg_input.push_back(static_cast<unsigned short>(floor(swt1[i] * (32768 - 5000) / 9.07) + 32768));
	}
}

// create trajectory for DAC card, if point type is TP_ACQUIRE, set ch0Val=5.0 for acquiring data
//bool createTraj(Trajectory* const traj)
//{
//	ofstream sqaout("sqa.txt", ofstream::out), xout("x.txt", ofstream::out), yout("y.txt", ofstream::out);
//	std::vector<double> vVals;
//	std::vector<double> sqa, xvec, yvec;
//	std::vector<unsigned short> awg_input;
//	vVals.clear();
//	size_t traj_len = traj->getTrajactoryLength();
//	vVals.resize(traj_len * 3);
//
//
//	float ch0Val = 0.0;
//
//	float xmax = fXMaxV;
//	float ymax = fYMaxV;
//
//	std::vector<TrajectoryPoint_t> trajPoints = traj->getTrajactoryPoints();
//	TrajectoryPoint_t traj_point;
//	
//	for (int i = 0; i < traj_len; i++)
//	{
//		traj_point = trajPoints[i];
//		ch0Val = 0.0;
//
//		if (traj_point.type == TP_ACQUIRE)
//			ch0Val = 10.0;
//		else
//			ch0Val = 0.0;
//
//		vVals[3 * i] = ch0Val;
//		vVals[3 * i + 1] = traj_point.x;
//		vVals[3 * i + 2] = traj_point.y;
//		sqa.push_back(ch0Val);
//		xvec.push_back(traj_point.x);
//		yvec.push_back(traj_point.y);
//		/*if (i + 1 != traj_len)
//		{
//			sqaout << ch0Val << "," << std::flush;
//			xout << traj_point.x << "," << std::flush;
//			yout << traj_point.y << "," << std::flush;
//		}
//		else
//		{
//			sqaout << ch0Val << "," << std::endl;
//			xout << traj_point.x << "," << std::endl;
//			yout << traj_point.y << "," << std::endl;
//		}*/
//		if (traj_point.x >= xmax || traj_point.y >= ymax)
//		{
//			DAC_LOGGER_DEBUG << __FUNCTION__ << "\t\t running to throw exception ";
//			DAC_LOGGER_DEBUG << __FUNCTION__ << "x	" << traj_point.x << "	y	" << traj_point.y << "	type	:" << traj_point.type;
//			throw std::invalid_argument("X Y output signal should smaller than Max");
//		}
//	}
//	normalizeTo10(xvec);
//	normalizeTo10(yvec);
//	for(size_t i=0; i<xvec.size(); ++i)
//	{
//		if (i + 1 != traj_len)
//		{
//			sqaout << sqa[i] << "," << std::flush;
//			xout << xvec[i] << "," << std::flush;
//			yout << yvec[i] << "," << std::flush;
//		}
//		else
//		{
//			sqaout << sqa[i] << "," << std::endl;
//			xout << xvec[i] << "," << std::endl;
//			yout << yvec[i] << "," << std::endl;
//		}
//	}
//	smooth(awg_input, sqa, xvec, yvec);
//	
//	int boardNum = 0;
//	int lowChan = 0;
//	int highChan = 2;
//	int Gain = BIP10VOLTS;
//	long Rate = 40000;
//	int NumPoints = awg_input.size();
//	cbStopBackground(boardNum, AOFUNCTION);
//	//int Options = BACKGROUND | CONTINUOUS | SIMULTANEOUS;
//	int Options = BACKGROUND | SIMULTANEOUS;
//	cbAOutScan(boardNum, lowChan, highChan, NumPoints, &Rate, Gain, awg_input.data(), Options);
//	sqaout.close();
//	xout.close();
//	yout.close();
//	DAC_LOGGER_INFO << __FUNCTION__ << "\t\t NIDacCard create Trajectory done.";
//	return true;
//}

// get trajectory for debugging
Trajectory* getTrajectory()
{

	uiUpdateRate = 1/fExposureTime;
	TrajectoryApi* trajApi = new TrajectoryApi();
	trajApi->setTrajectoryCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM, uiUpdateRate, fWaveEffi, sPhyChannel, fExposureTime, iPreviewAScan, iBackgroundAScan, iFundusViewAScan, fFundusXOffsetV, fFundusYOffsetV);
	trajApi->setScanPattern(fXRangeV, fYRangeV, fXOffsetV, fYOffsetV, uiNumPixel, uiNumAscan, uiNumBscan, uiNumBcgrFrame, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime);
	trajApi->setCircleScanPattern(800, 2, 1, 1, 0, 0, 0, 0,1.5);
	Trajectory* prevTrajXZ;
	Trajectory* prevTrajYZ;
	Trajectory* acqTraj;
	Trajectory* fundusTraj;
	Trajectory* crossAcqTraj;
	Trajectory* singleAcqTraj;
	Trajectory* back_traj;

	Trajectory* scatterAcqTraj;

	try
	{
		prevTrajXZ = trajApi->getPreviewTraj(0);
		prevTrajYZ = trajApi->getPreviewTraj(1);
		acqTraj = trajApi->getAcquireTraj();
		fundusTraj = trajApi->getFundusViewTraj();
		crossAcqTraj = trajApi->getCrossAcquireTraj();
		singleAcqTraj = trajApi->getSingleAcquireTraj();
		back_traj = trajApi->getBackgroundTraj();

		scatterAcqTraj = trajApi->getScatterTraj();
	} catch (std::exception & e)
	{
		cout << e.what()<<endl;
	}
	
	//return the trajectory which is needed for debugging
	//return prevTrajXZ;
	//return crossAcqTraj;
	//return back_traj;
	return acqTraj;
	//return scatterAcqTraj;
}

// change this to change too for debugging
// 1, show trajectory information in console
// 0, show trajectory drawing in UI
#if 1
	
int main()
{
	unsigned int buffzie = 1000;
	//std::remove("../log/sdoct_0.log");
	//freopen("sdoct_0.log", "w", stdout);
	Trajectory* trajectory = getTrajectory();
	//createTraj(trajectory);
	//system("pyplot.sh");
	//cout<<"-------------------\n trajectory out:\n"<<endl;
	trajectory->printTrajectory();
	//cbStopBackground(0, AOFUNCTION);

	DacCalibration* dacCali = new DacCalibration(fXMaxV, fYMaxV, fXScaleVM, fYScaleVM,
		sXChanName, sYChanName, sSwitchChanName,
		bExterClked, sExterClkChanName, ulTrajGenRate);
	AwgTrig awgTrig(*dacCali);
	awgTrig.SetLogFlag(16);
	awgTrig.setTrajectory(trajectory,0);

	while (true)
	{
		try
		{

			awgTrig.triggerTrajectory();
			cout << "triggerTrajectory" << endl;
			Sleep(1000);

		}
		catch (std::exception& ex)
		{
			std::cerr << ex.what() << std::endl;
		}
		//system("pause");
	}
	system("pause");
	return 0;
}

#else

// try graphics here
VOID OnPaint(HDC hdc)
{
   Graphics graphics(hdc);
  
   Pen* pen = new Pen(Color(0, 255, 0, 255));

   Trajectory* traj = getTrajectory();
   createTraj(traj);
   std::vector<TrajectoryPoint_t> points = traj->getTrajactoryPoints();

   // change scale and offset to fit the trajectory in canvas
   int scale = 100;
   int offset = 450;
   char buf[2048];
   sprintf(buf,"points total size: %d \n",points.size());OutputDebugString(buf);
   
   for(std::vector<TrajectoryPoint_t>::iterator iter=points.begin(); iter!=points.end()-1; ++iter) {

	   int x = (*iter).x * scale+offset;
	   int y = (*iter).y * scale+offset;
	   int x2 = (*(iter+1)).x * scale+offset;
	   int y2 = (*(iter+1)).y * scale+offset;

	    Sleep(1);
		// draw different point type with different color
		switch((*iter).type) {
			case TP_ACQUIRE:
				pen->SetColor(Color(255, 0, 0, 255)); //Blue
				sprintf(buf,"TP_ACQUIRE points: x:%f  y:%f \n",(*iter).x, (*iter).y); OutputDebugString(buf);
				break;
			case TP_SLOPE:
				pen->SetColor(Color(255, 255, 0, 0)); // Red
				break;
			case TP_FLYBACK:
				pen->SetColor(Color(255, 0, 255, 0)); // Green
				break;
			case TP_RAMP:
				pen->SetColor(Color(255, 0, 0, 0)); // Black
				break;
			case TP_BAD:
				pen->SetColor(Color(255, 255, 255, 0));
				break;
			}
	   
		pen->SetWidth(1);
		graphics.DrawLine(pen, x, y, x+1, y+1);
   }

   // draw the center point
   pen->SetColor(Color(255, 0, 0, 0)); // Black
   pen->SetWidth(2);
   graphics.DrawLine(pen, offset, offset, offset+1, offset+1);

   
   // draw the boundary of scan area
   pen->SetColor(Color(255, 255, 0, 0)); // Red
   int x1=(-fXRangeV/2+fXOffsetV)*scale+offset, x2=(fXRangeV/2+fXOffsetV)*scale+offset, y1=(-fYRangeV/2+fYOffsetV)*scale+offset, y2=(fYRangeV/2+fYOffsetV)*scale+offset;
   graphics.DrawLine(pen, x1, y1, x1, y2);
   graphics.DrawLine(pen, x2, y1, x2, y2);
   graphics.DrawLine(pen, x1, y1, x2, y1);
   graphics.DrawLine(pen, x1, y2, x2, y2);
   
}

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

INT WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, PSTR, INT iCmdShow)
{
   OutputDebugString("hello world\n");
   HWND                hWnd;
   MSG                 msg;
   WNDCLASS            wndClass;
   GdiplusStartupInput gdiplusStartupInput;
   ULONG_PTR           gdiplusToken;
   
   // Initialize GDI+.
   GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
   
   wndClass.style          = CS_HREDRAW | CS_VREDRAW;
   wndClass.lpfnWndProc    = WndProc;
   wndClass.cbClsExtra     = 0;
   wndClass.cbWndExtra     = 0;
   wndClass.hInstance      = hInstance;
   wndClass.hIcon          = LoadIcon(NULL, IDI_APPLICATION);
   wndClass.hCursor        = LoadCursor(NULL, IDC_ARROW);
   wndClass.hbrBackground  = (HBRUSH)GetStockObject(WHITE_BRUSH);
   wndClass.lpszMenuName   = NULL;
   wndClass.lpszClassName  = TEXT("GettingStarted");
   
   RegisterClass(&wndClass);
   
   hWnd = CreateWindow(
      TEXT("GettingStarted"),   // window class name
      TEXT("Getting Started"),  // window caption
      WS_OVERLAPPEDWINDOW,      // window style
      CW_USEDEFAULT,            // initial x position
      CW_USEDEFAULT,            // initial y position
      CW_USEDEFAULT,            // initial x size
      CW_USEDEFAULT,            // initial y size
      NULL,                     // parent window handle
      NULL,                     // window menu handle
      hInstance,                // program instance handle
      NULL);                    // creation parameters
	  
   ShowWindow(hWnd, iCmdShow);
   UpdateWindow(hWnd);
   
   while(GetMessage(&msg, NULL, 0, 0))
   {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
   }
   
   GdiplusShutdown(gdiplusToken);
   return msg.wParam;
}  // WinMain

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, 
   WPARAM wParam, LPARAM lParam)
{
   HDC          hdc;
   PAINTSTRUCT  ps;
   
   switch(message)
   {
   case WM_PAINT:
      hdc = BeginPaint(hWnd, &ps);
      OnPaint(hdc);
      EndPaint(hWnd, &ps);
      return 0;
   case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
   default:
      return DefWindowProc(hWnd, message, wParam, lParam);
   }

} // WndProc

#endif