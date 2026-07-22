#include "VTKTiffOperaInteractor.h"
#include <vtkObjectFactory.h>

#include <vtkImageViewer2.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleImage.h>
#include <vtkRenderer.h>
#include <vtkActor2D.h>
#include <vtkLineSource.h>
#include <vtkPolyDataMapper2D.h>
#include <vtkProperty2D.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkMath.h>
#include <vtkPolygon.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkCoordinate.h>
#include <vtkAlgorithmOutput.h>
#include <vtkMapper2D.h>
#include <vtkDistanceRepresentation2D.h>
#include <vtkAxisActor2D.h>
#include <vtkAngleRepresentation2D.h>
#include <vtkLeaderActor2D.h>
#include <vtkBiDimensionalRepresentation2D.h>
#include <vtkDistanceWidget.h>

vtkStandardNewMacro(VTKTiffOperaInteractor);
VTKTiffOperaInteractor::VTKTiffOperaInteractor()
{

}

VTKTiffOperaInteractor::~VTKTiffOperaInteractor()
{

}

void VTKTiffOperaInteractor::SetMeasureMode(int mode)
{
    if (m_CurrentMode == mode)
        return;

    switch (m_CurrentMode) {
    case 1:
        if (m_DistanceWidget) m_DistanceWidget->Off();
        break;
    case 2:
        if (m_AngleWidget) m_AngleWidget->Off();
        break;
    case 3:
        if (m_BidimensionalWidget) m_BidimensionalWidget->Off();
        break;
    default:
        break;
    }

    m_CurrentMode = mode;

    switch (m_CurrentMode) {
    case 1:
        InitializeDistanceWidget();
        m_DistanceWidget->On();
        break;
    case 2:
        InitializeAngleWidget();
        m_AngleWidget->On();
        break;
    case 3:
        InitializeBidimensionalWidget();
        m_BidimensionalWidget->On();
        break;
    default:
        break;
    }

    if (m_Interactor)
        m_Interactor->Render();
}

void VTKTiffOperaInteractor::SetInteractor(vtkSmartPointer<vtkGenericRenderWindowInteractor> interactor)
{
	m_Interactor = interactor;
	this->vtkInteractorStyleImage::SetInteractor(interactor);

    // 初始化所有测量工具
    InitializeDistanceWidget();
    InitializeAngleWidget();
    InitializeBidimensionalWidget();
}

void VTKTiffOperaInteractor::ClearAllMeasurements()
{
    if (m_DistanceWidget) m_DistanceWidget->Off();
    if (m_AngleWidget) m_AngleWidget->Off();
    if (m_BidimensionalWidget) m_BidimensionalWidget->Off();

    m_CurrentMode = 0;

    if (m_Interactor)
        m_Interactor->Render();
}

void VTKTiffOperaInteractor::SetCurrentRender(vtkRenderer* renderer)
{
	this->CurrentRenderer = renderer;
}

void VTKTiffOperaInteractor::OnLeftButtonDown()
{
    vtkInteractorStyleImage::OnLeftButtonDown();
}

void VTKTiffOperaInteractor::OnRightButtonDown()
{
    vtkInteractorStyleImage::OnRightButtonDown();
}

void VTKTiffOperaInteractor::OnMouseMove()
{
    vtkInteractorStyleImage::OnMouseMove();   
}

void VTKTiffOperaInteractor::InitializeDistanceWidget()
{
    if (!m_DistanceWidget)
    {
        m_DistanceWidget = vtkSmartPointer<vtkDistanceWidget>::New();
        m_DistanceWidget->SetInteractor(m_Interactor);

        vtkSmartPointer<vtkDistanceRepresentation2D> distanceRep =
            vtkSmartPointer<vtkDistanceRepresentation2D>::New();
        m_DistanceWidget->SetRepresentation(distanceRep);

        // 设置样式
        distanceRep->SetLabelFormat("Distance: %-#6.3g px");

        vtkAxisActor2D* axis = distanceRep->GetAxis();
        axis->GetProperty()->SetColor(0, 1, 0); // 绿色

        //auto textProperty = vtkSmartPointer<vtkTextProperty>::New();
        //textProperty->SetColor(0, 1, 0);
        //textProperty->SetFontSize(12);
        //textProperty->SetFontFamilyAsString("Segoe UI");
        //axis->SetTitleTextProperty(textProperty);
        vtkTextProperty* textProp = distanceRep->GetAxis()->GetTitleTextProperty();
        textProp->SetColor(0, 1, 0);
        textProp->SetFontSize(14);
        textProp->SetFontFamilyToArial();
    }
}

void VTKTiffOperaInteractor::InitializeAngleWidget()
{
    if (!m_AngleWidget)
    {
        m_AngleWidget = vtkSmartPointer<vtkAngleWidget>::New();
        m_AngleWidget->SetInteractor(m_Interactor);

        vtkSmartPointer<vtkAngleRepresentation2D> angleRep =
            vtkSmartPointer<vtkAngleRepresentation2D>::New();
        m_AngleWidget->SetRepresentation(angleRep);

        // 设置样式
        angleRep->SetLabelFormat("Angle: %-#6.3g");
        angleRep->GetRay1()->GetProperty()->SetColor(1, 0, 0); // 红色
        angleRep->GetRay1()->GetProperty()->SetLineWidth(2);
        angleRep->GetRay2()->GetProperty()->SetColor(1, 0, 0);
        angleRep->GetRay2()->GetProperty()->SetLineWidth(2);
        angleRep->GetArc()->GetProperty()->SetColor(1, 0, 0);
        angleRep->GetArc()->GetProperty()->SetLineWidth(2);

        //auto textProperty = angleRep->GetArc()->GetLabelTextProperty();
        //textProperty->SetColor(1, 0, 0);
        //textProperty->SetFontSize(12);
        //textProperty->SetFontFamilyAsString("Segoe UI");
        vtkTextProperty* textProp = angleRep->GetArc()->GetLabelTextProperty();
        textProp->SetColor(1, 0, 0);
        textProp->SetFontSize(14);
        textProp->SetFontFamilyToArial();
    }
}

void VTKTiffOperaInteractor::InitializeBidimensionalWidget()
{
    if (!m_BidimensionalWidget)
    {
        m_BidimensionalWidget = vtkSmartPointer<vtkBiDimensionalWidget>::New();
        m_BidimensionalWidget->SetInteractor(m_Interactor);
        m_BidimensionalWidget->CreateDefaultRepresentation();

        vtkBiDimensionalRepresentation2D* rep =
            static_cast<vtkBiDimensionalRepresentation2D*>(m_BidimensionalWidget->GetRepresentation());

        // 设置样式
        rep->SetLabelFormat("Dimensions: %-#6.3g px");
        rep->GetLineProperty()->SetColor(0, 0, 1); // 蓝色
        rep->GetLineProperty()->SetLineWidth(2);

        //auto textProperty = rep->GetTextProperty();
        //textProperty->SetColor(0, 0, 1);
        //textProperty->SetFontSize(12);
        //textProperty->SetFontFamilyAsString("Segoe UI");
        vtkTextProperty* textProp = rep->GetTextProperty();
        textProp->SetColor(0, 0, 1);
        textProp->SetFontSize(14);
        textProp->SetFontFamilyToArial();
    }
}
