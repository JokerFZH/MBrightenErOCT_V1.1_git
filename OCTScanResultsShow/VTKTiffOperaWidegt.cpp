#include "VTKTiffOperaWidegt.h"

#include <vtkImageReader.h>
#include <vtkRenderer.h>
#include <vtkImageActor.h>
#include <vtkImageMapper3D.h>
#include <vtkImageMapper.h>
#include <vtkRenderWindow.h>
#include <vtkCamera.h>
#include <vtkSmartPointer.h>
#include <vtkImageFlip.h>
#include <vtkImageData.h>
#include <vtkImageViewer2.h>

#include "VTKTiffOperaInteractor.h"

#include "../3D-Viewer/vtkOCTDataReader.h"

VTKTiffOperaWidegt::VTKTiffOperaWidegt(QWidget *parent)
	: QVTKOpenGLNativeWidget(parent)
	, p_octdataReader(nullptr)
	, p_renderer(nullptr)
	, p_imageActor(nullptr)
	, p_tiffInteractor(nullptr)
{
	InitVTKComplete();
}

VTKTiffOperaWidegt::~VTKTiffOperaWidegt()
{
	if (p_octdataReader)
		p_octdataReader->Delete();

	if (p_renderer)
		p_renderer->Delete();

	if (p_imageActor)
		p_imageActor->Delete();

	if (p_tiffInteractor)
		p_tiffInteractor->Delete();
}

void VTKTiffOperaWidegt::LoadTiffImage(const QString& path)
{
	RemoveTiffImage();

	QString filepath = path;
	p_octdataReader->SetFileName(filepath.toStdString().c_str());
	p_octdataReader->Update();

	vtkSmartPointer<vtkImageFlip> flipFilter = vtkSmartPointer<vtkImageFlip>::New();
	flipFilter->SetInputConnection(p_octdataReader->GetOutputPort());
	//·­×ª
	flipFilter->SetFilteredAxis(1);
	flipFilter->Update();

	p_imageActor->SetInputData(flipFilter->GetOutput());
	p_renderer->AddActor(p_imageActor);

	p_renderer->ResetCamera();
	renderWindow()->Render();
}

void VTKTiffOperaWidegt::RemoveTiffImage()
{
	p_renderer->RemoveActor(p_imageActor);
	renderWindow()->Render();
}

void VTKTiffOperaWidegt::SetMeasureMode(int mode)
{
	p_tiffInteractor->SetMeasureMode(mode);
}

void VTKTiffOperaWidegt::ClearMeasurements()
{
	if (p_tiffInteractor)
		p_tiffInteractor->ClearAllMeasurements();
}

void VTKTiffOperaWidegt::InitVTKComplete()
{
	p_octdataReader = vtkOCTDataReader::New();
	p_octdataReader->SetReadertype(1);

	p_imageActor = vtkImageActor::New();

	p_renderer = vtkRenderer::New();
	//renderWindow()->AddRenderer(p_renderer);
	vtkRenderWindow* rw = this->renderWindow();
	rw->AddRenderer(p_renderer);

	vtkSmartPointer<vtkGenericRenderWindowInteractor> interactor = vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
	interactor->SetRenderWindow(rw);


	p_tiffInteractor = VTKTiffOperaInteractor::New();
	p_tiffInteractor->SetInteractor(interactor);
	p_tiffInteractor->SetCurrentRender(p_renderer);

	// ÉèÖÃ½»»¥Æ÷
	this->setRenderWindow(rw);
	rw->SetInteractor(interactor);
	interactor->Initialize();

	interactor->SetInteractorStyle(p_tiffInteractor);
}
