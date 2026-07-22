#include "HopeNetPose.h"
#include <algorithm>
#include "SemMgr.h"

HopeNetPose::HopeNetPose() : env(ORT_LOGGING_LEVEL_WARNING, "HopeNet") {
    // 初始化索引张量，对应Python代码中的idx_tensor = torch.arange(66)
    for (int i = 0; i < 66; ++i) {
        idxTensor.push_back(static_cast<float>(i));
    }
    CreateSession();
}

HopeNetPose::~HopeNetPose() {
    //if (session != nullptr) {
    //    delete session;
    //}
}


cv::Mat HopeNetPose::draw_axis(cv::Mat& img, float yaw, float pitch, float roll, 
    int tdx, int tdy, int size, const cv::Rect& faceRect, float confidence, bool showText) {

    // 将角度转换为弧度
    float pitch_rad = pitch * M_PI / 180.0f;
    float yaw_rad = -(yaw * M_PI / 180.0f);  // 注意：yaw取负值
    float roll_rad = roll * M_PI / 180.0f;

    // 确定轴心点位置
    if (tdx == -1 || tdy == -1) {
        if (faceRect.width > 0 && faceRect.height > 0) {
            // 使用人脸框中心
            tdx = faceRect.x + faceRect.width / 2;
            tdy = faceRect.y + faceRect.height / 2;
        }
        else {
            // 使用图像中心
            tdx = img.cols / 2;
            tdy = img.rows / 2;
        }
    }

    // X轴（红色）- 指向右侧
    float x1 = size * (std::cos(yaw_rad) * std::cos(roll_rad)) + tdx;
    float y1 = size * (std::cos(pitch_rad) * std::sin(roll_rad) +
        std::cos(roll_rad) * std::sin(pitch_rad) * std::sin(yaw_rad)) + tdy;

    // Y轴（绿色）- 指向下方
    float x2 = size * (-std::cos(yaw_rad) * std::sin(roll_rad)) + tdx;
    float y2 = size * (std::cos(pitch_rad) * std::cos(roll_rad) -
        std::sin(pitch_rad) * std::sin(yaw_rad) * std::sin(roll_rad)) + tdy;

    // Z轴（蓝色）- 指向屏幕外
    float x3 = size * (std::sin(yaw_rad)) + tdx;
    float y3 = size * (-std::cos(yaw_rad) * std::sin(pitch_rad)) + tdy;

    cv::Mat colorImg;
    cv::cvtColor(img, colorImg, cv::COLOR_GRAY2RGB);

    // 绘制坐标轴
    // X轴 - 红色，线宽3
    cv::line(colorImg,
        cv::Point(tdx, tdy),
        cv::Point(static_cast<int>(x1), static_cast<int>(y1)),
        cv::Scalar(0, 0, 255), 3);

    // Y轴 - 绿色，线宽3
    cv::line(colorImg,
        cv::Point(tdx, tdy),
        cv::Point(static_cast<int>(x2), static_cast<int>(y2)),
        cv::Scalar(0, 255, 0), 3);

    // Z轴 - 蓝色，线宽2
    cv::line(colorImg,
        cv::Point(tdx, tdy),
        cv::Point(static_cast<int>(x3), static_cast<int>(y3)),
        cv::Scalar(255, 0, 0), 2);

    // 绘制人脸框（如果提供）
    if (faceRect.width > 0 && faceRect.height > 0) {
        cv::rectangle(colorImg, faceRect, cv::Scalar(255, 255, 0), 2);  // 青色框
    }

    // 显示文本信息（如果启用）
    if (showText) {
        int fontFace = cv::FONT_HERSHEY_SIMPLEX;
        double fontScale = 0.6;
        int thickness = 2;
        int textY = 30;
        int textStep = 25;

        // 绘制置信度（如果提供且大于0）
        if (confidence > 0) {
            std::string conf_str = "Conf: " + std::to_string(static_cast<int>(confidence * 100)) + "%";
            cv::putText(colorImg, conf_str, cv::Point(10, textY), fontFace, fontScale,
                cv::Scalar(0, 255, 255), thickness);  // 黄色
            textY += textStep;
        }

        // 绘制角度信息
        std::string yaw_str = "Yaw: " + std::to_string(static_cast<float>(yaw)) + "°";
        std::string pitch_str = "Pitch: " + std::to_string(static_cast<float>(pitch)) + "°";
        std::string roll_str = "Roll: " + std::to_string(static_cast<float>(roll)) + "°";

        cv::putText(colorImg, yaw_str, cv::Point(10, textY), fontFace, fontScale,
            cv::Scalar(0, 0, 255), thickness);  // 红色
        textY += textStep;

        cv::putText(colorImg, pitch_str, cv::Point(10, textY), fontFace, fontScale,
            cv::Scalar(0, 255, 0), thickness);  // 绿色
        textY += textStep;

        cv::putText(colorImg, roll_str, cv::Point(10, textY), fontFace, fontScale,
            cv::Scalar(255, 0, 0), thickness);  // 蓝色
    }

    return colorImg;
}


char* HopeNetPose::CreateSession() {
    char* Ret = RET_OK;

    try {

        Ort::SessionOptions sessionOption;
        if (cudaEnable) {
            OrtCUDAProviderOptions cudaOption;
            cudaOption.device_id = 0;
            sessionOption.AppendExecutionProvider_CUDA(cudaOption);
        }

        sessionOption.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        sessionOption.SetIntraOpNumThreads(intraOpNumThreads);
        sessionOption.SetLogSeverityLevel(logSeverityLevel);

        //session = new Ort::Session(env, modelPath, sessionOption);
        session = std::make_unique<Ort::Session>(env, modelPath, sessionOption);
        options = Ort::RunOptions{ nullptr };
        WarmUpSession();

        return RET_OK;
    }
    catch (const std::exception& e) {
        const char* str1 = "[HopeNet]: Create session failed: ";
        const char* str2 = e.what();
        std::string result = std::string(str1) + std::string(str2);
        std::cout << result << std::endl;
        char output[] = "[HopeNet]: Create session failed.";
        Ret = output;
        return Ret;
    }
}

char* HopeNetPose::PreProcess(cv::Mat& iImg, cv::Mat& oImg) {
    char* Ret = RET_OK;
    try {
        cv::Mat resizedImg;
        cv::resize(iImg, resizedImg, cv::Size(inputSize, inputSize));

        if (iImg.channels() == 3)
        {
            oImg = resizedImg.clone();
            cv::cvtColor(oImg, oImg, cv::COLOR_BGR2RGB);
        }
        else
        {
            cv::cvtColor(resizedImg, oImg, cv::COLOR_GRAY2RGB);
        }

        // 归一化到 [0, 1]
        oImg.convertTo(oImg, CV_32F, 1.0 / 255.0);

        // HopeNet通常使用ImageNet的均值和标准差进行归一化
        cv::Scalar mean(0.485, 0.456, 0.406);
        cv::Scalar std(0.229, 0.224, 0.225);
        oImg = (oImg - mean) / std;

        return Ret;
    }
    catch (const std::exception& e) {
        const char* str1 = "[HopeNet]: Preprocess failed: ";
        const char* str2 = e.what();
        std::string result = std::string(str1) + std::string(str2);
        std::cout << result << std::endl;
        char output[] = "[HopeNet]: Preprocess failed.";
        Ret = output;
        return Ret;
    }
}

char* HopeNetPose::RunSession(cv::Mat& iImg, const std::vector<cv::Rect>& detections, std::vector<PoseOutput>& oResult) {
    oResult.clear();
    faceDetections = detections;

    if (faceDetections.empty()) {
        return (char*)"[HopeNet]: No face detections available";
    }

    char* Ret = RET_OK;

    for (size_t idx = 0; idx < faceDetections.size(); ++idx) {
        cv::Rect det = faceDetections[idx];

        int x_min = det.x;
        int y_min = det.y;
        int x_max = det.x + det.width;
        int y_max = det.y + det.height;

        // 扩展边界框
        int bbox_width = x_max - x_min;
        int bbox_height = y_max - y_min;

        x_min -= 2 * bbox_width / 4;
        x_max += 2 * bbox_width / 4;
        y_min -= 3 * bbox_height / 4;
        y_max += bbox_height / 4;

#define max(a,b)            (((a) > (b)) ? (a) : (b))
#define min(a,b)            (((a) < (b)) ? (a) : (b))
        // 边界检查
        x_min = max(x_min, 0);
        y_min = max(y_min, 0);
        x_max = min(iImg.cols, x_max);
        y_max = min(iImg.rows, y_max);

        // 裁剪人脸区域
        cv::Rect expandedRect(x_min, y_min, x_max - x_min, y_max - y_min);
        if (expandedRect.width <= 0 || expandedRect.height <= 0) {
            continue;
        }

        cv::Mat faceImg = iImg(expandedRect).clone();

        // 预处理
        cv::Mat processedImg;
        Ret = PreProcess(faceImg, processedImg);
        /*if (Ret != RET_OK) {
            continue;
        }*/

        // 张量处理
        if (cudaEnable) {
#ifdef USE_CUDA
            TensorProcess<half>(processedImg, oResult);
#else
            TensorProcess<float>(processedImg, oResult);
#endif
        }
        else {
            TensorProcess<float>(processedImg, oResult);
        }

        // 添加人脸区域信息到结果
        if (!oResult.empty()) {
            oResult.back().faceRect = expandedRect;
            //oResult.back().confidence = conf;
        }
    }

    return Ret;
}

template<typename T>
char* HopeNetPose::TensorProcess(cv::Mat& iImg, std::vector<PoseOutput>& oResult) {
    char* Ret = RET_OK;
    try {
        //std::lock_guard<std::mutex> lock(SemMgr::GetGloalSem());

        // 准备输入张量
        std::vector<int64_t> inputShape = { 1, 3, inputSize, inputSize };
        size_t inputTensorSize = 3 * inputSize * inputSize;

        std::vector<T> inputTensorValues(inputTensorSize);

        // 将OpenCV Mat数据复制到张量中
        cv::Mat channels[3];
        cv::split(iImg, channels);

        for (int c = 0; c < 3; ++c) {
            for (int h = 0; h < inputSize; ++h) {
                for (int w = 0; w < inputSize; ++w) {
                    inputTensorValues[c * inputSize * inputSize + h * inputSize + w] =
                        static_cast<T>(channels[c].at<float>(h, w));
                }
            }
        }

        Ort::MemoryInfo memoryInfo = Ort::MemoryInfo::CreateCpu(
            OrtDeviceAllocator, OrtMemTypeCPU);

        Ort::Value inputTensor = Ort::Value::CreateTensor<T>(
            memoryInfo, inputTensorValues.data(), inputTensorSize,
            inputShape.data(), inputShape.size());

        // 运行推理
        auto outputTensors = session->Run(options, inputNodeNames.data(),
            &inputTensor, 1, outputNodeNames.data(),
            outputNodeNames.size());

        // 后处理 - 对应Python代码中的softmax和角度计算
        PoseOutput result;

        // 假设输出顺序为: yaw, pitch, roll
        if (outputTensors.size() >= 3) {
            // 获取输出张量数据
            auto yawTensor = outputTensors[0].GetTensorData<T>();
            auto pitchTensor = outputTensors[1].GetTensorData<T>();
            auto rollTensor = outputTensors[2].GetTensorData<T>();

            // 计算softmax
            std::vector<float> yawSoftmax(66), pitchSoftmax(66), rollSoftmax(66);

            // 首先计算指数和
            float yawExpSum = 0, pitchExpSum = 0, rollExpSum = 0;
            for (int i = 0; i < 66; ++i) {
                yawExpSum += exp(static_cast<float>(yawTensor[i]));
                pitchExpSum += exp(static_cast<float>(pitchTensor[i]));
                rollExpSum += exp(static_cast<float>(rollTensor[i]));
            }

            // 计算softmax概率
            for (int i = 0; i < 66; ++i) {
                yawSoftmax[i] = exp(static_cast<float>(yawTensor[i])) / yawExpSum;
                pitchSoftmax[i] = exp(static_cast<float>(pitchTensor[i])) / pitchExpSum;
                rollSoftmax[i] = exp(static_cast<float>(rollTensor[i])) / rollExpSum;
            }

            // 计算角度（对应Python代码中的torch.sum(predicted * idx_tensor) * 3 - 99）
            result.yaw = 0;
            result.pitch = 0;
            result.roll = 0;

            for (int i = 0; i < 66; ++i) {
                result.yaw += yawSoftmax[i] * idxTensor[i];
                result.pitch += pitchSoftmax[i] * idxTensor[i];
                result.roll += rollSoftmax[i] * idxTensor[i];
            }

            result.yaw = result.yaw * 3 - 99;
            result.pitch = result.pitch * 3 - 99;
            result.roll = result.roll * 3 - 99;

            oResult.push_back(result);
        }

        return RET_OK;
    }
    catch (const std::exception& e) {
        const char* str1 = "[HopeNet]: Tensor process failed: ";
        const char* str2 = e.what();
        std::string result = std::string(str1) + std::string(str2);
        std::cout << result << std::endl;
        char output[] = "[HopeNet]: Tensor process failed.";
        Ret = output;
        return Ret;
    }
}

void HopeNetPose::WarmUpSession() {
    try {
        cv::Mat warmupImg = cv::Mat::zeros(inputSize, inputSize, CV_32FC3);
        std::vector<cv::Rect> faceDetections;
        std::vector<PoseOutput> warmupResult;
        RunSession(warmupImg, faceDetections, warmupResult);
    }
    catch (...) {
        // 忽略预热过程中的错误
    }
}

bool HopeNetPose::GetHeadPose(cv::Mat& iImg, const cv::Rect& detection, cv::Vec3d& pose)
{
    std::vector<cv::Rect> detections;
    std::vector<PoseOutput> angles;
    if (detection.empty()) {
        return false;
    }
    detections.clear();
    detections.push_back(detection);
    RunSession(iImg, detections, angles);
    if (angles.empty()) {
        return false;
    }
    pose[0] = angles.front().yaw;
    pose[1] = angles.front().pitch;
    pose[2] = angles.front().roll;


}