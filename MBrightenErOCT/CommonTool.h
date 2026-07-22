#pragma once

#include <opencv2/opencv.hpp>
#include <vtkSmartPointer.h>
#include <vtkImageData.h>
#include <vtkImageImport.h>

class CommonTool
{
public:
    // 将 cv::Mat 转换为 vtkImageData
   static vtkSmartPointer<vtkImageData>  MatToVtkImageData(const cv::Mat& mat);
};

