#pragma once

#include <vtkInteractorStyleImage.h>

class VTKOCTImageInteractor  : public vtkInteractorStyleImage
{
public:
	static VTKOCTImageInteractor* New();
	vtkTypeMacro(VTKOCTImageInteractor, vtkInteractorStyleImage);

protected:
	virtual void OnLeftButtonDown() override;
	virtual void OnLeftButtonUp() override;
	virtual void OnRightButtonDown() override;
	virtual void OnRightButtonUp() override;


protected:
	VTKOCTImageInteractor();
	~VTKOCTImageInteractor();
};
