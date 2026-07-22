#pragma once

#ifdef _WINDLL
#define __OCTImageCorrection_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __OCTImageCorrection_DLL_EXPORTS__  __declspec(dllimport) 
#endif


#include <opencv2/core/core.hpp>
class __OCTImageCorrection_DLL_EXPORTS__ OCTImageCorrection
{
public:
    void  static ImageCorrection(cv::Mat image, float rangV);

    void static ImageCorrection(unsigned char* data, int width, int height,int picCnt, float rangV);
    void static  SetCorrectionPara(double para[]);
};

