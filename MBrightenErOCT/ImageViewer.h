#pragma once

#include <QWidget>
#include "ui_ImageViewer.h"
#include "qevent.h"

#include <opencv2/opencv.hpp>
#include "vtkSmartPointer.h"
#include "QVTKOpenGLNativeWidget.h"

#include "vtkInteractorStyleImage.h"

class vtkImageData;
class vtkImageImport;
//class vtkSmartPointer;
class vtkImageViewer2;
class vtkRenderWindow;
class vtkRenderWindowInteractor;
class vtkRenderer;
class vtkImageReader;
class vtkNamedColors;
class vtkGenericOpenGLRenderWindow;
class vtkImageReader2;


class MyInteractorStyle : public vtkInteractorStyleImage {
public:
    //static MyInteractorStyle* New();
    //vtkTypeMacro(MyInteractorStyle, vtkInteractorStyleImage);
    static MyInteractorStyle* New()
    {
        return new MyInteractorStyle;
    }

    void OnMouseMove() override {}
    void OnLeftButtonDown() override {}
    void OnLeftButtonUp() override {}
    void OnMiddleButtonDown() override {}
    void OnMiddleButtonUp() override {}
    void OnRightButtonDown() override {}
    void OnRightButtonUp() override {}
};

class vtkImageInteractionCallback2 : public vtkCommand
{
public:
    static vtkImageInteractionCallback2* New()
    {
        return new vtkImageInteractionCallback2;
    }

    vtkImageInteractionCallback2()
    {
    }
    
    //提供了具体的切片提取功能
    virtual void Execute(vtkObject*, unsigned long event, void*)
    {

        //vtkRenderWindowInteractor* interactor = this->GetInteractor();

        //int lastPos[2];
        //interactor->GetLastEventPosition(lastPos);
        //int currPos[2];
        //interactor->GetEventPosition(currPos);

        if (event == vtkCommand::LeftButtonPressEvent)
        {
            //屏蔽左键功能
            //this->Slicing = 1;
        }
        else if (event == vtkCommand::LeftButtonReleaseEvent)
        {
            //this->Slicing = 0;
        }
        else if (event == vtkCommand::MouseMoveEvent)
        {
            int ddd = 90;
        }
    }

private:
};

class ImageViewer : public QVTKOpenGLNativeWidget
{
    Q_OBJECT

public:
    ImageViewer(QWidget *parent = nullptr);
    ~ImageViewer();
    void SetData(cv::Mat);



    //void SetData(vtkSmartPointer<vtkImageReader>  data);

    //OK  ,可以显示
    void SetData(vtkSmartPointer<vtkImageReader2>  data);
    
protected:
    //virtual void resizeEvent(QResizeEvent* event);
    void resizeEvent(QResizeEvent* event) ;

    //OK  ,可以显示
    void SetData(vtkSmartPointer<vtkImageData> data);

private:
    Ui::ImageViewerClass ui;


    vtkSmartPointer<vtkImageViewer2> m_imageViewer;
    //vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow;
    vtkSmartPointer<vtkRenderWindow> m_renderWindow;
    vtkSmartPointer<vtkRenderer> renderer;
    vtkSmartPointer<vtkRenderWindowInteractor> interactor;
    vtkSmartPointer<vtkImageData> imageData;
    vtkSmartPointer<vtkImageImport> imageImport;
    //vtkSmartPointer<vtkGenericRenderWindowInteractor> renderWindowInteractor;
    vtkSmartPointer<vtkInteractorStyleImage> imagestyle;
    vtkImageInteractionCallback2* callback;
    vtkSmartPointer<vtkImageData> MatToVtkImageData(const cv::Mat& mat);
};


