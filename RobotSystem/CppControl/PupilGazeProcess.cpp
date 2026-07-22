#include "PupilGazeProcess.h"


using namespace cv;
using namespace cv::cuda;
using namespace cv::dnn;
using namespace std;

#include <opencv2/objdetect/objdetect.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/core/core.hpp>
//#include <opencv2/core/types.hpp>

#include "opencv2/imgcodecs/legacy/constants_c.h"
#include "opencv2/imgproc/types_c.h"
#include "opencv2/calib3d/calib3d.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include "opencv2/core/utility.hpp"
#include "opencv2/opencv.hpp"
#include "opencv2/cudaarithm.hpp"

#include "opencv2/cudaobjdetect.hpp"
#include "opencv2/cudaimgproc.hpp"
#include "opencv2/cudawarping.hpp"

#include "ThreadsPool.h"

#include<math.h>
#include<cmath>
#include<numeric>

//#include "SerialPort.h"

struct ProcessInfo
{
    cv::Mat picData;

};
ThreadsPool::Manage<ProcessInfo, 4>  m_threadPool;

cv::Ptr<cv::cuda::CascadeClassifier> eyes_left_cascad_gpu;
cv::Ptr<cv::cuda::CascadeClassifier> eyes_right_cascad_gpu;

Mat PupilGazeProcess::remap(Mat Data)
{
    return Data;
}



int neg_or_pos(int a)
{
    if (a >= 0) { return 1; }
    else { return -1; }
}

Mat calcGrayHist_pupil(const Mat& image)
{
    Mat histogram = Mat::zeros(Size(256, 1), CV_32SC1);
    int rows = image.rows;
    int cols = image.cols;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            int index = int(image.at<uchar>(r, c));
            histogram.at<int>(0, index) += 1;
        }
    }
    return histogram;
}

int otsuThresh_pupil(const Mat& image, Mat& thresh_out)
{
    // 计算灰度直方图
    Mat histogram = calcGrayHist_pupil(image);
    // 归一化灰度直方图
    Mat normHist;
    histogram.convertTo(normHist, CV_32FC1, 1.0 / (image.rows * image.cols), 0.0);
    // 计算累加直方图（零阶累积矩）和一阶累积矩
    Mat zeroCumuMomnet = Mat::zeros(Size(256, 1), CV_32FC1);
    Mat oneCumuMoment = Mat::zeros(Size(256, 1), CV_32FC1);
    for (int i = 0; i < 256; i++)
    {
        if (i == 0)
        {
            zeroCumuMomnet.at<float>(0, i) = normHist.at<float>(0, i);
            oneCumuMoment.at<float>(0, i) = i * normHist.at<float>(0, i);
        }
        else
        {
            zeroCumuMomnet.at<float>(0, i) = zeroCumuMomnet.at<float>(0, i - 1) + normHist.at<float>(0, i);
            oneCumuMoment.at<float>(0, i) = oneCumuMoment.at<float>(0, i - 1) + i * normHist.at<float>(0, i);
        }
    }
    // 计算类间方差
    int thresh = 0;
    float variance = 0, varianceTmp;
    float mean = oneCumuMoment.at<float>(0, 255);
    for (int i = 0; i < 256; i++)
    {
        if (zeroCumuMomnet.at<float>(0, i) == 0 || zeroCumuMomnet.at<float>(0, i) == 1)
        {
            varianceTmp = 0;
        }
        else
        {
            float cofficient = zeroCumuMomnet.at<float>(0, i) * (1.0 - zeroCumuMomnet.at<float>(0, i));
            varianceTmp = pow(mean * zeroCumuMomnet.at<float>(0, i) - oneCumuMoment.at<float>(0, i), 2.0) / cofficient;
        }
        if (variance < varianceTmp)
        {
            thresh = i;
            variance = varianceTmp;
        }
    }
    // 阈值处理
    cv::threshold(image, thresh_out, thresh, 255, THRESH_BINARY);
    return thresh;
}

int threshold_max_peak(const Mat& image, Mat& thresh_out, int ROI_min, int ROI_max, float width, bool ifINV, int SELECT_METHOD) {
    int thresh = 0;
    Mat histogram = calcGrayHist_pupil(image);
    Mat ROI_histogram = histogram(Range(0, 1), Range(ROI_min, ROI_max + 1));
    double maxVal;
    cv::minMaxLoc(ROI_histogram, 0, &maxVal);
    maxVal = maxVal;

    cv::Mat mask = ROI_histogram >= maxVal * width;
    std::vector<int> width_peak;
    for (int i = 0; i < mask.total(); i++) {
        if (mask.at<uchar>(i)) {
            width_peak.push_back(i + ROI_min);
        }
    }

    int width_right = 0;
    if (SELECT_METHOD == 0) {   // 计算方差剔除异常值
        
        double sum = std::accumulate(std::begin(width_peak), std::end(width_peak), 0.0);
        double mean = sum / width_peak.size();
        double accum = 0;
        if (width_peak[width_peak.size() - 1] > 20)
        {
            mean = sum / width_peak.size();
        }
        std::for_each(std::begin(width_peak), std::end(width_peak), [&](const float d) {
            accum += (d - mean) * (d - mean);
            });
        double stdev = sqrt(accum / width_peak.size());

        for (int i = width_peak.size() - 1; i > 0; i--) {
            if (abs(width_peak[i] - mean) > 3 * stdev) {}
            else {
                width_right = width_peak[i];
                break;
            }
        }
    }
    else if (SELECT_METHOD == 1) {  // 判断数组跳变（不连续）去除异常值
        if (ifINV) {    // 取峰宽的右边
            int min_pixel = width_peak[0];
            for (int i = width_peak.size() - 1; i >= 0; --i) {
                if (min_pixel + i < width_peak[i] - 3) {
                    // 第一个元素的值+下标的值还不到这个元素的值，且还差3以上，认为是跳跃较大了
                }
                else {
                    width_right = width_peak[i];
                    break;
                }
            }
            thresh = width_right - 1;
        }
        else {  // 取峰宽的左边
            int max_pixel = width_peak[width_peak.size() - 1];
            for (int i = 0; i <= width_peak.size() - 1; ++i) {
                if (max_pixel - (width_peak.size() - 1) + i <= width_peak[i] + 3) {
                    width_right = width_peak[i];
                    break;
                }
                else {
                    //
                }
            }
            thresh = width_right - 1;
        }
        
    }

    
    if (ifINV) {
        cv::threshold(image, thresh_out, thresh, 255, cv::THRESH_BINARY_INV);
    }
    else {
        cv::threshold(image, thresh_out, thresh, 255, cv::THRESH_BINARY);
    }

    return thresh;
}

double get_point_distance(cv::Point point1, cv::Point point2) {
    double distance = 0;
    distance = pow(point1.x - point2.x, 2) + pow(point1.y - point2.y, 2);
    distance = sqrt(distance);
    return distance;
}

int ellipseCenter_pupil(const Mat& image, RotatedRect& ellipse_rect)
{
    cv::GaussianBlur(image, image, cv::Size(5, 5), 1);
    Mat structEle = getStructuringElement(1, Size(12, 12));
    Mat threshImage_2;
    threshold_max_peak(image, threshImage_2, 0, 128, 0.50, true, 1);
    Mat dilate_img;
    dilate(threshImage_2, dilate_img, structEle);

    std::vector< std::vector <cv::Point> > contours; //轮廓集
    std::vector<cv::Vec4i> hierarchy; //层级
    std::vector< cv::Point >contour; //瞳孔的轮廓
    findContours(dilate_img, contours, hierarchy, RETR_CCOMP, CHAIN_APPROX_TC89_KCOS);
    if (contours.empty())
    {
        return 1;
    }

    // 寻找面积最大的轮廓
    unsigned long long max_contour = 0;
    double max_area = cv::contourArea(cv::InputArray(contours[0]), false);

    for (unsigned long long i = 1; i < contours.size(); i++) {
        double temp_area = cv::contourArea(cv::InputArray(contours[i]), false);
        if (max_area < temp_area) {
            max_area = temp_area;
            max_contour = i;
        }
    }
    contour = contours[max_contour];

    if (contour.size() < 6)
    {
        return 1;
    }
    ellipse_rect = fitEllipse(contour);

    if (((ellipse_rect.size.width) < (ellipse_rect.size.height) ? (ellipse_rect.size.height) : (ellipse_rect.size.width)) >
        ((ellipse_rect.size.width) > (ellipse_rect.size.height) ? (ellipse_rect.size.height) : (ellipse_rect.size.width)) * 3.0)
    {
        return 1;	// 长轴短轴比超过3，就算失败
    }
    
    if (ellipse_rect.center.x > image.cols || ellipse_rect.center.y > image.rows || ellipse_rect.center.x < 0 || ellipse_rect.center.y < 0)
    {
        return 1;   // 椭圆中心超范围
    }

    if (ellipse_rect.size.width > image.cols * 3 / 2 && ellipse_rect.size.height > image.rows * 3 / 2)
    {
        return 1;   // 椭圆大小超范围
    }

    return 0;
}

int ellipseCenter_glint(const Mat& image, vector<Point>& glint_centers, Point pupil_center_in_Box, int pupil_radius) {

    cv::GaussianBlur(image, image, cv::Size(5, 5), 1);
    Mat structEle = getStructuringElement(1, Size(12, 12));
    std::vector< std::vector <cv::Point> > contours; //轮廓集
    std::vector<cv::Vec4i> hierarchy; //层级
    std::vector< cv::Point >contour; //瞳孔的轮廓

    Mat threshImage_1;
    threshold_max_peak(image, threshImage_1, 200, 255, 0.1, false, 1);
    dilate(threshImage_1, threshImage_1, structEle);
    erode(threshImage_1, threshImage_1, structEle);
    //cv::imwrite("../RobotSystem/threshImage_1.png", threshImage_1);

    std::vector< std::vector <cv::Point> > glint_contours; //亮点的轮廓
    findContours(threshImage_1, glint_contours, hierarchy, RETR_CCOMP, CHAIN_APPROX_TC89_KCOS);
    if (glint_contours.empty())
    {
        return 1;
    }
    for (int i = 0; i < glint_contours.size(); ++i) {
        if (glint_contours[i].size() >= 6)
        {
            RotatedRect glint_ellipse_rect = fitEllipse(glint_contours[i]);glint_ellipse_rect = fitEllipse(glint_contours[i]);
            // 亮点轮廓面积小于某值才取
            // 长轴比短轴 比值小于某值才取
            // 亮点与瞳孔的距离小于瞳孔半径的1.5倍才取
            // 亮点与瞳孔的距离大于瞳孔半径的0.5倍才取，排除OCT扫描点
            if (glint_ellipse_rect.size.area() < 1000 && 
                ((glint_ellipse_rect.size.width) < (glint_ellipse_rect.size.height) ? (glint_ellipse_rect.size.height) : (glint_ellipse_rect.size.width)) <=
                ((glint_ellipse_rect.size.width) > (glint_ellipse_rect.size.height) ? (glint_ellipse_rect.size.height) : (glint_ellipse_rect.size.width)) * 6.0 &&
                get_point_distance(glint_ellipse_rect.center, pupil_center_in_Box) <= (double)(1.5 * pupil_radius) &&
                get_point_distance(glint_ellipse_rect.center, pupil_center_in_Box) >= (double)(0.2 * pupil_radius)) 
            {
                // 每个亮点位置取x个相邻的像素点
                glint_centers.push_back(glint_ellipse_rect.center);
                //glint_centers.push_back(cv::Point2f(glint_ellipse_rect.center.x + 1.0, glint_ellipse_rect.center.y + 1.0));
                //glint_centers.push_back(cv::Point2f(glint_ellipse_rect.center.x - 1.0, glint_ellipse_rect.center.y - 1.0));
            }
            else
            {
                int d = 111;
            }
             
            // 亮点之间的最大距离小于某值才取
            

            // 亮点中心距离瞳孔中心距离小于某值才取
            /*if (get_point_distance(glint_ellipse_rect.center, ellipse_rect.center) <= ellipse_rect.size.height / 2) {
                glint_centers.push_back(glint_ellipse_rect.center);
            }*/
        }
    }

    return 0;

}

int calculate_angle(const cv::Mat& inputData, cv::Point& pupil_center, vector<cv::Point>& glint_centers, cv::Point& glint_co_center, cv::RotatedRect& glintRect,
    vector<double>& point_camera_actural, vector<double>& EulerAngle, double* required_Angle, double z_d, double radio, double eye_R)
{
    if (glint_centers.size() < 6 || glint_centers.size() > 35) {
        // 亮点数不够或者太多
        return 1;
    }
    
    cv::RotatedRect glint_ellipse = cv::fitEllipse(glint_centers);
    glintRect = glint_ellipse;
    glint_co_center = glint_ellipse.center;

    if (((glint_ellipse.size.width) < (glint_ellipse.size.height) ? (glint_ellipse.size.height) : (glint_ellipse.size.width)) >
        ((glint_ellipse.size.width) > (glint_ellipse.size.height) ? (glint_ellipse.size.height) : (glint_ellipse.size.width)) * 5.0)
    {
        return 1;	// 椭圆长轴短轴比超过1.5，就算失败
    }
    // 绘制亮点椭圆
    //ellipse(inputData, glint_ellipse, Scalar(255, 255, 255), 1, 8);
    //arrowedLine(inputData, pupil_center, glint_co_center, (255, 255, 255), 2);

    //double radio = PupilPixelSize;    // 分辨率因子，每个像素对应的物理尺寸
    // 图像上的坐标转换到物理空间坐标
    vector<double> point_pupil = { 0.0, 0.0, 0.0 };
    // y轴取反
    vector<double> point_glint = { double(glint_co_center.x - pupil_center.x) * radio, double(glint_co_center.y - pupil_center.y) * radio * (-1), 0.0 };

    // 小球坐标系中
    if (point_glint[0] * point_glint[0] + point_glint[1] * point_glint[1] == 0) {
        // 两个椭圆完全重叠了，角度为0
        EulerAngle[0] = 0;
        EulerAngle[1] = 0;
        EulerAngle[2] = 0;
        return 0;
    }
    double cos_theta = point_glint[1] / sqrt(point_glint[0] * point_glint[0] + point_glint[1] * point_glint[1]);
    double theta = acos(cos_theta);
    double sin_phi = 0;
    if (theta == 0) {
        sin_phi = point_glint[1] / (eye_R * cos(theta));
    }
    else {
        sin_phi = point_glint[0] / (eye_R * sin(theta));
    }
    double phi = asin(sin_phi);
    // 左手坐标系，z轴取反
    point_glint[2] = -eye_R * cos(phi);

    // 大球坐标系中
    double robot_R = eye_R + z_d;
    vector<double> point_camera = { 0.0, 0.0, 0.0 };
    point_camera[0] = robot_R * sin(phi) * sin(theta);
    point_camera[1] = robot_R * sin(phi) * cos(theta);
    point_camera[2] = robot_R * cos(phi);
    // 确保在大球小球上坐标的正负号一致
    point_camera[0] = neg_or_pos(point_glint[0]) * abs(point_camera[0]);
    point_camera[1] = neg_or_pos(point_glint[1]) * abs(point_camera[1]);
    point_camera[2] = neg_or_pos(point_glint[2]) * abs(point_camera[2]);

    // 平移坐标系，让原点在相机中心
    point_camera_actural = { 0.0, 0.0, 0.0 };
    point_camera_actural[0] = point_camera[0] + 0;
    point_camera_actural[1] = point_camera[1] + 0;
    point_camera_actural[2] = point_camera[2] + robot_R;

    // alpha-绕x轴旋转；belta-绕y轴旋转
    double sin_alpha = point_glint[1] / sqrt(point_glint[1] * point_glint[1] + point_glint[2] * point_glint[2]);
    double sin_belta = point_glint[0] / sqrt(point_glint[0] * point_glint[0] + point_glint[2] * point_glint[2]);
    if (abs(sin_alpha) > 1 || abs(sin_belta) > 1)
    {
        return 1;
    }
    EulerAngle[0] = asin(sin_alpha) * 180 / cos(-1);
    EulerAngle[1] = -asin(sin_belta) * 180 / cos(-1);
    EulerAngle[2] = 0;
    
    int a = 0;
    if (EulerAngle[0] <= 0.1 && EulerAngle[1] <=  0.1) {
        a = 0;
    }

    // 其他非正常数
    if (isnan(EulerAngle[0]) || isnan(EulerAngle[1]))
    {
        // 角度失败
        cout << "isnanisnanisnanisnanisnanisnanisnan" << endl;
        return 1;
    }

    //cout << EulerAngle[0] << " , " << EulerAngle[1] << endl;

    return 0;
}

PupilGazeProcess::PupilGazeProcess()
{
 
    m_threadPool.RegProcessFun(PupilGazeProcess::AlgProcessFunc, this);

    //加载yolo
    string model_path = "./yolo/weights/my_best_pupil0509.onnx";
    //string model_path = "./yolo/weights/my_best_pupil0430.onnx";
    vector<Output> results;
    if (readModel(net, model_path, true)) {
        cout << "read net success." << endl;
    }
    else {
        cout << "read net false!" << endl;
    }
}

PupilGazeProcess::~PupilGazeProcess()
{

}

bool PupilGazeProcess::readModel(cv::dnn::Net& net, string& netPath, bool isCuda = false) 
{
    try {
        net = dnn::readNet(netPath);
    }
    catch (const std::exception&) {
        return false;
    }
    //cuda
    if (isCuda) {
        cout << "使用CUDA" << endl;
        net.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
        net.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);

    }
    //cpu
    else {
        cout << "使用CPU" << endl;
        net.setPreferableBackend(cv::dnn::DNN_BACKEND_DEFAULT);
        net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
    }
    return true;
}

    


bool PupilGazeProcess::Detect(const Mat& SrcImg, Net& net, vector<Output>& output) {
    // 减去背景中的亮点 
    /******************(临时操作，后续需要改进)***********************/
    Mat background = cv::imread("../RobotSystem/yolo/pupil_bg/bg.bmp", cv::IMREAD_GRAYSCALE);
    Mat SrcImgSubBg;
    cv::subtract(SrcImg, background, SrcImgSubBg);
    //cv::imwrite("../RobotSystem/yolo/pupil_bg/output.bmp", SrcImgSubBg);

    // SrcImg --> SrcImgSubBg
    Mat blob;
    int col = SrcImgSubBg.cols;
    int row = SrcImgSubBg.rows;
    int maxLen = MAX(col, row);
    Mat SrcImgRGB;
    cv::cvtColor(SrcImgSubBg, SrcImgRGB, COLOR_GRAY2BGR);
    Mat netInputImg = SrcImgRGB.clone();
    /*if (maxLen > 1.2 * col || maxLen > 1.2 * row) {
        Mat resizeImg = Mat::zeros(maxLen, maxLen, CV_8UC3);
        Mat tmp = resizeImg(Rect(0, 0, col, row));
        SrcImg.copyTo(tmp);
        netInputImg = resizeImg;
    }*/

    blobFromImage(netInputImg, blob, 1 / 255.0, cv::Size(netWidth, netHeight), cv::Scalar(0, 0, 0), true, false);
    net.setInput(blob);

    std::vector<cv::Mat> netOutputImg;
    //net.enableWinograd(false);
    net.forward(netOutputImg, net.getUnconnectedOutLayersNames());

    std::vector<int> classIds;//结果id数组
    std::vector<float> confidences;//结果每个id对应置信度数组
    std::vector<cv::Rect> boxes;//每个id矩形框

    float ratio_h = (float)netInputImg.rows / netHeight;
    float ratio_w = (float)netInputImg.cols / netWidth;
    int net_width = className.size() + 5;  //输出的网络宽度是类别数+5
    float* pdata = (float*)netOutputImg[0].data;

    for (int stride = 0; stride < 3; stride++) {    //stride
        int grid_x = (int)(netWidth / netStride[stride]);
        int grid_y = (int)(netHeight / netStride[stride]);
        for (int anchor = 0; anchor < 3; anchor++) { //anchors
            for (int i = 0; i < grid_y; i++) {
                for (int j = 0; j < grid_x; j++) {
                    float box_score = pdata[4]; //Sigmoid(pdata[4]);//获取每一行的box框中含有某个物体的概率
                    if (box_score > boxThreshold) {
                        cv::Mat scores(1, className.size(), CV_32FC1, pdata + 5);
                        Point classIdPoint;
                        double max_class_socre;
                        cv::minMaxLoc(scores, 0, &max_class_socre, 0, &classIdPoint);
                        max_class_socre = (float)max_class_socre; //Sigmoid((float)max_class_socre);
                        if (max_class_socre > classThreshold) {
                            float x_center = pdata[0];
                            float y_center = pdata[1];
                            float w = pdata[2];
                            float h = pdata[3];
                            float left = (x_center - 0.5 * w) * ratio_w;
                            float top = (y_center - 0.5 * h) * ratio_h;
                            classIds.push_back(classIdPoint.x);
                            confidences.push_back(max_class_socre * box_score);
                            boxes.push_back(Rect_<float>(left, top, w * ratio_w, h * ratio_h));
                        }
                    }
                    pdata += net_width;//下一行
                }
            }
        }
    }

    //执行非最大抑制以消除具有较低置信度的冗余重叠框（NMS）
    vector<int> nms_result;
    NMSBoxes(boxes, confidences, classThreshold, nmsThreshold, nms_result);
    for (int i = 0; i < nms_result.size(); i++) 
    {
        int idx = nms_result[i];
        Output result;
        result.id = classIds[idx];
        result.confidence = confidences[idx];
        result.rect = boxes[idx];
        output.push_back(result);
    }

    if (output.size())
        return true;
    else
        return false;
}

bool PupilGazeProcess::getpupil(BYTETracker* tracker, const cv::Mat &inputData, cv::Vec3f &center, cv::RotatedRect& ellipse_rect, cv::RotatedRect& glintRect,
    double z_d, std::vector<double>& EulerAngle, bool& AngleRes)
{
   // return false;

    vector<Output> result;
    vector<Output> DetectedPupil;
    int r_pupil = -1;
    int r_iris = -1;

    Mat pupilBox;
    Mat irisBox;
    //RotatedRect ellipse_rect;
    vector<cv::Point> glint_centers;
    Point pupil_center;
    Point circle_center;
    Point glint_co_center;

    ellipse_rect.size.width = 0;
    ellipse_rect.size.height = 0;
    glintRect.size.width = 0;
    glintRect.size.height = 0;

    if (Detect(inputData, net, result)) 
    {
        // 筛选
        for (int i = 0; i < result.size(); i++) 
        {
            if (result[i].id == 0) {
                r_pupil = i;
            }
            else if (result[i].id == 1) {
                r_iris = i;
            }
        }

        // 如果识别到瞳孔或者虹膜，r_pupil和r_iris至少一个为0
        // 只要瞳孔没识别到就返回
        if (r_pupil == -1) {
            return false;
        }

        // 找瞳孔中心
        if (r_pupil != -1 && result[r_pupil].id == 0)
        {
            DetectedPupil.push_back(result[r_pupil]);
            // 瞳孔椭圆拟合
            //if (result[r_pupil].rect.x >= 0 && result[r_pupil].rect.y >= 0)
            if (1)
            {
                pupilBox = inputData(Range(max(result[r_pupil].rect.y, 0), min(result[r_pupil].rect.y + result[r_pupil].rect.height, inputData.rows)),
                    Range(max(result[r_pupil].rect.x, 0), min(result[r_pupil].rect.x + result[r_pupil].rect.width, inputData.cols)));
                
                EulerAngle[0] = 0; EulerAngle[1] = 0; EulerAngle[2] = 0;
                //if (ellipseCenter_pupil(pupilBox, ellipse_rect))  //椭圆拟合失败就用框中心
                if (1)
                {
                    circle_center = Point(result[r_pupil].rect.x + result[r_pupil].rect.width / 2, result[r_pupil].rect.y + result[r_pupil].rect.height / 2);
                    pupil_center = circle_center;
                }
                else    //椭圆拟合成功
                {
                    // 眼睛识别框裁剪的小图上的椭圆坐标要重新配对到原图大图上
                    pupil_center = Point(ellipse_rect.center.x + result[r_pupil].rect.x, ellipse_rect.center.y + result[r_pupil].rect.y);

                    // 将椭圆短轴扩展至等于长轴，角度不变
                    double alpha = (ellipse_rect.angle) * acos(-1) / 180.0;
                    int delta = 0;
                    if (ellipse_rect.size.width <= ellipse_rect.size.height)
                    {
                        delta = int((ellipse_rect.size.height - ellipse_rect.size.width) / 2);
                        ellipse_rect.size.width = ellipse_rect.size.height;
                    }
                    else
                    {
                        delta = int((ellipse_rect.size.width - ellipse_rect.size.height) / 2);
                        ellipse_rect.size.height = ellipse_rect.size.width;
                    }

                    // 用虹膜来判断瞳孔哪部分被遮挡，从而知道往哪边修改中点
                    if (r_iris != -1 && result[r_iris].id == 1)
                    {
                        Point iris_center = Point(result[r_iris].rect.x + result[r_iris].rect.width / 2, result[r_iris].rect.y + result[r_iris].rect.height / 2);
                        if (pupil_center.y >= iris_center.y) // 瞳孔中心在虹膜中心以下，说明是眼睛下半部被遮挡
                        {
                            // 椭圆往下移
                            pupil_center.y = int(pupil_center.y + delta * sin(alpha));
                        }
                        else if (pupil_center.y < iris_center.y) // 瞳孔中心在虹膜中心以上，说明是眼睛上半部被遮挡
                        {
                            // 椭圆往上移
                            pupil_center.y = int(pupil_center.y - delta * sin(alpha));
                        }
                        if (pupil_center.x >= iris_center.x) // 瞳孔中心在虹膜中心右侧，说明是眼睛右半部被遮挡
                        {
                            // 椭圆往右移
                            pupil_center.x = int(pupil_center.x + delta * cos(alpha));
                        }
                        else if (pupil_center.x < iris_center.x) // 瞳孔中心在虹膜中心左侧，说明是眼睛左半部被遮挡
                        {
                            // 椭圆往左移
                            pupil_center.x = int(pupil_center.x - delta * cos(alpha));
                        }
                    }
                    else
                    {
                        pupil_center.y = int(pupil_center.y - delta * sin(alpha));
                        pupil_center.x = int(pupil_center.x - delta * cos(alpha));
                    }


                    ellipse_rect.center = pupil_center;
                    circle_center = pupil_center;

                }
                
                // 对识别到的瞳孔进行追踪
                vector<STrack> TrackedPupil_stracks = tracker->update(DetectedPupil);
                for (int i = 0; i < TrackedPupil_stracks.size(); i++)
                {
                    vector<float> tlwh = TrackedPupil_stracks[i].tlwh;
                    // 直接用识别框做椭圆矩形
                    ellipse_rect = cv::RotatedRect(cv::Point(tlwh[0] + tlwh[2] / 2, tlwh[1] + tlwh[3] / 2), cv::Size2f(tlwh[2], tlwh[3]), 0);

                    center[0] = tlwh[0] + tlwh[2] / 2;
                    center[1] = tlwh[1] + tlwh[3] / 2;
                    center[2] = tlwh[3] / 2;

                    putText(inputData, format("%d", TrackedPupil_stracks[i].track_id), Point(tlwh[0], tlwh[1] - 5),
                        0, 3, Scalar(255, 255, 255), 3, LINE_AA);
                }

                //rectangle(inputData, result[r_pupil].box, cv::Scalar(255, 255, 255), 2);

            }

            
        }

        // 如果识别到虹膜就提取虹膜内的亮点
        if (r_iris != -1 && result[r_iris].id == 1)     
        {

            // 提取虹膜内的LED亮点
            if (result[r_iris].rect.x >= 0 && result[r_iris].rect.y >= 0)
            {
                irisBox = inputData(Range(result[r_iris].rect.y, result[r_iris].rect.y + result[r_iris].rect.height), Range(result[r_iris].rect.x, result[r_iris].rect.x + result[r_iris].rect.width));
                Point pupil_center_in_irisBox;
                pupil_center_in_irisBox.x = pupil_center.x - result[r_iris].rect.x;
                pupil_center_in_irisBox.y = pupil_center.y - result[r_iris].rect.y;
                int pupil_radius = ellipse_rect.size.width / 2;

                if (ellipseCenter_glint(irisBox, glint_centers, pupil_center_in_irisBox, pupil_radius))
                {
                    // 亮点检测失败
                    
                    // 角度无法计算，返回required_Angle，以保持不动
                    AngleRes = false;
                    EulerAngle[0] = m_settingInfo->requiredAngle_pupil[0];
                    EulerAngle[1] = m_settingInfo->requiredAngle_pupil[1];
                    EulerAngle[2] = m_settingInfo->requiredAngle_pupil[2];
                }
                else {
                    // 绘制LED亮点中心
                    for (int j = 0; j < glint_centers.size(); ++j) {
                        glint_centers[j] = Point(glint_centers[j].x + result[r_iris].rect.x, glint_centers[j].y + result[r_iris].rect.y);
                        circle(inputData, glint_centers[j], 2, cv::Scalar(0, 0, 0), -1, 5);
                    }
                    //// 计算旋转的角度
                    vector<double> point_camera_actural;
                    int res = calculate_angle(inputData, pupil_center, glint_centers, glint_co_center, glintRect, point_camera_actural, EulerAngle, m_settingInfo->requiredAngle_pupil, z_d, m_settingInfo->PupilPixelSize, m_settingInfo->eye_R);
                    if (res) {
                        AngleRes = false;
                        // 角度计算失败，返回required_Angle，以保持不动
                        EulerAngle[0] = m_settingInfo->requiredAngle_pupil[0];
                        EulerAngle[1] = m_settingInfo->requiredAngle_pupil[1];
                        EulerAngle[2] = m_settingInfo->requiredAngle_pupil[2];
                    }
                    else
                    {
                        AngleRes = true;
                    }
                }

                // 绘制瞳孔中心
                circle(inputData, circle_center, 1, cv::Scalar(255, 255, 255), -1, 5);
                // 绘制瞳孔识别框
                //rectangle(inputData, result[r_pupil].box, cv::Scalar(255, 255, 255), 5);
                // 绘制瞳孔椭圆
                //ellipse(inputData, ellipse_rect, Scalar(255, 255, 255), 4, 8);
                // 绘制虹膜识别框
                //rectangle(inputData, result[r_iris].box, cv::Scalar(255, 255, 255), 3);
                // 
                // 没有角度也返回true, 即其他没有问题只是没有计算出角度
                // 有角度也返回true
                return true;

            }
        }
        //如果虹膜没有识别到，瞳孔识别到，那尝试提取瞳孔内的亮点
        else if (r_iris == -1 && r_pupil != -1 && result[r_pupil].id == 0)  
        {
            if (result[r_pupil].rect.x >= 0 && result[r_pupil].rect.y >= 0)
            {

                Point pupil_center_in_pupilBox;
                pupil_center_in_pupilBox.x = pupil_center.x - result[r_pupil].rect.x;
                pupil_center_in_pupilBox.y = pupil_center.y - result[r_pupil].rect.y;
                int pupil_radius = ellipse_rect.size.width / 2;
                
                if (ellipseCenter_glint(pupilBox, glint_centers, pupil_center_in_pupilBox, pupil_radius))
                {
                    // 亮点检测失败
                    
                    // 角度无法计算，返回required_Angle，以保持不动
                    AngleRes = false;
                    EulerAngle[0] = m_settingInfo->requiredAngle_pupil[0];
                    EulerAngle[1] = m_settingInfo->requiredAngle_pupil[1];
                    EulerAngle[2] = m_settingInfo->requiredAngle_pupil[2];

                    // 绘制瞳孔中心
                    circle(inputData, circle_center, 1, cv::Scalar(255, 255, 255), -1, 5);
                    // 绘制瞳孔识别框
                    //rectangle(inputData, result[r_pupil].box, cv::Scalar(255, 255, 255), 5);
                    // 绘制瞳孔椭圆
                    //ellipse(inputData, ellipse_rect, Scalar(255, 255, 255), 4, 8);

                }
                else
                {
                    // 绘制LED亮点中心
                    for (int j = 0; j < glint_centers.size(); ++j) {
                        glint_centers[j] = Point(glint_centers[j].x + result[r_pupil].rect.x, glint_centers[j].y + result[r_pupil].rect.y);
                        circle(inputData, glint_centers[j], 2, cv::Scalar(0, 0, 0), -1, 5);
                    }
                    //// 计算旋转的角度
                    vector<double> point_camera_actural;
                    int res = calculate_angle(inputData, pupil_center, glint_centers, glint_co_center, glintRect, point_camera_actural, EulerAngle, m_settingInfo->requiredAngle_pupil, z_d, m_settingInfo->PupilPixelSize, m_settingInfo->eye_R);
                    if (res) {
                        AngleRes = false;
                        // 角度计算失败，返回required_Angle，以保持不动
                        EulerAngle[0] = m_settingInfo->requiredAngle_pupil[0];
                        EulerAngle[1] = m_settingInfo->requiredAngle_pupil[1];
                        EulerAngle[2] = m_settingInfo->requiredAngle_pupil[2];
                        
                    }
                    else
                    {
                        AngleRes = true;
                    }
                }
                // 绘制瞳孔中心
                circle(inputData, circle_center, 1, cv::Scalar(255, 255, 255), -1, 5);
                // 绘制瞳孔识别框
                //rectangle(inputData, result[r_pupil].box, cv::Scalar(255, 255, 255), 5);
                // 绘制瞳孔椭圆
                //ellipse(inputData, ellipse_rect, Scalar(255, 255, 255), 4, 8);

                // 没有角度也返回true, 即其他没有问题只是没有计算出角度
                // 有角度也返回true
                return true;

            }
        }

        return true;
    }
    else {
        return false;
    }
}


bool PupilGazeProcess::getEyes(const cv::Mat& inputData, cv::Vec3f& center, bool isLeft)
//bool PupilGazeProcess::getEyes(const cv::Mat& inputData, std::vector<Rect>& golabEyes, std::vector<Point>& golabEyesCenter , bool isLeft)
{
    //std::vector<Rect> golabEyes;
    //std::vector<Point> golabEyesCenter;
    //Mat faceROI;//人脸截图
    //Mat eyeROI;//人脸截图
    //GpuMat faceROIGpu;//人脸截图
    //GpuMat gray_gpu, facesBuf_gpu, frame_gpu;
    //frame_gpu.upload(inputData);


    //int i = 2;

    //if (isLeft)
    //{
    //    eyes_left_cascad_gpu->setMinNeighbors(i);
    //    eyes_left_cascad_gpu->detectMultiScale(frame_gpu, facesBuf_gpu);
    //    eyes_left_cascad_gpu->convert(facesBuf_gpu, golabEyes);

    //}
    //else
    //{
    //    eyes_right_cascad_gpu->setMinNeighbors(i);
    //    eyes_right_cascad_gpu->detectMultiScale(frame_gpu, facesBuf_gpu);
    //    eyes_right_cascad_gpu->convert(facesBuf_gpu, golabEyes);
    //}

    //if (golabEyes.size() != 1)
    //{
    //    return false;
    //}
    Rect rect(0, 0, inputData.cols, inputData.rows);
    
    //cslong 20240408
    cv::Point pos;
    //cv::Point pos = findEyeCenter(inputData, rect, "eyeROI findEyeCenter2");
   

   center[0] = pos.x;
   center[1] = pos.y;

   //绘制圆心
   circle(inputData, pos, 1, cv::Scalar(255, 255, 255), -1, 8);
   //绘制圆轮廓  
   circle(inputData, pos, 50, cv::Scalar(255, 255, 255), 1, 8);
    return true;
}



double PupilGazeProcess::GetArticulation(const cv::Mat& inputData)
{
    double meanValue;
    Mat imageSobel;

    /*
    //Sobel(inputData, imageSobel, CV_16U, 1, 1);   效果不是很好   都是 1.
    Laplacian(inputData, imageSobel, CV_16U);         30~26
    meanValue = mean(imageSobel)[0];
    */


    
    Mat meanValueImage;
    Mat meanStdValueImage;
    //求灰度图像的标准差
    cv::meanStdDev(inputData, meanValueImage, meanStdValueImage);   //327~256
    meanValue = meanStdValueImage.at<double>(0, 0);

    meanValue = meanValue * meanValue;
    


    return meanValue;
}

void PupilGazeProcess::AlgProcessFunc(void* pThis, void* pPara)
{
    PupilGazeProcess* obj = (PupilGazeProcess*)pThis;
    ProcessInfo* _para = (ProcessInfo*)pPara;
    cv::Mat mat = _para->picData;


}

void PupilGazeProcess::AddProcessPic(cv::Mat data)
{
    ProcessInfo info;
    data.copyTo(info.picData);
    m_threadPool.push(info);
}
