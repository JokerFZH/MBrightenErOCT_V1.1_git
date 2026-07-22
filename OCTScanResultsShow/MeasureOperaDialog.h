#pragma once

#include <QDialog>
#include <memory>
#include <map>
#include <string>

#include <vtkSmartPointer.h>
#include <vtkImageActor.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkGenericRenderWindowInteractor.h>
#include <vtkPolygon.h>
#include <vtkTextActor3D.h> 

#include "../DBControl/Common.h"
#include "../DBControl/ExamItemManager.h"
class vtkDistanceWidget;
class vtkAngleWidget;
class vtkBiDimensionalWidget;

class vtkSeedWidget;
class vtkSeedRepresentation;
class vtkHandleWidget;
class vtkPolyData;
class vtkActor;
class vtkPolyDataMapper;

class vtkTextProperty;
class vtkTextActor3D;


namespace Ui { class MeasureOperaDialog; }
class vtkOCTDataReader;

struct AreaMeasurementData
{
    vtkSmartPointer<vtkSeedWidget> seedWidget;                          // 管理多个点的Widget
    vtkSmartPointer<vtkPolyData> polyData;                              // 多边形数据
    vtkSmartPointer<vtkActor> lineActor;                                // 绘制多边形的Actor
    //vtkSmartPointer<vtkActor> fillActor;                                // 填充多边形的Actor
    vtkSmartPointer<vtkTextActor3D> textActor;                          // 显示面积文本的Actor
    bool isActive;                                                      // 是否正在绘制
    int lineNumber;                                                     // 序号
    int selectedSeedIndex;                                              // 当前选中的点索引

    AreaMeasurementData() : isActive(false), lineNumber(0), selectedSeedIndex(-1){}
};

class MeasureOperaDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MeasureOperaDialog(QWidget* parent = nullptr);
    explicit MeasureOperaDialog(const QString& tiffPath, const ExamRecord& record, QWidget* parent = nullptr);
    ~MeasureOperaDialog() override;

    MeasureOperaDialog(const MeasureOperaDialog&) = delete;
    MeasureOperaDialog& operator=(const MeasureOperaDialog&) = delete;

public:
    void updateAreaPolygon(const std::string& label);
    void completeAreaMeasurement(const std::string& label);
    void setLeadingLineStatus(const bool flag, double Offset = 0.0);
    
public:
    std::map<std::string, AreaMeasurementData> m_areaWidgets;
    std::string m_currentActiveAreaLabel;

    bool m_enterKeyJustPressed;

public slots:
    void showMeasureDialog();
    void setTiffPath(const QString& tiffPath, const ExamRecord& record);
    void setMeasureInfo(/*const ExamRecord& record*/);

private slots:
    // 测量功能槽函数
    void on_btnAddDis_clicked();
    void on_btnDelDis_clicked();
    void on_btnAddAngle_clicked();
    void on_btnDelAngle_clicked();
    void on_btnAddBiDimensional_clicked();
    void on_btnDelBiDimensional_clicked();
    void on_btnAddArea_clicked();
    void on_btnDelArea_clicked();
    void onIndexChanged(int index);
    void onEditTextChanged(const QString& text);

private:
    void initWidget();
    void initMeasurePanel();  // 初始化测量面板样式
    void cleanup();
    bool validateTiffFile(const QString& tiffPath);
    void setupImageTransformation(const QString& tiffPath);
    void updateRenderer();
    void renumberDistanceItems();
    void renumberAngleItems();
    void renumberBiDimensionalItems();
    void renumberAreaItems();
    void updateDistanceWidgetLabel(const vtkSmartPointer<vtkDistanceWidget>& widget, int lineNumber);
    void updateAngleWidgetLabel(const vtkSmartPointer<vtkAngleWidget>& widget, int lineNumber);
    void updateBiDimensionalWidgetLabel(const vtkSmartPointer<vtkBiDimensionalWidget>& widget, int lineNumber, vtkTextActor3D* textActor = nullptr);
    void clearAllMeasurements();
    void restoreMeasurementWidgets();
    void syncAllWidgetsAfterCameraChange();
    void initializeCameraForImage();
    void resetCameraState();
	void updateAllMeasurementLabels();  // 刷新测量距离
	void updateLeadingLine();           // 更新（创建/删除）导航线

private:
    std::unique_ptr<Ui::MeasureOperaDialog> ui;

    // VTK渲染对象
    vtkSmartPointer<vtkOCTDataReader> octDataReader;
    vtkSmartPointer<vtkRenderer> renderer;
    vtkSmartPointer<vtkImageActor> imgActor;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow;
    vtkSmartPointer<vtkGenericRenderWindowInteractor> renderWindowInteractor;
	// ======================= 导航线相关 =======================
	vtkSmartPointer<vtkActor> m_leadingLineActor;           // 导航线 Actor
	vtkSmartPointer<vtkPolyDataMapper> m_leadingLineMapper; // 对应的 Mapper
	vtkSmartPointer<vtkPolyData> m_leadingLinePolyData;     // 导航线的几何数据（一条线段）

    // 测量widget容器
    std::map<std::string, vtkSmartPointer<vtkDistanceWidget>> m_distanceWidgets;
    std::map<std::string, vtkSmartPointer<vtkAngleWidget>> m_angleWidgets;
    std::map<std::string, vtkSmartPointer<vtkBiDimensionalWidget>> m_biDimensionalWidgets;
    std::map<std::string, vtkSmartPointer<vtkTextActor3D>> m_biDimensionalTextActors;

    // 测量计数器
    int m_distanceLineNum;
    int m_angleLineNum;
    int m_biDimensionalNum;
    int m_areaNum;

    int m_measureType;  // 0=像素, 1=毫米

    //double m_xSpacing = 0.00375;
    //double m_ySpacing = 0.00375;
    double m_xSpacing = 1;
    double m_ySpacing = 1;
    double m_ZSpacing = 1;

    // 导航线
    bool m_bLeadingLine;            // 是否含有导航线
    double m_dLeadingLineOffset;    // 导航线偏移量

    ExamRecord m_record;
    QString m_currentTiffPath;

    int m_picOriginal = -1;                                         // 图像来源
};