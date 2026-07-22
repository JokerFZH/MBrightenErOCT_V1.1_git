#pragma once

//#include <iostream>
#include <fstream>
#include <vector>
//
#include <numeric>
//#include <string>

#include "opencv2/core/utility.hpp"
#include "ControlFilter.h"
#include "SettingInfo.h"
#include <mutex>
#include "robotcontrol_global.h"

//#include  "robotic.h";
# if defined(ROBOTCONTROL_LIB)
#  define CONTRLFLOW_EXPORT Q_DECL_EXPORT
# else
#  define CONTRLFLOW_EXPORT Q_DECL_IMPORT
# endif

class DynamicTargetAdjust;
class Robotic;
class MessageProcess;
class FixationTrackCtrl;
const int LIGHT_STEP = 5;
const int LIGHT_LEN = 80; // 圆的半径+边缘控制

	enum EnfaceAcqStatus
	{
		EnfaceAcq_Init = 0,//初始状态    
		EnfaceAcq_Doing = 1,//采集中
		EnfaceAcq_Done = 2,//采集完毕
		EnfaceAcq_Err=3,//采集失败
	};
	
	//参考臂调整结果，0成功，1进行中，2失败，3初始值
	enum RefAdjStatus 
	{
		RefAdjState_Succ = 0,//0成功
		RefAdjState_Doing = 1,//1进行中
		RefAdjState_Fail = 2,//2失败
		RefAdjState_Init = 3,//3初始值
	};
	
	enum systemState
	{
		init = 0,//初始状态    
		prePos = 1,//预定位，相机开启但不运动
		firstPos = 2,//初定位，预定位到精定位的过渡状态，基于双目相机结果
		exactPos = 3,//精定位，持续跟踪运动，基于双目Z轴结果和中间xy结果
		exactPosOCTAdj = 4,//精定位调整参考臂，是否运动待定，目前跟踪运动，对焦完成可能再进入exactPos
		enfactAcq = 5,
		enfacePreview=6,
		enfaceSelect=7,
		acqOCT = 8,//OCT采集状态
		reset = 9,//机器人复位，其他状态到初始状态的过渡状态，初始状态下不可用
	    back = 10,  //机器人识别错误或OCT采集完成后沿z轴后退一段距离
		StateNum,
	};
	enum acqOctRbtState {
		rbt_init=0,
		rbt_moving,
		rbt_done,
	};
	//眼球位置信息
	struct PupilInfoPara
	{
		int time;//时间 
		//std::string time_str;//时间
		int  state; //识别是否成功   0 成功；非0 失败
		double centerX;//中心X方向偏移距离
		double centerY;//中心Y方向的像素
		double centerZ;//中心Z方向的距离
		double AngleX;//中心X方向的角度
		double AngleY;//中心Y方向的角度
	};

	class CONTRLFLOW_EXPORT ControlFlow
	{
	public:

		/*------------------识别结果------------------*/

		static cv::Point m_TwoEyeCenterLaR[4];//双目双眼位置
		static cv::Point m_FaceCenterLaR[2];//当前面部中心位置
		static cv::Point m_EyeCenterLaR[2];//当前眼睛像素位置
		static cv::Vec3d m_facePos;//双目相机识别结果
		static cv::Vec3d m_eyePos;//双目相机识别结果
		static double m_eyeCenterPreciseT[3];//中间相机识别结果，转换为实际尺寸
		static std::vector<double> m_EulerAngle_face; //匹配人脸的姿态的相机欧拉角
		static std::vector<double> m_EulerAngle_pupil; //匹配瞳孔的姿态的相机欧拉角，往右上看，[0]和[1]是负数
		static std::vector<double> m_EulerAngle_show;
		static std::vector<double> m_TempEulerAnglepupil_RX;    // 暂存多帧的RX注视角度
		static std::vector<double> m_TempEulerAnglepupil_RY;    // 暂存多帧的RY注视角度
		static std::vector<double> m_TempEyeCenterPrecise_X;    // 暂存多帧的瞳孔X位置坐标
		static std::vector<double> m_TempEyeCenterPrecise_Y;    // 暂存多帧的瞳孔Y位置坐标
		static std::vector<double> m_TempEulerAnglepupil_RX_forui;    // 暂存多帧的RX注视角度, 用于ui显示
		static std::vector<double> m_TempEulerAnglepupil_RY_forui;    // 暂存多帧的RY注视角度, 用于ui显示
		static int m_tracked_id[2];	// 追踪锁定的id

		static bool m_isTwoEye; //两边相机是否都识别到两只眼睛
		static bool m_pupilError; //判断中间相机是对准目标瞳孔
		static bool m_pupilRes; //中间相机识别是否成功
		static bool m_resGetEye[2]; //双目识别是否成功
		static bool m_resCalcEyeDis;//瞳孔距离计算结果
		static bool m_angleRes; //角度识别是否成功
		static bool m_headposeRes; //头部姿态计算是否成功
		static clock_t m_anglePicClkRes;
		static int m_OCTAdjRes; //参考臂调整结果，0成功，1进行中，2失败，3过程中目标移动

		//static int  m_OCTCnt;//OCT拍图循环次数
		static int  m_OCTIndex;//OCT拍图循环索引 1,..,m_OCTCnt
		static int  m_OCTFalseRepeatCnt;//一模式OCT重新拍图次数；
		static bool  m_OCTResState;//OCT拍图结果状态，true成功，false失败
		static bool m_needExactPosOCTAdj; //是否OCT对焦运动
		/*-------------------------------------------*/
		static char m_enfaceCtlStatus;
		static int m_enfaceCtlFailRetryTimes;
		static std::atomic<clock_t> m_start_tracking_time;

	
		static std::atomic<bool> m_ignore_eye_blink;

		static std::atomic<int> m_needReAcqFlag;
		static std::atomic<int> m_AcqOctRobtState;
		/*-----------------控制流程节点计数--------------*/

		static int m_PreciseNum; //精对位次数
		static int m_MoveErrorCount;
		static clock_t m_pupilLostStartTime;
		static int m_cameraErrorCnt;
		static int m_exactPosAdjCnt;
		static int m_exactPosOCTCnt;

		static int num_error; // 中间成功两边失败的次数大于num_erro次再执行后退
		static unsigned long long m_facePicNum;//面部拍照次数
		static unsigned long long m_pupilPicNum;//眼球拍照计数
		static bool m_moveFirst; //初定位是否已经运动
        static bool m_moveoverdistance;
		/*-----------------------------------------------*/



		/*-------------------状态相关及其他--------------*/

		static std::string m_aiFlag;
		static clock_t m_frameStartTime;
		static clock_t m_startOCTAcqTime;
		static clock_t octacqTime;
		static clock_t octlastFrameTime;
		static bool m_isPreciseScan;
		static float octacqZd;
		static float octlastFrameZd;
		static double m_dbPupilArticulation;
		static int  m_cameraStartState;//相机启动拍照标识；bit0 bit1 bit2 分别标识三个相机状态

		static systemState m_robotState;

		static std::vector <PupilInfoPara> m_aPupilInfo;
		static std::vector <PupilInfoPara> m_scanningPupilInfo;
		static int   OCTState; //0 初始态；1 完成图像采集（运动完成）；

		static float m_moveRx;
		static float m_moveYx;


		//连续满足对位要求的记录次数
		static unsigned long long  m_connectEnterPosCnt;//
		//进入精定位时间
		static clock_t m_enterExactPosTime;

		// BIT8固视灯自动调节相关变量
		static double m_autoAdjustedGuideAngleX;
		static double m_autoAdjustedGuideAngleY;
		static bool m_hasAutoAdjustment;

		//tcp坐标系
		static double m_Tcp_xyz[3];


		ControlFilter kf_pos2d_;
		ControlFilter kf_angle3d_;
	private:
		SettingInfo* m_settingInfo ;

		Robotic* m_robotic;  

		DynamicTargetAdjust* m_dynamicTargetAdj;
		FixationTrackCtrl* m_serialLight;
		MessageProcess* m_msgProcess;
		//SampleInfo* m_SampleInfo;

		std::function<int(int, void*)> m_octFunc;

		std::mutex  m_mtxPupilInfo;
	public:
		std::string m_showMsgInfo;
	public:

		ControlFlow();
		void reset_oct_acq_rbt_state();
		void SetRobotic(Robotic* robotic) { m_robotic = robotic; };
		void SetDynamicTargetAdjust(DynamicTargetAdjust* dynamicTargetAdj) { m_dynamicTargetAdj = dynamicTargetAdj; };
		void SetWzSerialPort(FixationTrackCtrl* serialLight) { m_serialLight = serialLight; };
		void SetMessageProcess(MessageProcess* msgProcess) { m_msgProcess = msgProcess; };

		void RegOCTFunc(std::function<int(int, void*)> func) {m_octFunc = func;};

		void showMsgInfo(std::string info);
		
		// 防撞判断：CI0 + 压力(CH0/CH1) + 电容 三阈值
		bool IsCollisionTriggered() const;
		void ChangeRobotState(systemState newState, int priority);//设备状态更改,加入优先级标识防止状态被多处重复更改
		void ServoTask();
		int ChangeTarget(std::vector<double> newTargetRel);
		int ChangeFixation(std::vector<double> newTargetRel);
		int ChangeGazeui(std::vector<double> newAngleRel);
		int MoveEndPos(double MaxX, double MaxY, double MaxZ);
		void Rotate(bool isLeft);


		int StartOCTFocus();//启动OCT对焦  
		int GetOCTFocusState(int& state);//查询OCT对焦状态 
		int startAccquirePre(); //准备启动OCT采集
		int startAccquire(); //启动OCT采集
		int GetOCTAcquireState();//0 :正在采集  1:正常结束采集； -1：异常结束
		int startEnfaceAccquireCtrlFlow(int mode=0);
		int getEnfaceAcquireStatus(int* status);
		//图像像素转发为距离  ，3个
		void pixelPupilTransfer(cv::Vec3f  cameraClc, double x, double y);

		void PushPupilInfo()
		{
			std::lock_guard<std::mutex> lock(m_mtxPupilInfo);
			if (m_aPupilInfo.size() > 2000)
			{
				m_aPupilInfo.erase(m_aPupilInfo.begin() + 1000, m_aPupilInfo.end());
			}
			m_aPupilInfo.push_back({ clock(), ControlFlow::m_pupilRes == true ? 0 : 1,
			ControlFlow::m_eyeCenterPreciseT[0], ControlFlow::m_eyeCenterPreciseT[1] ,
			ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil,
			ControlFlow::m_EulerAngle_pupil[0] - m_settingInfo->requiredAngle_pupil[0],
			ControlFlow::m_EulerAngle_pupil[1] - m_settingInfo->requiredAngle_pupil[1]
				});
		}
		void ClearPupilInfo();
		void PushScanningPupilInfo()
		{
			if (m_scanningPupilInfo.size() > 2000)
			{
				m_scanningPupilInfo.erase(m_scanningPupilInfo.begin() + 1000, m_scanningPupilInfo.end());
			}
			//m_scanningPupilInfo.push_back({ clock(), ControlFlow::m_pupilRes == true ? 0 : 1,
			m_scanningPupilInfo.push_back({ m_anglePicClkRes, ControlFlow::m_pupilRes == true ? 0 : 1,
			ControlFlow::m_eyeCenterPreciseT[0], ControlFlow::m_eyeCenterPreciseT[1] ,
			ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil,
			ControlFlow::m_EulerAngle_pupil[0] - m_settingInfo->requiredAngle_pupil[0],
			ControlFlow::m_EulerAngle_pupil[1] - m_settingInfo->requiredAngle_pupil[1]
				});
		}

		//角度预调整动作
		bool angleStateActive();
		//初定位动作
		void firstStateActive();
		/*
		void test();
		static unsigned __stdcall AlgorithmAccuracyTestEvent(void* param);
		static unsigned __stdcall AccuracyTestEvent(void* param);
		static unsigned __stdcall ResponseTestEvent(void* param);
		static unsigned __stdcall ReadRobotEvent(void* param);
		static unsigned __stdcall ReadArmEvent(void* param);
		*/
		static unsigned __stdcall ReadPosEvent(void* param);


		void StartMoveRx(int dir, bool state)
		{
			if (state)
			{
				m_moveRx = 1.1 * dir;
			}
			else
			{
				m_moveRx = 0;
			}
		}
		void StartMoveYx(int dir, bool state)
		{
			if (state)
			{
				m_moveYx = 1.1 * dir;
			}
			else
			{
				m_moveYx = 0;
			}
		}

		std::vector <PupilInfoPara> getPupilInfo();
	};