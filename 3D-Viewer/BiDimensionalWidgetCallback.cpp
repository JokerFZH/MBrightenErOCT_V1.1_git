#include "BiDimensionalWidgetCallback.h"
#include <vtkObjectFactory.h>

#include <vtkBiDimensionalWidget.h>
#include <vtkBiDimensionalRepresentation2D.h>
#include <QDebug>

vtkStandardNewMacro(BiDimensionalWidgetCallback);

void BiDimensionalWidgetCallback::SetXSpacing(double spacing)
{
    xSpacing = spacing;
}

void BiDimensionalWidgetCallback::SetYSpacing(double spacing)
{
    ySpacing = spacing;
}

void BiDimensionalWidgetCallback::SetLineNumber(int num)
{
    lineNumber = num;
}

void BiDimensionalWidgetCallback::Execute(vtkObject* caller, unsigned long, void*)
{
    vtkBiDimensionalWidget* widget = vtkBiDimensionalWidget::SafeDownCast(caller);
    if (!widget) return;

    vtkBiDimensionalRepresentation2D* rep =
        vtkBiDimensionalRepresentation2D::SafeDownCast(widget->GetRepresentation());
    if (!rep) return;

    double p1[3], p2[3], p3[3], p4[3];
    rep->GetPoint1WorldPosition(p1);
    rep->GetPoint2WorldPosition(p2);
    rep->GetPoint3WorldPosition(p3);
    rep->GetPoint4WorldPosition(p4);

    double dx1 = p2[0] - p1[0], dy1 = p2[1] - p1[1];
    double dx2 = p4[0] - p3[0], dy2 = p4[1] - p3[1];

    double physicalWidth = std::hypot(dx1 * xSpacing, dy1 * ySpacing);
    double physicalHeight = std::hypot(dx2 * xSpacing, dy2 * ySpacing);

    // ========== 关闭 VTK 自带的两条 leader 标签 ==========
    rep->SetLabelFormat("");

    // ========== 更新手动标签 ==========
    if (m_textActor)
    {
        char buf[256];
        snprintf(buf, sizeof(buf),
            "D:%d  %.3f \u00D7 %.3f mm", lineNumber, physicalWidth, physicalHeight);
        m_textActor->SetInput(buf);

        // 标签放在十字中心（四个点的平均值）
        double cx = (p1[0] + p2[0] + p3[0] + p4[0]) * 0.25;
        double cy = (p1[1] + p2[1] + p3[1] + p4[1]) * 0.25;
        m_textActor->SetPosition(cx, cy, 0.0);
    }
}