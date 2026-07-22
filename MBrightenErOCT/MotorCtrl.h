#pragma once
#ifndef __RefArmCtrl__h__
#define __RefArmCtrl__h__
#include "../CANLibraryWrapper/CANWrapper.h" 

#include <queue>
#include<time.h>
#include <list>
#include <map>
typedef signed char         INT8, * PINT8;
typedef signed short        INT16, * PINT16;
typedef signed int          INT32, * PINT32;
typedef signed __int64      INT64, * PINT64;
typedef unsigned char       UINT8, * PUINT8;
typedef unsigned short      UINT16, * PUINT16;
typedef unsigned int        UINT32, * PUINT32;
typedef unsigned __int64    UINT64, * PUINT64;
//class CANWrapper;
class PosInfo {
public:
    PosInfo(int pos) {
        m_clk = clock(); m_Pos = pos;
    }
    clock_t m_clk;
    int    m_Pos;
};

class MotorCtrl
{

public:
    CANWrapper* canWrapper;
    MotorCtrl(unsigned int customCANID);
    ~MotorCtrl();
    //机械回零
    void GoZero(int flag);

    //查询位置
    int  GetCurPos();

    void Stop();
    void EnableMotor();
    void SetMotorTorque();
    void SetMotorAcceleration();

    bool getPos(long long clk, int& pos);
    bool getPos(double index_radio, int& pos);
    bool getPos(double index_radio, int distance, int& pos);
    bool getPos(double index_radio, double distance, double& pos);
    bool WaitLastAbsPosArrived(int cmd=0xffff);

    bool EnablePositionFeedback();

    bool getPosV2(long long clk, int& pos);
	//到绝对位置 
//flag 1:同步运动
	int GotoAbsPos(int pos, int flag);

    //到绝对位置 需要手动反馈
    int GotoAbsPosNF(int pos, int flag);

	//启动限位
	int  EnableLimitSwitch();
	//关闭限位
	int  DisableLimitSwitch();

    int SetMaxPos(int pos);
    //-1 负向；1 正向
    int  StartContinueMove(int dir);
	//到相对对位置
	int  GotoRelPos(int pos, int flag);
    bool CheckRelPos(int pos)
	{
		if (m_curPos[canID - 1] + pos > m_maxPulseCnt || m_curPos[canID - 1] + pos < 0)
		{
			return false;
		}
		return true;
	}

	bool isMove()
	{

	}

    bool GetDeviceState() {return m_DeviceState;}

public:
    std::map<long long, int> GetCurPosMap();
    //记录最近读取的坐标：最大个数
    int LIST_POS_MAX_CNT = 4000;
    //回零速度
    int SPEED_ZERO = 18000;
    //运动速度
    int m_speedMove = 18000;//运动速度
    //
    int m_maxPulseCnt = 50000;
    int m_acc = 30000;//加速度

    //校准脉冲数
    int CalibrationPulse = 35000;

	// 螺距
	float m_ScrewPitch = 2.54;
private:
    void addPos(int pos);
    std::list< PosInfo> m_lstPos;
    //    // 固定设备和CAN参数 
    unsigned int deviceType = 4;  // 设备类型  
    unsigned int deviceIndex = 0; // 设备索引  
    unsigned int canIndex = 1;    // CAN通道  
    unsigned int canID;      // CAN id

    unsigned long defaultAccCode = 0x80000008; // 接受码  
    unsigned long defaultAccMask = 0xFFFFFFFF; // 掩码  
    UINT8 defaultTiming0 = 0x00;               // Timing参数  
    UINT8 defaultTiming1 = 0x1C;

    void ParseCANMessages();
    void AddCANData(const unsigned char* data, size_t length);
    int ParsePosition(const unsigned char* response);
    bool WaitUntilResponse(uint32_t key, int timeoutMs);

	void DisablePositionFeedback(bool isWait);

    uint32_t m_lastKey = 0;
    //当前位置
    static int m_curPos[3];

    bool stopParsingThread = false;
    bool m_DeviceState;
};

#endif // !__RefArmCtrl__h__