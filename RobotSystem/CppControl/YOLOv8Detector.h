#pragma once

#ifndef __YOLOV8DETECTOR__H__
#define __YOLOV8DETECTOR__H__

#define    RET_OK nullptr
#define    USE_CUDA

#ifdef _WIN32
#include <Windows.h>
#include <direct.h>
#include <io.h>
#endif

#include "IAlgEyeDetect.h"
#include "BYTETracker.h"
#include <string>
#include <vector>
#include <cstdio>
#include <opencv2/opencv.hpp>
#include "onnxruntime_cxx_api.h"



#ifdef CPPCONTROL_EXPORTS
#define YOLOV8DETECTORAPIDLL __declspec(dllexport) 
#else
#define YOLOV8DETECTORAPIDLL __declspec(dllimport) 
#endif

enum ROBOT_STATE
{
    init = 0,//初始状态    
    prePos = 1,//预定位，相机开启但不运动
    firstPos = 2,//初定位，预定位到精定位的过渡状态，基于双目相机结果
    exactPos = 3,//精定位，持续跟踪运动，基于双目Z轴结果和中间xy结果
    exactPosOCTAdj = 4,//精定位调整参考臂，是否运动待定，目前跟踪运动
    acqOCT = 5,//OCT采集状态
    reset = 6,//机器人复位，其他状态到初始状态的过渡状态，初始状态下不可用
    back = 7,  //机器人识别错误或OCT采集完成后沿z轴后退一段距离
    StateNum,
};

enum MODEL_TYPE
{
    //FLOAT32 MODEL
    YOLO_DETECT_V8 = 1,
    YOLO_POSE = 2,
    YOLO_CLS = 3,

    //FLOAT16 MODEL
    YOLO_DETECT_V8_HALF = 4,
    YOLO_POSE_V8_HALF = 5,
    YOLO_CLS_HALF = 6
};


typedef struct _DL_INIT_PARAM
{
    std::string modelPath;
    MODEL_TYPE modelType = YOLO_DETECT_V8;
    std::vector<int> imgSize = { 320, 320 };
    float rectConfidenceThreshold = 0.2;
    float iouThreshold = 0.6;
    int	keyPointsNum = 2;//Note:kpt number for pose
    bool cudaEnable = false;
    int logSeverityLevel = 3;
    int intraOpNumThreads = 1;
} DL_INIT_PARAM;



class YOLOV8DETECTORAPIDLL YOLOv8Detector : public IAlgEyeDetect
{
public:
    YOLOv8Detector();

    ~YOLOv8Detector();

public:
    char* CreateSession(DL_INIT_PARAM& iParams);

    char* RunSession(cv::Mat& iImg, std::vector<Output>& oResult);

    char* WarmUpSession();

    template<typename N>
    char* TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
        std::vector<Output>& oResult);

    char* PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg);

    virtual bool LoadModel(const std::string& modelPath);
    virtual bool GetEye(const cv::Mat& inputData, cv::Rect& face, std::vector<cv::Rect>& golabEyes, 
        std::vector<cv::Point>& golabEyesCenter, int& tracked_id, int eyeIndex, int robotState, int cameraIndex, int manuMode);

    virtual void RemoveDetectedStracks();

    std::vector<std::string> classes = { "face", "eye"};

private:
    Ort::Env env;
    //Ort::Session* session;
    std::unique_ptr<Ort::Session> session;
    bool cudaEnable = false;
    bool trtEnable = !cudaEnable;
    Ort::RunOptions options;
    std::vector<const char*> inputNodeNames;
    std::vector<const char*> outputNodeNames;

    DL_INIT_PARAM params;
    MODEL_TYPE modelType;
    std::vector<int> imgSize;
    float FaceConfidenceThreshold = 0.4;    // 脸的阈值
    float outFaceConfidenceThreshold = 0.7; // 在脸之外的眼睛阈值
    float rectConfidenceThreshold;      // 最低阈值
    float iouThreshold;
    float resizeScales;//letterbox scale

    std::mutex m_mtxSet;
    BYTETracker* m_tracker;
};

#endif // !_YOLOV8DETECTOR__H__
