#include <winsock.h>
#include "robotic.h"
#include "HR_Pro.h"
#include "SettingInfo.h"
#include "HomoTransform.h"
#include "DynamicTargetAdjust.h"

//#include "qtimer.h"
//#include "QThread.h"
#include <iostream>
#include <string>
#include <process.h>
#include <chrono>
#include <thread>
#include <vector>
#include <algorithm>
#include "SettingInfo.h"

SOCKET sock8892;
struct sockaddr_in serv_addr;
// 等待运动完成，跟踪未关闭情况下是否执行完成需要通过HRIF_IsBlendingDone判断
#define WAITDONE \
    while (true)\
    {\
        bool bDone = false;\
        int nRet = HRIF_IsBlendingDone(0,0, bDone);\
        if (nRet != 0)\
        {\
            return ;\
        }\
        if (bDone)\
        {\
            break;\
        }\
        std::this_thread::sleep_for(std::chrono::milliseconds(20));\
    }\

#define WAIT_STANDBY \
    int nCurFSM = -1;\
    string strCurFSM = "";\
    for (int i = 0; i < 100; i++)\
    {\
        HRIF_ReadCurFSMFromCPS(0, 0, nCurFSM);\
        if (nCurFSM == 33) { break; }\
        std::this_thread::sleep_for(std::chrono::milliseconds(2));\
    }\
    if (nCurFSM!=33)\
    {\
        HRIF_GrpReset(0, 0);\
        HRIF_GrpEnable(0, 0);\
        for (int i = 0; i < 4000; i++)\
        {\
            HRIF_ReadCurFSMFromCPS(0, 0, nCurFSM);\
            if (nCurFSM == 33) { break; }\
            std::this_thread::sleep_for(std::chrono::milliseconds(2));\
        }\
        std::this_thread::sleep_for(std::chrono::milliseconds(10));\
    }\


int g_RobticMove = false;




Robotic::Robotic(const char* ip)
{
    this->ip = string(ip);
    // 加速度必须大于速度
    VelocityMax = 2000;
    AngleAccNormal = 26; // 100;
    AngleVelocityNormal = 25;// 100;

    SleepTime = 400; //millisecond 400
    back_distance = 100;


    SettingInfo* settingInfo = SettingInfo::GetInstance();

    VelocityNormal = settingInfo->VelocityNormal;
    AccNormal = settingInfo->AccNormal;
    VelocityPrecise = settingInfo->VelocityPrecise;
    AccPrecise = settingInfo->AccPrecise;
    AngleVelocityPrecise = settingInfo->AngleVelocityPrecise;
    AngleAccPrecise = settingInfo->AngleAccPrecise;

    step = VelocityNormal * SleepTime / 100;
    anglestep = AngleVelocityPrecise * SleepTime / 100;

    Theta1 = 90; //左相机朝向与支架夹角,角度制
    Theta2 = 112.50; //支架与工具坐标系x轴夹角，角度制，已确定精确值
    //X_c_o = -165.0; Y_c_o = -4.0; Z_c_o = -105.0; //OCT相机坐标系中左相机位置
    //X_t_o = 0.0; Y_t_o = 0.0; Z_t_o = 0.0; //OCT相机坐标系中TCP位置,这里的TCP为成像工具，而非机器人默认TCP

    //double dx = 0;
    //double dy = 59.2;
    //double dz = 167.5 + 45; //镜头距离加瞳孔距离
    //double theta = Theta2 / 180 * acos(-1);
    //// {-dz*sin(22.5)+dx*cos(22.5), -dz*cos(22.5)-dx*sin(22.5), dy, 90, 0 ,-22.5};
    //m_Tcp[0] = - dz * sin(theta) + dx * cos(theta);
    //m_Tcp[1] = - dz * cos(theta) - dx * sin(theta);
    //m_Tcp[2] = dy;
    //m_Tcp[3] = 90;
    //m_Tcp[4] = 0;
    //m_Tcp[5] = -Theta2;

    //cout << "m_Tcp: " << m_Tcp[0] << "," << m_Tcp[1] << "," << m_Tcp[2] << "," << m_Tcp[3] << "," << m_Tcp[4] << "," << m_Tcp[5] << endl;

    m_InitPosJData = NULL;
    // Enable();
     ////默认起来关闭IO输出
     //SetBoxCO(1, 0);

     //int nRet = HRIF_SetTCP(0, 0, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
     //cout << "SetTCP nRet: " << nRet << endl;
     //

     //if (getCurPosOn) { getCurPos(); }

}
/*
    double dx = 0;
    double dy = 59.2;
    double dz = 155.5 + 45; //镜头距离加瞳孔距离
*/
void Robotic::ResetTCP(double dx, double dy, double dz)
{
    double theta = Theta2 / 180 * acos(-1);
    std::string sTcpName = "TCP_1";
    // {-dz*sin(22.5)+dx*cos(22.5), -dz*cos(22.5)-dx*sin(22.5), dy, 90, 0 ,-22.5};
    m_Tcp[0] = -dz * sin(theta) + dx * cos(theta);
    m_Tcp[1] = -dz * cos(theta) - dx * sin(theta);
    m_Tcp[2] = dy;
    m_Tcp[3] = 90;
    m_Tcp[4] = 0;
    m_Tcp[5] = -Theta2;
    cout << "m_Tcp: " << m_Tcp[0] << "," << m_Tcp[1] << "," << m_Tcp[2] << "," << m_Tcp[3] << "," << m_Tcp[4] << "," << m_Tcp[5] << endl;
    int nRet = HRIF_ConfigTCP(0, 0, sTcpName, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
    cout << "SetTCP nRet: " << nRet << endl;
    if (getCurPosOn) { getCurPos(); }
}

bool Robotic::Enable()
{
    // const char* hostname = "192.168.1.106"; //"192.168.10.71";

    if (use8892Port)
    {
        sock8892 = socket(AF_INET, SOCK_STREAM, 0);
        memset(&serv_addr, 0, sizeof(serv_addr));  //每个字节都用0填充
        serv_addr.sin_family = AF_INET;  //使用IPv4地址
        serv_addr.sin_addr.s_addr = inet_addr(this->ip.c_str());  //具体的IP地址
        serv_addr.sin_port = htons(8892);  //端口
        if (SOCKET_ERROR == connect(sock8892, (struct sockaddr*)&serv_addr, sizeof(serv_addr)))
        {
            return false;
        }
    }
    // 定义控制器端口号
    unsigned short nPort = 10003;
    // 连接机器人服务器
    int nRet = HRIF_Connect(0, /*hostname*/ip.c_str(), nPort);

    // 定义需要读取的机器人状态变量
    int nMovingState = 0; int nEnableState = 0; int nErrorState = 0; int nErrorCode = 0;
    int nErrorAxis = 0; int nBreaking = 0; int nPause = 0; int nEmergencyStop = 0;
    int nSaftyGuard = 0; int nElectrify = 0; int nIsConnectToBox = 0; int nBlendingDone = 0; int nInPos = 0;

    double dOverride = 1.0;   //设置速度比
    // 读取状态
    nRet |= HRIF_ReadRobotState(0, 0, nMovingState, nEnableState,
        nErrorState, nErrorCode, nErrorAxis, nBreaking, nPause, nEmergencyStop,
        nSaftyGuard, nElectrify, nIsConnectToBox, nBlendingDone, nInPos);
    if (nElectrify == 0)
    {
        // 机器人上电
        nRet |= HRIF_Electrify(0);
        for (int i = 0; i < 100; i++)
        {
            nRet |= HRIF_ReadRobotState(0, 0, nMovingState, nEnableState,
                nErrorState, nErrorCode, nErrorAxis, nBreaking, nPause, nEmergencyStop,
                nSaftyGuard, nElectrify, nIsConnectToBox, nBlendingDone, nInPos);
            if (nElectrify == 0) { break; }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

    nRet |= HRIF_GrpReset(0, 0);
    // HR_RobotStartup();

    //nRet = HRIF_SetMaxPcsRange(0, 0, 1000, 1000, 1000, -600, -500, -1000, 0, 0, 0, 0, 0, 0);

    nRet |= HRIF_GrpEnable(0, 0);

    //调节速度百分比
    nRet |= HRIF_SetOverride(0, 0, dOverride);

    // 设置TCP
    nRet |= HRIF_SetTCP(0, 0, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
    Stop();

    //默认起来关闭IO输出
    SetBoxCO(1, 0);

    //nRet |= HRIF_SetTCP(0, 0, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
    //cout << "SetTCP nRet: " << nRet << endl;


    if (getCurPosOn) { getCurPos(); }
    return nRet;
}

int Robotic::Stop()
{
    return HRIF_GrpStop(0, 0);
}

int Robotic::SetBoxCO(int nBit, int state)
{
  //  return 0;
    return HRIF_SetBoxCO(0, nBit, state);
}

int  Robotic::ReadEndDI(int nBit, int& nVal)
{
    return HRIF_ReadEndDI(0, 0, nBit, nVal);
}

int Robotic::GrpReset()
{
    return HRIF_GrpReset(0, 0);
}

int Robotic::GrpEnable()
{
    return HRIF_GrpEnable(0, 0);
}

int Robotic::Electrify()
{
    return HRIF_Electrify(0);
}

int Robotic::ConnectToBox()
{
    return HRIF_Connect2Box(0);
}

int Robotic::ConnectToController()
{
    return HRIF_Connect2Controller(0);
}

bool Robotic::IsConnected()
{
    return HRIF_IsConnected(0);
}

int Robotic::InitializeAfterConnect()
{
    int ret = 0;
    ret |= HRIF_Connect2Box(0);
    ret |= HRIF_Connect2Controller(0);
    // 重连后尝试复位（不强制上电/使能，交由外部状态机判断）
    ret |= HRIF_GrpReset(0, 0);
    return ret;
}

int Robotic::PowerOn()
{
    // 仅上电封装
    return HRIF_Electrify(0);
}


bool Robotic::IsBlendingDone()
{
    bool bDone;
    int nRet = HRIF_IsBlendingDone(0, 0, bDone);
    if (nRet != 0)
    {
        return true;
    }
    if (bDone)
    {
        return true;
    }
    else
    {
        return false;
    }
}
int Robotic::Disable()
{
    return HRIF_GrpDisable(0, 0);
}
void Robotic::InitPosJData(double*& data)
{
    m_InitPosJData = data;
}
void Robotic::MoveRelL(int axisID, int dir, bool isBase)
{
    Move(axisID, dir, 0, true, isBase);
}
unsigned __stdcall SendRoboticLongMoveEvent(void* param)
{
    g_RobticMove = true;
    while (g_RobticMove)
    {
        HRIF_LongMoveEvent(0, 0);
        //QThread::msleep(400);
        //Sleep(400);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
    return 0;
}
struct LongMoveEventTcpParam {
    Robotic* m_robotic;
    int nAxisID;
    int nDirection;
};
unsigned __stdcall SendRoboticLongMoveEventTcp(void* param)
{
    LongMoveEventTcpParam* par = (LongMoveEventTcpParam*)param;
    Robotic* m_robotic = par->m_robotic;
    int nAxisID = par->nAxisID;
    cout << "nAxisID      " << nAxisID << endl;
    int nDirection = par->nDirection;
    g_RobticMove = true;
    int move_num = 0;
    //double veclocity = m_robotic->VelocityNormal;
    //double anglevelocity = m_robotic->AngleVelocityPrecise;
    double sleeptime = m_robotic->SleepTime / 100;
    //double step = m_robotic->step;
    //double anglestep = m_robotic->anglestep;

    std::vector<double> posRel(6, 0); //posRel[0] X;posRel[1] Y;posRel[2] Z

    //问题出在长按过程中获取的目标位置会突然发生改变，如原本为posRel设定为0,400,0,1,1，突然自动更改为400，0，0，0，1
    //增长延时时间后出现概率减小，但仍有概率出现此问题
    //上午相对运动代码的位置找错了，相对运动时isBase为True，isLongMove为false,直接调用接口函数 HRIF_MoveRelL 运动到指定位置，没有用连续运动的方法运动
    double dir[6][2][6] = {
      {
          {-m_robotic->step, 0, 0, 0, 0, 0},
          {m_robotic->step, 0, 0, 0, 0, 0}
      },
      {
          {0, -m_robotic->step, 0, 0, 0, 0},
          {0, m_robotic->step, 0, 0, 0, 0}
      },
      {
          {0, 0, -m_robotic->step, 0, 0, 0},
          {0, 0, m_robotic->step, 0, 0, 0}
      },
      {
          {0, 0, 0, -m_robotic->anglestep, 0, 0},
          {0, 0, 0, m_robotic->anglestep, 0, 0}
      },
      {
          {0, 0, 0, 0, -m_robotic->anglestep, 0},
          {0, 0, 0, 0, m_robotic->anglestep, 0}
      },
      {
          {0, 0, 0, 0, 0, -m_robotic->anglestep},
          {0, 0, 0, 0, 0, m_robotic->anglestep}
      }
    };
    posRel[0] = dir[nAxisID][nDirection][0];
    posRel[1] = dir[nAxisID][nDirection][1];
    posRel[2] = dir[nAxisID][nDirection][2];
    posRel[3] = dir[nAxisID][nDirection][3];
    posRel[4] = dir[nAxisID][nDirection][4];
    posRel[5] = dir[nAxisID][nDirection][5];
    // std::cout << "11111 info: " << dir[nAxisID][nDirection][0] << "," << dir[nAxisID][nDirection][1] << "," << dir[nAxisID][nDirection][2] << endl;

    while (g_RobticMove)
    {
        // std::cout << i << std::endl;
        m_robotic->m_dynamicTargetAdj->GetCurPoint();
        if (m_robotic->m_dynamicTargetAdj->ChangeTarget(posRel, 0) == 0)
        {
            // std::cout << "333info: " << posRel[0] << "," << posRel[1] << "," << posRel[2] << "," << nAxisID << "," << nDirection << std::endl;
            m_robotic->m_dynamicTargetAdj->StartSendPath();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(m_robotic->SleepTime));
        //   //std::this_thread::sleep_for(std::chrono::milliseconds(10000));
    }
    // double dir[6][2][6] = {
    //     {
    //         {-m_robotic->step, 0, 0, 0, 0, 0},
    //         {m_robotic->step, 0, 0, 0, 0, 0}
    //     },
    //     {
    //         {0, -m_robotic->step, 0, 0, 0, 0},
    //         {0, m_robotic->step, 0, 0, 0, 0}
    //     },
    //     {
    //         {0, 0, -m_robotic->step, 0, 0, 0},
    //         {0, 0, m_robotic->step, 0, 0, 0}
    //     },
    //     {
    //         {0, 0, 0, -m_robotic->anglestep, 0, 0},
    //         {0, 0, 0, m_robotic->anglestep, 0, 0}
    //     },
    //     {
    //         {0, 0, 0, 0, -m_robotic->anglestep, 0},
    //         {0, 0, 0, 0, m_robotic->anglestep, 0}
    //     },
    //     {
    //         {0, 0, 0, 0, 0, -m_robotic->anglestep},
    //         {0, 0, 0, 0, 0, m_robotic->anglestep}
    //     }
    // };

    // posRel[0] = dir[nAxisID][nDirection][0];
    // posRel[1] = dir[nAxisID][nDirection][1];
    // posRel[2] = dir[nAxisID][nDirection][2];
    // posRel[3] = dir[nAxisID][nDirection][3];
    // posRel[4] = dir[nAxisID][nDirection][4];
    // posRel[5] = dir[nAxisID][nDirection][5];
    // std::cout << posRel[0] << "," << posRel[1] << "," << posRel[2] << "," << nAxisID << "," << nDirection << std::endl;
    // // std::cout << i << std::endl;
    // m_robotic->m_dynamicTargetAdj->GetCurPoint();

    // if (m_robotic->m_dynamicTargetAdj->ChangeTarget(posRel, 0) == 0)
    // {
    //     m_robotic->m_dynamicTargetAdj->StartSendPath();
    //     // double pos[6];
    //     // m_robotic->ReadActPos(pos, false);
    //     // SpacePoint cur111(pos);
    //     // cur111.printf("cur point: ");
    // }
    //// std::this_thread::sleep_for(std::chrono::milliseconds(m_robotic->SleepTime));
    // std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    // move_num++;
    // cout << "move_num:" << move_num << endl;
    // if (move_num > 1)
    // {
    //     g_RobticMove = false;
    //     m_robotic->m_dynamicTargetAdj->StopServo(1);

    // }
    return 0;
}
void Robotic::Move(int nAxisID, int nDirection, double dDistance, bool isLong, bool isBase)
{
    WAIT_STANDBY;
    int nRet = 0;
    std::vector<double> pushPos;
    // 定义转换结果
    double dTargetX = 0; double dTargetY = 0; double dTargetZ = 0;
    double dTargetRX = 0; double dTargetRY = 0; double dTargetRZ = 0;
    if (isBase)
    {
        nRet |= HRIF_SetUCS(0, 0, 0, 0, 0, 0, 0, 0);
    }
    else
    {
        if (!getCurPosOn)
        {
            nRet |= HRIF_ReadActJointPos(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5]);
        }


        nRet |= HRIF_GetForwardKin(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5],
            m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5],
            0, 0, 0, 0, 0, 0,
            //dJ1, dJ2, dJ3, dJ4, dJ5, dJ6,
            dTargetX, dTargetY, dTargetZ, dTargetRX, dTargetRY, dTargetRZ);

        nRet |= HRIF_SetUCS(0, 0, dTargetX, dTargetY, dTargetZ, dTargetRX, dTargetRY, dTargetRZ);
    }

    nRet = HRIF_SetLinearMaxVel(0, 0, VelocityNormal);
    nRet = HRIF_SetLinearMaxAcc(0, 0, AccNormal);
    nRet = HRIF_SetOverride(0, 0, 1);
    if (isLong)
    {
        //需要外部UI任务300ms定时调用SendLongMoveEvent发送运动消息，如果没有发送，运动停止
        // 避免UI阻塞，长时间没有调用停止运动命令
        //_beginthreadex(NULL, 0, SendRoboticLongMoveEvent, NULL, 0, NULL);
        string sTcpNameSelf = "TCP_1";
        nRet = HRIF_ConfigTCP(0, 0, sTcpNameSelf, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
        HRIF_LongJogL(0, 0, nAxisID, nDirection, 1);
    }
    else
    {
        int nToolMotion;
        if (isBase)
        {
            nToolMotion = 0;
        }
        else
        {
            nToolMotion = 1;
        }
        //空间相对运动
        nRet = HRIF_MoveRelL(0, 0, nAxisID, nDirection, dDistance, nToolMotion);
    }
}
int Robotic::SendLongMoveEvent()
{
    return HRIF_LongMoveEvent(0, 0);
}
int Robotic::StartTracking(double P, double I, double D)
{
    int nRet = HRIF_SetTCP(0, 0, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
    // 设置最大跟随速度
    nRet |= HRIF_SetPoseTrackingMaxMotionLimit(0, 0, VelocityPrecise, AngleVelocityPrecise);
    // 超时时间
    double dTime = 30;
    // 设置位置跟踪超时停止时间
    nRet |= HRIF_SetPoseTrackingStopTimeOut(0, 0, 5);
    // 设置 PID 参数, 待测
    double dPosPID1 = P; double dPosPID2 = I; double dPosPID3 = D; //5, 0.1, 0
    double dOriPID1 = P; double dOriPID2 = I; double dOriPID3 = D;
    nRet |= HRIF_SetPoseTrackingPIDParams(0, 0, dPosPID1, dPosPID2, dPosPID3, dOriPID1, dOriPID2, dOriPID3);
    // 预设目标相对当前TCP位置
    nRet |= HRIF_SetPoseTrackingTargetPos(0, 0, 0, 0, 0, 0, 0, 0);
    cout << m_Tcp[0] << "," << m_Tcp[1] << "," << m_Tcp[2] << "," << m_Tcp[3] << "," << m_Tcp[4] << "," << m_Tcp[5] << endl;
    // 开启tracking状态 1开启，0关闭
    nRet |= HRIF_SetPoseTrackingState(0, 0, 1);
    return nRet;
}

int Robotic::TrackingUpdate(std::vector<double> targetRel)
{

    int nRet = HRIF_SetUpdateTrackingPose(0, 0, targetRel[0], targetRel[1], targetRel[2], targetRel[3], targetRel[4], targetRel[5]);
    return nRet;
}

ROBOTICAPIDLL int Robotic::TrackingUpdate(double targetRel[6])
{
    int nRet = HRIF_SetUpdateTrackingPose(0, 0, targetRel[0], targetRel[1], targetRel[2], targetRel[3], targetRel[4], targetRel[5]);
    return nRet;
}

int Robotic::StopTracking()
{
    // 开启tracking状态 1开启，0关闭
    int nRet = HRIF_SetPoseTrackingState(0, 0, 0);
    return nRet;
}

bool Robotic::StartServo(double servoTime, double lookaheadTime)
{
    if (use8892Port)
    {
        char data[500];
        sprintf_s(data, 500, "StartServo,0,%f,%f,;", servoTime, lookaheadTime);
        int nre = send(sock8892, data, strlen(data), 0);
        return true;
    }
    int nRet = 0;
    { WAIT_STANDBY }
    //int nRet = HRIF_InitServoEsJ(0, 0);
    //std::this_thread::sleep_for(std::chrono::milliseconds(200));
    /*{ WAIT_STANDBY }*/
    nRet |= HRIF_StartServo(0, 0, servoTime, lookaheadTime);
    //延时必须要，如果没有延时，大概率后面的push点会报错 PushServoP
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    std::cout << "HRIF_StartServo nret:" << nRet << std::endl;
    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

int Robotic::PushServoP(std::vector<double> pushPos, bool isConvertJoint)
{
    int nRet;
    // 空间目标位置
    //vector<double> dCoord = { 0,0,0,0,0,0 };
    // 定义工具坐标变量
    std::vector<double> dTcp = { 0,0,0,0,0,0 };
    if (!isDefaultTcp)
    {
        dTcp[0] = m_Tcp[0];
        dTcp[1] = m_Tcp[1];
        dTcp[2] = m_Tcp[2];
        dTcp[3] = m_Tcp[3];
        dTcp[4] = m_Tcp[4];
        dTcp[5] = m_Tcp[5];
    }
    // 定义用户坐标变量
    std::vector<double> dUcs = { 0,0,0,0,0,0 };
    if (!isConvertJoint)
    {
        // 在线空间位置命令控制
        nRet = HRIF_PushServoP(0, 0, pushPos, dUcs, dTcp);
    }
    else
    {
        // std::cout << "GetInverseKin begin: " << clock() << std::endl;
         // 定义参考关节位置变量
        double dJ1 = 90; double dJ2 = 0; double dJ3 = 60;
        double dJ4 = 0; double dJ5 = 100; double dJ6 = 0;
        // 定义转换结果
        double dTargetJ1 = 0; double dTargetJ2 = 0; double dTargetJ3 = 0;
        double dTargetJ4 = 0; double dTargetJ5 = 0; double dTargetJ6 = 0;
        // 求逆解
        nRet = HRIF_GetInverseKin(0, 0, pushPos[0], pushPos[1], pushPos[2], pushPos[3], pushPos[4], pushPos[5],
            dTcp[0], dTcp[1], dTcp[2], dTcp[3], dTcp[4], dTcp[5],
            dUcs[0], dUcs[1], dUcs[2], dUcs[3], dUcs[4], dUcs[5],
            //dJ1, dJ2, dJ3, dJ4, dJ5, dJ6,
            m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5],
            dTargetJ1, dTargetJ2, dTargetJ3, dTargetJ4, dTargetJ5, dTargetJ6);
        // std::cout << "GetInverseKin end: " << clock() << std::endl;
        // nRet |= HRIF_PushServoJ(0, 0, dTargetJ1, dTargetJ2, dTargetJ3, dTargetJ4, dTargetJ5, dTargetJ6);
        if (use8892Port)
        {
            char data[500];
            sprintf_s(data, 500, "PushServoJ,0,%f,%f,%f,%f,%f,%f,;", dTargetJ1, dTargetJ2, dTargetJ3, dTargetJ4, dTargetJ5, dTargetJ6);
            int nre = send(sock8892, data, strlen(data), 0);
        }
        else
        {
            nRet |= HRIF_PushServoJ(0, 0, dTargetJ1, dTargetJ2, dTargetJ3, dTargetJ4, dTargetJ5, dTargetJ6);
        }
        // std::cout << "PushServoJ begin: " << clock() << std::endl;
    }

    return nRet;
    //std::cout << isDefaultTcp <<","<< dTcp[0] << dTcp[1] << dTcp[2] << endl;
}

int Robotic::PushServoJ(std::vector<double> pushPosJ)
{
    // 目标关节位置
    double dJ1 = pushPosJ[0]; double dJ2 = pushPosJ[1]; double dJ3 = pushPosJ[2];
    double dJ4 = pushPosJ[3]; double dJ5 = pushPosJ[4]; double dJ6 = pushPosJ[5];
    // 在线关节位置命令控制
    int nRet = HRIF_PushServoJ(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6);
    return nRet;
}

int Robotic::SetFreeDriverState(bool state)
{
    if (state)
    {
        return  HRIF_GrpOpenFreeDriver(0, 0);
    }
    else
    {
        return HRIF_GrpCloseFreeDriver(0, 0);
    }
}

void Robotic::SetFreeDriver()
{
    HRIF_EnableEndBTN(0, 0, 1);
}

int Robotic::SetOverride(double dOverride)
{
    // 限制速度比在合理范围内 (0.01-1.00)
    if (dOverride < 0.01) dOverride = 0.01;
    if (dOverride > 1.00) dOverride = 1.00;

    int nRet = HRIF_SetOverride(0, 0, dOverride);
    if (nRet == 0)
    {
        std::cout << "设置速度比成功: " << dOverride << endl;
    }
    else
    {
        std::cout << "设置速度比失败, 错误码: " << nRet << endl;
    }
    return nRet;
}

int Robotic::ReadOverride(double& dOverride)
{
    int nRet = HRIF_ReadOverride(0, 0, dOverride);
    if (nRet == 0)
    {
        std::cout << "读取速度比成功: " << dOverride << endl;
    }
    else
    {
        std::cout << "读取速度比失败, 错误码: " << nRet << endl;
    }
    return nRet;
}

void Robotic::WayPointRel(double dTarget_1, double dTarget_2, double dTarget_3,
    double dTarget_4, double dTarget_5, double dTarget_6, int nrelMoveType, int IsSlowMode)
{
    long beg = clock();

    if (dTarget_1 == -std::numeric_limits<double>::infinity() || dTarget_1 == std::numeric_limits<double>::infinity()
        || dTarget_2 == -std::numeric_limits<double>::infinity() || dTarget_2 == std::numeric_limits<double>::infinity()
        || dTarget_3 == -std::numeric_limits<double>::infinity() || dTarget_3 == std::numeric_limits<double>::infinity()
        )
    {
        return;
    }
    //定义运动类型
    int nType = 1; //0：关节相对运动   1：直线相对运动
    // 定义是否使用点位列表的点位
    int nPointList = 0;
    // 定义空间目标位置
    double dPos_X = 0; double dPos_Y = 0; double dPos_Z = 0;
    double dPos_Rx = -90; double dPos_Ry = 0; double dPos_Rz = 0;
    // 定义关节目标位置
    double dPos_J1 = 0; double dPos_J2 = 0; double dPos_J3 = 90;
    double dPos_J4 = 0; double dPos_J5 = 90; double dPos_J6 = 0;
    // 定义相对运动类型
    //int nrelMoveType = ui.editWayPointRelType->text().toDouble(); //0; //0：绝对值       1：叠加值
    // 定义各轴\各方向是否运动
    int nAxisMask_1 = 1; int nAxisMask_2 = 1; int nAxisMask_3 = 1;
    int nAxisMask_4 = 1; int nAxisMask_5 = 1; int nAxisMask_6 = 1;

    // 定义运动距离
    //double dTarget_1 = ui.editX->text().toDouble();
    //double dTarget_2 = ui.editY->text().toDouble();
    //double dTarget_3 = ui.editZ->text().toDouble();
    //double dTarget_4 = 0; double dTarget_5 = 0; double dTarget_6 = 0;

    // 定义工具坐标变量
    string sTcpName = "TCP";
    //if (!isDefaultTcp)
    //{
    //    sTcpName = "TCP_1";
    //}
    // 定义用户坐标变量
    string sUcsName = "Base";
    // 定义运动速度
    double dVelocity = VelocityNormal;
    // 定义运动加速度
    double dAcc = AccNormal;

    if (IsSlowMode == 1)
    {
        dVelocity = VelocityPrecise;
        dAcc = AccPrecise;
    }

    // 定义过渡半径
    double dRadius = 50;
    // 定义是否使用关节角度
    int nIsUseJoint = 1;
    // 定义是否使用检测 DI 停止
    int nIsSeek = 0;
    // 定义检测的 DI 索引
    int nIOBit = 0;
    // 定义检测的 DI 状态
    int nIOState = 0;
    // 定义路点 ID 
    string strCmdID = "10";
    // 路点相对运动
    WAIT_STANDBY;
    int nRet = HRIF_WayPointRel(0, 0, nType, nPointList, dPos_X, dPos_Y, dPos_Z, dPos_Rx, dPos_Ry, dPos_Rz,
        dPos_J1, dPos_J2, dPos_J3, dPos_J4, dPos_J5, dPos_J6, nrelMoveType, nAxisMask_1, nAxisMask_2, nAxisMask_3, nAxisMask_4, nAxisMask_5, nAxisMask_6,
        dTarget_1, dTarget_2, dTarget_3, dTarget_4, dTarget_5, dTarget_6, sTcpName,
        sUcsName, dVelocity, dAcc, dRadius, nIsUseJoint, nIsSeek, nIOBit, nIOState, strCmdID);
    if (nRet != 0)
    {
        return;
    }
    WAITDONE;

    long end = clock();
    std::cout << "HRIF_WayPointRel :" << "  " << end - beg << "ms" << endl;
}

void Robotic::WayPointRelNoWait(double dTarget_1, double dTarget_2, double dTarget_3,
    double dTarget_4, double dTarget_5, double dTarget_6, int nrelMoveType, int IsSlowMode)
{
    long beg = clock();

    if (dTarget_1 == -std::numeric_limits<double>::infinity() || dTarget_1 == std::numeric_limits<double>::infinity()
        || dTarget_2 == -std::numeric_limits<double>::infinity() || dTarget_2 == std::numeric_limits<double>::infinity()
        || dTarget_3 == -std::numeric_limits<double>::infinity() || dTarget_3 == std::numeric_limits<double>::infinity()
        )
    {
        return;
    }
    // 定义运动类型
    int nType = 1; //0：关节相对运动   1：直线相对运动
    // 定义是否使用点位列表的点位
    int nPointList = 0;
    // 定义空间目标位置
    double dPos_X = 0; double dPos_Y = 0; double dPos_Z = 0;
    double dPos_Rx = -90; double dPos_Ry = 0; double dPos_Rz = 0;
    // 定义关节目标位置
    double dPos_J1 = 0; double dPos_J2 = 0; double dPos_J3 = 90;
    double dPos_J4 = 0; double dPos_J5 = 90; double dPos_J6 = 0;
    // 定义相对运动类型
    //int nrelMoveType = ui.editWayPointRelType->text().toDouble(); //0：绝对值       1：叠加值
    // 定义各轴\各方向是否运动
    int nAxisMask_1 = 1; int nAxisMask_2 = 1; int nAxisMask_3 = 1;
    int nAxisMask_4 = 1; int nAxisMask_5 = 1; int nAxisMask_6 = 1;

    // 定义运动距离
    //double dTarget_1 = ui.editX->text().toDouble();
    //double dTarget_2 = ui.editY->text().toDouble();
    //double dTarget_3 = ui.editZ->text().toDouble();
    //double dTarget_4 = 180; double dTarget_5 = 0; double dTarget_6 = -22.50;

    // 定义工具坐标变量
    string sTcpName = "TCP";
    // 定义用户坐标变量
    string sUcsName = "Base";
    // 定义运动速度
    double dVelocity = VelocityNormal;
    // 定义运动加速度
    double dAcc = AccNormal;

    if (IsSlowMode == 1)
    {
        dVelocity = VelocityPrecise;
        dAcc = AccPrecise;
    }

    // 定义过渡半径
    double dRadius = 50;
    // 定义是否使用关节角度
    int nIsUseJoint = 1;
    // 定义是否使用检测 DI 停止
    int nIsSeek = 0;
    // 定义检测的 DI 索引
    int nIOBit = 0;
    // 定义检测的 DI 状态
    int nIOState = 0;
    // 定义路点 ID 
    string strCmdID = "10";
    // 路点相对运动

    bool bDone = false;
    int nRetDone = HRIF_IsBlendingDone(0, 0, bDone);
    if (nRetDone != 0) { int nRetStop = HRIF_GrpStop(0, 0); }

    int nRet = HRIF_WayPointRel(0, 0, nType, nPointList, dPos_X, dPos_Y, dPos_Z, dPos_Rx, dPos_Ry, dPos_Rz,
        dPos_J1, dPos_J2, dPos_J3, dPos_J4, dPos_J5, dPos_J6, nrelMoveType, nAxisMask_1, nAxisMask_2, nAxisMask_3, nAxisMask_4, nAxisMask_5, nAxisMask_6,
        dTarget_1, dTarget_2, dTarget_3, dTarget_4, dTarget_5, dTarget_6, sTcpName,
        sUcsName, dVelocity, dAcc, dRadius, nIsUseJoint, nIsSeek, nIOBit, nIOState, strCmdID);
    if (nRet != 0)
    {
        return;
    }
    //WAITDONE;

    long end = clock();
    std::cout << "HRIF_WayPointRelNoWait :" << "  " << end - beg << "ms" << endl;
}

void Robotic::Rotate(double dJ6, double distance, int IsSlowMode)
{
    long beg = clock();
    double J6rad = dJ6 / 180 * acos(-1);

    //定义运动类型
    int nType = 1; //0：关节相对运动   1：直线相对运动
    // 定义是否使用点位列表的点位
    int nPointList = 0;
    // 定义空间目标位置
    double dPos_X = 0; double dPos_Y = 0; double dPos_Z = 0;
    double dPos_Rx = 0; double dPos_Ry = 0; double dPos_Rz = 0;
    // 定义关节目标位置
    double dPos_J1 = 0; double dPos_J2 = 0; double dPos_J3 = 0;
    double dPos_J4 = 0; double dPos_J5 = 0; double dPos_J6 = 0;
    // 定义相对运动类型
    int nrelMoveType = 1; //0：绝对值    1：叠加值
    // 定义各轴\各方向是否运动
    int nAxisMask_1 = 1; int nAxisMask_2 = 1; int nAxisMask_3 = 1;
    int nAxisMask_4 = 1; int nAxisMask_5 = 1; int nAxisMask_6 = 1;
    // 定义运动距离    
    double dTarget_1 = distance * sin(J6rad) * cos(J6rad);
    double dTarget_2 = distance * sin(J6rad) * sin(J6rad);
    double dTarget_3 = 0;
    double dTarget_4 = 0; double dTarget_5 = 0; double dTarget_6 = dJ6;
    // 定义工具坐标变量
    string sTcpName = "TCP";
    // 定义用户坐标变量
    string sUcsName = "Base";
    // 定义运动速度
    double dVelocity = VelocityNormal;
    // 定义运动加速度
    double dAcc = AccNormal;

    //if (IsSlowMode == 1)
    //{
    //    dVelocity = 10;
    //    dAcc = 10;
    //}

    // 定义过渡半径
    double dRadius = 50;
    // 定义是否使用关节角度
    int nIsUseJoint = 1;
    // 定义是否使用检测 DI 停止
    int nIsSeek = 0;
    // 定义检测的 DI 索引
    int nIOBit = 0;
    // 定义检测的 DI 状态
    int nIOState = 0;
    // 定义路点 ID 
    string strCmdID = "0";
    // 路点相对运动
    WAIT_STANDBY;
    int nRet = HRIF_WayPointRel(0, 0, nType, nPointList, dPos_X, dPos_Y, dPos_Z, dPos_Rx, dPos_Ry, dPos_Rz,
        dPos_J1, dPos_J2, dPos_J3, dPos_J4, dPos_J5, dPos_J6, nrelMoveType, nAxisMask_1, nAxisMask_2, nAxisMask_3, nAxisMask_4, nAxisMask_5, nAxisMask_6, dTarget_1, dTarget_2, dTarget_3, dTarget_4, dTarget_5, dTarget_6, sTcpName,
        sUcsName, dVelocity, dAcc, dRadius, nIsUseJoint, nIsSeek, nIOBit, nIOState, strCmdID);
    if (nRet != 0)
    {
        return;
    }
    WAITDONE;

    long end = clock();
    std::cout << "Rotate  :" << "  " << end - beg << "ms" << endl;
}

void Robotic::StopLongMove(int axisID, int dir, bool isBase)
{
    g_RobticMove = false;
    HRIF_LongJogL(0, 0, axisID, dir, 0);
}

void Robotic::InitPos()
{
    //double listData[] = { 0, 400, 600, 180.000, 0, -67.5 };
    // QStringList  listData = QString("-10, 300, 500, -180.000, -0, -73").split(",");
    // if (listData.count() != 6) return;

    // 定义空间目标位置
    double dX = m_InitPosJData[0]; double dY = m_InitPosJData[1];; double dZ = m_InitPosJData[2];
    double dRx = m_InitPosJData[3]; double dRy = m_InitPosJData[4]; double dRz = m_InitPosJData[5];
    // 定义关节目标位置
    double dTargetJ1 = m_InitPosJData[0]; double dTargetJ2 = m_InitPosJData[1];
    double dTargetJ3 = m_InitPosJData[2]; double dTargetJ4 = m_InitPosJData[3];
    double dTargetJ5 = m_InitPosJData[4]; double dTargetJ6 = m_InitPosJData[5];

    //逆解后进行运动（建议尽可能使用waypoint接口而不是使用waypointRel）
    // 定义运动类型
    int nMoveType = 0;//0：关节运动  1：直线运动
    // 定义工具坐标变量
    string sTcpName = "TCP";
    // 定义用户坐标变量
    string sUcsName = "Base";
    // 定义运动速度
    double dVelocity = AngleVelocityNormal;
    // 定义运动加速度
    double dAcc = AngleAccNormal;
    // 定义过渡半径
    double dRadius = 10;
    // 定义是否使用关节角度
    int nIsUseJoint = 1;
    // 定义是否使用检测 DI 停止
    int nIsSeek = 0;
    // 定义检测的 DI 索引
    int nIOBit = 0;
    // 定义检测的 DI 状态
    int nIOState = 0;
    // 定义路点 ID 
    string strCmdID = "0";
    // 执行路点运动

    //等待状态就绪
    WAIT_STANDBY;

    int nRet = HRIF_WayPoint(0, 0, nMoveType, dX, dY, dZ, dRx, dRy, dRz, dTargetJ1, dTargetJ2, dTargetJ3, dTargetJ4, dTargetJ5, dTargetJ6,
        sTcpName, sUcsName, dVelocity, dAcc, dRadius, nIsUseJoint, nIsSeek, nIOBit, nIOState, strCmdID);
    std::cout << "CurFSM: " << nCurFSM << ";  InitPos HRIF_WayPoint: " << nRet << std::endl;
    //WAITDONE;
}

int Robotic::InitPos(double pos[])
{
    //double listData[] = { 0, 400, 600, 180.000, 0, -67.5 };
// QStringList  listData = QString("-10, 300, 500, -180.000, -0, -73").split(",");
// if (listData.count() != 6) return;

// 定义空间目标位置
    double dX = pos[0]; double dY = pos[1];; double dZ = pos[2];
    double dRx = pos[3]; double dRy = pos[4]; double dRz = pos[5];
    // 定义关节目标位置
    double dTargetJ1 = pos[0]; double dTargetJ2 = pos[1];
    double dTargetJ3 = pos[2]; double dTargetJ4 = pos[3];
    double dTargetJ5 = pos[4]; double dTargetJ6 = pos[5];

    //逆解后进行运动（建议尽可能使用waypoint接口而不是使用waypointRel）
    // 定义运动类型
    int nMoveType = 0;//0：关节运动  1：直线运动
    // 定义工具坐标变量
    string sTcpName = "TCP";
    // 定义用户坐标变量
    string sUcsName = "Base";
    // 定义运动速度
    double dVelocity = AngleVelocityNormal;
    // 定义运动加速度
    double dAcc = AngleAccNormal;
    // 定义过渡半径
    double dRadius = 10;
    // 定义是否使用关节角度
    int nIsUseJoint = 1;
    // 定义是否使用检测 DI 停止
    int nIsSeek = 0;
    // 定义检测的 DI 索引
    int nIOBit = 0;
    // 定义检测的 DI 状态
    int nIOState = 0;
    // 定义路点 ID 
    string strCmdID = "0";
    // 执行路点运动
    std::string sTcpNameSelf = "TCP_1";
    //等待状态就绪
    WAIT_STANDBY;

    int nRet = HRIF_WayPoint(0, 0, nMoveType, dX, dY, dZ, dRx, dRy, dRz, dTargetJ1, dTargetJ2, dTargetJ3, dTargetJ4, dTargetJ5, dTargetJ6,
        sTcpName, sUcsName, dVelocity, dAcc, dRadius, nIsUseJoint, nIsSeek, nIOBit, nIOState, strCmdID);
    std::cout << "CurFSM: " << nCurFSM << ";  InitPos HRIF_WayPoint: " << nRet << std::endl;
    std::this_thread::sleep_for(100ms);
    nRet = HRIF_ConfigTCP(0, 0, sTcpNameSelf, m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5]);
    cout << "SetTCP nRet: " << nRet << endl;
    return nRet;
}
//在当前位置的基础上在z轴方向后退一些
void Robotic::BackPos()
{
    WAIT_STANDBY;
    int nRet;
    double dTargetX, dTargetY, dTargetZ, dTargetRX, dTargetRY, dTargetRZ;
    if (!getCurPosOn)
    {
        nRet |= HRIF_ReadActJointPos(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5]);
    }
    nRet |= HRIF_GetForwardKin(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5],
        m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5],
        0, 0, 0, 0, 0, 0,
        //dJ1, dJ2, dJ3, dJ4, dJ5, dJ6,
        dTargetX, dTargetY, dTargetZ, dTargetRX, dTargetRY, dTargetRZ);

    nRet |= HRIF_SetUCS(0, 0, dTargetX, dTargetY, dTargetZ, dTargetRX, dTargetRY, dTargetRZ);
    nRet |= HRIF_MoveRelL(0, 0, 2, 0, back_distance, 1);
    std::cout << "CurFSM: " << nCurFSM << ";  InitPos HRIF_WayPoint: " << nRet << std::endl;
}


bool Robotic::getCurPos()
{
    int nRet;
    m_getPosTime = clock();
    nRet = HRIF_ReadActJointPos(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5]);
    nRet |= HRIF_GetForwardKin(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5],
        m_Tcp[0], m_Tcp[1], m_Tcp[2], m_Tcp[3], m_Tcp[4], m_Tcp[5], 0, 0, 0, 0, 0, 0,
        m_curPosP[0], m_curPosP[1], m_curPosP[2], m_curPosP[3], m_curPosP[4], m_curPosP[5]);

    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool Robotic::ReadActPos(double& dX, double& dY, double& dZ,
    double& dRx, double& dRy, double& dRz, bool readTool, bool defaultUCS)
{
    //std::cout << "ReadActPos begin :   " << clock() << std::endl;
    //// 定义空间位置变量   迪卡尔坐标
    //double dX = 0; double dY = 0; double dZ = 0;
    //double dRx = 0; double dRy = 0; double dRz = 0;
    // 定义关节位置变量
    double dJ1 = 0; double dJ2 = 0; double dJ3 = 0;
    double dJ4 = 0; double dJ5 = 0; double dJ6 = 0;
    // 定义工具坐标变量
    double dTcp_X = 0; double dTcp_Y = 0; double dTcp_Z = 0;
    double dTcp_Rx = 0; double dTcp_Ry = 0; double dTcp_Rz = 0;
    // 定义用户坐标变量
    double dUcs_X = 0; double dUcs_Y = 0; double dUcs_Z = 0;
    double dUcs_Rx = 0; double dUcs_Ry = 0; double dUcs_Rz = 0;
    if (!defaultUCS)
    {
        dUcs_X = m_myUCS[0];
        dUcs_Y = m_myUCS[1];
        dUcs_Z = m_myUCS[2];
        dUcs_Rx = m_myUCS[3];
        dUcs_Ry = m_myUCS[4];
        dUcs_Rz = m_myUCS[5];
    }

    long beg = clock();
    int nRet;
    // 读取当前实际位置信息
    if (readTool || isDefaultTcp)
    {
        nRet = HRIF_ReadActPos(0, 0, dX, dY, dZ, dRx, dRy, dRz, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6, dTcp_X, dTcp_Y,
            dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz, dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz);
    }
    else
    {
        if (getCurPosOn)
        {
            dX = m_curPosP[0];
            dY = m_curPosP[1];
            dZ = m_curPosP[2];
            dRx = m_curPosP[3];
            dRy = m_curPosP[4];
            dRz = m_curPosP[5];
        }
        else
        {
            // 定义工具坐标变量
            dTcp_X = m_Tcp[0]; dTcp_Y = m_Tcp[1]; dTcp_Z = m_Tcp[2];
            dTcp_Rx = m_Tcp[3]; dTcp_Ry = m_Tcp[4]; dTcp_Rz = m_Tcp[5];
            nRet = HRIF_ReadActJointPos(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5]);
            nRet = HRIF_GetForwardKin(0, 0, m_curPosJ[0], m_curPosJ[1], m_curPosJ[2], m_curPosJ[3], m_curPosJ[4], m_curPosJ[5],
                dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz, dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
                dX, dY, dZ, dRx, dRy, dRz);
        }

    }

    long end = clock();
    if (end - beg > 1)
    {
        //std::cout << "HRIF_ReadActPos   " << end - beg << endl;
    }
    //std::cout << " HRIF_ReadActPos: " << clock() << std::endl;
        //"  " << dX << " " << dY << " " << dZ << " " << dRx << " " << dRy << " " << dRz << std::endl;
    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool Robotic::ReadActPos(double Pos[6], bool readTool, bool defaultUCS)
{
    return ReadActPos(Pos[0], Pos[1], Pos[2],
        Pos[3], Pos[4], Pos[5], readTool, defaultUCS);
}

bool Robotic::ReadActPosJ(double& dJ1, double& dJ2, double& dJ3, double& dJ4, double& dJ5, double& dJ6)
{
    int nRet = 0;
    if (getCurPosOn)
    {
        dJ1 = m_curPosJ[0];
        dJ2 = m_curPosJ[1];
        dJ3 = m_curPosJ[2];
        dJ4 = m_curPosJ[3];
        dJ5 = m_curPosJ[4];
        dJ6 = m_curPosJ[5];
    }
    else
    {
        // 读取关节命令位置
        nRet = HRIF_ReadActJointPos(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6);
    }
    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool Robotic::ReadActPosJ(double PosJ[6])
{
    return ReadActPosJ(PosJ[0], PosJ[1], PosJ[2],
        PosJ[3], PosJ[4], PosJ[5]);
}

bool Robotic::GetInverseKin(std::vector<double> dJ, std::vector<double> Pos, std::vector<double>& dTargetJ)
{
    // 定义需要转换的空间位置变量
    double dCoord_X = Pos[0]; double dCoord_Y = Pos[1]; double dCoord_Z = Pos[2];
    double dCoord_Rx = Pos[3]; double dCoord_Ry = Pos[4]; double dCoord_Rz = Pos[5];
    // 定义工具坐标变量
    double dTcp_X = 0; double dTcp_Y = 0; double dTcp_Z = 0;
    double dTcp_Rx = 0; double dTcp_Ry = 0; double dTcp_Rz = 0;
    // 定义工具坐标变量
    double dUcs_X = 0; double dUcs_Y = 0; double dUcs_Z = 0;
    double dUcs_Rx = 0; double dUcs_Ry = 0; double dUcs_Rz = 0;
    // 定义参考关节位置变量
    double dJ1 = dJ[0]; double dJ2 = dJ[1]; double dJ3 = dJ[2];
    double dJ4 = dJ[3]; double dJ5 = dJ[4]; double dJ6 = dJ[5];
    // 定义转换结果
    //double dTargetJ1 = 0; double dTargetJ2 = 0; double dTargetJ3 = 90;
    //double dTargetJ4 = 0; double dTargetJ5 = 90; double dTargetJ6 = 0;
    // 求逆解
    int nRet = HRIF_GetInverseKin(0, 0, dCoord_X, dCoord_Y, dCoord_Z, dCoord_Rx, dCoord_Ry, dCoord_Rz,
        dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz,
        dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
        dJ1, dJ2, dJ3, dJ4, dJ5, dJ6,
        dTargetJ[0], dTargetJ[1], dTargetJ[2], dTargetJ[3], dTargetJ[4], dTargetJ[5]);
    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool Robotic::GetForwardKin(const double PosJ[6], double dPos[6], bool readDefaultTcp)
{
    // 定义关节位置变量
    double dJ1 = PosJ[0]; double dJ2 = PosJ[1]; double dJ3 = PosJ[2];
    double dJ4 = PosJ[3]; double dJ5 = PosJ[4]; double dJ6 = PosJ[5];
    // 定义工具坐标变量
    double dTcp_X = 0; double dTcp_Y = 0; double dTcp_Z = 0;
    double dTcp_Rx = 0; double dTcp_Ry = 0; double dTcp_Rz = 0;
    // 定义用户坐标变量
    double dUcs_X = 0; double dUcs_Y = 0; double dUcs_Z = 0;
    double dUcs_Rx = 0; double dUcs_Ry = 0; double dUcs_Rz = 0;

    if (!readDefaultTcp && !isDefaultTcp)
    {
        dTcp_X = m_Tcp[0]; dTcp_Y = m_Tcp[1]; dTcp_Z = m_Tcp[2];
        dTcp_Rx = m_Tcp[3]; dTcp_Ry = m_Tcp[4]; dTcp_Rz = m_Tcp[5];
    }

    int nRet = HRIF_GetForwardKin(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6,
        dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz, dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
        dPos[0], dPos[1], dPos[2], dPos[3], dPos[4], dPos[5]);

    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void Robotic::Camera2Base(vector<double> dCamera_cl, vector<double> Tcp_b, vector<double>& dTcp_b)
{
    double AdCamera_cl[6];
    memcpy(AdCamera_cl, &dCamera_cl[0], 6 * sizeof(double));
    double ATcp_b[6];
    memcpy(ATcp_b, &Tcp_b[0], 6 * sizeof(double));
    double AdTcp_b[6];
    Camera2Base(AdCamera_cl, ATcp_b, AdTcp_b);
    for (int i = 0; i < 6; i++)
    {
        dTcp_b[i] = AdTcp_b[i];
    }
}

void Robotic::Camera2Base(double dCamera_cl[6], double Tcp_b[6], double dTcp_b[6])
{
    if (isDefaultTcp) //这块比较乱，还可以整理优化下（参照下面else块）
    {
        //相机左手坐标系转右手
        double dCamera_cr[6] = { dCamera_cl[0], -dCamera_cl[1], dCamera_cl[2], dCamera_cl[3], -dCamera_cl[4], dCamera_cl[5] };

        //方向角转弧度
        double theta = Theta2 / 180 * acos(-1);
        double rx = Tcp_b[3] / 180 * acos(-1);
        double ry = Tcp_b[4] / 180 * acos(-1); ry = -ry; //机器人内置的Ry，Rz是反向的，原因不明
        double rz = Tcp_b[5] / 180 * acos(-1); rz = -rz;


        //工具坐标系下目的地坐标(中间变量)
        double x_t = 0; double y_t = 0; double z_t = 0;

        //坐标换算
        x_t = (-dCamera_cr[0]) * (-cos(theta)) + dCamera_cr[2] * (-sin(theta));
        y_t = (-dCamera_cr[0]) * sin(theta) + dCamera_cr[2] * (-cos(theta));
        z_t = dCamera_cr[1];
        double dx_b = x_t * cos(ry) * cos(rz) + y_t * (-cos(ry) * sin(rz)) + z_t * sin(ry);
        double dy_b = x_t * (cos(rx) * sin(rz) + sin(rx) * sin(ry) * cos(rz)) + y_t * (cos(rx) * cos(rz) - sin(rx) * sin(ry) * sin(rz)) + z_t * (-sin(rx) * cos(ry));
        double dz_b = x_t * (sin(rx) * sin(rz) - cos(rx) * sin(ry) * cos(rz)) + y_t * (sin(rx) * cos(rz) + cos(rx) * sin(ry) * sin(rz)) + z_t * (cos(rx) * cos(ry));
        //cout << x_t << ", " << y_t << ", " << z_t << endl;
        //cout << x_target << ", " << y_target << ", " << z_target << endl;
       // cout << "Transfered absolute position in Base: " << x_abs_b << ", " << y_abs_b << ", " << z_abs_b << endl;

        //c_t + dc_c = dc_t 仅用于计算角度
        double Camera_t[6] = { 0, 0, 0, 90, 0, -Theta2 };
        double t_Camera[6] = { 0, 0, 0, -90, Theta2, 0 };
        double dCamera_t[6] = { 0, 0, 0, 0, 0, 0 };
        // 定义需要计算的空间坐标 1
        double dPose1_X = Camera_t[0]; double dPose1_Y = Camera_t[1]; double dPose1_Z = Camera_t[2];
        double dPose1_Rx = Camera_t[3]; double dPose1_Ry = Camera_t[4]; double dPose1_Rz = Camera_t[5];
        // 定义需要计算的空间坐标 2
        double dPose2_X = dCamera_cr[0]; double dPose2_Y = dCamera_cr[1]; double dPose2_Z = dCamera_cr[2];
        double dPose2_Rx = dCamera_cr[3]; double dPose2_Ry = dCamera_cr[4]; double dPose2_Rz = dCamera_cr[5];
        int nRet = HRIF_PoseAdd(0, 0, dPose1_X, dPose1_Y, dPose1_Z, dPose1_Rx, dPose1_Ry, dPose1_Rz,
            dPose2_X, dPose2_Y, dPose2_Z, dPose2_Rx, dPose2_Ry, dPose2_Rz,
            dCamera_t[0], dCamera_t[1], dCamera_t[2], dCamera_t[3], dCamera_t[4], dCamera_t[5]);
        //cout << dCamera_t[0] << ","<< dCamera_t[1] << "," << dCamera_t[2] << "," << dCamera_t[3] << "," << dCamera_t[4] << "," << dCamera_t[5] << endl;

        //dc_t + dt_dc(t_c) = dt_t 终点TCP在当前TCP下的位置
        double dTcp_t[6] = { 0, 0, 0, 0, 0, 0 };
        // 定义需要计算的空间坐标 1
        dPose1_X = dCamera_t[0]; dPose1_Y = dCamera_t[1]; dPose1_Z = dCamera_t[2];
        dPose1_Rx = dCamera_t[3]; dPose1_Ry = dCamera_t[4]; dPose1_Rz = dCamera_t[5];
        // 定义需要计算的空间坐标 2
        dPose2_X = t_Camera[0]; dPose2_Y = t_Camera[1]; dPose2_Z = t_Camera[2];
        dPose2_Rx = t_Camera[3]; dPose2_Ry = t_Camera[4]; dPose2_Rz = t_Camera[5];
        nRet = HRIF_PoseAdd(0, 0, dPose1_X, dPose1_Y, dPose1_Z, dPose1_Rx, dPose1_Ry, dPose1_Rz,
            dPose2_X, dPose2_Y, dPose2_Z, dPose2_Rx, dPose2_Ry, dPose2_Rz,
            dTcp_t[0], dTcp_t[1], dTcp_t[2], dTcp_t[3], dTcp_t[4], dTcp_t[5]);
        //cout << dt_t[0] << "," << dt_t[1] << "," << dt_t[2] << "," << dt_t[3] << "," << dt_t[4] << "," << dt_t[5] << endl;


        //t_b + dt_t = dt_b     目标TCP在base坐标下的位置
        // 定义需要计算的空间坐标 1
        dPose1_X = Tcp_b[0]; dPose1_Y = Tcp_b[1]; dPose1_Z = Tcp_b[2];
        dPose1_Rx = Tcp_b[3]; dPose1_Ry = Tcp_b[4]; dPose1_Rz = Tcp_b[5];
        // 定义需要计算的空间坐标 2
        dPose2_X = dx_b; dPose2_Y = dy_b; dPose2_Z = dz_b; //base下的相对移动距离
        dPose2_Rx = dTcp_t[3]; dPose2_Ry = dTcp_t[4]; dPose2_Rz = dTcp_t[5];
        nRet = HRIF_PoseAdd(0, 0, dPose1_X, dPose1_Y, dPose1_Z, dPose1_Rx, dPose1_Ry, dPose1_Rz,
            dPose2_X, dPose2_Y, dPose2_Z, dPose2_Rx, dPose2_Ry, dPose2_Rz,
            dTcp_b[0], dTcp_b[1], dTcp_b[2], dTcp_b[3], dTcp_b[4], dTcp_b[5]);
    }
    else //使用自定义工具坐标系，当前工具坐标系等价于相机右手坐标系，但考虑后续优化仍需区分
    {
        //相机左手坐标系转右手
        double dCamera_cr[6] = { dCamera_cl[0], -dCamera_cl[1], dCamera_cl[2], dCamera_cl[3], -dCamera_cl[4], dCamera_cl[5] };
        //终点Tcp相对当前Tcp的位置,Tcp与相机坐标系方向一致时:dTcp_t=dCamera_cr
        double dTcp_t[6] = { dCamera_cr[0], dCamera_cr[1], dCamera_cr[2], dCamera_cr[3], dCamera_cr[4], dCamera_cr[5] };

        //空间位置坐标转换
        //方向角转弧度
        double rx = Tcp_b[3] / 180 * acos(-1);
        double ry = Tcp_b[4] / 180 * acos(-1); ry = -ry; //机器人内置的Ry，Rz并非反向，这里原因可能为推导时欧拉角概念弄错，但最终计算结果正确
        double rz = Tcp_b[5] / 180 * acos(-1); rz = -rz;

        dTcp_b[0] = Tcp_b[0] + dTcp_t[0] * cos(ry) * cos(rz) + dTcp_t[1] * (-cos(ry) * sin(rz)) + dTcp_t[2] * sin(ry);
        dTcp_b[1] = Tcp_b[1] + dTcp_t[0] * (cos(rx) * sin(rz) + sin(rx) * sin(ry) * cos(rz)) + dTcp_t[1] * (cos(rx) * cos(rz) - sin(rx) * sin(ry) * sin(rz)) + dTcp_t[2] * (-sin(rx) * cos(ry));
        dTcp_b[2] = Tcp_b[2] + dTcp_t[0] * (sin(rx) * sin(rz) - cos(rx) * sin(ry) * cos(rz)) + dTcp_t[1] * (sin(rx) * cos(rz) + cos(rx) * sin(ry) * sin(rz)) + dTcp_t[2] * (cos(rx) * cos(ry));

        //姿态角坐标转换 //空间位置已计算，这里不作叠加，下面函数空间位置叠加是在同一坐标系下的刻度，不适用
        int nRet = HRIF_PoseAdd(0, 0, dTcp_b[0], dTcp_b[1], dTcp_b[2], Tcp_b[3], Tcp_b[4], Tcp_b[5],
            0, 0, 0, dTcp_t[3], dTcp_t[4], dTcp_t[5],
            dTcp_b[0], dTcp_b[1], dTcp_b[2], dTcp_b[3], dTcp_b[4], dTcp_b[5]);
    }
    return;
}

void Robotic::MoveRel2dTcp(const std::vector<double> dCamera_CameraLeft, const std::vector<double> Tcp_Base, std::vector<double>& dTcp_Base)
{
    double AdCamera_cl[6];
    memcpy(AdCamera_cl, &dCamera_CameraLeft[0], 6 * sizeof(double));
    double ATcp_b[6];
    memcpy(ATcp_b, &Tcp_Base[0], 6 * sizeof(double));
    double AdTcp_b[6];
    MoveRel2dTcp(AdCamera_cl, ATcp_b, AdTcp_b);
    for (int i = 0; i < 6; i++)
    {
        dTcp_Base[i] = AdTcp_b[i];
    }
}

void Robotic::MoveRel2dTcp(const double dCamera_CameraLeft[6], const double Tcp_Base[6], double dTcp_Base[6])
{
    int nRet = 0;
    if (isDefaultTcp)
    {
        std::cout << "TransformError" << std::endl;
        return;
    }
    else
    {
        // 相机左手坐标系转右手
        double dCamera_CameraRight[6] = { dCamera_CameraLeft[0], -dCamera_CameraLeft[1], dCamera_CameraLeft[2], dCamera_CameraLeft[3], -dCamera_CameraLeft[4], dCamera_CameraLeft[5] };

        // 四元数表示,借助四元数过渡保证欧拉角描述一致，否则影响轨迹计算，转入不是必需，转出必需
        // double q_dCamera_CameraRight[7] = { dCamera_CameraRight[0], dCamera_CameraRight[1], dCamera_CameraRight[2], 0, 0, 0, 0 };
        // double q_Tcp_Base[7] = { Tcp_Base[0], Tcp_Base[1], Tcp_Base[2], 0, 0, 0, 0 };
        double q_dTcp_Base[7] = {};

        //nRet = HRIF_RPY2Quaternion(0, 0, dCamera_CameraRight[3], dCamera_CameraRight[4], dCamera_CameraRight[5],
        //    q_dCamera_CameraRight[3], q_dCamera_CameraRight[4], q_dCamera_CameraRight[5], q_dCamera_CameraRight[6]);
        //nRet = HRIF_RPY2Quaternion(0, 0, Tcp_Base[3], Tcp_Base[4], Tcp_Base[5],
        //    q_Tcp_Base[3], q_Tcp_Base[4], q_Tcp_Base[5], q_Tcp_Base[6]);

        // 自定义TCP与右手相机坐标系平行，相对运动等价
        HomoTransform ht_dTcp_Tcp(dCamera_CameraRight);
        HomoTransform ht_Tcp_Base(Tcp_Base);
        //HomoTransform ht_dTcp_Tcp(q_dCamera_CameraRight, true);
        //HomoTransform ht_Tcp_Base(q_Tcp_Base, true);
        HomoTransform ht_dTcp_Base = ht_Tcp_Base * ht_dTcp_Tcp;
        //ht_dTcp_Tcp.printPos();
        //ht_Tcp_Base.printPos();
        //ht_dTcp_Base.printPos();
        ht_dTcp_Base.getPosQ(q_dTcp_Base);
        nRet = HRIF_Quaternion2RPY(0, 0, q_dTcp_Base[3], q_dTcp_Base[4], q_dTcp_Base[5], q_dTcp_Base[6],
            dTcp_Base[3], dTcp_Base[4], dTcp_Base[5]);
        dTcp_Base[0] = q_dTcp_Base[0];
        dTcp_Base[1] = q_dTcp_Base[1];
        dTcp_Base[2] = q_dTcp_Base[2];
    }
}

// 计算两个向量的夹角（以弧度表示）
double angleBetweenVectors(const Eigen::Vector3d& a, const Eigen::Vector3d& b) {
    double dot_product = a.dot(b);
    double norms = a.norm() * b.norm();
    return std::acos(dot_product / norms);
}

double Robotic::RotCompensation()
{
    double gamma; //rad, TCPx轴与两面交线夹角（Basexy平面和TCPxy平面）
    double Tcp_Base[6];
    ReadActPos(Tcp_Base, false);
    HomoTransform ht_Tcp_Base(Tcp_Base);
    //HomoTransform ht_ex_tcp = ht_Tcp_Base * HomoTransform(1, 0, 0, 0, 0, 0);  //Base中的TCPx轴单位向量
    //HomoTransform ht_ez_tcp = ht_Tcp_Base * HomoTransform(0, 0, 1, 0, 0, 0);  //Base中的TCPz轴单位向量

    Eigen::Vector3d ez_base(0, 0, 1);  // Basez轴单位向量
    Eigen::Vector3d ex_tcp = ht_Tcp_Base.getRotm() * Eigen::Vector3d(1, 0, 0);  // Base中的TCPx轴单位向量
    Eigen::Vector3d ez_tcp = ht_Tcp_Base.getRotm() * Eigen::Vector3d(0, 0, 1);  // Base中的TCPz轴单位向量

    Eigen::Vector3d v_line = ez_base.cross(ez_tcp);  // 两坐标系的xy平面交线

    // 向量夹角计算
    double dot_product = ex_tcp.dot(v_line);
    double norms = ex_tcp.norm() * v_line.norm();
    gamma = acos(abs(dot_product) / norms); //忽略交线方向

    // 参照TCPz轴判断旋转方向
    Eigen::Vector3d n = ex_tcp.cross(v_line);  // 法向量
    double direction = ez_tcp.dot(n);
    if (abs(direction) < HT::EPS)
    {
        gamma = 0;
    }
    else if (direction > 0)
    {
        gamma = -gamma;
    }

    //std::cout << "gamma（rad）: " << gamma << std::endl;
    //std::cout << "gamma（deg）: " << gamma * 180.0 / HT::PI << std::endl;


    return gamma * 180.0 / HT::PI; //deg
}

void Robotic::Tcp2Base(double Pos_t[6], double tcpPos[6], double Pos_b[6])
{
    long beg = clock();
    // 定义需要转换的空间位置变量
    double dCoord_X = -Pos_t[0]; double dCoord_Y = -Pos_t[1]; double dCoord_Z = -Pos_t[2];
    double dCoord_Rx = -Pos_t[3]; double dCoord_Ry = -Pos_t[4]; double dCoord_Rz = -Pos_t[5];
    // 定义工具坐标变量
    double dTcp_X = tcpPos[0]; double dTcp_Y = tcpPos[1]; double dTcp_Z = tcpPos[2];
    double dTcp_Rx = tcpPos[3]; double dTcp_Ry = tcpPos[4]; double dTcp_Rz = tcpPos[5];
    // 定义用户坐标变量
    double dUcs_X = 0; double dUcs_Y = 0; double dUcs_Z = 0;
    double dUcs_Rx = 0; double dUcs_Ry = 0; double dUcs_Rz = 0;
    // 定义转换后的空间位置结果
    double dTarget[6] = { 0,0,0,0,0,0 };
    //double dTarget_X = 0; double dTarget_Y = 0; double dTarget_Z = 0;
    //double dTarget_Rx = 0; double dTarget_Ry = 0; double dTarget_Rz = 0;
    // 用户坐标转换为基座坐标
    //int nRet = HRIF_UcsTcp2Base(0, 0, dCoord_X, dCoord_Y, dCoord_Z, dCoord_Rx, dCoord_Ry, dCoord_Rz,
    //    dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz,
    //    dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
    //    //dTarget_X, dTarget_Y, dTarget_Z, dTarget_Rx, dTarget_Ry, dTarget_Rz
    //    dTcp_b[0], dTcp_b[1], dTcp_b[2], dTcp_b[3], dTcp_b[4], dTcp_b[5]);
    int nRet = HRIF_UcsTcp2Base(0, 0, dCoord_X, dCoord_Y, dCoord_Z, dCoord_Rx, dCoord_Ry, dCoord_Rz,
        dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz,
        dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
        //dTarget_X, dTarget_Y, dTarget_Z, dTarget_Rx, dTarget_Ry, dTarget_Rz
        dTarget[0], dTarget[1], dTarget[2], dTarget[3], dTarget[4], dTarget[5]);


    nRet = HRIF_UcsTcp2Base(0, 0, 0, 0, 0, 0, 0, 0,
        dTarget[0], dTarget[1], dTarget[2], dTarget[3], dTarget[4], dTarget[5],
        dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
        //dTarget_X, dTarget_Y, dTarget_Z, dTarget_Rx, dTarget_Ry, dTarget_Rz
        Pos_b[0], Pos_b[1], Pos_b[2], Pos_b[3], Pos_b[4], Pos_b[5]);

    long end = clock();
    std::cout << "  Tcp2Base  :" << "  " << end - beg << "ms" << endl;

    //cout << dCamera_t[0] << "," << dCamera_t[1] << "," << dCamera_t[2] << "," << dCamera_t[3] << "," << dCamera_t[4] << "," << dCamera_t[5] << endl;
    //cout << Tcp_b[0] << "," << Tcp_b[1] << "," << Tcp_b[2] << "," << Tcp_b[3] << "," << Tcp_b[4] << "," << Tcp_b[5] << endl;
    //cout << dTcp_b[0] << "," << dTcp_b[1] << "," << dTcp_b[2] << "," << dTcp_b[3] << "," << dTcp_b[4] << "," << dTcp_b[5] << endl;
}

ROBOTICAPIDLL void Robotic::Base2Tcp(double Pos_b[6], double tcpPos[6], double Pos_t[6])
{
    // 定义需要转换的空间位置变量
    double dCoord_X = Pos_b[0]; double dCoord_Y = Pos_b[1]; double dCoord_Z = Pos_b[2];
    double dCoord_Rx = Pos_b[3]; double dCoord_Ry = Pos_b[4]; double dCoord_Rz = Pos_b[5];
    // 定义工具坐标变量
    double dTcp_X = tcpPos[0]; double dTcp_Y = tcpPos[1]; double dTcp_Z = tcpPos[2];
    double dTcp_Rx = tcpPos[3]; double dTcp_Ry = tcpPos[4]; double dTcp_Rz = tcpPos[5];
    // 定义用户坐标变量
    double dUcs_X = 0; double dUcs_Y = 0; double dUcs_Z = 0;
    double dUcs_Rx = 0; double dUcs_Ry = 0; double dUcs_Rz = 0;
    // 定义转换后的空间位置结果
    //double dTarget_X = 0; double dTarget_Y = 0; double dTarget_Z = 0;
    //double dTarget_Rx = 0; double dTarget_Ry = 0; double dTarget_Rz = 0;
    // 基座坐标转换为用户坐标
    int nRet = HRIF_Base2UcsTcp(0, 0, dCoord_X, dCoord_Y, dCoord_Z, dCoord_Rx, dCoord_Ry, dCoord_Rz,
        dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz,
        dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
        //dTarget_X, dTarget_Y, dTarget_Z, dTarget_Rx, dTarget_Ry, dTarget_Rz
        Pos_t[0], Pos_t[1], Pos_t[2], Pos_t[3], Pos_t[4], Pos_t[5]);
    //cout << Pos_b[0] << "," << Pos_b[1] << "," << Pos_b[2] << "," << Pos_b[3] << "," << Pos_b[4] << "," << Pos_b[5] << endl;
    //cout << tcpPos[0] << "," << tcpPos[1] << "," << tcpPos[2] << "," << tcpPos[3] << "," << tcpPos[4] << "," << tcpPos[5] << endl;
    //cout << Pos_t[0] << "," << Pos_t[1] << "," << Pos_t[2] << "," << Pos_t[3] << "," << Pos_t[4] << "," << Pos_t[5] << endl;
}

void Robotic::PoseSub(double Pose1[6], double Pose2[6])
{
    double dPose1_X = Pose1[0];
    double dPose1_Y = Pose1[1];
    double dPose1_Z = Pose1[2];
    double dPose1_Rx = Pose1[3];
    double dPose1_Ry = Pose1[4];
    double dPose1_Rz = Pose1[5];

    double dPose2_X = Pose2[0];
    double dPose2_Y = Pose2[1];
    double dPose2_Z = Pose2[2];
    double dPose2_Rx = Pose2[3];
    double dPose2_Ry = Pose2[4];
    double dPose2_Rz = Pose2[5];

    double dPose3_X = 0;
    double dPose3_Y = 0;
    double dPose3_Z = 0;
    double dPose3_Rx = 0;
    double dPose3_Ry = 0;
    double dPose3_Rz = 0;


    int nRet = HRIF_PoseSub(0, 0, dPose1_X, dPose1_Y, dPose1_Z, dPose1_Rx, dPose1_Ry, dPose1_Rz,
        dPose2_X, dPose2_Y, dPose2_Z, dPose2_Rx, dPose2_Ry, dPose2_Rz,
        dPose3_X, dPose3_Y, dPose3_Z, dPose3_Rx, dPose3_Ry, dPose3_Rz);

    std::cout << "HRIF_PoseSub nret:" << nRet << std::endl
        << dPose3_Rx << ",  " << dPose3_Ry << ",  " << dPose3_Rz << std::endl;
}

void Robotic::PoseSub(const double Pose1[6], const double Pose2[6], double PoseOut[6])
{
    HomoTransform ht1(Pose1);
    HomoTransform ht2(Pose2);
    HomoTransform htOut = ht1 - ht2;
    double q_PoseOut[7];
    htOut.getPosQ(q_PoseOut);
    int nRet = HRIF_Quaternion2RPY(0, 0, q_PoseOut[3], q_PoseOut[4], q_PoseOut[5], q_PoseOut[6],
        PoseOut[3], PoseOut[4], PoseOut[5]);
    PoseOut[0] = q_PoseOut[0];
    PoseOut[1] = q_PoseOut[1];
    PoseOut[2] = q_PoseOut[2];
}

void Robotic::Transfer_CameraToOCT(double x_c, double y_c, double z_c, double& x_o, double& y_o, double& z_o,
    double X_c_o, double Y_c_o, double Z_c_o)
{
    double theta = Theta1 / 180 * acos(-1);

    x_o = X_c_o;
    y_o = Y_c_o;
    z_o = Z_c_o;

    x_o = x_o + x_c * sin(theta) + z_c * cos(theta);
    y_o = y_o + y_c;
    z_o = z_o - x_c * cos(theta) + z_c * sin(theta);
    /* x_o = x_o + x_c;
     y_o = y_o + y_c;
     z_o = z_o + z_c;*/

     // cout << "Transfered position in OCT: " << x_o << ", " << y_o << ", " << z_o << endl;
}

//xyz_c:OCT相机坐标系下目标位置,xyz_rel_b:机器人base坐标系下目标相对位移
void Robotic::Transfer_OCTToBaseRel(double x_o, double y_o, double z_o, double tcpPos[6], double& x_rel_b, double& y_rel_b, double& z_rel_b,
    double X_t_o, double Y_t_o, double Z_t_o)
{

    //获取tcp位姿
    //double x0 = 0; double y0 = 500; double z0 = 500;
    //double Rx = 180; double Ry = 0; double Rz = -22.5;
    double x0 = tcpPos[0]; double y0 = tcpPos[1]; double z0 = tcpPos[2];
    double Rx = tcpPos[3]; double Ry = tcpPos[4]; double Rz = tcpPos[5];
    //ReadActPos(x0, y0, z0, Rx, Ry, Rz);

    x_o = x_o - X_t_o; x_o = -x_o; //相机坐标系为左手坐标系，这里是右手坐标系间转换，相差一个负号
    y_o = y_o - Y_t_o;
    z_o = z_o - Z_t_o;

    //方向角转弧度
    double theta = Theta2 / 180 * acos(-1);
    double rx = Rx / 180 * acos(-1);
    double ry = Ry / 180 * acos(-1); ry = -ry; //机器人内置的Ry，Rz是反向的，原因不明
    double rz = Rz / 180 * acos(-1); rz = -rz; //接上，经验证并非反向，均为右手旋转，可能推导有误，涉及角度计算时这一步会出问题需要修改
    //工具坐标系下目的地坐标(中间变量)
    double x_t = 0; double y_t = 0; double z_t = 0;

    //坐标换算
    x_t = x_o * (-cos(theta)) + z_o * (-sin(theta));
    y_t = x_o * sin(theta) + z_o * (-cos(theta));
    z_t = -y_o;
    //x_target = x0 + x_t * cos(ry) * cos(rz) + y_t * (-cos(ry) * sin(rz)) + z_t * sin(ry);
    //y_target = y0 + x_t * (cos(rx) * sin(rz) + sin(rx) * sin(ry) * cos(rz)) + y_t * (cos(rx) * cos(rz) - sin(rx) * sin(ry) * sin(rz)) + z_t * (-sin(rx) * cos(ry));
    //z_target = z0 + x_t * (sin(rx) * sin(rz) - cos(rx) * sin(ry) * cos(rz)) + y_t * (sin(rx) * cos(rz) + cos(rx) * sin(ry) * sin(rz)) + z_t * (cos(rx) * cos(ry));
    x_rel_b = x_t * cos(ry) * cos(rz) + y_t * (-cos(ry) * sin(rz)) + z_t * sin(ry);
    y_rel_b = x_t * (cos(rx) * sin(rz) + sin(rx) * sin(ry) * cos(rz)) + y_t * (cos(rx) * cos(rz) - sin(rx) * sin(ry) * sin(rz)) + z_t * (-sin(rx) * cos(ry));
    z_rel_b = x_t * (sin(rx) * sin(rz) - cos(rx) * sin(ry) * cos(rz)) + y_t * (sin(rx) * cos(rz) + cos(rx) * sin(ry) * sin(rz)) + z_t * (cos(rx) * cos(ry));
    //cout << x_t << ", " << y_t << ", " << z_t << endl;
    //cout << x_target << ", " << y_target << ", " << z_target << endl;
    cout << "Transfered relative position in Base: " << x_rel_b << ", " << y_rel_b << ", " << z_rel_b << endl;
}

void Robotic::Transfer_OCTToBaseAbs(double x_o, double y_o, double z_o, double tcpPos[6], double& x_abs_b, double& y_abs_b, double& z_abs_b,
    double X_t_o, double Y_t_o, double Z_t_o)
{

    //获取tcp位姿
    //double x0 = 0; double y0 = 500; double z0 = 500;
    //double Rx = 180; double Ry = 0; double Rz = -67.5;
    double x0 = tcpPos[0]; double y0 = tcpPos[1]; double z0 = tcpPos[2];
    double Rx = tcpPos[3]; double Ry = tcpPos[4]; double Rz = tcpPos[5];
    //ReadActPos(x0, y0, z0, Rx, Ry, Rz);

    x_o = x_o - X_t_o; x_o = -x_o; //相机坐标系为左手坐标系，这里是右手坐标系间转换，相差一个负号
    y_o = y_o - Y_t_o;
    z_o = z_o - Z_t_o;

    //方向角转弧度
    double theta = Theta2 / 180 * acos(-1);
    double rx = Rx / 180 * acos(-1);
    double ry = Ry / 180 * acos(-1); ry = -ry; //机器人内置的Ry，Rz是反向的，原因不明
    double rz = Rz / 180 * acos(-1); rz = -rz;
    //工具坐标系下目的地坐标(中间变量)
    double x_t = 0; double y_t = 0; double z_t = 0;

    //坐标换算
    x_t = x_o * (-cos(theta)) + z_o * (-sin(theta));
    y_t = x_o * sin(theta) + z_o * (-cos(theta));
    z_t = -y_o;
    x_abs_b = x0 + x_t * cos(ry) * cos(rz) + y_t * (-cos(ry) * sin(rz)) + z_t * sin(ry);
    y_abs_b = y0 + x_t * (cos(rx) * sin(rz) + sin(rx) * sin(ry) * cos(rz)) + y_t * (cos(rx) * cos(rz) - sin(rx) * sin(ry) * sin(rz)) + z_t * (-sin(rx) * cos(ry));
    z_abs_b = z0 + x_t * (sin(rx) * sin(rz) - cos(rx) * sin(ry) * cos(rz)) + y_t * (sin(rx) * cos(rz) + cos(rx) * sin(ry) * sin(rz)) + z_t * (cos(rx) * cos(ry));
    //cout << x_t << ", " << y_t << ", " << z_t << endl;
    //cout << x_target << ", " << y_target << ", " << z_target << endl;
   // cout << "Transfered absolute position in Base: " << x_abs_b << ", " << y_abs_b << ", " << z_abs_b << endl;
}

ROBOTICAPIDLL void Robotic::RobTest()
{
    ReadActPos(m_myUCS, false);
    //double q_ht_test[7];
    ////posRel.insert(posRel.end(), posRel2.begin(), posRel2.end());
    //HomoTransform ht_test(posRel);
    //ht_test.printPos();//欧拉角
    //ht_test.getPosQ(q_ht_test);
    //int nRet = HRIF_Quaternion2RPY(0, 0, q_ht_test[3], q_ht_test[4], q_ht_test[5], q_ht_test[6],
    //    posRel[3], posRel[4], posRel[5]);


    //double Pos[6];
    //m_robotic->ReadActPos(Pos[6], true);
    //cout << posRel[3] << "," << posRel[4] << "," << posRel[5] << endl;
}
int Robotic::SetMaglockState(int state)
{
    return HRIF_SetBoxCO(0, 3, state);
}

int Robotic::ReadMaglockState(int& state)
{
    return HRIF_ReadBoxCO(0, 3, state);
}

int Robotic::ReadBoxCO(int nBit, int& nVal)
{
    return HRIF_ReadBoxCO(0, nBit, nVal);
}

bool Robotic::OpenMaglock()
{
    return SetMaglockState(1) == 0;
}

bool Robotic::CloseMaglock()
{
    return SetMaglockState(0) == 0;
}

bool Robotic::IsMaglockOpen()
{
    int state = 0;
    if (ReadMaglockState(state) == 0) {
        return state == 1;
    }
    return false;
}

int Robotic::GetMaglockState()
{
    int state = 0;
    if (ReadMaglockState(state) == 0) {
        return state;
    }
    return -1;
}


int Robotic::ReadCI0State(int& state)
{
    return HRIF_ReadBoxCI(0, 0, state);
}

int Robotic::ReadCI1State(int& state)
{
    return HRIF_ReadBoxCI(0, 1, state);
}

bool Robotic::IsCI0Blocked()
{
    int state = 0;
    if (ReadCI0State(state) == 0) {
        // CI为低电位0表示光耦未被遮挡，高电位1表示光耦被遮挡
        return state != 0;
    }
    // 读取失败时返回false
    return false;
}

bool Robotic::IsCI1Blocked()
{
    int state = 0;
    if (ReadCI1State(state) == 0) {
        // CI为低电位0表示光耦未被遮挡，高电位1表示光耦被遮挡
        return state != 0;
    }
    // 读取失败时返回false
    return false;
}

int Robotic::MoveRelJ(int nAxisId, int nDirection, double dDistance)
{
    // 调用HansRobot API进行关节相对运动
    // boxID=0, rbtID=0 为默认值
    // nAxisId: 关节编号 (0~5 对应 J1~J6)
    // nDirection: 运动方向 (0为负方向，1为正方向)
    // dDistance: 运动距离（度）
    int nRet = HRIF_MoveRelJ(0, 0, nAxisId, nDirection, dDistance);

    if (nRet != 0) {
        std::cout << "HRIF_MoveRelJ failed, error code: " << nRet
            << ", Joint: J" << (nAxisId + 1)
            << ", Direction: " << (nDirection ? "+" : "-")
            << ", Distance: " << dDistance << "°" << std::endl;
    }
    else {
        std::cout << "HRIF_MoveRelJ success, Joint: J" << (nAxisId + 1)
            << ", Direction: " << (nDirection ? "+" : "-")
            << ", Distance: " << dDistance << "°" << std::endl;
    }

    return nRet;
}

int Robotic::MoveRelAxis(int nPoseId, int nDirection, double dDistance, bool isToolMotion)
{
    // 调用HansRobot API进行空间相对运动
    // boxID=0, rbtID=0 为默认值
    // nPoseId: 空间坐标维度编号 (0~5 对应 X, Y, Z, Rx, Ry, Rz)
    // nDirection: 运动方向 (0为负方向，1为正方向)
    // dDistance: 运动距离(mm或°)
    // isToolMotion: true为按当前TCP，false为按当前UCS
    int nToolMotion = isToolMotion ? 1 : 0;

    // 设置速度和加速度
    int nRet = HRIF_SetLinearMaxVel(0, 0, VelocityNormal);
    nRet |= HRIF_SetLinearMaxAcc(0, 0, AccNormal);
    nRet |= HRIF_SetOverride(0, 0, 1);

    // 执行相对运动
    nRet |= HRIF_MoveRelL(0, 0, nPoseId, nDirection, dDistance, nToolMotion);

    if (nRet != 0) {
        const char* axisNames[] = { "X", "Y", "Z", "Rx", "Ry", "Rz" };
        std::cout << "HRIF_MoveRelL failed, error code: " << nRet
            << ", Axis: " << (nPoseId < 6 ? axisNames[nPoseId] : "Unknown")
            << ", Direction: " << (nDirection ? "+" : "-")
            << ", Distance: " << dDistance << (nPoseId < 3 ? "mm" : "°") << std::endl;
    }
    else {
        const char* axisNames[] = { "X", "Y", "Z", "Rx", "Ry", "Rz" };
        std::cout << "HRIF_MoveRelL success, Axis: " << (nPoseId < 6 ? axisNames[nPoseId] : "Unknown")
            << ", Direction: " << (nDirection ? "+" : "-")
            << ", Distance: " << dDistance << (nPoseId < 3 ? "mm" : "°") << std::endl;
    }

    return nRet;
}

int Robotic::SetEndDO(int nBit, int nVal)
{
    return HRIF_SetEndDO(0, 0, nBit, nVal);
}

int Robotic::ReadEndDO(int nBit, int& nVal)
{
    return HRIF_ReadEndDO(0, 0, nBit, nVal);
}

int Robotic::ReadRobotState(robotState& state)
{
	int nRet = 0;
	int nCurFSM = 0;
	std::string strCurFSM = "";

	// 读取机器人当前状态机
	nRet = HRIF_ReadCurFSM(0, 0, nCurFSM, strCurFSM);
	if (nRet != 0)
	{
		// 读取失败，返回错误状态
		state = RS_Error;
		return nRet;
	}

	// 根据 nCurFSM 判断状态
	// nCurFSM == 33: 就绪状态
	// nCurFSM == 22: 运动中状态
	// nCurFSM == 24: 去使能状态
	// nCurFSM == 7: 断电状态
	// nCurFSM == 14: 控制器断开状态
	// nCurFSM == 5: 急停状态
	// nCurFSM == 21: 碰撞停车状态 [新增]
	// 其他值: 错误状态

	if (nCurFSM == 33) {
		// 就绪状态
		state = RS_Ready;
	}
	else if (nCurFSM == 25 || nCurFSM == 26 || nCurFSM == 27) {
		// 运动中状态
		state = RS_Move;
	}
	else if (nCurFSM == 24) {
		// 去使能状态
		state = RS_Disabled;
	}
	else if (nCurFSM == 7) {
		// 断电状态
		state = RS_PowerOff;
	}
	else if (nCurFSM == 14) {
		// 控制器断开状态
		state = RS_ControllerDisconnected;
	}
	else if (nCurFSM == 5) {
		// 急停状态
		state = RS_EmergencyStop;
	}
	else if (nCurFSM == 21) {
		// 碰撞停车状态 [新增]
		state = RS_CollisionStop;
	}
	else if (nCurFSM == 22) {
		// 其他状态视为错误状态
		state = RS_Error;
	}

	return nRet;
}

int Robotic::XToStandby()
{
    return HRIF_XToStandby(0, 0);
}