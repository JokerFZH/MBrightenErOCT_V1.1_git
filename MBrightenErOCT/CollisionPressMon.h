#pragma once
#include "../Util/WzSerialPort.h"
#include <thread>
#include <atomic>
#include <mutex>
#include <string>

// 压力传感器监控类，独立线程持续读取串口报文，
// 提供 CH0、CH1 两通道的原始 ADC 值获取接口。
class CollisionPressMon : public WzSerialPort
{
public:
    // 构造函数会自动打开串口(COM12 115200-8-N-1)并启动接收线程
    CollisionPressMon();

    // 析构函数负责停止线程并关闭串口
    ~CollisionPressMon();

    // 获取最近一次解析出的 CH0/CH1 数值（线程安全）
    int GetCH0Value();
    int GetCH1Value();

private:
    // 串口接收解析线程函数
    void RecvThread();

    std::thread m_thread;
    std::atomic<bool> m_running{false};

    std::mutex m_valueMutex;
    int m_ch0Value{0};
    int m_ch1Value{0};
};

