#pragma once
#include <vtkImageReader.h>
class vtkOCTMemoryRead :
    public vtkImageReader
{
public:
    static vtkOCTMemoryRead* New();
    vtkTypeMacro(vtkOCTMemoryRead, vtkImageAlgorithm);
    //void PrintSelf(ostream& os, vtkIndent indent) override;


    /**
     * Reads the DEM Type A record to compute the extent, origin and
     * spacing of the image data. The number of scalar components is set
     * to 1 and the output scalar type is VTK_FLOAT.
     */
protected:

    vtkOCTMemoryRead();
    ~vtkOCTMemoryRead() override;

    //int RequestInformation(vtkInformation*, vtkInformationVector**, vtkInformationVector*) override;

    //int RequestData(vtkInformation* request, vtkInformationVector** inputVector,
    //    vtkInformationVector* outputVector) override;

    int RequestInformation(vtkInformation* request, vtkInformationVector** inputVector,
        vtkInformationVector* outputVector) override;

    //void ExecuteDataWithInformation(vtkDataObject* data, vtkInformation* outInfo) override;
    void ExecuteDataWithInformation(vtkDataObject* out, vtkInformation* outInfo) override;


private:
    vtkOCTMemoryRead(const vtkOCTMemoryRead&) = delete;
    void operator=(const vtkOCTMemoryRead&) = delete;
};

