#pragma once

#include <vtkInteractorStyleImage.h>
#include <vtkCommand.h>
#include <vtkSmartPointer.h>
#include <vtkDistanceWidget.h>
#include <vtkAngleWidget.h>
#include <vtkBiDimensionalWidget.h>
#include <vtkGenericRenderWindowInteractor.h>

class vtkPoints;
class vtkActor2D;
class vtkTextActor;
class vtkGenericRenderWindowInteractor;

class VTKTiffOperaInteractor : public vtkInteractorStyleImage
{
public:  
	static VTKTiffOperaInteractor* New();
	vtkTypeMacro(VTKTiffOperaInteractor, vtkInteractorStyleImage);

protected:
	virtual void OnLeftButtonDown() override;
	virtual void OnRightButtonDown() override;
	virtual void OnMouseMove() override;

protected:
	VTKTiffOperaInteractor();
	~VTKTiffOperaInteractor();

public:
	void SetCurrentRender(vtkRenderer* renderer);

	void SetMeasureMode(int mode);

	// 设置交互器
	void SetInteractor(vtkSmartPointer<vtkGenericRenderWindowInteractor> interactor);

	// 清除所有测量
	void ClearAllMeasurements();

private:
	int m_CurrentMode;
	vtkSmartPointer<vtkGenericRenderWindowInteractor> m_Interactor;

	// 测量工具
	vtkSmartPointer<vtkDistanceWidget> m_DistanceWidget;
	vtkSmartPointer<vtkAngleWidget> m_AngleWidget;
	vtkSmartPointer<vtkBiDimensionalWidget> m_BidimensionalWidget;

	// 初始化测量工具
	void InitializeDistanceWidget();
	void InitializeAngleWidget();
	void InitializeBidimensionalWidget();

private:
	VTKTiffOperaInteractor(const VTKTiffOperaInteractor&) = delete;
	void operator=(const VTKTiffOperaInteractor&) = delete;
};
