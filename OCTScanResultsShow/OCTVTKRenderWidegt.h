#pragma once

#include <QVTKOpenGLNativeWidget.h>

class vtkRenderer;

class OCTVTKRenderWidegt : public QVTKOpenGLNativeWidget
{
public:
	OCTVTKRenderWidegt(QWidget* parent = nullptr);
	~OCTVTKRenderWidegt();

private:
	//³õÊ¼»¯vtk´°¿Ú
	void InitVTKWidget();

private:
	vtkRenderer* p_Renderer;
};
