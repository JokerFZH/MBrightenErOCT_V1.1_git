#pragma once
#ifndef  __RobotSystem__h__
#define __RobotSystem__h__

#include "robotcontrol_global.h"
#include <thread>
#include <iostream>
#include <atomic>
#include "opencv.hpp"
#include "opencv2/core/utility.hpp"
#include "opencv2/imgcodecs/legacy/constants_c.h"
#include "opencv2/imgproc/types_c.h"
#include "opencv2/calib3d/calib3d.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"


#include "SettingInfo.h"


#include "ControlFlow.h"
#include "RobotSingularityMonitor.h"

#include <mutex>
#include <semaphore>
#include <QSemaphore>
#include <QObject>
#include <chrono>


class DahengCamera;
class IAlgEyeDetect;
class PupilGazeProcess;
class stereoMatch;
class MessageProcess;
class WzSerialPort;
class DynamicTargetAdjust;
//class MoreDetailForm;
class YOLOv8PupilGaze;
class HopeNetPose;
class Robotic;
class CfgPara;
#define CAMERA_NUM  3
//System::String stateString[5] = {"-停止状态-", "预定位状态", "初定位状态", "精定位状态", "-拍图状态-"};
/// <summary>
/// MainForm 摘要
/// </summary>
class ROBOTCONTROL_EXPORT RobotSystemCtrl : public QObject
{
	Q_OBJECT
public:
	ControlFlow* m_ctrlFlow;
	static unsigned int s_eyes_pic_saved_index;
	static unsigned int s_pupil_pic_saved_index;
private:
	YOLOv8PupilGaze* m_pupilProcess = nullptr;
	HopeNetPose* m_headposeProcess[2];
	SettingInfo* m_settingInfo = nullptr;
	stereoMatch* m_stereoMatch = nullptr;
	MessageProcess* m_msgProcess = nullptr;
	FixationTrackCtrl* m_serialLight = nullptr;
	IAlgEyeDetect* m_algEyeDetect[2] = { nullptr,nullptr };
	CfgPara* m_octSettinfo;
	//HopeNetPose* m_HopeNetPose;


	std::atomic<int>  m_CameraCapPicCnt;
	long     m_CameraCapPicIndex;

	//精定位识别结果
	std::mutex m_eyeCenterPreciseMutex;
	bool m_pupilResCalc;
	bool m_angleRes;
	clock_t m_anglePicClkRes;//图片采集时的时间
	//双目相机识别结果
	std::mutex m_eyeCenterFaceMutex;

	//多目相机模型同时加载时异常
	std::mutex modeLoad;

	bool m_resGetEyeGet[2] = { false,false }; //双目识别是否成功
	bool m_resGetEyeCache[2] = { false,false }; //双目识别是否成功
	bool m_resGetHeadPose[2] = { false,false }; //姿态识别是否成功
	bool m_facePoseTracking = false;
	clock_t m_PicGetEyeClk[2];
	clock_t m_PicGetEyeClkCache[2];//双目图片采集时的时间


	clock_t m_anglePicClkResTrack;//图片采集时的时间
	clock_t m_PicGetEyeClkTrack[2];//双目图片采集时的时间

	std::mutex m_trackFalgMutex;
	int  m_trackFalg=0;//0 没有跟踪；1 双侧跟踪；2 中心跟踪；
	
	double m_lastJointAngles[6];       // 上一次的关节角度
	std::chrono::steady_clock::time_point m_lastJointReadTime; // 上一次读取时间
	bool m_hasLastJointData;           // 是否有上一次的数据
	
	int threeCamFalseCnt = 0;
public:
	// 奇异点监控相关成员
	RobotSingularityMonitor* m_singularityMonitor;
	explicit RobotSystemCtrl(QObject* parent = nullptr);
	~RobotSystemCtrl();
	void RegOCTFunc(std::function<int(int, void*)> func);
	void DeleteObj();
	void SelfInit();
	void Start();
	void MoveForms();

	void MoveRelL(int axisID, int dir);
	void StopLongMove(int axisID, int dir);
	void SendLongMoveEvent();
	void timerRoboticTask();

	void setcamaraExposureTime(int exposuretime[3]);


	double* getEyeCenterPrecise() { return m_ctrlFlow->m_eyeCenterPreciseT; };
	double* getEulerAngle() { return &m_ctrlFlow->m_EulerAngle_face[0]; };
	double* getDynamicTargetPos();
	


	/// <summary>
	///双目相机协调处理
	/// </summary>
	/// <returns></returns>
	int ProcPicTask();
	/// <summary>
	/// 双目相机协调task
	/// </summary>
	/// <returns></returns>
	void  ProcessPic(void* param);
	/// <summary>
	/// 双目单相机处理task
	/// </summary>
	/// <returns></returns>
	void  ProcessFacePic(int index);
	/// <summary>
	/// 精定位处理相机task
	/// </summary>
	/// <param name="param"></param>
	void  ProcessPupilPic(void* param);
	//完成具体的跟踪控制
	void  RobotTrackTask();
	int doRobotPreTrack();
	int doStopRobotPreTrack();
	bool getFacePoseTrackingStatus();
	int doRobotTrack();
	void getRobotPos();

	//分析瞳孔稳定性
	void AnalysisPupilStability(std::vector <PupilInfoPara>& data);
	bool IfNeedRequireAgain(std::vector <PupilInfoPara>& data);
	void pixelPupilTransfer();

	/*int  GetOCTPos(float *octPoc);*/
	void CaptureConsRaw(int index,bool CaptureCons=false);
	void CaptureConsRemap(int index);
	void CaptureConsProcess(int index, int step);
	void CaptureConsProcessAndRawPic(int index, int step);
	void setCameraStart(int index, int state);

	//显示双目相机图片
	void UIShowFacePic();
	//显示瞳孔相机图片
	void UIShowPupilPic();
	void SetRobotInitPos();
	std::string GetRobotState(int&);
	int SetRobotFreeDriverState(bool state);
	unsigned long long m_iFrameNum = 0;
	std::string  GetShowMsg(int index); //{ return m_ctrlFlow->m_showMsgInfo; };
	void ClearShowMsg(int index) { m_ctrlFlow->m_showMsgInfo = ""; }
	int GoInitPos(double pos[]);
	bool SetAnglePos();

	std::vector<PupilInfoPara> getPupilInfo();

	double getPupilAngleX();
	double getPupilAngleY();

	void StartMoveRx(int dir,bool state);
	void StartMoveYx(int dir, bool state);
	void moveRobotToPixel(double offsetX, double offsetY);

	
	// 检查并处理BIT8固视灯自动调节的UI同步
	void checkAndEmitFixationLampAutoAdjustment();
	
	// 奇异点监控相关方法
	void startSingularityMonitoring();
	void stopSingularityMonitoring();
	void checkSingularityStatus();
//public slots:
//	void faceTraceToggleSig(bool toggled);
private slots:
	// 奇异点紧急停止处理
	void handleEmergencyStop(SingularityType type, const QString& message);
	
public:
	DynamicTargetAdjust* GetDynamicTargetAdj()
	{
		return m_dynamicTargetAdj;
	}
	Robotic* GetRobotic()
	{
		return m_robotic;
	}

	stereoMatch* GetStereoMatch()
	{
		return m_stereoMatch;
	}
	DahengCamera* GetCamera()
	{
		return m_camera;
	}

	Robotic* m_robotic;
	DynamicTargetAdjust* m_dynamicTargetAdj;
	DahengCamera* m_camera;
	//显示的工程提示信息
	std::string m_strMsgInfo;
	std::mutex m_msgMutex;
	void showMsgInfo(std::string info);
	//delegate void delegateShowMsgInfo(System::String^ info);
	//delegateShowMsgInfo^ m_showMsgInfo = gcnew MainCtrl::delegateShowMsgInfo(this, &MainForm::showMsgInfo);


	std::thread* m_threadProcessFacePicLeft;
	std::thread* m_threadProcessFacePicRight;
	std::thread* m_threadProcessPupilPic;
	std::thread* m_threadProcessPic;
	std::thread* m_threadProcessRobotTrack;

	QSemaphore m_semDoRobotTrack;
	QSemaphore m_semaPicProcess[3];
	QSemaphore m_semaPicProcessEnd[3];
	QSemaphore m_semaPicUIShow;
	//启停相机浏览控制
	QSemaphore m_semCameraPreview;//双目眼睛控制
	bool m_CameraPreview = false;
	QSemaphore m_semCameraPreviewPupil;//精定位相机控制

	bool m_showUI = false;
	bool m_showUIPupil = false;
	bool m_PupilIsUpData = false;
	cv::Mat g_cameraPicShow[CAMERA_NUM];
	cv::Mat m_uiImg[CAMERA_NUM];
	void* m_semShowUI;//UI 数据显示线程信号量
	void  CameraReset();

	int m_GetFacePicRes;

	bool OpenCamera();
	void Stop();
	void StopRobot();

	void Acq();
	void ResetRobot();
	//1ms 调用一次

	void timerUI_Tick() {
		//	static unsigned  long long cnt = 1;
		//	static unsigned  long long UIShowCnt = 1;
		//	cnt++;
		//	static unsigned   long timePre = clock();
		//	static unsigned  long  long frameCntPre = 0;
		//	if (cnt % 10 == 0)
		//	{
		//		//如果没有运行 m_showUI，单独显示机器人坐标
		//		if (cnt > UIShowCnt + 1000 / 50)
		//		{
		//			timerRoboticTask();
		//		}
		//		//this->lbTime->Text = DateTime::Now.ToString("yyyy-MM-dd HH:mm:ss");

		//		//简单使用长度判断信息是否有更新
		//		//if (textMsgInfo->Text->Length != m_strMsgInfo->Length)
		//		//{
		//		//	textMsgInfo->Text = m_strMsgInfo;
		//		//	textMsgInfo->SelectionStart = textMsgInfo->Text->Length;
		//		//	textMsgInfo->ScrollToCaret();
		//		//}
		//	}

		//	if (cnt % 20 == 0)
		//	{
		//		unsigned long timeCur = clock();
		//		float intervalTime = (timeCur - timePre) / 1000.0;
		//		unsigned long intervalFrame = m_iFrameNum - frameCntPre;
		//		timePre = timeCur;
		//		frameCntPre = m_iFrameNum;
		//		//lbFrameCnt->Text = Convert::ToString((int)((float)intervalFrame / intervalTime));
		//	}
		//	if (m_showUI == true)
		//	{
		//		UIShowCnt = cnt;

		//		Monitor::Enter(this);
		//		m_showUI = false;
		//		//UIShowFacePic();
		//		Monitor::Exit(this);
		//	}
		//}
	};
	public slots:
		void CameraCapturePic(int index);
	signals:
		void Blockstatus(bool status,int currentBlock);//发送参数更新当前块状态
		void dataReady(cv::Mat uiImg[CAMERA_NUM]);
		void acquireCompleted();
		void fixationLampAutoAdjusted(double newGuideAngleX, double newGuideAngleY); // 固视灯UI自动调节信号
		void singularityDetected(SingularityType type, const QString& message, double confidence);
		void emergencyStopTriggered(SingularityType type, const QString& message);
};
#endif // ! __RobotSystem__h__
