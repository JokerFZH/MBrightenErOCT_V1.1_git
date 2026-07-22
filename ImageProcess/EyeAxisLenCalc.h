#pragma once
#ifndef  EyeAxisLenCalc_h_
#define EyeAxisLenCalc_h_

#ifdef _WINDLL
#define __EyeAxisLenCalc_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __EyeAxisLenCalc_DLL_EXPORTS__ __declspec(dllimport) 
#endif
#include <map>

//OCT图像与参考臂长度关系：oct图像下移，参考臂
//各年龄段眼轴长度区间定义
struct EyeAxisAnge
{
	float MinLen;
	float MaxLen;
};
std::map<int, EyeAxisAnge> g_MapEyeAxisLen = {
	{1,{15,18}},
	{2,{15,18}},
	{3,{15,18}},
	{4,{15,18}},
	{5,{15,18}},
	{6,{15,18}},
	{7,{15,18}},
	{8,{15,18}},
	{9,{15,18}},
	{10,{15,18}},
	{11,{15,18}},
	{12,{15,18}},
	{13,{15,18}},
	{14,{15,18}},
	{15,{15,18}},
	{16,{15,18}},
	{17,{15,18}},
	{19,{15,18}},
	{20,{15,18}},
	{21,{15,18}},
	{22,{15,18}},
	{23,{15,18}},
};



class __EyeAxisLenCalc_DLL_EXPORTS__ EyeAxisLenCalc
{
	EyeAxisLenCalc();
	void InitPos(int RefPos,int SampPos); //不同设备默认初始位置   ，参考基准一样
	//年龄、度数
	void GetBegPos(int age,int degree,int &resPos, int &sampPos );

};

//脉冲与距离对应关系：1600puls = 1ms （360度/1.8（电机）  * 16(细分) =一圈 = 2ms）
//电机负向运动参考臂变长，故眼轴变长对应参考臂变长，电机脉冲变小
// 
//各年龄段 正常眼轴长度区间
//近视度数对应眼轴长度变化值     （如果年龄有关，还需要有年龄信息）
//远视    对应眼轴长度变化值
//参考臂标定值   ：参考眼轴长度对应的参考臂坐标值
//样品臂标定值   ：参考眼轴长度对应的样品臂坐标值
//眼轴长度与参考臂的转换关系
//眼轴长度与样品臂的转换关系
//参考臂与样品臂的转换关系

#endif