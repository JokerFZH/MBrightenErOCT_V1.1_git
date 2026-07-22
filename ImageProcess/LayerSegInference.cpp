#include "LayerSegInference.h"
#include <vector>
#include <algorithm>
#include <opencv2/opencv.hpp>
#include <numeric>
#include <fstream>
#include <filesystem>
#include <windows.h>
#include <direct.h>
#include <io.h>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
#include <log4cplus/tstring.h>
#include <log4cplus/helpers/stringhelper.h>

using namespace std;
using namespace log4cplus;
using namespace log4cplus::helpers;
static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));
#define min(a,b)            (((a) < (b)) ? (a) : (b))
#define max(a,b)            (((a) > (b)) ? (a) : (b))

//const int FILE_FLAG = 0x5AA1;
//const int FILE_VER = 0x0101;
//
///**
// * @brief 检查文件或目录是否存在
// * @param path 路径
// * @return 存在返回true，否则返回false
// */
//bool PathExists(const std::string& path) {
//    return _access(path.c_str(), 0) == 0;
//}
//
///**
// * @brief 检查是否为目录
// * @param path 路径
// * @return 是目录返回true，否则返回false
// */
//bool IsDirectory(const std::string& path) {
//    DWORD fileAttrib = GetFileAttributesA(path.c_str());
//    return (fileAttrib != INVALID_FILE_ATTRIBUTES && (fileAttrib & FILE_ATTRIBUTE_DIRECTORY));
//}
//
///**
// * @brief 创建目录
// * @param path 目录路径
// * @return 创建成功返回true，否则返回false
// */
//bool CreateSingleDirectory(const std::string& path) {
//    return _mkdir(path.c_str()) == 0;
//}
//
///**
// * @brief 创建多级目录
// * @param path 目录路径
// * @return 创建成功返回true，否则返回false
// */
//bool CreateDirectories(const std::string& path) {
//    if (path.empty()) {
//        return false;
//    }
//
//    // 检查是否已存在
//    if (PathExists(path) && IsDirectory(path)) {
//        return true;
//    }
//
//    // 创建目录
//    std::string temp = path;
//    std::string currentPath;
//
//    // 处理盘符
//    if (temp.size() >= 2 && temp[1] == ':') {
//        currentPath = temp.substr(0, 2);
//        temp = temp.substr(2);
//    }
//
//    // 逐个创建目录
//    while (!temp.empty()) {
//        // 去除开头的反斜杠
//        if (!temp.empty() && (temp[0] == '\\' || temp[0] == '/')) {
//            currentPath += "\\";
//            temp = temp.substr(1);
//        }
//
//        // 查找下一个分隔符
//        size_t pos = temp.find_first_of("\\/");
//        if (pos == std::string::npos) {
//            currentPath += temp;
//            temp.clear();
//        }
//        else {
//            currentPath += temp.substr(0, pos);
//            temp = temp.substr(pos);
//        }
//
//        // 创建当前目录
//        if (!currentPath.empty() && !PathExists(currentPath)) {
//            if (!CreateSingleDirectory(currentPath)) {
//                DWORD error = GetLastError();
//                std::cerr << "Error: Failed to create directory: " << currentPath
//                    << ", error code: " << error << std::endl;
//                return false;
//            }
//        }
//    }
//
//    return true;
//}
//
//std::string GetDirectoryFromPath(const std::string& filepath) {
//    // 找到最后一个路径分隔符
//    size_t pos1 = filepath.find_last_of('\\');
//    size_t pos2 = filepath.find_last_of('/');
//    size_t pos = (pos1 == std::string::npos) ? pos2 :
//        (pos2 == std::string::npos) ? pos1 :
//        (pos1 > pos2) ? pos1 : pos2;
//
//    if (pos == std::string::npos) {
//        return "";  // 没有目录部分
//    }
//
//    return filepath.substr(0, pos);
//}
///**
// * @brief 确保文件路径的目录存在
// * @param filepath 完整的文件路径
// * @return 成功返回true，失败返回false
// */
//bool EnsureDirectoryExists(const std::string& filepath) {
//    // 获取文件所在目录
//    std::string dir = GetDirectoryFromPath(filepath);
//
//    // 如果目录为空（当前目录），则直接返回成功
//    if (dir.empty()) {
//        return true;
//    }
//
//    // 创建目录
//    return CreateDirectories(dir);
//}
//
//bool LayerSegData::SaveLayerSegData(std::vector<std::vector<std::vector<int>>> layerData, std::string filename)
//{
//    // 1. 检查并创建目录
//    if (!EnsureDirectoryExists(filename)) {
//        std::cerr << "Error: Failed to create directory for file: " << filename << std::endl;
//        return false;
//    }
//
//    std::ofstream stream(filename, std::ios::binary);
//    if (!stream)
//        return false;
//
//    //文件数量
//    const uint16_t  fileNum = layerData.size();
//    const uint16_t  fileW = layerData[0][0].size();
//    const uint16_t  LineNum = 6;
//    //写入文件数量
//
//    //0x5aa5区分头，0x01区分大版本，0x01区分小版本
//    uint16_t fileHead[8] = { FILE_FLAG,FILE_VER,fileNum,fileW,LineNum,0,0,0};
//
//    stream.write(reinterpret_cast<const char*>(fileHead), sizeof(fileHead));
//
//    for (auto& layer : layerData)
//    {
//        for (auto& linePoints : layer)
//        {
//            const size_t PointsNum = linePoints.size();
//            //写入每条线的数据
//            stream.write(reinterpret_cast<const char*>(linePoints.data()), PointsNum * sizeof(int));
//        }
//    }
//    stream.close();
//    return true;
//}
//
//
//
//
///**
// * @brief 读取分层线数据（优化版，一次性读取整个B扫描）
// * @param path 文件路径
// * @param data 输出数据，每个cv::Mat对应一个B扫描，尺寸为6xfileW，数据类型为CV_32S
// * @return 读取成功返回true，否则返回false
// */
//bool LayerSegData::GetLayerSegData(std::string path, std::vector<cv::Mat>& data)
//{
//    std::ifstream file(path, std::ios::binary);
//    if (!file.is_open()) {
//        std::cerr << "Error: Cannot open file: " << path << std::endl;
//        return false;
//    }
//
//    // 1. 读取文件头
//    uint16_t fileHead[8];
//    file.read(reinterpret_cast<char*>(fileHead), sizeof(fileHead));
//
//    // 检查读取是否完整
//    if (file.gcount() != sizeof(fileHead)) {
//        std::cerr << "Error: Failed to read file header" << std::endl;
//        file.close();
//        return false;
//    }
//
//    // 2. 验证文件标识和版本
//    if (fileHead[0] != FILE_FLAG) {
//        std::cerr << "Error: Invalid file flag. Expected 0x" << std::hex << FILE_FLAG
//            << ", got 0x" << fileHead[0] << std::dec << std::endl;
//        file.close();
//        return false;
//    }
//
//    if (fileHead[1] != FILE_VER) {
//        std::cerr << "Error: Unsupported file version. Expected 0x" << std::hex << FILE_VER
//            << ", got 0x" << fileHead[1] << std::dec << std::endl;
//        file.close();
//        return false;
//    }
//
//    // 3. 提取文件参数
//    uint16_t fileNum = fileHead[2];  // B扫描数量
//    uint16_t fileW = fileHead[3];    // 每条线的点数
//    uint16_t lineNum = fileHead[4];  // 线数量（应为6）
//
//    // 检查线数量是否正确
//    if (lineNum != 6) {
//        std::cerr << "Warning: Line number is " << lineNum << ", expected 6" << std::endl;
//    }
//
//    std::cout << "File information:" << std::endl;
//    std::cout << "  B-scan count: " << fileNum << std::endl;
//    std::cout << "  Points per line: " << fileW << std::endl;
//    std::cout << "  Line number: " << lineNum << std::endl;
//
//    // 4. 清空输出向量
//    data.clear();
//    data.reserve(fileNum);
//
//    // 5. 一次性读取每个B扫描的数据
//    for (int bscanIdx = 0; bscanIdx < fileNum; ++bscanIdx) {
//        // 创建cv::Mat用于存储当前B扫描的数据
//        // 6行，每行fileW个点，数据类型为32位有符号整数
//        cv::Mat bscanMat(lineNum, fileW, CV_32S);
//
//        // 优化：一次性读取整个B扫描的所有数据（6行×fileW个点）
//        // 获取整个矩阵的数据指针
//        int* dataPtr = bscanMat.ptr<int>(0);
//
//        // 计算整个B扫描的数据大小（以字节为单位）
//        size_t bscanDataSize = lineNum * fileW * sizeof(int);
//
//        // 一次性读取整个B扫描的数据
//        file.read(reinterpret_cast<char*>(dataPtr), bscanDataSize);
//
//        // 检查读取是否完整
//        if (file.gcount() != bscanDataSize) {
//            std::cerr << "Error: Failed to read B-scan " << bscanIdx << std::endl;
//            file.close();
//            return false;
//        }
//
//        // 将当前B扫描的数据添加到输出向量
//        data.push_back(bscanMat.clone());
//
//        // 显示进度
//        if ((bscanIdx + 1) % 100 == 0 || bscanIdx == fileNum - 1) {
//            std::cout << "  Loaded " << bscanIdx + 1 << "/" << fileNum << " B-scans" << std::endl;
//        }
//    }
//
//    file.close();
//
//    // 6. 验证数据
//    std::cout << "\nData verification:" << std::endl;
//    std::cout << "  Total B-scans loaded: " << data.size() << std::endl;
//    return true;
//}
//
//
///**
// * @brief 读取分层线数据，返回三维整数向量
// * @param path 文件路径
// * @return 三维整数向量，结构为[B扫描数][6条线][每条线的点数]
// */
//std::vector<std::vector<std::vector<int>>> LayerSegData::GetLayerSegData(std::string path)
//{
//    // 初始化空结果
//    std::vector<std::vector<std::vector<int>>> result;
//    std::ifstream file(path, std::ios::binary);
//    if (!file.is_open()) {
//        std::cerr << "Error: Cannot open file: " << path << std::endl;
//        return result;  // 返回空向量
//    }
//
//    // 1. 读取文件头
//    uint16_t fileHead[8];
//    file.read(reinterpret_cast<char*>(fileHead), sizeof(fileHead));
//
//
//
//
//    // 检查读取是否完整
//    if (file.gcount() != sizeof(fileHead)) {
//        std::cerr << "Error: Failed to read file header" << std::endl;
//        file.close();
//        return result;  // 返回空向量
//    }
//
//    // 2. 验证文件标识和版本
//    if (fileHead[0] != FILE_FLAG) {
//        std::cerr << "Error: Invalid file flag. Expected 0x" << std::hex << FILE_FLAG
//            << ", got 0x" << fileHead[0] << std::dec << std::endl;
//        file.close();
//
//
//
//
//       // return result;  // 返回空向量
//
//        return ReadLayerSegDataFormFileV1_0(path);
//    }
//
//    if (fileHead[1] != FILE_VER) {
//        std::cerr << "Error: Unsupported file version. Expected 0x" << std::hex << FILE_VER
//            << ", got 0x" << fileHead[1] << std::dec << std::endl;
//        file.close();
//        return result;  // 返回空向量
//    }
//
//    // 3. 提取文件参数
//    uint16_t fileNum = fileHead[2];  // B扫描数量
//    uint16_t fileW = fileHead[3];    // 每条线的点数
//    uint16_t lineNum = fileHead[4];  // 线数量（应为6）
//
//    // 检查线数量是否正确
//    if (lineNum != 6) {
//        std::cerr << "Warning: Line number is " << lineNum << ", expected 6" << std::endl;
//    }
//
//    std::cout << "Loading file: " << path << std::endl;
//    std::cout << "  B-scan count: " << fileNum << std::endl;
//    std::cout << "  Points per line: " << fileW << std::endl;
//    std::cout << "  Line number: " << lineNum << std::endl;
//
//    // 4. 预先分配结果向量的空间
//    result.reserve(fileNum);
//
//    // 5. 读取每个B扫描的数据
//    for (int bscanIdx = 0; bscanIdx < fileNum; ++bscanIdx) {
//        // 创建一个B扫描数据（包含6条线）
//        std::vector<std::vector<int>> bscanData;
//        bscanData.reserve(lineNum);
//
//        // 读取每条线
//        for (int lineIdx = 0; lineIdx < lineNum; ++lineIdx) {
//            // 创建一条线
//            std::vector<int> lineData;
//            lineData.resize(fileW);
//
//            // 读取整条线的数据
//            file.read(reinterpret_cast<char*>(lineData.data()), fileW * sizeof(int));
//
//            // 检查读取是否完整
//            if (file.gcount() != fileW * sizeof(int)) {
//                std::cerr << "Error: Failed to read line " << lineIdx
//                    << " of B-scan " << bscanIdx << std::endl;
//                file.close();
//                return result;  // 返回已读取的部分数据
//            }
//
//            // 将线数据添加到B扫描
//            bscanData.push_back(std::move(lineData));
//        }
//
//        // 将B扫描数据添加到结果
//        result.push_back(std::move(bscanData));
//
//        // 显示进度
//        if ((bscanIdx + 1) % 100 == 0 || bscanIdx == fileNum - 1) {
//            std::cout << "  Loaded " << bscanIdx + 1 << "/" << fileNum << " B-scans" << std::endl;
//        }
//    }
//
//    file.close();
//
//    // 6. 统计信息
//    std::cout << "\nData loading complete!" << std::endl;
//    std::cout << "  Total B-scans: " << result.size() << std::endl;
//
//    if (!result.empty()) {
//        std::cout << "  Lines per B-scan: " << result[0].size() << std::endl;
//        if (!result[0].empty()) {
//            std::cout << "  Points per line: " << result[0][0].size() << std::endl;
//        }
//
//        // 计算第一个B扫描的统计信息
//        if (!result[0].empty()) {
//            int minVal = INT_MAX;
//            int maxVal = INT_MIN;
//            long long sum = 0;
//            int count = 0;
//
//            for (const auto& line : result[0]) {
//                for (int val : line) {
//                    if (val < minVal) minVal = val;
//                    if (val > maxVal) maxVal = val;
//                    sum += val;
//                    count++;
//                }
//            }
//
//            if (count > 0) {
//                double mean = static_cast<double>(sum) / count;
//                std::cout << "  First B-scan statistics:" << std::endl;
//                std::cout << "    Min: " << minVal << std::endl;
//                std::cout << "    Max: " << maxVal << std::endl;
//                std::cout << "    Mean: " << mean << std::endl;
//            }
//        }
//    }
//
//    std::cout << "Successfully loaded layer segmentation data from: " << path << std::endl;
//    return result;
//}
//
//std::vector<std::vector<std::vector<int>>> LayerSegData::ReadLayerSegDataFormFileV1_0(const std::string& filename)
//{
//    struct stat fileInfo;
//    if (stat(filename.c_str(), &fileInfo) != 0 || fileInfo.st_size == 0) {
//        return std::vector<std::vector<std::vector<int>>>();
//    }
//
//    std::ifstream inFile(filename, std::ios::binary);
//    if (!inFile)
//        return std::vector<std::vector<std::vector<int>>>();
//
//    // 获取文件大小用于验证
//    size_t fileSize = static_cast<size_t>(fileInfo.st_size);
//
//    // 定义合理的数据上限，防止异常数据导致内存分配失败
//    const size_t MAX_POINTS_PER_LINE = 100000;  // 每条线最多10万个点
//    const size_t MAX_FOLDERS = 10000;           // 最多10000个文件夹（对应TIFF图像数量）
//
//    size_t numFolders = 0;
//    inFile.read(reinterpret_cast<char*>(&numFolders), sizeof(numFolders));
//
//    // 验证numFolders读取是否成功且数值合理
//    if (!inFile.good() || numFolders == 0 || numFolders > MAX_FOLDERS) {
//        inFile.close();
//        return std::vector<std::vector<std::vector<int>>>();
//    }
//
//    std::vector<std::vector<std::vector<int>>> data(numFolders);
//
//    for (auto& folder : data)
//    {
//        folder.resize(6);
//        for (auto& linePoints : folder)
//        {
//            size_t numPoints;
//            inFile.read(reinterpret_cast<char*>(&numPoints), sizeof(numPoints));
//
//            // 验证读取是否成功
//            if (!inFile.good()) {
//                inFile.close();
//                return std::vector<std::vector<std::vector<int>>>();
//            }
//
//            // 验证numPoints的合理性，防止异常大的值导致内存分配失败
//            if (numPoints == 0 || numPoints > MAX_POINTS_PER_LINE) {
//                inFile.close();
//                return std::vector<std::vector<std::vector<int>>>();
//            }
//
//            // 检查文件剩余大小是否足够读取所需数据
//            size_t currentPos = static_cast<size_t>(inFile.tellg());
//            size_t requiredSize = numPoints * sizeof(int);
//            if (currentPos == static_cast<size_t>(-1) || currentPos + requiredSize > fileSize) {
//                inFile.close();
//                return std::vector<std::vector<std::vector<int>>>();
//            }
//
//
//            try {
//                linePoints.resize(numPoints);
//                inFile.read(reinterpret_cast<char*>(linePoints.data()), numPoints * sizeof(int));
//
//                // 验证数据读取是否成功
//                if (!inFile.good()) {
//                    inFile.close();
//                    return std::vector<std::vector<std::vector<int>>>();
//                }
//            }
//            catch (const std::bad_alloc&) {
//                // 内存分配失败，可能是数据异常导致，返回空数据
//                inFile.close();
//                return std::vector<std::vector<std::vector<int>>>();
//            }
//            catch (...) {
//                // 捕获其他异常，返回空数据
//                inFile.close();
//                return std::vector<std::vector<std::vector<int>>>();
//            }
//        }
//    }
//    inFile.close();
//    return data;
//}

LayerSegInference::LayerSegInference(int ModelType) {
    segModelType = ModelType;
    CreateSession();
}

LayerSegInference::~LayerSegInference() {
    delete session;
}


void interpolateArray(std::vector<int>& arr) {
    int n = arr.size();
    for (int i = 0; i < n; ++i) {
        // 处理缺失值（-1）和异常点（-2）
        if (arr[i] == -1 || arr[i] == -2) {
            // 找左侧最近的有效点（非-1和-2）
            int left = i - 1;
            while (left >= 0 && (arr[left] == -1 || arr[left] == -2)) {
                --left;
            }

            // 找右侧最近的有效点（非-1和-2）
            int right = i + 1;
            while (right < n && (arr[right] == -1 || arr[right] == -2)) {
                ++right;
            }

            // 用线性插值或邻近值填充
            if (left >= 0 && right < n) {
                int leftVal = arr[left];
                int rightVal = arr[right];
                arr[i] = leftVal + (rightVal - leftVal) * (i - left) / (right - left);
            }
            else if (left >= 0) {
                arr[i] = arr[left]; // 仅左侧有有效点，用左侧值
            }
            else if (right < n) {
                arr[i] = arr[right]; // 仅右侧有有效点，用右侧值
            }
        }
    }
}


void markOutliersBeforeInterpolation(std::vector<int>& arr, int threshold_ratio = 2, int window_size = 5) {
    int n = arr.size();
    if (n < window_size * 2 + 1) return; // 点数不足窗口大小无需检测

    for (int i = 0; i < n; ++i) {
        // 跳过原始缺失值（-1），只处理已有值的点（可能为异常）
        if (arr[i] == -1) continue;

        //定义邻域范围：当前点左侧window_size个点、右侧window_size个点
        int left_start = max(0, i - window_size);
        int left_end = i - 1;
        int right_start = i + 1;
        int right_end = min(n - 1, i + window_size);

        //计算邻域内的斜率（相邻点的斜率绝对值，横坐标差为1，斜率=纵坐标差）
        std::vector<double> neighbor_slopes;
        std::vector<double> current_slopes;

        // 计算左侧窗口内的斜率（left_start 到 left_end 的相邻点）
        for (int j = left_start; j < left_end; ++j) {
            if (arr[j] == -1 || arr[j + 1] == -1) continue;
            double slope = std::abs(arr[j + 1] - arr[j]);
            if (j == left_end - 1) {
                current_slopes.push_back(slope);
            }
            else {
                neighbor_slopes.push_back(slope);
            }
        }

        // 计算右侧窗口内的斜率（right_start 到 right_end 的相邻点）
        for (int j = right_start; j < right_end; ++j) {
            if (arr[j] == -1 || arr[j + 1] == -1) continue;
            double slope = std::abs(arr[j + 1] - arr[j]);
            if (j == right_start) {
                current_slopes.push_back(slope);
            }
            else {
                neighbor_slopes.push_back(slope);
            }
        }

        // 处理边界情况：邻域斜率样本不足则跳过
        if (neighbor_slopes.empty() || current_slopes.empty()) continue;

        // 计算邻域斜率的统计特征（均值+标准差 或 中位数）
        double neighbor_mean = std::accumulate(neighbor_slopes.begin(), neighbor_slopes.end(), 0.0) / neighbor_slopes.size();
        double neighbor_std = 0.0;
        for (double s : neighbor_slopes) {
            neighbor_std += std::pow(s - neighbor_mean, 2);
        }
        neighbor_std = std::sqrt(neighbor_std / neighbor_slopes.size());

        // 判断当前点的斜率是否显著高于邻域（超过均值+threshold_ratio倍标准差）
        bool is_outlier = false;
        double threshold = neighbor_mean + threshold_ratio * neighbor_std;
        for (double s : current_slopes) {
            if (s > threshold) {
                is_outlier = true;
                break;
            }
        }

        if (is_outlier) {
            arr[i] = -2;
        }
    }
}

cv::Mat keepLargestConnectedComponent(const cv::Mat& input) {
    cv::Mat gray;
    if (input.type() == CV_8UC3) {
        cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
    }
    else {
        gray = input.clone(); // 若已是灰度图，直接使用
    }

    // 二值化：阈值设为0，保留所有>0的像素
    cv::Mat binary;
    cv::threshold(gray, binary, 0, 255, cv::THRESH_BINARY);

    // 连接小断裂
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(9, 9));
    cv::dilate(binary, binary, kernel);

    // 连通域分析（8连通）
    int num_labels;
    cv::Mat labels, stats, centroids;
    num_labels = cv::connectedComponentsWithStats(binary, labels, stats, centroids, 8);

    // 筛选最大连通域
    int max_area = 0;
    int max2_area = 0;
    int max_label = 0;
    int max2_label = 0;
    for (int i = 1; i < num_labels; ++i) {
        int area = stats.at<int>(i, cv::CC_STAT_AREA);
        if (area > max_area) {
            max2_area = max_area;
            max_area = area;
            max2_label = max_label;
            max_label = i;
        }
    }

    // 保留最大连通域，原图像素值不变
    cv::Mat result = cv::Mat::zeros(input.size(), input.type());
    if (max_label != 0) {  // 确保存在有效连通域
        if (input.type() == CV_8UC3) {
            // 彩色图处理：保留最大连通域的原始彩色像素
            for (int r = 0; r < input.rows; ++r) {
                for (int c = 0; c < input.cols; ++c) {
                    if (labels.at<int>(r, c) == max_label) {
                        result.at<cv::Vec3b>(r, c) = input.at<cv::Vec3b>(r, c);
                    }
                    else if (labels.at<int>(r, c) == max2_label && max2_area >= max_area / 3) {
                        result.at<cv::Vec3b>(r, c) = input.at<cv::Vec3b>(r, c);
                    }
                }
            }
        }
        else {
            // 灰度图处理：保留最大连通域的原始灰度值（包括1）
            for (int r = 0; r < input.rows; ++r) {
                for (int c = 0; c < input.cols; ++c) {
                    if (labels.at<int>(r, c) == max_label) {
                        result.at<uchar>(r, c) = input.at<uchar>(r, c);
                    }
                    else if (labels.at<int>(r, c) == max2_label && max2_area >= max_area / 3) {
                        result.at<uchar>(r, c) = input.at<uchar>(r, c);
                    }
                }
            }
        }
    }

    return result;
}

std::vector<std::vector<int>> LayerSegInference::findMinRowForMaskPixels(const cv::Mat& maskImage) {
    int numColors = layerNums + 1;              // 层线数量，6+1背景也算一层
    int numCols = maskImage.cols;
    int imageHeight = maskImage.rows;

    std::vector<std::vector<int>> minRows(numColors, std::vector<int>(numCols, -1));
    // 先设置id：0的层线为非-1，确保层线能依次往下
    for (int col = 0; col < numCols; ++col) {
        minRows[0][col] = 0;
    }

    for (int col = 0; col < numCols; ++col) {
        for (int row = 0; row < maskImage.rows; ++row) {
            cv::Vec3b pixel = maskImage.at<cv::Vec3b>(row, col);

            for (int colorIdx = 1; colorIdx < numColors; ++colorIdx) {
                // 满足视网膜层的拓扑结构: minRows[colorIdx-1][col] != -1
                if (pixel == colors[colorIdx] && minRows[colorIdx][col] == -1 && minRows[colorIdx - 1][col] != -1) {
                    minRows[colorIdx][col] = row; // 记录最小行号
                }
            }
        }
    }

    //// 第二步：检测并修正异常点（明显偏离邻近点的点）
    //int outlierThreshold =300; // 异常阈值（可根据图像尺寸调整，如10像素）
    // 最后插值
    for (int colorIdx = 0; colorIdx < numColors; ++colorIdx) {
        markOutliersBeforeInterpolation(minRows[colorIdx], 3);
        interpolateArray(minRows[colorIdx]);
    }

    // 确保层间顺序（同一列中，下层行号 > 上层行号）
    for (int col = 0; col < numCols; ++col) {
        for (int colorIdx = 1; colorIdx < numColors; ++colorIdx) {
            // 若当前层行号 <= 上层，强制修正为上层行号+1（避免越界）
            if (minRows[colorIdx][col] <= minRows[colorIdx - 1][col]) {
                minRows[colorIdx][col] = minRows[colorIdx - 1][col] + 1;
                // 确保不超过图像最大行号
                if (minRows[colorIdx][col] >= imageHeight) {
                    minRows[colorIdx][col] = imageHeight - 1;
                }
            }
        }
    }
    // 返回新二维数组，去除第0层背景
    return std::vector<std::vector<int>>(minRows.begin() + 1, minRows.end());
}


// 1. 代价图计算 
cv::Mat LayerSegInference::calculateBoundaryCostMap(const cv::Mat& prob_map, float min_gradient, float alpha, bool detect_top) {
    int h = prob_map.rows;
    int w = prob_map.cols;
    cv::Mat cost_map(h, w, CV_32FC1);

    // 1. 计算垂直梯度 (prob[y+1] - prob[y]) 并归一化
    // 直接指针操作
    float max_grad = 0.0f;
    cv::Mat boundary_strength = cv::Mat::zeros(h, w, CV_32FC1);

    for (int r = 0; r < h - 1; ++r) {
        const float* ptr_curr = prob_map.ptr<float>(r);
        const float* ptr_next = prob_map.ptr<float>(r + 1);
        //float* ptr_grad = boundary_strength.ptr<float>(r + 1); // 梯度记录在下一行
        float* ptr_grad = detect_top ? boundary_strength.ptr<float>(r + 1) : boundary_strength.ptr<float>(r);

        for (int c = 0; c < w; ++c) {
            float grad = 0;
            if (detect_top) {
                // 顶部探测：寻找正向梯度 (从 0 到 target_label)
                grad = ptr_next[c] - ptr_curr[c];
            }
            else {
                // 底部探测：寻找负向梯度 (从 target_label 到 0)
                grad = ptr_curr[c] - ptr_next[c];
            }

            if (grad < 0) grad = 0;

            ptr_grad[c] = grad;
            if (grad > max_grad) max_grad = grad;
        }
    }

    // 2. 归一化 + 阈值过滤 + 指数映射
    // Cost = exp(alpha * (1 - strength)) - 1
    float epsilon = 1e-5f;
    for (int r = 0; r < h; ++r) {
        float* ptr_grad = boundary_strength.ptr<float>(r);
        float* ptr_cost = cost_map.ptr<float>(r);

        for (int c = 0; c < w; ++c) {
            float strength = ptr_grad[c];
            if (max_grad > 1e-6) {
                strength /= max_grad;
            }

            if (strength < min_gradient) strength = 0.0f;

            float inv_strength = 1.0f - strength;
            ptr_cost[c] = std::exp(alpha * inv_strength) - 1.0f + epsilon;
        }
    }
    return cost_map;
}

//2. Dijkstra 图搜索
//std::vector<int> LayerSegInference::solveLayerByGraphSearch(const cv::Mat& prob_map, float smoothness, float contrast, bool detect_top) {
//    int h = prob_map.rows;
//    int w = prob_map.cols;
//    int N = h * w;
//
//    // 1. 获取代价图
//    cv::Mat cost_map = calculateBoundaryCostMap(prob_map, 0.0f, contrast, detect_top);
//
//    // 2. 初始化 Dijkstra 结构
//    // dist 数组初始化为无穷大
//    std::vector<float> dist(N, INFINITY);
//    // parent 数组用于回溯路径
//    std::vector<int> parent(N, -1);
//
//    std::priority_queue<DijkstraNode, std::vector<DijkstraNode >, std::greater<DijkstraNode >> pq;
//
//    // 3. 初始化源点 (Super Source 连接到第一列所有点)
//    for (int r = 0; r < h; ++r) {
//        int idx = r * w + 0;
//        float c = cost_map.at<float>(r, 0);
//        dist[idx] = c;
//        pq.push({ idx, c });
//    }
//
//    // 垂直移动的权重 
//    float vertical_weight = smoothness * 2.0f;
//
//    // 4. Dijkstra 主循环
//    while (!pq.empty()) {
//        DijkstraNode  current = pq.top();
//        pq.pop();
//
//        int u_idx = current.id;
//        float u_cost = current.cost;
//
//        // 如果当前路径已经比已知最短路径长，跳过
//        if (u_cost > dist[u_idx]) continue;
//
//        int cur_y = u_idx / w;
//        int cur_x = u_idx % w;
//
//        //  生成邻居节点 (On-the-fly) 
//
//        // A. 向右移动 (x -> x+1)
//
//        if (cur_x < w - 1) {
//            int next_x = cur_x + 1;
//            int dy_list[] = { -1, 0, 1 };// 包含: 上斜(y-1), 直行(y), 下斜(y+1)
//
//            for (int dy : dy_list) {
//                int next_y = cur_y + dy;
//                if (next_y >= 0 && next_y < h) {
//                    int v_idx = next_y * w + next_x;
//                    float move_penalty = (dy == 0) ? 0.0f : smoothness;
//                    float weight = cost_map.at<float>(next_y, next_x) + move_penalty;
//
//                    if (dist[u_idx] + weight < dist[v_idx]) {
//                        dist[v_idx] = dist[u_idx] + weight;
//                        parent[v_idx] = u_idx;
//                        pq.push({ v_idx, dist[v_idx] });
//                    }
//                }
//            }
//        }
//
//        // B. 垂直移动 (x -> x)
//        // 包含: 向上(y-1), 向下(y+1)
//        int dy_vert[] = { -1, 1 };
//        for (int dy : dy_vert) {
//            int next_y = cur_y + dy;
//            if (next_y >= 0 && next_y < h) {
//                int v_idx = next_y * w + cur_x; // x 不变
//                float weight = cost_map.at<float>(next_y, cur_x) + vertical_weight;
//
//                if (dist[u_idx] + weight < dist[v_idx]) {
//                    dist[v_idx] = dist[u_idx] + weight;
//                    parent[v_idx] = u_idx;
//                    pq.push({ v_idx, dist[v_idx] });
//                }
//            }
//        }
//    }
//
//    // 5. 回溯路径
//    // 找到最后一列中代价最小的点
//    int end_node = -1;
//    float min_end_cost = INFINITY;
//    for (int r = 0; r < h; ++r) {
//        int idx = r * w + (w - 1);
//        if (dist[idx] < min_end_cost) {
//            min_end_cost = dist[idx];
//            end_node = idx;
//        }
//    }
//
//    if (end_node == -1) {
//        // 寻路失败 (极少情况)，返回全0或默认值
//        return std::vector<int>(w, 0);
//    }
//
//    // 从终点回溯
//    std::vector<int> raw_path_indices;
//    int curr = end_node;
//    while (curr != -1) {
//        raw_path_indices.push_back(curr);
//        curr = parent[curr];
//    }
//    // 翻转为从左到右
//    std::reverse(raw_path_indices.begin(), raw_path_indices.end());
//
//    // 6. 处理多值问题 (Single X multiple Ys)
//    // 逻辑：对于每一列 X，取该列所有路径点的 Y 坐标的中位数
//    std::vector<std::vector<int>> col_ys(w);
//    for (int idx : raw_path_indices) {
//        int x = idx % w;
//        int y = idx / w;
//        col_ys[x].push_back(y);
//    }
//
//    std::vector<int> final_layer_y(w, 0);
//    for (int x = 0; x < w; ++x) {
//        if (col_ys[x].empty()) {
//            // 如果空了用前一个填充
//            final_layer_y[x] = (x > 0) ? final_layer_y[x - 1] : 0;
//        }
//        else {
//            // 取中位数 (Median) 以平滑垂直跳变
//            std::vector<int>& ys = col_ys[x];
//            std::sort(ys.begin(), ys.end());
//            final_layer_y[x] = ys[ys.size() / 2];
//        }
//    }
//
//    return final_layer_y;
//}

std::vector<int> LayerSegInference::solveLayerByDP(const cv::Mat& prob_map, float smoothness, float contrast, bool detect_top, const std::vector<int>& upper_boundary) {
    int h = prob_map.rows;
    int w = prob_map.cols;

    // 1. 获取代价图 
    cv::Mat cost_map = calculateBoundaryCostMap(prob_map, 0.0f, contrast, detect_top);

    // 2. DP 状态表：dp[y][x] 表示到达该点的最小累计代价
    // parent_y[y][x] 记录来源的 y 坐标，用于回溯
    cv::Mat dp = cv::Mat::zeros(h, w, CV_32FC1);
    cv::Mat parent_y = cv::Mat::zeros(h, w, CV_32SC1);

    // 初始化第一列
    for (int r = 0; r < h; ++r) {
        //约束当前行在上一层边界之下
        if (!upper_boundary.empty() && r <= upper_boundary[0]) {
            dp.at<float>(r, 0) = 1e9f;
        }
        else {
            dp.at<float>(r, 0) = cost_map.at<float>(r, 0);
        }
        parent_y.at<int>(r, 0) = -1;
    }

    // 3. 状态转移：按列从左向右扫描
    for (int x = 1; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            //约束当前行
            if (!upper_boundary.empty() && y <= upper_boundary[x]) {
                dp.at<float>(y, x) = 1e9f;
                parent_y.at<int>(y, x) = y;
                continue;
            }

            float min_prev_cost = 1e9f;
            int best_prev_y = y;
            // 考虑5个来源
            for (int dy : {-2, -1, 0, 1, 2}) {
                int prev_y = y + dy;
                if (prev_y >= 0 && prev_y < h) {
                    float penalty = std::abs(dy) * smoothness;
                    float current_total = dp.at<float>(prev_y, x - 1) + penalty;

                    if (current_total < min_prev_cost) {
                        min_prev_cost = current_total;
                        best_prev_y = prev_y;
                    }
                }
            }

            dp.at<float>(y, x) = cost_map.at<float>(y, x) + min_prev_cost;
            parent_y.at<int>(y, x) = best_prev_y;
        }
    }

    // 4. 找到最后一列中代价最小的点
    int current_y = 0;
    float min_final_cost = INFINITY;
    for (int r = 0; r < h; ++r) {
        if (dp.at<float>(r, w - 1) < min_final_cost) {
            min_final_cost = dp.at<float>(r, w - 1);
            current_y = r;
        }
    }

    // 5. 回溯路径
    std::vector<int> final_layer_y(w);
    for (int x = w - 1; x >= 0; --x) {
        final_layer_y[x] = current_y;

        if (current_y >= 0 && current_y < h) {
            current_y = parent_y.at<int>(current_y, x);
        }
        else {
            current_y = (x > 0) ? final_layer_y[x] : 0;
        }
    }

    return final_layer_y;
}

void LayerSegInference::SafeShutdown()
{
    m_IsRunning.store(false, std::memory_order_release);

    // 给ONNX运行时一个短暂的清理机会
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

template<typename T>
char* LayerSegInference::BlobFromImage(cv::Mat& iImg, T& iBlob) {
    int channels = iImg.channels();
    int imgHeight = iImg.rows;
    int imgWidth = iImg.cols;

    for (int h = 0; h < imgHeight; h++)
    {
        for (int w = 0; w < imgWidth; w++)
        {
            //std::cout << "h: " << h << " w: " << w << std::endl;
            iBlob[h * imgWidth + w] = typename std::remove_pointer<T>::type(
                (iImg.at<uchar>(h, w)) / 255.0f);
        }
    }
    return RET_OK;
}


char* LayerSegInference::CreateSession()
{
    char* Ret = RET_OK;
    try
    {
        env = Ort::Env(ORT_LOGGING_LEVEL_WARNING, "LayerSeg");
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
        sessionOption.SetIntraOpNumThreads(intraOpNumThreads);
        sessionOption.SetLogSeverityLevel(logSeverityLevel);

        if (segModelType == 0 || segModelType == 1) {
            session = new Ort::Session(env, modelPath_FOV, sessionOption);
            //outputNodeNames = { "output_layer", "surface_map"};
        }
        else if (segModelType == 2) {
            session = new Ort::Session(env, modelPath_ONH, sessionOption);
        }
        //else if (segModelType == 3) {
        //    session = new Ort::Session(env, modelPath_OOH, sessionOption);
        //}
        else {
            session = new Ort::Session(env, modelPath_FOV, sessionOption);
            //outputNodeNames = { "output_layer", "surface_map" };
        }

        options = Ort::RunOptions{ nullptr };
        WarmUpSession();
        return RET_OK;

    }
    catch (const std::exception& e)
    {
        const char* str1 = "[ONNX LayerSeg]:";
        const char* str2 = e.what();
        std::string result = std::string(str1) + std::string(str2);
        //char* merged = new char[result.length() + 1];
        //strcpy_s(merged, sizeof(merged), result.c_str());
        //std::cout << result << std::endl;
        //delete[] merged;
        char output[] = "[ONNX LayerSeg]: Create session failed.";
        Ret = output;
        return Ret;
    }
}


char* LayerSegInference::RunSession(cv::Mat& iImg, std::vector<std::vector<int>>& layerSuface, cv::Mat& resPrediction)
{
    char* Ret = RET_OK;
    cv::Mat processedImg;
    PreProcess(iImg, imgSize, processedImg);
    float* blob = new float[processedImg.total() * 1];
    BlobFromImage(processedImg, blob);
    std::vector<int64_t> inputNodeDims = { 1, imgSize.at(0), imgSize.at(1), 1 };
    TensorProcess(iImg, blob, inputNodeDims, layerSuface, resPrediction);
    return Ret;
}


char* LayerSegInference::PreProcess(cv::Mat& iImg, std::vector<int>& ImgSize, cv::Mat& oImg)
{
    char* Ret = RET_OK;
    int pad_width, pad_height;
    if (iImg.cols % 32 == 0) pad_width = 0;
    else pad_width = 32 - iImg.cols % 32;
    if (iImg.rows % 32 == 0) pad_height = 0;
    else pad_height = 32 - iImg.rows % 32;
    cv::copyMakeBorder(iImg, oImg, 0, pad_height, 0, pad_width, cv::BORDER_CONSTANT, 0);
    ImgSize = { oImg.rows, oImg.cols };

    return Ret;
}


template<typename N>

char* LayerSegInference::TensorProcess(cv::Mat& iImg, N& blob, std::vector<int64_t>& inputNodeDims,
    std::vector<std::vector<int>>& layerSuface, cv::Mat& resPrediction)
{
    clock_t starttime_1 = clock();
    

    Ort::Value inputTensor = Ort::Value::CreateTensor<typename std::remove_pointer<N>::type>(
        Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, imgSize.at(0) * imgSize.at(1) * 1,
        inputNodeDims.data(), inputNodeDims.size());
    auto outputTensor = session->Run(options, inputNodeNames.data(), &inputTensor, 1, outputNodeNames.data(),
        outputNodeNames.size());

    Ort::TypeInfo typeInfo = outputTensor.front().GetTypeInfo();
    auto tensor_info = typeInfo.GetTensorTypeAndShapeInfo();
    std::vector<int64_t> outputNodeDims = tensor_info.GetShape(); // (b, h, w, c)
    auto output = outputTensor.front().GetTensorMutableData<typename std::remove_pointer<N>::type>();
    delete[] blob;

    int height = outputNodeDims[1];
    int width = outputNodeDims[2];
    int labelNum = outputNodeDims[3];
    cv::Mat prediction = cv::Mat::zeros(height, width, CV_8UC3);
    float* rawData = (float*)output;
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            cv::Mat prob(1, labelNum, CV_32FC1, rawData);
            cv::Point label_id;
            double maxLabelScore;
            cv::minMaxLoc(prob, 0, &maxLabelScore, 0, &label_id);
            prediction.at<cv::Vec3b>(i, j) = colors[label_id.x];
            rawData += labelNum;
        }
    }

    prediction = keepLargestConnectedComponent(prediction);

    cv::Mat prediction_crop = prediction(cv::Rect(0, 0, iImg.cols, iImg.rows));
    layerSuface = findMinRowForMaskPixels(prediction_crop);
    resPrediction = prediction_crop;
    /*cv::cvtColor(iImg, resPrediction, cv::COLOR_GRAY2BGR);
    cv::addWeighted(prediction_crop, 0.3, resPrediction, 0.9, 0, resPrediction);*/

    clock_t starttime_2 = clock();
    double infer_time = (double)(starttime_2 - starttime_1) / CLOCKS_PER_SEC * 1000;
    //std::cout << "[layerSeg(GPU)]: " << infer_time << "ms infer_time." << std::endl;
    LOG4CPLUS_INFO(_logger, "[layerSeg(GPU)]: " << infer_time << "ms infer_time.");
    return RET_OK;
}


char* LayerSegInference::WarmUpSession()
{
    cv::Mat iImg = cv::Mat(cv::Size(imgSize.at(0), imgSize.at(1)), CV_8UC1);
    cv::Mat processedImg;
    PreProcess(iImg, imgSize, processedImg);

    float* blob = new float[processedImg.total() * 1];
    BlobFromImage(processedImg, blob);
    std::vector<int64_t> input_node_dims = { 1, imgSize.at(0), imgSize.at(1), 1 };
    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU), blob, 1 * imgSize.at(0) * imgSize.at(1),
        input_node_dims.data(), input_node_dims.size());
    auto output_tensors = session->Run(options, inputNodeNames.data(), &input_tensor, 1, outputNodeNames.data(),
        outputNodeNames.size());
    delete[] blob;

    //std::cout << "[SegONNX]: " << "Cuda warm-up " << std::endl;
    LOG4CPLUS_INFO(_logger, "[SegONNX]: " << "Cuda warm-up ");
    return RET_OK;
}


