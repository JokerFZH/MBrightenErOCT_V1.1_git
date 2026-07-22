#include "SlidingWindowAverager.h"
#include <iostream>
#include <stdexcept>
#include <chrono>

// OpenMP头文件
#ifdef _OPENMP
#include <omp.h>
#endif

SlidingWindowAverager::SlidingWindowAverager(int n, int threads)
    : windowSize(n), processedCount(0), numThreads(threads),
    totalProcessTime(0.0), totalFrames(0) {

    if (n <= 0) {
        throw std::invalid_argument("窗口大小必须大于0");
    }

    // 设置OpenMP线程数
    if (numThreads > 0) {
#ifdef _OPENMP
        omp_set_num_threads(numThreads);
        std::cout << "OpenMP已启用，线程数: " << numThreads << std::endl;
#else
        std::cout << "警告：OpenMP未启用，编译时请添加-fopenmp" << std::endl;
#endif
    }
    else if (numThreads == 0) {
#ifdef _OPENMP
        // 使用默认线程数
        std::cout << "OpenMP已启用，使用默认线程数" << std::endl;
#endif
    }
}

SlidingWindowAverager::~SlidingWindowAverager() {
    // 输出性能统计
    if (totalFrames > 0) {
        std::cout << "\n性能统计:" << std::endl;
        std::cout << "总处理帧数: " << totalFrames << std::endl;
        std::cout << "总处理时间: " << totalProcessTime << " ms" << std::endl;
        std::cout << "平均每帧: " << totalProcessTime / totalFrames << " ms" << std::endl;
        std::cout << "帧率: " << 1000.0 / (totalProcessTime / totalFrames) << " FPS" << std::endl;
    }
}

bool SlidingWindowAverager::configure(int n) {
    if (n <= 0) {
        std::cerr << "错误：窗口大小必须大于0" << std::endl;
        return false;
    }

    windowSize = n;
    reset();
    return true;
}

cv::Mat SlidingWindowAverager::processImage(const cv::Mat& img) {
    auto start = std::chrono::high_resolution_clock::now();

    cv::Mat result = processSingleImage(img);

    auto end = std::chrono::high_resolution_clock::now();
    double duration = std::chrono::duration<double, std::milli>(end - start).count();

    updateStats(duration);
    return result;
}

cv::Mat SlidingWindowAverager::processSingleImage(const cv::Mat& img) {
    // 验证输入图片
    if (img.empty()) {
        return cv::Mat();
    }

    if (img.channels() != 1 || img.type() != CV_8UC1) {
        std::cerr << "错误：只支持CV_8UC1类型的灰度图" << std::endl;
        return cv::Mat();
    }

    // 初始化
    if (processedCount == 0) {
        initialize(img);
    }
    else if (!validateImage(img)) {
        return cv::Mat();
    }

    cv::Mat result;

    if (processedCount < windowSize - 1) {
        // 阶段1：累积前 n-1 张图片
        cv::add(prevSum, img, prevSum, cv::noArray(), CV_32S);
        history.push_back(img.clone());
        processedCount++;
        return cv::Mat();
    }
    else if (processedCount == windowSize - 1) {
        // 阶段2：计算第一个完整窗口
        cv::add(prevSum, img, prevSum, cv::noArray(), CV_32S);
        history.push_back(img.clone());

        // 计算平均值
        prevSum.convertTo(result, CV_8U, 1.0 / windowSize);
        result.copyTo(prevAvg);
        processedCount++;
    }
    else {
        // 阶段3：滚动更新
        if (numThreads != -1) {
            // 使用OpenMP并行处理
            result = processParallel(img);
        }
        else {
            // 串行处理
            result.create(img.size(), CV_8U);

            const uchar* newPtr = img.ptr<uchar>();
            const uchar* oldPtr = history.front().ptr<uchar>();
            const uchar* prevPtr = prevAvg.ptr<uchar>();
            uchar* resPtr = result.ptr<uchar>();

            int totalPixels = img.rows * img.cols;

            // 手动循环展开优化
            for (int i = 0; i < totalPixels; i += 4) {
                int limit = std::min(i + 4, totalPixels);
                for (int j = i; j < limit; j++) {
                    int diff = static_cast<int>(newPtr[j]) - static_cast<int>(oldPtr[j]);
                    int newVal = static_cast<int>(prevPtr[j]) + diff / windowSize;

                    // 边界检查
                    if (newVal < 0) newVal = 0;
                    if (newVal > 255) newVal = 255;

                    resPtr[j] = static_cast<uchar>(newVal);
                }
            }
        }

        // 更新历史队列
        history.push_back(img.clone());
        if (history.size() > static_cast<size_t>(windowSize)) {
            history.pop_front();
        }

        // 更新平均值
        prevAvg = result.clone();
        processedCount++;
    }

    return result;
}

cv::Mat SlidingWindowAverager::processParallel(const cv::Mat& img) {
    cv::Mat result(img.size(), CV_8U);

    const cv::Mat& oldImg = history.front();

    // 获取指针
    const uchar* newPtr = img.ptr<uchar>();
    const uchar* oldPtr = oldImg.ptr<uchar>();
    const uchar* prevPtr = prevAvg.ptr<uchar>();
    uchar* resPtr = result.ptr<uchar>();

    int totalPixels = img.rows * img.cols;
    int windowSizeLocal = windowSize;

#ifdef _OPENMP
    // OpenMP并行计算
#pragma omp parallel for schedule(static)
    for (int i = 0; i < totalPixels; i++) {
        int diff = static_cast<int>(newPtr[i]) - static_cast<int>(oldPtr[i]);
        int newVal = static_cast<int>(prevPtr[i]) + diff / windowSizeLocal;

        // 边界检查和饱和运算
        if (newVal < 0) {
            resPtr[i] = 0;
        }
        else if (newVal > 255) {
            resPtr[i] = 255;
        }
        else {
            resPtr[i] = static_cast<uchar>(newVal);
        }
    }
#else
    // 如果没有OpenMP，使用普通循环
    for (int i = 0; i < totalPixels; i++) {
        int diff = static_cast<int>(newPtr[i]) - static_cast<int>(oldPtr[i]);
        int newVal = static_cast<int>(prevPtr[i]) + diff / windowSizeLocal;

        if (newVal < 0) {
            resPtr[i] = 0;
        }
        else if (newVal > 255) {
            resPtr[i] = 255;
        }
        else {
            resPtr[i] = static_cast<uchar>(newVal);
        }
    }
#endif

    return result;
}

std::vector<cv::Mat> SlidingWindowAverager::processImageSequence(
    const std::vector<cv::Mat>& images) {

    std::vector<cv::Mat> results;
    results.reserve(images.size() - windowSize + 1);

    auto totalStart = std::chrono::high_resolution_clock::now();

    // 批量处理
    for (const auto& img : images) {
        cv::Mat smoothed = processSingleImage(img);
        if (!smoothed.empty()) {
            results.push_back(smoothed);
        }
    }

    auto totalEnd = std::chrono::high_resolution_clock::now();
    double totalTime = std::chrono::duration<double, std::milli>(totalEnd - totalStart).count();

    std::cout << "批量处理完成: " << results.size() << " 张图片, 用时: "
        << totalTime << " ms, 平均: "
        << totalTime / images.size() << " ms/张" << std::endl;

    return results;
}

void SlidingWindowAverager::processImageSequenceInplace(
    const std::vector<cv::Mat>& images, std::vector<cv::Mat>& outputs) {

    outputs.clear();
    outputs.reserve(images.size() - windowSize + 1);

    reset();

#ifdef _OPENMP
    // 如果图片数量足够大，可以并行处理每个窗口
    if (images.size() >= windowSize * 4) {  // 启发式阈值
        int outputCount = images.size() - windowSize + 1;
        outputs.resize(outputCount);

#pragma omp parallel for
        for (int i = 0; i < outputCount; i++) {
            // 计算第i个窗口的平均值
            cv::Mat sum = cv::Mat::zeros(images[0].size(), CV_32S);
            for (int j = 0; j < windowSize; j++) {
                cv::Mat temp;
                images[i + j].convertTo(temp, CV_32S);
                sum += temp;
            }

            cv::Mat avg;
            sum.convertTo(avg, CV_8U, 1.0 / windowSize);
            outputs[i] = avg;
        }
    }
    else {
        // 小批量串行处理
#endif
        for (const auto& img : images) {
            cv::Mat smoothed = processSingleImage(img);
            if (!smoothed.empty()) {
                outputs.push_back(smoothed);
            }
        }
#ifdef _OPENMP
    }
#endif
}

void SlidingWindowAverager::setNumThreads(int threads) {
    numThreads = threads;
#ifdef _OPENMP
    if (threads > 0) {
        omp_set_num_threads(threads);
    }
#endif
}

int SlidingWindowAverager::getWindowSize() const {
    return windowSize;
}

int SlidingWindowAverager::getProcessedCount() const {
    return processedCount;
}

int SlidingWindowAverager::getOutputCount() const {
    if (processedCount >= windowSize) {
        return processedCount - windowSize + 1;
    }
    return 0;
}

void SlidingWindowAverager::reset() {
    processedCount = 0;
    prevSum.release();
    prevAvg.release();
    history.clear();
    imgSize = cv::Size(0, 0);

    {
        std::lock_guard<std::mutex> lock(statsMutex);
        totalProcessTime = 0.0;
        totalFrames = 0;
    }
}

bool SlidingWindowAverager::validateImage(const cv::Mat& img) const {
    if (img.size() != imgSize) {
        std::cerr << "图片尺寸不匹配" << std::endl;
        return false;
    }

    if (img.type() != CV_8UC1) {
        std::cerr << "图片类型必须为CV_8UC1" << std::endl;
        return false;
    }

    return true;
}

void SlidingWindowAverager::initialize(const cv::Mat& img) {
    imgSize = img.size();
    prevSum = cv::Mat::zeros(imgSize, CV_32S);  // 使用32位整数避免溢出
    history.clear();
}

SlidingWindowAverager::PerformanceStats SlidingWindowAverager::getStats() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    PerformanceStats stats;
    stats.totalProcessTime = totalProcessTime;
    stats.totalFrames = totalFrames;
    stats.avgProcessTime = (totalFrames > 0) ? totalProcessTime / totalFrames : 0.0;
    return stats;
}

void SlidingWindowAverager::updateStats(double processTime) {
    std::lock_guard<std::mutex> lock(statsMutex);
    totalProcessTime += processTime;
    totalFrames++;
}