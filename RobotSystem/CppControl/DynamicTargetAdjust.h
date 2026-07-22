#pragma once
#ifdef CPPCONTROL_EXPORTS
#define DynamicTargetAdjustAPIDLL __declspec(dllexport) 
#else
#define DynamicTargetAdjustAPIDLL __declspec(dllimport) 
#endif

#include <iostream>
#include <vector>
#include  <string>
#include <process.h>
#include "robotic.h"
#include "SettingInfo.h"
typedef void* HANDLE;


struct SpacePoint {
    double m_data[6];
    SpacePoint(){ }
    SpacePoint(double data[])
    {
        memcpy(m_data, data, 6 * sizeof(double));
    }
    SpacePoint(std::vector <double>data)
    {
        memcpy(m_data, &data[0], 6 * sizeof(double));
    }
    bool operator ==  (const SpacePoint& other)
    {
        if(abs(other.m_data[0] - m_data[0]) < 0.000001 &&
           abs(other.m_data[1] - m_data[1]) < 0.000001 &&
           abs(other.m_data[2] - m_data[2]) < 0.000001 &&
           abs(other.m_data[3] - m_data[3]) < 0.000001 &&
           abs(other.m_data[4] - m_data[4]) < 0.000001 &&
           abs(other.m_data[5] - m_data[5]) < 0.000001)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    bool isRelativeEqual(const SpacePoint& other)
    {
        if (abs(other.m_data[0] - m_data[0]) < 0.005 &&
            abs(other.m_data[1] - m_data[1]) < 0.005 &&
            abs(other.m_data[2] - m_data[2]) < 0.005 
           // abs(other.m_data[3] - m_data[3]) < 2 &&
            //abs(other.m_data[4] - m_data[4]) < 2 &&
            //abs(other.m_data[5] - m_data[5]) < 2 )
            )
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    bool isRelativeEqual(const SpacePoint& other, float fMaxX = 0.01, float fMaxY = 0.01, float fMaxZ = 0.01, float MaxR = 0.01)
    {
        if (abs(other.m_data[0] - m_data[0]) < fMaxX &&
            abs(other.m_data[1] - m_data[1]) < fMaxZ &&
            abs(other.m_data[2] - m_data[2]) < fMaxY &&
            abs(other.m_data[3] - m_data[3]) < MaxR &&
            abs(other.m_data[4] - m_data[4]) < MaxR &&
            abs(other.m_data[5] - m_data[5]) < MaxR
            )
        {
            return true;
        }
        else
        {
            return false;
        }
    }


    SpacePoint & operator = (const SpacePoint& other)
    {
        memcpy(m_data, &other.m_data[0], 6 * sizeof(double));
        return *this;
    }

    void SetData(std::vector<double> data)
    {
        memcpy(m_data, &data[0], 6 * sizeof(double));
    }
    void SetData(double data[])
    {
        memcpy(m_data, &data[0], 6 * sizeof(double));
    }

    void printf(std::string str="")
    {
        std::cout << str<< "  clock:"<< clock()<< "  SpacePoint: " << m_data[0] << "  " << m_data[1] << "  " << m_data[2]
            << "  " << m_data[3] << "  " << m_data[4] << "  " << m_data[5] << std::endl;
    }

    void clear()
    {
        m_data[0] = 0;
        m_data[1] = 0;
        m_data[2] = 0;
        m_data[3] = 0;
        m_data[4] = 0;
        m_data[5] = 0;
    }

    bool isCleared()
    {
        if (m_data[0] == 0 &&
            m_data[1] == 0 &&
            m_data[2] == 0 &&
            m_data[3] == 0 &&
            m_data[4] == 0 &&
            m_data[5] == 0)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

};
#define TOTAL_QUEUE_NUM 2
class DahengCamera;
class DynamicTargetAdjust
{
private:
    double m_servoTime;  //机器人 路径发生频率 ，间隔时间
    double m_lookaheadTime; //前瞻平滑
    double m_imgAheadTime = 0;
    double m_delayInterruptTime;

    int  m_endCountMum;

    //SpacePoint m_pos_getimg;

    Robotic *m_robotic;
    DahengCamera* m_camera;
    //采用双队列发送
    //当前发送fifo 队列编号 0 ，1 
    int m_curFifoQueueNum;
    //当前发送fifo 位置索引 
    int m_curFifoIndex;

    int m_getPointQueueNum;//相机拍图时，机器人路径fifo 队列编号
    //int m_getPointIndex;  //相机拍图时，机器人路径的真实位置 index
    int m_interruptIndex;
    int m_endCount;
    bool IsChangeSendFIFO;
    bool IsContinuing;
   
    bool IsGetPos;
    int m_stopServoFlag; // 0:不停止  1:发放完当前路径后停止  2:立即停止

    std::vector<double> m_data[2];

    std::vector<double> m_newServoPoints;
    double m_ChangeTargetPoint[6];//改变的目标点位
    HANDLE    m_initSema;

    unsigned __int64 m_hthread;
    //HANDLE m_hthread;

    bool IsRunPath;
    
    bool IsServoTest = false;

    bool IsPushJ = false;

    SettingInfo* m_settingInfo = NULL;

    
public:
    SpacePoint m_pos_getimg;
    SpacePoint m_lastPos_getimg;
    void * m_hEventSendPath = 0;
    //SpacePoint m_posGetPicCur;
    clock_t m_frameStartTime = 0;


    DynamicTargetAdjustAPIDLL DynamicTargetAdjust();
    DynamicTargetAdjustAPIDLL void SetRobotic(Robotic* Robotic);
    DynamicTargetAdjustAPIDLL ~DynamicTargetAdjust();
    void SetCamera(DahengCamera* camera) { m_camera = camera; }
    void SetSettingInfo(SettingInfo* info) { m_settingInfo = info; }
    void Init();
    
    DynamicTargetAdjustAPIDLL void StartSendPath();

    // 0:不停止  1:立即停止，等待停止后函数返回 2:发放完当前路径后停止，函数立即返回 3:等待发放完当前路径后函数返回 ;不可在stopServo前调用机器人停止
    DynamicTargetAdjustAPIDLL void StopServo(int flag); 

    DynamicTargetAdjustAPIDLL bool IsMove();

    DynamicTargetAdjustAPIDLL int ChangeTarget(const std::vector<double> newTargetRel, bool isInputAbs = false); //isInputAbs: 0:输入相对坐标  1:输入绝对坐标
    
    //获取目标点位
    DynamicTargetAdjustAPIDLL double* GetChangeTarget();
    int getCurEndPos(SpacePoint &pos);

    DynamicTargetAdjustAPIDLL bool RecordPoint(double imgAheadTime = 0.0); //记录图像采集参考点，留到下帧图像识别使用
    DynamicTargetAdjustAPIDLL bool GetCurPoint(double imgAheadTime = 0.0); //读参考点，直接使用

private:
    int AdjustPath(std::vector<double> data);
    //int AdjustPath(double data[][6], int Num);

    static unsigned __stdcall  SendPathEvent(void* param);
    int PushPoints();
    bool checkServoPoint3IsConnect(std::vector<double> servoPoint, std::vector<double> lastServoPoint);
    int CalServoPointsN(std::vector<double> startPos, std::vector<double> dstPos, std::vector<double>& newServoPointsN);
    int CalServoPointsN(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<double>& newServoPointsN);

    int CalServoPointsJ(std::vector<double> startPosJ, std::vector<double> dstPosJ, std::vector<double>& newServoJPointsN);
    int CalServoPointsJ(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<double>& newServoPointsN);

    //计算静止点位开始的运动轨迹
    //ROBOTICAPIDLL int CalServoPoints(std::vector<double> startPos, std::vector<double> dstPos, std::vector<std::vector<double>>& ServoPoints);
    //计算从正在运动的上一轨迹中插入的新轨迹
    //ROBOTICAPIDLL int CalServoPoints(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints);
    //ROBOTICAPIDLL bool ChangeServoPoints(std::vector<std::vector<double>> lastServoPoints, int interruptNum, std::vector<double> dstPos, std::vector<std::vector<double>>& newServoPoints);
};