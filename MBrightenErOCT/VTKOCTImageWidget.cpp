#include "VTKOCTImageWidget.h"

#include "VTKOCTImageInteractor.h"

#include <QPixmap>
#include <QImage>

#include <vtkRenderer.h>
#include <vtkImageActor.h>
#include <vtkRenderWindow.h>
#include <vtkImageFlip.h>
#include <vtkSmartPointer.h>
#include <vtkImageImport.h>
#include <vtkImageData.h>
#include <vtkInteractorStyleImage.h>
#include <vtkImageMapper3D.h>

#include "../3D-Viewer/vtkOCTDataReader.h"

VTKOCTImageWidget::VTKOCTImageWidget(QWidget* parent)
	: QVTKOpenGLNativeWidget(parent)
	, p_renderer(nullptr)
	, p_imageActor(nullptr)
{
	InitVTKComplete();
}

VTKOCTImageWidget::~VTKOCTImageWidget()
{
	if (p_renderer)
		p_renderer->Delete();

	if (p_imageActor)
		p_imageActor->Delete();

	if (p_imageData)
		p_imageData->Delete();

	if (p_Interactor)
		p_Interactor->Delete();
}

void VTKOCTImageWidget::LoadTiffImage(cv::Mat mat)
{
	/*if (!mat.isContinuous())
		return;

	vtkSmartPointer<vtkImageImport> importer = vtkSmartPointer<vtkImageImport>::New();
	importer->SetDataSpacing(1, 1, 1);
	importer->SetDataOrigin(0, 0, 0);

	if (mat.type() == CV_8UC1) {  
		importer->SetDataScalarTypeToUnsignedChar();
		importer->SetNumberOfScalarComponents(1);
	}
	else if (mat.type() == CV_8UC3) { 
		importer->SetDataScalarTypeToUnsignedChar();
		importer->SetNumberOfScalarComponents(3);
	}
	else {
		return;
	}

	importer->SetWholeExtent(0, mat.cols - 1, 0, mat.rows - 1, 0, 0);
	importer->SetDataExtentToWholeExtent();

	importer->SetImportVoidPointer(mat.data);
	importer->Update();

	vtkSmartPointer<vtkImageFlip> flipFilter = vtkSmartPointer<vtkImageFlip>::New();
	flipFilter->SetInputConnection(importer->GetOutputPort());
	flipFilter->SetFilteredAxis(1);  
	flipFilter->Update();

	p_imageData->ShallowCopy(flipFilter->GetOutput());
	p_imageActor->SetInputData(p_imageData);

	interactor()->Render();*/

	// 添加输入数据验证=======================================
	if (mat.empty() || !mat.isContinuous())
	{
		//qWarning() << "VTKOCTImageWidget::LoadTiffImage - 输入图像数据无效";
		return;
	}

	// 确保VTK对象已正确初始化
	if (!p_imageActor || !p_imageData)
	{
		//qWarning() << "VTKOCTImageWidget::LoadTiffImage - VTK对象未初始化";
		return;
	}

	vtkSmartPointer<vtkImageImport> importer = vtkSmartPointer<vtkImageImport>::New();
	importer->SetDataSpacing(1, 1, 1);
	importer->SetDataOrigin(0, 0, 0);

	if (mat.type() == CV_8UC1) {
		importer->SetDataScalarTypeToUnsignedChar();
		importer->SetNumberOfScalarComponents(1);
	}
	else if (mat.type() == CV_8UC3) {
		importer->SetDataScalarTypeToUnsignedChar();
		importer->SetNumberOfScalarComponents(3);
	}
	else {
		//qWarning() << "VTKOCTImageWidget::LoadTiffImage - 不支持的图像格式:" << mat.type();
		return;
	}

	importer->SetWholeExtent(0, mat.cols - 1, 0, mat.rows - 1, 0, 0);
	importer->SetDataExtentToWholeExtent();
	importer->SetImportVoidPointer(mat.data);

	// 添加错误检查
	try {
		importer->Update();
	}
	catch (const std::exception& e) {
		//qWarning() << "VTKOCTImageWidget::LoadTiffImage - 图像导入失败:" << e.what();
		return;
	}

	vtkSmartPointer<vtkImageFlip> flipFilter = vtkSmartPointer<vtkImageFlip>::New();
	flipFilter->SetInputConnection(importer->GetOutputPort());
	flipFilter->SetFilteredAxis(1);

	try {
		flipFilter->Update();
	}
	catch (const std::exception& e) {
		//qWarning() << "VTKOCTImageWidget::LoadTiffImage - 图像翻转失败:" << e.what();
		return;
	}

	// 确保数据复制成功
	if (flipFilter->GetOutput() && flipFilter->GetOutput()->GetNumberOfPoints() > 0)
	{
		p_imageData->ShallowCopy(flipFilter->GetOutput());
		p_imageActor->SetInputData(p_imageData);

		// 强制更新渲染
		if (interactor())
		{
			//interactor()->Render();
			// 重置相机以适应新图像
			if (m_initCameara1)
			{
				p_renderer->ResetCamera();
			}
			m_initCameara1 = false;
			// 强制更新渲染
			renderWindow()->Render();
			interactor()->Render();
		}
	}
	else
	{
		//qWarning() << "VTKOCTImageWidget::LoadTiffImage - 处理后的图像数据无效";
		return;
	}
	//=================================================
}

void VTKOCTImageWidget::LoadTiffImage(QPixmap pm)
{
	/*QImage qImage = pm.toImage().convertToFormat(QImage::Format_ARGB32);
	if (qImage.isNull())
		return;

	vtkSmartPointer<vtkImageImport> importer = vtkSmartPointer<vtkImageImport>::New();
	importer->SetDataSpacing(1, 1, 1);
	importer->SetDataOrigin(0, 0, 0);
	importer->SetDataScalarTypeToUnsignedChar();
	importer->SetNumberOfScalarComponents(4);

	importer->SetWholeExtent(0, qImage.width() - 1, 0, qImage.height() - 1, 0, 0);
	importer->SetDataExtentToWholeExtent();

	importer->SetImportVoidPointer(qImage.bits());
	importer->Update();

	p_imageData->ShallowCopy(importer->GetOutput());

	p_imageActor->SetInputData(p_imageData);

	interactor()->Render();*/

	QImage qImage = pm.toImage().convertToFormat(QImage::Format_ARGB32);
	if (qImage.isNull())
		return;

	vtkSmartPointer<vtkImageImport> importer = vtkSmartPointer<vtkImageImport>::New();
	importer->SetDataSpacing(1, 1, 1);
	importer->SetDataOrigin(0, 0, 0);
	importer->SetDataScalarTypeToUnsignedChar();
	importer->SetNumberOfScalarComponents(4);

	importer->SetWholeExtent(0, qImage.width() - 1, 0, qImage.height() - 1, 0, 0);
	importer->SetDataExtentToWholeExtent();
	importer->SetImportVoidPointer(qImage.bits());
	importer->Update();

	p_imageData->ShallowCopy(importer->GetOutput());
	p_imageActor->SetInputData(p_imageData);

	// 重置相机以适应新图像
	if (m_initCameara2)
	{
		p_renderer->ResetCamera();
	}
	m_initCameara2 = false;

	// 强制更新渲染
	renderWindow()->Render();
	interactor()->Render();
}

void VTKOCTImageWidget::RemoveTiffImage()
{
	p_renderer->RemoveActor(p_imageActor);
	renderWindow()->Render();
}

void VTKOCTImageWidget::InitVTKComplete()
{
	/*p_imageActor = vtkImageActor::New();

	p_renderer = vtkRenderer::New();
	p_renderer->AddActor(p_imageActor);

	p_imageData = vtkImageData::New();

	renderWindow()->AddRenderer(p_renderer);

	p_Interactor = VTKOCTImageInteractor::New();
	interactor()->SetInteractorStyle(p_Interactor);
	interactor()->Initialize();*/

	// 确保VTK对象正确创建==================================
	if (!p_imageActor)
	{
		p_imageActor = vtkImageActor::New();
	}

	if (!p_renderer)
	{
		p_renderer = vtkRenderer::New();
		p_renderer->AddActor(p_imageActor);
	}

	if (!p_imageData)
	{
		p_imageData = vtkImageData::New();
		// 设置初始的空图像数据
		p_imageData->SetDimensions(1, 1, 1);
		p_imageData->AllocateScalars(VTK_UNSIGNED_CHAR, 1);
		p_imageActor->SetInputData(p_imageData);
	}

	if (!renderWindow())
	{
		//qWarning() << "VTKOCTImageWidget::InitVTKComplete - 渲染窗口未初始化";
		return;
	}

	renderWindow()->AddRenderer(p_renderer);

	if (!p_Interactor)
	{
		p_Interactor = VTKOCTImageInteractor::New();
	}

	if (interactor())
	{
		interactor()->SetInteractorStyle(p_Interactor);
		interactor()->Initialize();
	}
	else
	{
		//qWarning() << "VTKOCTImageWidget::InitVTKComplete - 交互器未初始化";
		return;
	}
	
	// 重置相机以正确显示图像
	p_renderer->ResetCamera();

	// 确保渲染窗口正确初始化
	renderWindow()->Render();
	//===========================================

}
