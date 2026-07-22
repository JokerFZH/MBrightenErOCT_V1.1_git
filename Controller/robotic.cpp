#include "robotic.h"
#include "HR_Pro.h"

//#include "qtimer.h"
//#include "QThread.h"
#include <iostream>
#include <process.h>
#include <chrono>
#include <thread>
#include <vector>
#include <algorithm>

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
//获取fifo中没有处理过的数据，如果fifo没有数据，返回false
unsigned __stdcall SendRoboticLongMoveEvent(void* param)
{
    g_RobticMove = true;
    while (g_RobticMove)
    {
        HRIF_LongMoveEvent(0, 0);
        //QThread::msleep(400);
        //Sleep(400);
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
    return 0;
}
robotic::robotic()
{
    VelocityMax = 2000;
    VelocityNormal = 100;
    AccNormal = 100;
    VelocityPrecise = 80;// 100;
    AccPrecise = 50; // 100;
    AngleVelocityPrecise = 10;// 100;
    AngleAccPrecise = 10; // 100;

    Theta1 = 90; //左相机朝向与支架夹角,角度制
    Theta2 = 22.50; //支架与工具坐标系x轴夹角，角度制，已确定精确值
    //X_c_o = -165.0; Y_c_o = -4.0; Z_c_o = -105.0; //OCT相机坐标系中左相机位置
    //X_t_o = 0.0; Y_t_o = 0.0; Z_t_o = 0.0; //OCT相机坐标系中TCP位置,这里的TCP为成像工具，而非机器人默认TCP

    double dx = 1.5;
    double dy = 42;
    double dz = 166 + 30; //镜头距离加瞳孔距离
    double theta = Theta2 / 180 * acos(-1);
    // {-dz*sin(22.5)+dx*cos(22.5), -dz*cos(22.5)-dx*sin(22.5), dy, 90, 0 ,-22.5};
    m_Tcp[0] = -dz * sin(theta) + dx * cos(theta);
    m_Tcp[1] = -dz * cos(theta) - dx * sin(theta);
    m_Tcp[2] = dy;
    m_Tcp[3] = 90;
    m_Tcp[4] = 0;
    m_Tcp[5] = -22.5;

    cout << "m_Tcp: " << m_Tcp[0] << "," << m_Tcp[1] << "," << m_Tcp[2] << "," << m_Tcp[3] << "," << m_Tcp[4] << "," << m_Tcp[5] << endl;

    m_InitPosData = NULL;
    Enable();

    //默认起来关闭IO输出
    SetBoxCO(1, 0);
}
bool robotic::Enable()
{
    const char* hostname = "192.168.1.71";
    // 定义控制器端口号
    unsigned short nPort = 10003;
    // 连接机器人服务器
    int nRet = HRIF_Connect(0, hostname, nPort);

    // 定义需要读取的机器人状态变量
    int nMovingState = 0; int nEnableState = 0; int nErrorState = 0; int nErrorCode = 0;
    int nErrorAxis = 0; int nBreaking = 0; int nPause = 0; int nEmergencyStop = 0;
    int nSaftyGuard = 0; int nElectrify = 0; int nIsConnectToBox = 0; int nBlendingDone = 0; int nInPos = 0;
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

    return nRet;
}

int robotic::Stop()
{
    return HRIF_GrpStop(0, 0);
}

int robotic::SetBoxCO(int nBit, int state)
{
    return 0;
    return HRIF_SetBoxCO(0, nBit, state);
}

bool robotic::IsBlendingDone()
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
int robotic::Disable()
{
    return HRIF_GrpDisable(0, 0);
}
void robotic::InitPosData(double *&data)
{
    m_InitPosData = data;
}
void robotic::MoveRelL(int axisID, int dir)
{
    Move(axisID, dir,0,true);
}

void robotic::Move(int nAxisID, int nDirection,double dDistance,bool isLong)
{
    WAIT_STANDBY;
    int nRet;
    nRet = HRIF_SetLinearMaxVel(0, 0, VelocityNormal);
    nRet = HRIF_SetLinearMaxAcc(0, 0, AccNormal);
    nRet = HRIF_SetOverride(0, 0, 1);
    if (isLong)
    {
        _beginthreadex(NULL, 0, SendRoboticLongMoveEvent, NULL, 0, NULL);        
        HRIF_LongJogL(0, 0, nAxisID, nDirection, 1);
    }
    else
    {        
        int nToolMotion = 0;
        //空间相对运动
        nRet = HRIF_MoveRelL(0, 0, nAxisID, nDirection, dDistance, nToolMotion);
    }
}
/*
bool robotic::CalServoPoints(std::vector<double> startPos, std::vector<double> dstPos, std::vector<std::vector<double>>& ServoPoints)
{
    double Vel = VelocityPrecise;
    double Acc = AccPrecise;
    double accTime = Vel / Acc; //加速运动时间 单位 秒
    double velTime = 0; //匀速运动时间

    double dist_x = dstPos[0] - startPos[0];
    double dist_y = dstPos[1] - startPos[1];
    double dist_z = dstPos[2] - startPos[2];
    double dist = sqrt(dist_x * dist_x + dist_y * dist_y + dist_z * dist_z);

    if (dist == 0)
    {
        return false;
    }
    if (Vel * Vel / Acc > dist) //不完全加减速
    {
        accTime = sqrt(dist / Acc);
        Vel = Acc * accTime;
    }
    else
    {
        velTime = (dist - accTime * Vel) / Vel; 
    }
    //velTime = (dist - accTime * Vel) / Vel;

    double totalTime = accTime * 2 + velTime;

    double Vel_x = Vel * dist_x / dist;
    double Vel_y = Vel * dist_y / dist;
    double Vel_z = Vel * dist_z / dist;
    double Acc_x = Acc * dist_x / dist;
    double Acc_y = Acc * dist_y / dist;
    double Acc_z = Acc * dist_z / dist;

    int count = 0;
    double t = 0;
    //int countmax = int((accTime * 2 + velTime) / servoTime);

    while (t <= totalTime)
    {
        ServoPoints.resize(count + 1);
        ServoPoints[count].resize(6);
        if (t <= accTime)
        {
            ServoPoints[count][0] = startPos[0] + 0.5 * Acc_x * t * t;
            ServoPoints[count][1] = startPos[1] + 0.5 * Acc_y * t * t;
            ServoPoints[count][2] = startPos[2] + 0.5 * Acc_z * t * t;
        }
        else if (t > accTime && t <= (accTime + velTime))
        {
            ServoPoints[count][0] = startPos[0] + Vel_x * t - 0.5 * Acc_x * accTime * accTime;
            ServoPoints[count][1] = startPos[1] + Vel_y * t - 0.5 * Acc_y * accTime * accTime;
            ServoPoints[count][2] = startPos[2] + Vel_z * t - 0.5 * Acc_z * accTime * accTime;
        }
        else if (t > accTime + velTime)
        {
            ServoPoints[count][0] = dstPos[0] - 0.5 * Acc_x * (totalTime - t) * (totalTime - t);
            ServoPoints[count][1] = dstPos[1] - 0.5 * Acc_y * (totalTime - t) * (totalTime - t);
            ServoPoints[count][2] = dstPos[2] - 0.5 * Acc_z * (totalTime - t) * (totalTime - t);
        }

        ServoPoints[count][3] = startPos[3];
        ServoPoints[count][4] = startPos[4];
        ServoPoints[count][5] = startPos[5];

        //检测路径规划正确性避免运动失控
        if (count != 0)
        {
            if (abs(ServoPoints[count][0] - ServoPoints[count - 1][0]) > VelocityPrecise * m_servoTime
                || abs(ServoPoints[count][1] - ServoPoints[count - 1][1]) > VelocityPrecise * m_servoTime
                || abs(ServoPoints[count][2] - ServoPoints[count - 1][2]) > VelocityPrecise * m_servoTime)
            {
                std::cout << "CalServoPoints error!" << std::endl;
                return false;
            }
        }

        t = t + m_servoTime;
        count++;
    }
    return true;
}

bool robotic::CalServoPoints(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints)
{
    char flag[3]; //记录运动情况分支

    double dist[3]; //断点至新目标距离
    double direct[3]; //断点至新目标方向
    double Vel_0[3]; //运动至断点时速度

    double Vel[3]; //最大速度
    double Acc_1[3]; //初速度至匀速的最大加速度
    double Acc_2[3]; //匀速减为零的最大反向加速度

    double accTime_1[3]; //加速时间
    double accTime_2[3]; //减速时间
    double velTime[3]; //匀速时间
    double totalTime[3];

    dist[0] = dstPos[0] - lastServoPoints[interruptNum][0];
    dist[1] = dstPos[1] - lastServoPoints[interruptNum][1];
    dist[2] = dstPos[2] - lastServoPoints[interruptNum][2];
    double distComb = sqrt(dist[0] * dist[0] + dist[1] * dist[1] + dist[2] * dist[2]);

    if (distComb == 0)
    {
        return false;
    }

    /*
    //Vel_0[0] = (lastServoPoints[interruptNum + 1][0] - lastServoPoints[interruptNum - 1][0]) * (0.5 / m_servoTime);
    //Vel_0[1] = (lastServoPoints[interruptNum + 1][1] - lastServoPoints[interruptNum - 1][1]) * (0.5 / m_servoTime);
    //Vel_0[2] = (lastServoPoints[interruptNum + 1][2] - lastServoPoints[interruptNum - 1][2]) * (0.5 / m_servoTime);

    ////以终点相对方向规划各个方向最大速度和加速度
    //Acc_1[0] = AccPrecise * dist[0] * (1 / distComb);
    //Acc_1[1] = AccPrecise * dist[1] * (1 / distComb);
    //Acc_1[2] = AccPrecise * dist[2] * (1 / distComb);
    //Acc_2[0] = AccPrecise * dist[0] * (1 / distComb);
    //Acc_2[1] = AccPrecise * dist[1] * (1 / distComb);
    //Acc_2[2] = AccPrecise * dist[2] * (1 / distComb);
    //Vel[0] = VelocityPrecise * dist[0] * (1 / distComb);
    //Vel[1] = VelocityPrecise * dist[1] * (1 / distComb);
    //Vel[2] = VelocityPrecise * dist[2] * (1 / distComb);

    ////不考虑终点方向，在各方向设定固定最大速度及加速度，区分变量名是因为下面区分条件可能改变某个值
    //Acc_1[0] = AccPrecise * (dist[0] > 0 ? 1 : -1);
    //Acc_1[1] = AccPrecise * (dist[1] > 0 ? 1 : -1);
    //Acc_1[2] = AccPrecise * (dist[2] > 0 ? 1 : -1);
    //Acc_2[0] = AccPrecise * (dist[0] > 0 ? 1 : -1);
    //Acc_2[1] = AccPrecise * (dist[1] > 0 ? 1 : -1);
    //Acc_2[2] = AccPrecise * (dist[2] > 0 ? 1 : -1);
    //Vel[0] = VelocityPrecise * (dist[0] > 0 ? 1 : -1);
    //Vel[1] = VelocityPrecise * (dist[1] > 0 ? 1 : -1);
    //Vel[2] = VelocityPrecise * (dist[2] > 0 ? 1 : -1);

    ////三个方向分别计算，运动时间可能不一致，时间较短的方向需在末尾填充终点坐标
    //std::vector<double> Points_x;
    //std::vector<double> Points_y;
    //std::vector<double> Points_z;

    //三个方向分别讨论运动情况，然后同时计算
    for (int i = 0; i < 3; i++) //i=0:x  i=1:y  i=2:z
    {
        //在各轴设定固定最大速度及加速度；
        ////考虑起点到终点向量在各轴的映射大小和方向分配各轴方向最大速度和加速度； //分配策略可再优化，如考虑旧轨迹断点后的某一点
        //运动情况讨论中以映射方向为正方向，重新定义距离和初速度正负符号，此外方向不再参与计算，计算路径时再考虑运动距离乘以方向；
        //为方便描述和区分，以下注释中加速减速仅指代加速度是否为正方向，与初速度方向无关，如加速过程可能包含负速度减小至零再反向增大过程；
        direct[i] = dist[i] > 0 ? 1 : -1;
        dist[i] = dist[i] * direct[i];
        Vel_0[i] = (lastServoPoints[interruptNum + 1][i] - lastServoPoints[interruptNum - 1][i]) * (0.5 / m_servoTime) * direct[i];
        
        Acc_1[i] = AccPrecise;
        Acc_2[i] = AccPrecise;
        Vel[i] = VelocityPrecise;
        //Acc_1[i] = AccPrecise * dist[i] * (1 / distComb) + 10; //+10避免出现加速度过小或为零的情况
        //Acc_2[i] = AccPrecise * dist[i] * (1 / distComb) + 10;
        //Vel[i] = VelocityPrecise * dist[i] * (1 / distComb) + 10;

        accTime_1[i] = (Vel[i] - Vel_0[i]) / Acc_1[i];
        accTime_2[i] = Vel[i] / Acc_2[i];

        if (accTime_1[i] >= 0)
        {
            flag[i] = 'a'; // velTime[i] >= 0:（加速-匀速-减速）
            velTime[i] = (dist[i] - Vel_0[i] * accTime_1[i] - 0.5 * Acc_1[i] * accTime_1[i] * accTime_1[i] - 0.5 * Acc_2[i] * accTime_2[i] * accTime_2[i]) / Vel[i];

            if (velTime[i] < 0)
            {
                velTime[i] = 0;
                Vel[i] = sqrt(Acc_1[i] * dist[i] + 0.5 * Vel_0[i] * Vel_0[i]);
                flag[i] = 'b'; // Vel_0[i] > Vel_0[i]: （加速-减速）                

                if (Vel[i] < Vel_0[i])
                {
                    flag[i] = 'c'; //（减速-加速）
                    Acc_1[i] = -Acc_1[i];
                    Acc_2[i] = -Acc_2[i];
                    Vel[i] = -sqrt(Acc_1[i] * dist[i] + 0.5 * Vel_0[i] * Vel_0[i]);
                }
                accTime_1[i] = (Vel[i] - Vel_0[i]) / Acc_1[i];
                accTime_2[i] = Vel[i] / Acc_2[i];
            }
        }
        else //各轴方向最大速度固定后以下情况不会出现，为后续优化保留
        {
            flag[i] = 'd'; //velTime[i] >= 0:（减速-匀速-减速）
            Acc_1[i] = -Acc_1[i];
            accTime_1[i] = -accTime_1[i];
            velTime[i] = (dist[i] - Vel_0[i] * accTime_1[i] - 0.5 * Acc_1[i] * accTime_1[i] * accTime_1[i] - 0.5 * Acc_2[i] * accTime_2[i] * accTime_2[i]) / Vel[i];

            if (velTime[i] < 0)
            {
                flag[i] = 'e'; //（减速-加速）
                velTime[i] = 0;
                Acc_2[i] = -Acc_2[i];
                Vel[i] = -sqrt(Acc_1[i] * dist[i] + 0.5 * Vel_0[i] * Vel_0[i]);
                accTime_1[i] = (Vel[i] - Vel_0[i]) / Acc_1[i];
                accTime_2[i] = Vel[i] / Acc_2[i];
            }
        }
        //std::cout << "motion condition : flag[" << i << "] = " << flag[i] << std::endl;
        totalTime[i] = accTime_1[i] + velTime[i] + accTime_2[i];
    }

    int count = 0;
    double t = 0;
    while (t <= *max_element(totalTime, totalTime + 3))
    {
        newServoPoints.resize(count + 1);
        newServoPoints[count].resize(6);

        for (int i = 0; i < 3; i++)
        {
            if (t <= accTime_1[i])
            {
                newServoPoints[count][i] = lastServoPoints[interruptNum][i] + (Vel_0[i] * t + 0.5 * Acc_1[i] * t * t) * direct[i];
            }
            else if (t > accTime_1[i] && t <= (accTime_1[i] + velTime[i]))
            {
                newServoPoints[count][i] = lastServoPoints[interruptNum][i] + (Vel[i] * t - 0.5 * Acc_1[i] * accTime_1[i] * accTime_1[i]) * direct[i];
            }
            else if (t > accTime_1[i] + velTime[i] && t <= totalTime[i])
            {
                newServoPoints[count][i] = dstPos[i] - (0.5 * Acc_2[i] * (totalTime[i] - t) * (totalTime[i] - t)) * direct[i];
            }
            else
            {
                newServoPoints[count][i] = dstPos[i];
            }
        }

        newServoPoints[count][3] = lastServoPoints[interruptNum][3];
        newServoPoints[count][4] = lastServoPoints[interruptNum][4];
        newServoPoints[count][5] = lastServoPoints[interruptNum][5];

        //检测路径规划正确性避免运动失控
        if (count != 0)
        {
            if (abs(newServoPoints[count][0] - newServoPoints[count - 1][0]) > 2 * VelocityPrecise * m_servoTime
                || abs(newServoPoints[count][1] - newServoPoints[count - 1][1]) > 2 * VelocityPrecise * m_servoTime
                || abs(newServoPoints[count][2] - newServoPoints[count - 1][2]) > 2 * VelocityPrecise * m_servoTime)
            {
                std::cout << "CalServoPoints error!" << std::endl;
                newServoPoints.clear();
                return false;
            }
        }

        t = t + m_servoTime;
        count++;
    }

    if (count == 0)
    {
        newServoPoints.clear();
        return false;
    }

    return true;
}

bool robotic::ChangeServoPoints(std::vector<std::vector<double>> ServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints)
{
    return CalServoPoints(ServoPoints, interruptNum, dstPos, newServoPoints);
}
*/
bool robotic::StartServo(double servoTime, double lookaheadTime)
{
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

int robotic::PushServoP(std::vector<double> pushPos)
{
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
    // 在线空间位置命令控制
    int nRet = HRIF_PushServoP(0, 0, pushPos, dUcs, dTcp);
    return nRet;
    //std::cout << isDefaultTcp <<","<< dTcp[0] << dTcp[1] << dTcp[2] << endl;
}

int robotic::PushServoJ(std::vector<double> pushPosJ)
{
    // 目标关节位置
    double dJ1 = pushPosJ[0]; double dJ2 = pushPosJ[1]; double dJ3 = pushPosJ[2];
    double dJ4 = pushPosJ[3]; double dJ5 = pushPosJ[4]; double dJ6 = pushPosJ[5];
    // 在线关节位置命令控制
    int nRet = HRIF_PushServoJ(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6);
    return nRet;
}

void robotic::WayPointRel(double dTarget_1, double dTarget_2, double dTarget_3, 
    double dTarget_4, double dTarget_5, double dTarget_6, int nrelMoveType , int IsSlowMode )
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

void robotic::WayPointRelNoWait(double dTarget_1, double dTarget_2, double dTarget_3, 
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

void robotic::Rotate(double dJ6, double distance, int IsSlowMode)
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
    std::cout << "  Rotate  :" << "  " << end - beg << "ms" << endl;
}

void robotic::StopLongMove(int axisID, int dir)
{
    //if (ui.ckboxIsLong->isChecked())
    {
        HRIF_LongJogL(0, 0, axisID, dir, 0);
    }
    g_RobticMove = false;
}

void robotic::InitPos()
{
    //double listData[] = { 0, 400, 600, 180.000, 0, -67.5 };
    // QStringList  listData = QString("-10, 300, 500, -180.000, -0, -73").split(",");
    // if (listData.count() != 6) return;

    // 定义空间目标位置
    double dX = m_InitPosData[0]; double dY = m_InitPosData[1];; double dZ = m_InitPosData[2];
    double dRx = m_InitPosData[3]; double dRy = m_InitPosData[4]; double dRz = m_InitPosData[5];
    // 定义关节目标位置
    double dTargetJ1 = m_InitPosData[0]; double dTargetJ2 = m_InitPosData[1];
    double dTargetJ3 = m_InitPosData[2]; double dTargetJ4 = m_InitPosData[3];
    double dTargetJ5 = m_InitPosData[4]; double dTargetJ6 = m_InitPosData[5];

    //逆解后进行运动（建议尽可能使用waypoint接口而不是使用waypointRel）
    // 定义运动类型
    int nMoveType = 1;//0：关节运动  1：直线运动
    // 定义工具坐标变量
    string sTcpName = "TCP";
    // 定义用户坐标变量
    string sUcsName = "Base";
    // 定义运动速度
    double dVelocity = VelocityNormal;
    // 定义运动加速度
    double dAcc = AccNormal;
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

bool robotic::ReadActPos(double& dX, double& dY, double& dZ,
    double& dRx, double& dRy, double& dRz, bool readTool)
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
    
    long beg = clock();
    int nRet;
    // 读取当前实际位置信息
    if (readTool||isDefaultTcp)
    {
        nRet = HRIF_ReadActPos(0, 0, dX, dY, dZ, dRx, dRy, dRz, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6, dTcp_X, dTcp_Y,
            dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz, dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz);
    }
    else
    {
        // 定义工具坐标变量
        dTcp_X = m_Tcp[0]; dTcp_Y = m_Tcp[1]; dTcp_Z = m_Tcp[2];
        dTcp_Rx = m_Tcp[3]; dTcp_Ry = m_Tcp[4]; dTcp_Rz = m_Tcp[5];
        nRet = HRIF_ReadActJointPos(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6);
        nRet = HRIF_GetForwardKin(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6,
            dTcp_X, dTcp_Y, dTcp_Z, dTcp_Rx, dTcp_Ry, dTcp_Rz, dUcs_X, dUcs_Y, dUcs_Z, dUcs_Rx, dUcs_Ry, dUcs_Rz,
            dX, dY, dZ, dRx, dRy, dRz);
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

bool robotic::ReadActPos(double Pos[6], bool readTool)
{
    return ReadActPos(Pos[0], Pos[1], Pos[2],
        Pos[3], Pos[4], Pos[5], readTool);
}

bool robotic::ReadActPosJ(double& dJ1, double& dJ2, double& dJ3, double& dJ4, double& dJ5, double& dJ6)
{
    // 读取关节命令位置
    int nRet = HRIF_ReadActJointPos(0, 0, dJ1, dJ2, dJ3, dJ4, dJ5, dJ6);
    if (nRet == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool robotic::ReadActPosJ(double PosJ[6])
{
    return ReadActPosJ(PosJ[0], PosJ[1], PosJ[2],
        PosJ[3], PosJ[4], PosJ[5]);
}

bool robotic::GetInverseKin(std::vector<double> dJ, std::vector<double> Pos, std::vector<double>& dTargetJ)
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

void robotic::Camera2Base(vector<double> dCamera_cl, vector<double> Tcp_b, vector<double>& dTcp_b)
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

void robotic::Camera2Base(double dCamera_cl[6], double Tcp_b[6], double dTcp_b[6])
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

void robotic::Tcp2Base(double Pos_t[6], double tcpPos[6], double Pos_b[6])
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

void robotic::Base2Tcp(double Pos_b[6], double tcpPos[6], double Pos_t[6])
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
    cout << Pos_b[0] << "," << Pos_b[1] << "," << Pos_b[2] << "," << Pos_b[3] << "," << Pos_b[4] << "," << Pos_b[5] << endl;
    cout << tcpPos[0] << "," << tcpPos[1] << "," << tcpPos[2] << "," << tcpPos[3] << "," << tcpPos[4] << "," << tcpPos[5] << endl;
    cout << Pos_t[0] << "," << Pos_t[1] << "," << Pos_t[2] << "," << Pos_t[3] << "," << Pos_t[4] << "," << Pos_t[5] << endl;
}

void robotic::PoseSub(double Pose1[6], double Pose2[6])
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

void robotic::Transfer_CameraToOCT(double x_c, double y_c, double z_c, double& x_o, double& y_o, double& z_o, 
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
void robotic::Transfer_OCTToBaseRel(double x_o, double y_o, double z_o, double tcpPos[6], double& x_rel_b, double& y_rel_b, double& z_rel_b,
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

void robotic::Transfer_OCTToBaseAbs(double x_o, double y_o, double z_o, double tcpPos[6], double& x_abs_b, double& y_abs_b, double& z_abs_b,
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
