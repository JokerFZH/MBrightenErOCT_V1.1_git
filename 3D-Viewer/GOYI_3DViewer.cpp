#include "GOYI_3DViewer.h"

#include <vtkTIFFReader.h>
#include <vtkSmartPointer.h>
#include <vtkSmartVolumeMapper.h>
#include <vtkPiecewiseFunction.h>

#include <vtkStructuredPointsReader.h>
#include <vtkStructuredPoints.h>
#include <vtkGPUVolumeRayCastMapper.h>
#include <vtkVolumeProperty.h>

#include <vtkColorTransferFunction.h>
#include <vtkVolume.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkCamera.h>

#include "vtkImageReslice.h"
#include "vtkWindowLevelLookupTable.h"
#include "vtkImageMapToColors.h"
#include "vtkImageActor.h"
#include "vtkImageData.h"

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

#include "vtkGenericRenderWindowInteractor.h"
#include "vtkInteractorStyleTrackballCamera.h"

#include "vtkTransform.h"
#include "vtkBoxWidget2.h"

#include "vtkWidgetRepresentation.h"

#include "vtkFixedPointVolumeRayCastMapper.h"
#include "vtkOBJReader.h"
#include "vtkPolyDataToImageStencil.h"
#include "vtkDataArray.h"
#include "vtkPointData.h"
#include "vtkImageStencil.h"
#include "vtkSphereSource.h"
#include <vtkImageShrink3D.h> //降采样头文件
#include <vtkImageMagnify.h>  //升采样头文件
#include <vtkAlgorithmOutput.h>
#include <vtkStringArray.h>
#include "GlobalModel.h"

#include "vtkOCTDataReader.h"
#include "OpenDialog.h"

#include "SettingDialog.h"
#include "OCTDataRead.h"
#include "ZeroMq.h"
#include "WaitDialog.h"

#include "ContrastInspector.h"
#include <stdio.h> 
#include "Help.h"
#include <vtkImageResample.h>
#include <vtkImageResize.h>
#include <vtkResampleToImage.h>
#include <vtkImageChangeInformation.h>

#include <iostream>
#include <direct.h>
#include <windows.h>
#include <process.h>

#include <QDir>
#include <QDirIterator>

#include "tiff.h"
#include "tiffio.h"

#include <QDomDocument>
#include "../QtCommon/XmlCfgRecord.h"
#include "WaitTimeDialog.h"

//#include "../QtCommon/LogManager.h"

//#define LOG_DEBUG(msg) LogManager::getInstance().debug(msg)

GOYI_3DViewer::GOYI_3DViewer(QWidget* parent)
    :QWidget(parent) //: QMainWindow(parent)
{
    ui.setupUi(this);
    m_model = GlobalModel::New();

    //隐藏工具栏
    ui.mainToolBar->setVisible(false);

    setWindowModality(Qt::NonModal);
 
    m_pReader = vtkSmartPointer<vtkOCTDataReader>::New();
    m_pReader->SetReadertype(0);

    m_pImageResample = vtkSmartPointer<vtkImageResample>::New();

    m_pImageChange = vtkSmartPointer<vtkImageChangeInformation>::New();

#if 0
    //QString path = "C:/Users/PC/Desktop/2025-04-29-0002_3D_14x13_P0002.tiff";
    //m_pReader = vtkSmartPointer<vtkOCTDataReader>::New();
    //m_pReader->SetFileName(path.toStdString().c_str());
    //m_pReader->SetDataSpacing(1, 1, 1);
    //m_pReader->SetDataOrigin(0.0, 0.0, 0.0);

    m_pImageResample = vtkSmartPointer<vtkImageResample>::New();
    m_pImageResample->SetInputConnection(m_pReader->GetOutputPort());
    m_pImageResample->SetAxisMagnificationFactor(0, 1);
    m_pImageResample->SetAxisMagnificationFactor(1, 1);
    m_pImageResample->SetAxisMagnificationFactor(2, 1);
    m_pImageResample->SetInterpolationModeToCubic();

    //如果不加下面功能：m_pImageResample 返回的3d imagedata是数据不正确，
    //但是m_pImageResample返回的dims是希望的
    //一些示例没有加vtkImageChangeInformation功能，
    m_pImageChange = vtkSmartPointer<vtkImageChangeInformation>::New();
    m_pImageChange->SetInputConnection(m_pImageResample->GetOutputPort());
    m_pImageChange->SetOutputSpacing(1, 1, 1);

    ui.widgetVolume->SetReader(m_pImageChange);
    ui.widgetSliceXZ->SetReader(m_pImageChange, 0);
    ui.widgetSliceXY->SetReader(m_pImageChange, 1);
    ui.widgetSliceYZ->SetReader(m_pImageChange, 2);

    //启动3d旋转  程序第一次启动
    ui.widgetVolume->SetEnableRotate(true);
#endif

    static int RightMaxWidth = 350;
    ui.widgetVolume->setMaximumWidth(16777215);
    ui.widgetSliceXZ->setMaximumWidth(RightMaxWidth);
    ui.widgetSliceXY->setMaximumWidth(RightMaxWidth);
    ui.widgetSliceYZ->setMaximumWidth(RightMaxWidth);

    //鼠标双击  切换3D及其切片图片显示模式
    connect(ui.widgetSliceXZ, &ViewPanelSlice::mouseDoubleClickSig,
        this, &GOYI_3DViewer::ChangeViewPlanelPos);
    connect(ui.widgetSliceXY, &ViewPanelSlice::mouseDoubleClickSig,
        this, &GOYI_3DViewer::ChangeViewPlanelPos);
    connect(ui.widgetSliceYZ, &ViewPanelSlice::mouseDoubleClickSig,
        this, &GOYI_3DViewer::ChangeViewPlanelPos);

    //切割位置更改 
    connect(ui.widgetSliceXZ, &ViewPanelSlice::SlicePositionChangedSig,
        ui.widgetVolume, &ViewPanel3D::DrawAxisLines);
    connect(ui.widgetSliceXY, &ViewPanelSlice::SlicePositionChangedSig,
        ui.widgetVolume, &ViewPanel3D::DrawAxisLines);
    connect(ui.widgetSliceYZ, &ViewPanelSlice::SlicePositionChangedSig,
        ui.widgetVolume, &ViewPanel3D::DrawAxisLines);

    //3D 裁剪操作同步到切片裁剪显示
    connect(ui.widgetVolume, &ViewPanel3D::refreshClippingSig,
        ui.widgetSliceXZ, &ViewPanelSlice::ClippingSize);
    connect(ui.widgetVolume, &ViewPanel3D::refreshClippingSig,
        ui.widgetSliceXY, &ViewPanelSlice::ClippingSize);
    connect(ui.widgetVolume, &ViewPanel3D::refreshClippingSig,
        ui.widgetSliceYZ, &ViewPanelSlice::ClippingSize);

    //3D 刷新到初始态，同步刷新切割图
    connect(ui.widgetVolume, &ViewPanel3D::refreshReader,
        this, &GOYI_3DViewer::upSliceDataRead);
    connect(ui.widgetVolume, &ViewPanel3D::AddAlgImageDataSig,
        this, &GOYI_3DViewer::AddAlgImageData);
    
    //加载3D文件
    connect(ui.widgetVolume, &ViewPanel3D::Load3DFile,
        this, &GOYI_3DViewer::OpenFileSlot);
    

    m_tqtimerUpDataMemory = nullptr;
    m_tqtimerUpDataMemory = new QTimer(this);
    m_tqtimerUpDataMemory->setInterval(1000);
    connect(m_tqtimerUpDataMemory, SIGNAL(timeout()),this,SLOT(timerupDataSlot()));
    m_tqtimerUpDataMemory->start();
    
    m_IsOCTSysToReaderOnInit = m_model->GetIsOCTSysToReaderOnInit();
    //
    m_IsReshMemoryInTask = false; 
    m_reshFrequency = 2;//默认两秒
    m_timer1sCnt = 0;
    m_isAutoResh = false;

    //更新数据源
    //upDataRead(0);
    //去需要Zmq 通讯
    //InitZmq();
}

GOYI_3DViewer::~GOYI_3DViewer()
{
    Clear3DScene();
    //exit(0);
}

void GOYI_3DViewer::Clear3DScene()
{

    // 清理widgetVolume的渲染场景
    if (ui.widgetVolume) {
        ui.widgetVolume->ClearScene();
    }

    // 重置相关状态
    m_lastPath.clear();

    // 可选：清理reader和相关过滤器
    if (m_pReader) {
        m_pReader->SetFileName(""); // 清空文件名
       // m_pReader->RemoveAllInputs(); // 移除所有输入
        m_pReader->ReleaseDataFlagOn(); // 允许释放输出数据
        m_pReader->Modified();          // 标记修改
    }

    if (m_pImageResample) {
        m_pImageResample->RemoveAllInputs();
    }

    if (m_pImageChange) {
        m_pImageChange->RemoveAllInputs();
    }

}

void GOYI_3DViewer::InitZmq()
{
    //char *Port = m_model->doc.GetNodeChildValue("Config/MQSubPort");
    //string strPort = "tcp://127.0.0.1:" + string(Port);
    //std::string port = m_model->GetCfgXmlDataStdString("MQSubPort");
    
    string strPort = "tcp://127.0.0.1:" + m_model->GetCfgXmlDataStdString("MQSubPort");
    std::cout <<"dddddddddd"<< strPort;
    static ZeroMq* m_zmqSub = new ZeroMq("SUB", strPort);
    //static ZeroMq *m_zmqSub = new ZeroMq("SUB", "tcp://127.0.0.1:88772");
    static MqProcess mq;
    if (m_pReader != NULL)
    {
        mq.m_imageData = m_pReader->GetOutput();
        mq.view = this;
        m_zmqSub->RegisterResponse(&mq);
        m_zmqSub->StartRecv();
        connect(this, SIGNAL(upDataMemorySig(int)), this, SLOT(upOCTDataReadSlot(int)));
    }
}

void GOYI_3DViewer::upAcquire(string flag)
{
    if (!m_model->GetIsAutoResh()) return;
    if (flag == "start")
    {
        emit upDataMemorySig(1);
    }
    else
    {
        emit upDataMemorySig(2);
    }
};

void GOYI_3DViewer::ChangeViewPlanelPos(int Dir)
{
    QLayoutItem* Item00 = ui.ViewPanelMainLayout->itemAtPosition(0, 0);
    bool Init3DPos = Item00->widget()->inherits("ViewPanel3D");
    static int RightMaxWidth = 350;

    ui.ViewPanelMainLayout->removeWidget(ui.widgetVolume);
    ui.ViewPanelMainLayout->removeWidget(ui.widgetSliceXZ);
    ui.ViewPanelMainLayout->removeWidget(ui.widgetSliceXY);
    ui.ViewPanelMainLayout->removeWidget(ui.widgetSliceYZ);
    static QWidget* lst[3] = { ui.widgetSliceXZ, ui.widgetSliceXY, ui.widgetSliceYZ };

    if (!Init3DPos)  //交互
    {
        ui.widgetVolume->setMaximumWidth(16777215);
        ui.widgetSliceXZ->setMaximumWidth(RightMaxWidth);
        ui.widgetSliceXY->setMaximumWidth(RightMaxWidth);
        ui.widgetSliceYZ->setMaximumWidth(RightMaxWidth);

        ui.ViewPanelMainLayout->addWidget(ui.widgetVolume,0,0,3,1);
        ui.ViewPanelMainLayout->addWidget(ui.widgetSliceXZ,0,1);
        ui.ViewPanelMainLayout->addWidget(ui.widgetSliceXY,1,1);
        ui.ViewPanelMainLayout->addWidget(ui.widgetSliceYZ,2,1);
    }
    else
    {
        lst[Dir]->setMaximumWidth(16777215);
        ui.ViewPanelMainLayout->addWidget(lst[Dir], 0, 0, 3, 1);
        for (int i = 0; i < 3; ++i)
        {
            if (i == Dir)
            {
                ui.widgetVolume->setMaximumWidth(RightMaxWidth);
                ui.ViewPanelMainLayout->addWidget(ui.widgetVolume, i, 1);
            }
            else
            {
                lst[i]->setMaximumWidth(RightMaxWidth);
                ui.ViewPanelMainLayout->addWidget(lst[i], i, 1);
            }
        }
    }
}

void GOYI_3DViewer::on_actionContrast_triggered()
{
   static ContrastInspector *dig = new ContrastInspector();
    connect(dig, &ContrastInspector::ContrastSig,
        this, &GOYI_3DViewer::upDataContrast);
    dig->activateWindow();
    dig->setFocus(); //单单这句是无效的
    dig->show();

}
void GOYI_3DViewer::on_actionOpen_triggered()
{
    OpenDialog* p = new OpenDialog();
    int i = p->exec();
    if (0 == p->result()) return;

    double x, y, z;
    p->GetSpacing(x, y, z);
    m_model->setSpacing(x, y, z);
    if (p->IsAuto())
    {
        m_pImageResample->SetAxisMagnificationFactor(0, x);
        m_pImageResample->SetAxisMagnificationFactor(1, z);
        m_pImageResample->SetAxisMagnificationFactor(2, y);
        //m_pImageResample->SetOutputSpacing(x, y, z);
        m_pImageResample->Update();
        return;
    }
    OpenFileSlot(p->GetFileName());

#if 0
    //解决中文路径问题
   // QByteArray b = p->GetFileName().toLocal8Bit();
   // const char* c = b.data();
   // string str(c);

   // if (FILE* file = fopen(c, "r"))
   // {
   //     fclose(file);
   // }
   // else
   // {
   //     return;
   // }
   //    
   // //停止3d旋转
   // ui.widgetVolume->SetEnableRotate(false);
   //m_pReader->SetFileName(str.c_str());
   //m_pReader->SetDataOrigin(0, 0, 0);
   //m_pReader->SetDataSpacing(1, 1, 1);
   //m_pReader->Update();

   //m_pImageResample->SetAxisMagnificationFactor(0, x);
   //m_pImageResample->SetAxisMagnificationFactor(1, y);
   //m_pImageResample->SetAxisMagnificationFactor(2, z);
   ////m_pImageResample->SetOutputSpacing(x, y, z);
   //m_pImageResample->Update();
   ////m_pImageChange->Update();

   //string name = str.substr(str.find_last_of("/") + 1, str.length() - 1);
   //ui.widgetVolume->SetText(" File:" + name);
   //ui.widgetVolume->DelVolumeByName("AI");
   //upDataRead(1);
#endif
}
void GOYI_3DViewer::OpenFileSlot(QString file)
{
    if (!file.endsWith("tif") && !file.endsWith("tiff"))
    {
        return ;
    }

    const double *xyz =m_model->GetSpacing();
    QByteArray b = file.toLocal8Bit();
    const char* c = b.data();
    string str(c);
    if (FILE* file = fopen(c, "r"))
    {
        fclose(file);
    }
    else
    {
        return;
    }

    //停止3d旋转
    ui.widgetVolume->SetEnableRotate(false);
    m_pReader->SetFileName(str.c_str());
    m_pReader->SetDataOrigin(0, 0, 0);
    m_pReader->SetDataSpacing(1, 1, 1);
    m_pReader->Update();


    m_pImageResample->SetAxisMagnificationFactor(0, xyz[0]);
    m_pImageResample->SetAxisMagnificationFactor(1, xyz[2]);
    m_pImageResample->SetAxisMagnificationFactor(2, xyz[1]);
    //m_pImageResample->SetOutputSpacing(x, y, z);
    m_pImageResample->Update();


    string name = str.substr(str.find_last_of("/") + 1, str.length() - 1);
    ui.widgetVolume->SetText(" File:" + name);
    ui.widgetVolume->DelVolumeByName("AI");
    upDataRead(1);
}

void GOYI_3DViewer::OpenFilesSlot(std::vector<QString> fileVec)
{
    if (fileVec.empty())
    {
        return;
    }

    const double* xyz = m_model->GetSpacing();

    for (auto file : fileVec)
    {
        QByteArray b = file.toLocal8Bit();
        const char* c = b.data();
        string str(c);
        if (FILE* file = fopen(c, "r"))
        {
            fclose(file);
        }
        else
        {
            return;
        }
    }



    vtkSmartPointer<vtkStringArray> array = vtkSmartPointer<vtkStringArray>::New();
    array->Allocate(static_cast<vtkIdType>(fileVec.size()));

    for (const auto& qstr : fileVec)
    {
        array->InsertNextValue(qstr.toStdString());
    }

    //停止3d旋转
    ui.widgetVolume->SetEnableRotate(false);
    m_pReader->SetFileNames(array);
    m_pReader->SetDataOrigin(0, 0, 0);
    m_pReader->SetDataSpacing(1, 1, 1);
    m_pReader->Update();


    m_pImageResample->SetAxisMagnificationFactor(0, xyz[0]);
    m_pImageResample->SetAxisMagnificationFactor(1, xyz[2]);
    m_pImageResample->SetAxisMagnificationFactor(2, xyz[1]);
    //m_pImageResample->SetOutputSpacing(x, y, z);
    m_pImageResample->Update();


    //string name = str.substr(str.find_last_of("/") + 1, str.length() - 1);
    //ui.widgetVolume->SetText(" File:" + name);
    ui.widgetVolume->DelVolumeByName("AI");
    upDataRead(1);
}

void GOYI_3DViewer::on_actionRefresh_triggered()
{
    //文件加载 方式不刷新共享内存数据
    if (m_model->getImageRefreshMode() == 3)
    {
        return;
    }
    upDataMemory(1);
}

void GOYI_3DViewer::on_actionSetting_triggered()
{
    SettingDialog dlg;
    dlg.exec();
    SetBackgound();
}

void GOYI_3DViewer::on_actionHelp_triggered()
{
    Help dlg;
    dlg.exec();
}
void GOYI_3DViewer::on_actionScale_triggered()
{
    const double *scale = m_model->GetSpacing();
    m_pImageResample->SetAxisMagnificationFactor(0, scale[0]);
    m_pImageResample->SetAxisMagnificationFactor(1, scale[1]);
    m_pImageResample->SetAxisMagnificationFactor(2, scale[2]);
    m_pReader->Update();
    //ui.widgetVolume->upDataRead(4);
    
}

void GOYI_3DViewer::timerupDataSlot()
{
    m_timer1sCnt++;
    if (m_IsReshMemoryInTask)
    {
        if (m_model->GetIsAutoResh())
        {
            if (m_timer1sCnt % m_reshFrequency == 0)
            {
                upDataMemory(2);
            }
        }
    }

    if (m_IsOCTSysToReaderOnInit)
    {
        int res = upDataMemory(1);
        //只加载一次
        m_IsOCTSysToReaderOnInit = false;

        if (res == 0)
        {
            //再次刷新一次，3d显示不正确
            ui.widgetVolume->upDataRead(1);
        }
    }
}
void GOYI_3DViewer::SetWindowStaysOnTopHint()
{
    //if (m_titleBar->GetTopFlag())
    //{
    //    this->setWindowFlags(Qt::WindowStaysOnTopHint |
    //        Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);
    //    
    //}
    //else
    //{ 
    //    this->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);

    //} 
    this->show();
    //ui.mainToolBar->setEnabled(!m_titleBar->GetTopFlag());
    //ui.widgetVolume->SetTopWidgetEnable(!m_titleBar->GetTopFlag());
}

int GOYI_3DViewer::upDataMemory(int flag)
{
#define   HeadLen  256
#define PROCESS_NAME  L"OCTTOOL_MemoryShare"  //访问地址的标志，类似于字典中的key
    //打开共享的文件对象
    HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
    //判断句柄是否存在
    if (hFileMap_Handle == NULL)
    {
        return 1;
    }
    LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_READ, 0, 0, 0);
        // char szBuffer[INPUT_SIZE] = { 0 };
         //strcpy(szBuffer, (char*)lpBase);
    if (lpBase == NULL)
    {
        CloseHandle(hFileMap_Handle);
        return 1;
    }
    //停止3D旋转
    ui.widgetVolume->SetEnableRotate(false);

    int* head = (int*)lpBase;
    int dim[3];
    vtkSmartPointer<vtkImageData> imageData = m_pReader->GetOutput();
    //m_pReader 更新比直接修改内存慢，故在图像大小没有更改的情况下，直接通过修改内存进行刷新
    imageData->GetDimensions(dim);
    if (head[0] != dim[0] || head[1] != dim[1] || head[2] != dim[2])
    {
        //根据大小调整自动刷新频率
        if ((INT64)head[0] * head[1] * head[2] <= 800 * 800 * 800)
        {
            m_reshFrequency = 1;
        }
        else if ((INT64)head[0] * head[1] * head[2] < 800 * 800 * 2000)
        {
            m_reshFrequency = 2;
        }
        else if ((INT64)head[0] * head[1] * head[2] < 1000 * 1000 * 2000)
        {
            m_reshFrequency = 4;
        }
        else
        {
            m_reshFrequency = 15;
        }
        m_pReader->SetFileName("OCTTOOL_MemoryShare");
        m_pImageResample->SetAxisMagnificationFactor(0, 1);
        m_pImageResample->SetAxisMagnificationFactor(1, 1);
        m_pImageResample->SetAxisMagnificationFactor(2, 1);

        m_pReader->Modified();
        m_pReader->Update();
        //memcpy(imageData->GetScalarPointer(), (char*)lpBase + HeadLen, ((unsigned long long) head[0]) * head[1] * head[2]);
        //imageData->Modified();
        //m_pReader->Modified();
        //m_pReader->Update();
        int ccc = 0;

    }
    else
    { 
        memcpy(imageData->GetScalarPointer(), (char *)lpBase+ HeadLen,((unsigned long long) dim[0])* dim[1]* dim[2]);
        imageData->Modified();
        m_pReader->Modified();
    }
    UnmapViewOfFile(lpBase);
    CloseHandle(hFileMap_Handle);
    upDataRead(flag);
    ui.widgetVolume->SetText("");

    return 0;
}

void GOYI_3DViewer::upDataContrast()
{
    ui.widgetVolume->upDataContrast();
    ui.widgetSliceXY->upDataContrast();
    ui.widgetSliceXZ->upDataContrast();
    ui.widgetSliceYZ->upDataContrast();
}

void GOYI_3DViewer::upOCTDataReadSlot(int flag)
{
    if (flag == 1)
    {
        upDataMemory(1);

        m_IsReshMemoryInTask = true;
    }
    else if (flag == 2)
    {
        m_IsReshMemoryInTask = false;
        
        //停止前再刷新最新oct数据
        upDataMemory(2);
    }
    else if (flag == 3)  //加载文件
    {

    }
}
void GOYI_3DViewer::SetBackgound()
{
    ui.widgetVolume->SetBackgound();
    ui.widgetSliceXY->SetBackgound();
    ui.widgetSliceXZ->SetBackgound();
    ui.widgetSliceYZ->SetBackgound();
}

void GOYI_3DViewer::Load3DModel(QString path, int fixedStauts)
{
    if (m_lastPath == path)
    {
        return;
    }

    //获取文件个数以及初始化文件容器
    QDomDocument doc;
    XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
    auto IsAlign = XmlCfgRecord::GetCfgParaFromNodeInt(doc, "MatAlign");

    auto pathOriginal = path + "/original";
    auto denoisingPath = path + "/denoising";

    //计算origianl文件夹下图像数量
    int originalImagesCount = 0;
    QDirIterator originalIt(pathOriginal, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
    while (originalIt.hasNext())
    {
        originalIt.next();
        if (!originalIt.fileName().contains("10086.tiff"))
        {
            originalImagesCount++;
        }
    }

    //如果去噪文件夹下有去噪完成后的图像，计算去噪后的图像数量
    int denoisedImagesCount = 0;
    QDir denoisingDir(denoisingPath);
    bool denoisingDirExists = denoisingDir.exists();
    if (denoisingDirExists)
    {
        QDirIterator denoiseIt(denoisingPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
        while (denoiseIt.hasNext())
        {
            denoiseIt.next();
            if (!denoiseIt.fileName().contains("10086.tiff"))
            {
                denoisedImagesCount++;
            }
        }
    }
    //如果去噪后的图像数量和原始图像数量相差数量少于4，则使用去噪后的图像进行3D模型渲染,否则使用原始图像进行3D模型渲染
    //bool useDenoisedImages = denoisingDirExists && (denoisedImagesCount > 0) && (denoisedImagesCount == originalImagesCount);
    bool useDenoisedImages = (denoisingDirExists && (denoisedImagesCount > 0) && (qAbs(originalImagesCount - denoisedImagesCount) < 4));

    //最终使用的路径
    QString filePath;
    if (useDenoisedImages)
    {
        filePath = denoisingPath;
    }
    else
    {
        if (fixedStauts == 1)
        {
            IsAlign = 1;
        }

        //filePath = (IsAlign == 0) ? path + "/calibrat3D" : path + "/original";
        filePath = path + "/denoising";
    }

    //QString filePath = (IsAlign == 0) ? path + "/calibrat3D" : path + "/original";
    int fileCount = 0;
    QDirIterator it(filePath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
    while (it.hasNext())
    {
        it.next();
        if (!it.fileName().contains("10086.tiff"))
            fileCount++;
    }
    std::vector<QString> filesVec;
    for (int i = 0;i < fileCount; i++)
        filesVec.push_back(filePath + "/" + QString("%1.tiff").arg(i, 4, 10, QLatin1Char('0')));

    if (filesVec.empty())
        return;
    vtkSmartPointer<vtkStringArray> array = vtkSmartPointer<vtkStringArray>::New();
    array->Allocate(static_cast<vtkIdType>(filesVec.size()));

    for (const auto& qstr : filesVec)
        array->InsertNextValue(qstr.toStdString());
    m_pReader->SetFileNames(array);

    std::vector<double> yOffsets;
    if (ReadOffsetYBin(path + "/calibrat3D/offset_y_inter.bin", yOffsets))
    {
        m_pReader->SetYOffsetYInter(yOffsets);
    }
    else
    {
        // 读不到就当作不对齐（全0）
        m_pReader->SetYOffsetYInter(std::vector<double>{});
    }

    m_pReader->SetDataSpacing(1, 1, 1);
    m_pReader->SetDataOrigin(0.0, 0.0, 0.0);
    if (m_pImageResample)
    {
        m_pImageResample->SetInputConnection(m_pReader->GetOutputPort());
        m_pImageResample->SetAxisMagnificationFactor(0, 1);
        m_pImageResample->SetAxisMagnificationFactor(1, 1);
        m_pImageResample->SetAxisMagnificationFactor(2, 1);
        m_pImageResample->SetInterpolationModeToCubic();
    }
    if (m_pImageChange)
    {
        m_pImageChange->SetInputConnection(m_pImageResample->GetOutputPort());
        m_pImageChange->SetOutputSpacing(1, 1, 1);
    }
    //LOG_DEBUG("GOYI_3DViewer 7!!!");
    ui.widgetVolume->SetReader(m_pImageChange);
    //LOG_DEBUG("GOYI_3DViewer 8!!!");
    ui.widgetSliceXZ->SetReader(m_pImageChange, 0);
    ui.widgetSliceXY->SetReader(m_pImageChange, 1);
    ui.widgetSliceYZ->SetReader(m_pImageChange, 2);
    //刷新模型
    OpenFilesSlot(filesVec);

    ui.widgetVolume->Get3DScreeShot(path);

    m_lastPath = path;
    WaitTimeDialogInstance->CloseWaitTimeDialog();
}

bool GOYI_3DViewer::ReadOffsetYBin(const QString& binFile, std::vector<double>& out)
{
    out.clear();
    std::ifstream ifs(binFile.toStdString(), std::ios::binary);
    if (!ifs.is_open())
        return false;
    size_t count = 0;
    ifs.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!ifs || count == 0)
        return false;
    out.resize(count);
    ifs.read(reinterpret_cast<char*>(out.data()), count * sizeof(double));
    return (bool)ifs;
}

Qt::CheckState GOYI_3DViewer::GetViewPanel3DState()
{
    return ui.widgetVolume->GetReportChecked();
}

QWidget* GOYI_3DViewer::GetViewVolume()
{
    return ui.widgetVolume->GetViewVolume();
}

void GOYI_3DViewer::upDataRead(int flag)
{
    ui.widgetVolume->upDataRead(flag);
    ui.widgetSliceXY->upDataRead(flag);
    ui.widgetSliceXZ->upDataRead(flag);
    ui.widgetSliceYZ->upDataRead(flag);

}
void GOYI_3DViewer::AddAlgImageData()
{
    if (ui.widgetVolume->m_AddImagedata != nullptr)
    {
        ui.widgetSliceXY->AddImageData(ui.widgetVolume->m_AddImagedata);
        ui.widgetSliceXZ->AddImageData(ui.widgetVolume->m_AddImagedata);
        ui.widgetSliceYZ->AddImageData(ui.widgetVolume->m_AddImagedata);
    }
}

void GOYI_3DViewer::upSliceDataRead()
{
    ui.widgetSliceXY->upDataRead(0);
    ui.widgetSliceXZ->upDataRead(0);
    ui.widgetSliceYZ->upDataRead(0);
}
//void GOYI_3DViewer::paintEvent(QPaintEvent* event)
//{
//
//
//
//    QPainter painter(this);
//    QPainterPath pathBack;
//    pathBack.setFillRule(Qt::WindingFill);
//    pathBack.addRoundedRect(QRect(0, 0, this->width(), this->height()), 3, 3);
//    //painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
//    //painter.fillPath(pathBack, QBrush(QColor(0x4a, 0x4a, 0x4a)));
//    painter.fillPath(pathBack, QBrush(QColor(0x27, 0x27, 0x27)));
//    //QPainter painter2(this->ui.mainToolBar);
//    //QPainterPath pathBack2;
//    //pathBack2.setFillRule(Qt::WindingFill);
//    //pathBack2.addRoundedRect(QRect(0, 0, this->ui.mainToolBar->width(), this->ui.mainToolBar->height()), 3, 3);
//    //painter2.setRenderHint(QPainter::SmoothPixmapTransform, true);
//    //painter2.fillPath(pathBack, QBrush(QColor(0x4a, 0x4a, 0x4a)));
//
//    return QWidget::paintEvent(event);
//}
void vtkMyCallback::Execute(vtkObject* caller, unsigned long, void*) {

    vtkSmartPointer<vtkTransform> t =  vtkSmartPointer<vtkTransform>::New();
    vtkBoxWidget* widget = reinterpret_cast<vtkBoxWidget*>(caller);
    //widget->GetTransform(t);
    //widget->GetProp3D()->SetUserTransform(t);
    //vtkLinearTransform
    //vtkBoxWidget* widget = reinterpret_cast<vtkBoxWidget*>(caller);
    //if (this->Mapper)
    //{
    //    vtkSmartPointer<vtkPlanes> planes = vtkSmartPointer<vtkPlanes>::New();
    //    widget->GetPlanes(planes);
    //    this->Mapper->SetClippingPlanes(planes);

    //    //保存6条边缘胡切割长度
    //    int planesNum = planes->GetNumberOfPlanes();
    //    double dbBound[6];
    //    widget->GetProp3D()->GetBounds(dbBound);
    //    double ClippingSize[6];
    //    for (int i = 0; i < planesNum; ++i)
    //    {
    //        vtkPlane* pl = planes->GetPlane(i);
    //        double o3[3], n3[3];
    //        pl->GetOrigin(o3);
    //        pl->GetNormal(n3);

    //        if (i == 0) //x   n3:1,0,0  
    //        {
    //            ClippingSize[i] = o3[0] > dbBound[0] ? abs(o3[0] - dbBound[i]) : 0;
    //        }
    //        else if (i == 1)//x   n3:-1,0,0  
    //        { 
    //            ClippingSize[i] = o3[0] < dbBound[i] ? abs(o3[0] - dbBound[i]) : 0;
    //        }
    //        else if (i == 2) //x   n3:0,1,0  
    //        {
    //            ClippingSize[i] = o3[1] > dbBound[i] ? abs(o3[1] - dbBound[i]) : 0;
    //        }
    //        else if (i == 3)//x   n3:0,-1,0  
    //        {
    //            ClippingSize[i] = o3[1] < dbBound[i] ? abs(o3[1] - dbBound[i]) : 0;
    //        }
    //        else if (i == 4) //x   n3:0,0,1  
    //        {
    //            ClippingSize[i] = o3[2] > dbBound[i] ? abs(o3[2] - dbBound[i]) : 0;
    //        }
    //        else if (i == 5)//x   n3:0,0,-1  
    //        {
    //            ClippingSize[i] = o3[2] < dbBound[i] ? abs(o3[2] - dbBound[i]) : 0;
    //        }
    //    }
    //    IRISApplication* app = m_Model->GetParentUI()->GetDriver();
    //    app->GetCurrentImageData()->SetClippingSize(ClippingSize);
    //    m_Model->Clipping();
    //}

}

MqProcess::MqProcess() { 
    m_model = GlobalModel::New();
}
void MqProcess::OnResponse(string strCmd)
{
    vector<string> lstCmd;
    string str = strCmd;
    int index = str.find("/");
    while (str.npos != index)
    {
        lstCmd.push_back(str.substr(0, index));
        str = str.substr(index + 1, str.length());
        index = str.find("/");
    };
    lstCmd.push_back(str);
    if (lstCmd.size() == 0) return;

    if (m_model->getImageRefreshMode() != 1)
    {
        return;
    }

    if (lstCmd[0] != MqMsg::CmdString) return;
 
    if (lstCmd[1] == CMDID_DATA_ACQUIRE)
    {
        if (lstCmd.size() != 3) return;
        view->upAcquire(lstCmd[2]);
    }

}