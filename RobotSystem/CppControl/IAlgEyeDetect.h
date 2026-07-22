#pragma once

#ifdef CPPCONTROL_EXPORTS
#define IAlGEYEDETECTAPIDLL __declspec(dllexport)
#else
#define IAlGEYEDETECTAPIDLL __declspec(dllimport)
#endif


#include <opencv2/core/core.hpp>

//#include "BYTETracker.h"

class  IAlGEYEDETECTAPIDLL IAlgEyeDetect
{
public:

    IAlgEyeDetect() {};
    virtual bool LoadModel(const std::string& modelPath) { return true; };
    virtual  ~IAlgEyeDetect() {};
    virtual void setLeftOrRightCamera(bool isLeft) {};
    //virtual bool getfaces(const cv::cuda::GpuMat& mat, cv::Rect& face);
    //isGetLeftEye:根据要获取的眼睛和相机序号判断识别几只眼睛，并判断识别到两只眼睛时取哪边作结果
    virtual bool GetEye(const cv::Mat& inputData, cv::Rect& face, std::vector<cv::Rect>& golabEyes, std::vector<cv::Point>& golabEyesCenter, int& tracked_id, int eyeIndex, int robotState, int cameraIndex, int manuMode) = 0;
    virtual  void RemoveDetectedStracks() {};
    //bool GetEyePrecise(AlgEyeDetect* alg, const cv::Mat& inputData, cv::Rect& face, std::vector<cv::Rect>& golabEyes, std::vector<cv::Point>& golabEyesCenter, bool isPrecise, int index = 0, bool isGetLeftEye = true);
    virtual bool GetFaceDirection(cv::Mat inputData, double& angle) { return false; };
};
