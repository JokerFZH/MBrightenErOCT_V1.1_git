#pragma once

#include <QVTKOpenGLNativeWidget.h>
#include <QObject>
#include <vtkSmartPointer.h>

class vtkOCTDataReader;
class vtkRenderer;
class vtkImageActor;
class VTKTiffOperaInteractor;
class vtkGenericRenderWindowInteractor;

class VTKTiffOperaWidegt  : public QVTKOpenGLNativeWidget
{
	Q_OBJECT

public:
	VTKTiffOperaWidegt(QWidget *parent = nullptr);
	~VTKTiffOperaWidegt();

public:
	void LoadTiffImage(const QString& path);

	void RemoveTiffImage();

	void SetMeasureMode(int mode);

	void ClearMeasurements();

private:
	void InitVTKComplete();

private:
	vtkOCTDataReader* p_octdataReader;

	vtkRenderer* p_renderer;

	vtkImageActor* p_imageActor;

	VTKTiffOperaInteractor* p_tiffInteractor;
};
