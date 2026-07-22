#include "ImageViewer.h"
#include "QVTKOpenGLNativeWidget.h"
#include "CommonTool.h"
#include <vtkImageViewer2.h>
#include <vtkImageReader.h>
#include <vtkInteractorStyleImage.h>
#include <vtkImageActor.h>
#include <vtkGenericRenderWindowInteractor.h>
#include <vtkInformation.h>
#include "vtkRenderer.h"
#include "vtkGenericOpenGLRenderWindow.h"
#include "vtkCamera.h"
#include "vtkImageResize.h"










ImageViewer::ImageViewer(QWidget *parent)
    : QVTKOpenGLNativeWidget(parent)
{
    ui.setupUi(this);
}

ImageViewer::~ImageViewer()
{
}

void ImageViewer::resizeEvent(QResizeEvent* event)
{


    // 获取新的窗口大小
    int newWidth = event->size().width();
    int newHeight = event->size().height();

    // 在这里添加你希望执行的其他操作
    if (m_imageViewer != NULL)
    {

        m_imageViewer->SetSize(newWidth, newHeight);
        //m_imageViewer->GetRenderer()->GetActiveCamera()->SetPosition(newWidth / 2, newHeight / 2, 0);
        //m_imageViewer->UpdateDisplayExtent();
        m_imageViewer->Modified();
        //m_imageViewer->GetRenderer()->ResetCamera();;
    }



    //if (imageData != NULL)
    //{
    //    double origin[2];
    //    origin[0] = newWidth / 2;
    //    origin[1] = newHeight / 2;
    //    imageData->SetOrigin(origin);
    //}

    // 调用基类的resizeEvent函数
    QWidget::resizeEvent(event);
}

void ImageViewer::SetData(vtkSmartPointer<vtkImageReader2>  reader)
{
    interactor =   vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
    interactor->Initialize();
  
    imagestyle = vtkSmartPointer<MyInteractorStyle>::New();

    //鼠标左键按住不放，上下移动调整窗位，左右移动调整窗宽
    //鼠标右键按住不放，上下移动放大缩小，或者使用鼠标滚轮
    interactor->SetInteractorStyle(imagestyle);
    
    callback = vtkImageInteractionCallback2::New();
    
    imagestyle->AddObserver(vtkCommand::MouseMoveEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonPressEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonReleaseEvent, callback);
    imagestyle->Off();
    //reader->SetDataSpacing(1, 2, 1);
    // 创建 vtkImageViewer2 来显示图像
    m_imageViewer = vtkSmartPointer<vtkImageViewer2>::New();
     
    //使用 m_imageViewer->SetupInteractor 不生效，需要使用 interactor->SetRenderWindow方式
    //m_imageViewer->SetupInteractor(interactor);
    interactor->SetRenderWindow(this->renderWindow());


    m_imageViewer->SetSize(this->size().width(), this->size().height());
    m_imageViewer->SetInputConnection(reader->GetOutputPort());
    m_imageViewer->GetRenderer()->SetBackground(0, 0, 0);
    m_imageViewer->SetRenderWindow(this->renderWindow());


    m_imageViewer->Render();

    interactor->Start();

}

//void ImageViewer::SetData(vtkSmartPointer<vtkImageReader> reader)
//{
//    // 初始化 VTK 渲染管道
//    static vtkSmartPointer<vtkNamedColors> colors = vtkSmartPointer<vtkNamedColors>::New();
//    reader->Update();
//    int *d = reader->GetDataExtent();
//
//
//    // 创建 vtkImageViewer2 来显示图像
//    viewer = vtkSmartPointer<vtkImageViewer2>::New();
//    //SetInputConnection(reader->GetOutputPort());
//    viewer->SetInputData(reader->GetOutput());
//
//
//    viewer->Modified();
//
//
//
//
//    // 创建 VTK 渲染窗口
//   // renderWindow = vtkSmartPointer<vtkRenderWindow>::New();
//    //viewer->SetupInteractor(interactor.GetPointer());
//
//    // 设置 VTK 渲染器
//    //renderer = vtkSmartPointer<vtkRenderer>::New();
//    //renderWindow->AddRenderer(renderer);
// 
//    //viewer->SetRenderer(renderer);
//   // renderer->SetBackground(colors->GetColor3d("SlateGray").GetData());
//
//    // 初始化 VTK 渲染窗口交互器
//    interactor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
//  //  interactor->SetRenderWindow(renderWindow);
//
//    viewer->GetRenderer()->SetBackground(0, 0, 0);
//    viewer->SetRenderWindow(ui.widget->renderWindow());
//    
//    ui.widget->renderWindow()->Render();
//    viewer->Render();
//    //交互样式
//   //static  vtkSmartPointer<vtkInteractorStyleImage> m_pStyle = vtkSmartPointer<vtkInteractorStyleImage>::New();
//   // ui.widget->interactor()->SetInteractorStyle(m_pStyle);
//
//   // ui.widget->setRenderWindow(renderWindow);
//}

void ImageViewer::SetData(vtkSmartPointer<vtkImageData> imageDatad)
{
    int extent[6];
    double spacing[3];
    double origin[3];
    int dim[3];





    imageData->GetDimensions(dim);      //3D 大小
    imageData->GetExtent(extent);     //图像范围
    imageData->GetSpacing(spacing);   //像素间隔
    imageData->GetOrigin(origin);     //获取图像中心位置
    
    //origin[0] = (extent[0] + extent[1]+1) / 2;
    //origin[1] = (extent[2] + extent[3] + 1) / 2;
    origin[0] = size().width() / 2;
    origin[1] = size().height() / 2;
    imageData->SetOrigin(origin);

    double wid = size().width() / (double)(extent[1] + 1);
    double hi = size().height() / (double)(extent[3] + 1);

    //vtkSmartPointer<vtkImageResize> resize =
    //    vtkSmartPointer<vtkImageResize>::New();
    //resize->SetInputData(imageData);
    //resize->SetOutputDimensions(newSizeX, newSizeY, 1);
    //resize->Update();


    vtkSmartPointer<vtkImageActor> imgActor = vtkSmartPointer<vtkImageActor>::New();
    imgActor->SetInputData(imageData);
    renderer = vtkSmartPointer<vtkRenderer>::New();
    renderer->AddActor(imgActor);
    m_renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    m_renderWindow->AddRenderer(renderer);

    //renderer->GetActiveCamera()->Zoom(1.5);
   //m_renderWindow->SetSize(this->size().width(), this->size().height());

    interactor = vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
    vtkSmartPointer<vtkInteractorStyleImage> imagestyle = vtkSmartPointer<vtkInteractorStyleImage>::New();

    //鼠标左键按住不放，上下移动调整窗位，左右移动调整窗宽
    //鼠标右键按住不放，上下移动放大缩小，或者使用鼠标滚轮
    interactor->SetInteractorStyle(imagestyle);
    interactor->SetRenderWindow(m_renderWindow);


    vtkCamera* camera = renderer->GetActiveCamera();
    camera->ParallelProjectionOn();


    float xc = origin[0] + 0.5 * (extent[0] + extent[1]) * spacing[0];
    float yc = origin[1] + 0.5 * (extent[2] + extent[3]) * spacing[1];
    //  float xd = (extent[1] - extent[0] + 1)*spacing[0]; // not used
    float yd = (extent[3] - extent[2] + 1) * spacing[1];
    float xd = (extent[1] - extent[0] + 1) * spacing[0];

    float d = camera->GetDistance();
   // if (wid > hi)
    {
        camera->SetParallelScale(0.5f * static_cast<float>(yd));
    }
    //else
    //{
    //    camera->SetParallelScale(0.5f * static_cast<float>(xd));
    //}
    
    camera->SetFocalPoint(xc, yc, 0.0);
    camera->SetPosition(xc, yc, +d);//+d
    camera->Dolly(2);




    double pBounds[6];
    // 获取显示的边界
    imgActor->GetBounds(pBounds);


    setRenderWindow(m_renderWindow);


    interactor->Start(); 
    m_renderWindow->Render();
}
void ImageViewer::SetData(cv::Mat image)
{
    // 将 cv::Mat 转换为 vtkImageData
    imageData = MatToVtkImageData(image);

    SetData(imageData);
}
vtkSmartPointer<vtkImageData> ImageViewer::MatToVtkImageData(const cv::Mat& srcImg)
{

    // 创建 vtkImageImport 对象
    imageImport = vtkSmartPointer<vtkImageImport>::New();

    // 设置图像尺寸
    int width = srcImg.cols;
    int height = srcImg.rows;
    int depth = 1;  // 2D 图像的深度为 1 

    // 设置图像的维数
    imageImport->SetWholeExtent(0, width - 1, 0, height - 1, 0, depth - 1);
    imageImport->SetDataExtentToWholeExtent();
    imageImport->SetDataSpacing(1.0, 1.0, 1.0);  // 像素间距




    // 设置数据类型
    if (srcImg.type() == CV_8UC3) {
        imageImport->SetDataScalarTypeToUnsignedChar();
        imageImport->SetNumberOfScalarComponents(3);  // 3 通道（RGB）
    }
    else if (srcImg.type() == CV_8UC1) {
        imageImport->SetDataScalarTypeToUnsignedChar();
        imageImport->SetNumberOfScalarComponents(1);  // 1 通道（灰度）
    }
    else {
        std::cerr << "Unsupported image type" << std::endl;
        return nullptr;
    }
    cv::flip(srcImg, srcImg, 0);

    // 复制 OpenCV 图像数据到 VTK
    imageImport->SetImportVoidPointer(srcImg.data);
    imageImport->Update();

    // 返回转换后的 vtkImageData
    return imageImport->GetOutput();
}



