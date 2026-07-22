#include "ViewPanel3D.h"
#include "SaveFile.h"

#include "AlgorithmDialog.h"
#include "AlgorithmObj.h"
#include <QProgressDialog>
#include "WaitDialog.h"

#include <QTimer>
#include <vtkTIFFReader.h>
#include <vtkSmartPointer.h>
#include <vtkSmartVolumeMapper.h>
#include <vtkPiecewiseFunction.h>

#include <vtkExtractVOI.h>
#include <QDir>

#include <vtkStructuredPointsReader.h>
#include <vtkStructuredPoints.h>
#include <vtkVolumeProperty.h>
#include <vtkColorTransferFunction.h>
#include <vtkVolume.h>
#include <vtkCamera.h>

#include "vtkImageReslice.h"
#include "vtkWindowLevelLookupTable.h"
#include "vtkImageMapToColors.h"
#include "vtkImageActor.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkImageData.h"

#include <vtkImageViewer2.h>

#include <vtkAutoInit.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImageFlip.h>
#include "vtkTestProgressFilter.h";
#include "vtkBoxWidget.h"

#include "vtkPolyDataMapper.h"
#include "vtkTriangleFilter.h"
#include "vtkQuadricDecimation.h"
#include "vtkContourFilter.h"
#include "vtkOutlineFilter.h"

#include "vtkProperty.h"
#include "vtkImageDataGeometryFilter.h"

#include "vtkGPUVolumeRayCastMapper.h"
#include "vtkGenericRenderWindowInteractor.h"
#include "vtkInteractorStyleTrackballCamera.h"

#include "vtkTransform.h"
#include "vtkBoxWidget2.h"

#include "vtkWidgetRepresentation.h"

#include "vtkImageResample.h"
#include "vtkFixedPointVolumeRayCastMapper.h"

#include "vtkLineSource.h"
#include "GlobalModel.h"
#include "vtkImageAlgorithm.h"

#include <vtkAxesActor.h>
#include <vtkCaptionActor2D.h>
#include <vtkProperty2D.h>
#include <vtkTextProperty.h>
#include <vtkTextActor.h>
#include <vtkWindowToImageFilter.h>
#include <vtkJPEGWriter.h>
#include <Python.h>
#include <object.h>
#include <vtkLight.h>
#include <QMessageBox>
#include <QDateTime>
#include <vtkCubeAxesActor.h>
#include <vtkTexture.h>
#include <vtkMultiVolume.h>

#include <vtkCellLocator.h>
#include <vtkVolumePicker.h>
#include <vtkDataSetMapper.h>
#include <vtkConeSource.h>

#include <vtkImageMagnify.h>
#include <vtkImageShrink3D.h>
#include <vtkImageChangeInformation.h>

#include "vtkImageMask.h"
#include "vtkImageDataToFilter.h"

#include "vtkClipVolume.h"
#include "vtkAlgorithmOutput.h"

#include "WindowInteractorCmd3D.h"

std::list<ViewPanel3D*> ViewPanel3D::m_listRenderWindow = std::list<ViewPanel3D*>();
ViewPanel3D::ViewPanel3D(QWidget *parent)
    : QWidget(parent)
    , m_qtimerUpData(nullptr)
    , m_timerRotate(nullptr)
    , m_3DScreeShotFilePath("")
{
    ui.setupUi(this);

    setAcceptDrops(true); // 允许窗口部件接收拖放事件

    renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    ui.widget->setRenderWindow(renderWindow);

    ui.sidebar->setStyleSheet("background-color:#303030;");
    m_pRender = NULL;
    m_model = GlobalModel::New();
    IsOriginalShow = false;
    m_isMaster = true;
    m_CommonChildCamera = false;
    m_AddImagedata = NULL;

    m_boneExtractorBackup = vtkSmartPointer<vtkMarchingCubes>::New();

    m_qtimerUpData = new QTimer(this);
    m_timerRotate = new QTimer(this);

    connect(m_qtimerUpData, &QTimer::timeout, this, &ViewPanel3D::timerupDataSlot, Qt::DirectConnection);
    connect(m_timerRotate, &QTimer::timeout, this, &ViewPanel3D::RotateSlot, Qt::DirectConnection);
}

ViewPanel3D::~ViewPanel3D()
{
    if (m_qtimerUpData) {
        m_qtimerUpData->stop();
    }
    if (m_timerRotate) {
        m_timerRotate->stop();
    }

    if (Interactor)
    {
        Interactor->RemoveAllObservers();
        Interactor->SetRenderWindow(nullptr);
    }
    if (m_boxWidget)
    {
        m_boxWidget->EnabledOff();
        m_boxWidget->SetInteractor(nullptr);
    }
   
    for (auto it = m_listRenderWindow.begin(); it != m_listRenderWindow.end();) {
        if ( *it == this) {
            it = m_listRenderWindow.erase(it);
            break;
        }
        it++;
    }
}

void ViewPanel3D::ClearScene()
{
    handleStopUpdateTimer();
    handleStopRotateTimer();
    // 先解绑交互、观察者和盒子部件，防止回调会落在已经被删除的对象上
    if (m_boxWidget)
    {
        m_boxWidget->EnabledOff();
        m_boxWidget->SetInteractor(nullptr);
        m_boxWidget = nullptr;
    }
    if (Interactor)
    {
        vtkInteractorObserver* currentObserver = Interactor->GetInteractorStyle();
        vtkInteractorStyle* currentStyle = dynamic_cast<vtkInteractorStyle*>(currentObserver);
        if (currentStyle != nullptr)
        {
            MouseInteractorMovePointer* moveStyle = dynamic_cast<MouseInteractorMovePointer*>(currentStyle);
            if (moveStyle != nullptr && moveStyle->drawPoint == m_mouseLineDraw.GetPointer())
            {
                moveStyle->drawPoint = nullptr;
            }
            Interactor->SetInteractorStyle(nullptr);
        }
        Interactor->RemoveAllObservers();
        Interactor->SetRenderWindow(nullptr);
        Interactor = nullptr;
    }
    m_BoxCallback = nullptr;
    picker = nullptr;
    m_mouseLineDraw = nullptr;

    for (auto it = m_listRenderWindow.begin(); it != m_listRenderWindow.end();)
    {
        if (*it == this)
        {
            it = m_listRenderWindow.erase(it);
        }
        else
        {
            ++it;
        }
    }

    if (m_pRender) {
        m_pRender->RemoveAllViewProps();
        if (renderWindow) {
            renderWindow->RemoveRenderer(m_pRender);
        }
        m_pRender = nullptr;
    }

    // 清空与体渲染相关的VTK对象（智能指针置空自动释放）
    m_MainMapper = nullptr;
    l_volume_property = nullptr;
    overlappingVol = nullptr;
    m_mainVolume = nullptr;
    m_imageData = nullptr;
    m_pAxesActor = nullptr;
    m_pCubeAxesActor = nullptr;
    l_trackball = nullptr;

    if (renderWindow) {
        renderWindow->Render();
    }

    if (m_boneExtractorBackup) {
        m_boneExtractorBackup->SetInputData(nullptr);
        m_boneExtractorBackup->RemoveAllInputs();
    }
}

bool ViewPanel3D::SetReader(vtkImageAlgorithm* reader, bool isMaster)
{
    m_isMaster = isMaster;
    m_pReader = reader;

    //同步 子 相机
    m_qtimerUpData = new QTimer(this);
    m_qtimerUpData->setInterval(1000);
    connect(m_qtimerUpData, SIGNAL(timeout()), this, SLOT(timerupDataSlot()));
    m_qtimerUpData->start();

    //旋转
    m_timerRotate = new QTimer(this);
    m_timerRotate->setTimerType(Qt::PreciseTimer);
    connect(m_timerRotate, SIGNAL(timeout()), this, SLOT(RotateSlot()));
    m_timerRotate->setInterval(50);


    SetImageData(reader->GetOutput());


    return true;
}

bool ViewPanel3D::SetImageData(vtkImageData* imageData)
{
    m_imageData = imageData;

    int dims[3];
    imageData->GetDimensions(dims);

    //渲染器
    m_pRender = vtkSmartPointer<vtkRenderer>::New();
    renderWindow->AddRenderer(m_pRender);
    m_pRender->SetBackground(m_model->getBackground());
    m_pRender->SetBackground2(m_model->getBackground());// 设置页面顶部颜色值
    m_pRender->SetGradientBackground(1);

    //交互器
    l_trackball = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    Interactor = vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
    Interactor->SetInteractorStyle(l_trackball);
    Interactor->SetRenderWindow(renderWindow);
    Interactor->GetInteractorStyle()->SetDefaultRenderer(m_pRender);

    //映射器
    m_MainMapper = vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
    m_MainMapper->SetFinalColorWindow(1.0);
    m_MainMapper->SetFinalColorLevel(0.5);
    m_MainMapper->SetGlobalIlluminationReach(0.2);
    m_MainMapper->SetVolumetricScatteringBlending(1);

    //体积属性
    l_volume_property = vtkSmartPointer<vtkVolumeProperty>::New();
    l_volume_property->SetInterpolationTypeToLinear();
    l_volume_property->ShadeOn();
    l_volume_property->SetAmbient(0.1);
    l_volume_property->SetDiffuse(0.4);
    l_volume_property->SetSpecular(0.5);
    l_volume_property->SetSpecularPower(100);

    //灰度值变化梯度与不透明度的关系
    vtkSmartPointer <vtkPiecewiseFunction> gradient = vtkSmartPointer < vtkPiecewiseFunction>::New();
    gradient->AddPoint(0, 0.0);
    gradient->AddPoint(10, 0.5);
    gradient->AddPoint(70, 1.0);

    //三维体积
    m_mainVolume = vtkSmartPointer<vtkVolume>::New();
    m_mainVolume->SetProperty(l_volume_property);

    overlappingVol = vtkSmartPointer<vtkMultiVolume>::New();
    overlappingVol->SetMapper(m_MainMapper);

    m_MainMapper->SetInputConnection(0, m_pReader->GetOutputPort());
    overlappingVol->SetVolume(m_mainVolume, 0);

    m_pRender->AddVolume(overlappingVol);
    m_pRender->UseDepthPeelingForVolumesOn();

    //void vtkCamera::SetViewUp(double vx, double vy, double vz); % 朝上方向，默认为(0, 1, 0)
    //void vtkCamera::SetPosition(double x, double y, double z);% 相机位置，默认为(0, 0, 1)
    //void vtkCamera::SetFocalPoint(double x, double y, double z); % 焦点，默认为(0, 0, 0)
    //void vtkCamera::SetClippingRange(double dNear, double dFar); % 前后裁剪平面位置，默认为(0.1, 1000)
    //void vtkCamera::SetViewAngle(double angle);% 视角，默认为30度


    // setup Box interactive widget 
    boxRep = vtkSmartPointer < vtkBoxRepresentation>::New();
    boxRep->SetInsideOut(true);


    m_boxWidget = vtkSmartPointer <vtkBoxWidget2>::New();
    m_boxWidget->SetRepresentation(boxRep);
    m_boxWidget->SetInteractor(Interactor);
    m_boxWidget->GetRepresentation()->SetPlaceFactor(1.0);
    m_boxWidget->GetRepresentation()->PlaceWidget(imageData->GetBounds());
    m_boxWidget->SetRotationEnabled(false);//旋转
    m_boxWidget->SetScalingEnabled(true);
    m_boxWidget->SetTranslationEnabled(false);
    //m_boxWidget->On();


    m_BoxCallback = vtkSmartPointer <vtkBoxCallback>::New();
    m_BoxCallback->SetMapper(m_MainMapper);
    m_BoxCallback->SetActor(m_mainVolume);
    m_BoxCallback->SetView(this);
    m_BoxCallback->SetReader(m_pRender);
    m_boxWidget->AddObserver(vtkCommand::InteractionEvent, m_BoxCallback);

    //static vtkSmartPointer <vtkRenderEventCallback>  RenderEventCallback = vtkSmartPointer <vtkRenderEventCallback>::New();
    //Interactor->AddObserver(vtkCommand::RenderEvent, RenderEventCallback);
    vtkColorTransferFunction* color = m_mainVolume->GetProperty()->GetRGBTransferFunction();
    color->RemoveAllPoints();

    //绘制坐标轴
    for (int i = 0; i < 3; i++)
    {
        // Create the line source (no point coordinates yet)
        m_AxisLineSource[i] = vtkSmartPointer<vtkLineSource>::New();
        m_AxisLineSource[i]->SetResolution(10);
        // Create mapper, actor, etc
        vtkSmartPointer<vtkPolyDataMapper> mapper =
            vtkSmartPointer<vtkPolyDataMapper>::New();

        mapper->SetInputConnection(m_AxisLineSource[i]->GetOutputPort());

        m_AxisActor[i] = vtkSmartPointer<vtkActor>::New();
        m_AxisActor[i]->SetMapper(mapper);

        m_AxisActor[i]->SetVisibility(false);

        m_AxisActor[i]->GetProperty()->SetColor(254 / 255.0, 100 / 255.0, 0 / 255.0);
        m_pRender->AddActor(m_AxisActor[i]);
    }


    //坐标轴显示
    int AXIS_LEN = 100;
    m_pAxesActor = vtkSmartPointer<vtkAxesActor>::New();
    m_pAxesActor->SetPosition(0, 0, 0);
    m_pAxesActor->SetTotalLength(AXIS_LEN, AXIS_LEN, AXIS_LEN);
    // actor2->SetShaftType(0);
    m_pAxesActor->SetAxisLabels(1);
    m_pAxesActor->SetCylinderRadius(0.02);
    m_pAxesActor->SetScale(1.2);


    m_pAxesActor->SetXAxisLabelText("X ");
    m_pAxesActor->SetYAxisLabelText("Z");
    m_pAxesActor->SetZAxisLabelText("Y");
    m_pAxesActor->GetXAxisCaptionActor2D()->GetTextActor()->SetTextScaleModeToNone();
    m_pAxesActor->GetYAxisCaptionActor2D()->GetTextActor()->SetTextScaleModeToNone();
    m_pAxesActor->GetZAxisCaptionActor2D()->GetTextActor()->SetTextScaleModeToNone();
    m_pAxesActor->GetXAxisCaptionActor2D()->GetCaptionTextProperty()->SetFontSize(16);
    m_pAxesActor->GetYAxisCaptionActor2D()->GetCaptionTextProperty()->SetFontSize(16);
    m_pAxesActor->GetZAxisCaptionActor2D()->GetCaptionTextProperty()->SetFontSize(16);

    m_pAxesActor->GetYAxisCaptionActor2D()->GetProperty()->SetColor(1, 0, 0);//修改X字体颜色为红色
    m_pAxesActor->GetZAxisCaptionActor2D()->GetProperty()->SetColor(1, 0, 0);//修改X字体颜色为红色
    m_pAxesActor->GetXAxisCaptionActor2D()->GetProperty()->SetColor(1, 0, 0);//修改X字体颜色为红色
    m_pAxesActor->VisibilityOff();
    m_pRender->AddActor(m_pAxesActor);


    //文字显示
    m_pTextActor = vtkSmartPointer<vtkTextActor>::New();
    //textActor->SetInput(strInfo.c_str());
    m_pTextActor->SetPosition2(20, 40);
    m_pTextActor->GetTextProperty()->SetColor(0, 0, 0);
    m_pTextActor->GetTextProperty()->SetFontSize(12);
    m_pRender->AddActor2D(m_pTextActor);


    //保存截图的图片
    vtkSmartPointer<vtkWindowToImageFilter> windowto_image_filter;
    windowto_image_filter = vtkSmartPointer<vtkWindowToImageFilter>::New();
    windowto_image_filter->SetInput(renderWindow);
    windowto_image_filter->SetScale(1);
    windowto_image_filter->SetInputBufferTypeToRGB();
    windowto_image_filter->ReadFrontBufferOff();

    m_writer = vtkSmartPointer<vtkJPEGWriter>::New();
    m_writer->SetInputConnection(windowto_image_filter->GetOutputPort());


    //3测量坐标显示
    m_pCubeAxesActor = vtkSmartPointer<vtkCubeAxesActor>::New();
    m_pCubeAxesActor->VisibilityOff();
    m_pCubeAxesActor->SetCamera(m_pRender->GetActiveCamera());
    m_pCubeAxesActor->SetBounds(imageData->GetBounds());//imageData为一个3维的vtkImageData数据
    m_pCubeAxesActor->SetXTitle("X /mm");//设置X轴的标签
    m_pCubeAxesActor->SetYTitle("Depth /mm");
    m_pCubeAxesActor->SetZTitle("Y /mm");
    m_pCubeAxesActor->GetTitleTextProperty(0)->SetColor(1.0, 0.0, 1.0);//设置x轴的标题的颜色为
    m_pCubeAxesActor->GetLabelTextProperty(0)->SetColor(1.0, 0.0, 1.0);//设置x轴的标签label颜色
    m_pCubeAxesActor->GetTitleTextProperty(1)->SetColor(0.0, 1.0, 0.0);
    m_pCubeAxesActor->GetLabelTextProperty(1)->SetColor(0.0, 1.0, 0.0);
    m_pCubeAxesActor->GetTitleTextProperty(2)->SetColor(0.5, 0.5, 1.0);
    m_pCubeAxesActor->GetLabelTextProperty(2)->SetColor(0.5, 0.5, 1.0);

    //开启x、y、z轴的网格线绘制
    m_pCubeAxesActor->DrawXGridlinesOn();
    m_pCubeAxesActor->DrawYGridlinesOn();
    m_pCubeAxesActor->DrawZGridlinesOn();

    m_pCubeAxesActor->GetXAxesGridlinesProperty()->SetColor(0, 0.5, 0);
    m_pCubeAxesActor->GetYAxesGridlinesProperty()->SetColor(0, 0.5, 0);
    m_pCubeAxesActor->GetZAxesGridlinesProperty()->SetColor(0, 0.5, 0);

    //设置x、y、z轴的内部网格线不绘制
    m_pCubeAxesActor->SetDrawXInnerGridlines(false);
    m_pCubeAxesActor->SetDrawYInnerGridlines(false);
    m_pCubeAxesActor->SetDrawZInnerGridlines(false);

    //指定网格线呈现的样式
    //m_pCubeAxesActor->SetGridLineLocation(3);
    //指定一种模式来控制轴的绘制方式
    //m_pCubeAxesActor->SetFlyMode(1);
    ////设置惯性因子，该惯性因子控制轴切换位置的频率（从一个轴跳到另一个轴）
    //m_pCubeAxesActor->SetInertia(10);

    //m_pRender->AddActor(m_pCubeAxesActor);

    //绘制箭头红绿帽
    /*vtkSmartPointer<vtkMarchingCubes> boneExtractor = vtkSmartPointer<vtkMarchingCubes>::New();
    boneExtractor->SetInputConnection(m_pReader->GetOutputPort());
    boneExtractor->SetValue(0, 1150);
    boneExtractor->Update();

    static vtkSmartPointer<vtkCellLocator> boneLocator = vtkSmartPointer<vtkCellLocator>::New();
    boneLocator->SetDataSet(boneExtractor->GetOutput());
    boneLocator->LazyEvaluationOn();*/

    //-------------------------------------------------
    QElapsedTimer timer;
    timer.start();

    // 使用静态变量避免重复创建
    static vtkSmartPointer<vtkMarchingCubes> boneExtractor = vtkSmartPointer<vtkMarchingCubes>::New();
    static vtkSmartPointer<vtkCellLocator> boneLocator = vtkSmartPointer<vtkCellLocator>::New();

    // 只有在数据改变时才重新计算
    bool needUpdate = true;
    if (boneExtractor->GetInputConnection(0, 0) != m_pReader->GetOutputPort()) {
        boneExtractor->SetInputConnection(m_pReader->GetOutputPort());
        boneExtractor->SetValue(0, 1150);
    }
    else {
        // 检查数据是否已修改
        vtkImageData* inputData = vtkImageData::SafeDownCast(m_pReader->GetOutputDataObject(0));
        if (inputData && inputData->GetMTime() < boneExtractor->GetMTime()) {
            needUpdate = false;
        }
    }

    if (needUpdate) {
        // 降低计算精度换取速度
        boneExtractor->SetComputeNormals(0);    // 不计算法线
        boneExtractor->SetComputeGradients(0);  // 不计算梯度
        boneExtractor->SetComputeScalars(0);    // 不计算标量

        boneExtractor->Update();
        //qDebug() << "等值面提取耗时:" << timer.elapsed() << "ms";
    }

    boneLocator->SetDataSet(boneExtractor->GetOutput());
    boneLocator->LazyEvaluationOn();
    //----------------------------------------------------
    picker = vtkSmartPointer<vtkVolumePicker>::New();
    picker->SetTolerance(1e-6);
    picker->SetVolumeOpacityIsovalue(0.1);
    //locator is optional, but improves performance for large polydata
    picker->AddLocator(boneLocator);

    static  vtkSmartPointer<vtkConeSource> coneSource = vtkSmartPointer<vtkConeSource>::New();
    coneSource->CappingOn();
    coneSource->SetHeight(12);
    coneSource->SetRadius(5);
    coneSource->SetResolution(31);
    coneSource->SetCenter(6, 0, 0);
    coneSource->SetDirection(-1, 0, 0);


    static  vtkSmartPointer<vtkDataSetMapper> coneMapper = vtkSmartPointer<vtkDataSetMapper>::New();
    coneMapper->SetInputConnection(coneSource->GetOutputPort());

    vtkSmartPointer<vtkActor> redCone = vtkSmartPointer<vtkActor>::New();
    redCone->PickableOff();
    redCone->SetMapper(coneMapper);
    redCone->GetProperty()->SetColor(1, 0, 0);

   static  vtkSmartPointer<vtkActor> greenCone = vtkSmartPointer<vtkActor>::New();
    greenCone->PickableOff();
    greenCone->SetMapper(coneMapper);
    greenCone->GetProperty()->SetColor(0, 1, 0);

    //Add the two cones(or just one, if you want);
    m_pRender->AddViewProp(redCone);
    m_pRender->AddViewProp(greenCone);


   static  vtkSmartPointer<vtkMyMouseCommandPicker> mouseCommand = vtkSmartPointer <vtkMyMouseCommandPicker>::New();

    mouseCommand->renWin = renderWindow;
    mouseCommand->ren = m_pRender;
    mouseCommand->iren = Interactor;
    mouseCommand->picker = picker;
    mouseCommand->redCone = redCone;
    mouseCommand->greenCone = greenCone;
    Interactor->AddObserver(vtkCommand::MouseMoveEvent, mouseCommand);




    m_mouseLineDraw = vtkSmartPointer <vtkMyMouseCommandDrawPoint>::New();
    m_mouseLineDraw->Interactor = Interactor;
    m_mouseLineDraw->m_pRender = m_pRender;
    m_mouseLineDraw->picker = mouseCommand;
    Interactor->AddObserver(vtkCommand::LeftButtonDoubleClickEvent, m_mouseLineDraw);
    //mouseCommandDraw->setLineName("line_1");

    // 每个示例创建独立的交互样式，避免静态共享导致的状态冲突
    vtkSmartPointer<MouseInteractorMovePointer> MovePointer = vtkSmartPointer <MouseInteractorMovePointer>::New();

    if (Interactor == nullptr)
    {
        cerr << "Error: Interactor is null in SetImageData" << endl;
        return false;
    }
    if (renderWindow == nullptr)
    {
        cerr << "Error: renderWindow is null in SetImageData" << endl;
        return false;
    }
    if (Interactor->GetRenderWindow() != renderWindow)
    {
        Interactor->SetRenderWindow(renderWindow);
    }
    MovePointer->SetDefaultRenderer(m_pRender);
    MovePointer->drawPoint = m_mouseLineDraw.GetPointer();

    vtkInteractorObserver* oldObserver = Interactor->GetInteractorStyle();
    vtkInteractorStyle* oldStyle = dynamic_cast<vtkInteractorStyle*>(oldObserver);
    if (oldStyle != nullptr && oldStyle != MovePointer.GetPointer())
    {
        Interactor->SetInteractorStyle(nullptr);
        QApplication::processEvents();
    }

    try {
        Interactor->SetInteractorStyle(MovePointer);
    }
    catch (const std::exception& e)
    {
        cerr << "Error: Exception in SetInteractorStyle:" << e.what() << endl;
        return false;
    }
    catch (...)
    {
        cerr << "Error: Unknown exception in SetInteractorStyle:" << endl;
        return false;
    }
    

    m_listRenderWindow.push_back(this);

    bool exists = false;
    for (auto it = m_listRenderWindow.begin(); it != m_listRenderWindow.end(); ++it)
    {
        if ((*it) == this) 
        {
            exists = true;
            break;
        }
    }
    if (!exists)
    {
        m_listRenderWindow.push_back(this);
    }

    renderWindow->Render();

    return true;
}


void ViewPanel3D::SetCommonChildCamera(bool state)
{
    m_CommonChildCamera = state;
    for (auto it = m_listRenderWindow.begin(); it != m_listRenderWindow.end(); ++it)
    {
        if ((*it) == this)
        {
            continue;
        }
        if (state)
        {
            (*it)->SetCamera(m_pRender->GetActiveCamera());
        }
        else
        {
            (*it)->SetCamera(nullptr);
        }
    }
}
void ViewPanel3D::SetCamera(vtkCamera* cam)
{
    if (m_pRender == nullptr)
    {
        return;
    }
    if (cam == nullptr)
    {
        vtkSmartPointer<vtkCamera> newCam = vtkSmartPointer<vtkCamera>::New();
        newCam->SetViewUp(m_pRender->GetActiveCamera()->GetViewUp());
        newCam->SetFocalPoint(m_pRender->GetActiveCamera()->GetFocalPoint());
        newCam->SetPosition(m_pRender->GetActiveCamera()->GetPosition());
        m_pRender->SetActiveCamera(newCam);
    }
    else
    {
        m_pRender->SetActiveCamera(cam);
    }
    m_pRender->ResetCamera();
    m_pRender->Render();
}

bool ViewPanel3D::AddImageReaderData(vtkImageAlgorithm* iamgeFilter)
{
    if (m_pReader->GetOutput() == NULL || m_pReader->GetOutput()->GetScalarPointer() == NULL
        || iamgeFilter->GetOutput() == NULL || iamgeFilter->GetOutput()->GetScalarPointer() == NULL)
    {
        return false;
    }
    char* headOld = (char*) m_pReader->GetOutput()->GetScalarPointer();
    unsigned char * headAlg = (unsigned char* )(iamgeFilter->GetOutput()->GetScalarPointer());
    int step = 0;
#pragma omp parallel  for
    for (long long i = 0; i < iamgeFilter->GetOutput()->GetNumberOfPoints(); ++i)
    {
        if (*(headAlg+i) != 0)
        {
            *(headOld + i) = 0xff;
        }
        else
        {
            if (*(headOld + i) == 0xff)
            {
                *(headOld + i) = 0xfe;
            }
        }
    }
    m_pReader->GetOutput()->Modified();

    vtkColorTransferFunction* color = m_mainVolume->GetProperty()->GetRGBTransferFunction();
    color->RemoveAllPoints();
    color->AddRGBPoint(0, 0, 0, 0);
    color->AddRGBPoint(254, 1, 1, 1);
    
    double *rgb= m_model->getAlgTagColor();
    color->AddRGBPoint(255, rgb[0], rgb[1], rgb[2]);


    m_mainVolume->GetProperty()->Modified();


    //vtkNew<vtkImageMask> inverseMaskFilter;
    //inverseMaskFilter->SetInputConnection(0, m_pReader->GetOutputPort());
    //inverseMaskFilter->SetInputConnection(1, iamgeFilter->GetOutputPort());
    //inverseMaskFilter->SetMaskedOutputValue(0, 0, 0);
    //inverseMaskFilter->NotMaskOn();
    //inverseMaskFilter->Update();

    //m_MainMapper->SetInputConnection(0, inverseMaskFilter->GetOutputPort());
    //m_MainMapper->Update();
   
 //使用VTK bend进行组合显示
#if 0
    vtkSmartPointer < vtkVolumeProperty> volume_property = vtkSmartPointer < vtkVolumeProperty>::New();
    // Volume property, light, shading 
    volume_property = vtkSmartPointer < vtkVolumeProperty>::New();
    volume_property->SetInterpolationTypeToLinear();
    volume_property->ShadeOn();


    // 环境光系数(Ambient): 光线照射到物体材质上，
    //经过多次反射后最终遗留在环境中的光线强度，越大时，物体偏亮
    volume_property->SetAmbient(0.4);//0.3

    // 漫反射系数(Diffuse): 光线照射到物体材质上，
    //经过漫反射后形成的光线强度, 越大时，物体偏亮
    volume_property->SetDiffuse(0.6);//0.8

    // 镜面反射系数(Specular): 光线照射到物体材质上，
    //经过镜面反射后形成的光线强度
    volume_property->SetSpecular(0.2);//0.25

    //镜面指数(Specular Power): 取值范围是0---128，该值越小，表示材质越是粗糙，
    //当点光源发射的光线照射到上面时，可以产生较大的亮点，
    volume_property->SetSpecularPower(20);

    // Opacity function 
   //设置像素值 的明度
    vtkSmartPointer < vtkPiecewiseFunction>  opacity = vtkSmartPointer < vtkPiecewiseFunction>::New();
    opacity->AddPoint(0, 0);
    opacity->AddPoint(1, 1);
    opacity->AddPoint(255, 1);

    volume_property->SetScalarOpacity(opacity);
    vtkSmartPointer < vtkColorTransferFunction> color = vtkSmartPointer < vtkColorTransferFunction>::New();
    color->AddRGBPoint(0, 0 / 255.0, 0 / 255.0, 0 / 255.0);
    color->AddRGBPoint(1, 0 /255.0, 0 / 255.0, 255 / 255.0);

    // Put everything together 
    vtkSmartPointer < vtkVolume> volume = vtkSmartPointer < vtkVolume>::New();
    volume->SetProperty(volume_property);
    volume->GetProperty()->SetColor(color);
    volume->GetProperty()->SetScalarOpacity(opacity);
    volume->SetObjectName("AI");
    volume->SetOrigin(0, 0, 0);
    m_MainMapper->SetInputConnection(1, iamgeFilter->GetOutputPort());
    overlappingVol->SetVolume(volume, 1);
#endif

    m_pRender->Modified();
    renderWindow->Render();
    return true;
}

void ViewPanel3D::refreshClipping(double clipping[6])
{

    int dim[3];
    m_imageData->GetDimensions(dim);      //3D 大小
    clipping[0] = clipping[0] < 0 ? 0 : clipping[0];
    clipping[2] = clipping[2] < 0 ? 0 : clipping[2];
    clipping[4] = clipping[4] < 0 ? 0 : clipping[4];
    clipping[1] = clipping[1] >= dim[0] ? dim[0]-1 : clipping[1];
    clipping[3] = clipping[3] >= dim[1] ? dim[1]-1 : clipping[3];
    clipping[5] = clipping[5] >= dim[2] ? dim[2]-1 : clipping[5];


    m_model->SetClippingPos(clipping);

    emit refreshClippingSig(clipping);
}
void ViewPanel3D::DrawAxisLines()
{
    if (m_pRender == nullptr || m_imageData == nullptr)
    {
        return;
    }
    if (!m_AxisActor[0]->GetVisibility())
    {
        return;
    }
    int dims[3];
    m_imageData->GetDimensions(dims);      //3D 大小
    for (int i = 0; i < 3; i++)
    {
        float p1[3],p2[3];
        m_model->GetAxisPoint(p1);
        m_model->GetAxisPoint(p2);
        //DDD  cslong   增加长度，便于观察
      // Update the cursor position
        //Vector3d p1 = to_double(cursor), p2 = to_double(cursor);
        p1[i] = 0 - 30; 
        p2[i] = dims[i] + 30;
        m_AxisLineSource[i]->SetPoint1(p1);
        m_AxisLineSource[i]->SetPoint2(p2);
        m_AxisLineSource[i]->Update();
    }
    renderWindow->Render();
}
void ViewPanel3D::SetText(string str)
{
    if (m_pRender == nullptr)
    {
        return;
    }
    m_pTextActor->SetInput(str.c_str());
    m_pTextActor->Modified();
    renderWindow->Render();
}

void ViewPanel3D::DelVolumeByName(std::string name)
{
    return;

    vtkVolumeCollection* ders = m_pRender->GetVolumes();
    int num = ders->GetNumberOfItems();
    for (int i = 0; i < num; ++i)
    {
        vtkVolume* vol = (vtkVolume*)ders->GetItemAsObject(i);
        if (vol->GetObjectName() == name)
        {
            //ders->RemoveItem(i);
            m_pRender->GetVolumes()->RemoveItem(vol);
            //vol->SetVisibility(false);
            break;
        }
    }
    int dd = m_pRender->GetVolumes()->GetNumberOfItems();
    int dddd = 90;
}
void ViewPanel3D::SetTopWidgetEnable(bool state)
{
    ui.btnAlgorithm->setEnabled(state);
}

void ViewPanel3D::upDataContrast(int flag)
{    
    if (m_pRender == nullptr || m_mainVolume == nullptr)
    {
        return;
    }
    vtkPiecewiseFunction * opacity=  m_mainVolume->GetProperty()->GetScalarOpacity();
    opacity->RemoveAllPoints();

  //  vtkColorTransferFunction* color = m_mainVolume->GetProperty()->GetRGBTransferFunction();
  //  color->RemoveAllPoints();

    if (flag == 0)
    {
        opacity->AddPoint(0, 0);
        opacity->AddPoint(224, 0.02);
        opacity->AddPoint(255, 1);
  
    }
    else
    {
        for (auto it : m_model->GetContrastList())
        {
            opacity->AddPoint(it.X(), it.Y());

            //color->AddRGBPoint(it.X(), it.Y(), it.Y() , it.Y() );
        }
        // Color function 
        //vtkColorTransferFunction* color = volume->GetProperty()->GetRGBTransferFunction();
        //color->RemoveAllPoints();
        //for (auto it : m_model->GetColorMapList())
        //{
        //    color->AddRGBPoint(it.first, it.second.r(), it.second.g(), it.second.b());
        //}
    }



    m_mainVolume->GetProperty()->Modified();
    renderWindow->Render();
}

void ViewPanel3D::on_btnBoxWidget_clicked()
{
    if (m_pRender == nullptr || m_boxWidget == nullptr)
    {
        return;
    }
    if (0 == m_boxWidget->GetEnabled())
    {
        m_boxWidget->EnabledOn();
    }
    else
    {
        m_boxWidget->EnabledOff();
    }
    ui.btnBoxWidget->setChecked(m_boxWidget->GetEnabled());
    renderWindow->Render();
}

void ViewPanel3D::on_btnScreenshot_clicked()
{
    QDateTime dateTime = QDateTime::currentDateTime();//获取系统当前的时间
    QString qstr = dateTime.toString("MM-dd hhmmss");//格式化时间
    //string strPath = QApplication::applicationDirPath().toStdString();
    QString fileName;
    if (m_3DScreeShotFilePath.isEmpty())
    {
        fileName = QString::fromStdString(m_model->GetstrSavePath()) + "/3D-viewer " + qstr + ".jpg";
    }
    else
    { 
        fileName = m_3DScreeShotFilePath + "/calibratScreenshot3D/3D-viewer " + qstr + ".jpg";
        // 确保目录存在
        QDir dir(m_3DScreeShotFilePath + "/calibratScreenshot3D");
        if (!dir.exists()) {
            dir.mkpath(".");
        }
    }

    m_writer->GetInputAlgorithm()->Modified();
    m_writer->SetFileName(fileName.toStdString().c_str());
    m_writer->Write();
}

void ViewPanel3D::on_btnSave_clicked()
{
    QDateTime dateTime = QDateTime::currentDateTime();//获取系统当前的时间
    QString qstr = dateTime.toString("MM-dd hhmmss");//格式化时间
    //QString strPath =  QApplication::applicationDirPath();
    string strPath = m_model->GetstrSavePath();
    string fileName = strPath+"/3D-viewer "+ qstr.toStdString() + ".tiff";
    int dims[3];
    m_imageData->GetDimensions(dims);

    SaveFile save;

    save.SetFileName(fileName.c_str());
    save.SetImageData(m_imageData);
    save.start();

    WaitDialog wait;
    connect(&save, &SaveFile::finished, &wait, &WaitDialog::close);
    save.start();
    wait.exec();

    //writeLibTiff(fileName, "w", (uchar*)m_imageData->GetScalarPointer(), dims);
}

void ViewPanel3D::on_btnCutline_clicked()
{
    bool isShow = m_AxisActor[0]->GetVisibility();
    isShow = !isShow;
    ui.btnCutline->setChecked(isShow);
    for (int i = 0; i < 3; i++)
    {
        m_AxisActor[i]->SetVisibility(isShow);
    }
    if (isShow)
    {
        DrawAxisLines();
    }
    else
    {
        renderWindow->Render();
    }

}
void ViewPanel3D::ResetBoxWidget(int i)
{
    if (m_pRender == nullptr || m_boxWidget == nullptr)
    {
        return;
    }
    if (i == 1)
    {
        m_boxWidget->GetRepresentation()->PlaceWidget(m_model->GetClippingPos());
    }
    else
    {
        m_boxWidget->GetRepresentation()->PlaceWidget(m_imageData->GetBounds());
    }
    m_boxWidget->Modified();
    renderWindow->Render();


    //cslong 20220728 
    m_BoxCallback->Execute(m_boxWidget, 0, NULL);

    renderWindow->Render();
    //切片需要多一次
    m_BoxCallback->Execute(m_boxWidget, 0, NULL);

    emit refreshReader();
}

void ViewPanel3D::dropEvent(QDropEvent* event)
{
    // 获取所有的URLs
     QList<QUrl> urls = event->mimeData()->urls();
    // 这里可以添加加载文件的代码
    // 例如：加载第一个文件
    if (!urls.isEmpty()) {
        QString filePath = urls.first().toLocalFile();
        // 显示文件路径或者进行加载操作
        //QMessageBox::information(this, "File Loaded", filePath);
        emit Load3DFile(filePath);
    }

}

void ViewPanel3D::on_btnRefresh_clicked()
{
    upDataRead(4);
}

void ViewPanel3D::on_btnAlgorithm_clicked()
{
    AlgorithmDialog  alg;
    if (alg.exec() == QDialog::Rejected)
    {
        return;
    }
    string mode = alg.getMode();

    
    
   // vtkSmartPointer < vtkClipVolume>  clip = vtkSmartPointer< vtkClipVolume>::New();
   // clip->SetInputData(m_imageData);
   // clip->SetClipFunction(m_BoxCallback->GetPlanes());
    //clip->Update();
   // vtkAlgorithmOutput* clipData = (vtkAlgorithmOutput*) m_mainVolume->GetMapper()->GetOutputPort(0);//  (clip->GetOutput());
  //  m_mainVolume->GetMapper()->GetOutputPort()
   // vtkSmartVolumeMapper* dd= (vtkSmartVolumeMapper*) m_mainVolume->GetMapper();
   // vtkInformation* ee = (vtkInformation*)dd->GetOutputInformation(0);

    vtkSmartPointer<vtkExtractVOI> extractVOI = vtkSmartPointer< vtkExtractVOI>::New();
    double voi[6];
    m_model->GetClippingPos(voi);
    extractVOI->SetInputData(m_imageData);
    extractVOI->SetVOI(voi[0], voi[1], voi[2], voi[3], voi[4], voi[5]);
    extractVOI->Update();
    vtkImageData* clipData = extractVOI->GetOutput();


    int dim[3];
    double spa[3];
    clipData->GetDimensions(dim);
    clipData->GetSpacing(spa);

    static vtkSmartPointer<vtkImageDataToFilter> imageAlg = vtkSmartPointer<vtkImageDataToFilter>::New();
    imageAlg->SetDimensions(dim);
    imageAlg->Modified();
    imageAlg->Update();

    vtkImageData* data = imageAlg->GetOutput();
    AlgorithmObj Obj;
    Obj.modeFunc = mode;
    Obj.SetDim(dim);
    Obj.dstData = (unsigned char*)data->GetScalarPointer();
    Obj.srcData = (unsigned char*)clipData->GetScalarPointer();

    WaitDialog wait;
    connect(&Obj, &AlgorithmObj::end, &wait, &WaitDialog::close);
    Obj.start();
    
    wait.exec();

    if (Obj.Res == -1)
    {
        QMessageBox::warning(NULL, "warn", "Algorithm is error!");// , QMessageBox::Ok, QMessageBox::NoButton);
        return;
    }
    if (m_model->GetAiAddEnd())
    {
        upDataRead(1);//保证加载的图参考坐标一样
        AddImageReaderData(imageAlg);
        m_AddImagedata = data;
        emit AddAlgImageDataSig();
    }


    ViewPanel3D* dlg = new ViewPanel3D();
    dlg->SetReader(imageAlg);
    dlg ->upDataRead(1);
    if (m_CommonChildCamera == true)
    {
        dlg->SetCamera(m_pRender->GetActiveCamera());
    }

    dlg->IsOriginalShow = true;
    string strInfo = "";
    if (mode == "seg")
    {
        strInfo = "Volume:" + to_string(Obj.AnPixels) + "\n";// "体积：499 \n 长：30 \n宽：30 \n高：30 \n";
    }
    if (m_pTextActor->GetInput() != NULL)
    {
        strInfo += string(m_pTextActor->GetInput());
    }


    dlg->ui.btnAlgorithm->setVisible(false);
    dlg->ui.btnSameCamera->setVisible(false);
    dlg->show();
    dlg->SetText(strInfo);
    return;
}


void ViewPanel3D::on_btnSameCamera_clicked()
{
    if (ui.btnSameCamera->isChecked())
    {
        m_qtimerUpData->start();
    }
    else
    {
        m_qtimerUpData->stop();
    }

    SetCommonChildCamera(ui.btnSameCamera->isChecked());
}

void ViewPanel3D::on_btnLineAdd_clicked()
{
    int max = 0;
    for (int i = 0; i < ui.cboxLine->count(); ++i)
    {
        int   var = ui.cboxLine->itemData(i).toInt();
        if (var > max)
        {
            max = var;
        }
    }
    
    ui.cboxLine->addItem("line_"+ QString("%1").arg(max + 1), max + 1);
    ui.cboxLine->setCurrentText("line_" + QString("%1").arg(max + 1));
    //m_mouseLineDraw->setLineName();
}
void ViewPanel3D::on_btnLineDel_clicked()
{
    m_mouseLineDraw->DelLine(ui.cboxLine->currentText().toStdString());

    ui.cboxLine->removeItem(ui.cboxLine->currentIndex());
}

void ViewPanel3D::on_cboxLine_currentTextChanged(const QString &text)
{
    m_mouseLineDraw->setLineName(text.toStdString());
    int dddd = 90;
}

void ViewPanel3D::upDataRead(int flag)
{
    if (m_pRender == nullptr || m_MainMapper == nullptr || overlappingVol == nullptr || m_mainVolume == nullptr || m_imageData == nullptr)
    {
        return;
    }
    
    m_pCubeAxesActor->SetBounds(m_imageData->GetBounds());
    m_pCubeAxesActor->Modified();

    if (flag == 1)
    {
       //l_volume_property->ShadeOn();
        l_volume_property->ShadeOff();

       // 环境光系数(Ambient): 光线照射到物体材质上，
       //经过多次反射后最终遗留在环境中的光线强度，越大时，物体偏亮
       l_volume_property->SetAmbient(0.6);//0.3

       // 漫反射系数(Diffuse): 光线照射到物体材质上，
       //经过漫反射后形成的光线强度, 越大时，物体偏亮
       l_volume_property->SetDiffuse(0.6);//0.8

       // 镜面反射系数(Specular): 光线照射到物体材质上，
       //经过镜面反射后形成的光线强度
       l_volume_property->SetSpecular(0.5);//0.25

       //镜面指数(Specular Power): 取值范围是0---128，该值越小，表示材质越是粗糙，
       //当点光源发射的光线照射到上面时，可以产生较大的亮点，
       l_volume_property->SetSpecularPower(100);


        m_pAxesActor->VisibilityOn();


        vtkColorTransferFunction* color = m_mainVolume->GetProperty()->GetRGBTransferFunction();
        color->RemoveAllPoints();

        //double bounds[6]; 
       // m_mainVolume->GetBounds(bounds);
        double* bounds = overlappingVol->GetBounds();
        //m_MainMapper->SetGlobalIlluminationReach(0);
        m_MainMapper->SetVolumetricScatteringBlending(0);//0

  
        m_pRender->GetActiveCamera()->SetViewUp(0, -1, 0);
        m_pRender->GetActiveCamera()->SetFocalPoint((bounds[1] - bounds[0]) / 2, (bounds[3] - bounds[2]) / 2,
            (bounds[5] - bounds[4]) / 2);
        m_pRender->GetActiveCamera()->SetPosition(-(bounds[1] - bounds[0]) / 2, 0, -bounds[5]);
        m_mainVolume->GetProperty()->Modified();

        ResetBoxWidget();
        m_pRender->ResetCamera();
    }
    else if (flag == 0)
    {
        m_MainMapper->SetVolumetricScatteringBlending(1);

        //double bounds[6];
        //m_mainVolume->GetBounds(bounds);
        double *bounds = overlappingVol->GetBounds();

        m_pRender->GetActiveCamera()->SetViewUp(0, -1, 0);
        m_pRender->GetActiveCamera()->SetFocalPoint((bounds[1] - bounds[0]) / 2, (bounds[3] - bounds[2]) / 2,
            (bounds[5] - bounds[4]) / 2);
       // m_pRender->GetActiveCamera()->SetPosition(0, 0, 1);
        m_pRender->GetActiveCamera()->SetPosition((bounds[1] - bounds[0]) / 2, (bounds[3] - bounds[2]) / 2, -bounds[5] * 50);//-bounds[5] * 50
        m_mainVolume->GetProperty()->Modified();
        m_pRender->ResetCamera();
    }
    else if (flag == 2 )
    {
        m_MainMapper->SetGlobalIlluminationReach(0);
        m_MainMapper->SetVolumetricScatteringBlending(1);//0
        m_mainVolume->GetProperty()->Modified();
        ResetBoxWidget();
        m_pRender->ResetCamera();
    }
    else if (flag == 3)
    {

        double bounds[6];
        m_model->GetClippingPos(bounds);

        m_MainMapper->SetGlobalIlluminationReach(0);
        m_MainMapper->SetVolumetricScatteringBlending(1);//0


        m_pRender->GetActiveCamera()->SetViewUp(0, -1, 0);
        m_pRender->GetActiveCamera()->SetFocalPoint((bounds[1] - bounds[0]) / 2, (bounds[3] - bounds[2]) / 2,
            (bounds[5] - bounds[4]) / 2);
        m_pRender->GetActiveCamera()->SetPosition(-(bounds[1] - bounds[0]) / 2, 0, -bounds[5]);
        m_mainVolume->GetProperty()->Modified();

        ResetBoxWidget(1);
        m_pRender->ResetCamera();

    }
    else if (flag == 4)
    {
        //double bounds[6];
        //m_mainVolume->GetBounds(bounds);
        double* bounds = overlappingVol->GetBounds();
        //m_MainMapper->SetGlobalIlluminationReach(0);
        m_MainMapper->SetVolumetricScatteringBlending(0);//0


        m_pRender->GetActiveCamera()->SetViewUp(0, -1, 0);
        m_pRender->GetActiveCamera()->SetFocalPoint((bounds[1] - bounds[0]) / 2, (bounds[3] - bounds[2]) / 2,
            (bounds[5] - bounds[4]) / 2);
        m_pRender->GetActiveCamera()->SetPosition(-(bounds[1] - bounds[0]) / 2, 0, -bounds[5]);
        m_mainVolume->GetProperty()->Modified();


        //m_pRender->GetActiveCamera()->SetViewUp(0, -1, 0);
        //m_pRender->GetActiveCamera()->SetFocalPoint((bounds[1] - bounds[0]) / 2, (bounds[3] - bounds[2]) / 2,
        //    (bounds[5] - bounds[4]) / 2);
        //m_pRender->GetActiveCamera()->SetPosition(-(bounds[1] - bounds[0]) / 2, 0, -bounds[5]);
        //m_mainVolume->GetProperty()->Modified();

        ResetBoxWidget();
        m_pRender->ResetCamera();

    }
    
    upDataContrast(flag);
    renderWindow->Render();
}

void ViewPanel3D::timerupDataSlot()
{
    if (m_pRender == nullptr)
    {
        return;
    }
    SynCameraPosition();
}


void ViewPanel3D::SynCameraPosition()
{
    for (auto it = m_listRenderWindow.begin(); it != m_listRenderWindow.end(); ++it)
    {
        //cam
        (*it)->m_pRender->GetActiveCamera()->Modified();
        //(*it)->volume->GetProperty()->Modified();
        (*it)->renderWindow->Render();
    }
}

void  ViewPanel3D::RotateSlot()
{
    if (m_pRender == nullptr)
    {
        return;
    }
    static double  x = 2;//-0.8
    m_pRender->GetActiveCamera()->Elevation(x);
    //如果不使用在90度时会很怪异的旋转
    m_pRender->GetActiveCamera()->OrthogonalizeViewUp();
    m_pRender->GetActiveCamera()->Modified();
    renderWindow->Render();
}
void ViewPanel3D::handleStopUpdateTimer()
{
    // 检查指针是否有效（QPointer 自动置空，无需手动判空）
    if (m_qtimerUpData && m_qtimerUpData->isActive()) {
        // 若当前不在主线程，通过信号槽调度到主线程停止
        if (QThread::currentThread() != this->thread()) {
            QMetaObject::invokeMethod(this, "stopUpdateTimerMainThread", Qt::QueuedConnection);
        }
        else {
            // 主线程直接停止
            m_qtimerUpData->stop();
        }
    }
}

// 主线程槽函数：实际停止数据更新定时器
void ViewPanel3D::stopUpdateTimerMainThread()
{
    // 再次检查有效性（防止信号槽延迟导致定时器已销毁）
    if (m_qtimerUpData && m_qtimerUpData->isActive()) {
        m_qtimerUpData->stop();
    }
}
void ViewPanel3D::handleClearScene()
{
    if (m_qtimerUpData && m_qtimerUpData->isActive()) {
        m_qtimerUpData->stop();
    }
    if (m_timerRotate && m_timerRotate->isActive()) {
        m_timerRotate->stop();
    }
}

void ViewPanel3D::handleStopRotateTimer()
{
    if (m_timerRotate && m_timerRotate->isActive()) {
        if (QThread::currentThread() != this->thread()) {
            QMetaObject::invokeMethod(this, "stopRotateTimerMainThread", Qt::QueuedConnection);
        }
        else {
            m_timerRotate->stop();
        }
    }
}

void ViewPanel3D::stopRotateTimerMainThread()
{
    if (m_timerRotate && m_timerRotate->isActive()) {
        m_timerRotate->stop();
    }
}

void ViewPanel3D::SetEnableRotate(bool state)
{
    if (state)
    {
        m_timerRotate->start();
    }
    else
    {
        m_timerRotate->stop();
    }
}
void ViewPanel3D::SetBackgound()
{
    if (m_pRender == nullptr)
    {
        return;
    }
    m_pRender->SetBackground2(m_model->getBackground());// 设置页面顶部颜色值
    m_pRender->SetBackground(m_model->getBackground());
    //m_pRender->SetBackground(1, 1, 1);

    //m_pRender->SetBackground(m_model->getBackground());
    m_pRender->SetGradientBackground(1);
    m_pRender->Modified();

    renderWindow->Render();
}

Qt::CheckState ViewPanel3D::GetReportChecked()
{
    // 检查checkBox是否有效
    if (!ui.checkBox) {
        qWarning() << "[ViewPanel3D] checkBox为空";
        return Qt::Unchecked;
    }

    Qt::CheckState state = ui.checkBox->checkState();
    return state;
}

QWidget* ViewPanel3D::GetViewVolume()
{
    return ui.widget;
}

ViewPanel3D* ViewPanel3D::GetInstance()
{
    static ViewPanel3D* instance = nullptr;
    if (!instance) {
        instance = new ViewPanel3D();
    }
    return instance;
}

void ViewPanel3D::Get3DScreeShot(QString filePath)
{
    m_3DScreeShotFilePath = filePath;
}