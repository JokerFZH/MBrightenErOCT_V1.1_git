#include "lensCtrl.h"
#include <string>
#include <iostream>
#include <chrono>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>

static log4cplus::Logger g_lensLogger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("lensCtrl"));

bool lensCtrl::send(std::string cmdStr)
{
	clock_t pre = clock();
	std::lock_guard<std::mutex> lock(mutxSend);
	WzSerialPort::send(cmdStr.c_str(), cmdStr.size());
	char recData[128] = { '0','0' };
	receive(recData, 4);
	LOG4CPLUS_DEBUG(g_lensLogger, "lensCtrl::send: " << clock() - pre);
	std::string resStr(recData);
	if (resStr == "OK\r\n")
	{
		LOG4CPLUS_DEBUG(g_lensLogger, "lensCtrl ack OK");
		return true;
	}
	else if (resStr == "ERROR\r\n")
	{
		LOG4CPLUS_ERROR(g_lensLogger, "lensCtrl ack ERROR");
	}
	else {
		char recData[128] = { '0','0' };
		receive(recData, 3);
	}

	return false;
}

bool lensCtrl::Start()
{
	std::string cmdStr = "Start\r\n";
	bool result = send(cmdStr);
	if (result) {
		m_currentValue = 0.00f; // 启动后初始化为默认值
	}
    return result;
}


bool lensCtrl::SetCurrentValue(float data)
{
	if (data < -120 || data>120)
	{
		return false;
	}
	std::string cmdStr = "SETCURRENT="+std::to_string(data)+"\r\n";
	bool result = send(cmdStr);
	if (result) {
		m_currentValue = data; // 只有发送成功时才更新当前值
	}
	return result;
}

float lensCtrl::GetCurrentValue() const
{
	return m_currentValue;
}

void lensCtrl::StartContinueAdjust(int direction)
{
	// 如果已经在调节中，先停止
	if (m_continueAdjusting) {
		StopContinueAdjust();
	}

	m_continueAdjusting = true;
	
	// 启动连续调节线程
	if (m_adjustThread != nullptr) {
		if (m_adjustThread->joinable()) {
			m_adjustThread->join();
		}
		delete m_adjustThread;
	}
	
	m_adjustThread = new std::thread(&lensCtrl::ContinueAdjustThread, this, direction);
}

void lensCtrl::StopContinueAdjust()
{
	m_continueAdjusting = false;
	
	if (m_adjustThread != nullptr) {
		if (m_adjustThread->joinable()) {
			m_adjustThread->join();
		}
		delete m_adjustThread;
		m_adjustThread = nullptr;
	}
}

void lensCtrl::ContinueAdjustThread(int direction)
{
	while (m_continueAdjusting)
	{
		float currentValue = GetCurrentValue();
		float newValue = currentValue + (direction * m_adjustStep);
		
		// 限制在有效范围内
		if (newValue < -120.0f) {
			newValue = -120.0f;
			m_continueAdjusting = false; // 到达边界，停止
		}
		else if (newValue > 120.0f) {
			newValue = 120.0f;
			m_continueAdjusting = false; // 到达边界，停止
		}
		
		SetCurrentValue(newValue);
		
		// 延时
		std::this_thread::sleep_for(std::chrono::milliseconds(m_adjustInterval));
	}
}

lensCtrl::~lensCtrl()
{
	StopContinueAdjust();
}