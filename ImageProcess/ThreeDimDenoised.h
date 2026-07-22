#pragma once
#ifndef  ThreeDimDenoised_h_
#define ThreeDimDenoised_h_

#include "opencv2/opencv.hpp"
#include <opencv2/dnn/dnn.hpp>
#include <string>
#include <vector>
#include <cstdio>
#include "onnxruntime_cxx_api.h"
#include "../Common/Pubh/CfgPara.h"
#include "Denoised.h"

#define    RET_OK nullptr



#ifdef _WINDLL
#define __ThreeDimDenoised_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __ThreeDimDenoised_DLL_EXPORTS__ __declspec(dllimport) 
#endif


class __ThreeDimDenoised_DLL_EXPORTS__ ThreeDimDenoised:public Denoised {
public:
    ThreeDimDenoised(std::vector<const char*> p1, std::vector<const char*> p2, const ORTCHAR_T* p3);

    ~ThreeDimDenoised();

public:
    const char* RunSession(std::vector<cv::Mat>& iImgs, std::vector<cv::Mat>& outputImgs, int batchSize);
    //安全关闭方法
    void SafeShutdown();

private:
    char* CreateSession();

    char* PreProcess(std::vector<cv::Mat>& iImgs, std::vector<int>& ImgSize, std::vector<cv::Mat>& oImgs);

    template<typename T>
    char* BlobFromImage(std::vector<cv::Mat>& iImgs, T& iBlob);

    template<typename N>
    char* TensorProcess(std::vector<cv::Mat>& iImgs, N& blob, std::vector<int64_t>& inputNodeDims, std::vector<cv::Mat>& outputImgs);

private:
    Ort::Env env;
    Ort::RunOptions options;
    Ort::Session* session;

    /*std::vector<const char*> inputNodeNames = { "OCT" };
    std::vector<const char*> outputNodeNames = { "conv3d_36" };
    const ORTCHAR_T* modelPath = L"./ThreeDimDenoised.onnx";*/

    std::vector<int> imgSize;
    int input_channels = 1;      // 模型特定的输入通道数
    int max_batchsize = 16;
    int min_size = 128;    // 最小图像尺寸支持128
    int max_size = 1536;   // 最大图像尺寸支持2048
    int opt_size = 512;    // 最优图像尺寸512

    bool cudaEnable = false;
    bool trtEnable = !cudaEnable;
    int logSeverityLevel = 3;
    int intraOpNumThreads = 1;
    // 线程安全标志
    std::atomic<bool> m_IsRunning{ false };

};

#endif // ! ThreeDimDenoised



