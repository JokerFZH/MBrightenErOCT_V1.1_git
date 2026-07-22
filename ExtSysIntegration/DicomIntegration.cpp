#include "pch.h"
#include "DicomIntegration.h"

#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dctk.h"
#include "dcmtk/dcmimgle/dcmimage.h"
int DicomIntegration::SaveFile(unsigned char* data, int cols, int rows)
{

    // 使用 OpenCV 加载图像
//    const char* imageFileName = "input_image.png"; // 输入图像文件
  //  cv::Mat image = cv::imread(imageFileName, cv::IMREAD_GRAYSCALE); // 以灰度模式加载
    //if (image.empty()) {
    //    std::cerr << "Error: cannot load image file: " << imageFileName << std::endl;
    //    return 1;
    //}

    // 创建一个新的 DICOM 文件
    DcmFileFormat fileformat;
    DcmDataset* dataset = fileformat.getDataset();

    // 设置必要的 DICOM 标签
    dataset->putAndInsertString(DCM_PatientName, "John Doe");
    dataset->putAndInsertString(DCM_PatientID, "123456");
    dataset->putAndInsertString(DCM_StudyDate, "20230101");
    dataset->putAndInsertString(DCM_StudyTime, "120000");
    dataset->putAndInsertString(DCM_Modality, "OT");
    dataset->putAndInsertString(DCM_SOPClassUID, UID_SecondaryCaptureImageStorage);
    dataset->putAndInsertString(DCM_SOPInstanceUID, UID_SecondaryCaptureImageStorage);

    // 设置图像相关的 DICOM 标签
    dataset->putAndInsertUint16(DCM_SamplesPerPixel, 1); // 单通道图像
    dataset->putAndInsertUint16(DCM_Rows, rows);
    dataset->putAndInsertUint16(DCM_Columns, cols);
    dataset->putAndInsertUint16(DCM_BitsAllocated, 8);
    dataset->putAndInsertUint16(DCM_BitsStored, 8);
    dataset->putAndInsertUint16(DCM_HighBit, 7);
    dataset->putAndInsertString(DCM_PhotometricInterpretation, "MONOCHROME2");

    // 将图像数据写入 DICOM 文件
    dataset->putAndInsertUint8Array(DCM_PixelData, data, rows * cols);

    // 保存 DICOM 文件
    const char* outputFileName = "output_image.dcm";
    OFCondition status = fileformat.saveFile(outputFileName, EXS_LittleEndianExplicit);
    if (status.good()) {
        std::cout << "DICOM file saved successfully: " << outputFileName << std::endl;
    }
    else {
        std::cerr << "Error: cannot save DICOM file: " << status.text() << std::endl;
    }

 
    return 0;
}