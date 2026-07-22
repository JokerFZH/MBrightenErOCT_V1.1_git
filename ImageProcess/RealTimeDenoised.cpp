#include "RealTimeDenoised.h"

#define min(a,b)            (((a) < (b)) ? (a) : (b))


RealTimeDenoised::RealTimeDenoised(std::vector<const char*> p1, std::vector<const char*> p2, const ORTCHAR_T* p3) {
    //std::vector<const char*> p1= {CfgPara::GetInstance()->m_current_denosise_conf.inputNodeNames.c_str()};
    setInputNodeNames(p1);
    //std::vector<const char*> p2 = { CfgPara::GetInstance()->m_current_denosise_conf.onputNodeNames.c_str() };
    setOutputNodeNames(p2);
    //setModelPath(CfgPara::GetInstance()->m_current_denosise_conf.modelPath.c_str());
    setModelPath(p3);
    CreateSession();
}

RealTimeDenoised::~RealTimeDenoised() {
    if(session){
        delete session;
    }
    
}

#ifdef USE_CUDA
namespace Ort
{
    template<>
    struct TypeToTensorType<half> { static constexpr ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT16; };
}
#endif

template<typename T>
char* RealTimeDenoised::BlobFromImage(std::vector<cv::Mat>& iImgs, T& iBlob) {
    int batchSize = iImgs.size();
    int channels = iImgs[0].channels();
    int imgHeight = iImgs[0].rows;
    int imgWidth = iImgs[0].cols;

    for (int b = 0; b < batchSize; b++)
    {
        for (int h = 0; h < imgHeight; h++)
        {
            for (int w = 0; w < imgWidth; w++)
            {
                for (int c = 0; c < channels; c++)
                {
                    // b * imgHeight * imgWidth * channels + h * imgWidth * channels + w * channels + c
                    iBlob[b * imgHeight * imgWidth * channels + h * imgWidth * channels + w * channels + c] = typename std::remove_pointer<T>::type(
                        (iImgs[b].at<cv::Vec3b>(h, w)[c]) / 127.5f - 1.0f);
                }

            }
        }
    }

    return RET_OK;
}


char* RealTimeDenoised::CreateSession()
{
    char* Ret = RET_OK;
    try
    {
        env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "RealTimeDenoise");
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
            std::unique_ptr<OrtTensorRTProviderOptionsV2, decltype(api.ReleaseTensorRTProviderOptions)>
                rel_trt_options(tensorrt_options, api.ReleaseTensorRTProviderOptions);

            // 生成唯一的缓存标识
            //std::string cache_path = GenerateTRTCachePath();

            // 设置动态形状范围
            std::string input_name = inputNodeNames[0];
            std::string min_shapes = input_name + ":1x" +
                std::to_string(min_size) + "x" + std::to_string(min_size) + "x" + std::to_string(input_channels);  // "1x128x128x3"
            std::string max_shapes = input_name + ":" + std::to_string(max_batchsize) + "x" +
                std::to_string(max_size) + "x" + std::to_string(max_size) + "x" + std::to_string(input_channels);  // "8x2048x2048x3"
            std::string opt_shapes = input_name + ":" + std::to_string(max_batchsize) + "x" +
                std::to_string(opt_size) + "x" + std::to_string(opt_size) + "x" + std::to_string(input_channels);  // "8x512x512x3"

            // 配置TensorRT参数
            std::vector<const char*> keys = {
                "device_id",
                "trt_fp16_enable",
                "trt_int8_enable",
                "trt_engine_cache_enable",
                "trt_engine_cache_path",
                "trt_builder_optimization_level",
                "trt_profile_min_shapes",
                "trt_profile_max_shapes",
                "trt_profile_opt_shapes",
            };

            std::vector<std::string> str_values = {
                "0",           // device_id
                "1",           // trt_fp16_enable
                "0",           // trt_int8_enable
                "1",           // trt_engine_cache_enable
                "C:/trt_engine_cache_path",  // 缓存路径
                //cache_path.c_str(), // 使用唯一缓存路径
                "3",           // 优化级别: 3 (最高)
                min_shapes,  // 最小形状
                max_shapes,  // 最大形状
                opt_shapes,  // 最优形状
            };

            std::vector<const char*> values;
            for (const auto& val : str_values) {
                values.push_back(val.c_str());
            }

            api.UpdateTensorRTProviderOptions(rel_trt_options.get(),
                keys.data(), values.data(), keys.size());
            api.SessionOptionsAppendExecutionProvider_TensorRT_V2(
                static_cast<OrtSessionOptions*>(sessionOption), rel_trt_options.get());
        }

        sessionOption.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        sessionOption.SetIntraOpNumThreads(intraOpNumThreads);
        sessionOption.SetLogSeverityLevel(logSeverityLevel);

        session = new Ort::Session(env, modelPath, sessionOption);

        options = Ort::RunOptions{ nullptr };

        return RET_OK;

    }
    catch (const std::exception& e)
    {
        const char* str1 = "[ONNX RealTimeDenoise]:";
        const char* str2 = e.what();
        std::string result = std::string(str1) + std::string(str2);
        //char* merged = new char[result.length() + 1];
        //strcpy_s(merged, sizeof(merged), result.c_str());
        //std::cout << result << std::endl;
        //delete[] merged;
        char output[] = "[ONNX RealTimeDenoise]: Create session failed.";
        Ret = output;
        return Ret;
    }
}


const char* RealTimeDenoised::RunSession(std::vector<cv::Mat>& iImgs, std::vector<cv::Mat>& outputImgs, int batchSize)
{
    if (batchSize != iImgs.size()) {
        return "ERROR: Batch size is wrong!";
    }

#ifdef benchmark
    clock_t starttime_1 = clock();
#endif // benchmark

    char* Ret = RET_OK;
    std::vector<cv::Mat> processedImgs;
    PreProcess(iImgs, imgSize, processedImgs);

#ifdef benchmark
    clock_t starttime_2 = clock();
#endif // benchmark

    float* blob = new float[batchSize * processedImgs[0].total() * 3];
    BlobFromImage(processedImgs, blob);

#ifdef benchmark
    clock_t starttime_3 = clock();
#endif // benchmark

    //// opencv blob实现
    //cv::Mat iblob = cv::dnn::blobFromImages(processedImgs, 1.0 / 127.5 - 1.0, cv::Size(), cv::Scalar(), true, false, CV_32F);
    //std::memcpy(blob, iblob.data, iblob.total() * iblob.elemSize());

#ifdef benchmark
    clock_t starttime_4 = clock();
#endif // benchmark
    std::vector<int64_t> inputNodeDims = { imgSize.at(0), imgSize.at(1), imgSize.at(2), 3 };
    TensorProcess(iImgs, blob, inputNodeDims, outputImgs);

#ifdef benchmark
    clock_t endtime = clock();
    double pre_process_time = (double)(starttime_2 - starttime_1) / CLOCKS_PER_SEC * 1000;
    double blob_time = (double)(starttime_3 - starttime_2) / CLOCKS_PER_SEC * 1000;
    double blob_opencv_time = (double)(starttime_4 - starttime_3) / CLOCKS_PER_SEC * 1000;
    double inference_time = (double)(endtime - starttime_4) / CLOCKS_PER_SEC * 1000;
    std::cout << "RealTimeDenoising: " << pre_process_time << "ms pre-process, " << blob_time << "ms blob, " << blob_opencv_time << "ms opencv blob, " << inference_time << "ms inference." << std::endl;
#endif // benchmark

    return Ret;
}

void RealTimeDenoised::SafeShutdown()
{
    m_IsRunning.store(false, std::memory_order_release);

    // 给ONNX运行时一个短暂的清理机会
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}


char* RealTimeDenoised::PreProcess(std::vector<cv::Mat>& iImgs, std::vector<int>& ImgSize, std::vector<cv::Mat>& oImgs)
{
    char* Ret = RET_OK;
    cv::Mat oImg;
    for (int i = 0; i < iImgs.size(); i++)
    {
        int pad_width, pad_height;
        if (iImgs[i].cols % 128 == 0) pad_width = 0;
        else pad_width = 128 - iImgs[i].cols % 128;
        if (iImgs[i].rows % 128 == 0) pad_height = 0;
        else pad_height = 128 - iImgs[i].rows % 128;
        cv::copyMakeBorder(iImgs[i], oImg, 0, pad_height, 0, pad_width, cv::BORDER_CONSTANT, 0);
        if (oImg.channels() == 1) cv::cvtColor(oImg, oImg, cv::COLOR_GRAY2BGR);
        oImgs.push_back(oImg.clone());
    }
    ImgSize = { int(iImgs.size()), oImgs[0].rows, oImgs[0].cols };

    return Ret;
}


template<typename N>

char* RealTimeDenoised::TensorProcess(std::vector<cv::Mat>& iImgs, N& blob, std::vector<int64_t>& inputNodeDims,
    std::vector<cv::Mat>& outputImgs)
{

#ifdef benchmark
    clock_t starttime_1 = clock();
#endif // benchmark
    Ort::Value inputTensor = Ort::Value::CreateTensor<typename std::remove_pointer<N>::type>(
        Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, imgSize.at(0) * imgSize.at(1) * imgSize.at(2) * 3,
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
    std::vector<int64_t> outputNodeDims = tensor_info.GetShape(); // (b, h, w, c)
    auto output = outputTensor.front().GetTensorMutableData<typename std::remove_pointer<N>::type>();
    delete[] blob;

#ifdef benchmark
    clock_t starttime_4 = clock();
#endif // benchmark

    int batchsize = outputNodeDims[0];
    int height = outputNodeDims[1];
    int width = outputNodeDims[2];
    int channels = outputNodeDims[3];
    cv::Mat prediction = cv::Mat::zeros(height, width, CV_8UC3);

    /*cv::Mat prediction;
    prediction = cv::Mat(imgSize.at(0), imgSize.at(1), imgSize.at(2), CV_32FC3)*/

    for (int b = 0; b < batchsize; ++b) {
        for (int i = 0; i < height; ++i) {
            for (int j = 0; j < width; ++j) {
                for (int c = 0; c < channels; c++) {
                    prediction.at<cv::Vec3b>(i, j)[c] = static_cast<uint8_t>(((float)*output + 1) * 127.5);
                    //prediction.at<cv::Vec3b>(i, j) = static_cast<uint8_t>(((float)*output + 1) * 127.5);
                    output += 1;
                }
            }
        }
        cv::Mat prediction_crop = prediction(cv::Rect(0, 0, iImgs[b].cols, iImgs[b].rows));
        //
        //  outputImgs.push_back(prediction.clone());
        outputImgs.push_back(prediction_crop.clone());
    }
#ifdef benchmark
    clock_t endtime = clock();
    double cpu2gpu_time = (double)(starttime_2 - starttime_1) / CLOCKS_PER_SEC * 1000;
    double run_time = (double)(starttime_3 - starttime_2) / CLOCKS_PER_SEC * 1000;
    double gpu2cpu_time = (double)(starttime_4 - starttime_3) / CLOCKS_PER_SEC * 1000;
    double postprocess_time = (double)(endtime - starttime_4) / CLOCKS_PER_SEC * 1000;
    std::cout << ">>>Inference: " << cpu2gpu_time << "ms cpu2gpu_time, " << run_time << "ms Run_time, " << gpu2cpu_time << "ms gpu2cpu_time, " << postprocess_time << "ms postprocess_time." << std::endl;
#endif // benchmark

    return RET_OK;
}

char* RealTimeDenoised::WarmUpSession()
{
    cv::Mat iImg = cv::Mat(cv::Size(imgSize.at(1), imgSize.at(2)), CV_8UC3);
    std::vector<cv::Mat> iImgs;
    iImgs.push_back(iImg);

    std::vector<cv::Mat> processedImgs;
    PreProcess(iImgs, imgSize, processedImgs);

    float* blob = new float[1 * processedImgs[0].total() * 3];
    BlobFromImage(processedImgs, blob);
    std::vector<int64_t> input_node_dims = { 1, imgSize.at(1), imgSize.at(2), 3 };
    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, 3 * imgSize.at(1) * imgSize.at(2),
        input_node_dims.data(), input_node_dims.size());
    auto output_tensors = session->Run(options, inputNodeNames.data(), &input_tensor, 1, outputNodeNames.data(),
        outputNodeNames.size());
    delete[] blob;

    std::cout << "[DenoiseONNX]: " << "Cuda warm-up " << std::endl;

    return RET_OK;
}