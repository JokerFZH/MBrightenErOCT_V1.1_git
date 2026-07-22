#pragma once

#ifdef CPPCONTROL_EXPORTS
#define PupilGazeProcessTAPIDLL __declspec(dllexport) 
#else
#define PupilGazeProcessTAPIDLL __declspec(dllimport) 
#endif

#include <opencv2/core/core.hpp>
#include<opencv2/opencv.hpp>
#include"SettingInfo.h"
#include "BYTETracker.h"

class ImgProcess;

#ifndef SOME_UNIQUE_NAME_HERE
#define SOME_UNIQUE_NAME_HERE

//struct Output {
//    int id;//结果类别id
//    float confidence;//结果置信度
//    cv::Rect box;//矩形框
//};

#endif // SOME_UNIQUE_NAME_HERE

class PupilGazeProcess
{
    SettingInfo* m_settingInfo = SettingInfo::GetInstance();
public:

    PupilGazeProcessTAPIDLL  PupilGazeProcess();
    PupilGazeProcessTAPIDLL  ~PupilGazeProcess();

    PupilGazeProcessTAPIDLL cv::Mat remap(cv::Mat dataL);

    PupilGazeProcessTAPIDLL  bool getpupil(BYTETracker* tracker, const cv::Mat& inputData, cv::Vec3f& center, cv::RotatedRect& pupilRect, cv::RotatedRect& glintRect,
        double z_d, std::vector<double>& EulerAngle, bool& AngleRes);

    PupilGazeProcessTAPIDLL bool getEyes(const cv::Mat& inputData, cv::Vec3f& center, bool isLeft);

    PupilGazeProcessTAPIDLL   double GetArticulation(const cv::Mat& inputData);


    PupilGazeProcessTAPIDLL void AddProcessPic(cv::Mat data);

    static void AlgProcessFunc(void* pThis, void* pPara);

    bool readModel(cv::dnn::Net& net, std::string& netPath, bool isCuda);
    bool Detect(const cv::Mat& SrcImg, cv::dnn::Net& net, std::vector<Output>& output);

private:
    const float netAnchors[3][6] = { { 10.0, 13.0, 16.0, 30.0, 33.0, 23.0 },{ 30.0, 61.0, 62.0, 45.0, 59.0, 119.0 },{ 116.0, 90.0, 156.0, 198.0, 373.0, 326.0 } };
    const float netStride[3] = { 8, 16.0,32 };
    const int netWidth = 320;
    const int netHeight = 320;
    float nmsThreshold = 0.45;
    float boxThreshold = 0.45;
    float classThreshold = 0.45;
    cv::dnn::Net net;
    std::vector<std::string> className = { "pupil", "iris", "blind"};
    //std::vector<std::string> className = { "pupil", "iris" };
};

