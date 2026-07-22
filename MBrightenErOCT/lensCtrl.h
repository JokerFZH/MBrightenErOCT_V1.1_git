#pragma once
#include "..\Util\WzSerialPort.h"
#include <string>
#include <mutex>
#include <thread>
#include <atomic>

class lensCtrl :
    public WzSerialPort
{
    std::mutex mutxSend;
    float m_currentValue = 0.00f; // 存储当前液体透镜控制器的值
    
    // 连续调节相关
    std::atomic<bool> m_continueAdjusting{ false };
    std::thread* m_adjustThread = nullptr;
    float m_adjustStep = 1.0f; // 每次调节的步长
    int m_adjustInterval = 50; // 调节间隔(ms)
    
public:
    bool Start();
    bool SetCurrentValue(float data);
    float GetCurrentValue() const; // 获取当前值的接口
    bool send(std::string);
    
    // 连续调节接口
    void StartContinueAdjust(int direction); // direction: 1为增加, -1为减少
    void StopContinueAdjust();
    
    ~lensCtrl();
private:
    void ContinueAdjustThread(int direction);
};

