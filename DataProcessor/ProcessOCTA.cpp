#include "ProcessOCTA.h"
#include "../ImageProcess/LayerSegInference.h"
#include "../ImageProcess/LayerHandle.h"
#include "DetectONH.h"
//#include "PythonCaller.h"
#ifdef ProcessorApiDLL_EXPORTS
#include "output.cuh"
#endif
#include "../Common/Pubh/CfgPara.h"


#include <cstdlib>
#include <windows.h>
#include <fstream>
#include <iostream>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h> // Windows下的mkdir
#define mkdir(path, mode) _mkdir(path) // Windows下mkdir只有一个参数
#else
#include <sys/types.h>
#endif

#define min(a,b)            (((a) < (b)) ? (a) : (b))
#define max(a,b)            (((a) > (b)) ? (a) : (b))



// 按曲率计算偏移量
std::vector<double> circleOffset(int frames, double circle_radius) {
	std::vector<double> offsets(frames);

	// 圆弧对应的角度范围（弧度制）
	// 使用下半圆：从π到0（从左到右）
	double start_angle = acos(-1);    // 最左侧图像角度
	double end_angle = 0;         // 最右侧图像角度

	for (int i = 0; i < frames; ++i) {
		// 线性映射索引到角度
		double t = start_angle + (end_angle - start_angle) * i / (frames - 1);

		// 圆上点的y坐标：y = r * sin(t)
		// 由于我们使用下半圆，sin(t)为负值或0
		double y_on_circle = circle_radius * std::sin(t);

		// 转换为偏移量：让中间图像（t=π/2）的偏移为0
		// 两边图像的偏移量逐渐增大
		double middle_y = circle_radius * std::sin(acos(-1) / 2); // 应该为半径值
		offsets[i] = middle_y - y_on_circle;
	}

	return offsets;
}

// 图像对齐和平移函数
int alignAndTranslateSlice(const cv::Mat& oct_input_slice, const cv::Mat& octa_input_slice, double offset_y, double circle_offset,
	cv::Mat& aligned_oct_img, cv::Mat& aligned_octa_img)
{

	cv::Size img_size = oct_input_slice.size();
	cv::Mat translation_mat = (cv::Mat_<double>(2, 3) << 1, 0, 0, 0, 1, -offset_y - circle_offset);

	cv::warpAffine(oct_input_slice, aligned_oct_img, translation_mat, img_size,
		cv::INTER_NEAREST, cv::BORDER_TRANSPARENT);
	cv::warpAffine(octa_input_slice, aligned_octa_img, translation_mat, img_size,
		cv::INTER_NEAREST, cv::BORDER_TRANSPARENT);

	return 0;
}

// oct图与octa图叠加
int addColorOCTandOCTA(cv::Mat& aligned_oct_img, cv::Mat& aligned_octa_img, cv::Mat& oct_color)
{
	// 将aligned_octa_img改为红色并和aligned_oct_img叠加，叠加的权重为0.6与0.4
		// 将灰度图像转换为三通道图像
	cv::cvtColor(aligned_oct_img, oct_color, cv::COLOR_GRAY2BGR);
	// 创建红色版本的OCTA图像（像素值减小40%，即透明度为60%）
	cv::Mat octa_red = cv::Mat::zeros(aligned_octa_img.size(), CV_8UC3);

	// 将OCTA图像的灰度值乘以0.6（减小40%）作为红色通道
	cv::Mat red_channel;
	aligned_octa_img.convertTo(red_channel, CV_8U, 0.6); // 像素值乘以0.6

	std::vector<cv::Mat> channels(3);
	channels[0] = cv::Mat::zeros(aligned_octa_img.size(), CV_8U); // 蓝色通道为0
	channels[1] = cv::Mat::zeros(aligned_octa_img.size(), CV_8U); // 绿色通道为0
	channels[2] = red_channel; // 红色通道（原值的60%）

	cv::merge(channels, octa_red);
	// 直接将红色OCTA图像叠加到OCT图像上
	cv::add(oct_color, octa_red, oct_color);

	return 0;
}

// 生成二值掩膜
cv::Mat generateBinaryMask(const cv::Mat& rgbImg, const cv::Vec3b& color) {
	cv::Mat mask = cv::Mat::zeros(rgbImg.size(), CV_8UC1);

	for (int i = 0; i < rgbImg.rows; i++) {
		for (int j = 0; j < rgbImg.cols; j++) {
			cv::Vec3b pixel = rgbImg.at<cv::Vec3b>(i, j);
			if (pixel[0] == color[0] && pixel[1] == color[1] && pixel[2] == color[2]) {
				mask.at<uchar>(i, j) = 255;
			}
		}
	}

	return mask;
}

// 从二值掩膜恢复RGB图像
cv::Mat binaryMaskToRGB(const cv::Mat& binaryMask, const cv::Vec3b& color, int labelIndex) {
	cv::Mat rgbImg = cv::Mat::zeros(binaryMask.size(), CV_8UC3);

	for (int i = 0; i < binaryMask.rows; i++) {
		for (int j = 0; j < binaryMask.cols; j++) {
			if (binaryMask.at<uchar>(i, j) > 0) {
				rgbImg.at<cv::Vec3b>(i, j) = color;
			}
		}
	}

	return rgbImg;
}

// 处理一组掩膜图像
std::vector<cv::Mat> processMaskGroup(const std::vector<cv::Mat>& maskGroup) {
	if (maskGroup.empty()) return {};

	int numLabels = COLORS.size();
	int groupSize = maskGroup.size();
	cv::Size imgSize = maskGroup[0].size();

	// 为每个标签创建累加矩阵
	std::vector<cv::Mat> labelAccumulators(numLabels);
	for (int labelIdx = 0; labelIdx < numLabels; labelIdx++) {
		labelAccumulators[labelIdx] = cv::Mat::zeros(imgSize, CV_32FC1);
	}

	// 遍历组内所有图像
	for (const auto& img : maskGroup) {
		for (int labelIdx = 0; labelIdx < numLabels; labelIdx++) {
			cv::Mat binaryMask = generateBinaryMask(img, COLORS[labelIdx]);
			cv::Mat floatMask;
			binaryMask.convertTo(floatMask, CV_32FC1);
			cv::add(labelAccumulators[labelIdx], floatMask, labelAccumulators[labelIdx]);
		}
	}

	// 计算平均值并二值化
	std::vector<cv::Mat> processedLabels(numLabels);
	for (int labelIdx = 0; labelIdx < numLabels; labelIdx++) {
		cv::Mat avgMask = labelAccumulators[labelIdx] / groupSize;

		cv::Mat avgMask8U;
		avgMask.convertTo(avgMask8U, CV_8UC1);

		// 阈值
		cv::Mat binaryMask = avgMask8U > 128;
		binaryMask.convertTo(binaryMask, CV_8UC1, 255);

		processedLabels[labelIdx] = binaryMask;	// 0 255 二值图
	}

	return processedLabels;
}

// 处理所有掩膜图像
int processMaskImages(const std::vector<cv::Mat>& maskImgs, std::vector<cv::Mat>& ProcessedMasks,
	std::vector<std::vector<std::vector<int>>>& layerSurfaces, LayerSegInference* p_LayerSeg, int groupSize = 5)
{
	int totalImages = maskImgs.size();

	for (int startIdx = 0; startIdx < totalImages; startIdx += groupSize) {
		auto start = std::chrono::high_resolution_clock::now();
		int endIdx = min(startIdx + groupSize, totalImages);
		//std::cout << "processMaskImages << " << startIdx << "-" << endIdx << std::endl;

		// 获取当前组的图像
		std::vector<cv::Mat> currentGroup;
		for (int i = startIdx; i < endIdx; i++) {
			currentGroup.push_back(maskImgs[i]);
		}

		//// 如果组大小不足groupSize，用最后一张图补齐
		//while (currentGroup.size() < groupSize && !currentGroup.empty()) {
		//	currentGroup.push_back(currentGroup.back());
		//}

		// 处理当前组
		std::vector<cv::Mat> processedLabels = processMaskGroup(currentGroup);
		/*for (int k = 0; k < COLORS.size(); ++k) {
			cv::imwrite("./registration/layer_mask_labels/" + std::to_string(k) + ".png", processedLabels[k]);
		}*/

		// 图搜索计算层线
		std::vector<std::vector<int>> layerSurface;
		int layerNums = COLORS.size();
		// 参数配置 
		float smoothness = 0.1f;
		float contrast = 8.0f; // 增强对梯度的吸附
		cv::Mat labelMask;
		std::vector<int> last_layer_y;
		// 只对实际的视网膜层进行分割，0是背景
		for (int k = 1; k < layerNums + 1; ++k) {
			// 调用
			std::vector<int> layer_y;

			if (k != layerNums) {
				processedLabels[k].convertTo(labelMask, CV_32F, 1.0 / 255.0);
				layer_y = p_LayerSeg->solveLayerByDP(labelMask, smoothness, contrast, true, last_layer_y);
			}
			else
			{
				processedLabels[k - 1].convertTo(labelMask, CV_32F, 1.0 / 255.0);
				layer_y = p_LayerSeg->solveLayerByDP(labelMask, smoothness, contrast, false, last_layer_y);
			}

			layerSurface.push_back(layer_y);
			last_layer_y = layer_y;
		}
		layerSurfaces.push_back(layerSurface);

		// 将6个掩膜分配到RGB通道的不同组合
		// 创建三个通道
		cv::Mat B = cv::Mat::zeros(processedLabels[0].size(), CV_8U);
		cv::Mat G = cv::Mat::zeros(processedLabels[0].size(), CV_8U);
		cv::Mat R = cv::Mat::zeros(processedLabels[0].size(), CV_8U);

		// 分配规则：
		// B通道：Blue(1) + Cyan(4) + Magenta(5)
		cv::bitwise_or(processedLabels[1], processedLabels[4], B);
		cv::bitwise_or(B, processedLabels[5], B);
		// G通道：Yellow(0) + Green(2) + Cyan(4)
		cv::bitwise_or(processedLabels[0], processedLabels[2], G);
		cv::bitwise_or(G, processedLabels[4], G);
		// R通道：Yellow(0) + Red(3) + Magenta(5)
		cv::bitwise_or(processedLabels[0], processedLabels[3], R);
		cv::bitwise_or(R, processedLabels[5], R);
		// 合并
		cv::Mat result;
		std::vector<cv::Mat> channels = { B, G, R };
		cv::merge(channels, result);

		ProcessedMasks.push_back(result);
		// auto end = std::chrono::high_resolution_clock::now();
		// auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
		// std::cout << "time taken:" << duration.count() << "ms" << std::endl;
	}

	return 0;
}

// 对层线进行插值，补足所有层的线
void interpolateLayerSurfaces(std::vector<std::vector<std::vector<int>>>& layerSurfaces) {
	int n = layerSurfaces.size();
	if (n == 0) return;

	// 第一步：记录有效位置
	std::vector<int> validPositions;
	for (int i = 0; i < n; i++) {
		// 快速检查：假设非0值通常不在[0][0]位置
		if (!layerSurfaces[i].empty() &&
			!layerSurfaces[i][0].empty() &&
			layerSurfaces[i][0][0] != 0) {
			validPositions.push_back(i);
		}
		else {
			// 如果[0][0]是0，进一步检查
			bool hasNonZero = false;
			for (const auto& row : layerSurfaces[i]) {
				for (int val : row) {
					if (val != 0) {
						hasNonZero = true;
						break;
					}
				}
				if (hasNonZero) break;
			}
			if (hasNonZero) {
				validPositions.push_back(i);
			}
		}
	}

	if (validPositions.empty()) return;

	// 第二步：进行插值
	int lastValid = -1;
	int nextValid = 0;  // 指向下一个有效位置的索引

	for (int i = 0; i < n; i++) {
		// 更新nextValid指针
		while (nextValid < validPositions.size() && validPositions[nextValid] < i) {
			nextValid++;
		}

		// 如果当前位置是空的
		if (nextValid >= validPositions.size() || validPositions[nextValid] != i) {
			int leftDist = (lastValid >= 0) ? i - lastValid : INT_MAX;
			int rightDist = (nextValid < validPositions.size()) ?
				validPositions[nextValid] - i : INT_MAX;

			int sourceIdx = -1;
			if (leftDist <= rightDist && lastValid >= 0) {
				sourceIdx = lastValid;
			}
			else if (nextValid < validPositions.size()) {
				sourceIdx = validPositions[nextValid];
			}

			if (sourceIdx >= 0) {
				layerSurfaces[i] = layerSurfaces[sourceIdx];
			}
		}
		else {
			// 当前位置是有效的
			lastValid = i;
		}
	}
}

// 划分图像进行分割
int segmentImages(const std::vector<cv::Mat>& oct_imgs, LayerSegInference* p_LayerSeg,
	int start_index, int end_index, int interval,
	int groupSize, std::vector<std::vector<std::vector<int>>>& layerSurfaces)
{
	int labelNum = 6;
	cv::Size original_size = oct_imgs[0].size();
	cv::Mat resized_img;
	std::vector<std::vector<int>> layerSurface;
	cv::Mat maskImg;
	std::vector<cv::Mat> maskImgs;

	for (int i = start_index; i < end_index; i += interval) {
		// 缩放图像进行分割
		cv::resize(oct_imgs[i], resized_img,
			cv::Size(original_size.width / 2, original_size.height),
			0, 0, cv::INTER_NEAREST);

		// 执行分割
		p_LayerSeg->RunSession(resized_img, layerSurface, maskImg);

		// 恢复原始尺寸
		cv::resize(maskImg, maskImg, original_size, 0, 0, cv::INTER_CUBIC);
		//cv::imwrite("./registration/struct_layer/" + std::to_string(i) + ".png", maskImg);

		maskImgs.push_back(maskImg);
	}

	// 对连续mask做平均和阈值
	std::vector<cv::Mat> processwsMaskImgs;
	std::vector<std::vector<std::vector<int>>> temp_layerSurfaces;
	processMaskImages(maskImgs, processwsMaskImgs, temp_layerSurfaces, p_LayerSeg, groupSize);

	// 转为层线并对应到原图
	int n = 0;
	for (int i = start_index; i < end_index; i += interval * groupSize) {
		layerSurfaces[i] = temp_layerSurfaces[n];
		n += 1;
	}
	return 0;
}

// 多线程分割
int segmentImagesMultiProcess(const std::vector<cv::Mat>& oct_imgs, std::vector<std::vector<std::vector<int>>>& layerSurfaces, int modelType)
{
	int imgNums = oct_imgs.size();
	int interval = 4;	// 图像分割间隔
	int groupSize = 3;	// 可信度投票的每组图片数

	LayerSegInference* p_LayerSegInference = new LayerSegInference(modelType);

	std::thread t1(segmentImages, oct_imgs, p_LayerSegInference, 0, imgNums / 4, interval, groupSize, std::ref(layerSurfaces));
	std::thread t2(segmentImages, oct_imgs, p_LayerSegInference, 1 * imgNums / 4, 2 * imgNums / 4, interval, groupSize, std::ref(layerSurfaces));
	std::thread t3(segmentImages, oct_imgs, p_LayerSegInference, 2 * imgNums / 4, 3 * imgNums / 4, interval, groupSize, std::ref(layerSurfaces));
	std::thread t4(segmentImages, oct_imgs, p_LayerSegInference, 3 * imgNums / 4, imgNums, interval, groupSize, std::ref(layerSurfaces));

	// 等待线程完成
	t1.join();
	t2.join();
	t3.join();
	t4.join();

	// 清理资源
	delete p_LayerSegInference;

	// 对层线插值
	interpolateLayerSurfaces(layerSurfaces);

	return 0;
}

// ONH区域处理函数
int processONHRegion(std::vector<std::vector<std::vector<int>>>& layerSurfaces,
	const cv::Rect& rect, int image_height) {
	if (rect.height <= 0 || rect.width <= 0) return 0;

	double cx = rect.x + rect.width / 2.0;
	double cy = rect.y + rect.height / 2.0;
	double a = rect.width / 2.0;
	double b = rect.height / 2.0;

	for (int i = 0; i < layerSurfaces.size(); i++)
	{
		if (i <= rect.y || i >= rect.y + rect.height) continue;

		double dy = (i - cy) / b;
		double dy2 = dy * dy;

		if (dy2 > 1.0) return 0;

		double sqrt_part = sqrt(1.0 - dy2);
		double dx = a * sqrt_part;

		int x_left = cvRound(cx - dx);
		int x_right = cvRound(cx + dx);

		x_left = max(rect.x, min(x_left, rect.x + rect.width - 1));
		x_right = max(rect.x, min(x_right, rect.x + rect.width - 1));

		for (int j = 1; j < layerSurfaces[0].size(); j++) {
			for (int m = x_left; m <= x_right; ++m) {
				layerSurfaces[i][j][m] = image_height;
			}
		}
	}

	return 0;
}


bool ExecuteCommand(const std::string& cmd) {
	if (cmd.empty()) {
		return false;
	}
	for (char c : cmd) {

		if (c == '\n' || c == '\r' || c == '|' || c == '&' || c == ';' || c == '>' || c == '<') {
			return false;
		}
	}

	STARTUPINFOA si = { 0 };
	PROCESS_INFORMATION pi = { 0 };

	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;

	std::string cmdCopy = cmd;

	DWORD dwCreationFlags = CREATE_NO_WINDOW ;//| DETACHED_PROCESS;

	BOOL success = CreateProcessA(
		nullptr,                    // lpApplicationName
		(char*)cmdCopy.data(),             // lpCommandLine（必须可写）
		nullptr,                    // lpProcessAttributes
		nullptr,                    // lpThreadAttributes
		FALSE,                      // bInheritHandles
		dwCreationFlags,            // dwCreationFlags
		nullptr,                    // lpEnvironment
		nullptr,                    // lpCurrentDirectory
		&si,                        // lpStartupInfo
		&pi                         // lpProcessInformation
	);

	if (!success) {
		return false;
	}
	WaitForSingleObject(pi.hProcess, INFINITE);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);

	return true;
}

void ProcessOCTA::resizeImg(const std::vector<cv::Mat>& input, std::vector<cv::Mat>& output, int sampling_interval)
{
	//CfgPara* gg = CfgPara::GetInstance();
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
cv::Point2d ProcessOCTA::calculateShift(const cv::Mat& img1, const cv::Mat& img2) {

	// 转换为浮点型（phaseCorrelate要求）
	cv::Mat img1_float, img2_float;
	img1.convertTo(img1_float, CV_32F);
	img2.convertTo(img2_float, CV_32F);

	// 执行相位相关
	return cv::phaseCorrelate(img1_float, img2_float);
}

// 单次图像对齐
cv::Point2d ProcessOCTA::alignImage(cv::Mat& moving_img, const cv::Mat& fixed_img) {
	cv::Point2d shift = calculateShift(fixed_img, moving_img);
	shift.x = 0; // 保持x方向不变，y方向平移

	// 构建平移矩阵
	cv::Mat translation_mat = (cv::Mat_<double>(2, 3) << 1, 0, -shift.x, 0, 1, -shift.y);

	// 应用变换
	cv::warpAffine(moving_img, moving_img, translation_mat, moving_img.size(),
		cv::INTER_LINEAR, cv::BORDER_CONSTANT);

	return shift;
}

// 线性插值
std::vector<double> ProcessOCTA::linearInterpolation(const std::vector<double>& input, int sampling_interval) {
	const size_t in_size = input.size();
	const size_t out_size = in_size * sampling_interval;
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


/*
* 序列图像对齐
* 输入是图像序列，例如800张未对齐的B-scan
* sampling_interval可使用1、2、4；1的速度慢，效果好；4的速度快，效果变差；一般用2
*/
int ProcessOCTA::alignImageSequence_phase(const std::vector<cv::Mat>& volume_img, int sampling_interval, std::vector<double>& offset_x_inter, std::vector<double>& offset_y_inter) {
	if (volume_img.empty()) {
		return 1;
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

	for (int i = n / 2; i > 0; i--)
	{
		cv::Point2d shift = alignImage(resize_volume_img[i - 1], resize_volume_img[i]);
		offset_x[i - 1] = sampling_interval * shift.x;
		offset_y[i - 1] = sampling_interval * shift.y;
	}

	for (int i = n / 2; i < n - 1; i++)
	{
		cv::Point2d shift = alignImage(resize_volume_img[i + 1], resize_volume_img[i]);
		offset_x[i + 1] = sampling_interval * shift.x;
		offset_y[i + 1] = sampling_interval * shift.y;
	}

	// 插值
	offset_x_inter = linearInterpolation(offset_x, sampling_interval);
	offset_y_inter = linearInterpolation(offset_y, sampling_interval);
	// 如果输入数据是奇数个，插值后会比原图多，删掉多的
	while (offset_x_inter.size() > volume_img.size())
	{
		offset_x_inter.pop_back();
		offset_y_inter.pop_back();
	}

	return 0;
}

// 生成3D体积的enface
cv::Mat ProcessOCTA::generateVolumeProjection(const std::vector<cv::Mat>& volume)
{
	cv::Mat projection = cv::Mat::zeros(cv::Size(volume[0].cols, volume.size()), CV_8U);

	// 对每一个slice进行平均投影
	cv::Mat rowValues = cv::Mat::zeros(cv::Size(volume[0].cols, 1), CV_8U);
	for (int i = 0; i < volume.size(); ++i) {
		cv::reduce(volume[i], rowValues, 0, cv::REDUCE_AVG, CV_8U);
		rowValues.copyTo(projection.row(i));
	}

	// 自适应调整对比度
	cv::Mat adjustedProjection = projection.clone();
	double low_val, high_val;
	cv::Mat sorted;
	cv::sort(adjustedProjection.reshape(1, 1), sorted, cv::SORT_ASCENDING);

	int low_idx = static_cast<int>(0.003 * adjustedProjection.total());
	int high_idx = static_cast<int>(0.997 * adjustedProjection.total());
	low_val = sorted.at<uchar>(0, low_idx);
	high_val = sorted.at<uchar>(0, high_idx);

	// 线性拉伸到 [0, 255]
	cv::Mat stretched;
	adjustedProjection.convertTo(stretched, CV_32F);
	stretched = (stretched - low_val) * (255.0 / (high_val - low_val));
	cv::threshold(stretched, stretched, 0, 0, cv::THRESH_TOZERO);
	cv::threshold(stretched, stretched, 255, 255, cv::THRESH_TRUNC);
	stretched.convertTo(adjustedProjection, CV_8U);

	return adjustedProjection;
}

int ProcessOCTA::generateProjectionRow(cv::Mat& slice, cv::Mat& projection_oct, int RowIndex, int projection_height, int projection_width)
{
	if (RowIndex < 0 || RowIndex >= projection_height) {
		return 0; // 行索引超出范围
	}
	if (slice.empty() || slice.channels() != 1) {
		return 0;
	}
	cv::Mat rowValues = cv::Mat::zeros(cv::Size(slice.cols, 1), CV_8U);
	cv::reduce(slice, rowValues, 0, cv::REDUCE_AVG, CV_8U); // 沿着行方向计算均值
	rowValues.copyTo(projection_oct.row(RowIndex));

	return 1;
}

int ProcessOCTA::generateLayerProjectionRow(cv::Mat& slice, cv::Mat& projection_oct, int RowIndex, int projection_height, int projection_width,
	std::vector<std::vector<int>> layerSuface, int start_layer_idx, int end_layer_idx, int method)
{
	if (RowIndex < 0 || RowIndex >= projection_height) {
		return 0; // 行索引超出范围
	}
	if (slice.empty() || slice.channels() != 1) {
		return 0;
	}
	cv::Mat rowValues = cv::Mat::zeros(cv::Size(slice.cols, 1), CV_8U);

	// 遍历每一列
	for (int col = 0; col < slice.cols; ++col) {
		int y1, y2;
		// 获取当前列的 y1 和 y2
		if (start_layer_idx == -1) {
			y1 = 0;
		}
		else {
			y1 = layerSuface[start_layer_idx][col];
		}
		if (end_layer_idx > layerSuface.size() - 1) {
			y2 = slice.rows;
		}
		else {
			y2 = layerSuface[end_layer_idx][col];
		}

		// 检查 y1 和 y3 是否有效
		if (y1 >= y2 || y1 < 0 || y2 > slice.rows) {
			rowValues.at<uchar>(0, col) = 0;  // 无效范围，设为 0
			continue;
		}

		// 提取当前列的 y1 到 y2 之间的像素
		cv::Mat roi = slice.rowRange(y1, y2).col(col);

		if (method == 0) {
			// 计算均值投影
			rowValues.at<uchar>(0, col) = static_cast<uchar>(cv::mean(roi)[0]);
		}
		else
		{
			// 计算最大值投影
			double maxval;
			cv::minMaxLoc(roi, nullptr, &maxval);
			rowValues.at<uchar>(0, col) = static_cast<uchar>(maxval);
		}

		//2025/11/10 Lsc max
		//double maxValue;
		//cv::minMaxLoc(roi, NULL, &maxValue, NULL, NULL);
		//rowValues.at<uchar>(0, col) = static_cast<uchar>(maxValue);
	}
	rowValues.copyTo(projection_oct.row(RowIndex));

	return 1;

}

void ProcessOCTA::WriteLayerSegDataToFiles(const std::vector<std::vector<std::vector<int>>> layerData, const std::string& filename)
{
	// 提取目录路径
	std::string::size_type lastSepPos = filename.find_last_of("\\/");
	std::string dir;
	if (lastSepPos != std::string::npos) {
		dir = filename.substr(0, lastSepPos);
	}

	// 是否需要创建目录
	if (!dir.empty()) {
		// 检查目录是否存在
		struct stat info;
		if (stat(dir.c_str(), &info) != 0) {
			// 目录不存在，需要创建
			// 逐级创建目录
			std::string currentPath;
			for (size_t i = 0; i < dir.length(); i++) {
				currentPath.push_back(dir[i]);

				// 遇到路径分隔符时创建目录
				if (dir[i] == '\\' || dir[i] == '/') {
					// 跳过空路径（如根目录）
					if (currentPath.length() <= 1) continue;

					// 创建当前层级目录
#ifdef _WIN32
					if (_mkdir(currentPath.c_str()) != 0)
#else
					if (mkdir(currentPath.c_str(), 0755) != 0)
#endif
					{
						// 检查错误是否为"目录已存在"
						if (errno != EEXIST) {
							std::cerr << "警告：创建目录 " << currentPath << " 失败" << std::endl;
							// 继续尝试创建，不直接返回
						}
					}
				}
			}

			// 创建最终目录
#ifdef _WIN32
			if (_mkdir(dir.c_str()) != 0)
#else
			if (mkdir(dir.c_str(), 0755) != 0)
#endif
			{
				if (errno != EEXIST) {
					std::cerr << "错误：创建目录 " << dir << " 失败" << std::endl;
					return;
				}
			}
		}
	}

	std::ofstream stream(filename, std::ios::binary);
	if (!stream) {
		std::cerr << "无法打开文件: " << filename << std::endl;
		return;
	}

	try {
		// 写入文件数量
		const size_t fileNum = layerData.size();
		stream.write(reinterpret_cast<const char*>(&fileNum), sizeof(fileNum));

		for (const auto& layer : layerData) {
			for (const auto& linePoints : layer) {
				// 写入每条线的点个数
				const size_t pointsNum = linePoints.size();
				stream.write(reinterpret_cast<const char*>(&pointsNum), sizeof(pointsNum));

				// 写入每条线的数据
				if (!linePoints.empty()) {
					stream.write(reinterpret_cast<const char*>(linePoints.data()),
						pointsNum * sizeof(int));
				}
			}
		}

		stream.close();

	}
	catch (const std::exception& e) {
		std::cerr << "写入文件时发生错误: " << e.what() << std::endl;
		if (stream.is_open()) {
			stream.close();
		}
	}
}

int ProcessOCTA::adjustContrast(const cv::Mat& projection, cv::Mat& adjustProjection, int projection_height, int projection_width, int method) {
	if (projection.empty()) {
		return 0; // 投影矩阵为空
	}
	if (projection.rows != projection_height) {
		return 0; // 投影矩阵的行数不匹配，可能未设置大小或者未正确生成投影行
	}

	adjustProjection = projection.clone();

	if (method == 0)
	{
		double low_val, high_val;
		cv::Mat sorted;
		cv::sort(adjustProjection.reshape(1, 1), sorted, cv::SORT_ASCENDING);
		int low_idx = static_cast<int>(0.01 * adjustProjection.total());
		int high_idx = static_cast<int>(0.99 * adjustProjection.total());
		low_val = sorted.at<uchar>(0, low_idx);
		high_val = sorted.at<uchar>(0, high_idx);
		// 线性拉伸到 [0, 255]
		cv::Mat stretched;
		adjustProjection.convertTo(stretched, CV_32F);
		stretched = (stretched - low_val) * (255.0 / (high_val - low_val));
		cv::threshold(stretched, stretched, 0, 0, cv::THRESH_TOZERO);
		cv::threshold(stretched, stretched, 255, 255, cv::THRESH_TRUNC);
		stretched.convertTo(adjustProjection, CV_8U);
	}
	else if (method == 1)
	{
		//使用直方图均衡化
		cv::Mat equalized;
		cv::equalizeHist(projection, equalized);
		equalized.copyTo(adjustProjection);
	}
	else if (method == 2)
	{
		// 使用CLAHE（对比度受限自适应直方图均衡化）
		cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE();
		clahe->setClipLimit(2.0);
		clahe->apply(projection, adjustProjection);
	}
	else if (method == 3)
	{
		// 对数变换
		projection.convertTo(adjustProjection, CV_32F);
		adjustProjection += 1; // 避免log(0)
		cv::log(adjustProjection, adjustProjection);
		adjustProjection = 1.0 * adjustProjection;
		cv::normalize(adjustProjection, adjustProjection, 0, 255, cv::NORM_MINMAX, CV_8U);
	}
	else
	{
		return 0;
	}
	return 1;
}

int ProcessOCTA::get_OCTA_Projection(unsigned char* oct_input, unsigned char* octa_input, unsigned long long width, unsigned long long height, unsigned long long depth, int stepIndex, std::string saveFilePath, bool isAlign)
{
	std::vector<cv::Mat> oct_imgs;
	std::vector<cv::Mat> octa_imgs;

	// 遍历目录中的所有图片
	for (int i = 0; i < depth; i++) {

		cv::Mat img_oct(height, width, CV_8UC1, oct_input + (i * width * height));
		oct_imgs.push_back(img_oct);

		cv::Mat img_octa(height, width, CV_8UC1, octa_input + (i * width * height));
		octa_imgs.push_back(img_octa);
	}

	cv::Rect rect;
	if (m_cfg->pythonModelType == 2) {	// 视盘模式
		// 检测ONH
		cv::Mat oct_enface = generateVolumeProjection(oct_imgs);
		std::vector<DL_DETE_Output> oResult;
		DL_DETE_Output onlyResult;
		m_detectONH->RunSession(oct_enface, oResult);
		// 只保留可信度最大的一个，因为ONH只会有一个
		float max_conf = 0.0;
		for (int i = 0; i < oResult.size(); ++i) {
			if (oResult[i].confidence > max_conf) {
				onlyResult = oResult[i];
				max_conf = oResult[i].confidence;
			}
		}
		rect = onlyResult.rect;

		cv::rectangle(oct_enface, rect, (255, 255, 255), 3);
		cv::Point center(rect.x + rect.width / 2, rect.y + rect.height / 2);
		cv::Size axes(rect.width / 2, rect.height / 2);
		cv::ellipse(oct_enface, center, axes, 0, 0, 360, (255, 255, 255), 3);
		cv::imwrite("./onh_enface.png", oct_enface);
	}

	return get_OCTA_Projection(oct_imgs, octa_imgs, width, height, depth, rect, stepIndex, saveFilePath, isAlign);
}

int ProcessOCTA::get_OCTA_Projection( std::vector<cv::Mat>& oct_input,  std::vector<cv::Mat>& octa_input, unsigned long long width, unsigned long long height, unsigned long long depth, cv::Rect rect, int stepIndex, std::string saveFilePath, bool isAlign)
{

	// 临时存储分层线数据
	std::vector<std::vector<std::vector<int>>> currentChunk;

	std::string calibrat3DPath = saveFilePath + "/../calibrat3D";
	struct stat info;
	if (stat(calibrat3DPath.c_str(), &info) != 0) {
#ifdef _WIN32
		_mkdir(calibrat3DPath.c_str());
#else
		mkdir(calibrat3DPath.c_str(), 0755);
#endif
	}
	index_Lay += 1;
	clock_t start = clock();
	// 计算对齐偏移量
	std::vector<double> offset_x_inter;
	std::vector<double> offset_y_inter;
	alignImageSequence_phase(oct_input, 2, offset_x_inter, offset_y_inter);

	clock_t end = clock();
	double duration = static_cast<double>(end - start) / CLOCKS_PER_SEC;
	std::cout << "Finish align. Processing time: " << duration << " seconds" << std::endl;

	// 正圆偏移
	//std::vector<double> offset_y_circle = circleOffset(oct_input.size(), int(oct_input[0].cols)/3);
	std::vector<double> offset_y_circle(oct_input.size(), 0.0);

	std::vector<cv::Mat> registrated_oct_imgs;
	std::vector<cv::Mat> registrated_octa_imgs;
	if (!isAlign)
	{
		offset_x_inter.assign(oct_input.size(), 0);
		offset_y_inter.assign(oct_input.size(), 0);
	}

	std::string binPath = saveFilePath + "/../calibrat3D/offset_y_inter.bin";
	std::ofstream ofsBin(binPath, std::ios::binary);
	if (ofsBin.is_open()) {
		size_t count = offset_y_inter.size();
		ofsBin.write((const char*)&count, sizeof(count));
		ofsBin.write((const char*)offset_y_inter.data(), count * sizeof(double));
		ofsBin.close();
	}

	// 对齐
	for (int i = 0; i < oct_input.size(); i++) {
		cv::Mat registrated_oct_img;
		cv::Mat registrated_octa_img;

		//alignAndTranslateSlice(oct_input[i], octa_input[i], offset_y_inter[i], offset_y_circle[i],
		//	registrated_oct_img, registrated_octa_img);
		//registrated_oct_imgs.push_back(registrated_oct_img);
		//registrated_octa_imgs.push_back(registrated_octa_img);

		alignAndTranslateSlice(oct_input[i], octa_input[i], offset_y_inter[i], offset_y_circle[i],
			 oct_input[i], octa_input[i]);
		registrated_oct_imgs.push_back(oct_input[i]);
		registrated_octa_imgs.push_back(octa_input[i]);

		// 生成文件名：0000.tiff, 0001.tiff, ...
		//char octFileName[512];
		//sprintf_s(octFileName, sizeof(octFileName), "%s/%04d.tiff", calibrat3DPath.c_str(), (acq_step_index - 1) * depth + i);

//#ifdef ProcessorApiDLL_EXPORTS
//		/*Output::SaveFile(std::string(octFileName),
//			(const unsigned char*)(registrated_oct_img.data),
//			registrated_oct_img.rows,
//			registrated_oct_img.cols,
//			0);*/
//#else
//		cv::imwrite(octFileName, registrated_oct_img);
//#endif
	}
	

	// 分割
	int oct_size = oct_input.size();
	int layerNums = 6;
	int cols = oct_input[0].cols;
	std::vector<std::vector<std::vector<int>>> layerSurfaces(
		oct_size,
		std::vector<std::vector<int>>(layerNums, std::vector<int>(cols, 0))
	);	// 初始化为全0

	start = clock();
	segmentImagesMultiProcess(registrated_oct_imgs, layerSurfaces, m_cfg->pythonModelType);
	end = clock();
	duration = static_cast<double>(end - start) / CLOCKS_PER_SEC;
	std::cout << "segmentImagesMultiProcess time: " << duration << " seconds" << std::endl;

	// 扣掉ONH
	if (m_cfg->pythonModelType == 2)
	{
		//processONHRegion(layerSurfaces, rect, oct_input[0].rows);
		cv::Mat ONHmask = cv::Mat::zeros(cv::Size(cols, oct_size), CV_8UC1);
		cv::Point center(rect.x + rect.width / 2, rect.y + rect.height / 2);
		cv::Size axes(rect.width / 2, rect.height / 2);
		cv::ellipse(ONHmask, center, axes, 0, 0, 360, (255), -1);
		cv::imwrite(saveFilePath + "/ONHmask.png", ONHmask);
	}

	std::vector<std::vector<std::vector<int>>> layerSurfaces_copy = layerSurfaces;

	// 保存为对齐前的的分层线
	//for (int i = 0; i < oct_size; i++) 
	//{
	//	double total_offset = offset_y_inter[i] + offset_y_circle[i];	// 就是offset_y_inter[i]，offset_y_circle[i]恒为0
	//	for (int l = 0; l < layerNums; l++) {
	//		for (int x = 0; x < cols; x++) {
	//			if (layerSurfaces_copy[i][l][x] > 0) {
	//				layerSurfaces_copy[i][l][x] += static_cast<int>(total_offset);
	//			}
	//		}
	//	}
	//}

	// 存储当前批次的数据和对应的批号
	m_LayerDataChunks.push_back(std::make_pair(acq_step_index, layerSurfaces_copy));
	// 保存层线
	if (index_Lay >= acq_step_total)
	{
		std::vector<std::vector<std::vector<int>>> orderedLayerDataVecs;

		std::sort(m_LayerDataChunks.begin(), m_LayerDataChunks.end(),
			[](const std::pair<int, std::vector<std::vector<std::vector<int>>>>& a,
				const std::pair<int, std::vector<std::vector<std::vector<int>>>>& b) {
					return a.first < b.first;
			});

		// 正确顺序组合数据
		for (const auto& chunk : m_LayerDataChunks) {
			orderedLayerDataVecs.insert(orderedLayerDataVecs.end(),
				chunk.second.begin(), chunk.second.end());
		}

		std::string filename = saveFilePath + "/../LayerSeg/layerseg.bin";
		LayerHandle::SaveLayerSegData(orderedLayerDataVecs, filename);

		index_Lay = 0;

		m_LayerDataChunks.clear();
	}

	//// 画层线
	//for (int i = 0; i < oct_input.size(); i++) {

	//	cv::Mat layerSurfaceImg = cv::Mat::zeros(oct_input[0].size(), CV_8UC3);
	//	int layerNums = layerSurfaces[i].size();
	//	int cols = layerSurfaces[i][0].size();
	//	for (int n_layer = 0; n_layer < layerNums; n_layer++) {

	//		for (int col = 0; col < cols; col++)
	//		{
	//			cv::Point point(col, layerSurfaces[i][n_layer][col]);
	//			cv::circle(layerSurfaceImg, point, 1, COLORS[n_layer], -1);
	//		}
	//	}
	//	cv::imwrite(saveFilePath + "/../LayerSeg/" + std::to_string(i) + ".png", layerSurfaceImg);
	//}
	//
	

	// 投影并保存
	int projection_height = depth;
	int projection_width = width;
	// OCTA ILM-IPL
	cv::Mat projection_oct_01 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	cv::Mat projection_octa_01 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	// OCTA IPL-OPL
	cv::Mat projection_octa_12 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	cv::Mat projection_oct_12 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	// OCTA OPL-BM
	cv::Mat projection_octa_25 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	cv::Mat projection_oct_25 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	// OCTA BM
	cv::Mat projection_octa_5b = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	cv::Mat projection_oct_5b = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	// OCTA TOP
	cv::Mat projection_octa_t0 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	cv::Mat projection_oct_t0 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	// OCTA ILM-OPL
	cv::Mat projection_octa_02 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);
	cv::Mat projection_oct_02 = cv::Mat::zeros(cv::Size(projection_width, projection_height), CV_8U);

	for (int i = 0; i < oct_input.size(); i++) {
		// 按层线平均投影 OCT
		generateLayerProjectionRow(registrated_oct_imgs[i], projection_oct_01, i, projection_height, projection_width, layerSurfaces[i], 0, 1, 0);
		generateLayerProjectionRow(registrated_oct_imgs[i], projection_oct_12, i, projection_height, projection_width, layerSurfaces[i], 1, 2, 0);
		generateLayerProjectionRow(registrated_oct_imgs[i], projection_oct_25, i, projection_height, projection_width, layerSurfaces[i], 2, 3, 0);
		generateLayerProjectionRow(registrated_oct_imgs[i], projection_oct_5b, i, projection_height, projection_width, layerSurfaces[i], 5, layerSurfaces[i].size(), 0);
		generateLayerProjectionRow(registrated_oct_imgs[i], projection_oct_t0, i, projection_height, projection_width, layerSurfaces[i], -1, 0, 0);
		generateLayerProjectionRow(registrated_oct_imgs[i], projection_oct_02, i, projection_height, projection_width, layerSurfaces[i], 0, 2, 0);

		// 按层线平均投影 OCTA
		// ILM-IPL (0-1)
		generateLayerProjectionRow(registrated_octa_imgs[i], projection_octa_01, i, projection_height, projection_width, layerSurfaces[i], 0, 1, 1);//V1  1
		// IPL-OPL (1-2)
		generateLayerProjectionRow(registrated_octa_imgs[i], projection_octa_12, i, projection_height, projection_width, layerSurfaces[i], 1, 2, 1);//V1  0
		// OPL-BM (2-5)
		generateLayerProjectionRow(registrated_octa_imgs[i], projection_octa_25, i, projection_height, projection_width, layerSurfaces[i], 2, 3, 0);//V1  0
		// BM-底 (5-底)
		generateLayerProjectionRow(registrated_octa_imgs[i], projection_octa_5b, i, projection_height, projection_width, layerSurfaces[i], 5, layerSurfaces[i].size(), 0);//v1 0
		// TOP (顶-0)
		generateLayerProjectionRow(registrated_octa_imgs[i], projection_octa_t0, i, projection_height, projection_width, layerSurfaces[i], -1, 0, 0);//V1  0
		// ILM-OPL (0-2)
		generateLayerProjectionRow(registrated_octa_imgs[i], projection_octa_02, i, projection_height, projection_width, layerSurfaces[i], 0, 2, 1);//V1  1

	}


	adjustContrast(projection_oct_01, projection_oct_01, projection_height, projection_width, 0);
	adjustContrast(projection_oct_12, projection_oct_12, projection_height, projection_width, 0);
	adjustContrast(projection_oct_25, projection_oct_25, projection_height, projection_width, 0);
	adjustContrast(projection_oct_5b, projection_oct_5b, projection_height, projection_width, 0);
	adjustContrast(projection_oct_t0, projection_oct_t0, projection_height, projection_width, 0);
	adjustContrast(projection_oct_02, projection_oct_02, projection_height, projection_width, 0);


	adjustContrast(projection_octa_01, projection_octa_01, projection_height, projection_width, 0);
	adjustContrast(projection_octa_12, projection_octa_12, projection_height, projection_width, 0);
	adjustContrast(projection_octa_25, projection_octa_25, projection_height, projection_width, 0);
	adjustContrast(projection_octa_5b, projection_octa_5b, projection_height, projection_width, 0);
	adjustContrast(projection_octa_t0, projection_octa_t0, projection_height, projection_width, 0);
	adjustContrast(projection_octa_02, projection_octa_02, projection_height, projection_width, 0);

#ifdef ProcessorApiDLL_EXPORTS
	Output::SaveFile(saveFilePath + "/projection_oct" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_01.data), projection_oct_01.rows, projection_oct_01.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_oct_01_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_01.data), projection_oct_01.rows, projection_oct_01.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_oct_12_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_12.data), projection_oct_12.rows, projection_oct_12.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_oct_25_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_25.data), projection_oct_25.rows, projection_oct_25.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_oct_5b_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_5b.data), projection_oct_5b.rows, projection_oct_5b.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_oct_t0_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_t0.data), projection_oct_t0.rows, projection_oct_t0.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_oct_02_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_oct_02.data), projection_oct_02.rows, projection_oct_02.cols, 0);
#else
	cv::imwrite(saveFilePath + "/projection_oct" + std::to_string(stepIndex) + ".png", projection_oct);
#endif

#ifdef ProcessorApiDLL_EXPORTS
	Output::SaveFile(saveFilePath + "/projection_octa" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_01.data), projection_octa_01.rows, projection_octa_01.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_octa_01_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_01.data), projection_octa_01.rows, projection_octa_01.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_octa_12_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_12.data), projection_octa_12.rows, projection_octa_12.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_octa_25_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_25.data), projection_octa_25.rows, projection_octa_25.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_octa_5b_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_5b.data), projection_octa_5b.rows, projection_octa_5b.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_octa_t0_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_t0.data), projection_octa_t0.rows, projection_octa_t0.cols, 0);
	Output::SaveFile(saveFilePath + "/projection_octa_02_" + std::to_string(stepIndex) + ".png",
		(const unsigned char*)(projection_octa_02.data), projection_octa_02.rows, projection_octa_02.cols, 0);
#else
	cv::imwrite(saveFilePath + "/projection_octa" + std::to_string(stepIndex) + ".png", projection_octa_02);
#endif
	return 0;
}


bool ProcessOCTA::ExecuteCommandSilent(const std::string& cmd) {
	if (cmd.empty()) {
		return false;
	}
	// 2. 防止命令注入
	for (char c : cmd) {

		if (c == '\n' || c == '\r' || c == '|' || c == '&' || c == ';' || c == '>' || c == '<') {
			return false;
		}
	}
	STARTUPINFOA si = { 0 };
	PROCESS_INFORMATION pi = { 0 };

	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;

	std::string cmdCopy = cmd;

	DWORD dwCreationFlags = CREATE_NO_WINDOW | DETACHED_PROCESS;

	BOOL success = CreateProcessA(
		nullptr,                    // lpApplicationName
		(char*)cmdCopy.data(),             // lpCommandLine（必须可写）
		nullptr,                    // lpProcessAttributes
		nullptr,                    // lpThreadAttributes
		FALSE,                      // bInheritHandles
		dwCreationFlags,            // dwCreationFlags
		nullptr,                    // lpEnvironment
		nullptr,                    // lpCurrentDirectory
		&si,                        // lpStartupInfo
		&pi                         // lpProcessInformation
	);

	if (!success) {
		return false;
	}
	WaitForSingleObject(pi.hProcess, INFINITE);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);

	return true;
}


int ProcessOCTA::stitchImages(std::string images_dir_path, std::vector<int> ids)
{
	// Y方向扫描电压和重叠电压
	float overlap_volts = m_cfg->stepAcqOverLen;
	float total_volts = (m_cfg->fYRangeVCfg + m_cfg->bscan_step * m_cfg->stepAcqOverLen - m_cfg->stepAcqOverLen) / m_cfg->bscan_step;

	std::string script_path = "../conf/ImageStitcherAnts.py";
	std::string commond = "python " + script_path;
	commond = commond + " --args_images_dir_path " + images_dir_path;
	commond = commond + " --args_overlap_volts " + std::to_string(overlap_volts);
	commond = commond + " --args_total_volts " + std::to_string(total_volts);
	if(ids.size()>0){
		commond = commond + " --args_ids ";
		for (int i = 0; i < ids.size(); i++) {
			commond = commond + std::to_string(ids[i]) + ",";
		}
	}
	commond.pop_back();

	// "python E:/MBrightenErOCTV1.1-OCTA/x64/Release/ImageStitcherAnts.py --args_images_dir_path C:/oct_testData/202508/PAT202508130001/0010/original/octa --args_overlap_volts 0.2 --args_total_volts 1.65 --args_ids 0,150,300,450"
	ExecuteCommand(commond.c_str());

	return 0;

	//PythonCaller pyCaller;

	//// 调用Python脚本进行图像拼接
	//std::string scriptPath = "ImageStitcherAnts";  // Python脚本路径
	//std::string functionName = "stitch_images";  // Python函数名

	//// 准备参数
	//std::vector<std::string> args;
	//args.push_back(images_dir_path);
	//args.push_back(std::to_string(overlap_volts));
	//args.push_back(std::to_string(total_volts));
	//for (int id : ids) {
	//	args.push_back(std::to_string(id));
	//}
	//try {
	//	std::string result = pyCaller.executeScript(scriptPath, functionName, args);
	//	std::cout << "Python script executed successfully: " << result << std::endl;
	//}
	//catch (const std::exception& e) {
	//	std::cerr << "Error executing Python script: " << e.what() << std::endl;
	//	return -1;
	//}
	//return 0;
}

void ProcessOCTA::get_AcqStepTotal(int total, int index)
{
	acq_step_total = total;
	acq_step_index = index;
}
