#pragma once
#ifndef  Denoised_h_
#define Denoised_h_

#include "opencv2/opencv.hpp"
#include <opencv2/dnn/dnn.hpp>
#include <string>
#include <vector>
#include <cstdio>
#include "onnxruntime_cxx_api.h"
#include <string>
#include "../Common/Pubh/CfgPara.h"
#define    RET_OK nullptr
#define    benchmark true
//#define    USE_CUDA true


#ifdef _WINDLL
#define __RealTimeDenoised_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __RealTimeDenoised_DLL_EXPORTS__  __declspec(dllimport) 
#endif

struct USMParams
{
    double sigma;
    float amount;
    int threshold;
};
class __RealTimeDenoised_DLL_EXPORTS__ Denoised
{
public:
    __cdecl    Denoised(void);
    virtual __cdecl ~Denoised(void);

    virtual   const char* RunSession(std::vector<cv::Mat>& iImgs, std::vector<cv::Mat>& outputImgs, int batchSize)=0;
    //安全关闭方法
    virtual void SafeShutdown()=0;

    bool setInputNodeNames(std::vector<const char*> s);
    bool setOutputNodeNames(std::vector<const char*> s);
    bool setModelPath(const ORTCHAR_T* s);

public:
    std::vector<const char*> inputNodeNames = { "input_1" };
    std::vector<const char*> outputNodeNames = { "subtract" };
    const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised_Deep_Shuffle.onnx";

   //@lsc 20260410 USM sharp method
    static void usmSharpenInPlace(cv::Mat& src, double sigma = 5.0, double amount = 0.4, int threshold = 0);
    static cv::Mat gammaMap(const cv::Mat& src, float gamma);
    static cv::Mat autoStretch(const cv::Mat& src);
    static cv::Mat generateSignalMask(const cv::Mat& gray, float maskThreshCoef = 0.6);
    static cv::Mat claheEnhance(const cv::Mat& src, int tileSize = 16, float clipLimit = 2.0);
    static cv::Mat claheEnhanceWithMask(const cv::Mat& src, const cv::Mat& mask, int tileSize = 16, float clipLimit = 2.0);
    static cv::Mat bilateralDenoise(const cv::Mat& src, int d = 5, double sigmaColor = 25, double sigmaSpace = 25);
    static USMParams getAdaptiveUSMParams(const cv::Mat& gray);
    static cv::Mat usmSharpenAdaptive(const cv::Mat& src);
    static cv::Mat enhanceIterStep(const cv::Mat& src, float alpha = 0.3f);
    static cv::Mat enhanceIterativePipeline(cv::Mat src, bool if_first, float stepAlpha = 0.3f);
    static cv::Mat gray2Color(const cv::Mat& gray);
    //static cv::Mat claheEnhance(const cv::Mat& src, int tileSize = 16, float clipLimit = 2.0);
    //static cv::Mat bilateralDenoise(const cv::Mat& src, int d = 5, double sigmaColor = 25, double sigmaSpace = 25);
    //static USMParams getAdaptiveUSMParams(const cv::Mat& gray);
    //static cv::Mat usmSharpenAdaptive(const cv::Mat& src);
    //static cv::Mat enhanceIterStep(const cv::Mat& src, float alpha = 0.3f);
    //static cv::Mat gray2Color(const cv::Mat& gray);
    //static cv::Mat enhanceIterativePipeline(cv::Mat src, int iterNum = 1, float stepAlpha = 0.3f);
 };

#endif // ! RealTimeDenoised



