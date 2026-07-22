#pragma once

#ifndef REGISTRATOR_H
#define REGISTRATOR_H

#include <vector>
#include <opencv2/opencv.hpp>

#ifdef _WINDLL
#define __Registrator_DLL_EXPORTS__ __declspec(dllexport)
#else
#define __Registrator_DLL_EXPORTS__ __declspec(dllimport)
#endif

class __Registrator_DLL_EXPORTS__ Registrator {
public:
	
	static std::vector<cv::Mat> alignImageSequence_aline(const std::vector<cv::Mat>& volume_img, const cv::Mat& cross_img, int step);

	static std::vector<cv::Mat> alignImageSequence_phase(const std::vector<cv::Mat>& volume_img, int sampling_interval, std::string imagePath,bool isChangeSrc=false);

	static   void  alignImageSequence_phase(uchar *data,  int width, int height,int num, int sampling_interval, std::string imagePath);


private:

	//std::pair<std::vector<cv::Mat>, std::vector<cv::Mat>> get_Alines(const std::vector<cv::Mat>& volume_img, const cv::Mat& cross_img) const;
	//int min_ssd_after_shift(const cv::Mat& a, const cv::Mat& b, int step);

	//void resizeImg(const std::vector<cv::Mat>& input, std::vector<cv::Mat>& output, int sampling_interval);
	//cv::Point2d calculateShift(const cv::Mat& img1, const cv::Mat& img2);
	//cv::Point2d alignImage(cv::Mat& moving_img, const cv::Mat& fixed_img);
	//std::vector<double> linearInterpolation(const std::vector<double>& input, int sampling_interval);
	
};

#endif // REGISTRATOR_H