#include "CommonTool.h"

vtkSmartPointer<vtkImageData>  CommonTool::MatToVtkImageData(const cv::Mat& mat)
{
    // 创建 vtkImageImport 对象
    vtkSmartPointer<vtkImageImport> imageImport = vtkSmartPointer<vtkImageImport>::New();

    // 设置图像尺寸
    int width = mat.cols;
    int height = mat.rows;
    int depth = 1;  // 2D 图像的深度为 1

    // 设置图像的维数
    imageImport->SetWholeExtent(0, width - 1, 0, height - 1, 0, depth - 1);
    imageImport->SetDataExtentToWholeExtent();
    imageImport->SetDataSpacing(1.0, 1.0, 1.0);  // 像素间距

    // 设置数据类型
    if (mat.type() == CV_8UC3) {
        imageImport->SetDataScalarTypeToUnsignedChar();
        imageImport->SetNumberOfScalarComponents(3);  // 3 通道（RGB）
    }
    else if (mat.type() == CV_8UC1) {
        imageImport->SetDataScalarTypeToUnsignedChar();
        imageImport->SetNumberOfScalarComponents(1);  // 1 通道（灰度）
    }
    else {
        std::cerr << "Unsupported image type" << std::endl;
        return nullptr;
    }

    // 复制 OpenCV 图像数据到 VTK
    imageImport->SetImportVoidPointer(mat.data);
    imageImport->Update();

    // 返回转换后的 vtkImageData
    return imageImport->GetOutput();
}
