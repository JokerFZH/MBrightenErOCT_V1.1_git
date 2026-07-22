#include "vtkTestProgressFilter.h"
#include "vtkObjectFactory.h"
#include "vtkStreamingDemandDrivenPipeline.h"
#include "vtkInformationVector.h"
#include "vtkInformation.h"
#include "vtkDataObject.h"
#include "vtkSmartPointer.h"
#include "vtkImageData.h"

#include "vtkPointData.h"
#include "vtkCellData.h"
#include "vtkDataArray.h"
#include "vtkUnsignedCharArray.h"
vtkStandardNewMacro(vtkTestProgressFilter);

int vtkTestProgressFilter::RequestData(vtkInformation* request,
    vtkInformationVector** inputVector,
    vtkInformationVector* outputVector)
{
    int* inExt;
    vtkInformation* inInfo = inputVector[0]->GetInformationObject(0);
    vtkInformation* outInfo = outputVector->GetInformationObject(0);



    vtkImageData* outData = vtkImageData::SafeDownCast(outInfo->Get(vtkDataObject::DATA_OBJECT()));
    vtkImageData* inData = vtkImageData::SafeDownCast(inInfo->Get(vtkDataObject::DATA_OBJECT()));

    inExt = inData->GetExtent();

    vtkIdType dim[3];
    inData->GetDimensions(dim);


    vtkDataArray* data = inData->GetPointData()->GetScalars();


    //int ddd = data->GetNumberOfTuples();
    //for (int i = 0; i < dim[0]*dim[1]* dim[2]/2; ++i)
    //{
    //    double in = data->GetTuple1(i);
    //    data->SetTuple1(i, 25);
    //}

    //outData->SetExtent(inExt);
   // outData->GetPointData()->SetScalars(data);
    outData->GetPointData()->PassData(inData->GetPointData());
    outData->GetCellData()->PassData(inData->GetCellData());




    return 1; //this->Superclass::RequestData(request, inputVector, outputVector);
}

//int vtkTestProgressFilter::RequestInformation(vtkInformation* vtkNotUsed(request),
//    vtkInformationVector** inputVector, vtkInformationVector* outputVector)
//{
//    double spacing[3];
//    double origin[3];
//    int wholeExt[6];
//
//    vtkInformation* inInfo = inputVector[0]->GetInformationObject(0);
//    vtkInformation* outInfo = outputVector->GetInformationObject(0);
//
//    inInfo->Get(vtkStreamingDemandDrivenPipeline::WHOLE_EXTENT(), wholeExt);
//    inInfo->Get(vtkDataObject::SPACING(), spacing);
//    inInfo->Get(vtkDataObject::ORIGIN(), origin);
//
//    return 1;
//}

void vtkTestProgressFilter::PrintSelf(ostream& os, vtkIndent indent)
{
    this->Superclass::PrintSelf(os, indent);
}