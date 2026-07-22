//#include"stdafx.h"
#include"AIYoloSAM.h";
//#include "findEyeCenter.h"
#include "opencv2/opencv.hpp"
#include "opencv2/cudaarithm.hpp"
#include<math.h>

using namespace std;
using namespace cv;
using namespace dnn;



Mat calcGrayHist(const Mat& image)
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

int otsuThresh(const Mat& image, Mat& thresh_out)
{
	// 计算灰度直方图
	Mat histogram = calcGrayHist(image);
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
	//thresh = thresh - 1 * thresh / 2;
	// 阈值处理
	threshold(image, thresh_out, thresh, 255, THRESH_BINARY);
	return thresh;
}

int ellipseCenter(const Mat& image, RotatedRect& ellipse_rect)
{
	Mat threshImage;
	int thresh = otsuThresh(image, threshImage);

	threshImage = 255 - threshImage;
	Mat structEle = getStructuringElement(1, Size(3, 3));
	Mat dilate_img;
	dilate(threshImage, dilate_img, structEle);

	std::vector< std::vector <cv::Point> > contours; //轮廓集
	std::vector< cv::Point > contour; //最终轮廓
	std::vector<cv::Vec4i> hierarchy; //层级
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

	if (ellipse_rect.center.x < 0 || ellipse_rect.center.x > image.cols ||
		ellipse_rect.center.y < 0 || ellipse_rect.center.y > image.rows)
	{
		return 1;	// 椭圆中心超过识别的眼睛范围
	}

	return 0;
}

AIYoloSAM::AIYoloSAM() {

	string model_path = "./yolo/weights/yolov5_mybest0506.onnx";
	vector<Output> results;
	if (readModel(net, model_path, true)) {
		cout << "read net success." << endl;
	}
	else {
		cout << "read net false!" << endl;
	}
}


bool AIYoloSAM::readModel(Net& net, string& netPath, bool isCuda = false) {
	try {
		net = readNet(netPath);
	}
	catch (const std::exception&) {
		return false;
	}
	//cuda
	if (isCuda) {
		//cout << "使用CUDA" << endl;
		net.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
		net.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);

	}
	//cpu
	else {
		//cout << "使用CPU" << endl;
		net.setPreferableBackend(cv::dnn::DNN_BACKEND_DEFAULT);
		net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
	}
	return true;
}


bool AIYoloSAM::Detect(const Mat& SrcImg, Net& net, vector<Output>& output) {
	Mat blob;
	int col = SrcImg.cols;
	int row = SrcImg.rows;
	int maxLen = MAX(col, row);
	Mat SrcImgRGB;
	cvtColor(SrcImg, SrcImgRGB, COLOR_GRAY2BGR);
	Mat netInputImg = SrcImgRGB.clone();

	blobFromImage(netInputImg, blob, 1 / 255.0, cv::Size(netWidth, netHeight), cv::Scalar(0, 0, 0), true, false);
	net.setInput(blob);

	std::vector<cv::Mat> netOutputImg;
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
						minMaxLoc(scores, 0, &max_class_socre, 0, &classIdPoint);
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
	for (int i = 0; i < nms_result.size(); i++) {
		int idx = nms_result[i];
		Output result;
		// 只保留id=2眼睛的结果
		//if (classIds[idx] == 2) 
		{
			result.id = classIds[idx];
			result.confidence = confidences[idx];
			result.rect = boxes[idx];
			output.push_back(result);
		}
	}

	if (output.size())
		return true;
	else
		return false;
}


bool AIYoloSAM::GetEye(BYTETracker* tracker, const cv::Mat& inputData, cv::Rect& face, std::vector<cv::Rect>& golabEyes, std::vector<cv::Point>& golabEyesCenter, int index)
{
	golabEyesCenter.clear();
	golabEyes.clear();
	vector<Output> DetectedResult;
	vector<Output> DetectedEyes;
	vector<cv::Point> tempEyesCenter;
	vector<float> confidences;

	if (Detect(inputData, net, DetectedResult)) {

		// face id: 0
		// eye id: 2
		for (int i = 0; i < DetectedResult.size(); i++) {
			if (DetectedResult[i].id == 0) {
				face = DetectedResult[i].rect;
			}
			else if (DetectedResult[i].id == 2) {
				DetectedEyes.push_back(DetectedResult[i]);
			}
		}

		// 对识别到的眼睛进行追踪
		vector<STrack> TrackedEyes_stracks = tracker->update(DetectedEyes);
		for (int i = 0; i < TrackedEyes_stracks.size(); i++)
		{
			vector<float> tlwh = TrackedEyes_stracks[i].tlwh;
			golabEyes.push_back(Rect(tlwh[0], tlwh[1], tlwh[2], tlwh[3]));
			tempEyesCenter.push_back(Point(tlwh[0] + tlwh[2] / 2, tlwh[1] + tlwh[3] / 2));

			confidences.push_back(TrackedEyes_stracks[i].score);
			string conf_s = to_string(TrackedEyes_stracks[i].score);
			conf_s = conf_s.substr(0, conf_s.find(".") + 2 + 1);

			putText(inputData, format("%d", TrackedEyes_stracks[i].track_id), Point(tlwh[0], tlwh[1] - 5),
				0, 3, Scalar(255, 255, 255), 3, LINE_AA);
		}
		


		//如有多个目标，筛选置信度第一和第二的
		if (tempEyesCenter.size() >= 2)
		{
			int maxIndex1 = 0;
			int maxIndex2 = 1;
			for (int i = 0; i < golabEyesCenter.size(); i++)
			{
				if (confidences[i] > confidences[maxIndex1])
				{
					maxIndex2 = maxIndex1;
					maxIndex1 = i;
				}
				else if (confidences[i] > confidences[maxIndex2])
				{
					maxIndex2 = i;
				}
			}
			golabEyesCenter.push_back(tempEyesCenter[maxIndex1]);
			golabEyesCenter.push_back(tempEyesCenter[maxIndex2]);
		}
		else if (tempEyesCenter.size() == 1)
		{
			golabEyesCenter.push_back(tempEyesCenter[0]);
		}
		else
		{
			return false;
		}

		return true;
	}
	else
	{
		return false;
	}

}




