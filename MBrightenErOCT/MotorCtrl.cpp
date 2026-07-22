#include "MotorCtrl.h"
#include <cstdint>
#include <ctime>

#include <chrono>
#include <thread>
#include <mutex>  
#include <condition_variable>  
#include <cstring>  
#include <iostream>  
#include "../DataProcessor/ProcessorApi.h"
#include <array> 
#include <unordered_map>  
#include <QMutex>  
#include <map>
#include <stdexcept>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>

// 全局静态 
static std::unordered_map<uint32_t, int> m_dictionary;
//static std::mutex canQueueMutex;
//static QMutex canQueueMutex;
static int refPortPos = 0;
static int sampPortPos = 0;
static int polarizerBPos = 0;
int MotorCtrl::m_curPos[3] = {};
std::map<long long, int> m_posMap ;
std::map<long long, int> m_posSampMap ;
std::map<long long, int> m_posPolarizerBMap ;
static log4cplus::Logger g_motorLogger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("MotorCtrl"));
MotorCtrl::MotorCtrl(unsigned int customCANID) :
    canID(customCANID),
    stopParsingThread(false)
{
    canWrapper = new CANWrapper();
    if (canWrapper == nullptr)
    {
        LOG4CPLUS_FATAL(g_motorLogger, "Failed to allocate CANWrapper for CAN ID " << canID);
        throw std::runtime_error("Failed to allocate CANWrapper");
    }
    m_DeviceState = canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1);
    if (m_DeviceState)
    {
        LOG4CPLUS_INFO(g_motorLogger, "CAN device opened successfully for CAN ID " << canID);
    }
    else
    {
        LOG4CPLUS_ERROR(g_motorLogger, "CAN device open failed for CAN ID " << canID);
    }
    stopParsingThread = false;

    // 创建并启动解析线程  
    //canParseThread = std::thread([this]() { this->ParseCANMessages(); });
    //canParseThread
    if (canID == 1)
    {
        std::thread([this]() { this->ParseCANMessages(); }).detach();
    }
}

MotorCtrl::~MotorCtrl()
{
    // 通知线程终止  
    stopParsingThread = true;
    // 等待短暂时间确保线程退出  
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    canWrapper->CloseDevice(deviceType, deviceIndex);
    delete canWrapper;
}

void MotorCtrl::ParseCANMessages()
{
    VCI_CAN_OBJ canFrame[10];// = { 0 };
    
    while (!stopParsingThread) {
        // 缓存用于接收一帧数据  
        int numReceivedTotal = canWrapper->ReceiveCANFrame(canFrame, 10, deviceType, deviceIndex, canIndex);
        int numReceived = numReceivedTotal - 1;
        while(numReceived >= 0 && stopParsingThread==false)
        //for (int numReceived = 0; numReceived < numReceivedTotal;  numReceived++) 
        {
            // 检查是否是命令处理结果的数据帧  
            if (canFrame[numReceived].RemoteFlag == 0 && (canFrame[numReceived].Data[0] == 0x80))
            {
                if (canFrame[numReceived].Data[1] == 0x06 || canFrame[numReceived].Data[1] == 0x07 || canFrame[numReceived].Data[1] == 0x30
                    || canFrame[numReceived].Data[1] == 0x09 || canFrame[numReceived].Data[1] == 0x31)
                {
                    // 检查第8字节是否为成功标志（0x03）  
                    //if (canFrame[numReceived].Data[7] == 0x03)
                    {
                        // 解析位置信息并更新全局状态  
                        int parsedPos = ParsePosition(canFrame[numReceived].Data);
                        long long now = std::clock();
                        if (canFrame[numReceived].ID == 3)
                        {
                            refPortPos = parsedPos;
                            m_curPos[2] = refPortPos;
                            // 记录refPortPos和当前时间
                            m_posMap[now] = refPortPos;
                        }
                        else if (canFrame[numReceived].ID == 1)
                        {
                            sampPortPos = parsedPos;
                            m_curPos[0] = sampPortPos;
                            m_posSampMap[now] = sampPortPos;
                        }
                        else if (canFrame[numReceived].ID == 2)
                        {
                            polarizerBPos = parsedPos;
                            m_curPos[1] = polarizerBPos;
                            m_posPolarizerBMap[now] = polarizerBPos;
                        }
                    }
                }

                if (canFrame[numReceived].Data[1] == 0x6 || canFrame[numReceived].Data[1] == 0x7 || canFrame[numReceived].Data[1] == 0x30)
                {
                    //不能等待收到命令返回值！！！！！！！！！！！！！！！！
                    //DisablePositionFeedback(false);
                }
                // key (canID + 前两字节)  
                uint32_t key = ((canFrame[numReceived].ID & 0xFF) << 16) | canFrame[numReceived].Data[1];
                // 1，表示接收完成  
                m_dictionary[key] = 1;
            }
            //主动上报的信息帧
            else if (canFrame[numReceived].RemoteFlag == 0 && canFrame[numReceived].Data[0] == 0x81)
            {
                //位置反馈
                if (canFrame[numReceived].Data[1] == 0x57)
                {
                    // 解析位置信息并更新全局状态  
                    int parsedPos = ParsePosition(canFrame[numReceived].Data);
                    long long now = std::clock();
                    if (canFrame[numReceived].ID == 3)
                    {
                        refPortPos = parsedPos;
                        m_curPos[2] = refPortPos;
                        m_posMap[now] = refPortPos;
                    }
                    else if (canFrame[numReceived].ID == 1)
                    {
                        sampPortPos = parsedPos;
                        m_curPos[0] = sampPortPos;
                        m_posSampMap[now] = sampPortPos;
                    }
                    else if (canFrame[numReceived].ID == 2)
                    {
                        polarizerBPos = parsedPos;
                        m_curPos[1] = polarizerBPos;
                        m_posPolarizerBMap[now] = polarizerBPos;
                    }
                }
            }

            numReceived--;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

// 向队列添加 CAN 数据  
void MotorCtrl::AddCANData(const unsigned char* data, size_t length)
{
	if (data[1] == 0x09 || data[1] == 0x06 || data[1] == 0x07)
	{
		if (canID == 3 )
		{
			m_posMap.clear();
		}
		else if (canID == 1)
		{
			m_posSampMap.clear();
		}
		else if (canID == 2)
		{
			m_posPolarizerBMap.clear();
		}
	}

	if (data == nullptr || length < 2) return;

	// 将canID与前两个字节的数据组合成key  
	uint32_t key = ((canID & 0xFF) << 16) | data[1];
	// 0，表示发送但未接收 1，表示接收并成功
	//std::lock_guard<std::mutex> lock(canQueueMutex);
	//QMutexLocker locker(&canQueueMutex);
	m_dictionary[key] = 0;
    m_lastKey = key;
	// 如果字典超过100条，则移除最早的记录  
	if (m_dictionary.size() > 100)
	{
		m_dictionary.erase(m_dictionary.begin());
	}
}

// 解析 CAN 数据报文
int MotorCtrl::ParsePosition(const unsigned char* response)
{
    if (response == nullptr)
    {
        return -1; // 空指针保护  
    }

    // 检查长度大于等于8  
    if (sizeof(response) < 8)
    {
        return -1; // 数据长度不足  
    }

    // 解析第 4~7 字节，计算位置值 
    return response[6] |
        (response[5] << 8) |
        (response[4] << 16) |
        (response[3] << 24);
}

bool MotorCtrl::EnablePositionFeedback()
{
    // 开启位置回复,100ms
    unsigned char cmd[8] = { 0x00, 0x57, 0x00, 0x00, 0x00, 0x64, 0x00, 0x01 };
    // 解析前两个字节生成 key  
    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];
    // 存储到字典
    AddCANData(cmd, sizeof(cmd));

    // 确保设备已经打开
    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1)) {
            return false;  // 无法打开设备，直接返回
        }
    }

    // 发送开启位置回复指令
    canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    if (!WaitUntilResponse(key, 500))
    {
        std::cerr << "GoZero: 超时未收到回零响应报文，key=" << key << std::endl;
        return false; // 超时退出  
    }
    return true;
}

void MotorCtrl::DisablePositionFeedback(bool isWait)
{
	// 关闭位置回复, 1010ms
	unsigned char cmd[8] = { 0x00, 0x57, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00 };
    // 解析前两个字节生成 key  
    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];
	// 存储到字典
	AddCANData(cmd, sizeof(cmd));

	// 确保设备已经打开
	if (!canWrapper->isOpened())
	{
		if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1)) {
			return;  // 无法打开设备，直接返回
		}
	}

	// 发送关闭位置回复指令
	canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);


    if (!isWait) { return; };
    if (!WaitUntilResponse(key, 500))
    {
        std::cerr << "GoZero: 超时未收到回零响应报文，key=" << key << std::endl;
        return; // 超时退出  
    }
}

void MotorCtrl::SetMotorTorque()
{
    // 设置步进电机力矩为 0.5A 的 CAN 指令  
    unsigned char cmd[8] = { 0x00, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));

    // 确保设备已经打开  
    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1)) {
            return;  // 无法打开设备，直接返回  
        }
    }

    // 发送设置力矩的指令  
    canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);
}

void MotorCtrl::EnableMotor()
{
	// 电机使能的 CAN 指令  
	unsigned char cmd[8] = { 0x00, 0x31, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00 };

	// 存储到字典  
	AddCANData(cmd, sizeof(cmd));

	// 确保设备已经打开  
	if (!canWrapper->isOpened())
	{
		if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1)) {
			return;  // 无法打开设备，直接返回  
		}
	}
    //EnablePositionFeedback();
	// 发送使能指令  
	canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);
    WaitLastAbsPosArrived();
}

void MotorCtrl::SetMotorAcceleration()
{
    unsigned char acc_high = static_cast<unsigned char>((m_acc >> 8) & 0xFF);
    unsigned char acc_low = static_cast<unsigned char>(m_acc & 0xFF);

    // 步数200
    unsigned char cmd[8] = { 0x00, 0x56, 0x00, 0x00, 0x00, 0xC8, acc_high, acc_low };
    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];
    // 存储到字典
    AddCANData(cmd, sizeof(cmd));

    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(
            deviceType, deviceIndex, canIndex,
            defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
        {
            return; // 无法打开设备，直接返回
        }
    }

    // 发送设置加速度指令
    canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);
    if (!WaitUntilResponse(key, 1000))
    {
        std::cerr << "GoZero: 超时未收到回零响应报文，key=" << key << std::endl;
        return; // 超时退出  
    }
}


void MotorCtrl::GoZero(int flag)
{
    unsigned char cmd[8] = { 0x00, 0x09, 0x80, 0xFF, 0xF0, 0x00, 0x46, 0x50 };

    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
		{
            return; // 如果无法打开设备，则直接返回  
        }
    }

    // 解析前两个字节生成 key  
    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];

    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));
    // 发送回零命令  
    canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);

    // 如果 flag 为 0，则只是发送命令，不等待回零完成  
    if (flag == 0)
    {
        return;
    }

    // 等待接收到回零响应报文，超时时间 10 秒  
    if (!WaitUntilResponse(key, 20000))
    {
        std::cerr << "GoZero: 超时未收到回零响应报文，key=" << key << std::endl;
        return; // 超时退出  
    }

}

int MotorCtrl::GotoAbsPos(int pos, int flag)
{
    if (pos > m_maxPulseCnt || pos < 0)
    {
        return 1; // 检查位置范围  
    }

    // 生成绝对位置命令  
    unsigned char cmd[8];
    cmd[0] = 0x00;
    cmd[1] = 0x06;
    cmd[2] = static_cast<unsigned char>((pos >> 24) & 0xFF);
    cmd[3] = static_cast<unsigned char>((pos >> 16) & 0xFF);
    cmd[4] = static_cast<unsigned char>((pos >> 8) & 0xFF);
    cmd[5] = static_cast<unsigned char>(pos & 0xFF);
    cmd[6] = static_cast<unsigned char>((m_speedMove >> 8) & 0xFF);
    cmd[7] = static_cast<unsigned char>(m_speedMove & 0xFF);
    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];
    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));

    // 发送命令  
    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
        {
            return 1; // 无法打开设备，返回错误  
        }
    }
    if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
    {
        return 1; // 如果发送失败，返回错误  
    }
    // 如果 flag 为 0，则不等待指令响应  
    if (flag == 0)
    {
        return 0;
    }
    // 等待接收到发送指令对应的报文  
    if (!WaitUntilResponse(key, 15000)) {
        std::cerr << "GotoAbsPos: 超时未收到目标位置响应报文，key=" << key << std::endl;
        return 1; // 超时失败  
    }

    return 0;
}

int MotorCtrl::GotoRelPos(int pos, int flag)
{
    // 检查位置范围是否合法  
    if (m_curPos[canID - 1] + pos > m_maxPulseCnt || m_curPos[canID - 1] + pos < 0)
    {
        return 1; // 位置超出范围，返回错误  
    }

    // 相对位置命令帧  
    unsigned char cmd[8];
    cmd[0] = 0x00; // 帧头  
    cmd[1] = 0x07; // 命令码，表示相对位置运动  
    cmd[2] = static_cast<unsigned char>((pos >> 24) & 0xFF); // 高位位置  
    cmd[3] = static_cast<unsigned char>((pos >> 16) & 0xFF);
    cmd[4] = static_cast<unsigned char>((pos >> 8) & 0xFF);
    cmd[5] = static_cast<unsigned char>(pos & 0xFF);         // 低位位置  
    cmd[6] = static_cast<unsigned char>((m_speedMove >> 8) & 0xFF); // 高位速度  
    cmd[7] = static_cast<unsigned char>(m_speedMove & 0xFF);       // 低位速度  

    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];

    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));

    // 确保设备已经打开  
    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
        {
            return 1; // 如果无法打开设备，返回错误  
        }
    }
    // 发送相对位置指令  
    if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
    {
        return 1; // 如果发送失败，返回错误  
    }

    // 如果 flag 为 0，则不等待指令响应  
    if (flag == 0) {
        return 0;
    }
    // 等待接收到发送指令对应的报文  
    if (!WaitUntilResponse(key, 15000))
    {
        std::cerr << "GotoAbsPos: 超时未收到目标位置响应报文，key=" << key << std::endl;
        return 1; // 超时失败  
    }

    return 0;
}

int MotorCtrl::GotoAbsPosNF(int pos, int flag)
{
	if (pos > m_maxPulseCnt || pos < 0)
	{
		return 1; // 检查位置范围  
	}

	// 生成绝对位置命令  
	unsigned char cmd[8];
	cmd[0] = 0x00;
	cmd[1] = 0x06;
	cmd[2] = static_cast<unsigned char>((pos >> 24) & 0xFF);
	cmd[3] = static_cast<unsigned char>((pos >> 16) & 0xFF);
	cmd[4] = static_cast<unsigned char>((pos >> 8) & 0xFF);
	cmd[5] = static_cast<unsigned char>(pos & 0xFF);
	cmd[6] = static_cast<unsigned char>((m_speedMove >> 8) & 0xFF);
	cmd[7] = static_cast<unsigned char>(m_speedMove & 0xFF);
    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];
	// 存储到字典  
	AddCANData(cmd, sizeof(cmd));

	// 发送命令  
	if (!canWrapper->isOpened())
	{
		if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
		{
			return 1; // 无法打开设备，返回错误  
		}
	}

	if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
	{
		return 1; // 如果发送失败，返回错误  
	}
	// 如果 flag 为 0，则不等待指令响应  
	if (flag == 0)
	{
		return 0;
	}
	// 等待接收到发送指令对应的报文  
	if (!WaitUntilResponse(key, 15000)) {
		std::cerr << "GotoAbsPosWithoutFeedback: 超时未收到目标位置响应报文，key=" << key << std::endl;
		return 1; // 超时失败  
	}

	return 0;
}
int MotorCtrl::SetMaxPos(int pos)
{
    // 命令帧  
    unsigned char cmd[8];
    cmd[0] = 0x00; // 帧头  
    cmd[1] = 0x58; // 命令码，表示限位步数
    cmd[2] = static_cast<unsigned char>((pos >> 24) & 0xFF); // 高位位置  
    cmd[3] = static_cast<unsigned char>((pos >> 16) & 0xFF);
    cmd[4] = static_cast<unsigned char>((pos >> 8) & 0xFF);
    cmd[5] = static_cast<unsigned char>(pos & 0xFF);         // 低位位置  
    cmd[6] = static_cast<unsigned char>(0); // 
    cmd[7] = static_cast<unsigned char>(1); //  1：启动限位

    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];

    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));

    // 确保设备已经打开  
    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
        {
            return 1; // 如果无法打开设备，返回错误  
        }
    }

    // 发送相对位置指令  
    if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
    {
        return 1; // 如果发送失败，返回错误  
    }
    return 0;
}

int MotorCtrl::StartContinueMove(int dir)
{
    // 命令帧  
    unsigned char cmd[8];
    cmd[0] = 0x00; // 帧头  
    cmd[1] = 0x08; // 命令码，表示连续运动
    cmd[2] = static_cast<unsigned char>((dir >> 24) & 0xFF); // 高位位置  
    cmd[3] = static_cast<unsigned char>((dir >> 16) & 0xFF);
    cmd[4] = static_cast<unsigned char>((dir >> 8) & 0xFF);
    cmd[5] = static_cast<unsigned char>(dir & 0xFF);         // 低位位置  
    cmd[6] = static_cast<unsigned char>(((m_speedMove/4) >> 8) & 0xFF); // 高位速度  
    cmd[7] = static_cast<unsigned char>((m_speedMove/4) & 0xFF);       // 低位速度  

    uint32_t key = ((canID & 0xFF) << 16) | cmd[1];

    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));

    // 发送相对位置指令  
    if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
    {
        return 1; // 如果发送失败，返回错误  
    }
  //  WaitLastAbsPosArrived();
    return 0;
}

int MotorCtrl::GetCurPos()
{
    //std::cout << m_curPos[canID - 1] << std::endl;
    return m_curPos[canID - 1];
}

bool MotorCtrl::WaitLastAbsPosArrived(int cmd)
{
	uint32_t tep = cmd;
	if (cmd == 0xffff)
	{
		tep = m_lastKey;
	}
	// 固定等待15s
	return WaitUntilResponse(tep, 15000);
}

std::map<long long, int> MotorCtrl::GetCurPosMap()
{
    if (canID == 3)
    {
        return m_posMap;
    }
	else  if (canID == 1)
	{
        return m_posSampMap;
	}
	else  if (canID == 2)
	{
        return m_posPolarizerBMap;
	}
}

void MotorCtrl::Stop()
{
    // 停止运动的 CAN 指令  
    unsigned char cmd[8] = { 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

    // 存储到字典  
    AddCANData(cmd, sizeof(cmd));

    // 确保设备已经打开  
    if (!canWrapper->isOpened())
    {
        if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1)) {
            return;  // 无法打开设备，直接返回  
        }
    }

    // 发送停止指令  
    canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID);
}

bool MotorCtrl::WaitUntilResponse(uint32_t key, int timeoutMs)
{
    if (!m_DeviceState) return true;
    auto start = std::chrono::steady_clock::now();
    while (true)
    {
        {
            //std::lock_guard<std::mutex> lock(canQueueMutex);
            // 如果找不到对应 key，说明回复已经到达  
            if (m_dictionary[key] != 0)
            {
                return true;
            }
        }
        if (std::chrono::steady_clock::now() - start > std::chrono::milliseconds(timeoutMs))
        {
            std::cerr << "WaitUntilResponse: 超时等待接收报文，key=" << key << std::endl;
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void MotorCtrl::addPos(int pos)
{
    PosInfo info(pos);

    // 控制保存的最大记录数量  
    if (m_lstPos.size() >= LIST_POS_MAX_CNT)
    {
        m_lstPos.pop_front();  // 若超过限制则移除队列最早的数据  
    }

    m_lstPos.push_back(info);  // 追加新的位置信息 
}

bool MotorCtrl::getPos(long long clk, int& pos)
{
    int postest;
    bool test = getPosV2(clk,postest);

    map<long long, int> m_pos = GetCurPosMap();
    // 遍历所有记录，找到时间超过指定 clk 的第一个位置  
    for (auto iter = m_pos.begin(); iter != m_pos.end(); ++iter)
    {
        if ((*iter).first >= clk)
        {
            long long cur_clk = (*iter).first;
            int cur_pos = (*iter).second;
            long long pre_clk = (*iter).first;
            int pre_pos = (*iter).second;
            if (iter != m_pos.begin())
            {
                --iter;
                pre_clk = (*iter).first;
                pre_pos = (*iter).second;
                double radio = double(cur_clk - clk) / (cur_clk - pre_clk + 0.001);
                pos = cur_pos - int(radio * (cur_pos - pre_pos));
            }
            else {
                pos = cur_pos;
            }

            return true;  // 找到返回 true  
        }
    }
    return false;  // 未找到返回 false  
}

bool MotorCtrl::getPosV2(long long clk, int& pos)
{
    map<long long, int> m_pos = GetCurPosMap();
    size_t n = m_pos.size();
    if (n == 0) {
        throw std::runtime_error("No data points available");
    }
    else if (n == 1) {
        return m_pos[0];
    }
    else {
        // 计算线性回归参数
        double sum_t = 0.0, sum_p = 0.0, sum_tp = 0.0, sum_t2 = 0.0;
        for (const auto& dp : m_pos) {
            long long t = static_cast<long long>(dp.first);
            int p = dp.second;
            sum_t += t;
            sum_p += p;
            sum_tp += t * p;
            sum_t2 += t * t;
        }

        double denominator = n * sum_t2 - sum_t * sum_t;
        if (denominator == 0) {
            // 处理所有时间相同的情况
            return sum_p / n;
        }

        double slope = (n * sum_tp - sum_t * sum_p) / denominator;
        double intercept = (sum_p - slope * sum_t) / n;

        pos = slope * clk + intercept;
    }

}
// 重载：图像所在的位置和电机所在位置在数组中的下标成比例
bool MotorCtrl::getPos(double index_radio, int& pos)
{
    // 确定比例的下标位置  
    int listSize = m_lstPos.size();
    int targetIndex = static_cast<int>(index_radio * listSize);

    // 遍历队列直到目标下标  
    int currentIndex = 0;
    for (auto iter = m_lstPos.begin(); iter != m_lstPos.end(); ++iter)
    {
        if (currentIndex == targetIndex)
        {
            
        }
        currentIndex++;
    }
    return false;  // 未找到或比例无效  
}

// 重载：没有记录电机过程位置，直接按比例反推电机位置
bool MotorCtrl::getPos(double index_radio, int distance, int& pos)
{
    pos = distance * index_radio;
    return true;
}

// 重载：没有记录电机过程位置，直接按比例反推电机位置
bool MotorCtrl::getPos(double index_radio, double distance, double& pos)
{
    pos = distance * index_radio;
    return true;
}

// 设置最大限位
int MotorCtrl::EnableLimitSwitch()
{
	// 启动限位（21000脉冲）  
	unsigned char cmd[8] = { 0x00, 0x58, 0x00, 0x00, 0x52, 0x08, 0x00, 0x01 };

	uint32_t key = ((canID & 0xFF) << 16) | cmd[1];

	// 存储到字典  
	AddCANData(cmd, sizeof(cmd));

	// 确保设备已经打开  
	if (!canWrapper->isOpened())
	{
		if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
		{
			return 1; // 如果无法打开设备，返回错误  
		}
	}

	// 发送启动限位指令  
	if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
	{
		return 1; // 如果发送失败，返回错误  
	}
	return 0;
}

// 关闭最大限位
int MotorCtrl::DisableLimitSwitch()
{
	// 关闭限位  
	unsigned char cmd[8] = { 0x00, 0x58, 0x00, 0x00, 0x52, 0x08, 0x00, 0x00 };

	uint32_t key = ((canID & 0xFF) << 16) | cmd[1];

	// 存储到字典  
	AddCANData(cmd, sizeof(cmd));

	// 确保设备已经打开  
	if (!canWrapper->isOpened())
	{
		if (!canWrapper->OpenDevice(deviceType, deviceIndex, canIndex, defaultAccCode, defaultAccMask, defaultTiming0, defaultTiming1))
		{
			return 1; // 如果无法打开设备，返回错误  
		}
	}

	// 发送关闭限位指令  
	if (canWrapper->SendCANFrame(cmd, sizeof(cmd), deviceType, deviceIndex, canIndex, canID) == 0)
	{
		return 1; // 如果发送失败，返回错误  
	}
	return 0;
}