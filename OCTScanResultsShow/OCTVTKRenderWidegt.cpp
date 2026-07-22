#include "OCTVTKRenderWidegt.h"

#include <vtkRenderer.h>

OCTVTKRenderWidegt::OCTVTKRenderWidegt(QWidget* parent)
	: QVTKOpenGLNativeWidget(parent)
	, p_Renderer(nullptr)
{
}

OCTVTKRenderWidegt::~OCTVTKRenderWidegt()
{
	if (p_Renderer)
		p_Renderer->Delete();
}

void OCTVTKRenderWidegt::InitVTKWidget()
{
	p_Renderer = vtkRenderer::New();


	interactor()->Render();
}
