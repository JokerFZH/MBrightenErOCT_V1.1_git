#pragma once

#include <vtkCommand.h>
#include <vtkTextActor3D.h> 

class BiDimensionalWidgetCallback : public vtkCommand
{
public:

	static BiDimensionalWidgetCallback* New();
	vtkTypeMacro(BiDimensionalWidgetCallback, vtkCommand);
	void SetTextActor(vtkTextActor3D* actor) { m_textActor = actor; }

	void SetXSpacing(double spacing);
	void SetYSpacing(double spacing);
	void SetLineNumber(int num);

	void Execute(vtkObject* caller, unsigned long eventId, void*) override;
private:
	//double xSpacing = 0.0033;  
	//double ySpacing = 0.0033; 
	double xSpacing = 1.0;
	double ySpacing = 1.0;
	int lineNumber = 0;
	vtkTextActor3D* m_textActor = nullptr;
};