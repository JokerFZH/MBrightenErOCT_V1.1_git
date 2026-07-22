// Denoised.cpp
#include "Denoised.h"

// 默认构造函数
Denoised::Denoised() {
    // 构造函数的实现
}

// 析构函数
Denoised::~Denoised() {
    // 析构函数的实现
}


bool Denoised::setInputNodeNames(std::vector<const char*> s){
    if (!s.empty()) {
        inputNodeNames = std::move(s);
    }
    return true;
}
bool Denoised::setOutputNodeNames(std::vector<const char*> s){
    if (!s.empty()) {
        outputNodeNames = std::move(s);
    }    
    return true;
}
bool Denoised::setModelPath(const ORTCHAR_T* s){
    if (s) {
        modelPath = s;
    }
    return true;
}

/*
* @brief 原地 USM 锐化（直接修改原图）
* @param src  输入 / 输出图像（原地操作，会被覆盖）
* @param sigma 高斯模糊sigma
* @param amount 锐化强度
* @param threshold 降噪阈值
*/

void Denoised::usmSharpenInPlace(cv::Mat& src, double sigma, double amount, int threshold)
{
	if (src.empty()) return;

	// 1. 高斯模糊
	cv::Mat blurred;
	int ksize = cvRound(sigma * 3) * 2 + 1;
	cv::GaussianBlur(src, blurred, cv::Size(ksize, ksize), sigma);

	// 2. 提取细节
	cv::Mat detail;
	cv::subtract(src, blurred, detail);

	// 3. 降噪（可选）
	if (threshold > 0) {
		cv::Mat mask;
		cv::threshold(abs(detail), mask, threshold, 255, cv::THRESH_BINARY);
		bitwise_and(detail, mask, detail);
	}

	// 4. 原地加权叠加：src = src + amount * detail
	addWeighted(src, 1.0, detail, amount, 0, src);

	// 截断到 0~255 防止溢出
	src.convertTo(src, CV_8U);
}


// 伽马校正（仅第一次调用）
cv::Mat Denoised::gammaMap(const cv::Mat& src, float gamma)
{
	cv::Mat lut(1, 256, CV_8UC1);
	float inv = 1.0f / gamma;
	for (int i = 0; i < 256; i++)
	{
		float v = std::pow(i / 255.0f, inv) * 255;
		lut.at<uint8_t>(i) = cv::saturate_cast<uint8_t>(v);
	}
	cv::Mat dst;
	cv::LUT(src, lut, dst);
	return dst;
}

// 自动对比度拉伸（核心：每轮迭代必执行，拉高对比度、防止变暗）
cv::Mat Denoised::autoStretch(const cv::Mat& src)
{
	double minV, maxV;
	cv::minMaxLoc(src, &minV, &maxV);
	if (maxV - minV < 1e-6)
		return src.clone();
	cv::Mat dst;
	src.convertTo(dst, CV_8UC1, 255.0 / (maxV - minV), -minV * 255.0 / (maxV - minV));
	return dst;
}

// 【核心】基于均值+标准差生成CLAHE掩码
// maskThreshCoef: 阈值 = mean + std * maskThreshCoef，灰度高于阈值才做CLAHE
cv::Mat Denoised::generateSignalMask(const cv::Mat& gray, float maskThreshCoef)
{
    cv::Mat meanMat, stdMat;
    cv::meanStdDev(gray, meanMat, stdMat);
    double mean = meanMat.at<double>(0);
    double stdVal = stdMat.at<double>(0);

    // 计算自适应分割阈值
    double threshVal = mean + stdVal * maskThreshCoef;

    cv::Mat mask;
    // 灰度大于阈值为有效信号区(255)，背景区(0)屏蔽增强
    cv::threshold(gray, mask, threshVal, 255, cv::THRESH_BINARY);

    // 形态学小膨胀，避免有效区域边缘断裂
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2));
    cv::dilate(mask, mask, kernel);
    return mask;
}

// CLAHE 局部均衡（仅初始化执行一次）
cv::Mat Denoised::claheEnhance(const cv::Mat& src, int tileSize, float clipLimit)
{
    cv::Mat gray = src;
    if (src.channels() == 3)
        cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
    auto clahe = cv::createCLAHE(clipLimit, cv::Size(tileSize, tileSize));
    cv::Mat dst;
    clahe->apply(gray, dst);
    return dst;
}

cv::Mat Denoised::claheEnhanceWithMask(const cv::Mat& src, const cv::Mat& mask, int tileSize, float clipLimit)
{
    cv::Mat gray = src;
    if (src.channels() == 3)
        cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);

    auto clahe = cv::createCLAHE(clipLimit, cv::Size(tileSize, tileSize));
    cv::Mat claheFull;
    clahe->apply(gray, claheFull);

    // mask区域取CLAHE结果，非mask区域保留原始图像
    cv::Mat dst = gray.clone();
    claheFull.copyTo(dst, mask);
    return dst;
}

// 双边保边降噪
cv::Mat Denoised::bilateralDenoise(const cv::Mat& src, int d, double sigmaColor, double sigmaSpace)
{
    cv::Mat dst;
    cv::bilateralFilter(src, dst, d, sigmaColor, sigmaSpace);
    return dst;
}



USMParams Denoised::getAdaptiveUSMParams(const cv::Mat& gray)
{
    USMParams params;
    cv::Mat meanMat, stdMat;
    cv::meanStdDev(gray, meanMat, stdMat);
    double mean = meanMat.at<double>(0);
    double stdVal = stdMat.at<double>(0);

    if (stdVal < 22)
    {
        params.sigma = 1.4;
        params.amount = 0.7f;
        params.threshold = 6;
    }
    else if (stdVal < 45)
    {
        params.sigma = 1.1;
        params.amount = 1.2f;
        params.threshold = 4;
    }
    else
    {
        params.sigma = 0.9;
        params.amount = 1.6f;
        params.threshold = 2;
    }
    if (mean < 70)
        params.amount *= 0.8;
    return params;
}

// 改进USM：增加亮度补偿，抵消锐化变暗
cv::Mat Denoised::usmSharpenAdaptive(const cv::Mat& src)
{
    USMParams p = getAdaptiveUSMParams(src);
    cv::Mat blur;
    cv::GaussianBlur(src, blur, cv::Size(0, 0), p.sigma);
    cv::Mat dst;
    // 偏移量+2补偿整体亮度，解决锐化变暗
    cv::addWeighted(src, 1 + p.amount, blur, -p.amount, 2.0, dst);

    if (p.threshold > 0)
    {
        cv::Mat diff, mask;
        cv::absdiff(src, blur, diff);
        cv::threshold(diff, mask, p.threshold, 255, cv::THRESH_BINARY);
        src.copyTo(dst, ~mask);
    }
    return dst;
}

// 单次迭代增强单元（无伽马、无CLAHE，仅降噪+USM，后置拉伸保证对比度）
cv::Mat Denoised::enhanceIterStep(const cv::Mat& src, float alpha)
{
    cv::Mat res = src.clone();
    res = bilateralDenoise(res, 4, 20, 20);
    res = usmSharpenAdaptive(res);

    // 渐进融合
    cv::Mat blend;
    cv::addWeighted(src, 1.0f - alpha, res, alpha, 0, blend);

    // 关键：每一步强制拉伸对比度，越迭代对比越高，不会变暗
    blend = autoStretch(blend);
    return blend;
}

// 完整管线入口：初始化预处理 + 渐进迭代增强
cv::Mat Denoised::enhanceIterativePipeline(cv::Mat src, bool if_first, float stepAlpha)
{
    cv::Mat cur;
    cv::Mat signalMask = generateSignalMask(src, 1.5);
    if (if_first)
    {
        cur = autoStretch(src);
        cur = gammaMap(cur, 0.4f);
        // 仅mask区域执行CLAHE均衡
        cur = claheEnhanceWithMask(cur, signalMask, 20, 1.8);
        //cur = claheEnhance(cur, 20, 1.8);
        cur = enhanceIterStep(cur, stepAlpha);
    }
    else {
        // 仅mask区域执行CLAHE均衡
        cur = claheEnhanceWithMask(src, signalMask, 20, 1.8);
        //cur = claheEnhance(src, 20, 1.8);
        cur = enhanceIterStep(cur, stepAlpha);

    }

    return cur;
}

//// 完整管线入口：初始化预处理 + 渐进迭代增强
//cv::Mat Denoised::enhanceIterativePipeline(cv::Mat src, int iterNum, float stepAlpha)
//{
//	// ========== 初始化仅执行一次 ==========
//	cv::Mat cur = autoStretch(src);
//	cur = gammaMap(cur, 0.4f);
//	cur = claheEnhance(cur, 20, 1.8);
//
//	// ========== 迭代循环只做锐化降噪，每次自动拉伸对比度 ==========
//	for (int i = 0; i < iterNum; i++)
//	{
//		cur = enhanceIterStep(cur, stepAlpha);
//	}
//	return cur;
//}

cv::Mat Denoised::gray2Color(const cv::Mat& gray)
{
	cv::Mat color;
	cv::applyColorMap(gray, color, cv::COLORMAP_JET);
	return color;
}
