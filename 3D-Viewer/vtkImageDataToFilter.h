#pragma once
#include "vtkAlgorithm.h"

#include "vtkImageAlgorithm.h"
#include "vtkImageReader.h"
#include "vtkImageData.h"

class vtkImageDataToFilter :    public vtkImageReader
{
public:

    static vtkImageDataToFilter* New();
    vtkTypeMacro(vtkImageDataToFilter, vtkImageReader);

    void SetInputData(vtkImageData* data);

    void SetDimensions(int dim[3]);
protected:
    vtkImageDataToFilter();
    ~vtkImageDataToFilter() override;

    vtkImageData* m_imageData;

    int RequestInformation(vtkInformation* request, vtkInformationVector** inputVector,
        vtkInformationVector* outputVector) override;

    void ExecuteDataWithInformation(vtkDataObject* out, vtkInformation* outInfo) override;

    //virtual vtkTypeBool ProcessRequest(
    //    vtkInformation* request, vtkInformationVector** inInfo, vtkInformationVector* outInfo) override;
private:
    vtkImageDataToFilter(const vtkImageDataToFilter&) = delete;
    void operator=(const vtkImageDataToFilter&) = delete;
};

