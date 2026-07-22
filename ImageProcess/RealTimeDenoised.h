#pragma once
#ifndef  RealTimeDenoised_h_
#define RealTimeDenoised_h_

#include "opencv2/opencv.hpp"
#include <opencv2/dnn/dnn.hpp>
#include <string>
#include <vector>
#include <cstdio>
#include "onnxruntime_cxx_api.h"
#include "Denoised.h"
#define    RET_OK nullptr
#define    benchmark true
//#define    USE_CUDA true


#ifdef _WINDLL
#define __RealTimeDenoised_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __RealTimeDenoised_DLL_EXPORTS__  __declspec(dllimport) 
#endif


class __RealTimeDenoised_DLL_EXPORTS__ RealTimeDenoised:public Denoised
{
public:
    __cdecl    RealTimeDenoised(std::vector<const char*> p1, std::vector<const char*> p2, const ORTCHAR_T* p3);
    __cdecl    ~RealTimeDenoised(void);

    const char* RunSession(std::vector<cv::Mat>& iImgs, std::vector<cv::Mat>& outputImgs, int batchSize);
    //安全关闭方法
    void SafeShutdown();

private:
    char* CreateSession();

    char* WarmUpSession();

    char* PreProcess(std::vector<cv::Mat>& iImgs, std::vector<int>& ImgSize, std::vector<cv::Mat>& oImgs);

    template<typename N>
    char* TensorProcess(std::vector<cv::Mat>& iImgs, N& blob, std::vector<int64_t>& inputNodeDims, std::vector<cv::Mat>& outputImgs);

    template<typename T>
    char* BlobFromImage(std::vector<cv::Mat>& iImgs, T& iBlob);

private:
    Ort::Env env;
    Ort::RunOptions options;
    Ort::Session* session;


    /*std::vector<const char*> inputNodeNames = { "input_4" };
    std::vector<const char*> outputNodeNames = { "conv2d_73" };
    const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised.onnx";*/

    /*std::vector<const char*> inputNodeNames = { "input_3" };
    std::vector<const char*> outputNodeNames = { "conv2d_45" };
    const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised_EfficientNet.onnx";*/

   // std::vector<const char*> inputNodeNames = { "input_1" };
    //std::vector<const char*> outputNodeNames = { "subtract" };
   // const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised_Deep_Shuffle.onnx";


    // ---------------params--------------------- 
    std::vector<int> imgSize;
    int input_channels = 3;      // 模型特定的输入通道数
    int max_batchsize = 8;
    int min_size = 128;    // 最小图像尺寸支持128
    int max_size = 2048;   // 最大图像尺寸支持2048
    int opt_size = 512;    // 最优图像尺寸512

    bool cudaEnable = false;
    bool trtEnable = !cudaEnable;
    int logSeverityLevel = 3;
    int intraOpNumThreads = 1;
    // 线程安全标志
    std::atomic<bool> m_IsRunning{ false };
};

#endif // ! RealTimeDenoised



