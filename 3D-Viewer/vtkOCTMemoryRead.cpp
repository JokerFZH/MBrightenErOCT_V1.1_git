#include "vtkOCTMemoryRead.h"
#include "vtkObjectFactory.h"

#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkSmartPointer.h"
#include "vtkInformationVector.h"
#include "vtkInformation.h"
#include "vtkStreamingDemandDrivenPipeline.h"
#include "vtkPolyData.h"


#include "windows.h"

vtkStandardNewMacro(vtkOCTMemoryRead);

vtkOCTMemoryRead::vtkOCTMemoryRead()
{
   // static vtkSmartPointer<vtkImageData> outputVtkImage = vtkSmartPointer<vtkImageData>::New();
   // double spacing[3] = { 1, 1, 1 };
   // double origin[3] = { 0, 0, 0 };
   // int extent[6] = { 0, 799, 0, 799, 1, 99 };
   // auto numOfChannels = 1;
   // outputVtkImage->SetSpacing(spacing);
   // outputVtkImage->SetOrigin(origin);
   // outputVtkImage->SetExtent(extent);
   // outputVtkImage->SetDimensions(800, 800, 100);
   // outputVtkImage->AllocateScalars(VTK_UNSIGNED_CHAR, numOfChannels);
   // outputVtkImage->Modified();
   // AddInputData(outputVtkImage);
   // Update();
   //// Add
   // int dim[3];
   // //SetDimensions(800, 800, 100);
   //// SetSpacing(spacing);
   // //SetOrigin(origin);
   //// SetExtent(extent);

   // GetOutput()->GetDimensions(dim);
   // char* ddd =(char *) GetOutput()->GetScalarPointer();

   // SetNumberOfInputPorts(1);
   // //memcpy(outputVtkImage->GetScalarPointer(), tempCVImage.data, byte_count);
   // //for (int i = 0; i < 800 * 800 * 50; ++i)
   // //{
   // //    ddd[i] = 0x0;
   // //   // ddd++;
   // //}
}
vtkOCTMemoryRead::~vtkOCTMemoryRead()
{
    
}


//int vtkOCTMemoryRead::RequestData(vtkInformation* request, vtkInformationVector** inputVector,
//    vtkInformationVector* outputVector) 
//{
//	//vtkInformation* outInfo = outputVector->GetInformationObject(0);
//	//vtkPolyData* output = vtkPolyData::SafeDownCast(outInfo->Get(vtkDataObject::DATA_OBJECT()));
//	////output->SetPoints(newPoints);
//	////output->SetPolys(newPolys);
//	//output->Modified();
//
//	//newPolys->Delete();
//	//newLines->Delete();
//	//newPoints->Delete();
//
//    return 1;
//
//#if 0
//    // get the info objects
//     vtkInformation* outInfo = outputVector->GetInformationObject(0);
//
//     // if a list of file names is supplied, set slice extent
//     //if (this->FileNames && this->FileNames->GetNumberOfValues() > 0)
//     //{
//     //    this->DataExtent[4] = 0;
//     //    this->DataExtent[5] = this->FileNames->GetNumberOfValues() - 1;
//     //}
//     this->DataExtent[0] = 0;
//     this->DataExtent[1] = 799;
//     this->DataExtent[2] = 0;
//     this->DataExtent[3] = 799;
//     this->DataExtent[4] = 0;
//     this->DataExtent[5] = 10;
//     //outInfo->Set()
//     outInfo->Set(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT(), this->DataExtent, 6);
//     outInfo->Set(vtkDataObject::SPACING(), this->DataSpacing, 3);
//     outInfo->Set(vtkDataObject::ORIGIN(), this->DataOrigin, 3);
//     outInfo->Set(vtkDataObject::DIRECTION(), this->DataDirection, 9);
//
//    // vtkDataObject::SetPointDataActiveScalarInfo(
//      //   outInfo, this->DataScalarType, this->NumberOfScalarComponents);
//
//     outInfo->Set(CAN_PRODUCE_SUB_EXTENT(), 1);
//#endif
//    return 1;
//}



int vtkOCTMemoryRead::RequestInformation(
    vtkInformation* vtkNotUsed(request),
    vtkInformationVector** vtkNotUsed(inputVector),
    vtkInformationVector* outputVector)
{
    vtkInformation* outInfo = outputVector->GetInformationObject(0);
    //outInfo->Set(vtkAlgorithm::CAN_HANDLE_PIECE_REQUEST(), 1);

    //this->DataExtent[0] = 0;
    //this->DataExtent[1] = 799;
    //this->DataExtent[2] = 0;
    //this->DataExtent[3] = 799;
    //this->DataExtent[4] = 0;
    //this->DataExtent[5] = 599;
    //
    //outInfo->Set(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT(), this->DataExtent, 6);
    //outInfo->Set(vtkDataObject::SPACING(), this->DataSpacing, 3);
    //outInfo->Set(vtkDataObject::ORIGIN(), this->DataOrigin, 3);
    //outInfo->Set(vtkDataObject::DIRECTION(), this->DataDirection, 9);

    ////vtkDataObject::SetPointDataActiveScalarInfo(
    // //    outInfo, this->DataScalarType, this->NumberOfScalarComponents);

    //outInfo->Set(CAN_PRODUCE_SUB_EXTENT(), 1);
    return 1;
}

void vtkOCTMemoryRead::ExecuteDataWithInformation(vtkDataObject* output, vtkInformation* outInfo)
{
    // Get the data
    vtkImageData* m_imageData = this->AllocateOutputData(output, outInfo);
#define   HeadLen  256
#define PROCESS_NAME  L"OCTTOOL_MemoryShare"  //访问地址的标志，类似于字典中的key
    //打开共享的文件对象
    HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
    //判断句柄是否存在
    if (hFileMap_Handle == NULL)
    {
        return;
    }
    LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    // char szBuffer[INPUT_SIZE] = { 0 };
     //strcpy(szBuffer, (char*)lpBase);
    if (lpBase == NULL)
    {
        return;
    }
    int* head = (int*)lpBase;
    unsigned int cols, rows, k;
    cols = head[0];
    rows = head[1];
    k = head[2];
    int dim[3];
    m_imageData->GetDimensions(dim);
    if (head[0] != dim[0] || head[1] != dim[1] || head[2] != dim[2])
    {
        m_imageData->SetDimensions(head);
        m_imageData->AllocateScalars(VTK_UNSIGNED_CHAR, 1);
        m_imageData->SetOrigin(0, 0, 0);
    }
    memcpy(m_imageData->GetScalarPointer(), (char*)lpBase + HeadLen, cols * rows * k);
    UnmapViewOfFile(lpBase);
    CloseHandle(hFileMap_Handle);
    m_imageData->Modified();
}