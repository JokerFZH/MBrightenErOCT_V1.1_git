#pragma once

#ifdef CPPCONTROL_EXPORTS
#define HOPENETPOSETAPIDLL __declspec(dllexport) 
#else
#define HOPENETPOSETAPIDLL __declspec(dllimport) 
#endif

#include <opencv2/opencv.hpp>
#include <onnxruntime_cxx_api.h>
#include <vector>
#include <string>
#include <regex>

#define RET_OK (char*)"OK"
#define M_PI       3.14159265358979323846

// 位姿输出结果结构体
struct PoseOutput {
    float yaw;    // 偏航角
    float pitch;  // 俯仰角  
    float roll;   // 翻滚角
    float confidence; // 检测置信度
    cv::Rect faceRect; // 人脸区域
};

class HOPENETPOSETAPIDLL HopeNetPose {
public:
    HopeNetPose();
    ~HopeNetPose();

    // 运行推理
    char* RunSession(cv::Mat& iImg, const std::vector<cv::Rect>& detections, std::vector<PoseOutput>& oResult);
    cv::Mat draw_axis(cv::Mat& img, float yaw, float pitch, float roll,
        int tdx = -1, int tdy = -1, int size = 100,
        const cv::Rect& faceRect = cv::Rect(),
        float confidence = 0.0f, bool showText = true);
    bool GetHeadPose(cv::Mat& iImg, const cv::Rect& detection, cv::Vec3d& pose);
private:
    char* CreateSession();
    char* PreProcess(cv::Mat& iImg, cv::Mat& oImg);
    template<typename T>
    char* TensorProcess(cv::Mat& iImg, std::vector<PoseOutput>& oResult);
    void WarmUpSession();

private:
    Ort::Env env;
    //Ort::Session* session = nullptr;
    Ort::RunOptions options;
    std::unique_ptr<Ort::Session> session;

    std::vector<const char*> inputNodeNames = { "input" };
    std::vector<const char*> outputNodeNames = { "output_yaw", "output_pitch", "output_roll"};

    const ORTCHAR_T* modelPath = L"../conf/yolo/v8weights/headPose_hopenet_robust_alpha1.onnx";
    bool cudaEnable = true;
    int intraOpNumThreads = 1;
    int logSeverityLevel = 2;
    int inputSize = 224; // HopeNet输入尺寸

    // 存储来自YOLO的人脸检测结果
    std::vector<cv::Rect> faceDetections;

    // 用于softmax后处理的索引张量（对应Python代码中的idx_tensor）
    std::vector<float> idxTensor;
};
