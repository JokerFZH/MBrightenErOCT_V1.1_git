#pragma once

#include <QVTKOpenGLNativeWidget.h>

#include "opencv.hpp"

class vtkOCTDataReader;
class vtkRenderer;
class vtkImageActor;
class vtkImageData;
class VTKOCTImageInteractor;

class VTKOCTImageWidget  : public QVTKOpenGLNativeWidget
{
	Q_OBJECT

public:
	VTKOCTImageWidget(QWidget* parent = nullptr);
	~VTKOCTImageWidget();

public:
	void LoadTiffImage(cv::Mat mat);
	void LoadTiffImage(QPixmap pm);

	void RemoveTiffImage();

	void InitVTKComplete();

private:
	bool m_initCameara1 = true;
	bool m_initCameara2 = true;

private:
	vtkRenderer* p_renderer;

	vtkImageActor* p_imageActor;

	vtkImageData* p_imageData;

	VTKOCTImageInteractor* p_Interactor;
};
