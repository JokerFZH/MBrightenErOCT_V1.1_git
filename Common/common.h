#pragma once

// common typedef shared by every file
#include <string>
typedef unsigned int uInt_32;
typedef unsigned short uInt_16;

struct ScanInfo {
	double x_range = 0;
	double y_range = 0;
	double x_offset = 0;
	double y_offset = 0;
	double a_scan_num = 0;
	double b_scan_num = 0;
	std::string scan_mode = "single";
};

class  PolarInfo
{
public:
	PolarInfo()
	{
		PolarFalg = 1;//start preview 1
		PolarInnerNum = 100;//InnerNum
		PolarOuterNum = 100;//OuterNum
		Dir = 0;//direction 0->90; 1 ->270
		Scaling = 100; //scaling num
	}
	int  PolarFalg;//start Polar preview 1
	int  PolarInnerNum;//InnerNum
	int  PolarOuterNum;//OuterNum
	int  Dir;//0  or -1
	int  Scaling; //scaling num   20~100
	void Init(const  PolarInfo &info)
	{
		Dir = info.Dir;
		Scaling = info.Scaling;
		PolarFalg = info.PolarFalg;
		PolarInnerNum = info.PolarInnerNum;
		PolarOuterNum = info.PolarOuterNum;
	}
};
