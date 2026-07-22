#pragma once

#ifndef __UtilTool_H__
#define __UtilTool_H__

#ifdef COMMON_EXPORTS
#define UtilTool_APIDLL __declspec(dllexport) 
#else
#define UtilTool_APIDLL __declspec(dllimport) 
#endif

#include "iostream"
#include "string.h"
#include <algorithm>

class UtilTool_APIDLL  UtilTool
{
public:
	static  std::string ToUpper(const std::string& input) {
		std::string result = input;
		std::transform(result.begin(), result.end(), result.begin(),
			[](unsigned char c) { return std::toupper(c); });
		return result;

	}
	static  std::string ToLow(const std::string& input) {
		std::string result = input;
		std::transform(result.begin(), result.end(), result.begin(),
			[](unsigned char c) { return std::tolower(c); });
		return result;
	}
	static double GetCpuUsage();
};
#endif
