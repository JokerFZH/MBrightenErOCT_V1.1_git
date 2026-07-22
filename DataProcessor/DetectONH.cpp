#include "DetectONH.h"
#include <regex>
#include "../ImageProcess/ort_env_yolo_manager.h"
#include "../Common/Pubh/CfgPara.h"
#define benchmark
#define min(a,b)            (((a) < (b)) ? (a) : (b))

DetectONH::DetectONH() {
	CreateSession();
}


DetectONH::~DetectONH() {

}

#ifdef USE_CUDA
namespace Ort
{
	template<>
	struct TypeToTensorType<half> { static constexpr ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16; };
}
#endif


template<typename T>
char* DetectONH::BlobFromImage(cv::Mat& iImg, T& iBlob) {
	int channels = iImg.channels();
	int imgHeight = iImg.rows;
	int imgWidth = iImg.cols;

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


char* DetectONH::PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg)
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


char* DetectONH::CreateSession() {
	char* Ret = RET_OK;
	try
	{
		//env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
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

		//session = new Ort::Session(GetGlobalOrtEnv(), modelPath, sessionOption);
		env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
		//session = new Ort::Session(env, modelPath, sessionOption);
		session= std::make_unique<Ort::Session>(env, modelPath, sessionOption);
		options = Ort::RunOptions{ nullptr };
		WarmUpSession();
		return RET_OK;
	}
	catch (const std::exception& e)
	{
		const char* str1 = "[YOLO_V8]:";
		const char* str2 = e.what();
		std::string result = std::string(str1) + std::string(str2);
		//char* merged = new char[result.length() + 1];
		//strcpy_s(merged, sizeof(merged), result.c_str());
		//std::cout << merged << std::endl;
		//delete[] merged;

		char output[] = "[YOLO_V8]:Create session failed.";
		Ret = output;
		return Ret;
	}

}


char* DetectONH::RunSession(cv::Mat& iImg, std::vector<DL_DETE_Output>& oResult) {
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

	}

	return Ret;
}


template<typename N>
char* DetectONH::TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
	std::vector<DL_DETE_Output>& oResult) {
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
		int strideNum = outputNodeDims[1];//8400
		int signalResultNum = outputNodeDims[2];//84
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
			DL_DETE_Output result;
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
		float *data = (float *)rawData.data;

		DL_DETE_Output result;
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


char* DetectONH::WarmUpSession() {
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

	}
	return RET_OK;
}
