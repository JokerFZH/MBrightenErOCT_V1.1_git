#include "AutoFocusProcess.h"
#include <opencv2/dnn/dnn.hpp>
#include "opencv2/imgproc.hpp"
#include <regex>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <vector>
#include <Eigen/Dense>

#ifdef _WIN32
#include <Windows.h>
#include <direct.h>
#include <io.h>
#endif

#ifdef USE_CUDA
#include <cuda_fp16.h>
#endif

#define benchmark false
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#define max(a,b)            (((a) > (b)) ? (a) : (b))

#ifdef USE_CUDA
namespace Ort
{
	template<>
	struct TypeToTensorType<half> { static constexpr ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16; };
}
#endif

using namespace std;


// 多项式拟合函数（使用Eigen）
Eigen::VectorXd polyfit(const Eigen::VectorXd& x, const Eigen::VectorXd& y, int degree) {
	assert(x.size() == y.size());
	assert(degree >= 1 && degree <= x.size() - 1);

	int n = x.size();
	Eigen::MatrixXd A(n, degree + 1);

	// 构建范德蒙矩阵
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j <= degree; ++j) {
			A(i, j) = pow(x(i), j);
		}
	}

	// 使用QR分解求解最小二乘问题
	return A.householderQr().solve(y);
}

// 计算多项式在x处的值
double polyval(const Eigen::VectorXd& coeffs, double x) {
	double result = 0.0;
	for (int i = 0; i < coeffs.size(); ++i) {
		result += coeffs(i) * pow(x, i);
	}
	return result;
}

// 计算多项式的导数系数
Eigen::VectorXd polyder(const Eigen::VectorXd& coeffs) {
	if (coeffs.size() <= 1) {
		return Eigen::VectorXd::Zero(1);
	}

	Eigen::VectorXd deriv(coeffs.size() - 1);
	for (int i = 1; i < coeffs.size(); ++i) {
		deriv(i - 1) = coeffs(i) * i;
	}
	return deriv;
}

// 使用牛顿法寻找多项式的根
double findRoot(const Eigen::VectorXd& coeffs, double x0, double tol = 1e-6, int max_iter = 100) {
	Eigen::VectorXd deriv = polyder(coeffs);

	double x = x0;
	for (int i = 0; i < max_iter; ++i) {
		double fx = polyval(coeffs, x);
		double dfx = polyval(deriv, x);

		if (abs(dfx) < tol) {
			break; // 避免除以零
		}

		double dx = fx / dfx;
		x -= dx;

		if (abs(dx) < tol) {
			break; // 收敛
		}
	}

	return x;
}

// 寻找拟合曲线的峰值
vector<double> findPeaks(const Eigen::VectorXd& x_data, const Eigen::VectorXd& y_data, int degree = 3) {
	// 1. 多项式拟合
	Eigen::VectorXd coeffs = polyfit(x_data, y_data, degree);

	// 2. 计算一阶导数系数
	Eigen::VectorXd first_deriv = polyder(coeffs);

	// 3. 计算二阶导数系数
	Eigen::VectorXd second_deriv = polyder(first_deriv);

	// 4. 寻找一阶导数的根（极值点）
	vector<double> peaks;
	double x_min = x_data.minCoeff();
	double x_max = x_data.maxCoeff();

	// 在数据范围内均匀采样几个点作为牛顿法的初始猜测
	const int num_guesses = 10;
	for (int i = 0; i < num_guesses; ++i) {
		double x0 = x_min + (x_max - x_min) * i / (num_guesses - 1);
		double root = findRoot(first_deriv, x0);

		// 检查根是否在数据范围内且是极大值点
		if (root >= x_min && root <= x_max) {
			double second_deriv_val = polyval(second_deriv, root);
			if (second_deriv_val < 0) { // 二阶导数为负，说明是极大值点
				// 检查是否已经包含相似的峰值
				bool is_new = true;
				for (double p : peaks) {
					if (abs(p - root) < (x_max - x_min) * 0.1) {
						is_new = false;
						break;
					}
				}
				if (is_new) {
					peaks.push_back(root);
				}
			}
		}
	}

	return peaks;
}



AutoFocusProcess::AutoFocusProcess()
{

#ifdef USE_CUDA
	cudaEnable = true;
	// GPU FP32 inference
	modelType = 1;	// YOLO_DETECT_V8
	// GPU FP16 inference
	//Note: change fp16 onnx model
	//params.modelType = YOLO_DETECT_V8_HALF;
#else
	// CPU inference
	cudaEnable = false;

#endif

	CreateSession();
}

AutoFocusProcess::~AutoFocusProcess()
{
	//if (session) {
	//	delete session;
	//	session = NULL;
	//}
}

template<typename T>
char* AutoFocusProcess::BlobFromImage(cv::Mat& iImg, T& iBlob) {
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

char* AutoFocusProcess::PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg)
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
	case 1:
	case 2:
	case 4:
	case 5://LetterBox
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
	case 3://CenterCrop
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

char* AutoFocusProcess::CreateSession() {
	char* Ret = RET_OK;
	std::regex pattern("[\u4e00-\u9fa5]");
	bool result = std::regex_search(modelPath, pattern);
	if (result)
	{
		char output[] = "[YOLO_V8]:Your model path is error.Change your model path without chinese characters.";
		Ret = output;
		//std::cout << Ret << std::endl;
		return Ret;
	}
	try
	{
		env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
		Ort::SessionOptions sessionOption;
		if (cudaEnable)
		{
			OrtCUDAProviderOptions cudaOption;
			cudaOption.device_id = 0;
			sessionOption.AppendExecutionProvider_CUDA(cudaOption);
		}
		sessionOption.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
		sessionOption.SetIntraOpNumThreads(intraOpNumThreads);
		sessionOption.SetLogSeverityLevel(logSeverityLevel);

#ifdef _WIN32
		int ModelPathSize = MultiByteToWideChar(CP_UTF8, 0, modelPath.c_str(), static_cast<int>(modelPath.length()), nullptr, 0);
		wchar_t* wide_cstr = new wchar_t[ModelPathSize + 1];
		MultiByteToWideChar(CP_UTF8, 0, modelPath.c_str(), static_cast<int>(modelPath.length()), wide_cstr, ModelPathSize);
		wide_cstr[ModelPathSize] = L'\0';
		const wchar_t* modelPath = wide_cstr;
#else
		const char* modelPath = modelPath.c_str();
#endif // _WIN32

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
		//std::cout << merged << std::endl;
		delete[] merged;

		char output[] = "[YOLO_V8]:Create session failed.";
		Ret = output;
		return Ret;
	}

}

char* AutoFocusProcess::RunSession(cv::Mat& iImg, std::vector<Output>& oResult) 
{

#ifdef benchmark
	clock_t starttime_1 = clock();
#endif // benchmark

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
char* AutoFocusProcess::TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
	std::vector<Output>& oResult)
{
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
	case 1:
	case 4:
	{
		int strideNum = outputNodeDims[1];//8400->9
		int signalResultNum = outputNodeDims[2];//84->8400


		std::vector<int> class_ids;
		std::vector<float> confidences;
		std::vector<cv::Rect> boxes;
		cv::Mat rawData;
		if (modelType == 1)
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
	case 3:
	case 6:
	{
		cv::Mat rawData;
		if (modelType == 3) {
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

char* AutoFocusProcess::WarmUpSession() {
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

//void AutoFocusProcess::LetterBox(const cv::Mat& image, cv::Mat& outImage, cv::Vec4d& params, const cv::Size& newShape,
//	bool autoShape, bool scaleFill, bool scaleUp, int stride, const cv::Scalar& color)
//{
//	if (false) {
//		int maxLen = MAX(image.rows, image.cols);
//		outImage = cv::Mat::zeros(cv::Size(maxLen, maxLen), CV_8UC3);
//		image.copyTo(outImage(cv::Rect(0, 0, image.cols, image.rows)));
//		params[0] = 1;
//		params[1] = 1;
//		params[3] = 0;
//		params[2] = 0;
//	}
//
//	cv::Size shape = image.size();
//	float r = std::min((float)newShape.height / (float)shape.height,
//		(float)newShape.width / (float)shape.width);
//	if (!scaleUp)
//		r = std::min(r, 1.0f);
//
//	float ratio[2]{ r, r };
//	int new_un_pad[2] = { (int)std::round((float)shape.width * r),(int)std::round((float)shape.height * r) };
//
//	auto dw = (float)(newShape.width - new_un_pad[0]);
//	auto dh = (float)(newShape.height - new_un_pad[1]);
//
//	if (autoShape)
//	{
//		dw = (float)((int)dw % stride);
//		dh = (float)((int)dh % stride);
//	}
//	else if (scaleFill)
//	{
//		dw = 0.0f;
//		dh = 0.0f;
//		new_un_pad[0] = newShape.width;
//		new_un_pad[1] = newShape.height;
//		ratio[0] = (float)newShape.width / (float)shape.width;
//		ratio[1] = (float)newShape.height / (float)shape.height;
//	}
//
//	dw /= 2.0f;
//	dh /= 2.0f;
//
//	if (shape.width != new_un_pad[0] && shape.height != new_un_pad[1])
//	{
//		cv::resize(image, outImage, cv::Size(new_un_pad[0], new_un_pad[1]));
//	}
//	else {
//		outImage = image.clone();
//	}
//
//	int top = int(std::round(dh - 0.1f));
//	int bottom = int(std::round(dh + 0.1f));
//	int left = int(std::round(dw - 0.1f));
//	int right = int(std::round(dw + 0.1f));
//	params[0] = ratio[0];
//	params[1] = ratio[1];
//	params[2] = left;
//	params[3] = top;
//	cv::copyMakeBorder(outImage, outImage, top, bottom, left, right, cv::BORDER_CONSTANT, color);
//}


int AutoFocusProcess::getRetinaPosition(const cv::Mat& SrcImgGray, std::vector<Output>& DetectedResult, short* Res, bool drawRect)
{
	cv::Rect retinaRect;

	cv::Mat SrcImgRGB;
	cv::Mat netInputImg;
	cv::cvtColor(SrcImgGray, SrcImgRGB, cv::COLOR_GRAY2BGR);
	netInputImg = SrcImgRGB.clone();

	RunSession(netInputImg, DetectedResult);
	if (DetectedResult.size() == 0) {
		Res[0] = 1;
		return 1;
	}
	else
	{
		for (int i = 0; i < DetectedResult.size(); i++) {
			if (DetectedResult[i].id == 0 || DetectedResult[i].id == 3) {
				// 显示识别框和可信度
				string conf_s = to_string(DetectedResult[i].confidence);
				conf_s = conf_s.substr(0, conf_s.find(".") + 2 + 1);
				if (drawRect) {
					cv::rectangle(SrcImgGray, DetectedResult[i].rect, cv::Scalar(255, 255, 255), 2);
					putText(SrcImgGray, classes[DetectedResult[i].id] + ":" + conf_s, cv::Point(DetectedResult[i].rect.x, DetectedResult[i].rect.y), cv::FONT_HERSHEY_SIMPLEX, 2, (255, 255, 255), 2);
				}
				
				Res[1] = DetectedResult[i].rect.y + DetectedResult[i].rect.height;
				Res[0] = 0;
			}
			else if (DetectedResult[i].id == 1) {
				// 显示识别框和可信度
				string conf_s = to_string(DetectedResult[i].confidence);
				conf_s = conf_s.substr(0, conf_s.find(".") + 2 + 1);
				if (drawRect) {
					cv::rectangle(SrcImgGray, DetectedResult[i].rect, cv::Scalar(255, 255, 255), 2);
					putText(SrcImgGray, classes[DetectedResult[i].id] + ":" + conf_s, cv::Point(DetectedResult[i].rect.x, DetectedResult[i].rect.y), cv::FONT_HERSHEY_SIMPLEX, 2, (255, 255, 255), 2);
				}
				
			}
			else if (DetectedResult[i].id == 2) {
				// 显示识别框和可信度
				string conf_s = to_string(DetectedResult[i].confidence);
				conf_s = conf_s.substr(0, conf_s.find(".") + 2 + 1);
				if (drawRect) {
					cv::rectangle(SrcImgGray, DetectedResult[i].rect, cv::Scalar(255, 255, 255), 2);
					putText(SrcImgGray, classes[DetectedResult[i].id] + ":" + conf_s, cv::Point(DetectedResult[i].rect.x, DetectedResult[i].rect.y), cv::FONT_HERSHEY_SIMPLEX, 2, (255, 255, 255), 2);
				}
			}
		}
	}

	return 0;
}


int AutoFocusProcess::getImageEntropy(const cv::Mat& SrcImgGray, double& entropyResult, std::vector<Output>& DetectedResult)
{
	int up_height = 0;
	int down_height = SrcImgGray.rows - 1;
	// 截取有视网膜的区域计算熵，上下再扩展一个rect高度
	for (int j = 0; j < DetectedResult.size(); j++) {
		if (DetectedResult[j].id == 0 || DetectedResult[j].id == 3) {
			up_height = max(0, DetectedResult[j].rect.y - DetectedResult[j].rect.height);
			down_height = min(SrcImgGray.rows - 1, DetectedResult[j].rect.y + 2 * DetectedResult[j].rect.height);
			break;
		}
	}
	// 如果DetectedResult为空，则是计算整张图
	cv::Mat targetImg(SrcImgGray, cv::Rect(0, up_height, SrcImgGray.cols, down_height - up_height));
	

	cv::Mat hist;
	int histSize = 256;  // 灰度级别
	float range[] = { 0, 255 };
	const float* histRange = { range };
	bool uniform = true, accumulate = false;
	cv::calcHist(&targetImg, 1, 0, cv::Mat(), hist, 1, &histSize, &histRange, uniform, accumulate);


	// 计算信息熵
	double entropy = 0.0;
	double probSum = 0.0;
	for (int i = 0; i < histSize; ++i) {
		probSum += hist.at<float>(i);
	}
	double prob;
	for (int i = 0; i < histSize; ++i) {
		prob = hist.at<float>(i) / probSum;
		if (prob > 0.0) {
			entropy += -prob * log10(prob);
		}
	}

	// 标准差->对比度； 平均值
	cv::Scalar meanValue, stddev;
	cv::meanStdDev(targetImg, meanValue, stddev);
	entropyResult = entropy + 0.5 * meanValue[0] + 0.35 * stddev[0];

	return 0;
}


float AutoFocusProcess::calculateContrast(const cv::Mat& SrcImg)
{
	std::vector<Output> result;
	double entropyResult;
	short Res[2];
	getRetinaPosition(SrcImg, result, Res);
	getImageEntropy(SrcImg, entropyResult, result);
	return static_cast<float> (entropyResult);
}


void AutoFocusProcess::ClearRes()
{
	m_lstFocusRetinaRes.clear();
	m_lstFocusEntropyRes.clear();
	m_lstFocusClock.clear();
}


int AutoFocusProcess::CatchValueData(const cv::Mat& SrcImg)
{
	std::vector<Output> result;
	double entropyResult;
	short Res[2];
	getRetinaPosition(SrcImg, result, Res, false);
	if (Res[0] == 0)
	{
		return 0;
	}
	return 1;
}


int AutoFocusProcess::ProcessData(const cv::Mat& SrcImg)
{
	std::vector<Output> result;
	double entropyResult;
	short Res[2];
	getRetinaPosition(SrcImg, result, Res);
	m_lstFocusRetinaRes.push_back(result);
	getImageEntropy(SrcImg, entropyResult, result);
	m_lstFocusEntropyRes.push_back(entropyResult);
	m_lstFocusClock.push_back(clock());

	m_imgHeight = SrcImg.rows;

	if (m_bSavePic)
	{
		string str = "../data/focusPic/"+std::to_string(clock()) +
			"_" + std::to_string(m_lstFocusRetinaRes.size()-1) + ".png";
		cv::imwrite(str, SrcImg);
	}
	return 0;
}


// 出现眼底结构的图序号
int AutoFocusProcess::GetIndex(int& index)
{
	index = 0;
	std::vector<int> CavePosition;
	std::vector<int> CaveIndex;

	// i张图的j个识别结果
	// 把识别到黄斑区域的位置放到一个数组里
	for (int i = 0; i < m_lstFocusRetinaRes.size(); i++) {
		for (int j = 0; j < m_lstFocusRetinaRes[i].size(); j++) {
			if (m_lstFocusRetinaRes[i][j].id == 0 || m_lstFocusRetinaRes[i][j].id == 3) {
				CavePosition.push_back(m_lstFocusRetinaRes[i][j].rect.y);
				CaveIndex.push_back(i);
				break;
			}
		}
	}

	if (CavePosition.size() <= 3)
	{
		return 1;
	}

	// 每3个位置平均一次
	// 平均得位置在理想范围内则取此三次index的平均
	size_t windowSize = 3;
	for (size_t i = 0; i <= CavePosition.size() - windowSize; i++) {
		int mean_y = 0;
		for (size_t j = 0; j < windowSize; j++) {
			mean_y += CavePosition[i + j];
		}
		mean_y = (int)(mean_y / windowSize);

		// 容忍度在原图高度的1/10
		if (abs(mean_y - m_optimizedPositionRate * m_imgHeight) < m_imgHeight/10.0) {
			for (size_t j = 0; j < windowSize; j++) {
				index += CaveIndex[i + j];
			}
			index = static_cast<int>(std::round(index / windowSize));
			return 0;
		}
	}

	return 1;
}


// 计算眼底位置与0相干位置的像素距离
int AutoFocusProcess::GetPosError(double radio, int& PosError) {
	std::vector<int> CavePosition;

	// i张图的j个识别结果
	// 把识别到黄斑区域的位置放到一个数组里
	for (int i = 0; i < m_lstFocusRetinaRes.size(); i++) {
		for (int j = 0; j < m_lstFocusRetinaRes[i].size(); j++) {
			if (m_lstFocusRetinaRes[i][j].id == 0 || m_lstFocusRetinaRes[i][j].id == 3) {
				CavePosition.push_back(m_lstFocusRetinaRes[i][j].rect.y);
				break;
			}
		}
	}

	if (CavePosition.size() <= 3)
	{
		return 1;
	}

	// 计算位置的均值和方差，排除异常值，最后再给出位置误差
	double sum = std::accumulate(CavePosition.begin(), CavePosition.end(), 0.0);
	double mean = sum / CavePosition.size();
	double variance = 0.0;
	for (auto& d : CavePosition) {
		variance += std::pow(d - mean, 2);
	}
	variance = variance / CavePosition.size();
	double stdDev = std::sqrt(variance);
	
	// 去除异常值
	std::vector<double> filteredCavePosition;
	double thresholdMultiplier = 2.0;
	for (int& d : CavePosition) {
		if (std::abs(d - mean) <= thresholdMultiplier * stdDev) {
			filteredCavePosition.push_back(d);
		}
	}
	
	// 计算过滤后的均值
	double filteredSum = std::accumulate(filteredCavePosition.begin(), filteredCavePosition.end(), 0.0);
	double filteredMean = filteredSum / filteredCavePosition.size();

	double error = filteredMean - m_optimizedPositionRate * m_imgHeight;

	if (abs(error) > m_imgHeight)
	{
		return 1;
	}

	// error是像素数，要对应到电机脉冲数
	PosError = int(radio * error);

	return 0;
}


// 计算是否有眼底图像并给出出现眼底的图标号,和所在数组中的位置比例
int AutoFocusProcess::GetRetinaIndex(int& index, double& index_radio)
{
	std::vector<int> retinaExist;
	std::vector<float> retinaExist_confidence;
	for (int i = 0; i < m_lstFocusRetinaRes.size(); i++) {
		float max_conf = 0.0;
		for (int j = 0; j < m_lstFocusRetinaRes[i].size(); j++) {
			// 如果一张图里有多个目标，只存可信度最大的一个
			if (m_lstFocusRetinaRes[i][j].id == 0 || m_lstFocusRetinaRes[i][j].id == 3) {
				if (m_lstFocusRetinaRes[i][j].rect.y < 150)
				{
					// 太靠上的位置不要，该位置容易出现倒像
					break;
				}

				if (m_lstFocusRetinaRes[i][j].confidence > max_conf) {
					if (retinaExist.size() != 0 && retinaExist.back() == i) {
						retinaExist.pop_back();
						retinaExist_confidence.pop_back();
					}
					retinaExist.push_back(i);
					retinaExist_confidence.push_back(m_lstFocusRetinaRes[i][j].confidence);
					max_conf = m_lstFocusRetinaRes[i][j].confidence;
				}
			}
		}
	}
	if (retinaExist.size() < 3)
	{
		index_radio = 0;
		return 1;
	}
	if (retinaExist.size() != retinaExist_confidence.size()) {
		int ddd = 0;
		ddd = 2;
	}

	// 具有最大置信度的连续三个下标
	float max_conf_mean = 0.0;
	int max_conf_retinaIndex;
	//std::cout << "retinaExist: " << std::endl;
	for (int i = 0; i < retinaExist.size() - 2; i++) {
		//std::cout << retinaExist[i] << ", " << retinaExist[i+1] << ", " << retinaExist[i + 2] << std::endl;
		//std::cout << retinaExist_confidence[i] << ", " << retinaExist_confidence[i + 1] << ", " << retinaExist_confidence[i + 2] << std::endl;
		if ((retinaExist[i] + 1) == retinaExist[i + 1] && (retinaExist[i] + 2) == retinaExist[i + 2]) {
			float conf_mean = (retinaExist_confidence[i] + retinaExist_confidence[i + 1] + retinaExist_confidence[i + 2]) / 3;
			if (conf_mean > max_conf_mean)
			{
				max_conf_mean = conf_mean;
				max_conf_retinaIndex = retinaExist[i] + 1;
				//std::cout << "max_conf_retinaIndex: " << max_conf_retinaIndex << std::endl;
			}
		}
	}
	if (max_conf_mean == 0) {
		// 说明三个连续的值都没有
		return 1;
	}

	// 所在数组中的位置的比例
	index_radio = static_cast<double>(max_conf_retinaIndex) / static_cast<double>(m_lstFocusRetinaRes.size());
	index = max_conf_retinaIndex;
	return 0;
}


// 计算最大熵图像的标号和所在数组中的位置比例
// isFit：是否做曲线拟合寻找峰值
int AutoFocusProcess::GetFocusIndex(int& index, double& index_radio, bool isFit)
{
	if (m_lstFocusEntropyRes.size() <= 0)
	{
		index_radio = 0;
		return 1;
	}

	if (isFit)
	{
		std::vector<double> x(m_lstFocusEntropyRes.size()); // 创建大小为n的vector
		std::iota(x.begin(), x.end(), 0); // 从0开始填充
		//示例
		/*vector<double> x = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
		vector<double> y = { 1, 3, 5, 7, 9, 8, 6, 4, 2, 0 };*/
		// 转换为Eigen向量
		Eigen::Map<Eigen::VectorXd> x_eigen(x.data(), x.size());
		Eigen::Map<Eigen::VectorXd> y_eigen(m_lstFocusEntropyRes.data(), m_lstFocusEntropyRes.size());
		//Eigen::Map<Eigen::VectorXd> y_eigen(y.data(), y.size());
		try {
			// 寻找峰值
			vector<double> peaks = findPeaks(x_eigen, y_eigen, 3);

			// 输出结果
			cout << "Found " << peaks.size() << " peak(s):" << endl;
			Eigen::VectorXd coeffs = polyfit(x_eigen, y_eigen, 3);
			for (double x_peak : peaks) {
				double y_peak = polyval(coeffs, x_peak);
				cout << "Peak at x = " << x_peak << ", y = " << y_peak << endl;
			}
		}
		catch (const exception& e) {
			cerr << "ErrorAAA: " << e.what() << endl;
			return 1;
		}
		return 0;
	}
	else
	{
		/*std::vector<double> mean_lstFocusEntropyRes;
		mean_lstFocusEntropyRes.push_back(m_lstFocusEntropyRes[0]);
		for (int i = 0; i < m_lstFocusEntropyRes.size()-2; i++)
		{
			double mean_val = (m_lstFocusEntropyRes[i] + m_lstFocusEntropyRes[i + 1] + m_lstFocusEntropyRes[i + 2]) / 3.0;
			mean_lstFocusEntropyRes.push_back(mean_val);
		}
		mean_lstFocusEntropyRes.push_back(m_lstFocusEntropyRes[m_lstFocusEntropyRes.size()-1]);*/

		index = 0;
		double maxEntropy = 0;
		for (int i = 0; i < m_lstFocusEntropyRes.size(); i++)
		{
			if (m_lstFocusEntropyRes[i] > maxEntropy) {
				maxEntropy = m_lstFocusEntropyRes[i];
				index = i;
			}
		}
		index_radio = static_cast<double>(index) / static_cast<double>(m_lstFocusEntropyRes.size());

		return 0;
	}
	
}
