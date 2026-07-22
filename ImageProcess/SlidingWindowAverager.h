#ifndef SLIDINGWINDOWAVERAGER_H
#define SLIDINGWINDOWAVERAGER_H

#ifdef _WINDLL
#define __SlidingWindowAverager_DLL_EXPORTS__  __declspec(dllexport) 
#else
#define __SlidingWindowAverager_DLL_EXPORTS__ __declspec(dllimport) 
#endif


#include "opencv2/opencv.hpp"
#include <vector>
#include <deque>
#include <mutex>

/**
 * @class SlidingWindowAverager
 * @brief 针对8位灰度图的滑动窗口平均去噪（OpenMP并行优化版）
 *
 * 使用OpenMP进行并行计算，大幅提高处理速度
 * 专门优化处理CV_8UC1类型的灰度图像
 */
class __SlidingWindowAverager_DLL_EXPORTS__ SlidingWindowAverager {
public:
    /**
     * @brief 构造函数
     * @param n 滑动窗口大小
     * @param numThreads OpenMP线程数（0=自动）
     */
    explicit SlidingWindowAverager(int n = 5, int numThreads = 0);

    /**
     * @brief 析构函数
     */
    ~SlidingWindowAverager();

    /**
     * @brief 配置滑动窗口参数
     * @param n 窗口大小
     * @return 配置是否成功
     */
    bool configure(int n);

    /**
     * @brief 处理单张灰度图
     * @param img 输入灰度图（CV_8UC1）
     * @return 平均后的灰度图
     */
    cv::Mat processImage(const cv::Mat& img);

    /**
     * @brief 批量处理灰度图序列（并行优化）
     * @param images 灰度图序列
     * @return 平均后的灰度图序列
     */
    std::vector<cv::Mat> processImageSequence(const std::vector<cv::Mat>& images);

    /**
     * @brief 批量处理并原地输出（避免额外拷贝）
     * @param images 输入图片序列
     * @param outputs 输出结果序列
     */
    void processImageSequenceInplace(const std::vector<cv::Mat>& images,
        std::vector<cv::Mat>& outputs);

    /**
     * @brief 设置OpenMP线程数
     * @param numThreads 线程数（0=自动，-1=不并行）
     */
    void setNumThreads(int numThreads);

    /**
     * @brief 获取当前窗口大小
     */
    int getWindowSize() const;

    /**
     * @brief 获取已处理的图片数量
     */
    int getProcessedCount() const;

    /**
     * @brief 获取可输出的图片数量
     */
    int getOutputCount() const;

    /**
     * @brief 重置所有状态
     */
    void reset();

    /**
     * @brief 获取性能统计信息
     */
    struct PerformanceStats {
        double avgProcessTime;    // 平均处理时间(ms)
        double totalProcessTime;  // 总处理时间(ms)
        int totalFrames;          // 总处理帧数
    };

    PerformanceStats getStats() const;

private:
    int windowSize;               ///< 滑动窗口大小
    int processedCount;           ///< 已处理的图片数量
    cv::Size imgSize;             ///< 图片尺寸
    int numThreads;               ///< OpenMP线程数

    cv::Mat prevSum;              ///< 前一个窗口的累积和
    cv::Mat prevAvg;              ///< 前一个窗口的平均值
    std::deque<cv::Mat> history;  ///< 历史图片队列

    // 性能统计
    mutable std::mutex statsMutex;
    double totalProcessTime;
    int totalFrames;

    /**
     * @brief 验证输入图片
     */
    bool validateImage(const cv::Mat& img) const;

    /**
     * @brief 初始化处理状态
     */
    void initialize(const cv::Mat& img);

    /**
     * @brief 核心处理函数
     */
    cv::Mat processSingleImage(const cv::Mat& img);

    /**
     * @brief 并行处理多个图片
     */
    cv::Mat processParallel(const cv::Mat& img);

    /**
     * @brief 更新性能统计
     */
    void updateStats(double processTime);

    /**
     * @brief OpenMP并行处理函数
     */
    static void parallelProcess(const cv::Mat& newImg,
        const cv::Mat& oldImg,
        const cv::Mat& prevAvg,
        cv::Mat& result,
        int windowSize,
        int numThreads);

    /**
     * @brief 向量化处理函数
     */
    static void vectorizedProcess(const cv::Mat& newImg,
        const cv::Mat& oldImg,
        const cv::Mat& prevAvg,
        cv::Mat& result,
        int windowSize);

    // 禁用拷贝
    SlidingWindowAverager(const SlidingWindowAverager&) = delete;
    SlidingWindowAverager& operator=(const SlidingWindowAverager&) = delete;
};

#endif // SLIDINGWINDOWAVERAGER_H