#pragma once
#ifndef  LayerSegInference_h_
#define LayerSegInference_h_

#include "opencv2/opencv.hpp"
#include <opencv2/dnn/dnn.hpp>
#include <string>
#include <vector>
#include <cstdio>
#include "onnxruntime_cxx_api.h"

#define    RET_OK nullptr



#ifdef _WINDLL
#define __LayerSegInference_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __LayerSegInference_DLL_EXPORTS__ __declspec(dllimport) 
#endif


//class __LayerSegInference_DLL_EXPORTS__    LayerSegData
//{
//public:
//    static bool SaveLayerSegData(std::vector<std::vector<std::vector<int>>> data, std::string path);
//    static bool  GetLayerSegData(std::string path, std::vector<cv::Mat>& data);
//    static std::vector<std::vector<std::vector<int>>> GetLayerSegData(std::string path);
//private:
//    std::vector<std::vector<std::vector<int>>> static  ReadLayerSegDataFormFileV1_0(const std::string& filename);
//};

class __LayerSegInference_DLL_EXPORTS__ LayerSegInference
{
public:
    __cdecl    LayerSegInference(int);
    __cdecl    ~LayerSegInference(void);

    char* RunSession(cv::Mat& iImg, std::vector<std::vector<int>>& layerSuface, cv::Mat& resPrediction);
    std::vector<std::vector<int>> findMinRowForMaskPixels(const cv::Mat& image);
    //std::vector<int> solveLayerByGraphSearch(const cv::Mat& prob_map, float smoothness, float contrast, bool detect_top = true);
    std::vector<int> solveLayerByDP(const cv::Mat& prob_map, float smoothness, float contrast, bool detect_top = true, const std::vector<int>& upper_boundary = {});

    // 会话安全终止方法
    void SafeShutdown();

private:
    char* CreateSession();

    char* WarmUpSession();

    char* PreProcess(cv::Mat& iImg, std::vector<int>& ImgSize, cv::Mat& oImg);

    template<typename N>
    char* TensorProcess(cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
        std::vector<std::vector<int>>& layerSuface, cv::Mat& resPrediction);

    template<typename T>
    char* BlobFromImage(cv::Mat& iImg, T& iBlob);

    cv::Mat calculateBoundaryCostMap(const cv::Mat& prob_map, float min_gradient, float alpha, bool detect_top = true);

private:
    Ort::Env env;
    Ort::RunOptions options;
    Ort::Session* session;

    int segModelType;

    std::vector<const char*> inputNodeNames = { "input_layer" };
    std::vector<const char*> outputNodeNames = { "output_layer" , "surface_map"};

    // ---------------params---------------------
    const ORTCHAR_T* modelPath_ONH = L"../conf/DL_model/LayerSegModel_ONH_2output.onnx";
    const ORTCHAR_T* modelPath_FOV = L"../conf/DL_model/LayerSegModel_FOV_2output.onnx";
    const ORTCHAR_T* modelPath_OOH = L"../conf/DL_model/LayerSegModel_OOH_2output.onnx";
    
    int layerNums = 6;
    bool cudaEnable = false;
    bool trtEnable = !cudaEnable;
    std::vector<int> imgSize = {640, 640};
    int logSeverityLevel = 3;
    int intraOpNumThreads = 1;

    // 线程安全标志
    std::atomic<bool> m_IsRunning{ false };

public:
    std::vector<cv::Vec3b> colors = {
        cv::Vec3b(0, 0, 0),     // Black
        cv::Vec3b(255, 0, 0),   // Blue
        cv::Vec3b(0, 255, 0),   // Green
        cv::Vec3b(0, 0, 255),   // Red
        cv::Vec3b(255, 255, 0), // Cyan
        cv::Vec3b(255, 0, 255), // Magenta
        cv::Vec3b(0, 0, 0), // Black
    };

    std::vector<cv::Vec3b> colors2 = {
        cv::Vec3b(0, 255, 255),     // Black
        cv::Vec3b(255, 0, 0),   // Blue
        cv::Vec3b(0, 255, 0),   // Green
        cv::Vec3b(0, 0, 255),   // Red
        cv::Vec3b(255, 255, 0), // Cyan
        cv::Vec3b(255, 0, 255), // Magenta
    };

    std::vector<cv::Vec3b> colors_gray = {
            cv::Vec3b(0, 0, 0),
            cv::Vec3b(40, 40, 40),
            cv::Vec3b(80, 80, 80),
            cv::Vec3b(120, 120, 120),
            cv::Vec3b(160, 160, 160),
            cv::Vec3b(200, 200, 200),
            //cv::Vec3b(0, 255, 255), 
    };

    //struct DijkstraNode {
    //    int id;      // flat index: y * width + x
    //    float cost;
    //    // 优先队列需要大顶堆，所以重载 > 操作符实现最小值优先
    //    bool operator>(const DijkstraNode& other) const {
    //        return cost > other.cost;
    //    }
    //};
};

#endif // ! LayerSegInference



