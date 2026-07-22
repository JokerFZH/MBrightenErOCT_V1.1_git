#include "DistanceWidgetCallBack.h"
#include <vtkObjectFactory.h>

#include <vtkDistanceWidget.h>
#include <vtkDistanceRepresentation2D.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkAxisActor2D.h>
#include <vtkTextProperty.h>
#include <QDebug>

vtkStandardNewMacro(DistanceWidgetCallBack);
//DistanceWidgetCallBack::DistanceWidgetCallBack()
//{}
//
//DistanceWidgetCallBack::~DistanceWidgetCallBack()
//{}

void DistanceWidgetCallBack::SetXSpacing(double spacing)
{
	xSpacing = spacing;
}

void DistanceWidgetCallBack::SetYSpacing(double spacing)
{
	ySpacing = spacing;
}

void DistanceWidgetCallBack::SetLineNumber(int num)
{
	lineNumber = num;
}

void DistanceWidgetCallBack::SetInteractor(vtkRenderWindowInteractor* interactor)
{
    m_interactor = interactor;
}

void DistanceWidgetCallBack::Execute(vtkObject* caller, unsigned long eventId, void*)
{
    vtkDistanceWidget* widget = vtkDistanceWidget::SafeDownCast(caller);
    if (!widget) return;

    vtkDistanceRepresentation2D* rep = vtkDistanceRepresentation2D::SafeDownCast(widget->GetRepresentation());
    if (!rep) return;

    // 获取两点坐标（像素单位）
    double p1[3], p2[3];
    rep->GetPoint1WorldPosition(p1);
    rep->GetPoint2WorldPosition(p2);

    // 检测ctrl键状态并进行坐标修正
    if (m_interactor && m_interactor->GetControlKey())
    {
        double dx = std::abs(p2[0] - p1[0]);
        double dy = std::abs(p2[1] - p1[1]);

        // 方向判断：如果水平方向差值大于垂直方向差值，则固定Y坐标（水平线）；否则，固定X坐标（垂直线）
        if (dx > dy)
        {
            // 水平方向：固定X坐标
            p2[1] = p1[1];
        }
        else
        {
            // 垂直方向：固定Y坐标
            p2[0] = p1[0];
        }
        // 修正后的第二个点坐标
        rep->SetPoint2WorldPosition(p2);
    }
    // 坐标需要重新获取
    rep->GetPoint1WorldPosition(p1);
    rep->GetPoint2WorldPosition(p2);

    // 计算物理距离
    double dx = p2[0] - p1[0];
    double dy = p2[1] - p1[1];
    double pixleDistance = sqrt(dx * dx + dy * dy);

    double physicalDistance = std::hypot(dx * xSpacing, dy * ySpacing);
    //double physicalDistance = std::hypot(dx * xSpacing, dy * ySpacing);
    
    // 更新标签
    char labelText[256];
    snprintf(labelText, sizeof(labelText), "L%d:  %.3f mm", lineNumber, physicalDistance);
    rep->SetLabelFormat(labelText);
}
