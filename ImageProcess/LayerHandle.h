#pragma once
#ifndef  LayerHandle_h_
#define  LayerHandle_h_

#include "opencv2/opencv.hpp"
#include <opencv2/dnn/dnn.hpp>
#include <string>
#include <vector>
#include <cstdio>
#include "AlignHandle.h"

#define    RET_OK nullptr

#ifdef _WINDLL
#define __LayerHandle_DLL_EXPORTS__  __declspec(dllexport)
#else
#define __LayerHandle_DLL_EXPORTS__ __declspec(dllimport)
#endif

class __LayerHandle_DLL_EXPORTS__ LayerHandle
{
public:
    LayerHandle();
    ~LayerHandle();

    LayerHandle(const LayerHandle&) = delete;
    LayerHandle& operator=(const LayerHandle&) = delete;

public:
    static bool SaveLayerSegData(std::vector<std::vector<std::vector<int>>> data, int picHeight,std::string filename);
    static bool SaveLayerSegData(std::vector<std::vector<std::vector<int>>> data, std::string filename);
    static bool  GetLayerSegData(std::string path, std::vector<cv::Mat>& data);
    static std::vector<std::vector<std::vector<int>>> GetLayerSegData(std::string path);                                    // 使用对齐前的分层线接口 path:分层数据所在路径
    static std::vector<std::vector<std::vector<int>>> GetAlignLayerSegData(std::string layerPath, std::string alignPath);   // 使用对齐后的分层线接口 layerPath:分层数据所在路径； alignPath:对齐数据所在路径

private:
    //bool PathExists(const std::string& path);
    //bool IsDirectory(const std::string& path);
    //bool CreateSingleDirectory(const std::string& path);
    //bool CreateDirectories(const std::string& path);
    //std::string GetDirectoryFromPath(const std::string& filepath);
    //bool EnsureDirectoryExists(const std::string& filepath);
    static std::vector<std::vector<std::vector<int>>> ReadLayerSegDataFormFileV1_0(const std::string& filename);

private:
    static AlignHandle* alignHandle;
};

#endif // LayerHandle_h_