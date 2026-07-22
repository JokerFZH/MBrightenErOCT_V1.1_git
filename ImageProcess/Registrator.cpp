#include "Registrator.h"
#include <ctime>
#include <iostream>
#include <stdexcept>
#include <future>
#include <chrono>
#include <algorithm>
#include <fstream>


// 计算平方差和
double calculate_ssd(const cv::Mat& a, const cv::Mat& b) {
	double ssd = 0.0;
	for (int i = 0; i < a.cols; ++i) {
		ssd += (a.at<float>(0, i) - b.at<float>(0, i)) * (a.at<float>(0, i) - b.at<float>(0, i));
	}
	return ssd;
}

// 使用 OpenCV 实现高斯平滑
std::vector<int> gaussianSmoothing(const std::vector<int>& data, int kernelSize, double sigma) {
	cv::Mat dataMat(data);
	cv::Mat smoothedMat;

	cv::GaussianBlur(dataMat, smoothedMat, cv::Size(kernelSize, 1), sigma);

	std::vector<int> smoothedData(smoothedMat.begin<int>(), smoothedMat.end<int>());

	return smoothedData;
}

// 移动平均平滑
std::vector<int> movingAverage(const std::vector<int>& data, int windowSize) {
	std::vector<int> smoothedData;
	smoothedData.reserve(data.size());

	for (int i = 0; i < data.size(); ++i) {
		int start = std::max(0, i - windowSize + 1);
		int end = i + 1;
		double sum = 0;

		for (int j = start; j < end; ++j) {
			sum += data[j];
		}

		smoothedData.push_back(sum / (end - start));
	}

	return smoothedData;
}


// a和b是一维的列向量
// 被转为行向量用于后续计算
int min_ssd_after_shift(const cv::Mat& a, const cv::Mat& b, int step) 
{
	if (a.cols != b.cols || a.rows != b.rows)
		throw std::runtime_error("Arrays must be of the same length");
	// 转置为行向量
	cv::Mat a_t = a.t();
	cv::Mat b_t = b.t();

	double new_ssd = 0;
	double current_ssd = calculate_ssd(a_t, b_t);
	double min_ssd = current_ssd;
	int result_offset = 0;

	// 向左滑动
	for (int offset = 1; offset < a_t.cols / 2; offset += step) {
		cv::Mat shifted_a(a_t.rows, a_t.cols, CV_32F, cv::Scalar(0));
		a_t(cv::Rect(offset, 0, a_t.cols - offset, a_t.rows)).copyTo(shifted_a(cv::Rect(0, 0, a_t.cols - offset, a_t.rows)));
		new_ssd = calculate_ssd(shifted_a, b_t);
		if (new_ssd < min_ssd) {
			min_ssd = new_ssd;
			result_offset = -offset;
		}
	}

	// 向右滑动
	for (int offset = 1; offset < a_t.cols / 2; offset += step) {
		cv::Mat shifted_a(a_t.rows, a_t.cols, CV_32F, cv::Scalar(0));
		a_t(cv::Rect(0, 0, a_t.cols - offset, a_t.rows)).copyTo(shifted_a(cv::Rect(offset, 0, a_t.cols - offset, a_t.rows)));
		new_ssd = calculate_ssd(shifted_a, b_t);
		if (new_ssd < min_ssd) {
			min_ssd = new_ssd;
			result_offset = offset;
		}
	}

	return result_offset;
}





std::pair<std::vector<cv::Mat>, std::vector<cv::Mat>> get_Alines(const std::vector<cv::Mat>& volume_img, const cv::Mat& cross_img)  {
	int frame = volume_img.size();		// vector的长度
	int height = volume_img[0].rows;
	int width = volume_img[0].cols;
	int BscanPosition = width / 2;
	std::vector<cv::Mat> Alines;
	std::vector<cv::Mat> Alines_ref;
	
	for (int i = 1; i <= frame - 2; ++i) {
		cv::Mat Aline(height, 1, CV_32F, cv::Scalar(0));
		for (int j = -1; j <= 1; ++j)
		{
			for (int k = -1; k <= 1; ++k)
			{
				Aline += volume_img[i + j](cv::Rect(BscanPosition + k, 0, 1, height)).clone() / 9.0;
			}
		}
			
		// 因为第一张和最后一张没做处理，让第一张跟第二张的一样，最后一张和倒数第二张一样
		if (i == 1) {
			Alines.push_back(Aline);
			Alines.push_back(Aline);
		}
		else if (i == frame - 2) {
			Alines.push_back(Aline);
			Alines.push_back(Aline);
		}
		else
		{
			Alines.push_back(Aline);
		}
	}

	// 垫边操作
	cv::Mat cross_img_pad;
	cv::copyMakeBorder(cross_img, cross_img_pad, 0, 0, 1, 1, cv::BORDER_REPLICATE);
	for (int i = 1; i <= width; ++i) {
		cv::Mat Aline(height, 1, CV_32F, cv::Scalar(0));
		for (int j = -1; j <= 1; ++j)
			Aline += cross_img_pad(cv::Rect(i + j, 0, 1, cross_img.rows)).clone() / 3.0;
		Alines_ref.push_back(Aline);
	}

	return { Alines, Alines_ref };
}


void resizeImg(const std::vector<cv::Mat>& input, std::vector<cv::Mat>& output, int sampling_interval)
{
	int raw_height = input[0].rows;
	int raw_width = input[0].cols;
	int raw_depth = input.size();

	cv::Mat resize_img;
	for (int i = 0; i < raw_depth; i += sampling_interval)
	{
		if (!input[i].empty())
		{
			cv::resize(input[i], resize_img, cv::Size(raw_width / sampling_interval, raw_height / sampling_interval), 0, 0, cv::INTER_LINEAR);
			output.push_back(resize_img.clone());
		}
	}
}

// 相位相关配准函数（返回偏移量）
cv::Point2d calculateShift(const cv::Mat& img1, const cv::Mat& img2) {

	// 转换为浮点型（phaseCorrelate要求）
	cv::Mat img1_float, img2_float;
	img1.convertTo(img1_float, CV_32F);
	img2.convertTo(img2_float, CV_32F);

	// 执行相位相关
	return cv::phaseCorrelate(img1_float, img2_float);
}

// 单次图像对齐
cv::Point2d alignImage(cv::Mat& moving_img, const cv::Mat& fixed_img) {
	cv::Point2d shift = calculateShift(fixed_img, moving_img);

	// 构建平移矩阵
	cv::Mat translation_mat = (cv::Mat_<double>(2, 3) << 1, 0, -shift.x, 0, 1, -shift.y);

	// 应用变换
	cv::warpAffine(moving_img, moving_img, translation_mat, moving_img.size(),
		cv::INTER_LINEAR, cv::BORDER_CONSTANT);

	return shift;
}

// 线性插值
std::vector<double> linearInterpolation(const std::vector<double>& input, int sampling_interval) {
	const size_t in_size = input.size();
	const size_t out_size = in_size*sampling_interval;
	std::vector<double> output;
	output.reserve(out_size);

	for (size_t i = 0; i < out_size; ++i) {
		// 计算在输入中的位置（浮点数）
		double pos = static_cast<double>(i) * (in_size - 1) / (out_size - 1);
		size_t idx = static_cast<size_t>(pos);
		double frac = pos - idx;

		// 边界检查
		if (idx + 1 >= in_size) {
			output.push_back(input.back());
			continue;
		}

		// 线性插值计算
		double val = static_cast<double>(input[idx] * (1 - frac) + input[idx + 1] * frac);
		output.push_back(val);
	}

	return output;
}


std::vector<cv::Mat> Registrator::alignImageSequence_aline(const std::vector<cv::Mat>& volume_img, const cv::Mat& cross_img, int step) {
	clock_t start = clock();
	std::pair<std::vector<cv::Mat>, std::vector<cv::Mat>> result = get_Alines(volume_img, cross_img);
	clock_t end = clock();
	double duration = static_cast<double>(end - start) / CLOCKS_PER_SEC;
	std::cout << "get_Alines() time: " << duration << " seconds" << std::endl;

	std::vector<cv::Mat> Alines = result.first;
	std::vector<cv::Mat> Alines_ref = result.second;

	clock_t start2 = clock();
	std::vector<int> offset_list(Alines.size(), 0);
	std::vector<cv::Mat> registrated_volume_img;
	for (size_t i = 0; i < Alines.size(); i += step) {
		int result_offset = min_ssd_after_shift(Alines[i], Alines_ref[i], 4);
		offset_list[i] = result_offset;
	}

	std::vector<int> offset_list_smooth;
	//offset_list_smooth = movingAverage(offset_list, 6);
	offset_list_smooth = offset_list;

	for (size_t i = 0; i < Alines.size(); i += step) {
		cv::Mat img = volume_img[i];
		cv::Mat M = (cv::Mat_<float>(2, 3) << 1, 0, 0, 0, 1, offset_list_smooth[i]);
		cv::Mat img_registrated;
		cv::warpAffine(img, img_registrated, M, img.size());
		registrated_volume_img.push_back(img_registrated);
	}

	clock_t end2 = clock();
	duration = static_cast<double>(end2 - start2) / CLOCKS_PER_SEC;
	std::cout << "warpAffine_img time: " << duration << " seconds" << std::endl;

	return registrated_volume_img;
}

/*
* 序列图像对齐
* 输入是图像序列，例如800张未对齐的B-scan
* sampling_interval可使用1、2、4；1的速度慢，效果好；4的速度快，效果变差；一般用2
*/ 
std::vector<cv::Mat> Registrator::alignImageSequence_phase(const std::vector<cv::Mat>& volume_img, int sampling_interval, std::string imagePath, bool isChangeSrc) {
	if (volume_img.empty()) {
		return volume_img;
	}
	
	std::vector<cv::Mat> resize_volume_img;
	std::vector<cv::Mat> registrated_volume_img;
	std::vector<double> offset_x;
	std::vector<double> offset_y;
	
	int raw_n = volume_img.size();
	resizeImg(volume_img, resize_volume_img, sampling_interval);
	int n = resize_volume_img.size();

	// 分配数组大小
	offset_x.resize(n, 0);
	offset_y.resize(n, 0);
	registrated_volume_img.reserve(raw_n);

	//auto start = std::chrono::high_resolution_clock::now();

	offset_x[n / 2] = 0;
	offset_y[n / 2] = 0;

#pragma omp parallel  for
	for (int i = n / 2; i > 0; i--)
	{
		cv::Point2d shift = calculateShift(resize_volume_img[i], resize_volume_img[i - 1]);
		offset_x[i - 1] = sampling_interval * shift.x;
		offset_y[i - 1] = sampling_interval * shift.y;
	}
#pragma omp parallel  for
	for (int i = n / 2; i < n - 1; i++)
	{
		cv::Point2d shift = calculateShift(resize_volume_img[i], resize_volume_img[i + 1]);
		offset_x[i + 1] = sampling_interval * shift.x;
		offset_y[i + 1] = sampling_interval * shift.y;
	}
	for (int i = n / 2; i > 0; i--)
	{
		offset_x[i - 1] += offset_x[i];
		offset_y[i - 1] += offset_y[i];
	}
	for (int i = n / 2; i < n - 1; i++)
	{
		offset_x[i + 1] += offset_x[i];
		offset_y[i + 1] += offset_y[i];
	}
		
	//// for循环并行
	//auto future1 = std::async(std::launch::async, [&]() {
	//	for (int i = n / 2; i > 0; i--)
	//	{
	//		cv::Point2d shift = alignImage(resize_volume_img[i - 1], resize_volume_img[i]);
	//		offset_x[i - 1] = sampling_interval * shift.x;
	//		offset_y[i - 1] = sampling_interval * shift.y;
	//	}
	//});

	//// for循环并行
	//auto future2 = std::async(std::launch::async, [&]() {
	//	for (int i = n / 2; i < n - 1; i++)
	//	{
	//		cv::Point2d shift = alignImage(resize_volume_img[i + 1], resize_volume_img[i]);
	//		offset_x[i + 1] = sampling_interval * shift.x;
	//		offset_y[i + 1] = sampling_interval * shift.y;
	//	}
	//});

	//// 等待两个循环完成
	//future1.get();
	//future2.get();

	// 插值
	std::vector<double> offset_x_inter = linearInterpolation(offset_x, sampling_interval);
	std::vector<double> offset_y_inter = linearInterpolation(offset_y, sampling_interval);
	// 如果输入数据是奇数个，插值后会比原图多，删掉多的
	while (offset_x_inter.size() > volume_img.size())
	{
		offset_x_inter.pop_back();
		offset_y_inter.pop_back();
	}

	std::string binPath = imagePath + "/offset_y_inter.bin";
	std::ofstream ofsBin(binPath, std::ios::binary);
	if (ofsBin.is_open()) {
		size_t count = offset_y_inter.size();
		ofsBin.write((const char*)&count, sizeof(count));
		ofsBin.write((const char*)offset_y_inter.data(), count * sizeof(double));
		ofsBin.close();
	}





	// 按照插值后的平移量移动原图
	cv::Size sz = volume_img[0].size();
	cv::Mat registrated_img;
	if (isChangeSrc)
	{
#pragma omp parallel  for
		for (int i = 0; i < volume_img.size(); i++) {
			cv::Mat translation_mat = (cv::Mat_<double>(2, 3) << 1, 0, 0, 0, 1, -offset_y_inter[i]);
			cv::warpAffine(volume_img[i], volume_img[i], translation_mat, sz,
				cv::INTER_NEAREST, cv::BORDER_WRAP);
		}
	}
	else
	{
		for (int i = 0; i < volume_img.size(); i++) {
			cv::Mat translation_mat = (cv::Mat_<double>(2, 3) << 1, 0, 0, 0, 1, -offset_y_inter[i]);
			cv::warpAffine(volume_img[i], registrated_img, translation_mat, sz,
				cv::INTER_NEAREST, cv::BORDER_WRAP);
			registrated_volume_img.push_back(registrated_img.clone());
		}
	}


	/*auto end = std::chrono::high_resolution_clock::now();
	std::chrono::duration<double> elapsed = end - start;
	std::cout << "Alignment time: " << elapsed.count() << "s" << std::endl;*/

	return registrated_volume_img;
}




void  Registrator::alignImageSequence_phase(uchar* data, int width, int height, int num, int sampling_interval, std::string imagePath)
{
	std::vector<cv::Mat> imgs;

	// 遍历目录中的所有图片
	for (unsigned long long i = 0; i < num; i++) {

		cv::Mat img_oct(height, width, CV_8UC1, data + (i * width * height));
		imgs.push_back(img_oct);
	}
	alignImageSequence_phase(imgs, sampling_interval, imagePath,true);
}