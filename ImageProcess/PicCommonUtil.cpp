#include "PicCommonUtil.h"

 /*
 * 计算以点P为中心、长度为L的截取部分的起始点索引。
 * @param W 总长度，假设为非负整数，表示有效位置范围从0到W-1。
 * @param P 中心点位置，应在[0, W-1]范围内，但函数会处理越界情况。
 * @param L 截取长度，应为正整数。
 * @return 截取部分的起始点索引。如果输入无效，返回0。
 */
int getCutStart(int W, int P, int L) {
    // 处理无效输入
    if (L <= 0 || W <= 0) {
        return 0;
    }
    // 确保P在有效范围内
    if (P < 0) {
        P = 0;
    }
    if (P >= W) {
        P = W - 1;
    }

    // 理想起始点，使P在截取部分的中心
    int start = P - (L - 1) / 2;  // 整数除法，向下取整
    // 调整起始点，确保不超出头部
    if (start < 0) {
        start = 0;
    }

    // 计算结束点
    int end = start + L - 1;
    // 调整结束点，确保不超出尾部
    if (end >= W) {
        end = W - 1;
        start = end - L + 1;
        // 如果L > W，则截取整个长度
        if (start < 0) {
            start = 0;
        }
    }
    return start;
}
cv::Rect  PicCommonUtil::getPicCriticalArea(cv::Mat& data, int flag, const cv::Rect defRect){

    cv::Mat binaryGlobal11;
    cv::Mat binaryGlobal;
    cv::threshold(data, binaryGlobal, 100, 255, cv::THRESH_BINARY);
    //cv::threshold(data, binaryGlobal, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

    // 形态学处理
    cv::Mat morphKernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));

    cv::Mat closed;
    cv::morphologyEx(binaryGlobal, closed, cv::MORPH_CLOSE, morphKernel, cv::Point(-1, -1), 2);

    cv::Mat opened;
    cv::morphologyEx(closed, opened, cv::MORPH_OPEN, morphKernel, cv::Point(-1, -1), 1);

    // 查找轮廓
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::findContours(opened, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    double maxArea = 0;
    int maxIndex = 0;

    for (size_t i = 0; i < contours.size(); i++) {
        double area = cv::contourArea(contours[i]);
        if (area > maxArea) {
            maxArea = area;
            maxIndex = i;
        }
    }
    cv::Rect rect;
    if (contours.empty()) {
        return rect;
    }
    rect = cv::boundingRect(contours[maxIndex]);

    int height = PIC_HIGHT_3MM;
    int yStart = 0;


    if ((defRect & rect) == rect)
    {
        return defRect;
    }


    if (flag == 0)
    {
        if (rect.height <= PIC_HIGHT_3MM)
        {
            flag = 3;
        }
        else if (rect.height > PIC_HIGHT_3MM && rect.height <= PIC_HIGHT_6MM)
        {
            flag = 6;
        }
        else
        {
            flag = 12;
        }
    }


    if (flag == 3)
    {
        height = data.rows > PIC_HIGHT_3MM ? PIC_HIGHT_3MM : data.rows;
        yStart = getCutStart(data.rows, rect.y + (rect.height / 2), height);
    }
    else if (flag == 6)
    {
        height = data.rows > PIC_HIGHT_6MM? PIC_HIGHT_6MM : data.rows;
        yStart = getCutStart(data.rows, rect.y+(rect.height /2), height);
    }
    else
    {
        height = data.rows > PIC_HIGHT_12MM ? PIC_HIGHT_12MM : data.rows;
        yStart = getCutStart(data.rows, rect.y + (rect.height / 2), height);
    }
    return cv::Rect(0, yStart,data.cols, height);
}