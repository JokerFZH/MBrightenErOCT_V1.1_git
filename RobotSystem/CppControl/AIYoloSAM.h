#pragma once

#ifndef __AIYoloSAM__H__
#define __AIYoloSAM__H__

#include "IAlgEyeDetect.h"
#include<iostream>
#include<opencv2/opencv.hpp>

#include "BYTETracker.h"

#ifdef CPPCONTROL_EXPORTS
#define AIYOLOSAMAPIDLL __declspec(dllexport) 
#else
#define AIYOLOSAMAPIDLL __declspec(dllimport) 
#endif

#ifndef SOME_UNIQUE_NAME_HERE
#define SOME_UNIQUE_NAME_HERE

#endif // SOME_UNIQUE_NAME_HERE

class AIYOLOSAMAPIDLL AIYoloSAM: public IAlgEyeDetect {
	
	public:

		 AIYoloSAM();
		 virtual ~AIYoloSAM() {};
		 bool readModel(cv::dnn::Net & net, std::string & netPath, bool isCuda);
		 bool Detect(const cv::Mat& SrcImg, cv::dnn::Net& net, std::vector<Output>& output);
		 virtual bool GetEye(BYTETracker* tracker, const cv::Mat& inputData, cv::Rect& face, 
			 std::vector<cv::Rect>& golabEyes, std::vector<cv::Point>& golabEyesCenter, int index);
		//bool GetFaceDirection(cv::Mat inputData, double& angle);

	private:
		const float netAnchors[3][6] = { { 10.0, 13.0, 16.0, 30.0, 33.0, 23.0 },{ 30.0, 61.0, 62.0, 45.0, 59.0, 119.0 },{ 116.0, 90.0, 156.0, 198.0, 373.0, 326.0 } };
		const float netStride[3] = { 8, 16.0,32 };
		const int netWidth = 640;
		const int netHeight = 640;
		float nmsThreshold = 0.55;
		float boxThreshold = 0.55;
		float classThreshold = 0.55;
		cv::dnn::Net net;
		std::vector<std::string> className = { "face", "nose", "eye", "mouth", "blind"};

};

#endif // !__AIYoloSAM__H__
