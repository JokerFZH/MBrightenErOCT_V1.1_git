#pragma once
#ifdef IMAGEQUALITYDLL_EXPORTS
#define IMAGEQUALITYDLL __declspec(dllexport) 
#else
#define IMAGEQUALITYDLL __declspec(dllimport) 
#endif

//#include "opencv2\opencv.hpp"
#include <cmath>
#include <vector>
#include <fstream>
#include <typeinfo>
#include <iostream>
#include <stdexcept>
#include <exception>



	enum IMAGEQUALITYDLL {
		HighQuality = 0,
		LowSampleRate,
		ImageTooBright,
		ImageTooDark,
		LowSharpness,
		NonDefine
	};

	class IMAGEQUALITYDLL ImageQualityResult {
	public:
		float sample_rate;
		float bright_dist;
		float dark_dist;
		float sharpness;
		int img_result_flag;
		ImageQualityResult();
	};

	class IMAGEQUALITYDLL ImageQuality {
	public:
		//ImageQuality(string path, float sample=0.6, float sharpness=50, float intensity=0.1):
		//sample(sample), sharpness(sharpness), intensity(intensity), path(path) {}
		ImageQuality();
		ImageQuality(std::string &str);
		~ImageQuality();
		void init(float sample = 0.5, float sharpness = 50, float intensity = 0.08);
		void reset(float sample , float sharpness, float intensity);
		ImageQualityResult* image_quality(std::string &path);
		ImageQualityResult* image_quality(std::string &path, int frame);

		void im_crop(std::string path);
		//void octui::ImageQuality::im_crop(cv::Mat);

		//sample intensity distribution
		void sample_intensity_hist();
		void sample_sharpness();
		void clear();

		void MergeFiles(std::string &strPath, std::string &strFileName);

		//多次调用完成多文件到tiff的合并,不支持多线程
		//strOneFilePath == null ; 初始化
		//strFileName ！= null; 保存所有文件到strFileName
		void MergeFilesByStep(std::string &strOneFilePath, std::string &strResFileName,unsigned int CompressionTag);
		void MergeFilesByStepBigTiff(std::string &strOneFilePath, std::string &strResFileName);
		bool GetBigTiffData(std::string &pathFile, int  dir, char**data, unsigned int& width, unsigned int& height);
		

		//获取目标图像顶部在图片中的Y轴位置像素
		int GetTopLinePixel(unsigned char* data, unsigned int width, unsigned int height,
			unsigned int left, unsigned int right, unsigned int result[3], std::vector<int>& top_contours_edge);
	private:
		float sample, sharpness, intensity;
		//cv::Mat sample_crop;
		ImageQualityResult* img_quality_result;
		
		std::string m_strEndFileName;
	};
