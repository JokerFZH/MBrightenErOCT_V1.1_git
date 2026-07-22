#pragma once

#ifndef __YOLOV8PUPILGAZE__H__
#define __YOLOV8PUPILGAZE__H__

#define    RET_OK nullptr
#define    USE_CUDA

#ifdef _WIN32
#include <Windows.h>
#include <direct.h>
#include <io.h>
#endif

#include "SettingInfo.h"
#include "BYTETracker.h"
#include <string>
#include <vector>
#include <cstdio>
#include <opencv2/opencv.hpp>
#include "onnxruntime_cxx_api.h"



#ifdef CPPCONTROL_EXPORTS
#define YOLOv8PupilGazeTAPIDLL __declspec(dllexport) 
#else
#define YOLOv8PupilGazeTAPIDLL __declspec(dllimport) 
#endif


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
	float rectConfidenceThreshold = 0.6;
	float iouThreshold = 0.5;
	int	keyPointsNum = 2;//Note:kpt number for pose
	bool cudaEnable = false;
	int logSeverityLevel = 3;
	int intraOpNumThreads = 1;
} DL_INIT_PARAM;



class YOLOv8PupilGaze
{
	SettingInfo* m_settingInfo = SettingInfo::GetInstance();
public:
	YOLOv8PupilGazeTAPIDLL YOLOv8PupilGaze(int width, int height);
	YOLOv8PupilGazeTAPIDLL bool LoadModel(std::string path);
	YOLOv8PupilGazeTAPIDLL ~YOLOv8PupilGaze();

public:
	char* CreateSession(DL_INIT_PARAM& iParams);

	char* RunSession(cv::Mat& iImg, std::vector<Output>& oResult);

	char* WarmUpSession();

	template<typename N>
	char* TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
		std::vector<Output>& oResult);

	char* PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg);

	double get_point_distance(cv::Point point1, cv::Point point2);
	cv::Mat calcGrayHist_pupil(const cv::Mat& image);
	std::vector<cv::Point> remove_outliers_iqr(const std::vector<cv::Point>& points);
	int threshold_max_peak(const cv::Mat& image, cv::Mat& thresh_out, int ROI_min, int ROI_max, float width, bool ifINV, int SELECT_METHOD);

	int ellipseCenter_glint(const cv::Mat& image,
		std::vector<cv::Point>& glint_centers,
		cv::RotatedRect& glint_ellipse,
		cv::Point pupil_center_in_Box, int pupil_radius);

	int calculate_angle(const cv::Mat& inputData, cv::Point& pupil_center,
		cv::RotatedRect& glint_ellipse,
		cv::Point& glint_co_center, cv::RotatedRect& glintRect,
		std::vector<double>& EulerAngle, double z_d, double radio,
		double eye_R);

	YOLOv8PupilGazeTAPIDLL void RemoveDetectedStracks();

	YOLOv8PupilGazeTAPIDLL bool getpupil(const cv::Mat& inputData, cv::Vec3f& center, cv::RotatedRect& ellipse_rect,
		cv::RotatedRect& glintRect, double z_d, std::vector<double>& EulerAngle, bool& AngleRes);

	std::vector<std::string> classes = { "pupil", "iris", "hide_pupil" };;

private:
	cv::Mat pupilBackground;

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
	float rectConfidenceThreshold;
	float iouThreshold;
	float resizeScales;//letterbox scale

	BYTETracker* m_tracker;
	std::mutex m_mtxSet;
};

#endif // __YOLOV8PUPILGAZE__H__