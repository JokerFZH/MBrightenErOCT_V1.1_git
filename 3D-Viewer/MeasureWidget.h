#pragma once

#include <QWidget>
#include "ui_MeasureWidget.h"
#include "vtkSmartPointer.h"
class vtkGenericRenderWindowInteractor;
class vtkDistanceWidget;
class vtkAngleWidget;
class vtkBiDimensionalWidget;

class MeasureWidget : public QWidget
{
    Q_OBJECT

public:
    MeasureWidget(QWidget* parent = nullptr);
    ~MeasureWidget();
    void SetInteractor(vtkSmartPointer<vtkGenericRenderWindowInteractor> p);

    std::map<std::string, vtkSmartPointer<vtkAngleWidget>> m_angleWidget;
    std::map<std::string, vtkSmartPointer<vtkDistanceWidget>> m_distanceWidget;
    std::map<std::string, vtkSmartPointer<vtkBiDimensionalWidget>> m_bidimensionalWidget;

    vtkSmartPointer<vtkGenericRenderWindowInteractor> renderWindowInteractor;

    void SetMeasureType(int type);
private slots:
    void on_btnAddDis_clicked();
    void on_btnDelDis_clicked();
    void on_btnAddAngle_clicked();
    void on_btnDelAngle_clicked();
    void on_btnAddBiDimensional_clicked();
    void on_btnDelBiDimensional_clicked();
private:
    Ui::MeasureWidgetClass ui;

    int m_iDistanceLineNum;
    int m_iAngleLineNum;
    int m_iBiDimensionalNum;

    int m_MeaSureType;
};


#include <vtkBiDimensionalWidget.h>
#include <vtkBiDimensionalRepresentation2D.h>
#include <vtkCommand.h>
#include <vtkTextProperty.h>
class vtkBiDimensionalCallback : public vtkCommand
{
    //--------------------------------------
private:
    double xSpacing = 0.0033;  // 与距离测量相同的转换系数
    double ySpacing = 0.0033;
    int lineNumber = 0;
    //--------------------------------------

public:
    //--------------------------------------
    void SetLineNumber(int num) { lineNumber = num; }
    //--------------------------------------
    static vtkBiDimensionalCallback* New()
    {
        return new vtkBiDimensionalCallback;
    }

    virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData)
    {
        vtkBiDimensionalWidget* biDimensionalWidget = reinterpret_cast<vtkBiDimensionalWidget*>(caller);
        vtkBiDimensionalRepresentation2D* representation = static_cast<vtkBiDimensionalRepresentation2D*>(biDimensionalWidget->GetRepresentation());

        // 获取四个点的坐标（像素单位）
        double p1[3], p2[3], p3[3], p4[3];
        representation->GetPoint1WorldPosition(p1);
        representation->GetPoint2WorldPosition(p2);
        representation->GetPoint3WorldPosition(p3);
        representation->GetPoint4WorldPosition(p4);

        // 计算两个方向的像素距离
        double dx1 = p2[0] - p1[0];  // 宽度方向的像素差
        double dy1 = p2[1] - p1[1];
        double dx2 = p4[0] - p3[0];  // 高度方向的像素差
        double dy2 = p4[1] - p3[1];

        // 应用与距离测量相同的转换公式
        double physicalWidth = sqrt(
            pow(dx1 * xSpacing, 2) +
            pow(dy1 * ySpacing, 2)
        );

        double physicalHeight = sqrt(
            pow(dx2 * xSpacing, 2) +
            pow(dy2 * ySpacing, 2)
        );

        std::cout << "p1:" << p1[0] << " " << p1[1] << " " << p1[2] << std::endl;
        // 更新显示标签
        char labelText[256];
        snprintf(labelText, sizeof(labelText), "D:%d  %.3f x %.3f mm", lineNumber, physicalWidth, physicalHeight);
        representation->SetLabelFormat(labelText);
    }

    vtkBiDimensionalCallback() {}
};


//vtkDistanceCallback
#if 0
vtkSmartPointer<vtkDistanceCallback> bidiCallback =
vtkSmartPointer<vtkDistanceCallback>::New();
distanceWidget->AddObserver(vtkCommand::InteractionEvent, bidiCallback);
distanceWidget->AddObserver(vtkCommand::EndInteractionEvent, bidiCallback);
distanceWidget->AddObserver(vtkCommand::StartInteractionEvent, bidiCallback);
distanceWidget->AddObserver(vtkCommand::MouseMoveEvent, bidiCallback);
class vtkDistanceCallback : public vtkCommand
{
public:
    static	vtkDistanceCallback* New()
    {
        return new vtkDistanceCallback;
    }

    virtual void Execute(vtkObject* caller, unsigned long eventId, void*)
    {
        vtkDistanceWidget* distanceWidget =
            reinterpret_cast<vtkDistanceWidget*> (caller);
        vtkDistanceRepresentation2D* representation =       //  vtkDistanceRepresentation   vtkDistanceRepresentation3D  vtkDistanceRepresentation2D 
            static_cast<vtkDistanceRepresentation2D*> (distanceWidget->GetDistanceRepresentation());
        double p1[3];
        representation->GetPoint1WorldPosition(p1);
        double p2[3];
        representation->GetPoint2WorldPosition(p2);

        std::cout << "P1: " << p1[0] << " " << p1[1] << " " << p1[2] << std::endl;
        std::cout << "P2: " << p2[0] << " " << p2[1] << " " << p2[2] << std::endl;


        {
            //p1[0] += 100;
            //p1[1] += 100;
            //p2[0] += 100;
            //p2[1] += 100;



            _lineRepresentation->SetPoint1WorldPosition(p1);  //GetPoint1DisplayPosition  GetPoint1WorldPosition
            _lineRepresentation->SetPoint2WorldPosition(p2);
        }

        //  representation->Print(std::cout);

                 // vtkDistanceRepresentation3D* representation = vtkDistanceRepresentation3D::New();
        distanceWidget->SetRepresentation(representation);
        distanceWidget->SetPriority(0.5);
        //representation->GetLineProperty()->SetOpacity(0.0);
        //representation->GetLineProperty()->SetColor(0., 0., 0);
        //representation->GetLabelProperty()->SetOpacity(0.);
        //representation->GetLabelProperty()->SetColor(0., 0., 0);
        representation->GetAxisProperty()->SetColor(0, 0, 1);
        //representation->GetAxisProperty()->SetOpacity(1.0);


        representation->SetVisibility(false); //!

        vtkPointHandleRepresentation2D* handle = vtkPointHandleRepresentation2D::New();
        handle->GetProperty()->SetColor(1, 1, 0);
        representation->SetHandleRepresentation(handle);

        representation->GetPoint1Representation()->SetVisibility(false);
        representation->GetPoint2Representation()->SetVisibility(false);

        // vtkProperty* pointProperty = vtkProperty::New();
        // representation->SetHandleRepresentation(pointProperty);
        representation->GetPoint1Representation();
        //representation->GetPoint1Representation()->SetVisibility(false);

        representation->SetNumberOfRulerTicks(0);
        representation->SetRulerMode(false);


        switch (eventId)
        {
        case vtkCommand::StartInteractionEvent:
            // this->DistanceWidget->StartDistanceInteraction(this->HandleNumber);
            break;
        case vtkCommand::InteractionEvent:
            // this->DistanceWidget->DistanceInteraction(this->HandleNumber);

            std::cout << "InteractionEvent \n";
            break;
        case vtkCommand::EndInteractionEvent:
            //  this->DistanceWidget->EndDistanceInteraction(this->HandleNumber);
             // representation->GetPoint1Representation()->SetVisibility(false);

            std::cout << "GetVisibility1 is " << representation->GetPoint1Representation()->GetVisibility() << "\n";
            representation->GetPoint2Representation()->SetVisibility(false);

            //vtkDistanceRepresentation2D * representation1 = vtkDistanceRepresentation2D::New();
            //representation1->SetVisibility(false);
            //vtkPointHandleRepresentation2D *handle = vtkPointHandleRepresentation2D::New();
            //handle->GetProperty()->SetColor(1, 1, 0);
            //representation1->SetHandleRepresentation(handle);

            //if (nullptr != representation1->GetPoint1Representation())
            //{
            //    representation1->GetPoint1Representation()->SetVisibility(false);
            //}
            //if (nullptr != representation1->GetPoint2Representation())
            //{
            //    representation1->GetPoint2Representation()->SetVisibility(false);
            //}
            //distanceWidget->SetRepresentation(representation1);
            std::cout << "EndInteractionEvent \n";
            break;
        }

    }

    vtkDistanceCallback()
    {
        _lineRepresentation = vtkSmartPointer<vtkLineRepresentation>::New();
    }

    vtkSmartPointer<vtkLineRepresentation> GetLineRepresentation()
    {
        return _lineRepresentation;
    }

private:
    vtkSmartPointer<vtkLineRepresentation> _lineRepresentation;
};
#endif
