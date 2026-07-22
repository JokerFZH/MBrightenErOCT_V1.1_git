#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <vector>
#include <string>


// 生成3D体积的enface
cv::Mat generateVolumeProjection(const std::vector<cv::Mat>& volume) 
{
    cv::Mat projection = cv::Mat::zeros(cv::Size(volume[0].cols, volume.size()), CV_8U);
	
	// 对每一个slice进行平均投影
    cv::Mat rowValues = cv::Mat::zeros(cv::Size(volume[0].cols, 1), CV_8U);
    for (int i = 0; i < volume.size();++i) {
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