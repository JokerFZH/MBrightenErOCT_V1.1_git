#pragma once
#ifndef DetectONH_h_
#define DetectONH_h_

#define    RET_OK nullptr

#include <string>
#include <vector>
#include <cstdio>
#include <opencv2/opencv.hpp>
#include "onnxruntime_cxx_api.h"


#ifdef _WINDLL
#define __DetectONH_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __DetectONH_DLL_EXPORTS__ __declspec(dllimport) 
#endif


struct DL_DETE_Output {
	int id;//结果类别id
	float confidence;//结果置信度
	cv::Rect rect;//矩形框
};


class __DetectONH_DLL_EXPORTS__ DetectONH
{
public:
	__cdecl DetectONH();

	__cdecl ~DetectONH();

public:
	char* CreateSession();

	char* RunSession(cv::Mat& iImg, std::vector<DL_DETE_Output>& oResult);

	char* WarmUpSession();

	template<typename N>
	char* TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
		std::vector<DL_DETE_Output>& oResult);

	template<typename T>
	char* BlobFromImage(cv::Mat& iImg, T& iBlob);

	char* PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg);

	std::vector<std::string> classes = {"ONH"};

private:
	Ort::Env env;
	//Ort::Session* session;
	Ort::RunOptions options;
	std::unique_ptr<Ort::Session> session;  


	const ORTCHAR_T* modelPath = L"../conf/DL_model/detect_ONH.onnx";
	int modelType = 1;
	std::vector<int> imgSize = { 640, 640 };
	float rectConfidenceThreshold = 0.75;
	float iouThreshold = 0.5;
	int	keyPointsNum = 2;
	bool cudaEnable = false;
	int logSeverityLevel = 3;
	int intraOpNumThreads = 1;

	std::vector<const char*> inputNodeNames = { "images" };
	std::vector<const char*> outputNodeNames = { "output0" };

	float resizeScales;//letterbox scale
};

#endif // ! DetectONH