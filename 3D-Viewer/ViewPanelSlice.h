#pragma once

#include <QWidget>
#include "ui_ViewPanelSlice.h"

#include <vtkSmartPointer.h>

class vtkTIFFReader;
class vtkImageReslice;
class vtkImageMapToColors;
class vtkGenericRenderWindowInteractor;
class vtkExtractVOI;
class vtkImageActor;
class GlobalModel;
class vtkImageAlgorithm;
class vtkImageData;
class vtkDistanceWidget;
class vtkAngleWidget;
class vtkJPEGWriter;
class vtkImageBlend;
class vtkMatrix4x4;
#define   MAX_DIS_LINES  5
class ViewPanelSlice : public QWidget
{
    Q_OBJECT

public:
    ViewPanelSlice(QWidget *parent = nullptr);
    ~ViewPanelSlice();

    bool SetReader(vtkImageAlgorithm*,int Dir);
    
    void ClippingSize(double clippingSize[6]);
    GlobalModel* m_model;
    //由于GOYI_3DViewer 界面置顶，故其他界面不能在置顶
    void SetTopWidgetEnable(bool state);
    void SetBackgound();

    void AddImageData(vtkImageData*);
    bool SetImageData(vtkImageData*, int Dir);
private:
    Ui::ViewPanelSliceClass ui;

    vtkSmartPointer<vtkExtractVOI> pImageExtractVOI;
    vtkSmartPointer<vtkImageAlgorithm> m_pReader;
    vtkSmartPointer<vtkImageData> m_imageData;
    vtkSmartPointer<vtkImageReslice> reslice;
    vtkSmartPointer<vtkMatrix4x4> resliceAxes;
    vtkSmartPointer<vtkImageMapToColors> colorMap;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow;
    vtkSmartPointer<vtkGenericRenderWindowInteractor> renderWindowInteractor;
    vtkSmartPointer<vtkRenderer> renderer;
    vtkSmartPointer<vtkImageActor> imgActor;
  
    vtkSmartPointer<vtkDistanceWidget> distanceWidget[MAX_DIS_LINES];
    vtkSmartPointer<vtkAngleWidget> angleWidget;
    vtkSmartPointer<vtkJPEGWriter> m_writer;

    vtkSmartPointer<vtkImageBlend>  blend;
    //0  XY
    //1  XZ
    //2  YZ
    int m_Dir;
    bool m_Measure;

    bool m_isInitialized = false;
    bool m_isImageDataInitialized = false;
    
    virtual void mouseDoubleClickEvent(QMouseEvent * event);
private slots:
    void on_inSlicePosition_valueChanged(int value);
    void on_btnScreenshot_clicked();
    void on_btnMeasure_clicked();
    void on_btnRotate_clicked();
public slots:
    void upDataContrast();
    void upDataRead(int flg);
signals:
    //view 双击 
    void mouseDoubleClickSig(int);
    //切片位置更改
    void SlicePositionChangedSig();

};

//"通过鼠标左键 切换切图  现在没有使用"
#pragma region 
#include <vtkImageReader2.h>
#include <vtkMatrix4x4.h>
#include <vtkImageReslice.h>
#include <vtkLookupTable.h>
#include <vtkImageMapToColors.h>
#include <vtkImageActor.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleImage.h>
#include <vtkCommand.h>
#include <vtkImageData.h>
#include <vtkMetaImageReader.h>
#include <vtkImageCast.h>
class vtkImageInteractionCallback : public vtkCommand
{
public:
    static vtkImageInteractionCallback* New()
    {
        return new vtkImageInteractionCallback;
    }

    vtkImageInteractionCallback()
    {
        this->Slicing = 0;
        this->ImageReslice = 0;
        this->Interactor = 0;
    }
    //设置vtkImageSclice对象，vtkImageSclice根据设置的变换矩阵提取三维图像切片
    void SetImageReslice(vtkImageReslice* reslice)
    {
        this->ImageReslice = reslice;
    }

    void SetImageMapToColors(vtkImageMapToColors* mapToColors)
    {
        this->mapToColors = mapToColors;
    }

    vtkImageReslice* GetImageReslice()
    {
        return this->ImageReslice;
    }
    //设置vtkRenderWindowInteractor对象，负责提取切面后刷新视图
    void SetInteractor(vtkRenderWindowInteractor* interactor)
    {
        this->Interactor = interactor;
    }

    vtkRenderWindowInteractor* GetInteractor()
    {
        return this->Interactor;
    }
    //提供了具体的切片提取功能
    virtual void Execute(vtkObject*, unsigned long event, void*)
    {

        vtkRenderWindowInteractor* interactor = this->GetInteractor();

        int lastPos[2];
        interactor->GetLastEventPosition(lastPos);
        int currPos[2];
        interactor->GetEventPosition(currPos);

        if (event == vtkCommand::LeftButtonPressEvent)
        {
            //屏蔽左键功能
            //this->Slicing = 1;
        }
        else if (event == vtkCommand::LeftButtonReleaseEvent)
        {
            this->Slicing = 0;
        }
        else if (event == vtkCommand::MouseMoveEvent)
        {
            if (this->Slicing)
            {
                vtkImageReslice* reslice = this->ImageReslice;

                // Increment slice position by deltaY of mouse
                int deltaY = lastPos[1] - currPos[1];

                reslice->Update();
                double sliceSpacing = reslice->GetOutput()->GetSpacing()[2];
                vtkMatrix4x4* matrix = reslice->GetResliceAxes();
                // move the center point that we are slicing through
                double point[4];
                double center[4];
                point[0] = 0.0;
                point[1] = 0.0;
                point[2] = sliceSpacing * deltaY;
                point[3] = 1.0;
                matrix->MultiplyPoint(point, center);
                matrix->SetElement(0, 3, center[0]);
                matrix->SetElement(1, 3, center[1]);
                matrix->SetElement(2, 3, center[2]);
               // mapToColors->Update();
                interactor->Render();
            }
            else
            {
                vtkInteractorStyle* style = vtkInteractorStyle::SafeDownCast(
                    interactor->GetInteractorStyle());
                if (style)
                {
                    style->OnMouseMove();
                }
            }
        }
    }

private:
    int Slicing;
    vtkImageReslice* ImageReslice;
    vtkRenderWindowInteractor* Interactor;
    vtkImageMapToColors* mapToColors;
};
#pragma endregion

