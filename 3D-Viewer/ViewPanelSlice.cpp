#include "ViewPanelSlice.h"

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkGenericRenderWindowInteractor.h>

#include <vtkTIFFReader.h>
#include <vtkImageProperty.h>
#include <vtkPlane.h>
#include <vtkPlaneCollection.h>
#include <QDebug.h>
#include <QDateTime>
#include "GlobalModel.h"
#include <vtkWindowLevelLookupTable.h>
#include <vtkImageAlgorithm.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkDistanceWidget.h>
#include <vtkDistanceRepresentation.h>
#include <vtkPointHandleRepresentation2D.h>
#include <vtkDistanceRepresentation2D.h>
#include <vtkAngleWidget.h>
#include <vtkAngleRepresentation2D.h>
#include <vtkLeaderActor2D.h>
#include <vtkProperty2D.h>
#include <vtkResliceCursorWidget.h>
#include <vtkJPEGWriter.h>
#include <vtkWindowToImageFilter.h>
#include <vtkTransform.h>
#include <vtkImageBlend.h>
#include <vtkCubeAxesActor2D.h>
#include <vtkNamedColors.h>
ViewPanelSlice::ViewPanelSlice(QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    m_model = GlobalModel::New();
    m_Measure = false;

    // Set page size on the slice position widget
    //ui.inSlicePosition->setPageStep(5); 

    ui.sidebar->setStyleSheet("background-color:#303030;");

    ui.widgetMeasure->setMaximumWidth(58);
    ui.widgetMeasure->hide();
    ui.layoutInfo->removeWidget(ui.widgetMeasure);
}

ViewPanelSlice::~ViewPanelSlice()
{}

bool ViewPanelSlice::SetReader(vtkImageAlgorithm* reader, int Dir)
{
    m_pReader = reader;
    m_imageData = reader->GetOutput();
    return SetImageData(m_imageData, Dir);
}

#include "vtkImageMapToColors.h"
void ViewPanelSlice::AddImageData(vtkImageData * imageData)
{
    
    vtkSmartPointer<vtkImageReslice>  reslice = vtkSmartPointer<vtkImageReslice>::New();
    //reslice->SetInputConnection(0, m_pReader->GetOutputPort());
    reslice->SetInputData(imageData);

    reslice->SetOutputDimensionality(2);             //指定输出的图像为一个二维图像
    reslice->SetResliceAxes(resliceAxes);            //设置变换矩阵
    reslice->SetInterpolationModeToLinear();         //指定切面提取中的插值方式为线性插值

    vtkSmartPointer<vtkWindowLevelLookupTable> colorTable = vtkSmartPointer<vtkWindowLevelLookupTable>::New();
    colorTable->SetNumberOfColors(2);
    // double opacity = 0.3;
    colorTable->SetTableValue(0, 0, 0, 0, 0);

    double* rgb = m_model->getAlgTagColor();


    colorTable->SetTableValue(1, rgb[0], rgb[1], rgb[2], 1);
    colorTable->SetRampToLinear();
    colorTable->Build();

    vtkSmartPointer<vtkImageMapToColors> colorMap =
        vtkSmartPointer<vtkImageMapToColors>::New();
    colorMap->SetInputConnection(reslice->GetOutputPort());
    colorMap->SetLookupTable(colorTable);
    colorMap->Update();


    blend->AddInputConnection(colorMap->GetOutputPort());
    blend->Update();
    renderer->ResetCamera();
    renderWindow->Render();
}
bool ViewPanelSlice::SetImageData(vtkImageData*imageData, int Dir)
{
    if (!imageData) {
        return false;
    }
    m_Dir = Dir;
    m_imageData = imageData;

    m_isImageDataInitialized = true;

    int extent[6];
    double spacing[3];
    double origin[3];
    int dim[3];

    imageData->GetDimensions(dim);      //3D 大小
    imageData->GetExtent(extent);     //图像范围
    imageData->GetSpacing(spacing);   //像素间隔
    imageData->GetOrigin(origin);     //获取图像中心位置
    m_model->SetClippingPos(extent);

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
    resliceAxes = vtkSmartPointer<vtkMatrix4x4>::New();
    if (Dir == 0)
    {
        resliceAxes->DeepCopy(axialElements);
    }
    else if (Dir == 1)
    {
        resliceAxes->DeepCopy(coronalElements);
    }
    else if (Dir == 2)
    {
        resliceAxes->DeepCopy(sagittalElements);
    }
    //ui.inSlicePosition->update();

    resliceAxes->SetElement(0, 3, center[0]);
    resliceAxes->SetElement(1, 3, center[1]);
    resliceAxes->SetElement(2, 3, center[2]);

    reslice = vtkSmartPointer<vtkImageReslice>::New();
    reslice->SetInputConnection(m_pReader->GetOutputPort());
    //reslice->SetInputData(imageData);

    reslice->SetOutputDimensionality(2);             //指定输出的图像为一个二维图像
    reslice->SetResliceAxes(resliceAxes);            //设置变换矩阵
    reslice->SetInterpolationModeToLinear();         //指定切面提取中的插值方式为线性插值
    //reslice->SetInterpolationModeToCubic();          //三次线性插值
   // reslice->SetInterpolationModeToNearestNeighbor();//最近临插值

      //vtkLookupTable
    vtkSmartPointer<vtkWindowLevelLookupTable> colorTable = vtkSmartPointer<vtkWindowLevelLookupTable>::New();
    //colorTable->SetRange(0, 60);
    //colorTable->SetValueRange(0.0, 1.0);
    //colorTable->SetSaturationRange(0.0, 0.0);
    //colorTable->SetRampToLinear();
    colorTable->SetWindow(255);
    colorTable->SetLevel(127.5);
    //colorTable->SetNumberOfColors(3);
    //colorTable->SetTableValue(0, 0, 0, 0, 0);
    //colorTable->SetTableValue(1, 0.001, 0.001, 0.001, 1);
    //colorTable->SetTableValue(2, 1, 1, 1, 1);
    colorTable->Build();
    colorTable->BuildSpecialColors();
    //colorMap = vtkSmartPointer<vtkImageMapToColors>::New();
    //colorMap->SetLookupTable(colorTable);
    //colorMap->SetInputConnection(reslice->GetOutputPort());
    //colorMap->Update();

    vtkSmartPointer<vtkImageProperty>  imageProperty = vtkSmartPointer<vtkImageProperty>::New();
    double dbWindow,dbLevel;
    m_model->getColorWindowAndLevel(dbWindow, dbLevel);
    imageProperty->SetColorLevel(/*double*/dbLevel);   // 窗位
    imageProperty->SetColorWindow(/*double*/dbWindow);  // 窗
    //imageProperty->SetLookupTable(colorTable);


    blend = vtkSmartPointer<vtkImageBlend>::New();
 //   blend->SetOpacity(0, 0.5);
  //  blend->SetOpacity(1, 0.5);
   // blend->AddInputConnection(m_pReader->GetOutputPort());

    reslice->Update();
    colorMap = vtkSmartPointer<vtkImageMapToColors>::New();
    colorMap->SetInputConnection(reslice->GetOutputPort());
    colorMap->SetLookupTable(colorTable);
    colorMap->Update();

    blend->AddInputConnection(colorMap->GetOutputPort());
   //blend->AddInputConnection(reslice->GetOutputPort());

    blend->Update();

    imgActor = vtkSmartPointer<vtkImageActor>::New();
    // imgActor->SetInputData(colorMap->GetOutput());
    //imgActor->SetInputData(reslice->GetOutput());
    //imgActor->SetInputData(imageData);
    imgActor->SetInputData(blend->GetOutput());
    //imgActor->SetProperty(imageProperty);

    vtkSmartPointer<vtkTransform> trans =
        vtkSmartPointer<vtkTransform>::New();
    trans->PostMultiply();
    trans->Translate(1, 0, 0);
    //trans->RotateZ(180);
    trans->RotateX(180);

   // trans->RotateZ(30);
    imgActor->SetUserTransform(trans);

    renderer = vtkSmartPointer<vtkRenderer>::New();
    renderer->AddActor(imgActor);
    renderer->SetBackground(m_model->getBackground());
    renderer->ResetCamera();

    //vtkNew<vtkNamedColors> colors;
    //vtkNew<vtkTextProperty> tprop;
    //tprop->SetColor(colors->GetColor3d("Yellow").GetData());
    //tprop->ShadowOn();
    //tprop->SetFontSize(20);

    //vtkSmartPointer<vtkCubeAxesActor2D> cubeAxesActor = vtkSmartPointer<vtkCubeAxesActor2D>::New();
    //// 设置Camera
    //cubeAxesActor->SetCamera(renderer->GetActiveCamera());
    //// 设置FlyMode
    ////cubeAxesActor->SetFlyMode(vtkCubeAxesActor2D::VTK_FLY_CLOSEST_TRIAD);
    //cubeAxesActor->SetFlyModeToClosestTriad();
    //// 设置 显示图象
    //cubeAxesActor->SetViewProp(imgActor);
    //cubeAxesActor->SetAxisTitleTextProperty(tprop.GetPointer());
    //cubeAxesActor->SetUseBounds(true);
    ////cubeAxesActor->SetLabelFormat("%g mm");  //%g

    //// renderer中添加坐标轴
    //renderer->AddActor(cubeAxesActor);


    renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    renderWindow->AddRenderer(renderer);


    renderWindowInteractor = vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
    vtkSmartPointer<vtkInteractorStyleImage> imagestyle = vtkSmartPointer<vtkInteractorStyleImage>::New();
 
    //鼠标左键按住不放，上下移动调整窗位，左右移动调整窗宽
    //鼠标右键按住不放，上下移动放大缩小，或者使用鼠标滚轮
    renderWindowInteractor->SetInteractorStyle(imagestyle);
    renderWindowInteractor->SetRenderWindow(renderWindow);



    vtkImageInteractionCallback* callback = vtkImageInteractionCallback::New();
    callback->SetImageReslice(reslice);
    callback->SetInteractor(renderWindowInteractor);
    callback->SetImageMapToColors(colorMap);

    imagestyle->EnabledOff();
    imagestyle->AddObserver(vtkCommand::MouseMoveEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonPressEvent, callback);
    imagestyle->AddObserver(vtkCommand::LeftButtonReleaseEvent, callback);

    ui.widgetMeasure->SetInteractor(renderWindowInteractor);
    ui.widget->setRenderWindow(renderWindow);


    //vtkSmartPointer< vtkResliceCursorWidget > resliceCursorWidget = vtkSmartPointer< vtkResliceCursorWidget >::New();
    //resliceCursorWidget->SetInteractor(renderWindowInteractor);
    //resliceCursorWidget->SetDefaultRenderer(renderer);
    //resliceCursorWidget->SetEnabled(1);

    renderWindowInteractor->Start();
    std::string strTitle = "";
    //必须 reslice 配置完成后再设置inSlicePosition
    //inSlicePosition 更改需要调用reslice
    ui.inSlicePosition->setMinimum(0);
    if (Dir == 0)
    {
        ui.inSlicePosition->setMaximum(dim[2] - 1);
        ui.inSlicePosition->setValue((dim[2]) / 2);
        strTitle = "X-Z";
    }
    else if (Dir == 1)
    {
        ui.inSlicePosition->setMaximum(dim[1] - 1);
        ui.inSlicePosition->setValue(dim[1] / 2);
        strTitle = "X-Y";
    }
    else if (Dir == 2)
    {
        ui.inSlicePosition->setMaximum(dim[0] - 1);
        ui.inSlicePosition->setValue(dim[0] / 2);
        strTitle = "Y-Z";
    }

    auto textActor =  vtkSmartPointer<vtkTextActor>::New();
    textActor->SetInput(strTitle.c_str());
    //textActor->SetPosition2(20, ui.widget->height());
    textActor->SetPosition2(100, 100);
    textActor->GetTextProperty()->SetColor(1.0, 1.0, 1.0);
    textActor->GetTextProperty()->SetFontSize(12);
    renderer->AddActor2D(textActor);

    vtkSmartPointer<vtkWindowToImageFilter> windowto_image_filter;
    windowto_image_filter = vtkSmartPointer<vtkWindowToImageFilter>::New();
    windowto_image_filter->SetInput(renderWindow);
    windowto_image_filter->SetScale(1);
    windowto_image_filter->SetInputBufferTypeToRGB();
    windowto_image_filter->ReadFrontBufferOff();

    m_writer = vtkSmartPointer<vtkJPEGWriter>::New();
    m_writer->SetInputConnection(windowto_image_filter->GetOutputPort());
    renderWindow->Render();

    m_isInitialized = true;
    return true;
}

void ViewPanelSlice::mouseDoubleClickEvent(QMouseEvent* event)
{
    emit  mouseDoubleClickSig(m_Dir);
}

void ViewPanelSlice::on_inSlicePosition_valueChanged(int value)
{
    if (reslice == NULL) return;
    
    blend->Update();
    reslice->Update();
    // Update the text output
    int pos = ui.inSlicePosition->value();
    int lim = ui.inSlicePosition->maximum();

    double sliceSpacing = reslice->GetOutput()->GetSpacing()[2];
    vtkMatrix4x4* matrix = reslice->GetResliceAxes();
    // move the center point that we are slicing through
    double point[4];
    double center[4];

    double ClipPos[6];
    m_model->GetClippingPos(ClipPos);

    if (m_Dir == 0)
    {
        if (pos < ClipPos[4] || pos> ClipPos[5])
        {
            matrix->SetElement(2, 3, -1);
        }
        else
        {
            matrix->SetElement(2, 3, pos);
        }
        
        m_model->SetAxisPoint(2,pos);
    }
    else if (m_Dir == 1)
    {
        if (pos < ClipPos[2] || pos> ClipPos[3])
        {
            matrix->SetElement(1, 3, -1);
        }
        else
        {
            matrix->SetElement(1, 3, pos);
        }
        m_model->SetAxisPoint(1, pos);
    }
    else if (m_Dir == 2)
    {
        if (pos < ClipPos[0] || pos> ClipPos[1])
        {
            matrix->SetElement(0, 3, -1);
        }
        else
        {
            matrix->SetElement(0, 3, pos);
        }

        m_model->SetAxisPoint(0, pos);
    }
    //mapToColors->Update();
    reslice->Update();
    renderWindow->Render();
    QString str = QString("%1/%2").arg(pos+1).arg(lim+1);
    ui.SliceInfoLabel->setText(str);
 
    emit SlicePositionChangedSig();
}

void ViewPanelSlice::on_btnScreenshot_clicked()
{
    QDateTime dateTime = QDateTime::currentDateTime();//获取系统当前的时间
    QString qstr = dateTime.toString("MM-dd hhmmss");//格式化时间
    std::string strPath = m_model->GetstrSavePath();
    std::string fileName = strPath+"/3D-viewer " + qstr.toStdString() + ".jpg";
    m_writer->GetInputAlgorithm()->Modified();
    m_writer->SetFileName(fileName.c_str());
    m_writer->Write();
}
void ViewPanelSlice::on_btnMeasure_clicked()
{
    m_Measure = !m_Measure;
    if (m_Measure)
    {
        ui.btnMeasure->setChecked(true);
        ui.widgetMeasure->show();
        ui.layoutInfo->addWidget(ui.widgetMeasure);
    }
    else
    {
        ui.btnMeasure->setChecked(false);
        ui.widgetMeasure->hide();
        ui.layoutInfo->removeWidget(ui.widgetMeasure);
    }
}

void ViewPanelSlice::on_btnRotate_clicked()
{
    static double  data = 0;
    ((vtkTransform*)imgActor->GetUserTransform())->RotateZ(data+90);
    renderWindow->Render();
}

void ViewPanelSlice::ClippingSize(double clipping[6])
{
    if (!m_isInitialized || !reslice || !blend || !m_imageData) {
        return;
    }
    reslice->Update();
    blend->Update();
    int dim[3];
    m_imageData->GetDimensions(dim);      //3D 大小
    //XY面
    if (m_Dir == 0)
    {
        reslice->SetOutputOrigin(-dim[0]/ 2, -dim[1] / 2, 0);
        reslice->SetOutputExtent(clipping[0], clipping[1],
            clipping[2], clipping[3], 0, 0);
    }
    else if(m_Dir == 1)//XZ面
    {
        reslice->SetOutputOrigin(-dim[0] / 2, -dim[2] / 2,  0);
        reslice->SetOutputExtent(clipping[0], clipping[1], clipping[4], clipping[5],
            0, 0);
    }
    else if (m_Dir == 2)//YZ面
    {
        reslice->SetOutputOrigin(-dim[1] / 2 , -dim[2] / 2, 0);
        reslice->SetOutputExtent(clipping[2], clipping[3], dim[2]-clipping[5], dim[2]-clipping[4], 0, 0);
    }
    renderWindow->Render();
}
void ViewPanelSlice::SetTopWidgetEnable(bool state)
{

}

void ViewPanelSlice::upDataContrast()
{
    double win, level;
    m_model->getColorWindowAndLevel(win,level);
    imgActor->GetProperty()->SetColorLevel(level);
    imgActor->GetProperty()->SetColorWindow(win);
 
   /*vtkWindowLevelLookupTable* colorTable = 
        (vtkWindowLevelLookupTable*)imgActor->GetProperty()->GetLookupTable();
    colorTable->ResetAnnotations();
    colorTable->SetNumberOfColors(m_model->GetContrastList().size());
    int i = 0;
    for (auto it : m_model->GetContrastList())
    {
        colorTable->SetTableValue(it.X(), it.Y(), it.Y(), it.Y(), it.Y());        
        ++i;
    }
    colorTable->SetRampToLinear();
    colorTable->Build();
    colorTable->BuildSpecialColors();*/
    imgActor->Modified();
    renderWindow->Render();
}

void ViewPanelSlice::upDataRead(int flg)
{
    if (!m_isImageDataInitialized || !m_imageData) {
        return;
    }

    if (flg == 1)
    {
        if (blend->GetNumberOfInputs() == 2)
        {
            blend->RemoveInputConnection(0, 1);
            blend->Modified();
        }
    }
    int extent[6];
    double spacing[3];
    double origin[3];
    int dim[3];
    m_imageData->GetDimensions(dim);    //3D 大小
    m_imageData->GetExtent(extent);     //图像范围
    m_imageData->GetSpacing(spacing);   //像素间隔
    m_imageData->GetOrigin(origin);     //获取图像中心位置

    //计算图像中心位置
    double center[3];
    center[0] = origin[0] + spacing[0] * 0.5 * (extent[0] + extent[1]);
    center[1] = origin[1] + spacing[1] * 0.5 * (extent[2] + extent[3]);
    center[2] = origin[2] + spacing[2] * 0.5 * (extent[4] + extent[5]);

    vtkMatrix4x4*  resliceAxes = reslice->GetResliceAxes();

    resliceAxes->SetElement(0, 3, center[0]);
    resliceAxes->SetElement(1, 3, center[1]);
    resliceAxes->SetElement(2, 3, center[2]);
    if (m_Dir == 0)
    {
        ui.inSlicePosition->setMaximum(dim[2] - 1);
        ui.inSlicePosition->setValue((dim[2]) / 2);
    }
    else if (m_Dir == 1)
    {
        ui.inSlicePosition->setMaximum(dim[1] - 1);
        ui.inSlicePosition->setValue(dim[1] / 2);
    }
    else if (m_Dir == 2)
    {
        ui.inSlicePosition->setMaximum(dim[0] - 1);
        ui.inSlicePosition->setValue(dim[0] / 2);
    }
    //test add
    colorMap->Update();

    renderer->Modified();
    renderer->ResetCamera();
    renderWindow->Render();
}
void ViewPanelSlice::SetBackgound()
{
    renderer->SetBackground(m_model->getBackground());
    renderer->Modified();
    renderWindow->Render();
}