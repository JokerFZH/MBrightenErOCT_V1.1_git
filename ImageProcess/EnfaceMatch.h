#pragma once
#include <opencv2/opencv.hpp>
#include <iostream>


// 简单的亚像素优化：在峰值周围 3x3 区域进行二次曲面拟合
static cv::Point2d refineSubPixel(const cv::Mat& response, const cv::Point& integerLoc) {
    // 边界检查
    if (integerLoc.x <= 0 || integerLoc.x >= response.cols - 1 ||
        integerLoc.y <= 0 || integerLoc.y >= response.rows - 1) {
        return cv::Point2d(static_cast<double>(integerLoc.x), static_cast<double>(integerLoc.y));
    }

    // 获取 3x3 邻域
    cv::Rect roi(integerLoc.x - 1, integerLoc.y - 1, 3, 3);
    cv::Mat patch = response(roi);

    double sumVal = 0;
    double sumX = 0, sumY = 0;
    double sumXX = 0, sumYY = 0, sumXY = 0;
    double sumZ = 0, sumXZ = 0, sumYZ = 0;

    // 最小二乘法拟合平面 z = ax + by + c (简化版，仅做加权中心或简单抛物线)
    // 这里使用更简单的质心法加权，或者标准的抛物线拟合公式
    // 为了代码简洁且稳健，使用 OpenCV 常用的抛物线拟合逻辑：
    // dx = 0.5 * (I(x+1) - I(x-1)) / (2*I(x) - I(x-1) - I(x+1))

    double center = patch.at<float>(1, 1);
    double left = patch.at<float>(1, 0);
    double right = patch.at<float>(1, 2);
    double top = patch.at<float>(0, 1);
    double bottom = patch.at<float>(2, 1);

    double dx = 0.0;
    double dy = 0.0;

    double denomX = 2 * center - left - right;
    double denomY = 2 * center - top - bottom;

    if (std::abs(denomX) > 1e-6)
        dx = 0.5 * (right - left) / denomX;

    if (std::abs(denomY) > 1e-6)
        dy = 0.5 * (bottom - top) / denomY;

    // 限制偏移量在 [-0.5, 0.5] 之间，防止拟合发散
    dx = std::max(-0.5, std::min(0.5, dx));
    dy = std::max(-0.5, std::min(0.5, dy));

    return cv::Point2d(integerLoc.x + dx, integerLoc.y + dy);
}


int locateSmallInLarge(const cv::Mat& largeImg, const cv::Mat& smallImg, cv::Point2d& topLeft,double &simlarValue)
{
    if (largeImg.empty() || smallImg.empty()) {
        std::cerr << "Error: Input images are empty!" << std::endl;
        return 1;
    }
    if (smallImg.cols > largeImg.cols || smallImg.rows > largeImg.rows) {
        std::cerr << "Error: Small image is larger than large image!" << std::endl;
        return 1;
    }

    cv::Mat largeGray, smallGray;
    if (largeImg.channels() > 1)
        cv::cvtColor(largeImg, largeGray, cv::COLOR_BGR2GRAY);
    else
        largeGray = largeImg;

    if (smallImg.channels() > 1)
        cv::cvtColor(smallImg, smallGray, cv::COLOR_BGR2GRAY);
    else
        smallGray = smallImg;

    cv::Mat matchResult;
    int method = cv::TM_CCOEFF_NORMED;
    cv::matchTemplate(largeGray, smallGray, matchResult, method);

    double minVal, maxVal;
    cv::Point minLoc, maxLoc;
    cv::minMaxLoc(matchResult, &minVal, &maxVal, &minLoc, &maxLoc);
    simlarValue = maxVal;
    double threshold = 0.75;
    if (maxVal >= threshold) {
        topLeft = cv::Point2d(static_cast<double>(maxLoc.x), static_cast<double>(maxLoc.y));

        topLeft = refineSubPixel(matchResult, maxLoc);

        std::cout << "Match found at: (" << topLeft.x << ", " << topLeft.y
            << ") with confidence: " << maxVal << std::endl;

        return 0;
    }
    else {
        std::cout << "Match fail:" << maxVal <<"\n" << std::endl;
    }

    return 1;
}


// offset.x为正，则小图靠右；offset.y为正，则小图靠下
int getEnfaceOffset(const cv::Mat& largeImg, const cv::Mat& smallImg, cv::Point2d& offset,double& simlarValue)
{
    int largeImgW = largeImg.cols;
    int largeImgH = largeImg.rows;
    int smallImgW = smallImg.cols;
    int smallImgH = smallImg.rows;

    cv::Point2d idealTopLeft = cv::Point2d(largeImgW / 2 - smallImgW / 2, largeImgH / 2 - smallImgH / 2);
    cv::Point2d realTopLeft;
    int res = locateSmallInLarge(largeImg, smallImg, realTopLeft, simlarValue);

    if (!res) {
        offset.x = realTopLeft.x - idealTopLeft.x;
        offset.y = realTopLeft.y - idealTopLeft.y;
        return 0;
    }

    return 1;
}

int calcOffsetFromSMCenter2BigLeftTop(const cv::Mat& largeImg, const cv::Mat& smallImg, cv::Point2d& offset,double& simlarValue)
{
    int smallImgW = smallImg.cols;
    int smallImgH = smallImg.rows;
   
    cv::Point2d sm_center = cv::Point2d(smallImgW / 2, smallImgH / 2);
    cv::Point2d realTopLeft;
    try {
        int res = locateSmallInLarge(largeImg, smallImg, realTopLeft, simlarValue);
        if (!res) {
            offset.x = realTopLeft.x + sm_center.x;
            offset.y = realTopLeft.y + sm_center.y;
            return 0;
        }
    }  
    catch (std::exception& ex)
    {
        std::cout << "calcOffsetFromSMCenter2BigLeftTop error!" << ex.what() << std::endl;
        return false;
    }
    return 1;
}


int calcOffsetFromSMCenter2BigCenter(const cv::Mat& largeImg, const cv::Mat& smallImg, cv::Point2d& offset,double& degree, double& simlarValue)
{
    int smallImgW = smallImg.cols;
    int smallImgH = smallImg.rows;
    int bigImgW = largeImg.cols;
    int bigImgH = largeImg.rows;
    cv::Point2d sm_center = cv::Point2d(smallImgW / 2, smallImgH / 2);
    cv::Point2d big_center = cv::Point2d(bigImgW / 2, bigImgH / 2);
    cv::Point2d realTopLeft;

    try {
        int res = locateSmallInLarge(largeImg, smallImg, realTopLeft, simlarValue);
        if (!res) {
            offset.x = realTopLeft.x + sm_center.x- big_center.x;
            offset.y = realTopLeft.y + sm_center.y- big_center.y;
            return 0;
        }
    }
    catch (std::exception& ex)
    {
        std::cout << "calcOffsetFromSMCenter2BigCenter error!" << ex.what() << std::endl;
        return 0;
    }
    return 1;
}


//int main() {
//    std::string filePath_large = "./OCTA_large2small/2/enface_merge.png";
//    std::string filePath_small = "./OCTA_large2small/2/enface_sm-2.png";
//
//    cv::Mat large_img = cv::imread(filePath_large, cv::IMREAD_GRAYSCALE);
//    cv::Mat small_img = cv::imread(filePath_small, cv::IMREAD_GRAYSCALE);
//
//    cv::Point2d offset = cv::Point2d(0, 0);
//    int res = getEnfaceOffset(large_img, small_img, offset);
//
//    if (!res) {
//        std::cout << offset.x << offset.y << std::endl;
//    }
//}

