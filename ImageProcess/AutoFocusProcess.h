#pragma once
#ifndef  AutoFocusProcess_h_
#define AutoFocusProcess_h_

#include "opencv2/opencv.hpp"
#include <opencv2/dnn/dnn.hpp>
#include <string>
#include <vector>
#include <cstdio>
#include "onnxruntime_cxx_api.h"

#define    RET_OK nullptr
#define    USE_CUDA


#ifdef _WINDLL
#define __AutoFocusProcess_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __AutoFocusProcess_DLL_EXPORTS__ __declspec(dllimport) 
#endif


//enum MODEL_TYPE
//{
//	//FLOAT32 MODEL
//	YOLO_DETECT_V8 = 1,
//	YOLO_POSE = 2,
//	YOLO_CLS = 3,
//
//	//FLOAT16 MODEL
//	YOLO_DETECT_V8_HALF = 4,
//	YOLO_POSE_V8_HALF = 5,
//	YOLO_CLS_HALF = 6
//};

struct Output {
	int id;//结果类别id
	float confidence;//结果置信度
	cv::Rect rect;//矩形框
};

//extern "C" {

class __AutoFocusProcess_DLL_EXPORTS__   AutoFocusProcess
{

	private:
		//void LetterBox(const cv::Mat& image, cv::Mat& outImage,
		//	cv::Vec4d& params, //[ratio_x,ratio_y,dw,dh]
		//	const cv::Size& newShape = cv::Size(320, 320),
		//	bool autoShape = false,
		//	bool scaleFill = false,
		//	bool scaleUp = true,
		//	int stride = 32,
		//	const cv::Scalar& color = cv::Scalar(114, 114, 114));

		char* CreateSession();

		char* RunSession(cv::Mat& iImg, std::vector<Output>& oResult);

		char* WarmUpSession();

		template<typename N>
		char* TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
			std::vector<Output>& oResult);

		char* PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg);

		template<typename T>
		char* BlobFromImage(cv::Mat& iImg, T& iBlob);

		int getRetinaPosition(const cv::Mat& SrcImg, std::vector<Output>& DetectedResult, short* Res, bool drawRect=true);
		int getImageEntropy(const cv::Mat& SrcImg, double& entropyResult, std::vector<Output>& DetectedResult);

		std::vector<std::string> classes = { "cave", "slope", "artifacts", "low_cave", "flip_cave"};

		std::vector<const char*> inputNodeNames;
		std::vector<const char*> outputNodeNames;

		Ort::Env env;
		Ort::RunOptions options;
		//Ort::Session* session;
		std::unique_ptr<Ort::Session> session;


		// ---------------- v8Param -------------------- //
		std::string modelPath = "../conf/yolo/v8weights/retina_20260423.onnx";
		int modelType = 1;	// YOLO_DETECT_V8
		std::vector<int> imgSize = { 320, 320 };
		float rectConfidenceThreshold = 0.45;
		float iouThreshold = 0.55;
		int	keyPointsNum = 2;//Note:kpt number for pose
		bool cudaEnable = true;
		int logSeverityLevel = 3;
		int intraOpNumThreads = 1;
		float resizeScales;//letterbox scale

		//对焦过程系列图片技术结果
		std::vector<std::vector<Output>> m_lstFocusRetinaRes;
		std::vector<double> m_lstFocusEntropyRes;
		std::vector<long long> m_lstFocusClock;
		
		float m_optimizedPositionRate = 0.6;
		int m_imgHeight = 0;
		bool m_bSavePic =false;
	public:
		__cdecl    AutoFocusProcess(void);
		__cdecl    ~AutoFocusProcess(void);

		float calculateContrast(const cv::Mat& SrcImg);
		void ClearRes();
		int ProcessData(const cv::Mat& SrcImg);
		int CatchValueData(const cv::Mat& SrcImg);
		int GetIndex(int& index);
		int GetPosError(double radio, int& PosError);
		int GetRetinaIndex(int& index, double& index_radio);
		int GetFocusIndex(int& index, double& index_radio, bool isFit=false);
		void SetSaveFlag(bool flag) {
			m_bSavePic = flag;
		};
};
//}
#endif // ! AutoFocusProcess