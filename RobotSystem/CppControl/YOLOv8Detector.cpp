#include "YOLOv8Detector.h"
#ifdef USE_CUDA
#include <cuda_fp16.h>
#endif

#include <regex>
#include <algorithm>
#include "../ImageProcess/ort_env_yolo_manager.h"
//#define benchmark
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#define max(a,b)            (((a) > (b)) ? (a) : (b))
#include "SemMgr.h"
#ifdef USE_CUDA
namespace Ort
{
    template<>
    struct TypeToTensorType<half> { static constexpr ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16; };
}
#endif


YOLOv8Detector::YOLOv8Detector()
{
    m_tracker = new BYTETracker(20, 20, 0.5, 0.6, 0.8);
}

bool YOLOv8Detector::LoadModel(const std::string& modelPath)
{
    params.rectConfidenceThreshold = 0.2;
    params.iouThreshold = 0.55;
    //params.modelPath = "../conf/yolo/v8weights/face_eye_20241211.onnx";
    params.modelPath = modelPath;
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

    //CreateSession(params);

    try {
        std::cout << "mode path: " << modelPath << std::endl;
        CreateSession(params);
        return true;
    }
    catch (const Ort::Exception& e) {
        std::cerr << "ONNX Runtime Error: " << e.what() << std::endl;
        return false;
    }
    catch (const std::exception& e) {
        std::cerr << "Standard Exception: " << e.what() << std::endl;
        return false;
    }
    return true;
}

YOLOv8Detector::~YOLOv8Detector() {
    //if (session) {
    //    delete session;
    //    session = NULL;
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


char* YOLOv8Detector::PreProcess(cv::Mat& iImg, std::vector<int> iImgSize, cv::Mat& oImg)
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


char* YOLOv8Detector::CreateSession(DL_INIT_PARAM& iParams) {
    char* Ret = RET_OK;
    std::regex pattern("[\u4e00-\u9fa5]");
    bool result = std::regex_search(iParams.modelPath, pattern);
    if (result)
    {
        char output[] = "[YOLO_V8]:Your model path is error.Change your model path without chinese characters.";
        Ret = output;
        std::cout << Ret << std::endl;
        return Ret;
    }
    try
    {
        rectConfidenceThreshold = iParams.rectConfidenceThreshold;
        iouThreshold = iParams.iouThreshold;
        imgSize = iParams.imgSize;
        modelType = iParams.modelType;
        //env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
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
       
       // sessionOption.EnableCpuMemArena();
        //sessionOption.EnableMemPattern();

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
        env= Ort::Env(ORT_LOGGING_LEVEL_WARNING, "Yolo");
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


char* YOLOv8Detector::RunSession(cv::Mat& iImg, std::vector<Output>& oResult) {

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
char* YOLOv8Detector::TensorProcess(clock_t& starttime_1, cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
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


char* YOLOv8Detector::WarmUpSession() {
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


bool YOLOv8Detector::GetEye(const cv::Mat& inputData, cv::Rect& face, std::vector<cv::Rect>& golabEyes, std::vector<cv::Point>& golabEyesCenter, int& tracked_id, int eyeIndex, int robotState, int cameraIndex, int manuMode)
{
    std::lock_guard<std::mutex> lck(m_mtxSet);
    if (manuMode) // 单眼识别或者手动模式下
    {
        golabEyesCenter.clear();
        golabEyes.clear();
        std::vector<Output> DetectedResult;
        std::vector<Output> DetectedEyes;
        std::vector<cv::Point> tempEyesCenter;
        std::vector<int> tempEyesTrackingID;
        std::vector<float> confidences;

        cv::Mat SrcImgRGB;
        cv::Mat netInputImg;
        cv::cvtColor(inputData, SrcImgRGB, cv::COLOR_GRAY2BGR);

        netInputImg = SrcImgRGB.clone();

        RunSession(netInputImg, DetectedResult);
        if (DetectedResult.size() == 0) {
            return false;
        }

        for (int i = 0; i < DetectedResult.size(); i++) {
            if (DetectedResult[i].id == 1) {
                if (DetectedResult[i].confidence < outFaceConfidenceThreshold) {
                    continue;
                }

                Output tempResult = DetectedResult[i];
                DetectedEyes.push_back(tempResult);

                cv::rectangle(inputData, tempResult.rect, cv::Scalar(255, 255, 255), 1);
            }
        }

        // 对识别到的眼睛进行追踪
        std::vector<STrack> TrackedEyes_stracks = m_tracker->update(DetectedEyes);

        for (int i = 0; i < TrackedEyes_stracks.size(); i++)
        {
            std::vector<float> tlwh = TrackedEyes_stracks[i].tlwh;

            golabEyes.push_back(cv::Rect(tlwh[0], tlwh[1], tlwh[2], tlwh[3]));
            tempEyesCenter.push_back(cv::Point(tlwh[0] + tlwh[2] / 2, tlwh[1] + tlwh[3] / 2));
            tempEyesTrackingID.push_back(TrackedEyes_stracks[i].track_id);
            confidences.push_back(TrackedEyes_stracks[i].score);
            std::string conf_s = std::to_string(TrackedEyes_stracks[i].score);
            conf_s = conf_s.substr(0, conf_s.find(".") + 2 + 1);

            putText(inputData, cv::format("%d", TrackedEyes_stracks[i].track_id), cv::Point(tlwh[0], tlwh[1] - 5),
                0, 3, cv::Scalar(255, 255, 255), 3, cv::LINE_AA);
        }

        int count = 0;
        float max_score = 0;
        int max_index = 0;
        /*for (int i = 0; i < tempEyesCenter.size(); i++) {
            if (tracked_id == tempEyesTrackingID[i]) {
                golabEyesCenter.push_back(tempEyesCenter[i]);
                count++;
            }
        }*/

        int max1 = 0, max2 = 1;
        if (count == 0) {   // 目标丢失
            // 若目标两个或以上
            if (tempEyesCenter.size() > 1)
            {
                // 排序选出可信度最大的两个
                if (confidences[max2] > confidences[max1]) {
                    std::swap(max1, max2);
                }

                for (int i = 2; i < confidences.size(); ++i)
                {
                    if (confidences[i] > confidences[max1]) {
                        max2 = max1;
                        max1 = i;
                    }
                    else if (confidences[i] > confidences[max2]) {
                        max2 = i;
                    }
                }

                // 两个目标的y值相差过大，不认为是眼睛
                if (abs(tempEyesCenter[max1].y - tempEyesCenter[max2].y) > 40)
                {
                    return false;
                }

                // 要左眼，取右点
                if (eyeIndex == 0) 
                {
                    if (tempEyesCenter[max1].x > tempEyesCenter[max2].x) {
                        golabEyesCenter.push_back(tempEyesCenter[max1]);
                        tracked_id = tempEyesTrackingID[max1];
                    }
                    else {
                        golabEyesCenter.push_back(tempEyesCenter[max2]);
                        tracked_id = tempEyesTrackingID[max2];
                    }
                        
                }
                // 要右眼，取左点
                else
                {
                    if (tempEyesCenter[max1].x < tempEyesCenter[max2].x) {
                        golabEyesCenter.push_back(tempEyesCenter[max1]);
                        tracked_id = tempEyesTrackingID[max1];
                    }
                    else {
                        golabEyesCenter.push_back(tempEyesCenter[max2]);
                        tracked_id = tempEyesTrackingID[max2];
                    }
                }
                count++;
            }
            // 若只有一个目标
            else if (tempEyesCenter.size() == 1) {
                //// 右相机只有一只眼，这是左眼
                //if (cameraIndex == 1 && eyeIndex == 0) {
                //    golabEyesCenter.push_back(tempEyesCenter[0]);
                //    tracked_id = tempEyesTrackingID[0];
                //    count++;
                //}
                //// 左相机只有一只眼，这是右眼
                //else if (cameraIndex == 0 && eyeIndex == 1) {
                //    golabEyesCenter.push_back(tempEyesCenter[0]);
                //    tracked_id = tempEyesTrackingID[0];
                //    count++;
                //}
                golabEyesCenter.push_back(tempEyesCenter[0]);
                tracked_id = tempEyesTrackingID[0];
                count++;
            }
            // 若没有目标
            else if (tempEyesCenter.size() == 0) {
                //
            }
        }

        if (count == 0) {
            // 确定图中没有眼睛，无法锁定
            return false;
        }
        return true;
    }
    else
    {
        golabEyesCenter.clear();
        golabEyes.clear();
        std::vector<Output> DetectedResult;
        std::vector<Output> DetectedEyes;
        std::vector<cv::Point> tempEyesCenter;
        std::vector<int> tempEyesTrackingID;
        std::vector<float> confidences;

        cv::Mat SrcImgRGB;
        cv::Mat netInputImg;
        cv::cvtColor(inputData, SrcImgRGB, cv::COLOR_GRAY2BGR);

        netInputImg = SrcImgRGB.clone();

        RunSession(netInputImg, DetectedResult);
        if (DetectedResult.size() == 0) {
            return false;
        }

        // face id: 0
        // eye id: 1
        int m_expand = 2;
        float faceConfidenceMax = 0.0;
        float faceAreaMax = 0.0;
        for (int i = 0; i < DetectedResult.size(); i++) {
            if (DetectedResult[i].id == 0) {
                // 脸的阈值要大一些
                if (DetectedResult[i].confidence > FaceConfidenceThreshold) {
                    //// 只要一个人脸，选择置信度高的人脸
                    //if (DetectedResult[i].confidence > faceConfidenceMax) {
                    //    face = DetectedResult[i].rect;
                    //    faceConfidenceMax = DetectedResult[i].confidence;
                    //}
                    // 只要一个人脸，选择面积大的人脸
                    if (DetectedResult[i].rect.area() > faceAreaMax) {
                        face = DetectedResult[i].rect;
                        faceAreaMax = DetectedResult[i].rect.area();
                    }
                }
            }
            else if (DetectedResult[i].id == 1) {

                // 把检测阈值设低，在脸内的眼睛保留，在脸外的眼睛需满足更大的阈值
                cv::Point curEyeCenter(DetectedResult[i].rect.x + DetectedResult[i].rect.width / 2, DetectedResult[i].rect.y + DetectedResult[i].rect.height / 2);
                if ((curEyeCenter.x < face.x || curEyeCenter.y < face.y)
                    && DetectedResult[i].confidence < outFaceConfidenceThreshold) {
                    continue;
                }

                // 将眼睛识别框的长宽扩大m倍，便于追踪时更容易
                if (face.x != 0 && face.y != 0 && face.width != 0) {
                    // 有脸的时候眼睛相对占比小，扩大倍数大
                    m_expand = 4;
                }
                else {
                    m_expand = 2;
                }
                Output tempResult = DetectedResult[i];

                tempResult.rect.width *= m_expand;
                tempResult.rect.height *= m_expand;
                tempResult.rect.x = tempResult.rect.x - tempResult.rect.width / 2;
                tempResult.rect.y = tempResult.rect.y - tempResult.rect.height / 2;

                DetectedEyes.push_back(tempResult);

                //cv::rectangle(inputData, tempResult.rect, cv::Scalar(255, 255, 255), 1);
            }
        }

        // 对识别到的眼睛进行追踪
        std::vector<STrack> TrackedEyes_stracks = m_tracker->update(DetectedEyes);

        for (int i = 0; i < TrackedEyes_stracks.size(); i++)
        {
            std::vector<float> tlwh = TrackedEyes_stracks[i].tlwh;
            // 原来扩大了m倍，现在要恢复原大小
            tlwh[0] = tlwh[0] + tlwh[2] / 2;
            tlwh[1] = tlwh[1] + tlwh[3] / 2;
            tlwh[2] = tlwh[2] / m_expand;
            tlwh[3] = tlwh[3] / m_expand;


            golabEyes.push_back(cv::Rect(tlwh[0], tlwh[1], tlwh[2], tlwh[3]));
            tempEyesCenter.push_back(cv::Point(tlwh[0] + tlwh[2] / 2, tlwh[1] + tlwh[3] / 2));
            tempEyesTrackingID.push_back(TrackedEyes_stracks[i].track_id);

            confidences.push_back(TrackedEyes_stracks[i].score);
            std::string conf_s = std::to_string(TrackedEyes_stracks[i].score);
            conf_s = conf_s.substr(0, conf_s.find(".") + 2 + 1);

            /*putText(inputData, cv::format("%d", TrackedEyes_stracks[i].track_id), cv::Point(tlwh[0], tlwh[1] - 5),
                0, 3, cv::Scalar(255, 255, 255), 3, cv::LINE_AA);*/
        }

        // 预定位时的处理
        if (robotState == prePos)
        {
            //如果没有脸则不能开始或继续初定位，所以返回失败
            if (face.x == 0 && face.y == 0 && face.width == 0 && face.height == 0) {
                return false;
            }
            //脸的比例不对，没有全脸不行
            if (max(float(face.width), float(face.height)) / min(float(face.width), float(face.height)) > 1.8) {
                return false;
            }

            int countt = 0;
            for (int i = 0; i < tempEyesCenter.size(); i++) {
                if (eyeIndex == 0) //要左眼
                {
                    // 点在脸内且在右半边
                    if (tempEyesCenter[i].x < face.x + face.width && tempEyesCenter[i].x > face.x + face.width / 2) {
                        golabEyesCenter.push_back(tempEyesCenter[i]);
                        tracked_id = tempEyesTrackingID[i];
                        countt++;
                    }
                }
                else    //要右眼
                {
                    // 点在脸内且在左半边
                    if (tempEyesCenter[i].x > face.x && tempEyesCenter[i].x < face.x + face.width / 2) {
                        //std::cout << tempEyesCenter[i].x << "," << tempEyesCenter[i].y << std::endl;
                        golabEyesCenter.push_back(tempEyesCenter[i]);
                        tracked_id = tempEyesTrackingID[i];
                        countt++;
                    }
                }
            }
            if (countt == 0) {
                // 图中没有需要的眼睛，无法锁定
                return false;
            }
            return true;
        }
        else if (robotState == firstPos)
        {
            // 依照预定位时的id执行
            int count = 0;
            for (int i = 0; i < tempEyesCenter.size(); i++) {
                if (tempEyesTrackingID[i] == tracked_id) {
                    golabEyesCenter.push_back(tempEyesCenter[i]);
                    count++;
                }
            }

            // 只在目标跟丢时才会重新用双眼判断
            if (count == 0) {
                // 必须识别到两个眼，且两点的高度差小于30 pixels
                if (tempEyesCenter.size() == 2 && abs(tempEyesCenter[0].y - tempEyesCenter[1].y) < 30)
                {
                    if (eyeIndex == 0) //要左眼，取右点
                    {
                        if (tempEyesCenter[0].x - tempEyesCenter[1].x > 0) {
                            golabEyesCenter.push_back(tempEyesCenter[0]);
                            tracked_id = tempEyesTrackingID[0];
                        }
                        else {
                            golabEyesCenter.push_back(tempEyesCenter[1]);
                            tracked_id = tempEyesTrackingID[1];
                        }
                    }
                    else if (eyeIndex == 1) //要右眼，取左点
                    {
                        if (tempEyesCenter[0].x - tempEyesCenter[1].x < 0) {
                            golabEyesCenter.push_back(tempEyesCenter[0]);
                            tracked_id = tempEyesTrackingID[0];
                        }
                        else {
                            golabEyesCenter.push_back(tempEyesCenter[1]);
                            tracked_id = tempEyesTrackingID[1];
                        }
                    }
                }
                else {
                    return false;
                }

            }

        }
        // 精定位时锁定初定位确定好的id
        else
        {
            int count = 0;
            for (int i = 0; i < tempEyesCenter.size(); i++) {
                if (tempEyesTrackingID[i] == tracked_id) {
                    golabEyesCenter.push_back(tempEyesCenter[i]);
                    count++;
                }
            }
            if (count == 0) {
                // 锁定的id丢失了
                return false;
            }
        }

        return true;
    }
    
}


void YOLOv8Detector::RemoveDetectedStracks()
{
    std::lock_guard<std::mutex> lck(m_mtxSet);
    m_tracker->clear_all_stracks();
}
