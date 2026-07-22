#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_GOYI_3DViewer.h"
#include "3d-viewer_global.h"

#include "baseWindow.h"
#include "string.h"

using namespace std;
class GlobalModel;
class vtkOCTDataReader;
class vtkImageData;
class vtkImageResample;
class vtkImageMagnify;
class vtkImageChangeInformation;
class GOYI_3DViewer : public QWidget
{
    Q_OBJECT

public:
    GOYI_3DViewer(QWidget *parent = nullptr);
    ~GOYI_3DViewer();

    // 清理3D场景
    void Clear3DScene();

    void ChangeViewPlanelPos(int Dir);
    vtkSmartPointer<vtkOCTDataReader> m_pReader;
    vtkSmartPointer<vtkImageResample> m_pImageResample;
    vtkSmartPointer<vtkImageMagnify> magnifyFilter;

    vtkSmartPointer<vtkImageChangeInformation> m_pImageChange;
    GlobalModel *m_model;

    void upDataContrast();

    //1 首次数据加载
    //2 仅仅数据更新
    int upDataMemory(int flag);
    void InitZmq();
    void upAcquire(string flag);
    void SetBackgound();

    void Load3DModel(QString path, int fixedStatus);
    static bool ReadOffsetYBin(const QString& binFile, std::vector<double>& out);

    Qt::CheckState GetViewPanel3DState();

    QWidget* GetViewVolume();

private:
    Ui::GOYI_3DViewerClass ui;
private:
    QTimer* m_tqtimerUpDataMemory;

    //启动时是否加载OCT系统数据
    bool m_IsOCTSysToReaderOnInit;

    //0 初始化
    //1 正常图像加载
    //2 图像刷新
    void upDataRead(int flag);

    //任务中 是否刷新Memory数据进行显示
    bool m_IsReshMemoryInTask;


    //在m_IsReshMemoryInTask为true时
    //时间周期进行刷新Memory数据进行显示
    //时间周期：1*m_reshFrequency 秒
    bool m_isAutoResh; //是否自动刷新
    //时间周期
    int m_reshFrequency;//


    INT64 m_timer1sCnt;

    QString m_lastPath;

private slots:
    void on_actionContrast_triggered();
    void on_actionOpen_triggered();

    void on_actionRefresh_triggered();

    void on_actionSetting_triggered();
    void on_actionHelp_triggered();
    void on_actionScale_triggered();
public slots:
    void timerupDataSlot();
    void SetWindowStaysOnTopHint();
    void upSliceDataRead();

    void OpenFileSlot(QString file);
    void OpenFilesSlot(std::vector<QString> fileVec);

    void AddAlgImageData();
    //1 开始刷新
    //2 停止刷新
    void upOCTDataReadSlot(int flag);
signals:
    void upDataMemorySig(int flag);

};


class vtkMyCallback : public vtkCommand {
public:
    static vtkMyCallback* New() {
        return new vtkMyCallback;
    }
    virtual void Execute(vtkObject* caller, unsigned long, void*);

//
//    void SetMapper(vtkSmartVolumeMapper* m)
//    {
//        this->Mapper = m;
//    }
//    void SetMode(Generic3DModel* m)
//    {
//        m_Model = m;
//    }
//
//protected:
//    vtkMyCallback()
//    {
//        this->Mapper = nullptr;
//        this->m_Model = nullptr;
//    }
//private:
//    vtkSmartVolumeMapper* Mapper;
//    Generic3DModel* m_Model;
};

#include "./zeromq.h"
class MqProcess :public IZmqCallback
{
public:
    MqProcess();
    vtkImageData * m_imageData;
    GOYI_3DViewer* view;
    GlobalModel  *m_model;
    virtual void OnResponse(string);
};

