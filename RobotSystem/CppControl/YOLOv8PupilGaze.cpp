#include "YOLOv8PupilGaze.h"
#include <regex>
#include <algorithm>
#include <limits>
#include<math.h>
#include<cmath>
#include<numeric>
#include "SemMgr.h"
#include "../ImageProcess/ort_env_yolo_manager.h"
//#define benchmark
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#define max(a,b)            (((a) > (b)) ? (a) : (b))

#ifdef USE_CUDA
#include <cuda_fp16.h>
#endif

#ifdef USE_CUDA
namespace Ort
{
	template<>
	struct TypeToTensorType<half> { static constexpr ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16; };
}
#endif


using namespace std;
using namespace cv;


double YOLOv8PupilGaze::get_point_distance(cv::Point point1, cv::Point point2) {
	double distance = 0;
	distance = pow(point1.x - point2.x, 2) + pow(point1.y - point2.y, 2);
	distance = sqrt(distance);
	return distance;
}

Mat YOLOv8PupilGaze::calcGrayHist_pupil(const Mat& image)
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

std::vector<Point>
YOLOv8PupilGaze::remove_outliers_iqr(const std::vector<Point>& points) {
	int n = points.size();
	if (n <= 8)
		return points;

	// 1. 计算每个点到其他点的最近邻距离
	std::vector<float> min_dists(n, (std::numeric_limits<float>::max)());
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j < n; ++j) {
			if (i == j)
				continue;
			float dx = float(points[i].x - points[j].x);
			float dy = float(points[i].y - points[j].y);
			float d = std::sqrt(dx * dx + dy * dy);
			if (d < min_dists[i])
				min_dists[i] = d;
		}
	}

	// 2. 排序求 IQR
	auto sorted = min_dists;
	std::sort(sorted.begin(), sorted.end());
	float q1 = sorted[n / 4];       // 第25百分位
	float q3 = sorted[(3 * n) / 4]; // 第75百分位
	float iqr = q3 - q1;

	// 3. 异常阈值：Q3 + 1.5 * IQR（距离只关心偏大）
	float threshold = q3 + 1.5f * iqr;

	std::vector<Point> filtered;
	for (int i = 0; i < n; ++i) {
		if (min_dists[i] <= threshold) {
			filtered.push_back(points[i]);
		}
	}
	return filtered;
}

int YOLOv8PupilGaze::threshold_max_peak(const Mat& image, Mat& thresh_out,
	int ROI_min, int ROI_max, float width,
	bool ifINV, int SELECT_METHOD) {
	int thresh = 0;
	int trans_wid_tolorence = 64;
	Mat histogram = calcGrayHist_pupil(image);

	double minVal = 0.0, maxVal = 0.0;
	cv::minMaxLoc(image, &minVal, &maxVal);
	ROI_min =
		max(ROI_min,
			(int)(minVal +
				(maxVal - minVal) *
				0.3)); // adaptive ROI_min according to the image contrast

	Mat ROI_histogram = histogram(Range(0, 1), Range(ROI_min, ROI_max + 1));
	// double maxVal;
	cv::minMaxLoc(ROI_histogram, 0, &maxVal);
	// 如果图片过曝，maxVal会非常大，此时计算second_maxval作为maxval的替代值，以避免过曝导致的阈值过高问题
	if (maxVal >= 10000) {
		Mat temp_histogram = ROI_histogram.clone();
		for (int i = 0; i < temp_histogram.cols; ++i) {
			if (temp_histogram.at<int>(0, i) == maxVal) {
				temp_histogram.at<int>(0, i) = 0;
			}
		}
		double secondMaxVal;
		cv::minMaxLoc(temp_histogram, 0, &secondMaxVal);
		maxVal = secondMaxVal;
	}

	cv::Mat mask = ROI_histogram >= maxVal * width;
	std::vector<int> width_peak;
	std::vector<int> width_peak_freq;
	for (int i = 0; i < mask.total(); i++) {
		if (mask.at<uchar>(i)) {
			width_peak.push_back(i + ROI_min);
			width_peak_freq.push_back(ROI_histogram.at<int>(0, i));
		}
	}

	int width_right = 0;
	if (SELECT_METHOD == 0) { // 计算方差剔除异常值

		double sum =
			std::accumulate(std::begin(width_peak), std::end(width_peak), 0.0);
		double mean = sum / width_peak.size();
		double accum = 0;
		if (width_peak[width_peak.size() - 1] > 20) {
			mean = sum / width_peak.size();
		}
		std::for_each(std::begin(width_peak), std::end(width_peak),
			[&](const float d) { accum += (d - mean) * (d - mean); });
		double stdev = sqrt(accum / width_peak.size());

		for (int i = width_peak.size() - 1; i > 0; i--) {
			if (abs(width_peak[i] - mean) > 3 * stdev) {
			}
			else {
				width_right = width_peak[i];
				break;
			}
		}
	}
	else if (SELECT_METHOD == 1) {

		int adaptive_tolerance = 64;

		if (width_peak.size() >= 2) {
			// float avg_gap = float(width_peak.back() - width_peak.front())
			//     / (width_peak.size() - 1);

			adaptive_tolerance =
				(width_peak.back() - (width_peak.size() - 1) - width_peak.front()) *
				0.9; // adaptive tolerance based on the average gap between peaks
			trans_wid_tolorence = max(min(adaptive_tolerance, 96), 3);
			if (adaptive_tolerance < 3) {
				cv::Mat gray;
				if (image.channels() == 3) {
					cv::cvtColor(image, gray,
						cv::COLOR_BGR2GRAY); // 或 COLOR_RGB2GRAY，看你图像的格式
				}
				else {
					gray = image; // 已经是单通道
				}

				// 现在用 gray 调用 Otsu
				thresh = cv::threshold(gray, thresh_out, 0, 255,
					cv::THRESH_BINARY | cv::THRESH_OTSU);
			}
			else {
				if (ifINV) {
					int min_pixel = width_peak[0];
					for (int i = width_peak.size() - 2; i >= 0; --i) {
						if (min_pixel + i < width_peak[i] - trans_wid_tolorence) {

						}
						else {
							width_right = width_peak[i + 1];
							break;
						}
					}
					thresh = width_right - trans_wid_tolorence + 1;
				}
				else {
					int max_pixel = width_peak[width_peak.size() - 1];
					for (int i = 1; i <= width_peak.size() - 1; ++i) {
						if (max_pixel - (width_peak.size() - 1) + i <=
							width_peak[i] + trans_wid_tolorence) {
							width_right = width_peak[i - 1];
							break;
						}
						else {
							//
						}
					}
					thresh = width_right + trans_wid_tolorence - 1;
				}
			}
		}
		else if (width_peak.size() == 1) {
			thresh = width_peak[0];
		}
		else {
			thresh = ROI_min;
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


YOLOv8PupilGaze::YOLOv8PupilGaze(int width, int height) {
	//pupilBackground = cv::imread("../data/background/pupil_bg.bmp", cv::IMREAD_GRAYSCALE);
	pupilBackground = cv::Mat::zeros(height, width, CV_8UC1);
	m_tracker = new BYTETracker(20, 20, 0.5, 0.6, 0.8);
}

bool YOLOv8PupilGaze::LoadModel(std::string path)
{
	params.rectConfidenceThreshold = 0.35;
	params.iouThreshold = 0.7;
	//params.modelPath = "../conf/yolo/v8weights/pupil_20250407.onnx";
	params.modelPath = path;
	params.imgSize = { 320, 320 };
#ifdef USE_CUDA
	params.cudaEnable = true;

	// GPU FP32 inference
	params.modelType = YOLO_DETECT_V8;
	// GPU FP16 inference
	//Note: change fp16 onnx model
	//params.modelType = YOLO_DETECT_V8_HALF;

#else
	// CPU inference
	params.modelType = YOLO_DETECT_V8;
	params.cudaEnable = false;

#endif

	CreateSession(params);
	return true;
}

YOLOv8PupilGaze::~YOLOv8PupilGaze() {
	//if (session) {
	//	delete session;
	//	session = NULL;
	//}
	if (m_tracker != NULL)
	{
		delete m_tracker;
		m_tracker = NULL;
	}
}


template<typename T>
char* BlobFromImage(cv::Mat& iImg, T& iBlob) {
	int channels = iImg.channels();
	int imgHeight = iImg.size().height;
	int imgWidth = iImg.size().width;
	//std::cout << "  channels: " << channels << "  imgHeight: " << imgHeight << "  imgWidth: " << imgWidth << std::endl;

	for (int c = 0; c < channels; c++)
	{
		for (int h = 0; h < imgHeight; h++)
		{
			for (int w = 0; w < imgWidth; w++)
			{
				iBlob[c * imgWidth * imgHeight + h * imgWidth + w] = typename std::remove_pointer<T>::type(
					(iImg.at<cv::Vec3b>(h, w)[c]) / 255.0f);
			}
		}
	}
	return RET_OK;
}


char* YOLOv8PupilGaze::PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg)
{
	if (iImg.channels() == 3)
	{
		oImg = iImg.clone();
		cv::cvtColor(oImg, oImg, cv::COLOR_BGR2RGB);
	}
	else
	{
		cv::cvtColor(iImg, oImg, cv::COLOR_GRAY2RGB);
	}

	switch (modelType)
	{
	case YOLO_DETECT_V8:
	case YOLO_POSE:
	case YOLO_DETECT_V8_HALF:
	case YOLO_POSE_V8_HALF://LetterBox
	{
		if (iImg.cols >= iImg.rows)
		{
			resizeScales = iImg.cols / (float)iImgSize.at(0);
			cv::resize(oImg, oImg, cv::Size(iImgSize.at(0), int(iImg.rows / resizeScales)));
		}
		else
		{
			resizeScales = iImg.rows / (float)iImgSize.at(0);
			cv::resize(oImg, oImg, cv::Size(int(iImg.cols / resizeScales), iImgSize.at(1)));
		}
		cv::Mat tempImg = cv::Mat::zeros(iImgSize.at(0), iImgSize.at(1), CV_8UC3);
		oImg.copyTo(tempImg(cv::Rect(0, 0, oImg.cols, oImg.rows)));
		oImg = tempImg;
		break;
	}
	case YOLO_CLS://CenterCrop
	{
		int h = iImg.rows;
		int w = iImg.cols;
		int m = min(h, w);
		int top = (h - m) / 2;
		int left = (w - m) / 2;
		cv::resize(oImg(cv::Rect(left, top, m, m)), oImg, cv::Size(iImgSize.at(0), iImgSize.at(1)));
		break;
	}
	}
	return RET_OK;
}


char* YOLOv8PupilGaze::CreateSession(DL_INIT_PARAM& iParams) {
	char* Ret = RET_OK;
	std::regex pattern("[\u4e00-\u9fa5]");
	bool result = std::regex_search(iParams.modelPath, pattern);
	if (result)
	{
		char output[] = "[YOLO_V8]:Your model path is error.Change your model path without chinese characters.";
		Ret = output;
		// std::cout << Ret << std::endl;
		return Ret;
	}
	try
	{
		rectConfidenceThreshold = iParams.rectConfidenceThreshold;
		iouThreshold = iParams.iouThreshold;
		imgSize = iParams.imgSize;
		modelType = iParams.modelType;
		env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
		Ort::SessionOptions sessionOption;
		if (cudaEnable)
		{
			OrtCUDAProviderOptions cudaOption;
			cudaOption.device_id = 0;
			sessionOption.AppendExecutionProvider_CUDA(cudaOption);
		}
		else if (trtEnable)
		{
			const auto& api = Ort::GetApi();
			OrtTensorRTProviderOptionsV2* tensorrt_options = nullptr;
			api.CreateTensorRTProviderOptions(&tensorrt_options);
			std::unique_ptr<OrtTensorRTProviderOptionsV2, decltype(api.ReleaseTensorRTProviderOptions)> rel_trt_options(
				tensorrt_options, api.ReleaseTensorRTProviderOptions);
			std::vector<const char*> keys{ "device_id", "trt_fp16_enable", "trt_int8_enable", "trt_engine_cache_enable","trt_engine_cache_path" };
			std::vector<const char*> values{ "0", "0", "0", "1","C:/trt_engine_cache_path" };
			api.UpdateTensorRTProviderOptions(rel_trt_options.get(), keys.data(), values.data(), keys.size());
			api.SessionOptionsAppendExecutionProvider_TensorRT_V2(static_cast<OrtSessionOptions*>(sessionOption),
				rel_trt_options.get());
		}
		sessionOption.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
		sessionOption.SetIntraOpNumThreads(iParams.intraOpNumThreads);
		sessionOption.SetLogSeverityLevel(iParams.logSeverityLevel);

#ifdef _WIN32
		int ModelPathSize = MultiByteToWideChar(CP_UTF8, 0, iParams.modelPath.c_str(), static_cast<int>(iParams.modelPath.length()), nullptr, 0);
		wchar_t* wide_cstr = new wchar_t[ModelPathSize + 1];
		MultiByteToWideChar(CP_UTF8, 0, iParams.modelPath.c_str(), static_cast<int>(iParams.modelPath.length()), wide_cstr, ModelPathSize);
		wide_cstr[ModelPathSize] = L'\0';
		const wchar_t* modelPath = wide_cstr;
#else
		const char* modelPath = iParams.modelPath.c_str();
#endif // _WIN32

		//session = new Ort::Session(GetGlobalOrtEnv(), modelPath, sessionOption);
		env=Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
		//session = new Ort::Session(env, modelPath, sessionOption);
		session = std::make_unique<Ort::Session>(env, modelPath, sessionOption);
		Ort::AllocatorWithDefaultOptions allocator;
		size_t inputNodesNum = session->GetInputCount();
		for (size_t i = 0; i < inputNodesNum; i++)
		{
			Ort::AllocatedStringPtr input_node_name = session->GetInputNameAllocated(i, allocator);
			char* temp_buf = new char[50];
			strcpy_s(temp_buf, sizeof(temp_buf), input_node_name.get());
			inputNodeNames.push_back(temp_buf);
		}
		size_t OutputNodesNum = session->GetOutputCount();
		for (size_t i = 0; i < OutputNodesNum; i++)
		{
			Ort::AllocatedStringPtr output_node_name = session->GetOutputNameAllocated(i, allocator);
			char* temp_buf = new char[10];
			strcpy_s(temp_buf, sizeof(temp_buf), output_node_name.get());
			outputNodeNames.push_back(temp_buf);
		}
		options = Ort::RunOptions{ nullptr };
		WarmUpSession();
		return RET_OK;
	}
	catch (const std::exception& e)
	{
		const char* str1 = "[YOLO_V8]:";
		const char* str2 = e.what();
		std::string result = std::string(str1) + std::string(str2);
		char* merged = new char[result.length() + 1];
		strcpy_s(merged, sizeof(merged), result.c_str());
		std::cout << merged << std::endl;
		delete[] merged;

		char output[] = "[YOLO_V8]:Create session failed.";
		Ret = output;
		return Ret;
	}

}


char* YOLOv8PupilGaze::RunSession(cv::Mat& iImg, std::vector<Output>& oResult) {

	clock_t starttime_1 = clock();

	char* Ret = RET_OK;

	cv::Mat processedImg;
	PreProcess(iImg, imgSize, processedImg);
	if (modelType < 4)
	{
		float* blob = new float[processedImg.total() * 3];
		BlobFromImage(processedImg, blob);
		std::vector<int64_t> inputNodeDims = { 1, 3, imgSize.at(0), imgSize.at(1) };
		TensorProcess(starttime_1, iImg, blob, inputNodeDims, oResult);
	}
	else
	{
#ifdef USE_CUDA
		half* blob = new half[processedImg.total() * 3];
		BlobFromImage(processedImg, blob);
		std::vector<int64_t> inputNodeDims = { 1,3,imgSize.at(0),imgSize.at(1) };
		TensorProcess(starttime_1, iImg, blob, inputNodeDims, oResult);
#endif
	}

	return Ret;
}


template<typename N>
char* YOLOv8PupilGaze::TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
	std::vector<Output>& oResult)
{
	//std::lock_guard<std::mutex> lock(SemMgr::GetGloalSem());
	Ort::Value inputTensor = Ort::Value::CreateTensor<typename std::remove_pointer<N>::type>(
		Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, 3 * imgSize.at(0) * imgSize.at(1),
		inputNodeDims.data(), inputNodeDims.size());
#ifdef benchmark
	clock_t starttime_2 = clock();
#endif // benchmark
	auto outputTensor = session->Run(options, inputNodeNames.data(), &inputTensor, 1, outputNodeNames.data(),
		outputNodeNames.size());
#ifdef benchmark
	clock_t starttime_3 = clock();
#endif // benchmark

	Ort::TypeInfo typeInfo = outputTensor.front().GetTypeInfo();
	auto tensor_info = typeInfo.GetTensorTypeAndShapeInfo();
	std::vector<int64_t> outputNodeDims = tensor_info.GetShape();
	auto output = outputTensor.front().GetTensorMutableData<typename std::remove_pointer<N>::type>();
	delete[] blob;
	switch (modelType)
	{
	case YOLO_DETECT_V8:
	case YOLO_DETECT_V8_HALF:
	{
		int strideNum = outputNodeDims[1];//8400->9
		int signalResultNum = outputNodeDims[2];//84->8400


		std::vector<int> class_ids;
		std::vector<float> confidences;
		std::vector<cv::Rect> boxes;
		cv::Mat rawData;
		if (modelType == YOLO_DETECT_V8)
		{
			// FP32
			rawData = cv::Mat(strideNum, signalResultNum, CV_32F, output);
		}
		else
		{
			// FP16
			rawData = cv::Mat(strideNum, signalResultNum, CV_16F, output);
			rawData.convertTo(rawData, CV_32F);
		}
		//Note:
		//ultralytics add transpose operator to the output of yolov8 model.which make yolov8/v5/v7 has same shape
		//https://github.com/ultralytics/assets/releases/download/v8.2.0/yolov8n.pt
		rawData = rawData.t();

		float* data = (float*)rawData.data;

		for (int i = 0; i < signalResultNum; ++i)
		{
			float* classesScores = data + 4;
			cv::Mat scores(1, this->classes.size(), CV_32FC1, classesScores);
			cv::Point class_id;
			double maxClassScore;
			cv::minMaxLoc(scores, 0, &maxClassScore, 0, &class_id);
			if (maxClassScore > rectConfidenceThreshold)
			{
				confidences.push_back(maxClassScore);
				class_ids.push_back(class_id.x);
				float x = data[0];
				float y = data[1];
				float w = data[2];
				float h = data[3];

				int left = int((x - 0.5 * w) * resizeScales);
				int top = int((y - 0.5 * h) * resizeScales);

				int width = int(w * resizeScales);
				int height = int(h * resizeScales);

				boxes.push_back(cv::Rect(left, top, width, height));
			}
			data += strideNum;
		}
		std::vector<int> nmsResult;
		cv::dnn::NMSBoxes(boxes, confidences, rectConfidenceThreshold, iouThreshold, nmsResult);
		for (int i = 0; i < nmsResult.size(); ++i)
		{
			int idx = nmsResult[i];
			Output result;
			result.id = class_ids[idx];
			result.confidence = confidences[idx];
			result.rect = boxes[idx];
			oResult.push_back(result);
		}

#ifdef benchmark
		clock_t starttime_4 = clock();
		double pre_process_time = (double)(starttime_2 - starttime_1) / CLOCKS_PER_SEC * 1000;
		double process_time = (double)(starttime_3 - starttime_2) / CLOCKS_PER_SEC * 1000;
		double post_process_time = (double)(starttime_4 - starttime_3) / CLOCKS_PER_SEC * 1000;
		if (cudaEnable)
		{
			std::cout << "[YOLO_V8(CUDA)]: " << pre_process_time << "ms pre-process, " << process_time << "ms inference, " << post_process_time << "ms post-process." << std::endl;
		}
		else
		{
			std::cout << "[YOLO_V8(CPU)]: " << pre_process_time << "ms pre-process, " << process_time << "ms inference, " << post_process_time << "ms post-process." << std::endl;
		}
#endif // benchmark

		break;
	}
	case YOLO_CLS:
	case YOLO_CLS_HALF:
	{
		cv::Mat rawData;
		if (modelType == YOLO_CLS) {
			// FP32
			rawData = cv::Mat(1, this->classes.size(), CV_32F, output);
		}
		else {
			// FP16
			rawData = cv::Mat(1, this->classes.size(), CV_16F, output);
			rawData.convertTo(rawData, CV_32F);
		}
		float* data = (float*)rawData.data;

		Output result;
		for (int i = 0; i < this->classes.size(); i++)
		{
			result.id = i;
			result.confidence = data[i];
			oResult.push_back(result);
		}
		break;
	}
	default:
		std::cout << "[YOLO_V8]: " << "Not support model type." << std::endl;
	}
	return RET_OK;

}


char* YOLOv8PupilGaze::WarmUpSession() {
	clock_t starttime_1 = clock();
	cv::Mat iImg = cv::Mat(cv::Size(imgSize.at(0), imgSize.at(1)), CV_8UC3);
	cv::Mat processedImg;
	PreProcess(iImg, imgSize, processedImg);
	if (modelType < 4)
	{
		float* blob = new float[iImg.total() * 3];
		BlobFromImage(processedImg, blob);
		std::vector<int64_t> YOLO_input_node_dims = { 1, 3, imgSize.at(0), imgSize.at(1) };
		Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
			Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, 3 * imgSize.at(0) * imgSize.at(1),
			YOLO_input_node_dims.data(), YOLO_input_node_dims.size());
		auto output_tensors = session->Run(options, inputNodeNames.data(), &input_tensor, 1, outputNodeNames.data(),
			outputNodeNames.size());
		delete[] blob;
		clock_t starttime_4 = clock();
		double post_process_time = (double)(starttime_4 - starttime_1) / CLOCKS_PER_SEC * 1000;
		if (cudaEnable)
		{
			std::cout << "[YOLO_V8(CUDA)]: " << "Cuda warm-up cost " << post_process_time << " ms. " << std::endl;
		}
	}
	else
	{
#ifdef USE_CUDA
		half* blob = new half[iImg.total() * 3];
		BlobFromImage(processedImg, blob);
		std::vector<int64_t> YOLO_input_node_dims = { 1,3,imgSize.at(0),imgSize.at(1) };
		Ort::Value input_tensor = Ort::Value::CreateTensor<half>(Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, 3 * imgSize.at(0) * imgSize.at(1), YOLO_input_node_dims.data(), YOLO_input_node_dims.size());
		auto output_tensors = session->Run(options, inputNodeNames.data(), &input_tensor, 1, outputNodeNames.data(), outputNodeNames.size());
		delete[] blob;
		clock_t starttime_4 = clock();
		double post_process_time = (double)(starttime_4 - starttime_1) / CLOCKS_PER_SEC * 1000;
		if (cudaEnable)
		{
			std::cout << "[YOLO_V8(CUDA)]: " << "Cuda warm-up cost " << post_process_time << " ms. " << std::endl;
		}
#endif
	}
	return RET_OK;
}


int YOLOv8PupilGaze::ellipseCenter_glint(const Mat& image,
	std::vector<Point>& glint_centers,
	cv::RotatedRect& glint_ellipse,
	Point pupil_center_in_Box,
	int pupil_radius) {

	cv::Mat blurred;
	cv::GaussianBlur(image, blurred, cv::Size(5, 5), 1);
	double minVal = 0.0, maxVal = 0.0;
	cv::minMaxLoc(blurred, &minVal, &maxVal);
	Mat structEle = getStructuringElement(1, Size(12, 12));
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	std::vector<cv::Point> contour;

	Mat threshImage_1;
	int roi_min = (int)(minVal + (maxVal - minVal) * 0.5);
	int thresh_1 =
		threshold_max_peak(blurred, threshImage_1, 64, 255, 0.1, false, 1);
	dilate(threshImage_1, threshImage_1, structEle);
	erode(threshImage_1, threshImage_1, structEle);
	cv::Mat grayImg;
	if (threshImage_1.channels() == 3) {
		cv::cvtColor(threshImage_1, grayImg, cv::COLOR_BGR2GRAY);
	}
	else {
		grayImg = threshImage_1.clone();
	}

	std::vector<std::vector<cv::Point>> glint_contours;

	findContours(grayImg, glint_contours, hierarchy, RETR_CCOMP,
		CHAIN_APPROX_TC89_KCOS);
	if (glint_contours.empty()) {
		return 1;
	}
	// --- 按照glint频率分布连续原则排除异常值开始 ---
	int max_size = 0;
	for (const auto& contour : glint_contours) {
		if (contour.size() > max_size) {
			max_size = contour.size();
		}
	}

	if (max_size > 0) {
		std::vector<int> hist(max_size + 1, 0);
		for (const auto& contour : glint_contours) {
			hist[contour.size()]++;
		}

		int peak_idx = 0;
		int max_freq = 0;
		for (int i = 0; i <= max_size; ++i) {
			if (hist[i] > max_freq) {
				max_freq = hist[i];
				peak_idx = i;
			}
		}
		// 从peak_idx开始向右遍历，直到连续3个值都为0，记录这个位置为max_valid_size，如果
		int max_valid_size = peak_idx;
		int freq_zero_count =
			std::accumulate(hist.begin(), hist.begin() + peak_idx, 0);
		do {
			max_valid_size++;
			while ((max_valid_size + 3 < hist.size()) &&
				(hist[max_valid_size + 1] > 0 ||
					hist[max_valid_size + 2] > 0 ||
					hist[max_valid_size + 3] > 0)) {
				freq_zero_count += hist[max_valid_size];
				max_valid_size++;
			}
		} while (double(freq_zero_count) / double(glint_contours.size()) < 0.5 &&
			max_valid_size < max_size);
		std::vector<std::vector<cv::Point>> filtered_contours;
		for (const auto& contour : glint_contours) {
			int s = contour.size();
			if (s <= max_valid_size) {
				filtered_contours.push_back(contour);
			}
		}
		glint_contours = filtered_contours;
	}
	// --- 按照频率分布连续原则排除异常值结束 ---

	double distance_thresh_max = min(
		(double)(min(image.cols, image.rows)) * 0.45,
		(double)(1.8 *
			pupil_radius)); // 距离阈值的最大值，取图像尺寸的45%和1.8倍瞳孔半径中的较小值
	double distance_thresh_min = (double)(0.1 * pupil_radius);
	double glint_distance;
	std::vector<double> glint_distances;
	std::vector<Point> temp_glint_centers;
	for (int i = 0; i < glint_contours.size(); ++i) {
		// 对glint_contours[i].size() > 5的轮廓拟合椭圆，如果这个椭圆的中心到pupil
		// center的距离小于distance_thresh_max， 并且大于distance_thresh_min，
		// 并且这个椭圆的面积小于800，
		// 并且这个椭圆的长轴和短轴的比值小于6.0，
		// 就认为这个轮廓是一个glint
		if (glint_contours[i].size() >= 5) {
			RotatedRect glint_ellipse_rect = fitEllipse(glint_contours[i]);
			glint_distance =
				get_point_distance(glint_ellipse_rect.center, pupil_center_in_Box);
			if (glint_ellipse_rect.size.area() < 800 &&
				max(glint_ellipse_rect.size.width, glint_ellipse_rect.size.height) <=
				min(glint_ellipse_rect.size.width,
					glint_ellipse_rect.size.height) *
				3.0 &&
				glint_distance <= distance_thresh_max &&
				glint_distance >= distance_thresh_min) {
				temp_glint_centers.push_back(glint_ellipse_rect.center);
				glint_distances.push_back(glint_distance);
			}
			else {
				int d = 111;
			}
		}
		// 对glint_contours[i].size() <= 5的轮廓取平均，
		// 如果这个平均点到pupil center的距离小于pupil_radius的0.9倍，
		// 并且大于pupil_radius的0.1倍，
		// 并且这个轮廓的面积小于800，
		// 就认为这个轮廓是一个glint
		else {
			cv::Point avg_point(0, 0);
			for (const auto& pt : glint_contours[i]) {
				avg_point.x += pt.x;
				avg_point.y += pt.y;
			}
			avg_point.x /= static_cast<int>(glint_contours[i].size());
			avg_point.y /= static_cast<int>(glint_contours[i].size());

			glint_distance = get_point_distance(avg_point, pupil_center_in_Box);
			double contour_area = cv::contourArea(glint_contours[i]);

			if (glint_distance <= pupil_radius * 0.9 &&
				glint_distance >= pupil_radius * 0.1 && contour_area < 800) {
				temp_glint_centers.push_back(avg_point);
				glint_distances.push_back(glint_distance);
			}
			else {
				int d = 111;
			}
		}
	}
	// 如果glint_distances小于pupil_radius的数量超过12个，就把大于pupil_radius的glint_distances都排除掉
	int count_less_than_pupil_radius =
		std::count_if(glint_distances.begin(), glint_distances.end(),
			[&](double d) { return d < pupil_radius; });
	if (count_less_than_pupil_radius > 12) {
		std::vector<Point> filtered_glint_centers;
		for (size_t i = 0; i < glint_distances.size(); ++i) {
			if (glint_distances[i] < pupil_radius) {
				filtered_glint_centers.push_back(temp_glint_centers[i]);
			}
		}
		temp_glint_centers = filtered_glint_centers;
		glint_distances.erase(
			std::remove_if(glint_distances.begin(), glint_distances.end(),
				[&](double d) { return d >= pupil_radius; }),
			glint_distances.end());
	}

	// --- 根据距离的均值和标准差排除异常值开始 ---
	if (!glint_distances.empty()) {
		double sum =
			std::accumulate(glint_distances.begin(), glint_distances.end(), 0.0);
		double mean = sum / glint_distances.size();

		double accum = 0.0;
		std::for_each(glint_distances.begin(), glint_distances.end(),
			[&](const double d) { accum += (d - mean) * (d - mean); });
		double stdev = sqrt(accum / glint_distances.size());

		for (size_t i = 0; i < glint_distances.size(); ++i) {
			if (abs(glint_distances[i] - mean) <= 2.0 * stdev) {
				glint_centers.push_back(temp_glint_centers[i]);
			}
		}
	}
	// --- 根据距离的均值和标准差排除异常值结束 ---

	// --- IQR排除异常值开始 ---
	glint_centers = remove_outliers_iqr(glint_centers);
	// --- IQR排除异常值结束 ---

	if (glint_centers.size() < 5 || glint_centers.size() > 35) {
		return 1;
	}
	glint_ellipse = cv::fitEllipse(glint_centers);

	return 0;

}


int YOLOv8PupilGaze::calculate_angle(const cv::Mat& inputData,
	cv::Point& pupil_center,
	cv::RotatedRect& glint_ellipse,
	cv::Point& glint_co_center,
	cv::RotatedRect& glintRect,
	std::vector<double>& EulerAngle,
	double z_d, double radio, double eye_R) {
	glintRect = glint_ellipse;
	glint_co_center = glint_ellipse.center;

	if (((glint_ellipse.size.width) < (glint_ellipse.size.height)
		? (glint_ellipse.size.height)
		: (glint_ellipse.size.width)) >
		((glint_ellipse.size.width) > (glint_ellipse.size.height)
			? (glint_ellipse.size.height)
			: (glint_ellipse.size.width)) *
		2.0) {
		return 1;
	}

	vector<double> point_pupil = { 0.0, 0.0, 0.0 };
	vector<double> point_glint = {
		double(glint_co_center.x - pupil_center.x) * radio,
		double(glint_co_center.y - pupil_center.y) * radio * (-1), 0.0 };

	if (point_glint[0] * point_glint[0] + point_glint[1] * point_glint[1] == 0) {
		EulerAngle[0] = 0;
		EulerAngle[1] = 0;
		EulerAngle[2] = 0;
		return 0;
	}
	double cos_theta = point_glint[1] / sqrt(point_glint[0] * point_glint[0] +
		point_glint[1] * point_glint[1]);
	double theta = acos(cos_theta);
	double sin_phi = 0;
	if (theta == 0) {
		sin_phi = point_glint[1] / (eye_R * cos(theta));
	}
	else {
		sin_phi = point_glint[0] / (eye_R * sin(theta));
	}
	double phi = asin(sin_phi);
	point_glint[2] = -eye_R * cos(phi);

	double sin_alpha = point_glint[1] / sqrt(point_glint[1] * point_glint[1] +
		point_glint[2] * point_glint[2]);
	double sin_belta = point_glint[0] / sqrt(point_glint[0] * point_glint[0] +
		point_glint[2] * point_glint[2]);
	if (abs(sin_alpha) > 1 || abs(sin_belta) > 1) {
		return 1;
	}
	EulerAngle[0] = asin(sin_alpha) * 180 / cos(-1);
	EulerAngle[1] = -asin(sin_belta) * 180 / cos(-1);
	EulerAngle[2] = 0;

	int a = 0;
	if (EulerAngle[0] <= 0.1 && EulerAngle[1] <= 0.1) {
		a = 0;
	}

	if (isnan(EulerAngle[0]) || isnan(EulerAngle[1])) {
		cout << "Gaza angle: isnanisnanisnanisnanisnanisnanisnan" << endl;
		return 1;
	}

	// cout << EulerAngle[0] << " , " << EulerAngle[1] << endl;

	return 0;
}


bool YOLOv8PupilGaze::getpupil(const cv::Mat& inputData, cv::Vec3f& center, cv::RotatedRect& ellipse_rect, cv::RotatedRect& glintRect,
	double z_d, std::vector<double>& EulerAngle, bool& AngleRes)
{
	std::lock_guard<std::mutex> lck(m_mtxSet);
	vector<Output> result;
	vector<Output> DetectedPupil;
	int r_pupil = -1;
	int r_iris = -1;

	Mat pupilBox;
	Mat irisBox;
	RotatedRect tmp_ellipse_rect;
	//RotatedRect ellipse_rect;
	vector<cv::Point> glint_centers;
	Point pupil_center;
	Point circle_center;
	Point glint_co_center;

	ellipse_rect.size.width = 0;
	ellipse_rect.size.height = 0;
	glintRect.size.width = 0;
	glintRect.size.height = 0;

	cv::Mat SrcImgRGB;
	cv::Mat netInputImg;
	SrcImgRGB = inputData - pupilBackground;
	cv::cvtColor(SrcImgRGB, SrcImgRGB, cv::COLOR_GRAY2BGR);
	// cv::imwrite("../data/background/pupil_sub.bmp", SrcImgRGB);

	netInputImg = SrcImgRGB.clone();

	RunSession(netInputImg, result);
	if (result.size() == 0) {
		return false;
	}

	// 筛选瞳孔和虹膜
	for (int i = 0; i < result.size(); i++)
	{
		if (result[i].id == 0 || result[i].id == 2) {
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
	if (r_pupil != -1 && (result[r_pupil].id == 0 || result[r_pupil].id == 2))
	{

		pupilBox = inputData(Range(max(result[r_pupil].rect.y, 0), min(result[r_pupil].rect.y + result[r_pupil].rect.height, inputData.rows)),
			Range(max(result[r_pupil].rect.x, 0), min(result[r_pupil].rect.x + result[r_pupil].rect.width, inputData.cols)));

		EulerAngle[0] = 0; EulerAngle[1] = 0; EulerAngle[2] = 0;
		circle_center = Point(result[r_pupil].rect.x + result[r_pupil].rect.width / 2, result[r_pupil].rect.y + result[r_pupil].rect.height / 2);
		pupil_center = circle_center;

		// 将眼睛识别框的长宽扩大1.5倍，便于追踪时更容易
		Output tempResult = result[r_pupil];
		tempResult.rect.x = tempResult.rect.x - tempResult.rect.width / 4;
		tempResult.rect.y = tempResult.rect.y - tempResult.rect.height / 4;
		tempResult.rect.width *= 1.5;
		tempResult.rect.height *= 1.5;
		DetectedPupil.push_back(tempResult);

		// 对识别到的瞳孔进行追踪
		vector<STrack> TrackedPupil_stracks = m_tracker->update(DetectedPupil);
		for (int i = 0; i < TrackedPupil_stracks.size(); i++)
		{
			vector<float> tlwh = TrackedPupil_stracks[i].tlwh;
			// 原来扩大了2倍，现在要恢复原大小
			tlwh[2] = tlwh[2] / 1.5;
			tlwh[3] = tlwh[3] / 1.5;
			tlwh[0] = tlwh[0] + tlwh[2] / 4;
			tlwh[1] = tlwh[1] + tlwh[3] / 4;

			// 直接用识别框做椭圆矩形
			ellipse_rect = cv::RotatedRect(cv::Point(tlwh[0] + tlwh[2] / 2, tlwh[1] + tlwh[3] / 2), cv::Size2f(tlwh[2], tlwh[3]), 0);

			center[0] = tlwh[0] + tlwh[2] / 2;
			center[1] = tlwh[1] + tlwh[3] / 2;
			center[2] = tlwh[3] / 2;

			//putText(inputData, format("%d", TrackedPupil_stracks[i].track_id), Point(tlwh[0], tlwh[1] - 5),
			//    0, 3, Scalar(0, 0, 0), 3, LINE_AA);
		}
	}

	// 如果识别到虹膜就提取虹膜内的亮点
	if (r_iris != -1 && result[r_iris].id == 1)
	{

		int irisTop = max(result[r_iris].rect.y, 0);
		int irisBottom =
			min(result[r_iris].rect.y + result[r_iris].rect.height, inputData.rows);
		int irisLeft = max(result[r_iris].rect.x, 0);
		int irisRight =
			min(result[r_iris].rect.x + result[r_iris].rect.width, inputData.cols);

		if (irisTop < irisBottom && irisLeft < irisRight) {
			irisBox =
				inputData(Range(irisTop, irisBottom), Range(irisLeft, irisRight));
			Point pupil_center_in_irisBox;
			pupil_center_in_irisBox.x = pupil_center.x - irisLeft;
			pupil_center_in_irisBox.y = pupil_center.y - irisTop;
			int pupil_radius = ellipse_rect.size.width / 2;

			if (ellipseCenter_glint(irisBox, glint_centers, tmp_ellipse_rect,
				pupil_center_in_irisBox, pupil_radius)) {
				AngleRes = false;
				EulerAngle[0] = 0.0;
				EulerAngle[1] = 0.0;
				EulerAngle[2] = 0.0;
			}
			else {
				// 将glint_centers的坐标从irisBox坐标系转换到inputData坐标系
				for (int j = 0; j < glint_centers.size(); ++j) {
					glint_centers[j] = Point(glint_centers[j].x + irisLeft,
						glint_centers[j].y + irisTop);
				}
				// 将tmp_ellipse_rect的坐标从irisBox坐标系转换到inputData坐标系
				tmp_ellipse_rect.center.x += irisLeft;
				tmp_ellipse_rect.center.y += irisTop;
				//// 计算旋转的角度
				int res = calculate_angle(inputData, pupil_center, tmp_ellipse_rect, glint_co_center, glintRect, EulerAngle, z_d, m_settingInfo->PupilPixelSize, m_settingInfo->eye_R);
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
			//circle(inputData, circle_center, 1, cv::Scalar(255, 255, 255), -1, 5);

			// 没有角度也返回true, 即其他没有问题只是没有计算出角度
			// 有角度也返回true
			return true;

		}
	}

	//如果虹膜没有识别到，瞳孔识别到，那尝试提取瞳孔内的亮点
	else if (r_iris == -1 && r_pupil != -1 && (result[r_pupil].id == 0 || result[r_pupil].id == 2))
	{
		if (result[r_pupil].rect.x >= 0 && result[r_pupil].rect.y >= 0) {

			Point pupil_center_in_pupilBox;
			pupil_center_in_pupilBox.x = pupil_center.x - result[r_pupil].rect.x;
			pupil_center_in_pupilBox.y = pupil_center.y - result[r_pupil].rect.y;
			int pupil_radius = ellipse_rect.size.width / 2;

			if (ellipseCenter_glint(pupilBox, glint_centers, tmp_ellipse_rect,
				pupil_center_in_pupilBox, pupil_radius)) {
				AngleRes = false;
				EulerAngle[0] = 0.0;
				EulerAngle[1] = 0.0;
				EulerAngle[2] = 0.0;

			}
			else {
				// 将glint_centers的坐标从pupilBox坐标系转换到inputData坐标系
				for (int j = 0; j < glint_centers.size(); ++j) {
					glint_centers[j] = Point(glint_centers[j].x + result[r_pupil].rect.x,
						glint_centers[j].y + result[r_pupil].rect.y);
				}
				// 将tmp_ellipse_rect的坐标从pupilBox坐标系转换到inputData坐标系
				tmp_ellipse_rect.center.x += result[r_pupil].rect.x;
				tmp_ellipse_rect.center.y += result[r_pupil].rect.y;
				//// 计算旋转的角度
				int res = calculate_angle(inputData, pupil_center, tmp_ellipse_rect, glint_co_center, glintRect, EulerAngle, z_d, m_settingInfo->PupilPixelSize, m_settingInfo->eye_R);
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
			//circle(inputData, circle_center, 1, cv::Scalar(255, 255, 255), -1, 5);

			// 没有角度也返回true, 即其他没有问题只是没有计算出角度
			// 有角度也返回true
			return true;

		}
	}

}


void YOLOv8PupilGaze::RemoveDetectedStracks()
{
	std::lock_guard<std::mutex> lck(m_mtxSet);
	m_tracker->clear_all_stracks();
}

