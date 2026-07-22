#pragma once
#ifndef  __VIEWPANEL3D__
#define __VIEWPANEL3D__


#include <QWidget>
#include "ui_ViewPanel3D.h"
#include <vtkSmartPointer.h>
#include <string>
#include <vtkImageData.h>
#include "qevent.h"
#include "QMimeData.h"

#include <vtkMarchingCubes.h>
#include <QElapsedTimer> 
#include <QPointer>

class vtkBoxWidget2;
class vtkBoxCallback;
class vtkBoxRepresentation;
class vtkImageAlgorithm;
class vtkRenderer;
class vtkLineSource;
class vtkActor;
class GlobalModel;
class vtkColorTransferFunction;
class vtkVolumeProperty;
class vtkPiecewiseFunction;
class vtkVolume;
class vtkImageData;
class vtkJPEGWriter;
class vtkTextActor;
class ZeroMq;
class vtkCubeAxesActor;
class vtkCamera;
class QTimer;
class vtkAxesActor;
class vtkMultiVolume;
class vtkGPUVolumeRayCastMapper;
class vtkMergeFilter;
class vtkMyMouseCommandDrawPoint;
class vtkVolumePicker;
class vtkInteractorStyleTrackballCamera;
class vtkRenderWindowInteractor;

class ViewPanel3D : public QWidget
{
    Q_OBJECT

public:
    ViewPanel3D(QWidget *parent = nullptr);
    ~ViewPanel3D();

    bool AddImageReaderData(vtkImageAlgorithm* imageData);

    bool SetReader(vtkImageAlgorithm*, bool isMaster = true);
    bool SetImageData(vtkImageData*);
    void SetCamera(vtkCamera* cam);

    void SetCommonChildCamera(bool state);
    bool m_CommonChildCamera;
    vtkSmartPointer < vtkImageAlgorithm> m_pReader;
    vtkSmartPointer < vtkRenderer> m_pRender;
    vtkSmartPointer <vtkTextActor> m_pTextActor;
    vtkSmartPointer < vtkGPUVolumeRayCastMapper> m_MainMapper;
    vtkSmartPointer <vtkAxesActor> m_pAxesActor;

    vtkSmartPointer <vtkCubeAxesActor> m_pCubeAxesActor;

    //刷新3D切割
    void refreshClipping(double ClippingSize[6]);

    void DrawAxisLines();
    void SetText(std::string str);

    void DelVolumeByName(std::string name);

    void SynCameraPosition();
    GlobalModel * m_model;
    ZeroMq *m_zmqSub;
    bool IsOriginalShow;
    void SetTopWidgetEnable(bool state);
    bool m_isMaster;
    static std::list<ViewPanel3D*> m_listRenderWindow;
    /*QTimer *m_tqtimerUpData;
    QTimer* m_timerRotate;*/
    QPointer<QTimer> m_qtimerUpData; 
    QPointer<QTimer> m_timerRotate; 
    void SetEnableRotate(bool state);
    void SetBackgound();

    // 释放本Panel的渲染资源（移除Renderer、停止计时器、清理VTK对象）
    void ClearScene();

    vtkImageData* m_AddImagedata;

    Qt::CheckState GetReportChecked();

    QWidget* GetViewVolume();

    static ViewPanel3D* GetInstance();

    void Get3DScreeShot(QString filePath);

    void SetScreenshotBasePath(const QString& basePath) {
        m_3DScreeShotFilePath = basePath;
    }

private:
    Ui::ViewPanel3DClass ui;
    vtkSmartPointer < vtkBoxWidget2> m_boxWidget;
    vtkSmartPointer < vtkBoxCallback>  m_BoxCallback;
    vtkSmartPointer < vtkBoxRepresentation> boxRep;

    vtkSmartPointer<vtkLineSource> m_AxisLineSource[3];
    vtkSmartPointer<vtkActor> m_AxisActor[3];

    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow;

    vtkSmartPointer < vtkColorTransferFunction> l_color;
    vtkSmartPointer < vtkPiecewiseFunction> l_opacity;
    vtkSmartPointer < vtkVolumeProperty> l_volume_property;

    vtkSmartPointer<vtkMultiVolume> overlappingVol;


    vtkSmartPointer < vtkVolume> m_mainVolume;
    vtkSmartPointer<vtkJPEGWriter> m_writer;

    vtkSmartPointer<vtkMyMouseCommandDrawPoint> m_mouseLineDraw;
    vtkSmartPointer<vtkVolumePicker> picker;

    vtkSmartPointer < vtkInteractorStyleTrackballCamera> l_trackball;

    vtkSmartPointer <vtkRenderWindowInteractor> Interactor;

    vtkSmartPointer<vtkMarchingCubes> m_boneExtractorBackup;

    vtkSmartPointer<vtkImageData>  m_imageData;

    bool m_bForceRenderRequested = false;

    QString m_3DScreeShotFilePath;

private:
    //0 加载原始数据
    //1 加载的是切割数据
    void ResetBoxWidget(int i = 0);
    // 处理拖放事件
    void dragEnterEvent(QDragEnterEvent* event) override {
        // 如果事件包含了URLs，则接受它
        if (event->mimeData()->hasUrls()) {
            event->acceptProposedAction();
        }
    }
    void dropEvent(QDropEvent* event) override;
signals:
    void refreshClippingSig(double ClippingSize[6]);
    void refreshReader();
    void Load3DFile(QString filePath);
    void AddAlgImageDataSig();

    void stopTimerSignal();
    void clearSceneSignal();  // 可选：如果需要完全异步清理

    void stopRotateTimerSignal();



public slots:
    void upDataContrast(int flag = 1);
    void on_btnBoxWidget_clicked();
    void on_btnScreenshot_clicked();
    void on_btnSave_clicked();
    void on_btnRefresh_clicked();
    void on_btnCutline_clicked();
    void on_btnAlgorithm_clicked();
    void on_btnSameCamera_clicked();

    void on_btnLineAdd_clicked();
    void on_btnLineDel_clicked();
    void on_cboxLine_currentTextChanged(const QString& text);

    //0  初始显示
    //1  3d正常加载文件显示
    //2  仅仅刷新3d数据
    //3  根据3D裁剪刷新数据
    //4 3D 显示切割初始化（panel3d的 Refresh调用 ）
    void upDataRead(int flag);
    void timerupDataSlot();

    void  RotateSlot();

    void handleStopUpdateTimer();
    void handleClearScene();  // 可选：异步清理的槽函数

    void handleStopRotateTimer();

    void stopUpdateTimerMainThread();  
    void stopRotateTimerMainThread(); 

};



#endif // ! __VIEWPANEL3D__
