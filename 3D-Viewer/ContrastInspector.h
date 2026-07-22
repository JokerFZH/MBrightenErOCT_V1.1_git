#pragma once

#include <QWidget>
#include "ui_ContrastInspector.h"

#include "vtkSmartPointer.h"
class vtkActor;
class vtkChartXY;
class vtkFloatArray;
class vtkPlot;
class vtkTable;
class GlobalModel;
class vtkContextView;

class ContrastInspector : public QWidget
{
    Q_OBJECT

public:
    ContrastInspector(QWidget *parent = nullptr);
    ~ContrastInspector();
    void Init();
    vtkSmartPointer<vtkChartXY> m_Chart;
    vtkSmartPointer<vtkFloatArray> m_CurveX;
    vtkSmartPointer<vtkFloatArray> m_CurveY;
    vtkSmartPointer<vtkTable> m_PlotTable ;
    vtkSmartPointer<vtkPlot> m_CurvePlot;

    vtkSmartPointer<vtkContextView> m_view;
    virtual void Close();
private:
    Ui::ContrastInspectorClass ui;
    GlobalModel *m_model;

    //配置值时不响应值变化动作
    bool m_IsContrast;
    void upDataContrast();
private slots:
    void on_inControlId_valueChanged(int value);

    void on_inControlX_valueChanged(double value);
    void on_inControlY_valueChanged(double value);
    void on_btnShowCoupling_clicked();

signals:
    void  ContrastSig();
};
