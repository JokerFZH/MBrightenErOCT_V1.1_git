#include "vtkImageDataToFilter.h"
#include "vtkObjectFactory.h"
#include "vtkDataObject.h"

#include "vtkInformationVector.h"
#include "vtkInformation.h"
#include "vtkStreamingDemandDrivenPipeline.h"

vtkStandardNewMacro(vtkImageDataToFilter);

vtkImageDataToFilter::vtkImageDataToFilter()
{
    m_imageData = nullptr;
}
vtkImageDataToFilter::~vtkImageDataToFilter()
{

}

void vtkImageDataToFilter::SetInputData(vtkImageData* data)
{
    m_imageData = data;
};

void vtkImageDataToFilter::SetDimensions(int dim[3])
{
    this->DataExtent[0] = 0;
    this->DataExtent[1] = dim[0] - 1;
    this->DataExtent[2] = 0;
    this->DataExtent[3] = dim[1] - 1;
    this->DataExtent[4] = 0;
    this->DataExtent[5] = dim[2] - 1;
}

int vtkImageDataToFilter::RequestInformation(vtkInformation* request, vtkInformationVector** inputVector,
    vtkInformationVector* outputVector)
{
    vtkInformation* outInfo = outputVector->GetInformationObject(0);
    
    if (m_imageData != nullptr)
    {
        int dim[3];

        m_imageData->GetDimensions(dim);
        this->DataExtent[0] = 0;
        this->DataExtent[1] = dim[0] - 1;
        this->DataExtent[2] = 0;
        this->DataExtent[3] = dim[1] - 1;
        this->DataExtent[4] = 0;
        this->DataExtent[5] = dim[2] - 1;
    }

    DataSpacing[0] = 1;
    DataSpacing[1] = 1;
    DataSpacing[2] = 1;

    DataOrigin[0] = 0;
    DataOrigin[1] = 0;
    DataOrigin[2] = 0;

    DataScalarType = VTK_UNSIGNED_CHAR;
    NumberOfScalarComponents = 1;//
    outInfo->Set(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT(), this->DataExtent, 6);
    outInfo->Set(vtkDataObject::SPACING(), this->DataSpacing, 3);
    outInfo->Set(vtkDataObject::ORIGIN(), this->DataOrigin, 3);
    outInfo->Set(vtkDataObject::DIRECTION(), this->DataDirection, 9);
    vtkDataObject::SetPointDataActiveScalarInfo(
        outInfo, this->DataScalarType, this->NumberOfScalarComponents);

    return 1;
}

void vtkImageDataToFilter::ExecuteDataWithInformation(vtkDataObject* out, vtkInformation* outInfo)
{
    vtkImageData* ReaderImageData = this->AllocateOutputData(out, outInfo);
    
    if (m_imageData != nullptr)
    {
        int dim[3];
        m_imageData->GetDimensions(dim);
        memcpy(ReaderImageData->GetScalarPointer(), m_imageData->GetScalarPointer(), ((unsigned long long)  dim[0]) * dim[1] * dim[2]);
    }
   // int dd=90;
}

//vtkTypeBool vtkImageDataToFilter::ProcessRequest(
//    vtkInformation* request, vtkInformationVector** inInfo, vtkInformationVector* outInfo)
//{
//    return vtkImageAlgorithm::ProcessRequest(request, inInfo, outInfo);
//// return true;
//}