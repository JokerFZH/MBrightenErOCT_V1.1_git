#include "pch.h"
#include "DynamicTargetAdjust.h"
#include <process.h>
#include <windows.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <thread>
#include "DahengCamera.h"
#include "winbase.h"
#include "SemMgr.h"
using namespace std;

DynamicTargetAdjust::DynamicTargetAdjust()
{
    m_initSema = CreateSemaphore(NULL, 1, 1, NULL);
    m_hthread = 0;
    Init();
}

DynamicTargetAdjust::~DynamicTargetAdjust()
{
    
}

void DynamicTargetAdjust::SetRobotic(Robotic* Robotic)
{
    m_robotic = Robotic;

    ////周期：6    前：18
    //AccNormal = m_robotic->AccNormal;
    //VelocityPrecise = m_VelocityPrecise;
    //AccPrecise      = m_robotic->AccPrecise;
   // m_servoTime = m_robotic->m_servoTime;
    m_servoTime = 0.006;//0.010
    m_lookaheadTime = 0.036; //0.100          
    m_delayInterruptTime = 0.090; //重复
    
    double Pos[6];
    m_robotic->ReadActPos(Pos, false);
    m_pos_getimg.SetData(&Pos[0]);

    m_hEventSendPath = CreateEvent(0, FALSE, FALSE, NULL);//创建事件句柄,且为非激发状态
}

void DynamicTargetAdjust::Init()
{
    SemMgr sem(m_initSema);
    if (m_settingInfo != NULL && (m_settingInfo->debugFlag & BIT4) != 0)
    {
        cout << "Init():" << "isRunPath:" << IsRunPath << ", m_curFifoQueueNum:" << m_curFifoQueueNum << endl;
    }
    
    //m_hthread = 0;
    m_curFifoQueueNum = -1;
    m_curFifoIndex = 0;
    //m_getPointIndex = -1;
    m_interruptIndex = -1;
    m_endCount = 0;
    IsRunPath = false;
    IsContinuing = false;
    IsChangeSendFIFO = false;
    m_data[0].clear();
    m_data[1].clear();
}

// 0:不停止    1:立即停止，等待停止后返回 2:发放完当前路径后停止 3:等待发放完当前路径后返回
void DynamicTargetAdjust::StopServo(int flag) 
{
    std::cout << "StopServo:  " << flag << std::endl;
    if (!IsRunPath)
    {
        return;
    }

    //while (IsChangeSendFIFO && flag > 1)
    //{
    //    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    //}

    if ((m_settingInfo->debugFlag & BIT4) != 0)
    {
        std::cout << "StopServo:  " << flag << std::endl;
    }

    m_stopServoFlag = flag;

    if (flag == 1)
    {
        long beg = clock();
        long end = clock();
        while (IsRunPath == true)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            end = clock();
            if (end - beg > 4000)
            {
                break;
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(int(m_lookaheadTime * 1000)));
        //m_robotic->Stop();
    }
    if (flag == 3)
    {
        long beg = clock();
        long end = clock();
        while (IsRunPath == true)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            end = clock();
            if (end - beg > 1e4)
            {
                break;
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(int(m_lookaheadTime * 1000)));
    }

    return;
}
bool DynamicTargetAdjust::IsMove()
{
    if (IsRunPath)
    {
        if (m_endCount > (m_lookaheadTime / m_servoTime+3) && !IsChangeSendFIFO)
        {
            return false;
        }
        else
        {
            return true;
        }
    }
    else
    {
        return !m_robotic->IsBlendingDone();
    }
}

int DynamicTargetAdjust::AdjustPath(std::vector<double> data)
{
    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        printf("AdjustPath Begin :%ld\n", clock() - m_frameStartTime);
    }

    int tempEndCount = m_endCount;
    int preNum = (m_delayInterruptTime + m_lookaheadTime + m_imgAheadTime) / m_servoTime;

    //可能存在m_interruptIndex + tempEndCount - preNum  < 0的情况
    preNum = m_interruptIndex + tempEndCount - preNum < 0 ? m_interruptIndex + tempEndCount : preNum;

    int writeFifoQueueNum = (m_curFifoQueueNum + 1)% TOTAL_QUEUE_NUM;

    if (m_interruptIndex == -1) //当前没有在发放的点位
    {
        m_data[writeFifoQueueNum].resize(data.size());
        memcpy((void *) & m_data[writeFifoQueueNum][0], (void*)&data[0], data.size() * sizeof(double));
    }
    else
    {
        m_data[writeFifoQueueNum].resize(data.size() + preNum * 6);
        for (int i = 0; i < preNum; i++)
        {
            //int n = min((m_interruptIndex + tempEndCount - preNum + i) * 6, (int)m_data[m_curFifoQueueNum].size() - 6);
            if ((m_interruptIndex + tempEndCount - preNum + i) * 6 > (int)m_data[m_curFifoQueueNum].size() - 6)
            {
                preNum = i;
                break;
            }
            memcpy(&m_data[writeFifoQueueNum][i * 6], &m_data[m_curFifoQueueNum][(m_interruptIndex + tempEndCount - preNum + i) * 6], 6 * sizeof(double));
        }
        m_data[writeFifoQueueNum].resize(data.size() + preNum * 6);
        memcpy(&m_data[writeFifoQueueNum][preNum * 6], &data[0], data.size() * sizeof(double));
    }

    if (m_data[writeFifoQueueNum][m_data[writeFifoQueueNum].size() - 4] == 0)
    {
        int d = 0;
    }

    int dataLen = data.size();
    memcpy(m_ChangeTargetPoint, &data[dataLen - 6], sizeof(double) * 6);
    

    IsChangeSendFIFO = true;

    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "AdjustPath End :   " << clock() << std::endl;
    }

    return 0;
}
//
//int DynamicTargetAdjust::AdjustPath(double data[][6], int Num)
//{
//    int preNum = (m_delayInterruptTime + m_lookaheadTime + m_imgAheadTime) / m_servoTime;
//    int writeFifoQueueNum = (m_curFifoQueueNum + 1) % TOTAL_QUEUE_NUM;
//
//    //可能存在m_interruptIndex - preNum  < 0的情况
//    preNum = m_interruptIndex + m_endCount - preNum < 0 ? m_interruptIndex + m_endCount : preNum;
//
//    if (m_interruptIndex == -1) //当前没有在发放的点位
//    {
//        m_data[writeFifoQueueNum].resize(Num * 6);
//        memcpy(&m_data[writeFifoQueueNum][0], &data[0][0], Num * 6 * sizeof(double));
//    }
//    else
//    {
//        m_data[writeFifoQueueNum].resize((Num + preNum) * 6);
//        memcpy(&m_data[writeFifoQueueNum][0], &m_data[m_curFifoQueueNum][(m_interruptIndex + m_endCount - preNum) * 6], (preNum - m_endCount) * 6 * sizeof(double));
//        for (int i = 0;i < m_endCount;i++)
//        {
//
//        }
//        memcpy(&m_data[writeFifoQueueNum][preNum * 6], &data[0][0], Num * 6 * sizeof(double));
//    }
//
//    IsChangeSendFIFO = true;
//
//    return 0;
//}

bool DynamicTargetAdjust::RecordPoint(double imgAheadTime )
{
    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "RecordPoint Begin :   " << clock() << std::endl;
    }
    if (m_lastPos_getimg.isCleared())
    {
        m_robotic->ReadActPos(m_lastPos_getimg.m_data, false);
        m_pos_getimg = m_lastPos_getimg;
    }
    else
    {
        m_pos_getimg = m_lastPos_getimg;
        m_robotic->ReadActPos(m_lastPos_getimg.m_data, false);
    }

    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "RecordPoint End :   " << clock() << std::endl;
    }

    return true;
}

bool DynamicTargetAdjust::GetCurPoint(double imgAheadTime)
{
    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "GetCurPoint Begin :   " << clock() << std::endl;
    }

    /*if (IsMove())
    {
        IsGetPos = false;
        return false;
    }
    else
    {
        IsGetPos = true;
    }*/

    //m_imgAheadTime = imgAheadTime;
    //int aheadNum = (m_lookaheadTime + imgAheadTime) / m_servoTime;
    //m_getPointQueueNum = m_curFifoQueueNum; //记录拍照时对应FIFO，避免后续计算新轨迹时FIFO被切换
    //int tempCurFifoIndex = m_curFifoIndex;
    ////int last = m_getPointIndex;//调试用
    //static double Pos[6];
    //if (IsRunPath && m_getPointQueueNum != -1)
    //{
    //    if (tempCurFifoIndex >= aheadNum) //该点大于前置点数，实际位置对应在轨迹中或轨迹终点
    //    {
    //        if (m_endCount < aheadNum)
    //        {
    //            m_pos_getimg.SetData(&m_data[m_getPointQueueNum][(tempCurFifoIndex + m_endCount - aheadNum) * 6]); 
    //        }
    //        else
    //        {
    //            m_pos_getimg.SetData(&m_data[m_getPointQueueNum][(tempCurFifoIndex) * 6]);
    //        }
    //    }
    //    else //该点小于前置点数，运动未开始或实际位置对应在上一轨迹中
    //    {
    //        if (m_interruptIndex == -1) //没有上一条轨迹，运动未开始
    //        {
    //            m_pos_getimg.SetData(&m_data[m_getPointQueueNum][0]);
    //        }
    //        else if ((m_getPointIndex + tempCurFifoIndex - aheadNum) * 6 < m_data[(m_getPointQueueNum + TOTAL_QUEUE_NUM - 1) % TOTAL_QUEUE_NUM].size()) //上条轨迹中
    //        {
    //            m_pos_getimg.SetData(&m_data[(m_getPointQueueNum + TOTAL_QUEUE_NUM - 1) % TOTAL_QUEUE_NUM][(m_getPointIndex + tempCurFifoIndex - aheadNum) * 6]);
    //        }
    //        else //上条轨迹终点
    //        {
    //            m_pos_getimg.SetData(&m_data[(m_getPointQueueNum + TOTAL_QUEUE_NUM - 1) % TOTAL_QUEUE_NUM][m_data[(m_getPointQueueNum + TOTAL_QUEUE_NUM - 1) % TOTAL_QUEUE_NUM].size() - 6]);
    //        }
    //    }
    //    m_getPointIndex = tempCurFifoIndex + m_endCount;
    //}
    //else
    //{
    //    m_getPointIndex = -1; //用于标记非运动（伺服）状态
    //}
    //curIndex = m_getPointIndex;
    //std::cout << "m_pos_getimg: " << m_pos_getimg.m_data[0] << "," << m_pos_getimg.m_data[1] << "," << m_pos_getimg.m_data[2] << std::endl;
    //std::cout << "SendIndex_getPoint: " << m_getPointIndex << std::endl;

    //获取当前坐标
    if (!IsServoTest)
    {
        //if (IsPushJ)
        //{
        //    m_robotic->ReadActPosJ(Pos);
        //}
        //else
        //{
        //    m_robotic->ReadActPos(Pos);
        //}
        m_robotic->ReadActPos(m_pos_getimg.m_data, false);
        m_lastPos_getimg.clear();
        std::cout << "m_pos_getimg: " << m_pos_getimg.m_data[0] << "," << m_pos_getimg.m_data[1] << "," << m_pos_getimg.m_data[2]
            << "," << m_pos_getimg.m_data[3] << "," << m_pos_getimg.m_data[4] << "," << m_pos_getimg.m_data[5] << std::endl;
        //std::cout << "SetData begin :   " << clock() << std::endl;
        
    }

    //m_robotic->ReadActPos(Pos);
    //std::cout << "m_pos_getimg: " << m_pos_getimg.m_data[0] << "," << m_pos_getimg.m_data[1] << "," << m_pos_getimg.m_data[2]<<"," << m_pos_getimg.m_data[3]<<"," << m_pos_getimg.m_data[4]
    //    << "  ReadActPos : " << Pos[0] << "," << Pos[1] << "," << Pos[2] << "," << Pos[3] << "," << Pos[4] << "  SendIndex_getPoint:" << m_getPointIndex
    //    << std::endl;
    //m_pos_getimg.SetData(&Pos[0]);

    //if (abs(m_pos_getimg.m_data[4]) > 3)
    //{
    //    int dd = 231321;
    //}

    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "GetCurPoint End :   " << clock() << std::endl;
    }

    return true;
}


int DynamicTargetAdjust::ChangeTarget(const std::vector<double> newTargetRel, bool isInputAbs)
{
    /*if (!IsGetPos)
    {
        return 8;
    }*/
    SemMgr sem(m_initSema);

    if (IsChangeSendFIFO)
    {
        
        if ((m_settingInfo->debugFlag & BIT4) != 0)
        {
            std::cout << "ChangeTarget: IsChangeSendFIFO: ";
        }

        if (IsContinuing || (m_data[0].size() == 0 && m_data[1].size() == 0))
        {
            m_curFifoQueueNum = -1;
            m_curFifoIndex = 0;
            //m_getPointIndex = -1;
            m_interruptIndex = -1;
            m_endCount = 0;
            IsRunPath = false;

            IsChangeSendFIFO = false;
            m_data[0].clear();
            m_data[1].clear();

            if ((m_settingInfo->debugFlag & BIT4) != 0)
            {
                std::cout << "IsContinuing " << std::endl;
            }
        }
        else
        {
            if ((m_settingInfo->debugFlag & BIT4) != 0)
            {
                std::cout << "Return Error" << std::endl;
            }
            return 8;
        }
    }

    try {

        if ((m_settingInfo->debugFlag & BIT1) != 0)
        {
            std::cout << "ChangeTarget Begin :   " << clock() << std::endl;
        }

        if (newTargetRel.size() != 6)
        {
            std::cout << "input data size error! " << clock() << std::endl;
            return 7;
        }
        int nret;
        int tempFifoQueueNum;
        std::vector<double> newTarget(newTargetRel); //待转换的坐标，若输入为绝对坐标则无需转换
        
        m_newServoPoints.clear();


        if (!isInputAbs) // 输入相对坐标
        {
            if (m_pos_getimg.isCleared())
            {
                std::cout << "reference position not exist! " << clock() << std::endl;
                return 9;
            }

            std::vector<double> tcpPos{ m_pos_getimg.m_data, m_pos_getimg.m_data + 6 };

            //m_robotic->Transfer_OCTToBaseAbs(newTargetRel[0], newTargetRel[1], newTargetRel[2], tcpPos,
            //    newTarget[0], newTarget[1], newTarget[2], 0, 0, 0);
            // m_robotic->Camera2Base(newTargetRel, tcpPos, newTarget);
            //tcpPos:自定义Tcp位置
            //newTarget：40000？
            m_robotic->MoveRel2dTcp(newTargetRel, tcpPos, newTarget);
        }
        else  //输入绝对坐标
        {
            if (newTarget.size() != 6)
            {
                return 7;
            }
        }



        //判断新目标位置是否与当前轨迹目标位置不同，调试时仅作位置判断
        if (IsRunPath && m_endCount < (m_lookaheadTime / m_servoTime + 1))
        {
            //机器人运动状态下，初步位置比较
            SpacePoint preEndPos;
            if (getCurEndPos(preEndPos) == 0)
            {
                SpacePoint sp;
                sp.SetData(newTarget);

                if (preEndPos.isRelativeEqual(sp, 0.02, 0.02, 0.02))
                {
                    if ((m_settingInfo->debugFlag & BIT3) != 0)
                    {
                        preEndPos.printf("Traj Dst Pre: ");
                        sp.printf("Traj Dst Cur(not changed): ");
                    }
                    return 0;
                }
                else
                {
                    if ((m_settingInfo->debugFlag & BIT3) != 0)
                    {
                        preEndPos.printf("Traj Dst Pre: ");
                        sp.printf("Traj Dst Cur(changed): ");
                    }
                }
            }
        }
        else
        {
            //机器人停止状态下，根据配置精度位置比较
            SpacePoint sp;
            sp.SetData(newTarget);
            SpacePoint preEndPos;
            if (getCurEndPos(preEndPos) == 0)
            {
                if (preEndPos.isRelativeEqual(sp, 0.01, 0.01, 0.01, 1))
                {
                    if ((m_settingInfo->debugFlag & BIT3) != 0)
                    {
                        preEndPos.printf("Traj Dst Pre: ");
                        sp.printf("Traj Dst Cur(not changed): ");
                    }
                    return 0;
                }
                if ((m_settingInfo->debugFlag & BIT3) != 0)
                {
                    preEndPos.printf("Traj Dst Pre: ");
                    sp.printf("Traj Dst Cur(changed): ");
                }
            }
            else
            {
                if ((m_settingInfo->debugFlag & BIT3) != 0)
                {
                    printf("No Traj Dst Pre, ");
                    sp.printf("Traj Dst Cur(changed): ");
                }
                
            }
        }

        //避免相机读点到计算过程中FIFO被切换
        //if (m_getPointQueueNum != m_curFifoQueueNum)
        //{
        //    return 100;
        //}

        m_interruptIndex = m_curFifoIndex + m_endCount + (m_delayInterruptTime / m_servoTime); //赋值必须在位置比较之后
        if (m_curFifoQueueNum == -1)
        {
            m_interruptIndex = -1; //用于标记非运动（伺服）状态
        }
        //避免计算过程中切换FIFO
        if (m_curFifoQueueNum == -1 && m_interruptIndex != -1)
        {
            return 101;
        }
        else
        {
            tempFifoQueueNum = m_curFifoQueueNum;
        }

        int calDecision;
        if (m_interruptIndex == -1) //未运动，中断点位置等于当前位置或获取图片位置
        {
            calDecision = 0;
            if (m_pos_getimg.isCleared() || IsContinuing)  //若此时上次伺服异常退出则重新读取起点位置
            {
                double lastPoint[6];
                m_robotic->ReadActPos(lastPoint, false);
                nret = CalServoPointsN(std::vector<double>(lastPoint, lastPoint + 6), newTarget, m_newServoPoints);
            }
            else
            {
                std::vector<double> lastPoint(&m_pos_getimg.m_data[0], &m_pos_getimg.m_data[0] + 6);
                nret = CalServoPointsN(lastPoint, newTarget, m_newServoPoints);
            }
        }
        else if (m_interruptIndex * 6 < (signed int)m_data[tempFifoQueueNum].size() - 6) //中断点在轨迹中间
        {
            calDecision = 10;
            std::vector<std::vector<double>> lastServoPoints;
            for (int i = m_interruptIndex - 1; i <= m_interruptIndex + 1; i++)
            {
                std::vector<double> lastPoint(&m_data[tempFifoQueueNum][i * 6], &m_data[tempFifoQueueNum][i * 6] + 6);
                lastServoPoints.push_back(lastPoint);
            }
            nret = CalServoPointsN(lastServoPoints, 1, newTarget, m_newServoPoints);
        }
        else if (m_interruptIndex * 6 == (signed int)m_data[tempFifoQueueNum].size() - 6) //断点在轨迹终点，从结束的静止点开始计算新轨迹
        {
            calDecision = 20;
            std::vector<double> lastPoint(&m_data[tempFifoQueueNum][m_interruptIndex * 6], &m_data[tempFifoQueueNum][m_interruptIndex * 6] + 6);
            nret = CalServoPointsN(lastPoint, newTarget, m_newServoPoints);
        }
        else //断点在轨迹结束后,将断点前移至轨迹终点
        {
            calDecision = 30;
            m_interruptIndex = (signed int)m_data[tempFifoQueueNum].size() / 6 - 1;
            std::vector<double> lastPoint(&m_data[tempFifoQueueNum][m_interruptIndex * 6], &m_data[tempFifoQueueNum][m_interruptIndex * 6] + 6);
            nret = CalServoPointsN(lastPoint, newTarget, m_newServoPoints);
        }
        if (nret == 0)
        {
            AdjustPath(m_newServoPoints);
        }
        else
        {
            cout << "ChangeTarget Error!" << endl;
        }
        if ((m_settingInfo->debugFlag & BIT4) != 0)
        {
            std::cout << "ChangeTarget: " << tempFifoQueueNum << ", " << m_interruptIndex << ", " << calDecision << std::endl;
        }
        if ((m_settingInfo->debugFlag & BIT1) != 0)
        {
            std::cout << "ChangeTarget End :   " << m_curFifoQueueNum << "  " <<
                tempFifoQueueNum << "  " << m_interruptIndex << "  " << clock() << std::endl;
        }
        return nret;
    }
    catch (exception ex)
    {
        std::cout << "DynamicTargetAdjust::ChangeTarget  catch error:  " << ex.what() << std::endl;
        return 102;
    }
}

double* DynamicTargetAdjust::GetChangeTarget()
{
    return m_ChangeTargetPoint;
}

unsigned __stdcall  DynamicTargetAdjust::SendPathEvent(void* param)
{
    DynamicTargetAdjust* obj = (DynamicTargetAdjust*)param;
    do
    {
        if ((obj->m_settingInfo->debugFlag & BIT4) != 0)
        {
            std::cout << "WaitForSingleObject beg " << std::endl;
        }
        WaitForSingleObject(obj->m_hEventSendPath, INFINITE);//控制挂起，运行


        if ((obj->m_settingInfo->debugFlag & BIT4) != 0)
        {
            std::cout << "WaitForSingleObject end " << std::endl;
        }
        int res = obj->PushPoints(); 
        if ((obj->m_settingInfo->debugFlag & BIT4) != 0)
        {
            std::cout << "PushPoints return: " << res << std::endl;
        }
        //if ((res != 0 && res < 10)) //若异常退出，则继续上一次未完成的运动
        //{
        //    obj->IsContinuing = true;
        //    if ((obj->m_settingInfo->debugFlag & BIT4) != 0)
        //    {
        //        std::cout << "Continue Servo: ";
        //    }
        //    //obj->GetCurPoint();
        //    if (obj->ChangeTarget(std::vector<double>(obj->m_ChangeTargetPoint, obj->m_ChangeTargetPoint + 6), 1) == 0)
        //    {
        //        SetEvent(obj->m_hEventSendPath);
        //        //obj->IsRunPath = true;
        //        //std::this_thread::sleep_for(std::chrono::milliseconds(100));
        //    }
        //    else
        //    {
        //        if ((obj->m_settingInfo->debugFlag & BIT4) != 0)
        //        {
        //            std::cout << "Continue Servo ChangeTarget error! " << std::endl;
        //        }
        //        //obj->Init();
        //        break;
        //    }
        //}
    } while (true);
    obj->m_hthread = 0;
    return 0;
}

void DynamicTargetAdjust::StartSendPath()
{
    if ((m_settingInfo->debugFlag & BIT4) != 0)
    {
        std::cout << "StartSendPath:  IsRunPath = " << IsRunPath << ", m_hthread = " << m_hthread <<  std::endl;
    }

    if (!IsRunPath)
    {
        IsRunPath = true;
        if (m_hthread != 0)
        {
            SetEvent(m_hEventSendPath);
            //IsRunPath = true;
        }
        else
        {
            //WaitForSingleObject((HANDLE)m_hthread, INFINITE); //等待线程退出
            //HANDLE m_hthread;
            SetEvent(m_hEventSendPath);
            m_hthread = _beginthreadex(NULL, 0, &DynamicTargetAdjust::SendPathEvent, this, 0, NULL);
            SetThreadPriority((HANDLE)m_hthread, THREAD_PRIORITY_TIME_CRITICAL);

            //IsRunPath = true;
        }
    }
}

bool DynamicTargetAdjust::checkServoPoint3IsConnect(std::vector<double> servoPoint, std::vector<double> lastServoPoint)
{

    //last    clock:58835  SpacePoint: 108.311  283.862  490.54  179.992  -0.006  -22.547
//cur    clock : 58836  SpacePoint : 108.337  283.965  490.564 - 179.996 - 0.006 - 22.559

    if (abs(servoPoint[0] - lastServoPoint[0]) > 1.5 * m_robotic->VelocityPrecise * m_servoTime
        || abs(servoPoint[1] - lastServoPoint[1]) > 1.5 * m_robotic->VelocityPrecise * m_servoTime
        || abs(servoPoint[2] - lastServoPoint[2]) > 1.5 * m_robotic->VelocityPrecise * m_servoTime
        //|| abs(servoPoint[3] - lastServoPoint[3]) > 1.5 * m_robotic->AngleVelocityPrecise * m_servoTime
        //|| abs(servoPoint[4] - lastServoPoint[4]) > 1.5 * m_robotic->AngleVelocityPrecise * m_servoTime
        //|| abs(servoPoint[5] - lastServoPoint[5]) > 1.5 * m_robotic->AngleVelocityPrecise * m_servoTime
        )
    {
        return false;
    }
    for (int i = 3; i < 6; ++i)
    {
        if (abs(servoPoint[i] + lastServoPoint[i]) < abs(servoPoint[i])) //+179.992 处 -180
        {
            if ((180 * 2 - abs(servoPoint[i]) - abs(lastServoPoint[i])) > 1.5 * m_robotic->AngleVelocityPrecise * m_servoTime)
            {
                return false;
            }
        }
        else
        {
            if (abs(servoPoint[i] - lastServoPoint[i]) > 1.5 * m_robotic->AngleVelocityPrecise * m_servoTime)
            {
                return false;
            }
        }
    }
    return true;
}

int DynamicTargetAdjust::PushPoints()
{
    try
    {
        IsRunPath = true;
        IsContinuing = false;
        SpacePoint sp;
        SpacePoint spTmp;
        std::vector<double> lastServoPoint(6);

        if (m_stopServoFlag == 1)
        {
            std::cout << "Servo Interrupted " << std::endl;
            Init();
            m_stopServoFlag = 0;
            return 0;
        }

        if (!IsServoTest)
        {
            if (!m_robotic->StartServo(m_servoTime, m_lookaheadTime))
            {
                std::cout << "StartServo failed! " << std::endl;
                Init();
                return 1;
            }
        }
        //IsRunPath = true;

        clock_t startTime = clock(); //ms 
        clock_t preTime = startTime - m_servoTime * 1000;
        clock_t currentTime;
        int count = 0;
        m_endCount = 0;
        //m_camera->TriggerSoftware(2);
        do
        {
            if (m_stopServoFlag == 1)
            {
                std::cout << "Servo Interrupted " << std::endl;
                m_stopServoFlag = 0;
                break;
            }

            // cout << "BeginTime: " << clock() << endl;
            if (IsChangeSendFIFO)
            {
                m_endCount = 0;
                IsChangeSendFIFO = false;
                int NewQueueNum = (m_curFifoQueueNum + 1) % TOTAL_QUEUE_NUM;
                if (m_curFifoQueueNum == -1 || m_data[m_curFifoQueueNum].size() == 0)
                {
                    m_curFifoQueueNum = NewQueueNum;
                    m_curFifoIndex = 0;
                }
                else if (m_data[m_curFifoQueueNum].size() != 0)
                {
                    if (m_curFifoIndex * 6 >= m_data[m_curFifoQueueNum].size())
                    {
                        m_curFifoQueueNum = NewQueueNum;
                        m_curFifoIndex = 0;
                    }
                    else
                    {
                        int delayNum = (m_delayInterruptTime + m_lookaheadTime + m_imgAheadTime) / m_servoTime + 10;
                        sp.SetData(&m_data[m_curFifoQueueNum][m_curFifoIndex * 6]);
                        int i = 0;
                        for (i = 0; i < delayNum; ++i)
                        {
                            spTmp.SetData(&m_data[NewQueueNum][i * 6]);
                            if (sp == spTmp)
                            {
                                //std::cout <<"clock "<<clock()<< "  m_getPointIndex:" << m_getPointIndex<< "  at index: " << i << "  from     " << m_curFifoQueueNum << "  to   " << NewQueueNum << std::endl;
                                if ((m_settingInfo->debugFlag & BIT1) != 0)
                                {
                                    std::cout << "clock " << clock() << "  at index: " << i << "  from     " << m_curFifoQueueNum << "  to   " << NewQueueNum << std::endl;
                                    string str = "Change Fifo:   " + to_string(clock()) + "\n";
                                    std::cout << str;
                                    //std::cout << "Change Fifo:   " << clock() << std::endl;
                                }

                                m_curFifoQueueNum = NewQueueNum;
                                m_curFifoIndex = i;
                                break;
                            }
                        }
                        if (i == delayNum)
                        {
                            std::cout << "  not find insert index         " << std::endl;
                        }
                    }
                }

                //切换失败
                if (m_curFifoQueueNum != NewQueueNum)
                {
                    std::cout << " 发送队列 切换失败! " << std::endl; //！与"之间需加空格或改为!，否则可能引起编译错误
                    Init();
                    return 2;
                }
                else
                {
                    if ((m_settingInfo->debugFlag & BIT4) != 0)
                    {
                        std::cout << "Fifo changed " << m_hthread << std::endl;
                    }
                    //m_endCount = 0;
                }
            }

            std::vector<double> servoPoint;
            servoPoint.resize(6);
            if (m_curFifoQueueNum == -1)
            {
                int ddd = 90;
                std::cout << " error:  m_curFifoQueueNum == -1 "  << std::endl;
                Init();
                return 3;
            }
            memcpy(&servoPoint[0], &m_data[m_curFifoQueueNum][m_curFifoIndex * 6], sizeof(double) * 6);


            //范围检测
            //if (abs(servoPoint[0]) > 500 || abs(servoPoint[1] - 500) > 250 || abs(servoPoint[2] - 400) > 250
            //    || abs(servoPoint[3] + 90) > 30 || abs(servoPoint[4]) > 45 || abs(servoPoint[5]) > 100) //范围设定需随工具坐标系改动
            //{
            //    SpacePoint prt(servoPoint);
            //    std::cout << "Pushed data out of range!  ";
            //    prt.printf();
            //    
            //    Init();
            //    return 4;
            //}

            //连续性检测
            if (count == 0)
            {
                double pos[6];
                if (IsPushJ)
                {
                    m_robotic->ReadActPosJ(pos);
                }
                else
                {
                    m_robotic->ReadActPos(pos, false);
                }
                memcpy(&lastServoPoint[0], &pos[0], sizeof(double) * 6);
            }
            if (!checkServoPoint3IsConnect(servoPoint, lastServoPoint))
            {
                std::cout << " 发送数据不连续! " << std::endl;
                SpacePoint last(lastServoPoint);
                last.printf("last  ");
                SpacePoint cur(servoPoint);
                cur.printf("cur  ");
                Init();
                return 5;
            }
            else
            {
                memcpy(&lastServoPoint[0], &servoPoint[0], sizeof(double) * 6);
            }
            int ret = 0;


            //发送数据
            //cout << "pushTime: " << clock() << endl;
            if (!IsServoTest)
            {
                int dif = clock() - preTime;
                if ((m_settingInfo->debugFlag & BIT3) != 0 && dif > m_servoTime * 3000)
                {
                    std::cout << "Beg PushServo Timeout: " << dif << std::endl;
                }

                if ((m_settingInfo->debugFlag & BIT5) != 0)
                {
                    double pos[6];
                    m_robotic->ReadActPos(pos, false);
                    SpacePoint cur111(pos);
                    cur111.printf("cur point: ");
                    //SpacePoint push(servoPoint);
                    //push.printf("cur push: ");
                }
                

                if (IsPushJ)
                {
                    ret = m_robotic->PushServoJ(servoPoint);
                }
                else
                {
                    ret = m_robotic->PushServoP(servoPoint, true);
                }

                dif = clock() - preTime;
                if ((m_settingInfo->debugFlag & BIT3) != 0 && dif > m_servoTime * 3000)
                {
                    std::cout << "End PushServo Timeout: " << dif << "  ret="<< ret<< std::endl;
                }

            }

            if ((m_settingInfo->debugFlag & BIT4) != 0)
            {
                SpacePoint push(servoPoint);

                std::cout << "PushServo Ret:" << ret << " Push: [" << m_curFifoQueueNum << "]" << "[" << m_curFifoIndex << "/" << m_data[m_curFifoQueueNum].size() / 6 << "]";
                push.printf("    cur push: ");
            }

            else if ((m_settingInfo->debugFlag & BIT1) != 0)
            {
                std::ofstream outFile("../log/ServoPoints/ServoPoints.csv", std::ios::app);
                outFile << servoPoint[0] << "," << servoPoint[1] << "," << servoPoint[2] << ","
                    << servoPoint[3] << "," << servoPoint[4] << "," << servoPoint[5] << std::endl;
                outFile.close();
            }

            if (ret != 0)
            {
                std::cout << "PushServo Return Error: " << ret << std::endl;
                Init();
                return ret;
            }


            //bool nRet = m_robotic->IsBlendingDone();
            //if (nRet != 0)
            //{
            //    std::cout << "IsBlendingDone " << nRet << std::endl;
            //}

            //判断是否发送完成
            if (m_curFifoIndex * 6 + 6 < m_data[m_curFifoQueueNum].size())
            {
                m_curFifoIndex++;
            }
            else
            {
                if (m_stopServoFlag >= 2 && !IsChangeSendFIFO)
                {
                    std::cout << "Servo Finished " << std::endl;
                    m_stopServoFlag = 0;
                    break;
                }
                m_endCount++;

            }



            //等待时间
            while (true)
            {
                currentTime = clock();
                if (currentTime - preTime > m_lookaheadTime * 1000)
                {
                    //if ((m_settingInfo->debugFlag & BIT3) != 0)
                    {
                        std::cout << "ServoTimeOut: " << currentTime - startTime << std::endl;
                    }
                    Init();
                    return 6;
                }
                if ((currentTime - startTime) >= (m_servoTime * (count + 1) * 1000))
                {
                    // std::cout <<"currentTime: "<< currentTime<< "   currentTime - startTime: " <<     currentTime - startTime << std::endl;
                    break;
                }
                if (m_curFifoIndex <= 3)
                {
                    break;
                }
                std::this_thread::sleep_for(std::chrono::microseconds(100));
            }
            preTime = currentTime;
            count++;
            // cout << "endTime: " << clock() << endl;
        } while (true);

        if (IsServoTest)
        {
            m_pos_getimg.SetData(&m_data[m_curFifoQueueNum][m_curFifoIndex * 6 - 6]);
        }

        Init();
    }
    catch (exception ex)
    {
        cout << " PushPoints error:" << ex.what() << std::endl;
        return 4444;
    }
    return 0;
}

int DynamicTargetAdjust::getCurEndPos(SpacePoint& pos)
{
    if (IsRunPath && m_curFifoQueueNum !=-1)
    {
        pos.SetData(&m_data[m_curFifoQueueNum][m_data[m_curFifoQueueNum].size()-6]);
        return 0;
    }
    else
    {
        return 1;
    }
}


int DynamicTargetAdjust::CalServoPointsN(std::vector<double> startPos, std::vector<double> dstPos, std::vector<double>& newServoPointsN)
{
    if (IsPushJ)
    {
        double data[6];
        m_robotic->ReadActPosJ(data);
        std::vector<double> PosJ(&data[0],&data[0] + 6);
        std::vector<double> startPosJ(6);
        std::vector<double> dstPosJ(6);
        m_robotic->GetInverseKin(PosJ, startPos, startPosJ);
        m_robotic->GetInverseKin(PosJ, dstPos, dstPosJ);
        int nret = CalServoPointsJ(startPosJ, dstPosJ, newServoPointsN);
        return nret;
    }


    double direct[6];
    double dist[6];       //前三个为距离，后三个为角度
    double accTime_1[6];    //前三个为线速度加速时间，后三个为角速度加速时间
    double accTime_2[6];
    double velTime[6];
    double totalTime[6];
    double Vel[6];
    double Vel_max = m_robotic->VelocityPrecise;  //最大速度
    double AngleVel_max = m_robotic->AngleVelocityPrecise;
    double Acc_1[6];
    double Acc_2[6];
    double Vel_0[6] = { 0, 0, 0 ,0 ,0, 0 };
    char flag[6];
    double dist_comb = DBL_MIN + sqrt(pow(dstPos[0] - startPos[0],2) + pow(dstPos[1] - startPos[1], 2) + pow(dstPos[2] - startPos[2], 2));

    //分析各轴运动情况
    for (int i = 0; i < 6; i++)
    {
        dist[i] = dstPos[i] - startPos[i];
        direct[i] = dist[i] > 0 ? 1 : -1;
        dist[i] = dist[i] * direct[i];
        if (i < 3)
        {
            Vel[i] = m_robotic->VelocityPrecise * dist[i] / dist_comb + DBL_MIN;
            Acc_1[i] = m_robotic->AccPrecise * dist[i] / dist_comb + DBL_MIN;
            Acc_2[i] = m_robotic->AccPrecise * dist[i] / dist_comb + DBL_MIN;
        }
        else
        {
            Vel[i] = m_robotic->AngleVelocityPrecise;
            Acc_1[i] = m_robotic->AngleAccPrecise;
            Acc_2[i] = m_robotic->AngleAccPrecise;

            if (abs(dstPos[i] - startPos[i]) > 180)//避免起点与终点角度跳变
            {
                dstPos[i] = dstPos[i] < 0 ? (dstPos[i] + 360) : dstPos[i];
                startPos[i] = startPos[i] < 0 ? (startPos[i] + 360) : startPos[i];
                dist[i] = dstPos[i] - startPos[i];
                direct[i] = dist[i] > 0 ? 1 : -1;
                dist[i] = dist[i] * direct[i];
            }
        }

        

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
        totalTime[i] = accTime_1[i] + velTime[i] + accTime_2[i];
    }

    // 计算各轴轨迹
    int count = 0;
    double t = 0;
    int countmax = (int)(*std::max_element(totalTime, totalTime + 6) / m_servoTime + 1e-6) + 1;
    newServoPointsN.resize(countmax * 6);
    double(*newServoPoints)[6];
    newServoPoints = (double(*)[6]) & newServoPointsN[0];

    while (t <= *std::max_element(totalTime, totalTime + 6))
    {
        for (int i = 0; i < 6; i++)
        {
            if (t <= accTime_1[i])
            {
                newServoPoints[count][i] = startPos[i] + (Vel_0[i] * t + 0.5 * Acc_1[i] * t * t) * direct[i];
            }
            else if (t > accTime_1[i] && t <= (accTime_1[i] + velTime[i]))
            {
                newServoPoints[count][i] = startPos[i] + (Vel[i] * t - 0.5 * Acc_1[i] * accTime_1[i] * accTime_1[i]) * direct[i];
            }
            else if (t > accTime_1[i] + velTime[i] && t <= totalTime[i])
            {
                newServoPoints[count][i] = dstPos[i] - (0.5 * Acc_2[i] * (totalTime[i] - t) * (totalTime[i] - t)) * direct[i];
            }
            else
            {
                newServoPoints[count][i] = dstPos[i];
            }

            //检测路径规划正确性避免运动失控
            if (count != 0)
            {
                if ((i < 3 && abs(newServoPoints[count][i] - newServoPoints[count - 1][i]) > 1.2 * Vel_max * m_servoTime)
                    ||(i >= 3 && abs(newServoPoints[count][i] - newServoPoints[count - 1][i]) > 1.2 * AngleVel_max * m_servoTime
                        && (360-abs(newServoPoints[count][i] - newServoPoints[count - 1][i])) > 1.2 * AngleVel_max * m_servoTime))
                {
                    std::cout << "CalServoPoints error!" << std::endl;
                    return 2;
                }
            }

            //避免角度计算结果超出范围
            if (i >= 3)
            {
                newServoPoints[count][i] = newServoPoints[count][i] > 180 ? (newServoPoints[count][i] - 360) : newServoPoints[count][i];
            }
        }

        t = t + m_servoTime;
        count++;
    }

    if (count == 0)
    {
        return 3;
    }

    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "CalServoPoints End :   " << clock() << std::endl;
    }

    if (newServoPointsN[newServoPointsN.size() - 4] == 0)
    {
        int d = 0;
    }

    return 0;
}

int DynamicTargetAdjust::CalServoPointsN(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<double>& newServoPointsN)
{
    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "CalServoPoints Begin :   " << clock() << std::endl;
    }

    const int n = 6;
    char flag[n]; //记录运动情况分支

    double dist[n]; //断点至新目标距离
    double direct[n]; //断点至新目标方向
    double Vel_0[n]; //运动至断点时速度

    double Vel[n]; 
    double Vel_max = m_robotic->VelocityPrecise;  //最大速度
    double AngleVel_max = m_robotic->AngleVelocityPrecise;
    double Acc_1[n]; //初速度至匀速的最大加速度
    double Acc_2[n]; //匀速减为零的最大反向加速度

    double accTime_1[n]; //加速时间
    double accTime_2[n]; //减速时间
    double velTime[n]; //匀速时间
    double totalTime[n];

    //三个方向分别讨论运动情况，然后同时计算
    for (int i = 0; i < n; i++) //Ji
    {
        //在各轴设定固定最大速度及加速度；
        ////考虑起点到终点向量在各轴的映射大小和方向分配各轴方向最大速度和加速度； //分配策略可再优化，如考虑旧轨迹断点后的某一点
        //运动情况讨论中以映射方向为正方向，重新定义距离和初速度正负符号，此外方向不再参与计算，计算路径时再考虑运动距离乘以方向；
        //为方便描述和区分，以下注释中加速减速仅指代加速度是否为正方向，与初速度方向无关，如加速过程可能包含负速度减小至零再反向增大过程；

        if (i < 3)
        {
            Vel[i] = m_robotic->VelocityPrecise;
            Acc_1[i] = m_robotic->AccPrecise;
            Acc_2[i] = m_robotic->AccPrecise;
        }
        else
        {
            Vel[i] = m_robotic->AngleVelocityPrecise;
            Acc_1[i] = m_robotic->AngleAccPrecise;
            Acc_2[i] = m_robotic->AngleAccPrecise;

            if (abs(dstPos[i] - lastServoPoints[interruptNum][i]) > 180)//避免起点与终点角度跳变
            {
                dstPos[i] = dstPos[i] < 0 ? (dstPos[i] + 360) : dstPos[i];
                lastServoPoints[interruptNum][i] = lastServoPoints[interruptNum][i] < 0 ? (lastServoPoints[interruptNum][i] + 360) : lastServoPoints[interruptNum][i];
            }

            if (abs(lastServoPoints[interruptNum + 1][i] - lastServoPoints[interruptNum - 1][i]) > 180)//避免初速度计算错误
            {
                lastServoPoints[interruptNum + 1][i] = lastServoPoints[interruptNum + 1][i] < 0 ? (lastServoPoints[interruptNum + 1][i] + 360) : lastServoPoints[interruptNum + 1][i];
                lastServoPoints[interruptNum - 1][i] = lastServoPoints[interruptNum - 1][i] < 0 ? (lastServoPoints[interruptNum - 1][i] + 360) : lastServoPoints[interruptNum - 1][i];
            }
        }

        dist[i] = dstPos[i] - lastServoPoints[interruptNum][i];
        direct[i] = dist[i] > 0 ? 1 : -1;
        dist[i] = dist[i] * direct[i];
        Vel_0[i] = (lastServoPoints[interruptNum + 1][i] - lastServoPoints[interruptNum - 1][i]) * (0.5 / m_servoTime) * direct[i];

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
    int countmax = (int)(*std::max_element(totalTime, totalTime + n) / m_servoTime + 1e-6) + 1;
    newServoPointsN.resize(countmax * 6);
    double(*newServoPoints)[6];
    newServoPoints = (double(*)[6]) & newServoPointsN[0];

    while (t <= *std::max_element(totalTime, totalTime + n))
    {
        for (int i = 0; i < n; i++)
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


            //检测路径规划正确性避免运动失控
            if (count != 0)
            {
                if ((i < 3 && abs(newServoPoints[count][i] - newServoPoints[count - 1][i]) > 1.2 * Vel_max * m_servoTime)
                    || (i >= 3 && abs(newServoPoints[count][i] - newServoPoints[count - 1][i]) > 1.2 * AngleVel_max * m_servoTime
                        && (360 - abs(newServoPoints[count][i] - newServoPoints[count - 1][i])) > 1.2 * AngleVel_max * m_servoTime))
                {
                    std::cout << "CalServoPoints error!" << std::endl;
                    return 2;
                }
            }

            //避免角度计算结果超出范围
            if (i >= 3)
            {
                newServoPoints[count][i] = newServoPoints[count][i] > 180 ? (newServoPoints[count][i] - 360) : newServoPoints[count][i];
            }
        }


        t = t + m_servoTime;
        count++;
    }

    if (count == 0)
    {
        return 3;
    }

    return 0;

    if ((m_settingInfo->debugFlag & BIT1) != 0)
    {
        std::cout << "CalServoPoints End :   " << clock() << std::endl;
    }

    if (newServoPointsN[newServoPointsN.size() - 4] == 0)
    {
        int d = 0;
    }

    return 0;
}



int DynamicTargetAdjust::CalServoPointsJ(std::vector<double> startPosJ, std::vector<double> dstPosJ, std::vector<double>& newServoJPointsN)
{
    const int n = 6;
    double Velm = m_robotic->VelocityPrecise /50;
    double Acc = m_robotic->AccPrecise / 50; 

    char flag[n]; //记录运动情况分支

    double dist[n]; //断点至新目标距离
    double direct[n]; //断点至新目标方向
    double Vel_0[n]; //运动至断点时速度

    double Vel[n]; //最大速度
    double Acc_1[n]; //初速度至匀速的最大加速度
    double Acc_2[n]; //匀速减为零的最大反向加速度

    double accTime_1[n]; //加速时间
    double accTime_2[n]; //减速时间
    double velTime[n]; //匀速时间
    double totalTime[n];

    //6个关节分别讨论运动情况，然后同时计算
    for (int i = 0; i < n; i++) //Ji
    {
        //在各轴设定固定最大速度及加速度；
        ////考虑起点到终点向量在各轴的映射大小和方向分配各轴方向最大速度和加速度； //分配策略可再优化，如考虑旧轨迹断点后的某一点
        //运动情况讨论中以映射方向为正方向，重新定义距离和初速度正负符号，此外方向不再参与计算，计算路径时再考虑运动距离乘以方向；
        //为方便描述和区分，以下注释中加速减速仅指代加速度是否为正方向，与初速度方向无关，如加速过程可能包含负速度减小至零再反向增大过程；
        dist[i] = dstPosJ[i] - startPosJ[i];
        direct[i] = dist[i] > 0 ? 1 : -1;
        dist[i] = dist[i] * direct[i];
        Vel_0[i] = 0;

        Acc_1[i] = Acc;
        Acc_2[i] = Acc;
        Vel[i] = Velm;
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
    int countmax = (int)(*std::max_element(totalTime, totalTime + n) / m_servoTime + 1e-6) + 1;
    newServoJPointsN.resize(countmax * 6);
    double(*newServoPoints)[6];
    newServoPoints = (double(*)[6]) & newServoJPointsN[0];

    while (t <= *std::max_element(totalTime, totalTime + n))
    {
        for (int i = 0; i < n; i++)
        {
            if (t <= accTime_1[i])
            {
                newServoPoints[count][i] = startPosJ[i] + (Vel_0[i] * t + 0.5 * Acc_1[i] * t * t) * direct[i];
            }
            else if (t > accTime_1[i] && t <= (accTime_1[i] + velTime[i]))
            {
                newServoPoints[count][i] = startPosJ[i] + (Vel[i] * t - 0.5 * Acc_1[i] * accTime_1[i] * accTime_1[i]) * direct[i];
            }
            else if (t > accTime_1[i] + velTime[i] && t <= totalTime[i])
            {
                newServoPoints[count][i] = dstPosJ[i] - (0.5 * Acc_2[i] * (totalTime[i] - t) * (totalTime[i] - t)) * direct[i];
            }
            else
            {
                newServoPoints[count][i] = dstPosJ[i];
            }
        }

        //检测路径规划正确性避免运动失控
        if (count != 0)
        {
            if (abs(newServoPoints[count][0] - newServoPoints[count - 1][0]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][1] - newServoPoints[count - 1][1]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][2] - newServoPoints[count - 1][2]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][3] - newServoPoints[count - 1][3]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][4] - newServoPoints[count - 1][4]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][5] - newServoPoints[count - 1][5]) > 1.2 * Velm * m_servoTime)
            {
                std::cout << "CalServoPoints error!" << std::endl;
                return 2;
            }
        }

        t = t + m_servoTime;
        count++;
    }

    if (count == 0)
    {
        return 3;
    }

    return 0;
}


int DynamicTargetAdjust::CalServoPointsJ(std::vector<std::vector<double>> lastServoJPoints, int interruptNum, std::vector<double> dstPosJ, std::vector<double>& newServoJPointsN)
{
    const int n = 6;
    double Velm = m_robotic->VelocityPrecise / 50;  
    double Acc = m_robotic->AccPrecise / 50;;

    char flag[n]; //记录运动情况分支

    double dist[n]; //断点至新目标距离
    double direct[n]; //断点至新目标方向
    double Vel_0[n]; //运动至断点时速度

    double Vel[n]; //最大速度
    double Acc_1[n]; //初速度至匀速的最大加速度
    double Acc_2[n]; //匀速减为零的最大反向加速度

    double accTime_1[n]; //加速时间
    double accTime_2[n]; //减速时间
    double velTime[n]; //匀速时间
    double totalTime[n];

    //三个方向分别讨论运动情况，然后同时计算
    for (int i = 0; i < n; i++) //Ji
    {
        //在各轴设定固定最大速度及加速度；
        ////考虑起点到终点向量在各轴的映射大小和方向分配各轴方向最大速度和加速度； //分配策略可再优化，如考虑旧轨迹断点后的某一点
        //运动情况讨论中以映射方向为正方向，重新定义距离和初速度正负符号，此外方向不再参与计算，计算路径时再考虑运动距离乘以方向；
        //为方便描述和区分，以下注释中加速减速仅指代加速度是否为正方向，与初速度方向无关，如加速过程可能包含负速度减小至零再反向增大过程；
        dist[i] = dstPosJ[i] - lastServoJPoints[interruptNum][i];
        direct[i] = dist[i] > 0 ? 1 : -1;
        dist[i] = dist[i] * direct[i];
        Vel_0[i] = (lastServoJPoints[interruptNum + 1][i] - lastServoJPoints[interruptNum - 1][i]) * (0.5 / m_servoTime) * direct[i];

        Acc_1[i] = Acc;
        Acc_2[i] = Acc;
        Vel[i] = Velm;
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
    int countmax = (int)(*std::max_element(totalTime, totalTime + n) / m_servoTime + 1e-6) + 1;
    newServoJPointsN.resize(countmax * 6);
    double(*newServoPoints)[6];
    newServoPoints = (double(*)[6]) & newServoJPointsN[0];

    while (t <= *std::max_element(totalTime, totalTime + n))
    {
        for (int i = 0; i < n; i++)
        {
            if (t <= accTime_1[i])
            {
                newServoPoints[count][i] = lastServoJPoints[interruptNum][i] + (Vel_0[i] * t + 0.5 * Acc_1[i] * t * t) * direct[i];
            }
            else if (t > accTime_1[i] && t <= (accTime_1[i] + velTime[i]))
            {
                newServoPoints[count][i] = lastServoJPoints[interruptNum][i] + (Vel[i] * t - 0.5 * Acc_1[i] * accTime_1[i] * accTime_1[i]) * direct[i];
            }
            else if (t > accTime_1[i] + velTime[i] && t <= totalTime[i])
            {
                newServoPoints[count][i] = dstPosJ[i] - (0.5 * Acc_2[i] * (totalTime[i] - t) * (totalTime[i] - t)) * direct[i];
            }
            else
            {
                newServoPoints[count][i] = dstPosJ[i];
            }
        }

        //检测路径规划正确性避免运动失控
        if (count != 0)
        {
            if (abs(newServoPoints[count][0] - newServoPoints[count - 1][0]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][1] - newServoPoints[count - 1][1]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][2] - newServoPoints[count - 1][2]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][3] - newServoPoints[count - 1][3]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][4] - newServoPoints[count - 1][4]) > 1.2 * Velm * m_servoTime
                || abs(newServoPoints[count][5] - newServoPoints[count - 1][5]) > 1.2 * Velm * m_servoTime)
            {
                std::cout << "CalServoPoints error!" << std::endl;
                return 2;
            }
        }

        t = t + m_servoTime;
        count++;
    }

    if (count == 0)
    {
        return 3;
    }

    return 0;
}




/*
int DynamicTargetAdjust::CalServoPoints(std::vector<double> startPos, std::vector<double> dstPos, std::vector<std::vector<double>>& ServoPoints)
{
    double Vel = m_robotic->VelocityPrecise;
    double Acc = m_robotic->AccPrecise;
    double accTime = Vel / Acc; //加速运动时间 单位 秒
    double velTime = 0; //匀速运动时间

    double dist_x = dstPos[0] - startPos[0];
    double dist_y = dstPos[1] - startPos[1];
    double dist_z = dstPos[2] - startPos[2];
    double dist = sqrt(dist_x * dist_x + dist_y * dist_y + dist_z * dist_z);

    if (dist == 0)
    {
        return 1;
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
            if (abs(ServoPoints[count][0] - ServoPoints[count - 1][0]) > Vel * m_servoTime
                || abs(ServoPoints[count][1] - ServoPoints[count - 1][1]) > Vel * m_servoTime
                || abs(ServoPoints[count][2] - ServoPoints[count - 1][2]) > Vel * m_servoTime)
            {
                std::cout << "CalServoPoints error!" << std::endl;
                return 2;
            }
        }

        t = t + m_servoTime;
        count++;
    }
    return 0;
}
*/
/*
int DynamicTargetAdjust::CalServoPoints(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints)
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
        return 1;
    }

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

        Acc_1[i] = m_robotic->AccPrecise;
        Acc_2[i] = m_robotic->AccPrecise;
        Vel[i] = m_robotic->VelocityPrecise;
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
    while (t <= *std::max_element(totalTime, totalTime + 3))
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
            if (abs(newServoPoints[count][0] - newServoPoints[count - 1][0]) > 1.2 * Vel[0] * m_servoTime
                || abs(newServoPoints[count][1] - newServoPoints[count - 1][1]) > 1.2 * Vel[1] * m_servoTime
                || abs(newServoPoints[count][2] - newServoPoints[count - 1][2]) > 1.2 * Vel[2] * m_servoTime)
            {
                std::cout << "CalServoPoints error!" << std::endl;
                newServoPoints.clear();
                return 2;
            }
        }

        t = t + m_servoTime;
        count++;
    }

    if (count == 0)
    {
        newServoPoints.clear();
        return 3;
    }

    return 0;
}
*/

/*
bool DynamicTargetAdjust::ChangeServoPoints(std::vector<std::vector<double>> ServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints)
{
    return CalServoPoints(ServoPoints, interruptNum, dstPos, newServoPoints);
}
*/