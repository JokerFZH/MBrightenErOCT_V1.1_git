#pragma once
#include "vtkImageAlgorithm.h"

class vtkTestProgressFilter :
    public vtkImageAlgorithm
{
public:
    static vtkTestProgressFilter* New();

    vtkTypeMacro(vtkTestProgressFilter, vtkImageAlgorithm);
    void PrintSelf(ostream& os, vtkIndent indent) override;
protected:
    vtkTestProgressFilter() {}
    ~vtkTestProgressFilter() {}

    //int RequestInformation(vtkInformation*, vtkInformationVector**, vtkInformationVector*) override;
    int RequestData(vtkInformation*, vtkInformationVector**, vtkInformationVector*) override;

};

