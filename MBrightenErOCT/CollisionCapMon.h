#pragma once
#include "../Util/WzSerialPort.h"
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

// 电容式传感器监控类：后台线程读取串口帧并解析，
// 暂时只暴露 CAP0、CAP1 两通道原始数值接口。
class CollisionCapMon : public WzSerialPort
{
public:
    // 构造函数：根据 System.xml 中 <CapSensorComPort> 打开串口
    CollisionCapMon();
    ~CollisionCapMon();

    int GetValue(); // 获取最近一次解析到的数值

private:
    void RecvThread();

    std::thread m_thread;
    std::atomic<bool> m_running{false};

    std::mutex m_valueMutex;
    int m_value{0};
};
