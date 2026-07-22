#pragma once
#ifndef  AlignHandle_h_
#define AlignHandle_h_

#include <vector>
#include <string>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

class AlignHandle
{
public:
	std::vector<cv::Mat> AlignHandleTranslate(std::string AlignPath, std::string OriginalPath/*, std::string octaPath*/);		// 将图像进行对齐偏移处理 AlignPath:对齐数据所在路径；OriginalPath:图像所在路径（现在一般为去噪文件夹：.../denoising）

	std::vector<double> GetAlignData(std::string path);																			// 读取对齐偏移量数据 path:对齐数据所在路径
private:
	void GetOriginalData(std::string path1, /*std::string path2,*/ std::vector<cv::Mat>& oct_imgs/*, std::vector<cv::Mat>& octa_imgs*/);

	void alignAndTranslateSlice(const cv::Mat& oct_input_slice, /*const cv::Mat& octa_input_slice,*/ double offset_y, double circle_offset, cv::Mat& aligned_oct_img/*, cv::Mat& aligned_octa_img*/);

};

#endif // AlignHandle