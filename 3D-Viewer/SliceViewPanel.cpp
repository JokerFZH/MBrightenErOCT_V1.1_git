#include "SliceViewPanel.h"
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkGenericRenderWindowInteractor.h>

#include <vtkTIFFReader.h>
SliceViewPanel::SliceViewPanel(QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);


    reader = vtkSmartPointer<vtkTIFFReader>::New();
    reader->SetFilePrefix("C:\\testData\\tif\\");
    reader->SetFilePattern("%s%04d.tiff");
    reader->SetDataExtent(0, 600, 0, 600, 1, 100);//图像大小是512*512
    reader->Update();



    int extent[6];
    double spacing[3];
    double origin[3];

    reader->GetOutput()->GetExtent(extent);     //图像范围
    reader->GetOutput()->GetSpacing(spacing);   //像素间隔
    reader->GetOutput()->GetOrigin(origin);     //获取图像中心位置

    //计算图像中心位置
    double center[3];
    center[0] = origin[0] + spacing[0] * 0.5 * (extent[0] + extent[1]);
    center[1] = origin[1] + spacing[1] * 0.5 * (extent[2] + extent[3]);
    center[2] = origin[2] + spacing[2] * 0.5 * (extent[4] + extent[5]);

    /*
    切面的变换矩阵：前三列分别表示xyz方向矢量 第四列为切面坐标系原点。
    通过修改切面坐标系原点 可以得到不同位置的切面图像
    The first column of the matrix specifies the x-axis vector (the fourth element must be set to zero), the second column specifies the y-axis, and the third column the z-axis. The fourth column is the origin of the axes (the fourth element must be set to one).
    An alternative to SetResliceAxes() is to use SetResliceAxesDirectionCosines() to set the directions of the axes and SetResliceAxesOrigin() to set the origin of the axes.
    */
    //切面坐标系与图像坐标系数一致
    static double axialElements[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    //提取平行于XZ平面的切片：
    static double coronalElements[16] = {
     1, 0, 0, 0,
     0, 0, 1, 0,
     0,-1, 0, 0,
     0, 0, 0, 1 };
    //提取平行于YZ平面的切片：
    static double sagittalElements[16] = {
    0, 0,-1, 0,
    1, 0, 0, 0,
    0,-1, 0, 0,
    0, 0, 0, 1 };
    //提取斜切切片：
    static double obliqueElements[16] = {
    1, 0, 0, 0,
    0, 0.866025, -0.5, 0,
    0, 0.5, 0.866025, 0,
    0, 0, 0, 1 };
    vtkSmartPointer<vtkMatrix4x4> resliceAxes =
        vtkSmartPointer<vtkMatrix4x4>::New();
    resliceAxes->DeepCopy(axialElements);

    resliceAxes->SetElement(0, 3, center[0]);
    resliceAxes->SetElement(1, 3, center[1]);
    resliceAxes->SetElement(2, 3, center[2]);

    reslice = vtkSmartPointer<vtkImageReslice>::New();
    reslice->SetInputConnection(reader->GetOutputPort());
    reslice->SetOutputDimensionality(2);             //指定输出的图像为一个二维图像
    reslice->SetResliceAxes(resliceAxes);            //设置变换矩阵
    reslice->SetInterpolationModeToLinear();         //指定切面提取中的插值方式为线性插值
    //reslice->SetInterpolationModeToCubic();          //三次线性插值
   // reslice->SetInterpolationModeToNearestNeighbor();//最近临插值

    vtkSmartPointer<vtkLookupTable> colorTable = vtkSmartPointer<vtkLookupTable>::New();
    colorTable->SetRange(0, 1000);
    colorTable->SetValueRange(0.0, 1.0);
    colorTable->SetSaturationRange(0.0, 0.0);
    colorTable->SetRampToLinear();
    colorTable->Build();

    colorMap = vtkSmartPointer<vtkImageMapToColors>::New();
    colorMap->SetLookupTable(colorTable);
    colorMap->SetInputConnection(reslice->GetOutputPort());
    colorMap->Update();

    vtkSmartPointer<vtkImageActor> imgActor =
        vtkSmartPointer<vtkImageActor>::New();
    //imgActor->SetInputData(colorMap->GetOutput());
    imgActor->SetInputData(reslice->GetOutput());

    vtkSmartPointer<vtkRenderer> renderer =
        vtkSmartPointer<vtkRenderer>::New();
    renderer->AddActor(imgActor);
    //renderer->SetBackground(1, 1, 1);
    renderer->SetBackground(0.3, 0.3, 0.3);
    renderer->ResetCamera();

    //vtkSmartPointer<vtkRenderWindow> renderWindow =
    //    vtkSmartPointer<vtkRenderWindow>::New();
    //renderWindow->SetSize(500, 500);
    //renderWindow->AddRenderer(renderer);
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    renderWindow->AddRenderer(renderer);

 
    vtkSmartPointer<vtkGenericRenderWindowInteractor> renderWindowInteractor =         vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
    vtkSmartPointer<vtkInteractorStyleImage> imagestyle =  vtkSmartPointer<vtkInteractorStyleImage>::New();
    renderWindowInteractor->SetInteractorStyle(imagestyle);
    renderWindowInteractor->SetRenderWindow(renderWindow);
    

    
    vtkImageInteractionCallback* callback = vtkImageInteractionCallback::New();
    //vtkSmartPointer<vtkImageInteractionCallback> callback =
    //    vtkSmartPointer<vtkImageInteractionCallback>::New();
    callback->SetImageReslice(reslice);
    callback->SetInteractor(renderWindowInteractor);
    callback->SetImageMapToColors(colorMap);

    imagestyle->AddObserver(vtkCommand::MouseMoveEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonPressEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonReleaseEvent, callback);

    ui.widget->setRenderWindow(renderWindow);
   // renderWindowInteractor->Start();
    renderWindowInteractor->Initialize();
    

#if 0
    vtkSmartPointer<vtkTIFFReader> reader = vtkSmartPointer<vtkTIFFReader>::New();
    reader->SetFilePrefix("C:\\testData\\tif\\");
    reader->SetFilePattern("%s%04d.tiff");
    reader->SetDataExtent(0, 600, 0, 600, 1, 100);//图像大小是512*512
    reader->Update();



    int extent[6];
    double spacing[3];
    double origin[3];

    reader->GetOutput()->GetExtent(extent);     //图像范围
    reader->GetOutput()->GetSpacing(spacing);   //像素间隔
    reader->GetOutput()->GetOrigin(origin);     //获取图像中心位置

    //计算图像中心位置
    double center[3];
    center[0] = origin[0] + spacing[0] * 0.5 * (extent[0] + extent[1]);
    center[1] = origin[1] + spacing[1] * 0.5 * (extent[2] + extent[3]);
    center[2] = origin[2] + spacing[2] * 0.5 * (extent[4] + extent[5]);

    /*
    切面的变换矩阵：前三列分别表示xyz方向矢量 第四列为切面坐标系原点。
    通过修改切面坐标系原点 可以得到不同位置的切面图像
    The first column of the matrix specifies the x-axis vector (the fourth element must be set to zero), the second column specifies the y-axis, and the third column the z-axis. The fourth column is the origin of the axes (the fourth element must be set to one).
    An alternative to SetResliceAxes() is to use SetResliceAxesDirectionCosines() to set the directions of the axes and SetResliceAxesOrigin() to set the origin of the axes.
    */
    //切面坐标系与图像坐标系数一致
    static double axialElements[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    //提取平行于XZ平面的切片：
    static double coronalElements[16] = {
     1, 0, 0, 0,
     0, 0, 1, 0,
     0,-1, 0, 0,
     0, 0, 0, 1 };
    //提取平行于YZ平面的切片：
    static double sagittalElements[16] = {
    0, 0,-1, 0,
    1, 0, 0, 0,
    0,-1, 0, 0,
    0, 0, 0, 1 };
    //提取斜切切片：
    static double obliqueElements[16] = {
    1, 0, 0, 0,
    0, 0.866025, -0.5, 0,
    0, 0.5, 0.866025, 0,
    0, 0, 0, 1 };
    vtkSmartPointer<vtkMatrix4x4> resliceAxes =
        vtkSmartPointer<vtkMatrix4x4>::New();
    resliceAxes->DeepCopy(axialElements);

    resliceAxes->SetElement(0, 3, center[0]);
    resliceAxes->SetElement(1, 3, center[1]);
    resliceAxes->SetElement(2, 3, center[2]);

    vtkSmartPointer<vtkImageReslice> reslice = vtkSmartPointer<vtkImageReslice>::New();
    reslice->SetInputConnection(reader->GetOutputPort());
    reslice->SetOutputDimensionality(2);             //指定输出的图像为一个二维图像
    reslice->SetResliceAxes(resliceAxes);            //设置变换矩阵
    reslice->SetInterpolationModeToLinear();         //指定切面提取中的插值方式为线性插值
    //reslice->SetInterpolationModeToCubic();          //三次线性插值
   // reslice->SetInterpolationModeToNearestNeighbor();//最近临插值

    vtkSmartPointer<vtkLookupTable> colorTable = vtkSmartPointer<vtkLookupTable>::New();
    colorTable->SetRange(0, 1000);
    colorTable->SetValueRange(0.0, 1.0);
    colorTable->SetSaturationRange(0.0, 0.0);
    colorTable->SetRampToLinear();
    colorTable->Build();

    vtkSmartPointer<vtkImageMapToColors> colorMap =
        vtkSmartPointer<vtkImageMapToColors>::New();
    colorMap->SetLookupTable(colorTable);
    colorMap->SetInputConnection(reslice->GetOutputPort());
    colorMap->Update();

    vtkSmartPointer<vtkImageActor> imgActor =
        vtkSmartPointer<vtkImageActor>::New();
    //imgActor->SetInputData(colorMap->GetOutput());
    imgActor->SetInputData(reslice->GetOutput());

    vtkSmartPointer<vtkRenderer> renderer =
        vtkSmartPointer<vtkRenderer>::New();
    renderer->AddActor(imgActor);
    //renderer->SetBackground(1, 1, 1);
    renderer->SetBackground(0.3, 0.3, 0.3);

    vtkSmartPointer<vtkRenderWindow> renderWindow =
        vtkSmartPointer<vtkRenderWindow>::New();
    renderWindow->SetSize(500, 500);
    renderWindow->AddRenderer(renderer);

    vtkSmartPointer<vtkRenderWindowInteractor> renderWindowInteractor =
        vtkSmartPointer<vtkRenderWindowInteractor>::New();
    vtkSmartPointer<vtkInteractorStyleImage> imagestyle =
        vtkSmartPointer<vtkInteractorStyleImage>::New();

    renderWindowInteractor->SetInteractorStyle(imagestyle);
    renderWindowInteractor->SetRenderWindow(renderWindow);
    renderWindowInteractor->Initialize();

    vtkSmartPointer<vtkImageInteractionCallback> callback =
        vtkSmartPointer<vtkImageInteractionCallback>::New();
    callback->SetImageReslice(reslice);
    callback->SetInteractor(renderWindowInteractor);
    callback->SetImageMapToColors(colorMap);

    imagestyle->AddObserver(vtkCommand::MouseMoveEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonPressEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonReleaseEvent, callback);

    renderWindowInteractor->Start();

#endif
}

SliceViewPanel::~SliceViewPanel()
{}
