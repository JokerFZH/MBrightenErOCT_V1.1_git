#pragma once

#include <vtkCommand.h>
#include <vtkRenderWindowInteractor.h>

class DistanceWidgetCallBack  : public vtkCommand
{
public:

	static DistanceWidgetCallBack* New();
	vtkTypeMacro(DistanceWidgetCallBack, vtkCommand);

	void SetXSpacing(double spacing);
	void SetYSpacing(double spacing);
	void SetLineNumber(int num);
	void SetInteractor(vtkRenderWindowInteractor* interactor);

	void Execute(vtkObject* caller, unsigned long eventId, void*) override;
private:
	//double xSpacing = 0.0033;  
	//double ySpacing = 0.0033; 
	double xSpacing = 1.0;  
	double ySpacing = 1.0; 
	int lineNumber = 0;
	vtkRenderWindowInteractor* m_interactor = nullptr;
};
