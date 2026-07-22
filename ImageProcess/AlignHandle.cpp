#include "AlignHandle.h"
#include <vector>
#include <iostream>
#include <fstream>
#include <windows.h>

std::vector<cv::Mat> AlignHandle::AlignHandleTranslate(std::string AlignPath, std::string OriginalPath/*, std::string octaPath*/)
{
	std::vector<double> offset_y_inter = GetAlignData(AlignPath);

	std::vector<cv::Mat> oct_imgs;
	//std::vector<cv::Mat> octa_imgs;

	GetOriginalData(OriginalPath, /*octaPath,*/ oct_imgs/*, octa_imgs*/);

	std::vector<double> offset_y_circle(oct_imgs.size(), 0.0);

	std::vector<cv::Mat> registrated_oct_imgs;
	//std::vector<cv::Mat> registrated_octa_imgs;

	// 对齐
	for (int i = 0; i < oct_imgs.size(); i++) {
		cv::Mat registrated_oct_img;
		cv::Mat registrated_octa_img;
		alignAndTranslateSlice(oct_imgs[i], /*octa_imgs[i],*/ offset_y_inter[i], offset_y_circle[i], registrated_oct_img/*, registrated_octa_img*/);
		registrated_oct_imgs.push_back(registrated_oct_img);
		//registrated_octa_imgs.push_back(registrated_octa_img);
	}
	return registrated_oct_imgs;
}

std::vector<double> AlignHandle::GetAlignData(std::string path)
{
	std::vector<double> offset_y_inter;
	std::ifstream file(path, std::ios::binary);

	if (!file.is_open()) {
		std::cerr << "Error: Cannot open file: " << path << std::endl;
		return offset_y_inter; // 返回空向量
	}

	// 1. 先读取元素个数（size_t）
	size_t count;
	file.read((char*)&count, sizeof(count));

	// 2. 调整vector大小
	offset_y_inter.resize(count);

	// 3. 读取数据
	file.read((char*)offset_y_inter.data(), count * sizeof(double));

	file.close();

	return offset_y_inter;
}

void AlignHandle::GetOriginalData(std::string path1, /*std::string path2, */std::vector<cv::Mat>& oct_imgs/*, std::vector<cv::Mat>& octa_imgs*/)
{
	oct_imgs.clear();
	//octa_imgs.clear();

	int index = 0;
	while (true)
	{
		// 生成文件名 0000.tiff, 0001.tiff...
		char fileName[256];
		sprintf_s(fileName, "%04d.tiff", index);

		std::string octPath = path1 + "/" + fileName;
		//std::string octaPath = path2 + "/" + fileName;

		cv::Mat oct = cv::imread(octPath, cv::IMREAD_GRAYSCALE);
		//cv::Mat octa = cv::imread(octaPath, cv::IMREAD_GRAYSCALE);

		// 任意一张读取失败，停止
		if (oct.empty()/* || octa.empty()*/)
			break;

		oct_imgs.push_back(oct);
		//octa_imgs.push_back(octa);
		index++;
	}
}

void AlignHandle::alignAndTranslateSlice(const cv::Mat& oct_input_slice, /*const cv::Mat& octa_input_slice,*/ double offset_y, double circle_offset, cv::Mat& aligned_oct_img/*, cv::Mat& aligned_octa_img*/)
{
	cv::Size img_size = oct_input_slice.size();
	cv::Mat translation_mat = (cv::Mat_<double>(2, 3) << 1, 0, 0, 0, 1, -offset_y - circle_offset);

	cv::warpAffine(oct_input_slice, aligned_oct_img, translation_mat, img_size, cv::INTER_NEAREST, cv::BORDER_CONSTANT);
	//cv::warpAffine(octa_input_slice, aligned_octa_img, translation_mat, img_size, cv::INTER_NEAREST, cv::BORDER_CONSTANT);
}