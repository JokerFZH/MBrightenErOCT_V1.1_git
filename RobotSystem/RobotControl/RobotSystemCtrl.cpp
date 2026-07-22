#include "RobotSystemCtrl.h"


#include <iostream>
#include <fstream>
#include <numeric>
#include <cmath>

#include "SettingInfo.h"
#include "CfgPara.h"

#include "FixationTrackCtrl.h"
#include "vector"
#include "WzSerialPort.h"

#include "../CppControl/IAlgEyeDetect.h"
#include "../CppControl/externObj.h"
#include "../CppControl/robotic.h"
#include "../CppControl/stereoMatch.h"
#include "../CppControl/PupilGazeProcess.h"
//#include "../CppControl/HopeNetPose.h"
#include "../CppControl/MessageProcess.h"
#include "../CppControl/DynamicTargetAdjust.h"
#include "DahengCamera.h"
#include "ControlFlow.h"
#include "QtCore/qfile.h"
#include "QtCore/qtextstream.h"
#include <QDir>
#include <QString>
#include "../QtCommon/XmlCfgRecord.h"
#include <QtXml\QDomDocument> 
#include "UtilTool.h"
#include <filesystem>

#include "YOLOv8PupilGaze.h"
#include "HopeNetPose.h"
#include <SemMgr.h>
#include "../../libs/HansRobot/HR_Pro.h"
//#include "robotic.h"

#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>


//std::mutex g_cameraStateMtx; // 互斥锁
cv::Mat g_cameraPic[CAMERA_NUM];

//cv::Mat m_matShowFacePic[2];
//cv::Mat m_matShowPupilPic;
cv::Mat m_matShowPic[3];

 
cv::Rect m_faceRect[3];
std::vector<cv::Rect> m_faceDetections[3];
cv::Rect m_faceRectShow[3];
cv::Vec3f m_eyeCenterPrecise;//逻辑流程处理使用，瞳孔中心
cv::Vec3f m_eyeCenterPreciseCalc;//识别的，瞳孔中心，多线程访问
cv::Vec3d m_facePose[2];
//std::vector<float> m_headYaw[2];
//std::vector<float> m_headPitch[2];
//std::vector<float> m_headRoll[2];

std::vector<cv::Rect> m_eyesRect[3];
std::vector<cv::Rect> m_eyesRectShow[3];
cv::RotatedRect m_pupilRect;
cv::RotatedRect m_glintRect;
cv::RotatedRect m_pupilRectShow;
cv::RotatedRect m_glintRectShow;
std::vector<cv::Point> m_golabEyesCenter[3];
std::vector<cv::Point> m_golabEyesCenterCache[3];

std::vector<cv::Point> m_golabEyesCenterShow[3];

unsigned long long m_facePicShowNum;
unsigned long long m_facePicSaveNum;
//std::string stateString[systemState::StateNum] = { "初始状态", "预定位状态", "初定位状态", "精定位状态", "拍图状态","复位状态"};
std::string stateString[11] = { "初始状态", "预定位状态", "初定位状态", "精定位状态", "精定位调整","enface采集","enface预览","扫描区域选中", "拍图状态","复位状态I","复位状态II"};

static log4cplus::Logger _logger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("log"));
using namespace cv;
using namespace std;
namespace fs = std::filesystem;

unsigned int RobotSystemCtrl::s_eyes_pic_saved_index = 0;
unsigned int RobotSystemCtrl::s_pupil_pic_saved_index = 0;
RobotSystemCtrl::RobotSystemCtrl (QObject* parent)
	: QObject(parent)
	, m_singularityMonitor(nullptr)
	, m_hasLastJointData(false)
{
    // 初始化关节角度数组
    for (int i = 0; i < 6; ++i) {
        m_lastJointAngles[i] = 0.0;
    }
    SelfInit();
}
RobotSystemCtrl::~RobotSystemCtrl()
{
    DeleteObj();
}

void RobotSystemCtrl::SelfInit()
{
   // SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);


    ControlFlow::m_tracked_id[0] = 1000;
    ControlFlow::m_tracked_id[1] = 1000;
    ControlFlow::m_resGetEye[0] = false;
    ControlFlow::m_resGetEye[1] = false;
    ControlFlow::m_pupilRes = false;
    m_facePoseTracking = false;

    m_settingInfo = SettingInfo::GetInstance();
    m_octSettinfo = CfgPara::GetInstance();

    QDomDocument docSys;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
    std::string ipL = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys,"CamreaLIP");
    std::string ipR = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "CamreaRIP");
    std::string ipM = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "CamreaMIP");
    m_camera = new DahengCamera(ipL.c_str(), ipR.c_str(), ipM.c_str());
    std::string errInfo = "";

    QDomDocument docRobot;
    XmlCfgRecord::GetDomDoc("../conf/Robot_params_default.xml", docRobot);
    QDomElement detail = docRobot.documentElement().firstChildElement("DetailCfg");
    int exposuretime[3] = {
        detail.firstChildElement("CamreaLExposureTime").isNull() ? 15000 : detail.firstChildElement("CamreaLExposureTime").text().toInt(),
        detail.firstChildElement("CamreaRExposureTime").isNull() ? 15000 : detail.firstChildElement("CamreaRExposureTime").text().toInt(),
        detail.firstChildElement("CamreaMExposureTime").isNull() ? 5000 : detail.firstChildElement("CamreaMExposureTime").text().toInt()
    };
    m_camera->SetExposureTime(exposuretime);

    m_algEyeDetect[0] = NewAlgEyeDetectObj(0);
    m_algEyeDetect[1] = NewAlgEyeDetectObj(0);

    //m_HopeNetPose = new HopeNetPose();

    QString qstr = XmlCfgRecord::GetCfgParaFromNode(docSys, "CamreaMSize", "1920,1200");
    QStringList sizeInfo = qstr.split(',');
    int width = 1920;
    int height = 1200;
    if (sizeInfo.size() == 2)
    {
        width = sizeInfo[0].toInt();
        height = sizeInfo[1].toInt();
    }

    m_stereoMatch = new stereoMatch(width, height);
   

    //m_algEyeDetect->setLeftOrRightCamera(dd);


    ControlFlow::m_isPreciseScan = false;

    ControlFlow::m_facePicNum = 0;

    //m_pupilProcess = new PupilGazeProcess();


    m_pupilProcess = new YOLOv8PupilGaze(width, height);

    m_headposeProcess[0] = new HopeNetPose();
    m_headposeProcess[1] = new HopeNetPose();

    //m_msgProcess = new MessageProcess();
    ////m_msgProcess->InitReq("192.168.1.51:7776");

    //std::string cotAddr=  UtilClr::comm::GetSysCfgXmlNodeDataChar("Robot_MQ_REQ");

    //m_msgProcess->InitReq(cotAddr);

    //static MqProcess *mq = new MqProcess();
    //m_msgProcess->RegisterResponse(mq);

    //const char *ip=UtilClr::comm::GetSysCfgXmlNodeDataChar("RobotIP");
    std::string robotIP = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "RobotIP");
    m_octSettinfo->m_RobotIP= robotIP;
    m_robotic = new Robotic(robotIP.c_str());
    m_threadProcessFacePicLeft = new std::thread(&RobotSystemCtrl::ProcessFacePic, this, 0);
    m_threadProcessFacePicRight = new std::thread(&RobotSystemCtrl::ProcessFacePic, this, 1);
    m_threadProcessPupilPic = new std::thread(&RobotSystemCtrl::ProcessPupilPic, this, nullptr);

    m_threadProcessPic = new std::thread(&RobotSystemCtrl::ProcessPic, this, nullptr);
    m_threadProcessRobotTrack = new std::thread(&RobotSystemCtrl::RobotTrackTask, this);
    //double TcpX = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "robotTcpX");
    //double TcpY = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "robotTcpY");
    //double TcpZ = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "robotTcpZ");
    //m_robotic->Enable();
    //QThread::msleep(200);
    //m_robotic->SetFreeDriver();
    //m_robotic->ResetTCP(TcpX, TcpY, TcpZ);
    //double* dataAddr = m_settingInfo->InitPosJData;
    //m_robotic->InitPosJData(dataAddr);
    //std::vector<double> dj(&m_settingInfo->InitPosJData[0], &m_settingInfo->InitPosJData[0]+6);
    //std::vector<double> posData(6);
    //std::vector<double> PosData_Tcp(6);
    //m_robotic->Enable();
    //m_robotic->GetForwardKin(m_settingInfo->InitPosJData,
    //    m_settingInfo->InitPosData_Tcp);


    //this->timerUI->Start();
    //this->timerRobot->Start();

    m_dynamicTargetAdj = new DynamicTargetAdjust();
    m_dynamicTargetAdj->SetRobotic(m_robotic);
    m_dynamicTargetAdj->SetCamera(m_camera);
    m_dynamicTargetAdj->SetSettingInfo(m_settingInfo);
    m_robotic->SetDynamicTarget(m_dynamicTargetAdj);

    m_strMsgInfo = "";

    ControlFlow::m_resCalcEyeDis = false;


   

   //m_threadProcessFacePicLeft = new std::thread(&RobotSystemCtrl::ProcessFacePic,this,0);
   //m_threadProcessFacePicRight = new std::thread(&RobotSystemCtrl::ProcessFacePic,this, 1);
   //m_threadProcessPupilPic = new std::thread(&RobotSystemCtrl::ProcessPupilPic,this, nullptr);

   // m_threadProcessPic = new std::thread(&RobotSystemCtrl::ProcessPic, this, nullptr);
   //m_threadProcessPic->Suspend();

   //m_paraInfo = new ParaInfo();

   /*m_serialLight = new WzSerialPort();
   m_serialLight->m_LightX = 240;
   m_serialLight->m_LightY = 240;
   m_serialLight->open("COM7", 19200, 0, 8, 1, 1);
   m_serialLight->lightCtrl();*/

   m_serialLight = FixationTrackCtrl::GetInstance();
  
   int comPort = XmlCfgRecord::GetCfgParaFromNodeInt(docSys, "FixationTrackCOM");
   bool lightOpened = m_serialLight->open(comPort, 9600, 0, 8, 1, 1);
   if (lightOpened)
   {
       LOG4CPLUS_INFO(_logger, "Fixation light serial opened on COM" << comPort);
   }
   else
   {
       LOG4CPLUS_ERROR(_logger, "Failed to open fixation light serial on COM" << comPort);
   }


   m_ctrlFlow = new ControlFlow();
   m_ctrlFlow->SetDynamicTargetAdjust(m_dynamicTargetAdj);
   m_ctrlFlow->SetRobotic(m_robotic);
   m_ctrlFlow->SetWzSerialPort(m_serialLight);
   m_ctrlFlow->SetMessageProcess(m_msgProcess);
   
   // 初始化奇异点监控器
   m_singularityMonitor = new RobotSingularityMonitor(this);
   
   // 从配置文件读取奇异点检测阈值（从Robot_params_default.xml读取）
   RobotSingularityDetector::DetectionThresholds thresholds;
   thresholds.wrist_j5_threshold = m_settingInfo->WristJ5Threshold;
   thresholds.shoulder_sin_threshold = m_settingInfo->ShoulderSinThreshold;
   thresholds.shoulder_velocity_threshold = m_settingInfo->ShoulderVelocityThreshold;
   thresholds.elbow_j3_threshold = m_settingInfo->ElbowJ3Threshold;
   thresholds.velocity_history_size = m_settingInfo->VelocityHistorySize;
   thresholds.collision_j5_min = m_settingInfo->CollisionJ5Min;
   thresholds.collision_j5_max = m_settingInfo->CollisionJ5Max;
   m_singularityMonitor->setThresholds(thresholds);
   
   // 连接信号
   connect(m_singularityMonitor, &RobotSingularityMonitor::singularityDetected,
           this, &RobotSystemCtrl::singularityDetected);
   connect(m_singularityMonitor, &RobotSingularityMonitor::emergencyStopTriggered,
           this, &RobotSystemCtrl::handleEmergencyStop);

   //static IntPtr showMsgInfoDelegatePointer = Marshal::GetFunctionPointerForDelegate(m_showMsgInfo);
   //GC::KeepAlive(showMsgInfoDelegatePointer);
   //m_ctrlFlow->SetFPshowMsgInfo((void(__stdcall *)(System::String^ str))showMsgInfoDelegatePointer.ToPointer());




  // numUDCurZ->Minimum = Decimal(m_settingInfo->Z_c_o_min);// .ToDecimal();
   //numUDCurZ->Maximum = Decimal(m_settingInfo->Z_c_o_max);// .ToDecimal();
   //numUDCurZ->Value = Decimal(m_settingInfo->Z_c_o);

   //ckNextOCTAcq->Checked = ((m_settingInfo->FlowCtrlFlag & BIT2) != 0) ? TRUE : FALSE;

   m_semShowUI = CreateSemaphore(NULL, 1, 1, NULL);
   
   // 自动启动奇异点监控
   startSingularityMonitoring();
}
void RobotSystemCtrl::RegOCTFunc(std::function<int(int, void*)> func)
{
    m_ctrlFlow->RegOCTFunc(func);
}

void RobotSystemCtrl::DeleteObj()
{
    Stop();
    
    //// 停止奇异点监控
    //stopSingularityMonitoring();
    //
    //// 释放奇异点监控器
    //if (m_singularityMonitor != nullptr) {
    //    delete m_singularityMonitor;
    //    m_singularityMonitor = nullptr;
    //}
    
    delete m_ctrlFlow;

    if (m_camera != NULL)
    {
        delete m_camera;
        m_camera = NULL;
    }

    m_semaPicProcess[0].release();
    m_semaPicProcess[1].release();
    m_semaPicProcess[2].release();

    

    if (m_algEyeDetect[0] != NULL)
    {
        if (m_threadProcessFacePicLeft != nullptr)
        {
            m_threadProcessFacePicLeft->join();
            m_threadProcessFacePicRight->join();
        }
        delete m_algEyeDetect[0];
        delete m_algEyeDetect[1];
    }

    if (m_headposeProcess[0] != NULL)
    {
        delete m_headposeProcess[0];
        delete m_headposeProcess[1];
    }

    if (m_msgProcess != NULL)
    {
        delete m_msgProcess;
    }

    if (m_robotic != NULL)
    {
        delete m_robotic;
    }


    if (m_pupilProcess != NULL)
    {
        delete m_pupilProcess;
    }

    /*if (m_serialLight->isOpened()) {
        unsigned char endChar[] = { 0xff, 0xff, 0xff };
        std::string sent_string = "cls BLACK";
        m_serialLight->send((char*)sent_string.c_str(), sent_string.size());
        m_serialLight->send(endChar, sizeof(endChar));

        
    }*/
    if (!m_serialLight == NULL)
    {
        m_serialLight->close();
    }


}


//等待图像采集处理并完成定位、判断和状态响应，循环调用
int RobotSystemCtrl::ProcPicTask()
{
    int synProcessCameraNum = 2;
    //for (int i = 0; i < 3; ++i)
    //双目相机同步
    for (int i = 0; i < synProcessCameraNum; ++i)
    { 
        if (!m_camera->isHaveNewImageBuff(i))
        {
            return 1;
        }
    }
    ControlFlow::m_cameraErrorCnt = 0;
    //m_robotic->ReadActPos(tcpPos[0], tcpPos[1], tcpPos[2], tcpPos[3], tcpPos[4], tcpPos[5]);

    if ((m_settingInfo->debugFlag & BIT2) != 0)
    {
        long beg = clock();
        printf("Frame time consume: %ld\n", beg - ControlFlow::m_frameStartTime);
        ControlFlow::m_frameStartTime = beg;
    }

    //图像处理开始
    for (int i = 0; i < synProcessCameraNum; ++i) m_semaPicProcess[i].release();
    ////记录图像采集参考点
    m_dynamicTargetAdj->RecordPoint();
    //图像处理结束，等待相机图片都处理完成才进行计算
    for (int i = 0; i < synProcessCameraNum; ++i)  m_semaPicProcessEnd[i].acquire();

    {
        //2 左右 相机
        std::lock_guard<std::mutex> lock(m_eyeCenterFaceMutex);
        for (int i = 0; i < 2; ++i)
        {
            m_resGetEyeCache[i] = m_resGetEyeGet[i];
            m_golabEyesCenterCache[i] = m_golabEyesCenter[i];
            m_PicGetEyeClkCache[i] = m_PicGetEyeClk[i];
        }

    }

    ControlFlow::m_aiFlag = "false";
    ++ControlFlow::m_facePicNum;

    {
        //瞳孔相机有更新启动跟踪
        if (m_PupilIsUpData == false)
        {
            return 0;
        }
        m_PupilIsUpData = false;
        //精定位、初定位同时只能一个调用
        std::lock_guard<std::mutex> lock(m_trackFalgMutex);
        if (m_trackFalg == 0) {//没有调用
            m_trackFalg = 1;
            m_semDoRobotTrack.release();//启动跟踪
        }
    }
    return 0;
}

std::vector<PupilInfoPara> RobotSystemCtrl::getPupilInfo()
{

    return m_ctrlFlow->getPupilInfo();
}

double RobotSystemCtrl::getPupilAngleX()
{
    if (m_ctrlFlow->m_EulerAngle_pupil.size() > 0) {
        return m_ctrlFlow->m_EulerAngle_pupil[0];
    }
    return 0.0;  // 默认值
}

double RobotSystemCtrl::getPupilAngleY()
{
    if (m_ctrlFlow->m_EulerAngle_pupil.size() > 1) {
        return m_ctrlFlow->m_EulerAngle_pupil[1];
    }
    return 0.0;  // 默认值
}

void  RobotSystemCtrl::StartMoveRx(int dir, bool state)
{
    m_ctrlFlow->StartMoveRx(dir, state);
}
void  RobotSystemCtrl::StartMoveYx(int dir, bool state)
{
    m_ctrlFlow->StartMoveYx(dir, state);
}

//识别定位主线程
void RobotSystemCtrl::ProcessPic(void* param)
{
    try
    {
        QDomDocument docSys;
        XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
        std::string EyeDetectModel = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "EyeDetectModel");
        Sleep(4000);//！！！！增加延时，避免YOLOv8PupilGaze模型加载失败异常，由于不清楚
        //showMsgInfo("begin load mode 0:AlgEyeDetect");
        {
            std::lock_guard<std::mutex> lock(modeLoad);
            m_algEyeDetect[0]->LoadModel(EyeDetectModel);
            //showMsgInfo("begin load mode 1:AlgEyeDetect");
            m_algEyeDetect[1]->LoadModel(EyeDetectModel);
        }
        //showMsgInfo("begin load mode 2:YOLOv8PupilGaze");
        //showMsgInfo("end load mode");
       // showMsgInfo("begin  enable robotic");
        ControlFlow::m_Tcp_xyz[0] = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "robotTcpX");
        ControlFlow::m_Tcp_xyz[1] = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "robotTcpY");
        ControlFlow::m_Tcp_xyz[2] = XmlCfgRecord::GetCfgParaFromNodeDouble(docSys, "robotTcpZ");
        m_robotic->Enable();
        QThread::msleep(1000);
        m_robotic->SetFreeDriver();
        m_robotic->ResetTCP(ControlFlow::m_Tcp_xyz[0], ControlFlow::m_Tcp_xyz[1], ControlFlow::m_Tcp_xyz[2]);
        double* dataAddr = m_settingInfo->InitPosJData;
        m_robotic->InitPosJData(dataAddr);
        m_robotic->GetForwardKin(m_settingInfo->InitPosJData,
            m_settingInfo->InitPosData_Tcp);
        showMsgInfo("end enable robotic");

        // 设置默认速度比为100% (1.0)
        m_robotic->SetOverride(1.0);
        std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;
        long pre = clock();
        long cur;
        long proPicEnd;
        do
        {
            if (*app_exit == true) {
                return;
            }
            m_semCameraPreview.acquire();
            if (m_camera == NULL)
            {
                return;
            }
            cur = clock();
            m_GetFacePicRes = ProcPicTask();
            proPicEnd = clock();
            if (m_GetFacePicRes != 1)   //
            {
                if ((m_settingInfo->debugFlag & BIT2) != 0)
                {
                    printf("Process&Control End: %ld\n", clock() - ControlFlow::m_frameStartTime);
                }
                pre = cur;
                m_iFrameNum++;

                if (m_showUI == false)//没有显示，不更新显示界面
                {
                    SemMgr sem(m_semShowUI);
                    g_cameraPicShow[0] = g_cameraPic[0].clone();
                    g_cameraPicShow[1] = g_cameraPic[1].clone();
                    m_facePicShowNum = ControlFlow::m_facePicNum;
                    m_faceRectShow[0] = m_faceRect[0];
                    m_faceRectShow[1] = m_faceRect[1];
                    m_eyesRectShow[0] = m_eyesRect[0];
                    m_eyesRectShow[1] = m_eyesRect[1];
                    m_golabEyesCenterShow[0] = m_golabEyesCenter[0];
                    m_golabEyesCenterShow[1] = m_golabEyesCenter[1];
                    m_showUI = true;
                }

                ControlFlow::m_cameraErrorCnt = 0;
                if ((m_settingInfo->debugFlag & BIT2) != 0)
                {
                    printf("UIShowPic End: %ld\n", clock() - ControlFlow::m_frameStartTime);
                }
            }
            else
            {
                //Thread::Sleep(1);
            }
            m_semCameraPreview.release(1);
            if (m_CameraPreview == false)//停止浏览主动acquire，让此线程挂起
            {
                m_semCameraPreview.acquire();
            }
            static double usage = UtilTool::GetCpuUsage();
            usage = UtilTool::GetCpuUsage();
           // m_iFrameNum
            if (usage > 95.0)
            {
               // std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        } while (true);
    }
    catch (std::exception ex)
    {
       // Monitor::Exit(this);
    }
    std::cout << "ProcessPic Error!" << std::endl;
}

//双目子线程
void RobotSystemCtrl::ProcessFacePic(int index)
{
    std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;
    do {
        if (*app_exit == true) {
            return;
        }
        m_semaPicProcess[index].acquire();
        clock_t clk =0;
        try
        {

            if (m_camera == NULL)
            {
                //m_semaPicProcessEnd[index]->Release();
                return;
            }

            if ((m_settingInfo->debugFlag & BIT2) != 0)
            {
                printf("ProcessFacePic[%d] Begin: %ld\n", index, clock() - ControlFlow::m_frameStartTime);
                //std::cout << "ProcessFacePic[" << index << "] Begin :  " << clock() << std::endl;
                //System::String^ str = "ProcessFacePic[" + index.ToString() + "] Begin :  " + clock().ToString();
                //TimeLogWfile->WriteLineAsync(str);
                //TimeLogWfile->Close();
            }
            setCameraStart(index, 0);
            if (1 == m_camera->GetImageBuff(index, g_cameraPic[index], clk,false))
            {
                int dd = 90;
            }
            m_PicGetEyeClk[index] = clk;
            m_camera->TriggerSoftware(index);
            setCameraStart(index, 1);

            CaptureConsRaw(index);

            m_faceRect[index].x = 0;
            m_faceRect[index].y = 0;
            m_faceRect[index].width = 0;
            m_faceRect[index].height = 0;
            m_eyesRect[index].clear();
            m_golabEyesCenter[index].clear();
            m_facePose[index][0] = 0.0;
            m_facePose[index][1] = 0.0;
            m_facePose[index][2] = 0.0;

            //if (index == 0)
            //{
            //    m_algEyeDetect[index]->GetFaceDirection(g_cameraPic[index].clone(), angle);
            //}

            if (m_settingInfo->IsFaceRemap)
            {
                g_cameraPic[index] = m_stereoMatch->match_remap(g_cameraPic[index], index);
            }

            //连续保存原始图
            CaptureConsRemap(index);

            if ((m_settingInfo->debugFlag & BIT2) != 0)
            {
                printf("match_remap[%d] End: %ld\n", index, clock() - ControlFlow::m_frameStartTime);
                //std::cout << "match_remap[" << index << "] End :  " << clock() << std::endl;
                //System::String^ str = "match_remap[" + index.ToString() + "] End :  " + clock().ToString();
                //TimeLogWfile->WriteLineAsync(str);
                //TimeLogWfile->Close();
            }

            int eyeIndex = 0;
            //指定左右眼
            if (m_settingInfo->IsLefeEyeCheck) {
                eyeIndex = 0;
            }
            else {
                eyeIndex = 1;
            }
            int manuMode = m_settingInfo->IsHandTrackMode ? 1 : 0;   // 0是自动模式， 1是手动模式
            if (m_settingInfo->IsEyeMatch)
            {
                long b = clock();
                m_resGetEyeGet[index] = m_algEyeDetect[index]->GetEye(g_cameraPic[index], m_faceRect[index], m_eyesRect[index], m_golabEyesCenter[index], ControlFlow::m_tracked_id[index], eyeIndex, ControlFlow::m_robotState, index, manuMode);
                m_resGetHeadPose[index] = m_headposeProcess[index]->GetHeadPose(g_cameraPic[index], m_faceRect[index], m_facePose[index]);
                //if (index == 0)
                //{
                //    std::vector<PoseOutput> headPose;
                //    std::vector<cv::Rect> detectedFaces = { m_faceRect[index] };
                //    m_HopeNetPose->RunSession(g_cameraPic[index], detectedFaces, headPose);
                //    if (headPose.size() != 0)
                //    {
                //        std::cout << headPose[0].yaw << " " << headPose[0].pitch << " " << headPose[0].roll << std::endl;
                //    }
                //        
                //}
                


                if ((m_settingInfo->debugFlag & BIT2) != 0)
                {
                    printf("m_algEyeDetect[%d]->GetEye End: %ld\n", index, clock() - ControlFlow::m_frameStartTime);
                    //std::cout << "m_algEyeDetect[" << index << "]->GetEye End :   " << clock() << "\nGetEye time consume:   " << clock() - b << std::endl;
                    //System::String^ str = "m_algEyeDetect[" + index.ToString() + "]->GetEye End :   " + clock().ToString() + "\nGetEye time consume:   " + (clock() - b).ToString();
                    //TimeLogWfile->WriteLineAsync(str);
                    //TimeLogWfile->Close();
                }
            }
            else
            {
                m_resGetEyeGet[index] = true;
                m_resGetHeadPose[index] = false;
            }

        }
        catch(exception  ex)
        {
            LOG4CPLUS_WARN(_logger, ex.what());
        }
        m_semaPicProcessEnd[index].release();
    } while (true);
 }
//瞳孔子线程
void RobotSystemCtrl::ProcessPupilPic(void * param)
{
    int index = 2;
    bool pupilRes = false;
    cv::Vec3f eyeCenterPrecise;//逻辑流程处理使用，瞳孔中心
    bool angleRes = false;
    QDomDocument docSys;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
    std::string PupilGazeModel = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "PupilGazeModel");
    {
        LOG4CPLUS_INFO(_logger, L"Pupil mode load:" << PupilGazeModel.c_str());
        std::lock_guard<std::mutex> lock(modeLoad);
        m_pupilProcess->LoadModel(PupilGazeModel);
    }
    std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;
    do
    {      
        if (*app_exit == true) {
            //if (m_pupilProcess != NULL)
            //{
            //    delete m_pupilProcess;
            //}
            return;
        }
        clock_t clk=0;
        try
        {
            if (m_camera == NULL)
            {
                return;
            }
            m_semCameraPreviewPupil.acquire();

            if ((m_settingInfo->debugFlag & BIT2) != 0)
            {
                printf("ProcessPupilPic Begin :  %ld\n", clock() - ControlFlow::m_frameStartTime);
                //std::cout << "ProcessPupilPic Begin :  " << clock() << std::endl;
                //System::String^ str = "ProcessPupilPic Begin :  " + clock().ToString();
                //TimeLogWfile->WriteLineAsync(str);
                //TimeLogWfile->Close();
            }
            setCameraStart(index, 0);
            if (m_camera->GetImageBuff(index, g_cameraPic[index], clk,false) != 0)
            {
                m_semCameraPreviewPupil.release();
                //停止浏览主动acquire，让此线程挂起
                if (m_CameraPreview == false)
                {
                    m_semCameraPreviewPupil.acquire();
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                continue;
            }

            //m_semaPicProcess[index].acquire();
            //if (m_camera == NULL)
            //{

            //    m_semaPicProcessEnd[index].release();
            //    return;
            //}

            //if ((m_settingInfo->debugFlag & BIT2) != 0)
            //{
            //    printf("ProcessPupilPic Begin :  %ld\n", clock() - ControlFlow::m_frameStartTime);
            //}
            //setCameraStart(index, 0);
            //if (1 == m_camera->GetImageBuff(index, g_cameraPic[index]))
            //{
            //    int dd = 90;
            //}
            setCameraStart(index, 1);
            //m_camera->TriggerSoftware(index);
            CaptureConsRaw(index);

            if (m_settingInfo->IsPupilRemap)
            {
                g_cameraPic[index] = m_stereoMatch->match_remap(g_cameraPic[index], index);
            }

            // 连续保存原图
            CaptureConsRemap(index);

            if (m_settingInfo->IsPupilMatch)
            {
                long b = clock(); 
                std::vector<double> EulerAngle_pupil(3, 0); //匹配瞳孔的姿态的相机欧拉角
                pupilRes = m_pupilProcess->getpupil(g_cameraPic[index], eyeCenterPrecise, m_pupilRect, m_glintRect,
                    ControlFlow::m_eyePos[2] + m_settingInfo->Z_c_o, EulerAngle_pupil, angleRes);
                // 像素转换为实际距离
                pixelPupilTransfer();

                //cslong 20250703 根据实际测试调整
                //ControlFlow::m_EulerAngle_pupil[0] = EulerAngle_pupil[0];
                //ControlFlow::m_EulerAngle_pupil[1] = EulerAngle_pupil[1];
                //ControlFlow::m_EulerAngle_pupil[2] = EulerAngle_pupil[2];
                ControlFlow::m_EulerAngle_pupil[0] = EulerAngle_pupil[0];
                ControlFlow::m_EulerAngle_pupil[1] = EulerAngle_pupil[1];
                ControlFlow::m_EulerAngle_pupil[2] = EulerAngle_pupil[2];

                if ((m_settingInfo->debugFlag & BIT2) != 0)
                {
                    printf("GetPupil End: %ld\n", clock() - ControlFlow::m_frameStartTime);
                    //std::cout << "Getpupil:   " << e << "\nGetpupil time consume:   " << e - b << std::endl;
                    //System::String^ str = "Getpupil:   " + e.ToString() + "\nGetpupil time consume:   " + (e - b).ToString();
                    //TimeLogWfile->WriteLineAsync(str);
                    //TimeLogWfile->Close();
                }
            }
            

            if ((m_settingInfo->debugFlag & BIT7) != 0 && false)
            {
                //System::String^ str = clock().ToString() + "," + m_eyeCenterPrecise[0].ToString() + "," + m_eyeCenterPrecise[1].ToString();
                //StreamWriter^ wfile = gcnew StreamWriter("../log/PosInfo/PupilPic.csv", true);
                //wfile->WriteLineAsync(str);
                //wfile->Close();
            }
        }
        catch (std::exception ex)
        {
            std::cout << "MainForm::ProcessPupilPic " << ex.what() << std::endl;
        }
        m_semCameraPreviewPupil.release();
        //停止浏览主动acquire，让此线程挂起
        if (m_CameraPreview == false)
        {
            m_semCameraPreviewPupil.acquire();
        }
        {
            std::lock_guard<std::mutex> lock(m_eyeCenterPreciseMutex);
            m_eyeCenterPreciseCalc = eyeCenterPrecise;//逻辑流程处理使用，瞳孔中心
            m_pupilResCalc = pupilRes;
            m_angleRes = angleRes;
            m_anglePicClkRes = clk;
        }
        ControlFlow::m_pupilPicNum++;
        //修改为：双目触发  
        //{
        //    std::lock_guard<std::mutex> lock(m_trackFalgMutex);
        //    if (m_trackFalg == 0) {//没有调用
        //        m_trackFalg = 2;
        //        m_semDoRobotTrack.release();//启动跟踪
        //    }
        //}
        //未显示不进行更新，效率提升
        if (m_showUIPupil == false)//没有显示，不更新显示界面
        {
            SemMgr sem(m_semShowUI);
            g_cameraPicShow[2] = g_cameraPic[2].clone();
            m_pupilRectShow = m_pupilRect;
            m_glintRectShow = m_glintRect;
            m_showUIPupil = true;
        }
        m_PupilIsUpData = true;

        //3个相机同步处理
        //m_semaPicProcessEnd[2].release();
    } while (true);
}

//完成具体的跟踪控制
void  RobotSystemCtrl::RobotTrackTask()
{
    std::atomic<bool>* app_exit = &CfgPara::GetInstance()->m_app_exit;
    for (;;)
    {
        if (*app_exit == true) {
            return;
        }
        m_semDoRobotTrack.acquire();
        doRobotPreTrack();
        doRobotTrack();
        m_trackFalg = 0;
    }
}

//根据头部姿态提取结果进行跟踪；
int RobotSystemCtrl::doStopRobotPreTrack(){
    if (m_facePoseTracking) {
        m_robotic->StopTracking();
        m_robotic->Stop();
        m_robotic->ResetTCP(ControlFlow::m_Tcp_xyz[0], ControlFlow::m_Tcp_xyz[1], ControlFlow::m_Tcp_xyz[2]);
        m_facePoseTracking = false;
    }
    return 0;
}

bool  RobotSystemCtrl::getFacePoseTrackingStatus() {
    return m_facePoseTracking;
}
int RobotSystemCtrl::doRobotPreTrack() {
    ControlFlow::m_headposeRes = false;
    clock_t now = clock();
    clock_t max_duration = 2000;
    if (m_facePoseTracking) {
        if (!(m_resGetHeadPose[0] && m_resGetHeadPose[1]))
        {
            clock_t duration = now - ControlFlow::m_start_tracking_time.load();
            if (duration >= max_duration) {
                doStopRobotPreTrack();
                LOG4CPLUS_WARN(_logger, "tracking face time out.." << max_duration);
                return 0;
            }
            else {
                //do nothing
            }
        }
        else {
            //do nothing
        }
    }
    else {
        return 0;
    }
    //双目相机定位及判断
    do
    {
        //初定位计数瞳孔中心
        if (m_settingInfo->IsEyeMatch)
        {
            if (!m_resGetHeadPose[0] || !m_resGetHeadPose[1])
            {
                break;
            }
        }
        else
        {
            break;
        }

        int index;
        for (index = 0; index < 2; ++index)
        {
            if (m_resGetHeadPose[index]) {
                ControlFlow::m_FaceCenterLaR[index].x = m_faceRect[index].x + m_faceRect[index].width / 2;
                ControlFlow::m_FaceCenterLaR[index].y = m_faceRect[index].y + m_faceRect[index].height / 2;
            }
        }
        if (m_resGetHeadPose[0] && m_resGetHeadPose[1])
        {
            ControlFlow::m_facePos = m_stereoMatch->calXYZ(ControlFlow::m_FaceCenterLaR[0], ControlFlow::m_FaceCenterLaR[1], m_settingInfo->IsFaceRemap);
            ControlFlow::m_facePos[0] = cos(19) * ControlFlow::m_facePos[0];
            ControlFlow::m_facePos[2] = cos(19) * ControlFlow::m_facePos[2];
            cv:Vec3d fused = m_stereoMatch->calHeadPose(m_facePose[0], m_facePose[1]);
            ControlFlow::m_EulerAngle_face[0] = fused[0];
            ControlFlow::m_EulerAngle_face[1] = fused[1];
            ControlFlow::m_EulerAngle_face[2] = fused[2];
            ControlFlow::m_headposeRes = true;
        }
        else {
            ControlFlow::m_EulerAngle_face[0] = 0; ControlFlow::m_EulerAngle_face[1] = 0; ControlFlow::m_EulerAngle_face[2] = 0;
            ControlFlow::m_headposeRes = false;
        }
    } while (false);

    if (m_facePoseTracking) {
        m_facePoseTracking = m_ctrlFlow->angleStateActive();
    }

    // 执行奇异点监控检测（在机器人运动过程中检测）   
    checkSingularityStatus();

    return 0;
}

int RobotSystemCtrl::doRobotTrack()
{ 
    {
        std::lock_guard<std::mutex> lock(m_eyeCenterPreciseMutex);
        m_eyeCenterPrecise = m_eyeCenterPreciseCalc;//逻辑流程处理使用，瞳孔中心
        ControlFlow::m_pupilRes = m_pupilResCalc;
        ControlFlow::m_angleRes = m_angleRes;
        ControlFlow::m_anglePicClkRes = m_anglePicClkRes;
        m_anglePicClkResTrack = m_anglePicClkRes;
    }
    {
        std::lock_guard<std::mutex> lock(m_eyeCenterFaceMutex);
        ControlFlow::m_resGetEye[0] = m_resGetEyeCache[0];
        ControlFlow::m_resGetEye[1] = m_resGetEyeCache[1];
        m_PicGetEyeClkTrack[0] = m_PicGetEyeClkCache[0];
        m_PicGetEyeClkTrack[1] = m_PicGetEyeClkCache[1];

    }

    //双目相机定位及判断
    do
    {
        //初定位计数瞳孔中心
        if (m_settingInfo->IsEyeMatch)
        {
            if (!ControlFlow::m_resGetEye[0] || !ControlFlow::m_resGetEye[1])
            {
                ControlFlow::m_resCalcEyeDis = false;
                break;
            }
        }
        else
        {
            break;
        }

        int lastEyeCenterX[2];
        lastEyeCenterX[0] = ControlFlow::m_EyeCenterLaR[0].x;
        lastEyeCenterX[1] = ControlFlow::m_EyeCenterLaR[1].x;
        ControlFlow::m_resCalcEyeDis = false;
        int index;
        for (index = 0; index < 2; ++index)
        {
            if (m_golabEyesCenter[index].size() == 0)
            {
                ControlFlow::m_resGetEye[index] = false;
                ControlFlow::m_TwoEyeCenterLaR[0] = cv::Point(0, 0);    //保证要有两只眼睛才能计算角度，否则就赋值为0
            }
            else if (m_golabEyesCenter[index].size() == 1)
            {
                // 锁定眼后只会返回一只眼中心点
                ControlFlow::m_EyeCenterLaR[index] = m_golabEyesCenter[index][0];
                ControlFlow::m_TwoEyeCenterLaR[0] = cv::Point(0, 0);    //保证要有两只眼睛才能计算角度，否则就赋值为0
            }
            else if (m_golabEyesCenter[index].size() == 2)
            {
                // 这里两个眼睛都要，用于计算角度
                // 前两个点是相机0的，后两个点是相机1的
                if (m_golabEyesCenter[index][0].x > m_golabEyesCenter[index][1].x)
                {
                    ControlFlow::m_TwoEyeCenterLaR[2 * index] = m_golabEyesCenter[index][0];   //左眼
                    ControlFlow::m_TwoEyeCenterLaR[2 * index + 1] = m_golabEyesCenter[index][1];
                }
                else
                {
                    ControlFlow::m_TwoEyeCenterLaR[2 * index] = m_golabEyesCenter[index][1];   //左眼
                    ControlFlow::m_TwoEyeCenterLaR[2 * index + 1] = m_golabEyesCenter[index][0];
                }

            }
        }

        //条件限制左右眼，判断是否识别错误
        if (ControlFlow::m_resGetEye[0] == false || ControlFlow::m_resGetEye[1] == false ||
            abs(ControlFlow::m_EyeCenterLaR[0].y - ControlFlow::m_EyeCenterLaR[1].y) > 250 ||
            abs((ControlFlow::m_EyeCenterLaR[0].x - lastEyeCenterX[0]) - (ControlFlow::m_EyeCenterLaR[1].x - lastEyeCenterX[1])) > 100)
        {
            ControlFlow::m_resCalcEyeDis = false;
            break;
        }
        ControlFlow::m_eyePos = m_stereoMatch->calXYZ(ControlFlow::m_EyeCenterLaR[0], ControlFlow::m_EyeCenterLaR[1], m_settingInfo->IsFaceRemap);
        //DDDD 进一步测试，双目左侧相机坐标系转换为双目垂直中心线
        ControlFlow::m_eyePos[0] = cos(19) * ControlFlow::m_eyePos[0];
        ControlFlow::m_eyePos[2] = cos(19) * ControlFlow::m_eyePos[2];
        ControlFlow::m_resCalcEyeDis = true;

        //double x_o_L = 0; double y_o_L = 0; double z_o_L = 0; //中间相机坐标系中左眼的位置
        //double x_o_R = 0; double y_o_R = 0; double z_o_R = 0; //中间相机坐标系中左眼的位置
        // 判断，只要有一个点为0，就是没有达到两只眼都有三维坐标的条件
        //if (ControlFlow::m_TwoEyeCenterLaR[0].x != 0 && ControlFlow::m_TwoEyeCenterLaR[1].x != 0 && ControlFlow::m_TwoEyeCenterLaR[2].x != 0 && ControlFlow::m_TwoEyeCenterLaR[3].x != 0)
        //{
        //    m_isTwoEye = true;
        //    m_twoEyePos[0] = m_stereoMatch->calXYZ(ControlFlow::m_TwoEyeCenterLaR[0], ControlFlow::m_TwoEyeCenterLaR[2]); //左眼位置
        //    m_twoEyePos[1] = m_stereoMatch->calXYZ(ControlFlow::m_TwoEyeCenterLaR[1], ControlFlow::m_TwoEyeCenterLaR[3]); //右眼位置
        //    // 偏航角：瞳孔连线，XZ平面投影，与X轴的夹角
        //    ControlFlow::m_EulerAngle_face[1] = atan((m_twoEyePos[0][2] - m_twoEyePos[1][2]) / (m_twoEyePos[0][0] - m_twoEyePos[1][0])) * 180 / cos(-1);
        //    // 翻滚角：瞳孔连线，XY平面投影，与X轴的夹角
        //    ControlFlow::m_EulerAngle_face[2] = -atan((m_twoEyePos[0][1] - m_twoEyePos[1][1]) / (m_twoEyePos[0][0] - m_twoEyePos[1][0])) * 180 / cos(-1);
        //    // 俯仰角：需要瞳孔和嘴角的连线
        //    ControlFlow::m_EulerAngle_face[0] = 0;
        //}


        if ((m_settingInfo->debugFlag & BIT7) != 0)
        {
            QFile file("../log/PosInfo/EyeInfo.csv");
            QTextStream out(&file);
            out << ControlFlow::m_facePicNum << ","
                << ControlFlow::m_EyeCenterLaR[0].x << ","
                << ControlFlow::m_EyeCenterLaR[0].y << ","
                << ControlFlow::m_EyeCenterLaR[1].x << ","
                << ControlFlow::m_EyeCenterLaR[1].y << ","
                << ControlFlow::m_eyePos[0] << ","
                << ControlFlow::m_eyePos[1] << ","
                << ControlFlow::m_eyePos[2] << "/n";
            file.close();
        }
    } while (false);


    //瞳孔相机定位及判断
    if (ControlFlow::m_pupilRes)
    {
        // 像素转换为实际距离
        //pixelPupilTransfer();

        if ((m_settingInfo->debugFlag & BIT7) != 0)
        {
            //StreamWriter^ wfile = gcnew StreamWriter("../log/PosInfo/PupilInfo.csv", true);
            //System::String^ str = ControlFlow::m_pupilPicNum.ToString() + ","
            //    + ControlFlow::m_eyeCenterPreciseT[0].ToString() + ","
            //    + ControlFlow::m_eyeCenterPreciseT[1].ToString() + ","
            //    + (ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil + m_settingInfo->Z_c_o).ToString() + ","
            //    + (ControlFlow::m_EulerAngle_pupil[0] - m_settingInfo->requiredAngle_pupil[0]).ToString() + ","
            //    + (ControlFlow::m_EulerAngle_pupil[1] - m_settingInfo->requiredAngle_pupil[1]).ToString();
            //wfile->WriteLineAsync(str);
            //wfile->Close();
        }

        // 眼球诱导角度
        if (false && (m_settingInfo->debugFlag & BIT7) != 0 && ControlFlow::m_pupilPicNum % 8 == 0)
        {
            //StreamWriter^ wfile = gcnew StreamWriter("../log/PosInfo/inducingPupipAngle.csv", true);
            //ControlFlow::m_pupilRes == true ? 0 : 1;
            //System::String^ str = clock().ToString() + ","
            //    + ControlFlow::m_pupilRes.ToString() + ","
            //    + ControlFlow::m_eyeCenterPreciseT[0].ToString() + ","
            //    + ControlFlow::m_eyeCenterPreciseT[1].ToString() + ","
            //    + (ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil + m_settingInfo->Z_c_o).ToString() + ","
            //    + (ControlFlow::m_EulerAngle_pupil[0] - m_settingInfo->requiredAngle_pupil[0]).ToString() + ","
            //    + (ControlFlow::m_EulerAngle_pupil[1] - m_settingInfo->requiredAngle_pupil[1]).ToString();
            //if (ControlFlow::m_pupilRes == true && ControlFlow::m_eyeCenterPreciseT[0] < m_settingInfo->MinXY
            //    && ControlFlow::m_eyeCenterPreciseT[1] < m_settingInfo->MinXY
            //    && ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil + m_settingInfo->Z_c_o < m_settingInfo->MinZ)
            //{
            //    wfile->WriteLineAsync(str);
            //}
            //wfile->Close();
        }

    }
    else
    {
        ControlFlow::m_eyeCenterPreciseT[0] = ControlFlow::m_eyePos[0] + m_settingInfo->X_c_o;
        ControlFlow::m_eyeCenterPreciseT[1] = ControlFlow::m_eyePos[1] + m_settingInfo->Y_c_o;
        ControlFlow::m_eyeCenterPreciseT[2] = ControlFlow::m_eyePos[2] + m_settingInfo->Z_c_o;
    }

    //状态响应动作
    do
    {
        // 传感器触发手动复位
        int data = 0;
        if ((ControlFlow::m_robotState == firstPos || ControlFlow::m_robotState == exactPos || ControlFlow::m_robotState == exactPosOCTAdj)
            && m_robotic->ReadEndDI(0, data) == 0)
        {
            if (data == 1)
            {
                showMsgInfo("触发手动复位！");
                m_ctrlFlow->ChangeRobotState(back, 0);
                return 0;
            }
        }


        //复位
        if (ControlFlow::m_robotState == reset)
        {
            if (!m_dynamicTargetAdj->IsMove())
            {
                m_ctrlFlow->ChangeRobotState(prePos, 1);
                // 追踪轨迹重置
                m_algEyeDetect[0]->RemoveDetectedStracks();
                m_algEyeDetect[1]->RemoveDetectedStracks();
                m_pupilProcess->RemoveDetectedStracks();
                m_settingInfo->gaze_X = 200;
                m_settingInfo->gaze_Y = 200;
            }
            m_facePoseTracking = false;
        }
        //后退
        else if (ControlFlow::m_robotState == back)
        {
            if (!m_dynamicTargetAdj->IsMove())
            {
                m_ctrlFlow->ChangeRobotState(prePos, 1);
                // 追踪轨迹重置
                m_algEyeDetect[0]->RemoveDetectedStracks();
                m_algEyeDetect[1]->RemoveDetectedStracks();
                m_pupilProcess->RemoveDetectedStracks();
            }
            m_facePoseTracking = false;
        }
        //初定位
        else if (ControlFlow::m_robotState == firstPos)
        {
            //Z轴靠近眼球，启动精定位
            //float Zdis = ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil + m_settingInfo->Z_c_o;
            float Zdis = ControlFlow::m_eyeCenterPreciseT[2] - m_settingInfo->dZPupil;
            if (Zdis < 6)
            {
                m_ctrlFlow->ChangeRobotState(exactPos, 0);
                break;
            }
            m_ctrlFlow->firstStateActive();
            if (ControlFlow::m_pupilRes == false && (ControlFlow::m_resCalcEyeDis == false))
            {
                threeCamFalseCnt++;
                if (threeCamFalseCnt > 30)
                {
                    m_ctrlFlow->ChangeRobotState(reset, 0);
                    threeCamFalseCnt = 0;
                }
            }
            else
            {
                threeCamFalseCnt = 0;
            }


            break;
        }
        //判断精定位OCT参考臂调整是否完成
        else if (ControlFlow::m_robotState == exactPosOCTAdj && ControlFlow::m_OCTAdjRes == RefAdjState_Init)
        {
            m_ctrlFlow->PushPupilInfo();
            int focusState;
            if (m_ctrlFlow->GetOCTFocusState(focusState) == 0)
            {
                //1: 正在对位

                if (focusState != 1) //调整结束
                {
                    ControlFlow::m_aiFlag = "finishPosAdj";

                    ControlFlow::m_OCTAdjRes = focusState;


                    if (focusState == 2) //失败则回退精定位状态
                    {
                        m_ctrlFlow->ChangeRobotState(exactPos, 0);
                        showMsgInfo("OCT返回对焦失败");
                    }
                    else
                    {
                        showMsgInfo("OCT返回对焦成功");
                    }
                   // ControlFlow::m_aPupilInfo.clear();
                    m_ctrlFlow->ClearPupilInfo();
                }

            }
            else {
                m_ctrlFlow->ChangeRobotState(exactPos, 0);
            }
        }

        //在oct系统采图过程中的处理动作
        else if (ControlFlow::m_robotState == acqOCT) //OCT 拍图不移动机器人
        {
            ControlFlow::m_aiFlag = "octAcqing";
            //CaptureConsProcess(2, 1);
            //OCTState
            if (m_ctrlFlow->m_AcqOctRobtState==rbt_done) {
                m_ctrlFlow->PushScanningPupilInfo();

            }

            if ((m_settingInfo->FlowCtrlFlag & BIT2) == 0)
            {
                break;
            }
            //结束采集
            int res = m_ctrlFlow->GetOCTAcquireState();
            int enfaceAcqStatus = 0;
            m_ctrlFlow->getEnfaceAcquireStatus(&enfaceAcqStatus);
            
            if (res != 0)
            {
                if (res == -1) {
                    // 采集完成提示音
                    if (FixationTrackCtrl::GetInstance() != nullptr)
                    {
                        FixationTrackCtrl::GetInstance()->audioPlay(4); // acquire_complete
                    }
                    // 发送采集完成信号
                    //emit acquireCompleted();
                    m_ctrlFlow->ChangeRobotState(reset, 0);
                    break;
                }
                if (CfgPara::GetInstance()->isEnfaceBigEnabled() || CfgPara::GetInstance()->isEnfaceSMEnabled())
                {
                    if(enfaceAcqStatus < EnfaceAcq_Done)
                    {
                        break;
                    }                   
                }
                m_ctrlFlow->m_enterExactPosTime = clock();

              //   AnalysisPupilStability(ControlFlow::m_scanningPupilInfo);
              //  bool IsNeedRequireOCT = IfNeedRequireAgain(ControlFlow::m_scanningPupilInfo);
                bool IsNeedRequireOCT = false;
                ControlFlow::m_OCTResState = IsNeedRequireOCT ? false : true;
                //发送参数更新当前块状态
                emit Blockstatus(IsNeedRequireOCT,-1);
                if (IsNeedRequireOCT)
                {
                    res = 1;
                    if (m_ctrlFlow->m_OCTFalseRepeatCnt < 4)
                    {
                        //m_aPupilInfo.clear();
                        showMsgInfo("重新采集：" + std::to_string(m_ctrlFlow->m_OCTFalseRepeatCnt + 1));
                        //进入精定位，重新采集
                        m_ctrlFlow->ChangeRobotState(exactPos, 0);
                        LOG4CPLUS_INFO(_logger, m_octSettinfo->SampleName.c_str() << "  " << m_octSettinfo->SampleIndex << "Restart  acquire:" << m_ctrlFlow->m_OCTFalseRepeatCnt + 1);
                        break;
                    }
                    else
                    {
                        showMsgInfo("重采次数过多，结束流程！");
                        LOG4CPLUS_INFO(_logger, m_octSettinfo->SampleName.c_str() << "  " << m_octSettinfo->SampleIndex << "Too many re-collections acquire, process ended!");
                    }

                }
                else
                {
                    //m_aPupilInfo.clear();
                    showMsgInfo("OCT图像采集结束:" + std::to_string(m_settingInfo->m_octBscanStep) + "_" + std::to_string(ControlFlow::m_OCTIndex));
                }

                //多次采集中间不等待，机器人状态不更改，避免机器人运动位置变化
                if (!m_settingInfo->isSleepOCTAcq)
                {
                    ControlFlow::m_OCTIndex = m_settingInfo->m_octBscanStep;
                }

                if (ControlFlow::m_OCTIndex >= m_settingInfo->m_octBscanStep)
                {
                    //ckOCTRobotReset  OCT采集后复位
                    if (m_settingInfo->FlowCtrlFlag & BIT3)
                    {
                        //m_ctrlFlow->ChangeRobotState(reset, 0);
                        //OCT
                        // 后沿z轴方向后退30cm
                        m_ctrlFlow->ChangeRobotState(back, 0);
                    }
                    else
                    {
                        m_ctrlFlow->ChangeRobotState(prePos, 1);
                    }
                    // 采集完成提示音
                    if (FixationTrackCtrl::GetInstance() != nullptr)
                    {
                        FixationTrackCtrl::GetInstance()->audioPlay(4); // acquire_complete
                    }
                    // 发送采集完成信号
                    emit acquireCompleted();
                }
                else
                {
                    ControlFlow::m_OCTIndex++;
                    m_ctrlFlow->ChangeRobotState(exactPos, 0);
                }
            }
        }
        else if (ControlFlow::m_robotState == exactPos)
        {
            m_ctrlFlow->PushPupilInfo();
        }
        else if (ControlFlow::m_robotState == enfactAcq) {
            int enfaceAcqStatus=0;
            m_ctrlFlow->getEnfaceAcquireStatus(&enfaceAcqStatus);
            m_ctrlFlow->m_enfaceCtlStatus= enfaceAcqStatus;
            if (enfaceAcqStatus == EnfaceAcq_Err && m_ctrlFlow->m_enfaceCtlFailRetryTimes < 3) {
                enfaceAcqStatus = EnfaceAcq_Init;
                std::cout << "Enface acq Err and status set init to retry." << std::endl;
                m_ctrlFlow->ChangeRobotState(enfactAcq, 0);
                m_ctrlFlow->m_enfaceCtlFailRetryTimes += 1;
            }
            else if (enfaceAcqStatus == EnfaceAcq_Done) {
                //if ((m_settingInfo->FlowCtrlFlag & BIT1) == 0) {
                //    m_ctrlFlow->ChangeRobotState(exactPos, 0);
                //}
                //else {
                //    m_ctrlFlow->ChangeRobotState(exactPosOCTAdj, 0);
                //}
                m_ctrlFlow->ChangeRobotState(exactPos, 0);
                m_ctrlFlow->m_enfaceCtlFailRetryTimes = 0;
            }
            else {
                //std::cout << "robotState have been enface acq,enfaceAcqStatus:" << enfaceAcqStatus <<"retry times:" << m_ctrlFlow->m_enfaceCtlFailRetryTimes << std::endl;
            }

        }
    } while (false);

    //精定位移动
    if (ControlFlow::m_robotState == exactPos || ControlFlow::m_robotState == exactPosOCTAdj 
    || ControlFlow::m_robotState == acqOCT)//|| ControlFlow::m_robotState == exactPosAdj 
    {
        m_ctrlFlow->ServoTask();
    }
    
    // 执行奇异点监控检测（在机器人运动过程中检测）
    checkSingularityStatus();
    
    return 0;
}
void RobotSystemCtrl::pixelPupilTransfer()
{

    m_ctrlFlow->pixelPupilTransfer(m_eyeCenterPrecise, g_cameraPic[2].cols / (double)2, g_cameraPic[2].rows / (double)2);
    return;
    //// 像素转换为实际距离
    //ControlFlow::m_eyeCenterPreciseT[0] = (m_eyeCenterPrecise[0] - g_cameraPic[2].cols / (double)2 - m_settingInfo->PixelOffset_x) * m_settingInfo->PupilPixelSize; // + 160
    //ControlFlow::m_eyeCenterPreciseT[1] = -(m_eyeCenterPrecise[1] - g_cameraPic[2].rows / (double)2 - m_settingInfo->PixelOffset_y) * m_settingInfo->PupilPixelSize;
    //ControlFlow::m_eyeCenterPreciseT[2] = ControlFlow::m_eyePos[2];

}

void RobotSystemCtrl::AnalysisPupilStability(std::vector <PupilInfoPara> &data)
{
    std::string m_current_acquired_img_path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName;

    QDir dir(QString::fromUtf8(m_current_acquired_img_path.c_str()));
    if (!fs::exists(m_current_acquired_img_path))
    {
        fs::create_directories(m_current_acquired_img_path);
    }

    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;

    std::string m_current_acquired_img_file = m_current_acquired_img_path + "/" + oss.str();

    //if ((m_settingInfo->debugFlag & BIT5) != 0)
    {
        clock_t time = clock();
        std::cout << "AnalysisPupilStability sampleName: " << m_settingInfo->SampleCode <<  "  " << std::to_string(m_settingInfo->SampleIndex) << std::endl;
        std::ofstream logger(m_current_acquired_img_file + "/pupilInfo.log", std::ofstream::app);
        std::cout << "AnalysisPupilStability: " << m_current_acquired_img_file << "/pupilInfo.log" << std::endl;
        for (int i = 0; i < data.size(); ++i)
        {
            logger << time << "\t" << data[i].time << "\t"
                << data[i].state << "\t" << data[i].centerX << "\t"
                << data[i].centerY << "\t"<< data[i].centerZ << "\t"
                << data[i].AngleX << "\t" << data[i].AngleY << "\t" << std::endl;
        }
        logger << m_octSettinfo->m_acqStartTime << " " << m_octSettinfo->uiNumBscanRepeat<<" "<<((float)(m_octSettinfo->fExposureTime * 1000 * 1000));
        for (int i = 0; i< m_octSettinfo->m_triggerIndex.size(); ++i)
        {
            logger << " " << m_octSettinfo->m_triggerIndex[i];
        }
        logger << std::endl;
        logger.close();
    }
}

//判断是否需要重新对焦或采集
bool RobotSystemCtrl::IfNeedRequireAgain(std::vector <PupilInfoPara>& data)
{

    int requirewrongnumX = 0;
    int requirewrongnumY = 0;
    int requirewrongnumZ = 0;
    bool IsNeedRequireOCT = false;

    if ((m_settingInfo->FlowCtrlFlag & BIT6) == 0)
    {
        return false;
    }

    // 改进的眨眼检测：基于真实时间戳
    double blinkStartTime = -1.0;  // 眨眼开始时间
    const double BLINK_DURATION_THRESHOLD = 0.3;  // 眨眼持续时间阈值(秒)
    const int BLINK_CONFIDENCE_FRAMES = 3;  // 连续多少帧确认眨眼开始
    const double ANGLE_ZERO_THRESHOLD = 0.01;  // 角度零值阈值

    int consecutiveZeroFrames = 0;

    for (int i = 0; i < data.size(); ++i)
    {

        //centerX是否超出范围
        if (abs(data[i].centerX) > 0.15)
        {
            requirewrongnumX++;
            if (requirewrongnumX >= 2)
            {
                IsNeedRequireOCT = true;
                showMsgInfo("X超出范围");
            }
        }
        else
        {
            requirewrongnumX = 0;
        }


        //centerY是否超出范围
        if (data[i].centerY > 1.5 || data[i].centerY < -1.5)
        {
            requirewrongnumY++;
            if (requirewrongnumY >= 2)
            {
                IsNeedRequireOCT = true;
                showMsgInfo("Y超出范围");
            }
        }
        else
        {
            requirewrongnumY = 0;
        }

        //centerZ是否超出范围
        if (data[i].centerZ > 2 || data[i].centerZ < -2)
        {
            requirewrongnumZ++;
            if (requirewrongnumZ >= 2)
            {
                IsNeedRequireOCT = true;
                showMsgInfo("Z超出范围");
            }
        }
        else
        {
            requirewrongnumZ = 0;
        }

        // 眨眼检测：基于真实时间戳
        bool isAngleZero = (fabs(data[i].AngleX) < ANGLE_ZERO_THRESHOLD && fabs(data[i].AngleY) < ANGLE_ZERO_THRESHOLD);

        if (isAngleZero)
        {
            consecutiveZeroFrames++;

            // 连续多帧检测到零角度，认为眨眼开始
            if (consecutiveZeroFrames >= BLINK_CONFIDENCE_FRAMES && blinkStartTime < 0)
            {
                blinkStartTime = data[i].time;  // 记录眨眼开始时间
            }

            // 如果已经在眨眼状态，检查持续时间
            if (blinkStartTime >= 0)
            {
                double blinkDuration = data[i].time - blinkStartTime;
                if (blinkDuration >= BLINK_DURATION_THRESHOLD)
                {
                    IsNeedRequireOCT = true;
                    showMsgInfo("检测到眨眼(持续" + std::to_string((int)(blinkDuration * 1000)) + "ms)");
                    break;  // 已经判定需要重采，可以提前退出
                }
            }
        }
        else
        {
            // 角度恢复正常，重置眨眼检测
            consecutiveZeroFrames = 0;
            blinkStartTime = -1.0;
        }
    }



    if (!IsNeedRequireOCT)
    {
        showMsgInfo("瞳孔稳定");
    }
    return IsNeedRequireOCT;
}

//显示双目相机图片
void RobotSystemCtrl::UIShowFacePic()
{
    m_facePicSaveNum = m_facePicShowNum;
    for (int index = 0; index < 2; index++)
    {
        
        cvtColor(g_cameraPicShow[index], m_matShowPic[index], CV_GRAY2RGB);//灰度化处理

        //框脸
        cv::rectangle(m_matShowPic[index], m_faceRectShow[index], Scalar(0, 255, 255), 1);

        for (size_t j = 0; j < (m_eyesRectShow[index].size() ? m_eyesRectShow[index].size() : 0); j++)
        {
            //眼睛
            //cv::rectangle(g_cameraPic[index], m_eyesRect[index][j], Scalar(230, 230, 230), 2);
            //cv::rectangle(g_cameraPicShow[index], m_eyesRectShow[index][j], Scalar(3, 3, 3), 2);
            cv::Point center(m_eyesRectShow[index][j].x + m_eyesRectShow[index][j].width / 2, m_eyesRectShow[index][j].y + m_eyesRectShow[index][j].height / 2);
            cv::ellipse(m_matShowPic[index], center, cv::Size(m_eyesRectShow[index][j].width / 2, m_eyesRectShow[index][j].height / 2),
                0, 0, 360, cv::Scalar(0, 255, 0), 2);
            if (m_golabEyesCenterShow[index].size() != 0) {
                drawMarker(m_matShowPic[index], m_golabEyesCenterShow[index][0], Scalar(255, 0, 0), MARKER_CROSS, 20, 2);
                if (abs(center.x - m_golabEyesCenterShow[index][0].x) < 20 && abs(center.y - m_golabEyesCenterShow[index][0].y) < 20) {
                    cv::ellipse(m_matShowPic[index], center, cv::Size(m_eyesRectShow[index][j].width / 2, m_eyesRectShow[index][j].height / 2),
                        0, 0, 360, cv::Scalar(255, 0, 0), 2);
                }
            }

        }
        //绘制完成后存图
        CaptureConsProcessAndRawPic(index, 10);
    }
    if ((m_settingInfo->CaptureCons & 0x03)|| (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0))) {
        ++s_eyes_pic_saved_index;
    }
    if ((m_settingInfo->debugFlag & BIT0) != 0)
    {
        cv::Mat catRes;
        cv::hconcat(g_cameraPicShow[0], g_cameraPicShow[1], catRes);
        imwrite("./hconcat.bmp", catRes);
    }

    m_uiImg[0] = m_matShowPic[0];
    m_uiImg[1] = m_matShowPic[1];

 
    //UIShowPupilPic();

    emit dataReady(m_uiImg);
}

void RobotSystemCtrl::UIShowPupilPic()
{
    m_facePicSaveNum = m_facePicShowNum;
    cvtColor(g_cameraPicShow[2], m_matShowPic[2], CV_GRAY2RGB);//灰度化处理
    // 绘制检测图形
    if (m_pupilRectShow.size.width != 0)
    {
        ellipse(m_matShowPic[2], m_pupilRectShow, Scalar(0, 255, 255), 2, 8);
    }
    if (m_glintRectShow.size.width != 0)
    {
        ellipse(m_matShowPic[2], m_glintRectShow, Scalar(0, 255, 0), 2, 8);
    }
    if (m_pupilRectShow.size.width != 0 && m_glintRectShow.size.width != 0)
    {
        arrowedLine(m_matShowPic[2], m_pupilRectShow.center, m_glintRectShow.center, Scalar(255, 0, 0), 2);
    }
    CaptureConsProcessAndRawPic(2, 10);
    if ((m_settingInfo->CaptureCons & 0x03) || (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0))) {
        ++s_pupil_pic_saved_index;
    }
    //CaptureConsProcess(2, 10);
    //设备扫描点
    drawMarker(m_matShowPic[2], cv::Point(m_matShowPic[2].cols / 2 + m_settingInfo->PixelOffset_x, m_matShowPic[2].rows / 2 + m_settingInfo->PixelOffset_y), // - 160
        Scalar(255, 100, 70), MARKER_CROSS, 30, 2);
  //  SetPicBoxImg( picBoxPupil, m_matShowPic[2]);
    //cv::imwrite("G:\\MBrightenErOCTV1.1\\ImageProcess\\img.png", m_matShowPic[2]);
    //cv::imwrite("C:\\testpicture\\m_matShowPic.png", m_matShowPic[2]);

    m_uiImg[2] = m_matShowPic[2];



    //m_paraInfo->EulerAngle_pupil[0] = ControlFlow::m_EulerAngle_pupil[0];
    //m_paraInfo->EulerAngle_pupil[1] = ControlFlow::m_EulerAngle_pupil[1];
    //m_paraInfo->EulerAngle_pupil[2] = ControlFlow::m_EulerAngle_pupil[2];

    //m_paraInfo->eyeCenter[0] = m_eyeCenterPrecise[0];
    //m_paraInfo->eyeCenter[1] = m_eyeCenterPrecise[1];
    //m_paraInfo->eyeCenter[2] = m_eyeCenterPrecise[2];
}

double* RobotSystemCtrl::getDynamicTargetPos() {
    return m_dynamicTargetAdj->m_pos_getimg.m_data; 
};
//开始浏览
void RobotSystemCtrl::Start()
{
    //ControlFlow::m_pupilPicNum = 0;
    //ControlFlow::m_facePicNum = 0;
    m_ctrlFlow->ChangeRobotState(prePos, 1);   //开始浏览后为预定位状态
    std::string errorInfo;
    if (!m_camera->StartCap(errorInfo))
    {
        //MessageBox::Show(errorInfo);
    }
    setCameraStart(0xff, 1);

    m_CameraPreview = true;
    m_semCameraPreview.release();
    m_semCameraPreviewPupil.release();
}

void RobotSystemCtrl::MoveForms()
{
    // //为当前应用程序释放鼠标捕获
    ReleaseCapture();
    //发送消息 让系统误以为在标题栏上按下鼠标
    const int VM_NCLBUTTONDOWN = 0XA1;//定义鼠标左键 按下
   // SendMessage((HWND)(this->Handle.ToInt64()), VM_NCLBUTTONDOWN, HTCAPTION, 0);
}


void RobotSystemCtrl::MoveRelL(int axisID, int dir)
{
    // 调用相对运动，使用工具坐标系
    m_robotic->MoveRelL(axisID, dir, false);
}

void RobotSystemCtrl::StopLongMove(int axisID, int dir)
{
    m_robotic->StopLongMove(axisID, dir, false);
}
void RobotSystemCtrl::SendLongMoveEvent()
{
    m_robotic->SendLongMoveEvent();
    checkSingularityStatus();
}

void RobotSystemCtrl::getRobotPos()
{
    m_robotic->getCurPos();
}

void RobotSystemCtrl::timerRoboticTask()
{
    double dX, dY, dZ, dRX, dRY, dRZ;
    //m_robotic->ReadActPos(dX, dY, dZ, dRX, dRY, dRZ, false);
    //tboxX->Text = dX.ToString();
    //tboxY->Text = dY.ToString();
    //tboxZ->Text = dZ.ToString();
    //tboxRX->Text = dRX.ToString();
    //tboxRY->Text = dRY.ToString();
    //tboxRZ->Text = dRZ.ToString();
    //tboxTest->Text = ControlFlow::m_cameraErrorCnt.ToString();

    //m_paraInfo->X_c_o_dyna = ControlFlow::m_eyePos[0];
    //m_paraInfo->Y_c_o_dyna = ControlFlow::m_eyePos[1];
    //m_paraInfo->Z_c_o_dyna = ControlFlow::m_eyePos[2];

    //m_paraInfo->EulerAngle_pupil[0] = ControlFlow::m_EulerAngle_pupil[0];
    //m_paraInfo->EulerAngle_pupil[1] = ControlFlow::m_EulerAngle_pupil[1];
    //m_paraInfo->EulerAngle_pupil[2] = ControlFlow::m_EulerAngle_pupil[2];

    //m_paraInfo->eyeCenter[0] = m_eyeCenterPrecise[0];
    //m_paraInfo->eyeCenter[1] = m_eyeCenterPrecise[1];
    //m_paraInfo->eyeCenter[2] = m_eyeCenterPrecise[2];

    //lbState->Text = gcnew System::String(stateString[(int)ControlFlow::m_robotState].c_str()); // str[(int)ControlFlow::m_robotState];
}

void RobotSystemCtrl::setcamaraExposureTime(int exposuretime[3])
{
    m_camera->SetExposureTime(exposuretime);
}

void RobotSystemCtrl::setCameraStart(int index, int state)
{
    return;  //保留业务逻辑，实际不进行硬件控制，现在采用的是相机连续采集模式
    //外触发相机    //std::unique_lock<std::mutex> lock(g_cameraStateMtx);
    if (state >= 1)
    {
        if (index < 0xff)
        {
            ControlFlow::m_cameraStartState |= 1 << index;
        }
        else
        {
            ControlFlow::m_cameraStartState = 0x7;
        }
        if (ControlFlow::m_cameraStartState == 0x7)
        {
            if (index >= 0xff)
            {
                m_robotic->SetBoxCO(1, 0);
            }
            m_robotic->SetBoxCO(1, 1);
        }
    }
    else
    {
        if (index < 0xff)
        {
            ControlFlow::m_cameraStartState = ~((~ControlFlow::m_cameraStartState) | (1 << index));
        }
        else
        {
            ControlFlow::m_cameraStartState = 0;
        }
        if (ControlFlow::m_cameraStartState == 0)
        {
            m_robotic->SetBoxCO(1, 0);
        }
    }

 }

bool RobotSystemCtrl::OpenCamera()
{
    std::string errorInfo;
    if (!m_camera->OpenDevice(errorInfo))
    {
        showMsgInfo(errorInfo);
        return false;
    }
    return true;
}

void RobotSystemCtrl::CameraReset()
{
    m_camera->CameraReset();
}

void RobotSystemCtrl::Stop()
{
    // 停止奇异点监控
   // stopSingularityMonitoring();
    
    setCameraStart(0xff, 0);
    m_camera->StopCap();
    //先停止再复位
    m_robotic->StopTracking();
    m_robotic->Stop();
    m_CameraPreview = false;


}
void RobotSystemCtrl::StopRobot()
{
    m_dynamicTargetAdj->StopServo(1);
    m_robotic->Stop();
    m_ctrlFlow->ChangeRobotState(prePos, 2);
}
void RobotSystemCtrl::Acq()
{
    // 检测提示音(开始)
    if (m_serialLight != nullptr)
    {
        m_serialLight->audioPlay(1); // start_detect
    }
    m_ctrlFlow->ChangeRobotState(firstPos, 0);
}
void RobotSystemCtrl::ResetRobot()
{
    m_ctrlFlow->ChangeRobotState(reset, 0);
}

void RobotSystemCtrl::showMsgInfo(string info)
{
    //std::lock_guard<std::mutex> lock(m_msgMutex);
    if (m_strMsgInfo.size() == 0)
    {
        m_strMsgInfo = "Robot "+QTime::currentTime().toString("mm:ss").toStdString() + " " + info + "\n";
    }
    else
    {
        m_strMsgInfo += "Robot "+QTime::currentTime().toString("mm:ss").toStdString() + " " + info + "\n";
    }
}

#pragma region 存图功能集
//捕获矫正前图像
void RobotSystemCtrl::CaptureConsRaw(int index,bool CaptureCons)
{
    try
    {

        if (m_CameraCapPicCnt > 0)
        {
            m_CameraCapPicCnt--;
            QDir dir;
            if (index == 0)
            {
                dir.setPath("./Capture/left");
            }
            else if (index == 1)
            {
                dir.setPath("./Capture/right");
            }
            else
            {
                dir.setPath("./Capture/pupil");
            }


            if (!dir.exists())
            {
                dir.mkpath (dir.path());
            }
            char fileName[256];
            sprintf_s(fileName, "%s/%i.bmp", dir.path().toStdString().c_str(), m_CameraCapPicIndex);
            cv::imwrite(fileName, g_cameraPic[index]);
        }
        if (!CaptureCons) {
            return;
        }
        if (ControlFlow::m_facePicNum % 10 != 0) {
            return;
        }
        //保存原图
        if ((m_settingInfo->CaptureCons & 0x02)
            || (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0)))
        {

            //System::String^ timenow = DateTime::Now.ToString("yyyyMMdd-HH-mm-ss");
            //const char* chars = (const char*)(Marshal::StringToHGlobalAnsi(timenow)).ToPointer();
            //std::string time_now = chars;
            //Marshal::FreeHGlobal(IntPtr((void*)chars));time_now.c_str()
            std::string path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/";
            std::ostringstream oss;
            oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
            path += oss.str();


            long time = clock();

            char fileName[500];

            QDir dir(QString(path.c_str()) + "/CaptureConsRaw/0");
            if (!dir.exists())
            {
                dir.mkpath( QString(path.c_str())+"/CaptureConsRaw/0");
            }

            QDir dir1(QString(path.c_str()) + "/CaptureConsRaw/1");
            if (!dir1.exists())
            {
                dir1.mkpath(QString(path.c_str()) + "/CaptureConsRaw/1");
            }
            QDir dir2(QString(path.c_str()) + "/CaptureConsRaw/2");
            if (!dir2.exists())
            {
                dir2.mkpath(QString(path.c_str()) + "/CaptureConsRaw/2");
            }
            sprintf_s(fileName, "%s/CaptureConsRaw/%i/%i_Time%ld_Num%05i.png", path.c_str(), index, index, time, ControlFlow::m_facePicNum);
            cv::imwrite(fileName, g_cameraPic[index]);

        }
    }

    catch (std::exception& e)
    {
        int ddd = 222;
    }
}

//连续抓矫正后未处理图像
void RobotSystemCtrl::CaptureConsRemap(int index)
{
    try
    {
        if (ControlFlow::m_facePicNum % 10 != 0) {
            return;
        }
        //保存原图
        if ((m_settingInfo->CaptureCons & 0x04)
            || (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0)))
        {
            std::string path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/";
            std::ostringstream oss;
            oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
            path += oss.str();


            long time = clock();

            char fileName[500];
            
            QDir dir(QString(path.c_str()) + "/CaptureConsRemap/0");
            if (!dir.exists())
            {
                dir.mkpath(QString(path.c_str()) + "/CaptureConsRemap/0");
            }

            QDir dir1(QString(path.c_str()) + "/CaptureConsRemap/1");
            if (!dir1.exists())
            {
                dir1.mkpath(QString(path.c_str()) + "/CaptureConsRemap/1");
            }
            QDir dir2(QString(path.c_str()) + "/CaptureConsRemap/2");
            if (!dir2.exists())
            {
                dir2.mkpath(QString(path.c_str()) + "/CaptureConsRemap/2");
            }
            sprintf_s(fileName, "%s/CaptureConsRemap/%i/%i_Time%ld_Num%05i.png", path.c_str(), index, index, time, ControlFlow::m_facePicNum);
            cv::imwrite(fileName, g_cameraPic[index]);

        }
    }

    catch (std::exception& e)
    {
        int ddd = 222;
    }
}

//连续抓处理后的图
void RobotSystemCtrl::CaptureConsProcessAndRawPic(int index, int step)
{
    try
    {
       // LOG4CPLUS_INFO(_logger, "index and steps:" << index <<"," << m_facePicShowNum);
        if (m_facePicSaveNum % step != 0) {
            return;
        }
        unsigned int tmp_pic_save_id = 99999;
        switch (index)
        {
        case 0:
        case 1:
            if (s_eyes_pic_saved_index > 99999) {
                s_eyes_pic_saved_index = 0;
            }
            tmp_pic_save_id = s_eyes_pic_saved_index;
            break;
        case 2:
            if (s_pupil_pic_saved_index > 99999) {
                s_pupil_pic_saved_index = 0;
            }
            tmp_pic_save_id = s_pupil_pic_saved_index;
            break;
        default:
            break;
        }
        if ((m_settingInfo->CaptureCons & 0x02)
            || (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0)))
        {
            std::string path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/";
            std::ostringstream oss;
            oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
            path += oss.str();

            char fileName[500];

            QDir dir(QString(path.c_str()) + "/CaptureConsRaw/0");
            if (!dir.exists())
            {
                dir.mkpath(QString(path.c_str()) + "/CaptureConsRaw/0");
            }

            QDir dir1(QString(path.c_str()) + "/CaptureConsRaw/1");
            if (!dir1.exists())
            {
                dir1.mkpath(QString(path.c_str()) + "/CaptureConsRaw/1");
            }
            QDir dir2(QString(path.c_str()) + "/CaptureConsRaw/2");
            if (!dir2.exists())
            {
                dir2.mkpath(QString(path.c_str()) + "/CaptureConsRaw/2");
            }
            sprintf_s(fileName, "%s/CaptureConsRaw/%i/%i_%05u.png", path.c_str(), index, index, tmp_pic_save_id);
            char fileName_bmp[500];
            sprintf_s(fileName_bmp, "%s/CaptureConsRaw/%i/%i_%05u.bmp", path.c_str(), index, index, tmp_pic_save_id);
            if (index >= 0 && index < 3)
            {
                bool result = cv::imwrite(fileName, g_cameraPicShow[index]);
                result = cv::imwrite(fileName_bmp, g_cameraPicShow[index]);
                if (!result)
                {
                    std::cout << "imwriteFailed!" << std::endl;
                }
                LOG4CPLUS_INFO(_logger, "index:" << index << " store CaptureConsRaw:" << tmp_pic_save_id);
            }

        }

        char fileName[500];
        //保存处理后的图像
        if ((m_settingInfo->CaptureCons & 0x01)
            || (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0)))
        {
            std::string path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/";
            std::ostringstream oss;
            oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
            path += oss.str();

            QDir dir(QString(path.c_str()) + "/CaptureConsProcess/0");
            if (!dir.exists())
            {
                dir.mkpath(QString(path.c_str()) + "/CaptureConsProcess/0");
            }

            QDir dir1(QString(path.c_str()) + "/CaptureConsProcess/1");
            if (!dir1.exists())
            {
                dir1.mkpath(QString(path.c_str()) + "/CaptureConsProcess/1");
            }
            QDir dir2(QString(path.c_str()) + "/CaptureConsProcess/2");
            if (!dir2.exists())
            {
                dir2.mkpath(QString(path.c_str()) + "/CaptureConsProcess/2");
            }

            sprintf_s(fileName, "%s/CaptureConsProcess/%i/%i_%05u.png", path.c_str(), index, index, tmp_pic_save_id);
            char fileName_bmp[500];
            sprintf_s(fileName_bmp, "%s/CaptureConsProcess/%i/%i_%05u.bmp", path.c_str(), index, index, tmp_pic_save_id);
            if (index >= 0 && index < 3)
            {
                bool result = cv::imwrite(fileName, m_matShowPic[index]);
                result = cv::imwrite(fileName_bmp, m_matShowPic[index]);
                if (!result)
                {
                    std::cout << "imwriteFailed!" << std::endl;
                }
              //  LOG4CPLUS_INFO(_logger, "index:" << index << " store CaptureConsProcess:" << tmp_pic_save_id);
            }
        }

     
    }

    catch (std::exception& e)
    {
        int ddd = 222;
    }
}


//连续抓处理后的图
void RobotSystemCtrl::CaptureConsProcess(int index, int step)
{
    try
    {
        if (m_facePicShowNum % step != 0) {
            return;
        }
        long time = clock();

        char fileName[500];
        //保存处理后的图像
        if ((m_settingInfo->CaptureCons & 0x01)
            ||  (ControlFlow::m_robotState == acqOCT && ((m_settingInfo->debugFlag & BIT6) != 0)))
        {
            std::string path = m_octSettinfo->forderFolder + "/" + m_octSettinfo->SampleName + "/" ;
            std::ostringstream oss;
            oss << std::setw(4) << std::setfill('0') << m_octSettinfo->SampleIndex;
            path += oss.str();

            QDir dir(QString(path.c_str()) + "/CaptureConsProcess/0");
            if (!dir.exists())
            {
                dir.mkpath(QString(path.c_str()) + "/CaptureConsProcess/0");
            }

            QDir dir1(QString(path.c_str()) + "/CaptureConsProcess/1");
            if (!dir1.exists())
            {
                dir1.mkpath(QString(path.c_str()) + "/CaptureConsProcess/1");
            }
            QDir dir2(QString(path.c_str()) + "/CaptureConsProcess/2");
            if (!dir2.exists())
            {
                dir2.mkpath(QString(path.c_str()) + "/CaptureConsProcess/2");
            }
            
    //        sprintf_s(fileName, "./CaptureConsProcess/%i/%i_Time%ld_Num%04i_%s_%.2f_%.2f_%.2f_%.2f_%.2f.png", index, index, time, 
    //            ControlFlow::m_facePicNum, ControlFlow::m_aiFlag, 
				//m_eyeCenterPrecise[0], m_eyeCenterPrecise[1], m_eyeCenterPrecise[2],
				//ControlFlow::m_EulerAngle_pupil[0], ControlFlow::m_EulerAngle_pupil[1]);
            sprintf_s(fileName, "%s/CaptureConsProcess/%i/%i_Time%ld_Num%05i_aiFlag_%.2f_%.2f_%.2f_%.2f_%.2f.png", path.c_str(), index, index, time,
                m_facePicShowNum, //ControlFlow::m_aiFlag,
                ControlFlow::m_eyeCenterPreciseT[0], ControlFlow::m_eyeCenterPreciseT[1], ControlFlow::m_eyeCenterPreciseT[2],
                ControlFlow::m_EulerAngle_pupil[0], ControlFlow::m_EulerAngle_pupil[1]);
            //sprintf_s(fileName, "./CaptureConsProcess/%i/%i_Time%ld_Num%04i_%s.png", index, index, time,
            //    ControlFlow::m_facePicNum, ControlFlow::m_aiFlag);
            if (index >= 0 && index < 3)
            {
                bool result = cv::imwrite(fileName, m_matShowPic[index]);
                if (!result) 
                {
                    std::cout << "imwriteFailed!" << std::endl;
                }
            }
        }
    }

    catch (std::exception& e)
    {
        int ddd = 222;
    }
}
#pragma endregion
string RobotSystemCtrl::GetRobotState(int& state)
{
    state = ControlFlow::m_robotState;
    return stateString[state];
}
int RobotSystemCtrl::SetRobotFreeDriverState(bool state)
{
    return m_robotic->SetFreeDriverState(state);
}
std::string RobotSystemCtrl::GetShowMsg(int index)
{ 
    return m_ctrlFlow->m_showMsgInfo;
}
int RobotSystemCtrl::GoInitPos(double pos[])
{ 
    return m_robotic->InitPos(pos); 
}


bool RobotSystemCtrl::SetAnglePos()
{
    if (m_facePoseTracking) {
        //
    }
    else {
        m_robotic->ResetTCP(
            ControlFlow::m_Tcp_xyz[0],
            ControlFlow::m_Tcp_xyz[1],
            ControlFlow::m_Tcp_xyz[2] + ControlFlow::m_facePos[2] + m_settingInfo->Z_c_o);
        m_robotic->StartTracking(3.0, 0.5, 0.0);
        m_facePoseTracking = true;
        ControlFlow::m_start_tracking_time.store(clock());
    }
    return true;
}

void RobotSystemCtrl::SetRobotInitPos()
{
    m_robotic->ReadActPosJ(m_settingInfo->InitPosJData);
    m_robotic->ReadActPos(m_settingInfo->InitPosData, true);
    m_robotic->ReadActPos(m_settingInfo->InitPosData_Tcp, false);
}


void RobotSystemCtrl::moveRobotToPixel(double offsetX, double offsetY)
{
    if (ControlFlow::m_robotState != prePos)
    {
        return;
    }

    // 1. 将像素偏移转换为毫米单位的物理位移
    double moveX_mm = (offsetX - m_settingInfo->PixelOffset_x) * m_settingInfo->PupilPixelSize;
    double moveY_mm = -(offsetY - m_settingInfo->PixelOffset_y) * m_settingInfo->PupilPixelSize;

    // 2. 执行X轴的相对运动 (nPoseId = 0 for X)
    if (std::abs(moveX_mm) > 0.01) // 增加一个阈值避免无效移动
    {
        int directionX = (moveX_mm > 0) ? 1 : 0; // 1 for positive, 0 for negative
        m_robotic->Move(0, directionX, std::abs(moveX_mm), false, false);
    }

    // 3. 执行Y轴的相对运动 (nPoseId = 1 for Y)
    if (std::abs(moveY_mm) > 0.01)
    {
        // Y轴方向取反以匹配底层左手坐标系 (与ChangeTarget逻辑保持一致)
        int directionY = (moveY_mm > 0) ? 0 : 1; 
        m_robotic->Move(1, directionY, std::abs(moveY_mm), false, false);
    }
}

void RobotSystemCtrl::CameraCapturePic(int index)
{
    m_CameraCapPicCnt = 3;
    m_CameraCapPicIndex = (int)clock();
}

void RobotSystemCtrl::checkAndEmitFixationLampAutoAdjustment()
{
    // 检查ControlFlow中是否有BIT8自动调节的角度更新
    if (ControlFlow::m_hasAutoAdjustment) {
        // 发射信号通知UI更新引导角度
        emit fixationLampAutoAdjusted(ControlFlow::m_autoAdjustedGuideAngleX, ControlFlow::m_autoAdjustedGuideAngleY);
        
        // 重置标志位，避免重复发射
        ControlFlow::m_hasAutoAdjustment = false;
        
        qDebug() << "BIT8 Auto-adjustment detected, guide angle updated to:" 
                 << ControlFlow::m_autoAdjustedGuideAngleX << ControlFlow::m_autoAdjustedGuideAngleY;
    }
}

// ==================== 奇异点监控 ====================

void RobotSystemCtrl::handleEmergencyStop(SingularityType type, const QString& message)
{
    // 立即停止机器人
    if (m_robotic) {
        // 调用HRIF_GrpStop停止机器人
        unsigned int boxID = 0;
        unsigned int rbtID = 0;  
        int result = HRIF_GrpStop(boxID, rbtID);
        
        if (result == 0) {
            showMsgInfo("检测到奇异点，机器人已紧急停止：" + message.toStdString());
        } else {
            showMsgInfo("机器人停止失败，错误代码: " + std::to_string(result));
        }
    }
    
    // 发送日志
    emit emergencyStopTriggered(type, message);
}

void RobotSystemCtrl::startSingularityMonitoring()
{
    if (m_singularityMonitor) {
        m_singularityMonitor->startMonitoring();
        m_hasLastJointData = false;  // 重置历史数据标志
        //showMsgInfo("奇异点监控已启动");
    }
}

void RobotSystemCtrl::stopSingularityMonitoring()
{
    if (m_singularityMonitor) {
        m_singularityMonitor->stopMonitoring();
        m_hasLastJointData = false;
        //showMsgInfo("奇异点监控已停止");
    }
}

void RobotSystemCtrl::checkSingularityStatus()
{
    if (!m_singularityMonitor || !m_singularityMonitor->isMonitoring()) {
        return;
    }
    
    double joint_angles[6] = {0};
    double joint_velocities[6] = {0};
    
    // 读取当前关节角度
    if (!m_robotic->ReadActPosJ(joint_angles)) {
        return; // 读取失败，跳过本次检测
    }
    
    // 计算关节速度（通过差分）
    auto current_time = std::chrono::steady_clock::now();
    
    if (m_hasLastJointData) {
        // 计算时间间隔（秒）
        auto time_diff = std::chrono::duration_cast<std::chrono::microseconds>(
            current_time - m_lastJointReadTime
        ).count() / 1000000.0;
        
        if (time_diff > 0.001) { // 大于1ms才计算速度
            // 计算各关节速度（度/秒）
            for (int i = 0; i < 6; ++i) {
                joint_velocities[i] = (joint_angles[i] - m_lastJointAngles[i]) / time_diff;
            }
        }
    }
    
    // 更新历史数据
    for (int i = 0; i < 6; ++i) {
        m_lastJointAngles[i] = joint_angles[i];
    }
    m_lastJointReadTime = current_time;
    m_hasLastJointData = true;
    
    // 执行奇异点检测
    m_singularityMonitor->performDetection(joint_angles, joint_velocities);
}