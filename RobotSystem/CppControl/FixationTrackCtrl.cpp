#include "FixationTrackCtrl.h"
#include <iostream>

#include <iostream>

#undef RC_INVOKED
#include <thread>
#include <chrono>


#define RC_INVOKED


typedef unsigned char      uint8_t;
FixationTrackCtrl* FixationTrackCtrl::_instance = NULL;
// 将十进制数转换为每两位分隔的十六进制数组，确保数组长度为2
void decimalToHexArray(int decimal, uint8_t* result) {
	// 处理特殊情况：输入为0
	if (decimal == 0) {
		result[0] = 0x00;
		result[1] = 0x00;
		return;
	}

	// 提取最低的两个字节
	result[0] = static_cast<uint8_t>((decimal >> 8) & 0xFF); // 高8位
	result[1] = static_cast<uint8_t>(decimal & 0xFF); // 低8位

	return;
}

void FixationTrackCtrl::lightInit()
{
	// 初始化
	//unsigned char byteData_init1[24] = { 0xee, 0xf8, 0x1f, 0x96, 0x3c, 0x12, 0x67, 0x55, 0x19, 0x95, 0x04, 0x2b, 0x28, 0x17, 0x1a, 0x3a ,0x4f, 0x4c, 0x59, 0x35, 0xff, 0xfc, 0xff, 0xff };
	unsigned char byteData_init1[24] = { 0xee,0xf8,0x46,0x32,0x76,0x22,0x6E,0x6D,0x67,0xA8,0x26,0x52,0x39,0x34,0x6A,0x1D,0x58,0x21,0x57,0x0E,0xff,0xfc,0xff,0xff };
	unsigned char byteData_init2[10] = { 0xee, 0xfe, 0xc0, 0x3e, 0xe0, 0xc1, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_init1, 24);
	//System::Threading::Thread::Sleep(10);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	send(byteData_init2, 10);
	//System::Threading::Thread::Sleep(10);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	//设置背景色
	unsigned char byteData_init3[8] = { 0xee, 0x42, 0x00, 0x00, 0xff, 0xfc, 0xff, 0xff };
	//设置前景色
	unsigned char byteData_init4[8] = { 0xee, 0x41, 0x07, 0xe0, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_init3, 8);
	//System::Threading::Thread::Sleep(10);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	send(byteData_init4, 8);
	//System::Threading::Thread::Sleep(10);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	//页面设置在画图页面
	unsigned char byteData_init5[9] = { 0xee, 0xb1, 0x00, 0x00, 0x00, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_init5, 9);
	m_LightType = 0;
}

// 画动图
void FixationTrackCtrl::lightCtrl(int x, int y)
{
	// 通过切换页面来清屏
	unsigned char byteData_switch1[9] = { 0xee, 0xb1, 0x00, 0x00, 0x00, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_switch1, 9);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	unsigned char byteData_switch0[9] = { 0xee, 0xb1, 0x00, 0x00, 0x02, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_switch0, 9);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	// 放置动图
	int res = 0;
	unsigned char byteData[512];
	int index = 0;
	byteData[index++] = 0xee;
	byteData[index++] = 0x80;

	// 动图坐标
	uint8_t x_result[2];
	if (m_LightType == 3)
	{
		decimalToHexArray(x - 0, x_result);
	}
	else if (m_LightType == 4)
	{
		decimalToHexArray(x - 139, x_result);
	}
	else if (m_LightType == 5)
	{
		decimalToHexArray(x - 89, x_result);
	}
	else if (m_LightType == 6)
	{
		decimalToHexArray(x - 25, x_result);
	}
	//decimalToHexArray(x - 25, x_result);
	for (auto data : x_result) {
		byteData[index++] = data;
	}
	uint8_t y_result[2];
	//decimalToHexArray(y - 25, y_result);
	if (m_LightType == 3)
	{
		decimalToHexArray(y - 0, y_result);
	}
	else if (m_LightType == 4)
	{
		decimalToHexArray(y - 139, y_result);
	}
	else if (m_LightType == 5)
	{
		decimalToHexArray(y - 19, y_result);
	}
	else if (m_LightType == 6)
	{
		decimalToHexArray(y - 25, y_result);
	}
	for (auto data : y_result) {
		byteData[index++] = data;
	}

	// 动图id
	byteData[index++] = 0x00;
	if (m_LightType == 3)
	{
		byteData[index++] = 0x01;
	}
	if (m_LightType == 4)
	{
		byteData[index++] = 0x02;
	}
	if (m_LightType == 5)
	{
		byteData[index++] = 0x03;
	}
	if (m_LightType == 6)
	{
		byteData[index++] = 0x04;
	}
	//byteData[index++] = 0x01;

	// 动图播放使能，01打开，00关闭
	byteData[index++] = 0x01;
	// 动图播放次数，00是循环
	byteData[index++] = 0x00;

	byteData[index++] = 0xff;
	byteData[index++] = 0xfc;
	byteData[index++] = 0xff;
	byteData[index++] = 0xff;

	res = res + send(byteData, index);
}


void FixationTrackCtrl::cottuShow(int id) {
	m_LightType = id;
	cottuShow_clock = clock();

	// 通过切换页面来清屏
	unsigned char byteData_switch1[9] = { 0xee, 0xb1, 0x00, 0x00, 0x00, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_switch1, 9);
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	unsigned char byteData_switch0[9] = { 0xee, 0xb1, 0x00, 0x00, 0x02, 0xff, 0xfc, 0xff, 0xff };
	send(byteData_switch0, 9);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));

	// 使用动图放置指令来切换页面
	// 中心点坐标
	int x = 232;
	int y = 232;

	int res = 0;
	unsigned char byteData[512];
	int index = 0;
	byteData[index++] = 0xee;
	byteData[index++] = 0x80;

	// 动图坐标 - 根据页面ID进行偏移计算
	uint8_t x_result[2];
	if (id == 3)
	{
		decimalToHexArray(x - 0, x_result);
	}
	else if (id == 4)
	{
		decimalToHexArray(x - 139, x_result);
	}
	else if (id == 5)
	{
		decimalToHexArray(x - 89, x_result);
	}
	else if (id == 6)
	{
		decimalToHexArray(x - 25, x_result);
	}
	for (auto data : x_result) {
		byteData[index++] = data;
	}

	uint8_t y_result[2];
	if (id == 3)
	{
		decimalToHexArray(y - 0, y_result);
	}
	else if (id == 4)
	{
		decimalToHexArray(y - 139, y_result);
	}
	else if (id == 5)
	{
		decimalToHexArray(y - 19, y_result);
	}
	else if (id == 6)
	{
		decimalToHexArray(y - 25, y_result);
	}
	for (auto data : y_result) {
		byteData[index++] = data;
	}

	// 根据id设置对应的动图id
	byteData[index++] = 0x00;
	if (id == 3)
	{
		byteData[index++] = 0x01;
	}
	else if (id == 4)
	{
		byteData[index++] = 0x02;
	}
	else if (id == 5)
	{
		byteData[index++] = 0x03;
	}
	else if (id == 6)
	{
		byteData[index++] = 0x04;
	}

	// 动图播放使能，01打开，00关闭
	byteData[index++] = 0x01;
	// 动图播放次数，00是循环
	byteData[index++] = 0x00;

	byteData[index++] = 0xff;
	byteData[index++] = 0xfc;
	byteData[index++] = 0xff;
	byteData[index++] = 0xff;

	send(byteData, index);
}

void FixationTrackCtrl::audioPlay(int audio_id)
{
	std::lock_guard<std::mutex> lck(m_mtxSet);

	if (m_AudioState != true)
	{
		return;
	}
	unsigned char byteData_start_once[10] = { 0xEE, 0x90, 0x01, 0x00, audio_id, 0x01, 0xFF, 0xFC, 0xFF, 0xFF }; // 播放1次
	unsigned char byteData_start_loop[10] = { 0xEE, 0x90, 0x01, 0x00, audio_id, 0x00, 0xFF, 0xFC, 0xFF, 0xFF }; // 循环播放

	if (audio_id == 1) // start_detect
	{
		send(byteData_start_once, 10);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	else if (audio_id == 2) // slow_beep
	{
		send(byteData_start_loop, 10);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	else if (audio_id == 3) // quick_beep
	{
		send(byteData_start_loop, 10);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	else if (audio_id == 4) // acquire_complete
	{
		send(byteData_start_once, 10);
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
}

// 停止音频播放
void FixationTrackCtrl::stopAudio()
{
	std::lock_guard<std::mutex> lck(m_mtxSet);
	unsigned char byteData_stop[7] = { 0xEE, 0x90, 0x00, 0xFF, 0xFC, 0xFF, 0xFF };
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	send(byteData_stop, 7);
	std::this_thread::sleep_for(std::chrono::milliseconds(30));
}

// 暂停当前声音
void FixationTrackCtrl::pauseAudio()
{
	std::lock_guard<std::mutex> lck(m_mtxSet);
	unsigned char byteData_pause[7] = { 0xEE, 0x90, 0x02, 0xFF, 0xFC, 0xFF, 0xFF };
	send(byteData_pause, 7);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

// 恢复当前声音
void FixationTrackCtrl::resumeAudio()
{
	std::lock_guard<std::mutex> lck(m_mtxSet);
	unsigned char byteData_resume[7] = { 0xEE, 0x90, 0x03, 0xFF, 0xFC, 0xFF, 0xFF };
	send(byteData_resume, 7);
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
}