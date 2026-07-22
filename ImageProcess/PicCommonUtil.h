#pragma once

#ifdef _WINDLL
#define __PicCommonUtil_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __PicCommonUtil_DLL_EXPORTS__  __declspec(dllimport) 
#endif
#include "opencv2/opencv.hpp"

const int PIC_HIGHT_6MM = 1536;
const int PIC_HIGHT_3MM = 768;
const int PIC_HIGHT_12MM = 2304;
class __PicCommonUtil_DLL_EXPORTS__ PicCommonUtil
{
public:
    //获取图像的关键区域
    //flag 0:只适应   6毫米模式：1536，  3毫米模式：768
    //defRect:如果关键区域再defRect内,返回defRect
    static cv::Rect getPicCriticalArea(cv::Mat& data,int flag, const cv::Rect defRect = cv::Rect(0,0,0,0));
};

