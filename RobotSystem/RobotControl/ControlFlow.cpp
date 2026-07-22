#include "ControlFlow.h"
#include <chrono>
#include <iostream>
#include "math.h"
#include "robotic.h"
#include "MessageProcess.h"
#include "DynamicTargetAdjust.h"
#include "FixationTrackCtrl.h"

#include <thread>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <filesystem>
#include<QTimer>
#include<QDebug>
#include "../Common/Pubh/CfgPara.h"
#include "../Common/Pubh/cmd.h"
using namespace std;

/*------------------识别结果------------------*/

cv::Point ControlFlow::m_TwoEyeCenterLaR[4];//双目双眼位置
cv::Point ControlFlow::m_FaceCenterLaR[2];//当前面部中心位置
cv::Point ControlFlow::m_EyeCenterLaR[2];//当前眼睛像素位置
cv::Vec3d ControlFlow::m_facePos = cv::Vec3d(0, 0, 0);//双目相机识别结果
cv::Vec3d ControlFlow::m_eyePos = cv::Vec3d(0, 0, 0);//双目相机识别结果
double ControlFlow::m_eyeCenterPreciseT[3];//中间相机识别结果，转换为实际尺寸
std::vector<double> ControlFlow::m_EulerAngle_face(3, 0); //匹配人脸的姿态的相机欧拉角
std::vector<double> ControlFlow::m_EulerAngle_pupil(3, 0); //匹配瞳孔的姿态的相机欧拉角，往右上看，[0]和[1]是负数
std::vector<double> ControlFlow::m_EulerAngle_show(3, 0);
std::vector<double> ControlFlow::m_TempEulerAnglepupil_RX;    //  RX注视角度
std::vector<double> ControlFlow::m_TempEulerAnglepupil_RY;    // 暂存多帧的RY注视角度
std::vector<double> ControlFlow::m_TempEyeCenterPrecise_X;    // 暂存多帧的瞳孔X位置坐标
std::vector<double> ControlFlow::m_TempEyeCenterPrecise_Y;    // 暂存多帧的瞳孔Y位置坐标

std::vector<double> ControlFlow::m_TempEulerAnglepupil_RX_forui;    // 暂存多帧的RX注视角度，用于ui显示注视位置
std::vector<double> ControlFlow::m_TempEulerAnglepupil_RY_forui;    // 暂存多帧的RY注视角度，用于ui显示注视位置
int ControlFlow::m_tracked_id[2];   	// 追踪锁定的id

bool ControlFlow::m_isTwoEye = false; //两边相机是否都识别到两只眼睛
bool ControlFlow::m_pupilError = false; //判断中间相机是对准目标瞳孔
bool ControlFlow::m_pupilRes = false; //中间相机识别是否成功
bool ControlFlow::m_resGetEye[2] = { false,false }; //双目识别是否成功
bool ControlFlow::m_resCalcEyeDis = false;//瞳孔距离计算结果
bool ControlFlow::m_angleRes = false; //角度识别是否成功
bool ControlFlow::m_headposeRes = false; //角度识别是否成功
clock_t  ControlFlow::m_anglePicClkRes = 0;
int ControlFlow::m_OCTAdjRes = 0; //参考臂调整结果，0成功，1进行中，2失败，3初始值
int ControlFlow::m_OCTIndex = 1;
int ControlFlow::m_OCTFalseRepeatCnt = 0;//
bool ControlFlow::m_OCTResState = true;

bool ControlFlow::m_needExactPosOCTAdj = false;
char ControlFlow::m_enfaceCtlStatus = 0; 
int ControlFlow::m_enfaceCtlFailRetryTimes=0;
std::atomic<clock_t> ControlFlow::m_start_tracking_time;


std::atomic<bool> ControlFlow::m_ignore_eye_blink;

/*-------------------------------------------*/

std::vector<PupilInfoPara> ControlFlow::m_aPupilInfo;
std::vector <PupilInfoPara> ControlFlow::m_scanningPupilInfo;

//std::atomic<int> ControlFlow::m_needReAcqFlag;
std::atomic<int> ControlFlow::m_AcqOctRobtState;
/*-----------------控制流程节点计数--------------*/

int ControlFlow::m_PreciseNum; //精对位次数
int ControlFlow::m_MoveErrorCount = 0;
int ControlFlow::m_cameraErrorCnt = 0;
clock_t ControlFlow::m_pupilLostStartTime = 0;
int ControlFlow::m_exactPosAdjCnt = 0;
int ControlFlow::m_exactPosOCTCnt = 0;

int ControlFlow::num_error = 0; // 中间成功两边失败的次数大于num_erro次再执行后退
unsigned long long ControlFlow::m_facePicNum;//面部拍照次数
unsigned long long ControlFlow::m_pupilPicNum;//眼球拍照计数
bool ControlFlow::m_moveFirst = false; //初定位是否已经运动
bool ControlFlow::m_moveoverdistance = false;  //初定位初始距离是否超出范围
clock_t ControlFlow::m_enterExactPosTime = 0;

int cout_test = 0;
std::vector <double> m_anleRecord(6, 0);


/*-----------------------------------------------*/



/*-------------------状态相关及其他--------------*/

std::string ControlFlow::m_aiFlag = "init";
clock_t ControlFlow::m_frameStartTime;
clock_t ControlFlow::m_startOCTAcqTime;
clock_t ControlFlow::octacqTime;
clock_t ControlFlow::octlastFrameTime = 0;
bool ControlFlow::m_isPreciseScan;
float ControlFlow::octacqZd = 0;
float ControlFlow::octlastFrameZd = 0;

double ControlFlow::m_dbPupilArticulation;
int  ControlFlow::m_cameraStartState;//相机启动拍照标识；bit0 bit1 bit2 分别标识三个相机状态

systemState ControlFlow::m_robotState = systemState::init;
int ControlFlow::OCTState = 0;
float ControlFlow::m_moveRx = 0;
float ControlFlow::m_moveYx = 0;

// BIT8固视灯自动调节相关变量
double ControlFlow::m_autoAdjustedGuideAngleX = 0.0;
double ControlFlow::m_autoAdjustedGuideAngleY = 0.0;
bool ControlFlow::m_hasAutoAdjustment = false;

double ControlFlow::m_Tcp_xyz[3];

bool g_reading;

const int ENTER_ROBOT_DONE_CNT = 5;//连续几次满足对位要求进行oct采集
unsigned long long  ControlFlow::m_connectEnterPosCnt = 0;//


ControlFlow::ControlFlow()
	: kf_pos2d_(ControlFilter::Type::POS_2D)   // 2D 平面位置
	, kf_angle3d_(ControlFilter::Type::ANGLE_3D)  // yaw/pitch/roll（度）
{
	m_settingInfo = SettingInfo::GetInstance();
	kf_pos2d_.setMeasurementNoise(0.25); // R
	kf_pos2d_.setProcessNoise(0.1); // Q
	kf_angle3d_.setMeasurementNoise(1.0); // R
	kf_angle3d_.setProcessNoise(0.1); // Q
}
void ControlFlow::reset_oct_acq_rbt_state()
{
	cout_test =0;
	m_scanningPupilInfo.clear();
	ClearPupilInfo();
}
void ControlFlow::showMsgInfo(std::string info)
{
	if (m_showMsgInfo.size() != 0) {
		m_showMsgInfo += "RobotFlow:" + info + "\n";
	}
	else
	{
		m_showMsgInfo = "RobotFlow:" + info + "\n";
	}
}

bool ControlFlow::IsCollisionTriggered() const
{
	// 规则：
	// 1) 电容传感器读值 > 阈值 => 碰撞
	// 2) 压力传感器读值 < 阈值 => 碰撞
	// 3) CI0 光耦触发 => 碰撞
	if (m_robotic && m_robotic->IsCI0Blocked())
	{
		return true;
	}

	//CfgPara* cfg = CfgPara::GetInstance();
	//if (!cfg)
	//{
	//	return false;
	//}

	//// 压力（小于阈值即碰撞； CH0 或者CH1 小于各自阈值）
	//{
	//	const int ch0 = cfg->getPressCh0Value();
	//	const int ch1 = cfg->getPressCh1Value();
	//	if (ch0 < cfg->getPressCh0Threshold() || ch1 < cfg->getPressCh1Threshold())
	//	{
	//		return true;
	//	}
	//}

	//// 电容（大于阈值即碰撞）
	//{
	//	const int capVal = cfg->getCapSensorValue();
	//	if (capVal > cfg->getCapSensorThreshold())
	//	{
	//		return true;
	//	}
	//}

	return false;
}

void ControlFlow::ChangeRobotState(systemState state, int priority)
{
	if (m_robotState == state && m_robotState != reset)    //reset   可以多次进入
	{
		return;
	}

	// 当从对焦状态切换到其他状态时，中断对焦
	if (m_robotState == exactPosOCTAdj && 
		(state == prePos || state == reset || state == back || state == init))
	{
		// 通过OCT回调函数发送中断命令
		if (m_octFunc != nullptr)
		{
			m_octFunc(OCT_FOCUS_STOP_CMD, nullptr);  // 发送中断对焦命令
			std::cout << "检测到状态切换，已发送对焦中断命令" << std::endl;
		}
	}

	if ((m_robotState == init || m_robotState == reset) && priority == 0)
	{
		//先停止再复位
		m_robotic->StopTracking();
		m_robotic->Stop();
		// m_dynamicTargetAdj->StopServo(1);
		m_robotic->InitPos();
		m_robotState = state;
		m_enfaceCtlStatus = EnfaceAcq_Init;

		return;
	}


	if (state == systemState::init)
	{
		// m_dynamicTargetAdj->StopServo(1);
		m_robotic->Stop();
		m_settingInfo->Z_c_o = m_settingInfo->Z_c_o_orig;
		m_enfaceCtlStatus = EnfaceAcq_Init;


	}
	else if (state == systemState::reset)
	{
		m_robotState = state;
		//先停止再复位
		m_robotic->StopTracking();
		m_robotic->Stop();
		// m_dynamicTargetAdj->StopServo(1);
		m_robotic->InitPos();

		m_OCTFalseRepeatCnt = 0;
		m_pupilRes = false;
		m_resCalcEyeDis = false;
		m_MoveErrorCount = 0;
		m_isTwoEye = false;
		m_pupilError = false;
		m_moveFirst = false;
		num_error = 0;

		m_facePos[0] = 0;
		m_facePos[1] = 0;
		m_facePos[2] = 0;

		m_eyePos[0] = 0;
		m_eyePos[1] = 0;
		m_eyePos[2] = 0;
		m_EulerAngle_face[0] = 0;
		m_EulerAngle_face[1] = 0;
		m_EulerAngle_face[2] = 0;

		m_eyeCenterPreciseT[0] = 0;
		m_eyeCenterPreciseT[1] = 0;
		m_eyeCenterPreciseT[2] = 0;
		m_EulerAngle_pupil[0] = 0;
		m_EulerAngle_pupil[1] = 0;
		m_EulerAngle_pupil[2] = 0;

		m_tracked_id[0] = 1000;
		m_tracked_id[1] = 1000;

		m_serialLight->m_LightY = 240;
		m_serialLight->m_LightX = 240;

		// m_serialLight->lightCtrl();

		m_settingInfo->gaze_X = 200;
		m_settingInfo->gaze_Y = 200;
		m_OCTIndex = 1;
		m_enfaceCtlStatus = EnfaceAcq_Init;
		if (CfgPara::GetInstance()->m_isCollectCancel) {
			CfgPara::GetInstance()->m_isCollectCancel = false;
		}
		// 创建独立线程执行延时操作
		std::thread([this]() {
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));

			qDebug() << "独立线程中延迟执行audioPlay stop";

			if (FixationTrackCtrl::GetInstance() != nullptr)
			{
				qDebug() << "调用audioPlay(5)";
				FixationTrackCtrl::GetInstance()->stopAudio();
				qDebug() << "audioPlay(5)完成";
			}
			}).detach(); // 分离线程，让它独立运行
	}
	else if (state == systemState::back)
	{
		//先停止再复位
		m_robotic->StopTracking();
		m_robotic->Stop();
		// m_dynamicTargetAdj->StopServo(1);
		m_robotic->BackPos();

		m_pupilRes = false;
		m_resCalcEyeDis = false;
		m_MoveErrorCount = 0;
		m_isTwoEye = false;
		m_pupilError = false;
		m_moveFirst = false;
		//m_moveoverdistance = false;
		num_error = 0;

		m_facePos[0] = 0;
		m_facePos[1] = 0;
		m_facePos[2] = 0;

		m_eyePos[0] = 0;
		m_eyePos[1] = 0;
		m_eyePos[2] = 0;
		m_EulerAngle_face[0] = 0;
		m_EulerAngle_face[1] = 0;
		m_EulerAngle_face[2] = 0;

		m_eyeCenterPreciseT[0] = 0;
		m_eyeCenterPreciseT[1] = 0;
		m_eyeCenterPreciseT[2] = 0;
		m_EulerAngle_pupil[0] = 0;
		m_EulerAngle_pupil[1] = 0;
		m_EulerAngle_pupil[2] = 0;

		m_tracked_id[0] = 1000;
		m_tracked_id[1] = 1000;
		m_OCTFalseRepeatCnt = 0;
	}
	else if (state == systemState::prePos)
	{
		m_isPreciseScan = false;
		m_moveFirst = false;
		m_moveoverdistance = false;
		m_pupilPicNum = 0;
		m_facePicNum = 0;

		m_settingInfo->Z_c_o_corrected = 0;
		m_settingInfo->Z_c_o = m_settingInfo->Z_c_o_orig;
		m_OCTIndex = 1;
		m_OCTFalseRepeatCnt = 0;
		// 按照需要设定的角度，初始化固视灯的位置
		/*m_serialLight->m_LightY = 240 - (m_settingInfo->requiredAngle_pupil[0] - 0) / m_settingInfo->LightPixel;
		m_serialLight->m_LightX = 240 - (m_settingInfo->requiredAngle_pupil[1] - 0) / m_settingInfo->LightPixel;*/

		m_serialLight->m_LightY = 240 - 50 * (tan(m_settingInfo->requiredAngle_pupil[0] * 3.141593 / 180) - tan(0)) * 480 / 53.3;
		m_serialLight->m_LightX = 240 - 50 * (tan(m_settingInfo->requiredAngle_pupil[1] * 3.141593 / 180) - tan(0)) * 480 / 53.3;

		// m_serialLight->lightCtrl();
	}
	else if (state == systemState::firstPos)
	{
		m_robotic->StartTracking();
		m_moveFirst = false;
		ClearPupilInfo();
		m_enfaceCtlStatus = EnfaceAcq_Init;
		m_scanningPupilInfo.clear();
		m_anleRecord[0] = 0.0;
		m_anleRecord[1] = 0.0;
		m_anleRecord[2] = 0.0;
		m_anleRecord[3] = 0.0;
		m_anleRecord[4] = 0.0;
		m_anleRecord[5] = 0.0;
	}
	else if (state == systemState::exactPos)
	{
		//m_robotic->StartTracking();
		if (m_robotState == firstPos || m_robotState == prePos)
			//if (m_robotState != exactPosOCTAdj)
		{
			m_MoveErrorCount = 0;
			m_exactPosAdjCnt = 0;
			m_exactPosOCTCnt = 0;
			m_OCTAdjRes = RefAdjState_Init;
			m_isPreciseScan = true;
			if (m_settingInfo->IsConnPos)
			{
				m_PreciseNum = 0xffff;
			}
			else
			{
				m_PreciseNum = m_settingInfo->EndPosNum;
			}

			//不需要OCT对焦,启动准备扫描
			if ((m_settingInfo->FlowCtrlFlag & BIT1) == 0)
			{
				startAccquirePre();
			}
		}
		else  if (m_robotState == exactPosOCTAdj) //OCT对焦完成，进入精定位
		{
			m_OCTIndex = 1;
			//启动准备扫描
			startAccquirePre();
		}
		else if (m_robotState == systemState::acqOCT)
		{
			// 3秒后执行慢速提示音
			if (FixationTrackCtrl::GetInstance() != nullptr)
			{
				FixationTrackCtrl::GetInstance()->audioPlay(2); // slow_beep
			}
			//启动准备扫描
			startAccquirePre();
			m_robotic->StartTracking();
		}

		m_enterExactPosTime = clock();
	}
	else if (state == systemState::exactPosOCTAdj)
	{
		ClearPupilInfo();
		++m_exactPosAdjCnt;
		m_OCTAdjRes = RefAdjState_Init;
		StartOCTFocus();
	}
	else if (state == systemState::acqOCT)
	{
		ClearPupilInfo();
		m_scanningPupilInfo.clear();
		//m_robotic->StopTracking();
		// // m_dynamicTargetAdj->StopServo(1);
		//m_robotic->Stop();
		if (m_OCTResState)
		{
			m_OCTFalseRepeatCnt = 0;
		}
		else
		{
			m_OCTFalseRepeatCnt++;
		}
		m_connectEnterPosCnt = 0;
		//同步OCT采集
		startAccquire();
	}
	else if (state == systemState::enfactAcq) {
		if(CfgPara::GetInstance()->isEnfaceBigEnabled()){
			ClearPupilInfo();
			m_scanningPupilInfo.clear();
			int r = startEnfaceAccquireCtrlFlow();
			if (r == -1) {
				return;
			}
		}
		else{
			return;
		}
	}
	m_robotState = state;

	m_moveRx = 0;
	return;
}

void ControlFlow::ServoTask()
{
	if ((m_settingInfo->debugFlag & BIT2) != 0)
	{
		printf("ServoTask Begin: %ld\n", clock() - m_frameStartTime);
		//std::cout << "ServoTask Begin :   " << clock() << std::endl;
	}

	if (!m_settingInfo->IsConnPos)
	{
		m_PreciseNum--;
	}

	// 连续精定位
	if (m_PreciseNum >= 0)
	{
		bool pupilRes = false;//瞳孔相机是否识别成功
		bool eyesRes = false;//双目相机是否识别成功
		bool isMove = false;//是否执行运动，注意执行targetRel={0,0,0,0,0,0}和不执行有区别
		int transFlag = 0; //平移标识，0：小幅位移，赋零值；1：正常位移，正常赋值；2：位移超限，不执行运动； 
		int rotFlag = 0;  //旋转（或固视灯调整）标识，0：小幅角度，赋零值；1：正常角度，正常赋值；2：角度超限，3：角度失败
		std::vector<double> targetRel(6, 0); //相对运动数据
		std::vector<double> angleRel(3, 0);  //相对运动角度数据,不赋0

		// 精定位像素位置在图像以内且没有识别到另一只瞳孔
		if (abs(m_eyeCenterPreciseT[0]) < 50 && abs(m_eyeCenterPreciseT[1]) < 30 && m_pupilRes == true)
		{
			//中间相机识别成功
			pupilRes = true; //false
			m_pupilLostStartTime = 0; // 重置丢失时间
		}

		// 双目图像识别和定位计算成功
		if (m_resGetEye[0] && m_resGetEye[1] && m_resCalcEyeDis)
		{
			//两边相机识别成功
			eyesRes = true;

			//中间相机识别到错误眼睛而两边识别正确
			if (abs(m_eyeCenterPreciseT[0] - (m_eyePos[0] + m_settingInfo->X_c_o)) > 30)
			{
				pupilRes = false;
			}
		}

		// 各项识别成功时正常对位逻辑，【中间判断逻辑仅修改判断标识或更改状态，最后统一赋值】，后续逻辑修改请按此规则
		if (pupilRes && eyesRes)
		{
			m_MoveErrorCount = 0; //识别正确，错误清零
			m_pupilLostStartTime = 0;
			isMove = true;

			// 临时赋值，仅作增强可读性用，实际赋值在最后
			targetRel[0] = m_eyeCenterPreciseT[0];
			targetRel[1] = m_eyeCenterPreciseT[1];
			targetRel[2] = m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil;
			targetRel[3] = m_EulerAngle_pupil[0] - m_settingInfo->requiredAngle_pupil[0];
			//targetRel[3] = 0; //角度测试
			targetRel[4] = m_EulerAngle_pupil[1] - m_settingInfo->requiredAngle_pupil[1];
			//targetRel[5] = 0;
			targetRel[5] = m_robotic->RotCompensation();

			angleRel[0] = m_EulerAngle_pupil[0];
			angleRel[1] = m_EulerAngle_pupil[1];
			angleRel[2] = m_EulerAngle_pupil[2];


			//transFlag:
			// 限制单步最大移动范围，超出时不执行运动，相机硬件限制
			if (50 < abs(targetRel[0]) || 50 < abs(targetRel[1]) || 100 < abs(targetRel[2]))
			{
				transFlag = 2;
				m_aiFlag = "";
				if ((m_settingInfo->debugFlag & BIT3) != 0)
				{
					std::cout << "单步位移超出限制:" << targetRel[0] << "," << targetRel[1] << "," << targetRel[2]
						<< "," << targetRel[3] << "," << targetRel[4] << "," << targetRel[5] << std::endl;
				}
			}
			// 对位平移基本完成，执行运动到当前位置
			else if ((abs(targetRel[0]) < m_settingInfo->MinXY && abs(targetRel[1]) < m_settingInfo->MinXY && abs(targetRel[2]) < m_settingInfo->MinZ))
			{
				transFlag = 0;
				m_aiFlag = "PosAligented";
			}
			else
			{
				transFlag = 1;
			}


			// ui上实时显示注释位置
			/*ChangeGazeui(angleRel);*/

			//rotFlag:
			// 不判断角度，默认旋转对位完成
			if ((m_settingInfo->FlowCtrlFlag & BIT0) == 0)
			{
				rotFlag = 0;
			}
			// 平移对位初步完成，角度识别结果可用
			else
			{
				if ((3 > abs(targetRel[0]) && 3 > abs(targetRel[1]) && 1 > abs(targetRel[2])) && m_angleRes)
					//if ((m_settingInfo->MinXY > abs(targetRel[0]) && m_settingInfo->MinXY > abs(targetRel[1]) && 1 > abs(targetRel[2])) && m_angleRes)
				{
					if (abs(targetRel[3]) > 20 || abs(targetRel[4]) > 20)
					{
						rotFlag = 2;
						m_aiFlag += "";

						if ((m_settingInfo->debugFlag & BIT3) != 0)
						{
							std::cout << "单次角度超过限制:" << targetRel[3] << "," << targetRel[4] << "," << targetRel[5] << "," << std::endl;
						}
					}
					else if (abs(targetRel[3]) < m_settingInfo->MinR && abs(targetRel[4]) < m_settingInfo->MinR )//&& abs(targetRel[5]) < m_settingInfo->MinR)
					{
						rotFlag = 0;
						m_aiFlag += "GazeAligented";

						if ((m_settingInfo->debugFlag & BIT3) != 0)
						{
							std::cout << "单次角度小幅震荡:" << targetRel[3] << "," << targetRel[4] << "," << targetRel[5] << "," << std::endl;
						}
					}
					else
					{
						rotFlag = 1;
						m_aiFlag += "";
					}
				}
				else
				{
					rotFlag = 3;
					m_aiFlag += "GazeFailed";

					if ((m_settingInfo->debugFlag & BIT3) != 0)
					{
						std::cout << "角度识别失败或不可用:" << targetRel[3] << "," << targetRel[4] << "," << targetRel[5] << "," << std::endl;
					}
				}
			}


			// 平移或旋转超出限制
			if (transFlag == 2 || rotFlag == 2)
			{
				isMove = false;
			}
			// 正常对位
			else if (transFlag == 1 || rotFlag == 1)
			{
				isMove = true;
				//// 精定位之后的状态下若目标移动则需回精定位状态重新对位
				//ChangeRobotState(exactPos, 0);
				//if (m_robotState == exactPosOCTAdj)
				//{
				//    m_OCTAdjRes = 3;
				//}
			}
			// 对位完成
			if (transFlag == 0 && rotFlag == 0)
			{
				m_connectEnterPosCnt++;
				isMove = false;
				//m_robotic->Stop();
				//m_robotic->StopTracking();
				//// m_dynamicTargetAdj->StopServo(1);
				//isMove = false;

				//OCT参考臂调整对焦，启动动作在change内部
				if ((m_settingInfo->FlowCtrlFlag & BIT1) != 0)
				{
					if (m_robotState == exactPos && m_exactPosAdjCnt < 1)
					{
						ChangeRobotState(exactPosOCTAdj, 0);
						isMove = false;
					}
				}
				else
				{
					m_OCTAdjRes = RefAdjState_Succ; 
				}

				if ((m_robotState == exactPos || m_robotState == exactPosOCTAdj) && (m_OCTAdjRes == RefAdjState_Succ)) {

					if(CfgPara::GetInstance()->isEnfaceBigEnabled()) {
						if (m_enfaceCtlStatus == EnfaceAcq_Init) {
							ChangeRobotState(enfactAcq, 0);
						}
					}		
				}
				if (m_robotState == acqOCT) {
					if (m_connectEnterPosCnt >= ENTER_ROBOT_DONE_CNT)
					{
						m_AcqOctRobtState = acqOctRbtState::rbt_done;
					}
				}
				//开始OCT采集
				if ((m_settingInfo->FlowCtrlFlag & BIT2) != 0
					&& (m_robotState == exactPos || m_robotState == exactPosOCTAdj)
					&& (m_OCTAdjRes == RefAdjState_Succ))
				{
					
					////中间是否间隔3s才启动oct采集
					//if (!m_settingInfo->isSleepOCTAcq || 
					//	clock() - m_enterExactPosTime > 3000)//两次act采图至少间隔3秒
					//{
					//	ChangeRobotState(acqOCT, 0);
					//	isMove = false;
					//}
					ChangeRobotState(acqOCT, 0);
					isMove = false;
				}//没有选择oct拍图，oct对焦完成后状态回到精定位状态
				else  if ((m_settingInfo->FlowCtrlFlag & BIT2) == 0
					&& (m_robotState == exactPosOCTAdj)
					&& (m_OCTAdjRes == RefAdjState_Succ))
				{
					ChangeRobotState(exactPos, 0);
				}
			}
			else
			{
				m_connectEnterPosCnt = 0;
			}


			if ((m_settingInfo->debugFlag & BIT3) != 0)
			{
				std::cout << "pupilRes && eyesRes, isMove: " << isMove << ", transMove:" << transFlag << ",rotMove: " << rotFlag << std::endl;
				std::cout << "targetRel:  " << targetRel[0] << "," << targetRel[1] << "," << targetRel[2] << ","
					<< targetRel[3] << "," << targetRel[4] << "," << targetRel[5] << std::endl;
			}

			// 根据前述判断在此统一赋值，范围超限时不执行运动，赋值无意义，所以不作判断
			if (transFlag == 1)
			{
				targetRel[0] = m_eyeCenterPreciseT[0];
				targetRel[1] = m_eyeCenterPreciseT[1];
				targetRel[2] = m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil;
			}
			else
			{
				targetRel[0] = 0;
				targetRel[1] = 0;
				targetRel[2] = 0;
			}
			if ( ( ((m_settingInfo->FlowCtrlFlag & BIT9) != 0)    || ((m_settingInfo->FlowCtrlFlag & BIT8) != 0))
				&& rotFlag == 1)
			{
				targetRel[3] = m_EulerAngle_pupil[0] - m_settingInfo->requiredAngle_pupil[0];
				//targetRel[3] = 0; //角度测试
				targetRel[4] = m_EulerAngle_pupil[1] - m_settingInfo->requiredAngle_pupil[1];
				//targetRel[5] = m_EulerAngle_pupil[2] - m_settingInfo->requiredAngle_pupil[2];


				//if (abs(targetRel[3] - m_anleRecord[3]) > 4 || abs(targetRel[4] - m_anleRecord[4]) > 4 || !m_angleRes) {
				//	cout_test += 1;
				//}
				//else
				//{
				//	cout_test = 0;
				//}

				//if (cout_test > 5) {
				//	m_anleRecord[3] = targetRel[3];
				//	m_anleRecord[4] = targetRel[4];
				//	m_anleRecord[5] = targetRel[5];
				//}

				//else
				//{
				//	if (abs(targetRel[3] - m_anleRecord[3]) > 2 || abs(targetRel[4] - m_anleRecord[4]) > 2) {
				//		if (abs(targetRel[3] - m_anleRecord[3]) <= 4 && abs(targetRel[4] - m_anleRecord[4]) <= 4 && m_angleRes) {
				//			// 发送更新
				//			m_anleRecord[3] = targetRel[3];
				//			m_anleRecord[4] = targetRel[4];
				//			m_anleRecord[5] = targetRel[5];
				//		}
				//		else
				//		{
				//			// 按上次的值
				//			targetRel[3] = m_anleRecord[3];
				//			targetRel[4] = m_anleRecord[4];
				//			targetRel[5] = m_anleRecord[5];
				//		}
				//	}
				//	else
				//	{
				//		// 按上次的值
				//		targetRel[3] = m_anleRecord[3];
				//		targetRel[4] = m_anleRecord[4];
				//		targetRel[5] = m_anleRecord[5];
				//	}
				//}

			}
			else
			{
				targetRel[3] = 0;
				targetRel[4] = 0;
				targetRel[5] = 0;
			}

			if ((m_settingInfo->debugFlag & BIT3) != 0)
			{
				std::cout << "pupilRes && eyesRes: " << targetRel[0] << "," << targetRel[1] << "," << targetRel[2] << ","
					<< targetRel[3] << "," << targetRel[4] << "," << targetRel[5] << std::endl;
			}
		}

		//若中间相机瞳孔识别失败而两侧相机眼睛识别成功则使用两侧相机识别坐标移动
		else if (!pupilRes && eyesRes)
		{
			m_aiFlag = "PupilFailed";
			++m_MoveErrorCount;

			// 第一次检测到瞳孔丢失时记录起始时间，后续帧只累计时间，不重置
			if (m_pupilLostStartTime == 0)
			{
				m_pupilLostStartTime = clock();
			}

			// 眨眼约 0.5s 内不根据双目修正，超过 0.5s 才使用双目坐标纠偏
			clock_t lostDuration = clock() - m_pupilLostStartTime;
			if (lostDuration > 500)
			{
				m_settingInfo->Z_c_o = m_settingInfo->Z_c_o_orig;
				targetRel[0] = m_eyePos[0] + m_settingInfo->X_c_o;
				targetRel[1] = m_eyePos[1] + m_settingInfo->Y_c_o;
				targetRel[2] = m_eyePos[2] + m_settingInfo->Z_c_o - m_settingInfo->dZPupil;
			}
			isMove = true;

			if ((m_settingInfo->debugFlag & BIT3) != 0)
			{
				std::cout << "!pupilRes && eyesRes:" << targetRel[0] << "," << targetRel[1] << "," << targetRel[2] << ", errorcount:" << m_MoveErrorCount << ", lostTime:" << lostDuration << "ms" << std::endl;
			}
		}

		//若中间相机瞳孔识别成功而两侧相机眼睛识别失败则大概率为距离太近超出双目范围，后退纠错
		else if (pupilRes && !eyesRes)
		{
			m_aiFlag = "StereoFailed";
			//ChangeRobotState(exactPos, 0);
			if (m_MoveErrorCount % 8 == 4) // 两边相机连续两次失败再执行后退。可能是双目的算法漏识别眼睛
			{
				m_settingInfo->Z_c_o = m_settingInfo->Z_c_o_orig;

				targetRel[0] = m_eyeCenterPreciseT[0];
				targetRel[1] = m_eyeCenterPreciseT[1];
				targetRel[2] = -10;

				if ((m_settingInfo->debugFlag & BIT3) != 0)
				{
					std::cout << "pupilRes && !eyesRes:" << targetRel[0] << "," << targetRel[1] << "," << targetRel[2] << std::endl;
				}
			}
			m_MoveErrorCount += 2;
			isMove = true;
		}

		//三相机识别失败，错误累加
		else
		{
			m_aiFlag = "StereoFailed";
			//ChangeRobotState(exactPos, 0);
			m_MoveErrorCount += 3;
			if ((m_settingInfo->debugFlag & BIT3) != 0)
			{
				std::cout << "!pupilRes && !eyesRes, MoveErrorCount:" << m_MoveErrorCount << std::endl;
			}
			isMove = false;
		}

		//dddd 调试在acqoct状态不判断m_MoveErrorCount
		// 错误帧连续累加过阈值，自动复位
		//if (m_MoveErrorCount > 48 )
		if (m_MoveErrorCount > 48 && m_robotState != acqOCT)
		{
			std::cout << "MoveErrorReset, MoveErrorCount: " << m_MoveErrorCount << std::endl;
			showMsgInfo("识别错误，手臂复位 ");
			ChangeRobotState(reset, 0);
		}

		ChangeGazeui(angleRel);


		//修改固视灯位置
		if (m_robotState == systemState::exactPos || m_robotState == systemState::exactPosOCTAdj)
		{
			ChangeFixation(targetRel);
		}

		//执行运动目标切换;只有处于精定位状态并且目标在移动的时候，进行目标切换；
		if (IsCollisionTriggered())
		{
			ChangeRobotState(back, 0);
		}
		else {
			if (isMove==false) {
				targetRel = { 0.0,0.0,0.0,0.0,0.0,0.0 };
			}
			ChangeTarget(targetRel);
		}	
	}
	//精定位次数耗尽
	else
	{
		ChangeRobotState(prePos, 0);
	}

	if ((m_settingInfo->debugFlag & BIT2) != 0)
	{
		printf("ServoTask End: %ld\n", clock() - m_frameStartTime);
		//std::cout << "ServoTask End :   " << clock() << std::endl;
	}
}

int ControlFlow::ChangeTarget(std::vector<double> newTargetRel)
{
	//DDD cslong 20250609 
	//newTargetRel[0] = -newTargetRel[0];

	if (abs(newTargetRel[0]) > 10)
	{
		int ddd = 90;
	}
	//固视灯调整，机械臂旋转角置零
	if ((m_settingInfo->FlowCtrlFlag & BIT8) != 0)
	{
		newTargetRel[3] = 0;
		newTargetRel[4] = 0;
		newTargetRel[5] = 0;
	}
	else
	{
		// newTargetRel[3] = 0;
		 //newTargetRel[5] = 0;
		 //newTargetRel[5] = m_robotic->RotCompensation();
	}

	if (m_moveRx != 0)
	{
		newTargetRel[4] = m_moveRx;
	}
	if (m_moveYx != 0)
	{
		newTargetRel[3] = m_moveYx;
	}

	double pos[6];
	m_robotic->ReadActPos(pos, false, false);

	//左手坐标系转右手
	newTargetRel[1] = -newTargetRel[1];
	//newTargetRel[3] = 0;
	newTargetRel[4] = -newTargetRel[4];
	if ((m_settingInfo->debugFlag & BIT4) != 0) {
		cout << "====ChangeTarget:====" << clock() << ","
			/*<< newTargetRel[0] << "," << newTargetRel[1] << "," << newTargetRel[2] << ","*/
			<< newTargetRel[3] << "," << newTargetRel[4] << "," << newTargetRel[5] << ">>>>>>>>>>>>" <<
			"cur pos:"
			/*<< "," << pos[2]
			<< "," << pos[1]
			<< "," << pos[0]*/
			<< "," << pos[3]
			<< "," << pos[4]
			<< "," << pos[5]
			<< endl;
	}

	std::string str = "";
	std::ofstream file("../log/TrackingLog.csv");
	if (file.is_open())
	{
		file << str;
		file.close();
	}


	double x, y, z;
	//double x = m_dynamicTargetAdj->m_lastPos_getimg.m_data[2] - m_settingInfo->InitPosData_Tcp[2]+ newTargetRel[0];
	//double y = m_dynamicTargetAdj->m_lastPos_getimg.m_data[1] - m_settingInfo->InitPosData_Tcp[1]+ newTargetRel[1];
	//double z = m_dynamicTargetAdj->m_lastPos_getimg.m_data[0] - m_settingInfo->InitPosData_Tcp[0]+ newTargetRel[2];
	//double dRx = m_dynamicTargetAdj->m_lastPos_getimg.m_data[3] - m_settingInfo->InitPosData_Tcp[3]+ newTargetRel[3];
	//double dRy = m_dynamicTargetAdj->m_lastPos_getimg.m_data[4] - m_settingInfo->InitPosData_Tcp[4]+ newTargetRel[4];
	//double dRz = m_dynamicTargetAdj->m_lastPos_getimg.m_data[5] - m_settingInfo->InitPosData_Tcp[5]+ newTargetRel[5];

	/*double x = m_dynamicTargetAdj->m_lastPos_getimg.m_data[1] - m_settingInfo->InitPosData_Tcp[1] + newTargetRel[0];
	double y = m_dynamicTargetAdj->m_lastPos_getimg.m_data[2] - m_settingInfo->InitPosData_Tcp[2] + newTargetRel[1];
	double z = m_dynamicTargetAdj->m_lastPos_getimg.m_data[0] - m_settingInfo->InitPosData_Tcp[0] + newTargetRel[2];
	double dRx = m_dynamicTargetAdj->m_lastPos_getimg.m_data[3] - m_settingInfo->InitPosData_Tcp[3] + newTargetRel[3];
	double dRy = m_dynamicTargetAdj->m_lastPos_getimg.m_data[4] - m_settingInfo->InitPosData_Tcp[4] + newTargetRel[4];
	double dRz = m_dynamicTargetAdj->m_lastPos_getimg.m_data[5] - m_settingInfo->InitPosData_Tcp[5] + newTargetRel[5];

	if (abs(x) > 200 || abs(y) > 200 || abs(z) > 400
		|| abs(dRx) > 20 || abs(dRy) > 20 || abs(dRz) > 10)
	{
		newTargetRel[0] = 0;
		newTargetRel[1] = 0;
		newTargetRel[2] = 0;
		newTargetRel[3] = 0;
		newTargetRel[4] = 0;
		newTargetRel[5] = 0;


		cout << "ChangeTarget path out：" << x << "," << y << "," << z << ","
			<< dRx << "," << dRy << "," << dRz << endl;
		showMsgInfo("Target out: "+std::to_string(x) + " "+std::to_string(y) + " " + std::to_string(z) +
			" " + std::to_string(dRx) + " " + std::to_string(dRy) + " " + std::to_string(dRz));
	}*/
	//else
	//{
	//    x = m_dynamicTargetAdj->m_lastPos_getimg.m_data[1] - m_dynamicTargetAdj->m_pos_getimg.m_data[1];
	//    y = m_dynamicTargetAdj->m_lastPos_getimg.m_data[2] - m_dynamicTargetAdj->m_pos_getimg.m_data[2];
	//    z = m_dynamicTargetAdj->m_lastPos_getimg.m_data[0] - m_dynamicTargetAdj->m_pos_getimg.m_data[0];
	//    newTargetRel[0] -= x;
	//    newTargetRel[1] -= y;
	//    newTargetRel[2] += z;
	//}

	//	// 安全防撞判断：检查CI2光耦状态
	//if (m_robotic->IsCI0Blocked()) {
	//	// 光耦被遮挡，机器人在Z方向后退2厘米（20mm）
	//	newTargetRel[2] -= 20.0;  // Z轴负方向后退20mm

	//	if ((m_settingInfo->debugFlag & BIT3) != 0) {
	//		std::cout << "CI2光耦被遮挡，Z轴后退20mm进行防撞保护" << std::endl;
	//	}

	//	// 显示防撞信息
	//	showMsgInfo("检测到障碍物，执行防撞后退");
	//}

	if (m_robotState == systemState::enfactAcq) {
		newTargetRel = { 0.0,0.0,0.0,0.0,0.0,0.0 };
	}
	int ret = m_robotic->TrackingUpdate(newTargetRel);

	return ret;
}

int ControlFlow::ChangeFixation(std::vector<double> newTargetRel)
{
	static clock_t PreClock = clock() - 210;

	int lt = FixationTrackCtrl::GetInstance()->m_LightType;
	clock_t curClock = clock();

	if (lt == 6)
	{
		if (curClock < PreClock) {
			PreClock = curClock - 210;
		}
		//固视灯调整，调整后旋转角置零
		if ((m_settingInfo->FlowCtrlFlag & BIT8) != 0)
		{
			// 距离上一次更新固视灯过了200ms
			if (curClock > PreClock + 200)
			{
				if (newTargetRel[3] != 0 || newTargetRel[4] != 0)
				{
					cout << "Fixation: " << "m_eyeCenterPreciseTX: " << m_eyeCenterPreciseT[0] << endl;
					cout << "Fixation: " << "m_eyeCenterPreciseTY: " << m_eyeCenterPreciseT[1] << endl;
					m_TempEulerAnglepupil_RX.push_back(newTargetRel[3]);
					m_TempEulerAnglepupil_RY.push_back(newTargetRel[4]);
					m_TempEyeCenterPrecise_X.push_back(m_eyeCenterPreciseT[0]);
					m_TempEyeCenterPrecise_Y.push_back(m_eyeCenterPreciseT[1]);

				}
			}
			if (m_TempEulerAnglepupil_RX.size() >= 15)
			{

				double sum_RX = std::accumulate(m_TempEulerAnglepupil_RX.begin(), m_TempEulerAnglepupil_RX.end(), 0.0);
				double mean_RX = sum_RX / m_TempEulerAnglepupil_RX.size();
				double sum_RY = std::accumulate(m_TempEulerAnglepupil_RY.begin(), m_TempEulerAnglepupil_RY.end(), 0.0);
				double mean_RY = sum_RY / m_TempEulerAnglepupil_RY.size();

				double sum_X = std::accumulate(m_TempEyeCenterPrecise_X.begin(), m_TempEyeCenterPrecise_X.end(), 0.0);
				double mean_X = sum_X / m_TempEyeCenterPrecise_X.size();
				double sum_Y = std::accumulate(m_TempEyeCenterPrecise_Y.begin(), m_TempEyeCenterPrecise_Y.end(), 0.0);
				double mean_Y = sum_Y / m_TempEyeCenterPrecise_Y.size();


				PreClock = curClock;

				// 屏幕的X变化会改变RY
				/*int LightY_step = (m_settingInfo->requiredAngle_pupil[0] - mean_RX) / m_settingInfo->LightPixel;
				int LightX_step = (m_settingInfo->requiredAngle_pupil[1] - mean_RY) / m_settingInfo->LightPixel;*/

				int LightY_step = 50 * (tan(m_settingInfo->requiredAngle_pupil[0] * 3.141593 / 180) - tan((mean_RX + m_settingInfo->requiredAngle_pupil[0]) * 3.141593 / 180)) * 480 / 53.3;
				int LightX_step = 50 * (tan(m_settingInfo->requiredAngle_pupil[1] * 3.141593 / 180) - tan((mean_RY + m_settingInfo->requiredAngle_pupil[1]) * 3.141593 / 180)) * 480 / 53.3;

				if (abs(mean_RX) > m_settingInfo->MinR_Light || abs(mean_RY) > m_settingInfo->MinR_Light) {

					int LightY = m_serialLight->m_LightY + LightX_step;
					int LightX = m_serialLight->m_LightX - LightY_step;
					//cout << "Fixation: " << "Required_Y: " << m_settingInfo->requiredAngle_pupil[1] << ", " << "Required_X: " << m_settingInfo->requiredAngle_pupil[0] << endl;
					//cout << "Fixation: " << "mean_RY: " << mean_RY << ", " << "mean_RX: " << mean_RX << endl;
					//cout << "Fixation: " << "LightY_step: " << LightY_step << ", " << "LightX_step: " << LightX_step << endl;
					//cout << "Fixation: " << "LightY: " << LightY << ", " << "LightX: " << LightX << endl;
					cout << "Fixation: " << "mean_X: " << mean_X << endl;
					cout << "Fixation: " << "mean_Y: " << mean_Y << endl;

					double Radius = sqrt(pow((240 - LightY), 2) + pow((240 - LightX), 2));
					double Cos = (240 - LightX) / Radius;
					double Sin = (240 - LightY) / Radius;

					if (Radius > 204) {
						LightX = 240 - 204 * Cos;
						LightY = 240 - 204 * Sin;
					}
					else {
						LightY = LightX;
						LightX = 480-LightY;
					}

					/*LightY = LightY > 444 ? 444 : LightY;
					LightY = LightY < 36 ? 36 : LightY;

					LightX = LightX > 444 ? 444 : LightX;
					LightX = LightX < 36 ? 36 : LightX;*/

					m_serialLight->m_LightY = LightY;
					m_serialLight->m_LightX = LightX;

					m_serialLight->lightCtrl();

					// BIT8自动调节后，同步更新UI的引导角度
					// 将硬件坐标转换为角度值（与FixationLampController的转换逻辑一致）
					double newGuideAngleX = (LightY / 14.546 - 16) * 1.75;  // LightY对应AngleX
					double newGuideAngleY = (LightX / 14.546 - 16) * 1.75;  // LightX对应AngleY (需要反向)
					newGuideAngleY = -newGuideAngleY; // Y轴方向需要取反

					// 保存调整后的角度值，供RobotSystemCtrl获取并发射信号
					m_autoAdjustedGuideAngleX = newGuideAngleX;
					m_autoAdjustedGuideAngleY = newGuideAngleY;
					m_hasAutoAdjustment = true;

					//cout << "LightY: " << LightY << ", " << "LightX: " << LightX << endl;
					//cout << "mean_RY: " << mean_RY << ", " << "mean_RY: " << mean_RY << endl;

				}

				m_TempEulerAnglepupil_RX.clear();
				m_TempEulerAnglepupil_RY.clear();
				m_TempEyeCenterPrecise_X.clear();
				m_TempEyeCenterPrecise_Y.clear();

			}
			//StreamWriter^ wfile = gcnew StreamWriter("../log/FixationInfo/FixationInfo.csv", true);
			//System::String^ str = FixationTrackCtrl::GetInstance()->m_LightX.ToString() + ","
			//    + FixationTrackCtrl::GetInstance()->m_LightY.ToString() + ","
			//    + ControlFlow::m_EulerAngle_pupil[0].ToString() + ","
			//    + ControlFlow::m_EulerAngle_pupil[1].ToString();
			//wfile->WriteLineAsync(str);
			//wfile->Close();
			//newTargetRel[3] = 0;
			//newTargetRel[4] = 0;
			//newTargetRel[5] = 0;
		}
	}

	if (lt == 3)
	{
		/*StreamWriter wfile = gcnew StreamWriter("../log/FixationInfo/PatientsName.csv", true);
			QString str =
				+ clock() + ","
				+ ControlFlow::m_EulerAngle_pupil[0].ToString() + ","
				+ ControlFlow::m_EulerAngle_pupil[1].ToString();
			wfile->WriteLineAsync(str);
			wfile->Close();*/

		int m_LightX = 0;
		int m_LightY = 0;
		double m_EulerAngle_pupil_0 = ControlFlow::m_EulerAngle_pupil[0];
		double m_EulerAngle_pupil_1 = ControlFlow::m_EulerAngle_pupil[1];
		std::string curPatientName = CfgPara::GetInstance()->m_curPatientName;
		std::filesystem::create_directories("../log/FixationInfo");

		std::ostringstream oss;
		oss
			<< FixationTrackCtrl::GetInstance()->cottuShow_clock << ','
			<< clock() << ','
			<< m_EulerAngle_pupil_0 << ','
			<< m_EulerAngle_pupil_1;

		// 以追加模式写入文件
		//std::string fileName = "../log/FixationInfo/MCI_" + curPatientName + ".csv";
		std::string fileName = "../log/FixationInfo/MCI_" + string("0003.csv");
		std::ofstream file(fileName, std::ios::app);
		if (file.is_open()) {
			file << oss.str() << std::endl;
			file.close();
			//newTargetRel[3] = 0;
			//newTargetRel[4] = 0;
			//newTargetRel[5] = 0;
		}
	}
	int m_LightX = 0;
	int m_LightY = 0;
	double m_EulerAngle_pupil_0 = 0.0;
	double m_EulerAngle_pupil_1 = 0.0;

	return 0;
}


int ControlFlow::ChangeGazeui(std::vector<double> newAngleRel)
{
	m_TempEulerAnglepupil_RX_forui.push_back(newAngleRel[0]);
	m_TempEulerAnglepupil_RY_forui.push_back(newAngleRel[1]);

	if (m_TempEulerAnglepupil_RX_forui.size() >= 15)
	{
		double sum_RX_forui = std::accumulate(m_TempEulerAnglepupil_RX_forui.begin(), m_TempEulerAnglepupil_RX_forui.end(), 0.0);
		double mean_RX_forui = sum_RX_forui / m_TempEulerAnglepupil_RX_forui.size();
		double sum_RY_forui = std::accumulate(m_TempEulerAnglepupil_RY_forui.begin(), m_TempEulerAnglepupil_RY_forui.end(), 0.0);
		double mean_RY_forui = sum_RY_forui / m_TempEulerAnglepupil_RY_forui.size();

		/*int gaze_Y_step = -(0 - mean_RX_forui) / m_settingInfo->LightPixel;
		int gaze_X_step = -(0 - mean_RY_forui) / m_settingInfo->LightPixel;*/

		int gaze_Y_step = 50 * tan(mean_RX_forui * 3.141593 / 180) * 480 / 53.3;
		int gaze_X_step = 50 * tan(mean_RY_forui * 3.141593 / 180) * 480 / 53.3;
		//cout << "gaze_Y_step: " << gaze_Y_step << endl;
		//cout << "gaze_X_step: " << gaze_X_step << endl;

		int gaze_Y = 240 + gaze_Y_step;
		int gaze_X = 240 + gaze_X_step;

		double Radius_gaze = sqrt(pow((240 - gaze_Y), 2) + pow((240 - gaze_X), 2));
		double Cos_gaze = (240 - gaze_X) / Radius_gaze;
		double Sin_gaze = (240 - gaze_Y) / Radius_gaze;

		if (Radius_gaze > 240) {
			gaze_X = 240 - 240 * Cos_gaze;
			gaze_Y = 240 - 240 * Sin_gaze;

		}
		else {
			gaze_Y = gaze_Y;
			gaze_X = gaze_X;
		}

		/*gaze_Y = gaze_Y > m_settingInfo->LightYrange - LIGHT_LEN ? m_settingInfo->LightYrange - LIGHT_LEN : gaze_Y;
		gaze_Y = gaze_Y < LIGHT_LEN ? LIGHT_LEN : gaze_Y;

		gaze_X = gaze_X > m_settingInfo->LightXrange - LIGHT_LEN ? m_settingInfo->LightXrange - LIGHT_LEN : gaze_X;
		gaze_X = gaze_X < LIGHT_LEN ? LIGHT_LEN : gaze_X;*/

		m_settingInfo->gaze_Y = gaze_Y;
		m_settingInfo->gaze_X = gaze_X;

		//cout << "gaze_Y: " << gaze_Y << ", " << "gaze_X: " << gaze_X << endl;
		//cout << "mean_RY_forui: " << mean_RY_forui << ", " << "mean_RY_forui: " << mean_RY_forui << endl;

		m_TempEulerAnglepupil_RX_forui.clear();
		m_TempEulerAnglepupil_RY_forui.clear();

	}


	return 0;
}

int ControlFlow::MoveEndPos(double MaxX, double MaxY, double MaxZ)
{
	std::vector<double> targetRel(6, 0);
	targetRel[0] = m_eyePos[0] + m_settingInfo->X_c_o;
	targetRel[1] = m_eyePos[1] + m_settingInfo->Y_c_o;
	targetRel[2] = m_eyePos[2] + m_settingInfo->Z_c_o - m_settingInfo->dZPupil - 5;

	if (MaxX < abs(targetRel[0]) || MaxY < abs(targetRel[1]) || MaxZ < abs(targetRel[2]))
	{
		ControlFlow::m_moveoverdistance = true;
		return 1;
	}

	if (m_robotState != systemState::init)
	{
		if (m_dynamicTargetAdj->ChangeTarget(targetRel) == 0)
		{
			m_dynamicTargetAdj->StartSendPath();
		}
	}



	m_dynamicTargetAdj->StopServo(2);

	//while (m_dynamicTargetAdj->IsMove())
	//{
	//    std::this_thread::sleep_for(std::chrono::milliseconds(5));
	//}

	return 0;
}

void ControlFlow::Rotate(bool isLeft)
{
	double angle = 0;
	std::vector<double> targetRel(6, 0);
	//double dist1 = m_settingInfo->dZPupil - m_settingInfo->Z_c_o + 100;
	//double dist2 = m_eyePos[2]; 	[外部代码]	

	if (isLeft && m_resGetEye[0])
	{
		targetRel[4] = m_EulerAngle_face[1] + angle; //+      angle_yaw  angle
	}
	else
	{
		targetRel[4] = m_EulerAngle_face[1] - angle; //-        angle_yaw
	}
	targetRel[5] = m_EulerAngle_face[2];

	//m_robotic->Rotate(facedegree, dist1);

	if (m_robotState != systemState::init)
	{
		if (m_dynamicTargetAdj->ChangeTarget(targetRel) == 0)
		{
			m_dynamicTargetAdj->StartSendPath();
		}
	}

	m_dynamicTargetAdj->StopServo(3);

	while (m_dynamicTargetAdj->IsMove())
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
}

//启动OCT对焦  
int ControlFlow::StartOCTFocus()
{
	if ((m_settingInfo->FlowCtrlFlag & BIT4) != 0)
	{
		showMsgInfo("OCT 对焦（模拟） ");
		return 0;
	}

	unsigned char data[3] = { 2 }; //1 :等待完成；2 ：立即返回
	//showMsgInfo("开始OCT图像 "+clock().ToString());
	int res = 0;
	if (m_msgProcess != NULL)
	{
		if (m_msgProcess->sendMagReq(OCT_FOCUS_START_CMD, data, 3) == NULL)
		{
			res = -1;
		}
	}
	else
	{
		res = m_octFunc(OCT_FOCUS_START_CMD, NULL);
	}

	if (res != 0)
	{
		showMsgInfo("OCT系统异常");
	}
	else
	{
		showMsgInfo("OCT 对焦开始");
	}

	return 0;
}

int ControlFlow::GetOCTFocusState(int& state)
{
	if ((m_settingInfo->FlowCtrlFlag & BIT4) != 0)
	{
		state = 0;
		octacqTime = clock();
		return 0;
	}
	double data[3] = { 34.4,55,67.5 };
	unsigned char resData[512];
	int res = 0;
	if (m_msgProcess != NULL)
	{
		if (m_msgProcess->sendMagReq(OCT_FOCUS_STATE_CMD, data, 3) == NULL)
		{
			res = -1;
		}
	}
	else
	{
		res = m_octFunc(OCT_FOCUS_STATE_CMD, resData);
	}
	if (res != 0)
	{
		//showMsgInfo("参考臂调整对焦成功");
		state = 2;
		octacqTime = 0;
		showMsgInfo("参考臂调整命令失败");
		return 1;
	}
	else
	{
		if (((unsigned short*)resData)[1] == 0)
		{
			showMsgInfo("参考臂调整对焦成功");
			state = 0;
		}
		else if (((unsigned short*)resData)[1] == 2)
		{
			showMsgInfo("参考臂调整对焦失败");
			state = 2;
		}
		else
		{
			state = 1;
		}
		return 0;
	}
}

int ControlFlow::GetOCTAcquireState()
{
	if ((m_settingInfo->FlowCtrlFlag & BIT4) != 0)
	{
		int time = clock() - m_startOCTAcqTime;
		if (time > 8000)
		{
			showMsgInfo("over time! oct end move; time0: ");// +m_startOCTAcqTime.ToString() + "  time1:" + clock().ToString());
			return 1;
		}
		else
		{
			return 0;
		}
	}
	double data[3] = { 34.4,55,67.5 };
	unsigned char res[512];
	int resFlag = 0;
	if ((m_msgProcess != NULL) && (m_msgProcess->sendMagReq(OCT_STATE_ACQ_CMD, data, 3, res) == NULL))
	{
		resFlag = -1;
	}
	else {
		resFlag = m_octFunc(OCT_STATE_ACQ_CMD, res);
	}
	if (resFlag != 0)
	{
		showMsgInfo("OCT 系统异常");
		return -1;
	}
	else
	{
		//		((short*)para)[1] = -1;
		//((short*)para)[2] = 1;
		if ((((short*)res)[1] == -1) && (((short*)res)[2] == 1)) {
			return -1;
		}
		if (((unsigned short*)res)[1] == 0)
		{
			OCTState = ((unsigned short*)res)[2];
			return 0;
		}
		else if (((unsigned short*)res)[1] == 1)
		{
			OCTState = 1;
			showMsgInfo("oct end move; time0: ");// +((unsigned long*)res)[1].ToString() + "  time1:" + ((long*)res)[2].ToString());
			return 1;
		}
		else
		{
			OCTState = 1;
			showMsgInfo("OCT_STATE_ACQ_CMD   rec error: ");// +((unsigned long*)res)[1].ToString());
			return 1;
		}
	}
}
int ControlFlow::startAccquirePre()
{
	unsigned char data[3] = { 2 }; //1 :等待完成；2 ：立即返回
	data[0] = m_settingInfo->m_octBscanStep;
	data[1] = m_OCTIndex;
	int res = 0;
	res = m_octFunc(OCT_PRE_ACQ_CMD, data);
	if (res != 0)
	{
		showMsgInfo("OCT系统异常");
		return 0xffff;
	}
	else
	{
		showMsgInfo("OCT图像准备采集 ");
		return 0;
	}
}
int ControlFlow::startAccquire()
{
	m_startOCTAcqTime = clock();
	if ((m_settingInfo->FlowCtrlFlag & BIT4) != 0)
	{
		showMsgInfo("OCT图像采集开始（模拟） ");
		return 0;
	}
	try
	{
		unsigned char data[3] = { 2 }; //1 :等待完成；2 ：立即返回
		data[0] = m_settingInfo->m_octBscanStep;
		data[1] = m_OCTIndex;
		//showMsgInfo("开始OCT图像 "+clock().ToString());
		//void* res = m_msgProcess->sendMagReq(OCT_START_ACQ_CMD, data, 3);
		int res = 0;
		if (m_msgProcess != NULL && (m_msgProcess->sendMagReq(OCT_START_ACQ_CMD, data, 3) == NULL))
		{
			res = -1;
		}
		else
		{
			res = m_octFunc(OCT_START_ACQ_CMD, data);
		}
		OCTState = 0;
		if (res != 0)
		{
			showMsgInfo("OCT系统异常");
			return 0xffff;
		}
		else
		{
			showMsgInfo("OCT图像采集开始 ");
			return 0;
		}
	}
	catch (std::exception ex)
	{
		std::cout << "send message to oct system is  error!!  " << ex.what() << std::endl;
		showMsgInfo("OCT采集命令异常！");
		return 0xffff;
	}
}
int ControlFlow::getEnfaceAcquireStatus(int* status)
{
	double data[3] = { 0.0,0.0,0.0 };
	int res = 0;
	if (m_msgProcess != NULL)
	{
		if (m_msgProcess->sendMagReq(OCT_START_ENFACE_QUERY_CMD, data, 3) == NULL)
		{
			res = -1;
		}
	}
	else
	{
		res = m_octFunc(OCT_START_ENFACE_QUERY_CMD, status);
	}

	return res;
}
int ControlFlow::startEnfaceAccquireCtrlFlow(int mode)
{
	if (CfgPara::GetInstance()->m_isCollectCancel) {
		CfgPara::GetInstance()->m_isCollectCancel = false;
	}
	if ((!CfgPara::GetInstance()->isEnfaceBigEnabled())) {
		return -1;
		std::cout << "need to enable enface acq firstly" << std::endl;
	}
	m_startOCTAcqTime = clock();
	try
	{
		EnfaceAcqParams data;
		if(mode==0){
			data.scanmode = "ACQ_ENFACE_BIG";
		}
		else{
			data.scanmode = "ACQ_ENFACE_SM";
		}		
		data.index=0;
		int res = 0;
		res = m_octFunc(OCT_START_ENFACE_ACQ_CMD, &data);
		std::cout << "start enface accquire" << std::endl;
	}
	catch (std::exception ex)
	{
		std::cout << "send message to oct system is  error!!  " << ex.what() << std::endl;
		showMsgInfo("OCT采集enface命令异常！");
		return 0xffff;
	}
}
void ControlFlow::ClearPupilInfo()
{
	std::lock_guard<std::mutex> lock(m_mtxPupilInfo);
	m_aPupilInfo.clear();
}

void ControlFlow::pixelPupilTransfer(cv::Vec3f  cameraClc, double x, double y)
{
	m_eyeCenterPreciseT[0] = (cameraClc[0] - x - m_settingInfo->PixelOffset_x) * m_settingInfo->PupilPixelSize; // + 160
	m_eyeCenterPreciseT[1] = -(cameraClc[1] - y - m_settingInfo->PixelOffset_y) * m_settingInfo->PupilPixelSize;
	m_eyeCenterPreciseT[2] = ControlFlow::m_eyePos[2] + m_settingInfo->Z_c_o;

	// SpacePoint curPos;
	// m_robotic->ReadActPos(curPos.m_data, false);
	// double xStep = m_dynamicTargetAdj->m_pos_getimg.m_data[0] - curPos.m_data[0];
	// double yStep = m_dynamicTargetAdj->m_pos_getimg.m_data[1] - curPos.m_data[1];
	// double zStep = m_dynamicTargetAdj->m_pos_getimg.m_data[2] - curPos.m_data[2];
	// cout << "000x " << m_eyeCenterPreciseT[0] << " Y " << m_eyeCenterPreciseT[1] << " x " << m_eyeCenterPreciseT[2] << endl;
	// m_eyeCenterPreciseT[0] -= zStep;
	// m_eyeCenterPreciseT[1] -= xStep;
	// m_eyeCenterPreciseT[2] = yStep ;
	//// m_dynamicTargetAdj->m_lastPos_getimg.printf(" lastPos_getimg");
	// //m_dynamicTargetAdj->m_pos_getimg.printf(" m_pos_getimg");

	// cout << "ddddx " << xStep << " Y" << yStep << " x " << zStep << endl;
	// cout << "eeeex " << m_eyeCenterPreciseT[0] << " Y " << m_eyeCenterPreciseT[1] << " x " << m_eyeCenterPreciseT[2] << endl;


}

void ControlFlow::firstStateActive()
{
	std::vector<double> targetRel(6, 0); //相对运动数据
	// 双目图像识别和定位计算成功
	if (m_resGetEye[0] && m_resGetEye[1] && m_resCalcEyeDis)
	{

		m_settingInfo->Z_c_o = m_settingInfo->Z_c_o_orig;
		targetRel[0] = m_eyePos[0] + m_settingInfo->X_c_o;
		targetRel[1] = m_eyePos[1] + m_settingInfo->Y_c_o;
		targetRel[2] = m_eyePos[2] + m_settingInfo->Z_c_o - m_settingInfo->dZPupil;
	}
	ChangeTarget(targetRel);
}

bool ControlFlow::angleStateActive()
{
	cv::Point2d loc{ 0.0, 0.0 };
	cv::Vec3d angle{ 0.0, 0.0, 0.0 };
	std::vector<double> targetRel(6, 0); //相对运动数据
	// 双目图像识别和定位计算成功
	if (m_headposeRes)
	{
		loc.x = m_facePos[0] + m_settingInfo->X_c_o;
		loc.y = m_facePos[1] + m_settingInfo->Y_c_o;
		loc = kf_pos2d_.update(loc);
		if (cv::norm(loc) < 3) {

			angle[0] = -m_EulerAngle_face[1] - m_settingInfo->requiredAngle_face[0];
			angle[1] = -m_EulerAngle_face[0] - m_settingInfo->requiredAngle_face[1];
			angle[2] = m_robotic->RotCompensation() + m_EulerAngle_face[2] - m_settingInfo->requiredAngle_face[2];
			angle = kf_angle3d_.update(angle);
			//if(cv::norm(loc) < 1 && cv::norm(angle) < 1) {
			if (cv::norm(angle) < 1) {
				m_robotic->StopTracking();
				m_robotic->Stop();
				m_robotic->ResetTCP(m_Tcp_xyz[0], m_Tcp_xyz[1], m_Tcp_xyz[2]);
				return false;
			}
		}
	}
	//else {
	//	loc = kf_pos2d_.predict2D();
	//	angle = kf_angle3d_.predict3D();
	//}
	targetRel[0] = loc.x;
	targetRel[1] = loc.y;
	targetRel[3] = angle[0];
	targetRel[4] = angle[1];
	targetRel[5] = angle[2];
	ChangeTarget(targetRel);
	return true;
}

#if 0
void ControlFlow::test()
{
	//_beginthreadex(NULL, 0, &ControlFlow::AlgorithmAccuracyTestEvent, this, 0, NULL);

	//_beginthreadex(NULL, 0, &ControlFlow::AccuracyTestEvent, this, 0, NULL);

	//g_reading = true;
	_beginthreadex(NULL, 0, &ControlFlow::ReadRobotEvent, this, 0, NULL);

	//_beginthreadex(NULL, 0, &ControlFlow::ResponseTestEvent, this, 0, NULL);
	/*if (!g_reading)
	{
		g_reading = true;
		_beginthreadex(NULL, 0, &ControlFlow::ReadRobotEvent, this, 0, NULL);
		_beginthreadex(NULL, 0, &ControlFlow::ReadArmEvent, this->m_comPort, 0, NULL);
	}
	else
	{
		g_reading = false;
	}*/
}


unsigned __stdcall ControlFlow::AlgorithmAccuracyTestEvent(void* param)
{
	ControlFlow* m_ctrlFlow = (ControlFlow*)param;

	int cnt = 0;
	int CNT = 200;
	int step = 1600; //1mm 1602 1666
	double endPos[6] = {};
	std::vector<double> testStep = { 20, 21, 22, 23, 24, 25, 24, 23,22,21,20,19,18,17,16,15,16,17,18,19,20 };//mm
	std::string str;

	for (int index = 0; index < testStep.size(); index++) {
		endPos[0] = 0;
		endPos[1] = 0;
		endPos[2] = 0;

		m_ctrlFlow->showMsgInfo("电机运动" + index.ToString());
		while (!m_ctrlFlow->m_comPort->GotoAbsPos(step * testStep[index], 1))
		{
			++cnt;
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			if (cnt > 10)
			{
				std::cout << "GotoAbsPos false" << std::endl;
				return 0;
			}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));

		m_ctrlFlow->showMsgInfo("开始记录" + index.ToString());
		for (int i = 0; i < CNT; ++i)
		{
			endPos[0] += m_eyeCenterPreciseT[0];
			endPos[1] += m_eyeCenterPreciseT[1];
			endPos[2] += m_eyeCenterPreciseT[2];

			str += std::to_string(index) + "," + std::to_string(m_eyeCenterPreciseT[0]) + "," + std::to_string(m_eyeCenterPreciseT[1])
				+ "," + std::to_string(m_eyeCenterPreciseT[2]) + "\n";

			std::this_thread::sleep_for(std::chrono::milliseconds(30));
		}
		endPos[0] = endPos[0] / CNT;
		endPos[1] = endPos[1] / CNT;
		endPos[2] = endPos[2] / CNT;
		str += std::to_string(index) + "," + "meanValue" + "," + std::to_string(endPos[0]) + "," + std::to_string(endPos[1])
			+ "," + std::to_string(endPos[2]) + "\n";

		m_ctrlFlow->showMsgInfo("记录停止" + index.ToString());
	}

	std::ofstream file("../log/AccuracyTest/AlgorithmAccuracyTest.csv");
	if (file.is_open())
	{
		file << str;
		file.close();
	}
	return 0;
}


unsigned __stdcall ControlFlow::AccuracyTestEvent(void* param)
{
	ControlFlow* m_ctrlFlow = (ControlFlow*)param;

	int cnt = 0;
	int step = 1600; //1mm 1602 1666
	std::vector<double> testStep = { 22, 24, 26, 28, 30, 28, 26,24,22,20,18,16,14,12,10,12,14,16,18,20 };//mm
	//std::vector<double> testStep = { 21, 22, 23, 24, 25, 24, 23,22,21,20,19,18,17,16,15,16,17,18,19,20 };//mm
	const int CNT = 200;
	double targetRel[3];
	double tmpPos[200][6] = {};     // 100是CNT
	double startPos[6] = {};
	double endPos[6] = {};

	double dist;
	//StreamWriter^ wfile = gcnew StreamWriter("../log/PrecisionTest/PrecisionTest.csv", true);

	std::string str;
	m_ctrlFlow->showMsgInfo("电机运动");
	// m_comPort->open("COM5", 115200, 0, 8, 1, 1);
	while (!m_ctrlFlow->m_comPort->GotoAbsPos(step * 20, 1))
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		++cnt;
		if (cnt > 10)
		{
			std::cout << "GotoAbsPos false" << std::endl;
			return 0;
		}
	}

	m_ctrlFlow->showMsgInfo("机器人运动");
	m_ctrlFlow->ChangeRobotState(exactPos, 0);
	while (true)
	{
		targetRel[0] = ControlFlow::m_eyeCenterPreciseT[0];
		targetRel[1] = ControlFlow::m_eyeCenterPreciseT[1];
		targetRel[2] = ControlFlow::m_eyeCenterPreciseT[2] - m_ctrlFlow->m_settingInfo->dZPupil;
		if ((abs(targetRel[0]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[1]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[2]) < m_ctrlFlow->m_settingInfo->MinZ))
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(200));
			if ((abs(targetRel[0]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[1]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[2]) < m_ctrlFlow->m_settingInfo->MinZ))
			{
				break;
			}
			//if (!m_ctrlFlow->m_dynamicTargetAdj->IsMove())
			//{
			//    break;
			//}
		}
		if (ControlFlow::m_robotState != exactPos) { return 0; }
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}

	m_ctrlFlow->showMsgInfo("开始记录");
	for (int i = 0; i < CNT; ++i)
	{
		m_ctrlFlow->m_robotic->ReadActPos(tmpPos[i], false);
		startPos[0] += tmpPos[i][0];
		startPos[1] += tmpPos[i][1];
		startPos[2] += tmpPos[i][2];
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	startPos[0] = startPos[0] / CNT;
	startPos[1] = startPos[1] / CNT;
	startPos[2] = startPos[2] / CNT;

	m_ctrlFlow->ChangeRobotState(prePos, 0);
	m_ctrlFlow->showMsgInfo("机器人停止");
	std::this_thread::sleep_for(std::chrono::milliseconds(200));

	str += std::string("startPos") + "," + ","
		+ std::to_string(startPos[0]) + ","
		+ std::to_string(startPos[1]) + ","
		+ std::to_string(startPos[2]) + "\ntmpPos: \n";

	for (int i = 0; i < CNT; ++i)
	{
		str += std::to_string(tmpPos[i][0]) + ","
			+ std::to_string(tmpPos[i][1]) + ","
			+ std::to_string(tmpPos[i][2]) + "\n";
	}


	for (int index = 0; index < testStep.size(); index++) {
		endPos[0] = 0;
		endPos[1] = 0;
		endPos[2] = 0;

		m_ctrlFlow->showMsgInfo("电机运动" + index.ToString());
		while (!m_ctrlFlow->m_comPort->GotoAbsPos(step * testStep[index], 1))
		{
			++cnt;
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			if (cnt > 10)
			{
				std::cout << "GotoAbsPos false" << std::endl;
				return 0;
			}
		}
		m_ctrlFlow->ChangeRobotState(exactPos, 0);
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
		m_ctrlFlow->showMsgInfo("机器人运动" + index.ToString());
		while (true)
		{
			targetRel[0] = ControlFlow::m_eyeCenterPreciseT[0];
			targetRel[1] = ControlFlow::m_eyeCenterPreciseT[1];
			targetRel[2] = ControlFlow::m_eyeCenterPreciseT[2] - m_ctrlFlow->m_settingInfo->dZPupil;
			if ((abs(targetRel[0]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[1]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[2]) < m_ctrlFlow->m_settingInfo->MinZ))
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(200));
				if ((abs(targetRel[0]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[1]) < m_ctrlFlow->m_settingInfo->MinXY && abs(targetRel[2]) < m_ctrlFlow->m_settingInfo->MinZ))
				{
					break;
				}
				//if (!m_ctrlFlow->m_dynamicTargetAdj->IsMove())
				//{
				//    break;
				//}
			}
			if (ControlFlow::m_robotState != exactPos) { return 0; }
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
		}
		m_ctrlFlow->showMsgInfo("开始记录" + index.ToString());
		for (int i = 0; i < CNT; ++i)
		{
			m_ctrlFlow->m_robotic->ReadActPos(tmpPos[i], false);
			endPos[0] += tmpPos[i][0];
			endPos[1] += tmpPos[i][1];
			endPos[2] += tmpPos[i][2];
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
		endPos[0] = endPos[0] / CNT;
		endPos[1] = endPos[1] / CNT;
		endPos[2] = endPos[2] / CNT;

		m_ctrlFlow->showMsgInfo("机器人停止" + index.ToString());
		m_ctrlFlow->ChangeRobotState(prePos, 0);

		dist = sqrt(pow(endPos[0] - startPos[0], 2) + pow(endPos[1] - startPos[1], 2) + pow(endPos[2] - startPos[2], 2));

		startPos[0] = endPos[0];
		startPos[1] = endPos[1];
		startPos[2] = endPos[2];


		str += "endPos[" + std::to_string(index) + "]" + ","
			+ std::to_string(dist) + ","
			+ std::to_string(endPos[0]) + ","
			+ std::to_string(endPos[1]) + ","
			+ std::to_string(endPos[2]) + "\ntmpPos: \n";

		for (int i = 0; i < CNT; ++i)
		{
			str += std::to_string(tmpPos[i][0]) + ","
				+ std::to_string(tmpPos[i][1]) + ","
				+ std::to_string(tmpPos[i][2]) + "\n";
		}
	}

	std::ofstream file("../log/AccuracyTest/AccuracyTest.csv");
	if (file.is_open())
	{
		file << str;
		file.close();
	}
	return 0;
}



unsigned __stdcall ControlFlow::ResponseTestEvent(void* param)
{
	ControlFlow* m_ctrlFlow = (ControlFlow*)param;

	int cnt = 0;
	int step = 1600; //1mm 1602 1666
	int stepperPos;

	m_ctrlFlow->ChangeRobotState(exactPos, 0);
	m_ctrlFlow->showMsgInfo("精定位");

	g_reading = true;
	_beginthreadex(NULL, 0, &ControlFlow::ReadRobotEvent, m_ctrlFlow, 0, NULL);
	_beginthreadex(NULL, 0, &ControlFlow::ReadArmEvent, m_ctrlFlow->m_comPort, 0, NULL);

	std::this_thread::sleep_for(std::chrono::milliseconds(1000));

	stepperPos = step * 30;
	while (m_ctrlFlow->m_comPort->GetCurPos() != stepperPos)
	{
		m_ctrlFlow->m_comPort->GotoAbsPos(stepperPos, 0);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		++cnt;
		if (cnt > 500)
		{
			std::cout << "GotoAbsPos false" << std::endl;
			return 0;
		}
	}
	m_ctrlFlow->showMsgInfo("电机运动1完成");

	stepperPos = step * 10;
	m_ctrlFlow->m_comPort->GotoAbsPos(stepperPos, 0);
	while (m_ctrlFlow->m_comPort->GetCurPos() != stepperPos)
	{
		m_ctrlFlow->m_comPort->GotoAbsPos(stepperPos, 0);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		++cnt;
		if (cnt > 500)
		{
			std::cout << "GotoAbsPos false" << std::endl;
			return 0;
		}
	}
	m_ctrlFlow->showMsgInfo("电机运动2完成");

	std::this_thread::sleep_for(std::chrono::milliseconds(5000));
	g_reading = false;

	m_ctrlFlow->showMsgInfo("測試結束");

	return 0;
}

//unsigned __stdcall ControlFlow::ReadRobotEvent(void* param)
//{
//    ControlFlow* obj = (ControlFlow*)param;
//    std::string str = "";
//    clock_t clock;
//    double* pos;
//
//    while (g_reading)
//    {
//        clock = obj->m_robotic->m_getPosTime;
//        pos = obj->m_robotic->m_curPosP;
//        str += std::to_string(clock) + "," + std::to_string(pos[0]) + "," + std::to_string(pos[1]) + "," + std::to_string(pos[2])
//            + "," + std::to_string(m_eyeCenterPreciseT[0]) + "," + std::to_string(m_eyeCenterPreciseT[1]) 
//            + "," + std::to_string(m_eyeCenterPreciseT[2] + obj->m_settingInfo->Z_c_o) + "\n";
//
//        std::this_thread::sleep_for(std::chrono::milliseconds(5));
//    }
//
//    std::ofstream file("../log/ResponseTest/RobotPosLog.csv");
//    if (file.is_open())
//    {
//        file << str;
//        file.close();
//    }
//
//    return 0;
//}

unsigned __stdcall ControlFlow::ReadRobotEvent(void* param)
{
	ControlFlow* obj = (ControlFlow*)param;
	std::string str = "";
	clock_t clock;
	static int FuncCallCnt = 0;
	static double refPos[6] = { 0,0,0,0,0,0 };
	const int recordNum = 200;
	double pos[6] = { 0,0,0,0,0,0 };

	//for (int i = 0; i < 200; i++) 
	//{
	//    clock = obj->m_robotic->m_getPosTime;
	//    pos = obj->m_robotic->m_curPosP;
	//    str += std::to_string(clock) + "," + std::to_string(pos[0]) + "," + std::to_string(pos[1]) + "," + std::to_string(pos[2])
	//        + "," + std::to_string(m_eyeCenterPreciseT[0]) + "," + std::to_string(m_eyeCenterPreciseT[1])
	//        + "," + std::to_string(m_eyeCenterPreciseT[2] + obj->m_settingInfo->Z_c_o) + "\n";

	//    std::this_thread::sleep_for(std::chrono::milliseconds(5));
	//}

	//std::ofstream file("../log/ResponseTest/RobotPosLog.csv", std::ios_base::app);

	for (int i = 0; i < recordNum; i++)
	{
		if (m_EulerAngle_pupil[1] != 0) {
			clock = obj->m_robotic->m_getPosTime;
			if (FuncCallCnt == 0)
			{
				for (int j = 0; j < 6; ++j)
				{
					pos[j] = obj->m_robotic->m_curPosP[j];
				}
			}
			else
			{
				obj->m_robotic->PoseSub(obj->m_robotic->m_curPosP, refPos, pos);
			}
			str += std::to_string(clock) + "," + std::to_string(pos[3]) + "," + std::to_string(pos[4]) + "," + std::to_string(pos[5])
				+ "," + std::to_string(m_EulerAngle_pupil[0]) + "," + std::to_string(m_EulerAngle_pupil[1])
				+ "\n";
			if (FuncCallCnt == 0)
			{
				for (int j = 3; j < 6; ++j)
				{
					if (pos[j] < -150)
					{
						pos[j] += 360;
					}
				}
				for (int j = 0; j < 6; ++j)
				{
					refPos[j] += pos[j];
				}
			}
		}
		else {
			i--;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(5));

	}
	std::ofstream file("../log/AccuracyTest/AccuracyTest_rotational.csv", std::ios_base::app);

	if (file.is_open())
	{
		file << str;
		file.close();
	}

	if (FuncCallCnt == 0)
	{
		for (int j = 0; j < 6; ++j)
		{
			refPos[j] = refPos[j] / recordNum;
		}
		for (int j = 3; j < 6; ++j)
		{
			refPos[j] = fmod(refPos[j] + 180, 360) - 180;
		}
	}
	++FuncCallCnt;
	obj->showMsgInfo("testDone");
	return 0;
}

unsigned __stdcall ControlFlow::ReadArmEvent(void* param)
{
	MotorCtrl* m_comPort = (MotorCtrl*)param;
	std::string str = "";
	double pos;

	while (g_reading)
	{
		pos = m_comPort->GetCurPos() / double(1600);
		str += std::to_string(clock()) + "," + std::to_string(pos) + "\n";

		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}

	std::ofstream file("../log/ResponseTest/ArmPosLog.csv");
	if (file.is_open())
	{
		file << str;
		file.close();
	}

	return 0;
}

#endif

unsigned __stdcall ControlFlow::ReadPosEvent(void* param)
{
	ControlFlow* obj = (ControlFlow*)param;
	std::string str = "";
	clock_t clock;
	static int FuncCallCnt = 0;
	const int recordNum = 200;
	double pos[6] = { 0,0,0,0,0,0 };

	for (int i = 0; i < recordNum; i++)
	{
		clock = obj->m_robotic->m_getPosTime;
		for (int j = 0; j < 6; ++j)
		{
			pos[j] = obj->m_robotic->m_curPosP[j];
		}
		str += std::to_string(clock) + "," + std::to_string(pos[0]) + "," + std::to_string(pos[1]) + "," + std::to_string(pos[2])
			+ "," + std::to_string(m_eyeCenterPreciseT[0]) + "," + std::to_string(m_eyeCenterPreciseT[1])
			+ "," + std::to_string(m_eyeCenterPreciseT[2]) + "\n";

		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}

	//std::ofstream file("../log/ResponseTest/RobotPosLog.csv", std::ios_base::app);

	//if (file.is_open())
	//{
	//    file << str;
	//    file.close();
	//}

	//
	//obj->showMsgInfo("testDone");
	return 0;
}

std::vector <PupilInfoPara> ControlFlow::getPupilInfo() 
{
	std::lock_guard<std::mutex> lock(m_mtxPupilInfo);
	std::vector <PupilInfoPara>   res(ControlFlow::m_aPupilInfo);
	return res;
};