#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <vector>
#include "../Common/Pubh/CfgPara.h"
#include "DetectONH.h"

//struct Output {
//    int id;//结果类别id
//    float confidence;//结果置信度
//    cv::Rect rect;//矩形框
//};

static std::vector<cv::Vec3b> COLORS = {
		cv::Vec3b(0, 255, 255),
		cv::Vec3b(255, 0, 0),
		cv::Vec3b(0, 255, 0),
		cv::Vec3b(0, 0, 255),
		cv::Vec3b(255, 255, 0),
		cv::Vec3b(255, 0, 255),
};


class ProcessOCTA {
public:
    // 构造
    ProcessOCTA() {
        m_cfg = CfgPara::GetInstance();
        //m_detectONH = new DetectONH();
        m_detectONH = std::make_unique<DetectONH>();
    }
    // 析构
    ~ProcessOCTA() {
        //if (m_detectONH) {
        //    delete m_detectONH;
        //    m_detectONH = NULL;
        //}
    }
    CfgPara* m_cfg ;
    std::unique_ptr<DetectONH> m_detectONH;
    // 获取配准对齐后的octa投影
    int get_OCTA_Projection( std::vector<cv::Mat>& oct_input,  std::vector<cv::Mat>& octa_input, unsigned long long width, unsigned long long height, unsigned long long depth, cv::Rect rect, int stepIndex, std::string saveFilePath, bool isAlign);
    int get_OCTA_Projection(unsigned char * oct_input, unsigned char* octa_input, unsigned long long width, unsigned long long height, unsigned long long depth, int stepIndex,std::string saveFilePath, bool isAlign);

    // 对齐两张图像，返回拼接后的图像
    int stitchImages(std::string images_dir_path, std::vector<int> ids);
    bool ProcessOCTA::ExecuteCommandSilent(const std::string& cmd);
    void get_AcqStepTotal(int total, int index);

private:
    void resizeImg(const std::vector<cv::Mat>& input, std::vector<cv::Mat>& output, int sampling_interval);

    // 相位相关计算偏移
    cv::Point2d calculateShift(const cv::Mat& img1, const cv::Mat& img2);

    // 对齐相邻图像
    cv::Point2d alignImage(cv::Mat& moving_img, const cv::Mat& fixed_img);

	// 线性插值
    std::vector<double> linearInterpolation(const std::vector<double>& input, int sampling_interval);

	// 按照插值后的偏移量对齐图像序列
    int alignImageSequence_phase(const std::vector<cv::Mat>& volume_img, int sampling_interval, std::vector<double>& offset_x_inter, std::vector<double>& offset_y_inter);

    // 直接生成enface用于ONH检测
    cv::Mat generateVolumeProjection(const std::vector<cv::Mat>& volume);

    // 自适应调整对比度; method: 0 线性拉伸，1 直方图均衡化，2 CLAHE
    int adjustContrast(const cv::Mat& projection, cv::Mat& adjustProjection, int projection_height, int projection_width, int method);

    // 每张slice生成一行投影
    int generateProjectionRow(cv::Mat& slice, cv::Mat& projection_oct, int RowIndex, int projection_height, int projection_width);

    // 按照分层，每张slice生成一行投影
    int generateLayerProjectionRow(cv::Mat& slice, cv::Mat& projection_oct, int RowIndex, int projection_height, int projection_width,
        std::vector<std::vector<int>> layerSurface, int start_layer_idx, int end_layer_idx, int method);

    // 将分层线数据以二进制文件保存到文件夹
    void WriteLayerSegDataToFiles(const std::vector<std::vector<std::vector<int>>> layerData, const std::string& filename);

    private:
        int index_Lay = 0;

        int acq_step_total = 1;

        int acq_step_index = 1;

        std::vector<std::pair<int, std::vector<std::vector<std::vector<int>>>>> m_LayerDataChunks;
};