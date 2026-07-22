#include "ContrastInspector.h"

#include "vtkFloatArray.h"
#include "vtkChartXY.h"
#include "vtkTable.h"
#include "vtkAxis.h"
#include "vtkContextView.h"
#include "vtkPlot.h"
#include "vtkChartLegend.h"
#include "vtkRenderWindow.h"
#include "GlobalModel.h"
using namespace std;
ContrastInspector::ContrastInspector(QWidget *parent)
    : QWidget(parent)
{
     //setAttribute(Qt::WA_DeleteOnClose);
     m_IsContrast = false;

     ui.setupUi(this);
     setWindowIcon(QIcon(QString::fromUtf8(":/logo/resource/3D.ico")));

     m_model = NULL;
     m_view = vtkSmartPointer<vtkContextView>::New();
     m_view->SetRenderWindow(ui.plotWidget->renderWindow());
     
     Init();
     ui.inControlId->setValue(1);

     m_view->GetRenderWindow()->Render();
   //  this->setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    // this->setWindowModality(Qt::NonModal);


     connect(ui.inControlId, SIGNAL(valueChanged(int)), ui.sliderID, SLOT(setValue(int)));
     connect(ui.sliderID, SIGNAL(valueChanged(int)), ui.inControlId, SLOT(setValue(int)));

     // 连接信号槽（相互改变）
     connect(ui.inControlX, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged), ui.sligerX, [=](double v)
         {
             ui.sligerX->setValue(v);
         });
     connect(ui.sligerX, &QSlider::valueChanged, ui.inControlX, [=](int v)
         {
             ui.inControlX->setValue((double)v );
         });


     // 连接信号槽（相互改变）
     connect(ui.inControlY, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged), ui.sligerY, [=](double v)
         {
             //放大100倍在QSlider中显示
             ui.sligerY->setValue(v * 100);
         });
     connect(ui.sligerY, &QSlider::valueChanged, ui.inControlY, [=](int v)
         {
             //缩小100倍在QDoubleSpinBox中显示
             ui.inControlY->setValue((double)v / 100);
         });

}

ContrastInspector::~ContrastInspector()
{
    this->disconnect();
}

void ContrastInspector::Close()
{
    this->disconnect();
    int ddd;
}
void ContrastInspector::Init()
{
    m_model = GlobalModel::New();


    // Set up the scene for rendering
    m_Chart = vtkSmartPointer<vtkChartXY>::New();

    // Configure chart behavior
    m_Chart->ForceAxesToBoundsOn();

    // Add the chart to the renderer
    m_view->GetScene()->AddItem(m_Chart);

    // Set up the data
    m_CurveX = vtkSmartPointer<vtkFloatArray>::New();
    m_CurveX->SetName("Image Intensity");
    m_CurveY = vtkSmartPointer<vtkFloatArray>::New();
    m_CurveY->SetName("Output Intensity");

    // Set up the table
    m_PlotTable = vtkSmartPointer<vtkTable>::New();
    m_PlotTable->AddColumn(m_CurveX);
    m_PlotTable->AddColumn(m_CurveY);

    // There are additional points at the tails of the curve so it looks like
    // the curve runs over the entire range of the axis
    m_PlotTable->SetNumberOfRows(10);



    // Set up the histogram plot
    //m_HistogramAssembly = new LayerHistogramPlotAssembly();
    //m_HistogramAssembly->AddToChart(m_Chart);

    // Set up the curve plot
    m_CurvePlot = m_Chart->AddPlot(vtkChart::LINE);
    m_CurvePlot->SetInputData(m_PlotTable, 0, 1);
    m_CurvePlot->SetColor(1, 0, 0);
    m_CurvePlot->SetOpacity(0.85);
    m_CurvePlot->GetYAxis()->SetBehavior(vtkAxis::FIXED);
    m_CurvePlot->GetYAxis()->SetMinimumLimit(-0.1);
    m_CurvePlot->GetYAxis()->SetMinimum(-0.1);
    m_CurvePlot->GetYAxis()->SetMaximumLimit(1.3);
    m_CurvePlot->GetYAxis()->SetMaximum(1.3);
    m_CurvePlot->GetXAxis()->SetTitle("Image Intensity");
    m_CurvePlot->GetYAxis()->SetTitle("Index into Color Map");
    m_CurvePlot->GetXAxis()->SetBehavior(vtkAxis::FIXED);
    m_CurvePlot->GetXAxis()->SetRange(0, 255);
    m_CurvePlot->SetInteractive(false);

    //// Set up the color map plot
    //m_XColorMapItem = vtkSmartPointer<HorizontalColorMapContextItem>::New();
    //m_YColorMapItem = vtkSmartPointer<VerticalColorMapContextItem>::New();
    //m_Chart->AddPlot(m_XColorMapItem);



    //m_Controls = vtkSmartPointer<IntensityCurveControlPointsContextItem>::New();
    //m_Chart->AddPlot(m_Controls);

    // Disable the legend in the plot. This seems like somewhat of a bug, but
    // the Hit() method in vtkChartLegend responds to events even when the
    // legend is not visible. So we have to instead make the legend not draggable
    m_Chart->SetShowLegend(false);
    m_Chart->GetLegend()->SetDragEnabled(false);

    // Remove the tooltip which is just annoying
    m_Chart->SetTooltip(nullptr);

    // Disable mouse wheel zooming, which is just annoying
    m_Chart->SetZoomWithMouseWheel(false);
    m_Chart->SetForceAxesToBounds(true);

    std::vector<XY<double>>  info = m_model->GetContrastList();

    ui.inControlId->setMinimum(1);
    ui.inControlId->setMaximum(info.size() - 2);
    ui.sliderID->setMaximum(info.size() - 2);
    m_PlotTable->SetNumberOfRows(info.size());

    // Sample the curve
    int id = 0;
    for (auto it : m_model->GetContrastList())
    {
        m_PlotTable->SetValue(id,0,it.X());
        m_PlotTable->SetValue(id, 1,it.Y());
        ++id;
    }
    

   // vector<XY<double>> info = m_model->GetContrastList();
    for (int i = 0; i < info.size(); ++i)
    {
        if (info[i].Y() != 0)
        {
            int index = (i - 1) >= 0 ? i - 1 : 0;
            ui.inMin->setValue(info[index].X());

            break;
        }
    }
    for (int i = 0; i < info.size(); ++i)
    {
        if (info[i].Y() == 1)
        {
            ui.inMax->setValue(info[i].X());
            break;
        }
    }

  //  ui.inWindow->setValue(ui.inMax->value() - ui.inMin->value());
  //  ui.inLevel->setValue(ui.inMin->value() + ui.inWindow->value() / 2);


   // m_view->GetScene()->ClearItems();
    //m_view->GetScene()->AddItem(m_Chart);

    m_view->GetRenderWindow()->Render();

}
void ContrastInspector::on_inControlId_valueChanged(int value)
{
    if (m_model == NULL) return;
    std::vector<XY<double>> &info = m_model->GetContrastList();
    m_IsContrast = false;
    ui.inControlX->setValue(info[value].X());
    ui.inControlY->setValue(info[value].Y());

    ui.inControlX->setMaximum(info[value + 1].X());
    ui.inControlX->setMinimum(info[value -1].X());

    ui.inControlY->setMaximum(info[value + 1].Y());
    ui.inControlY->setMinimum(info[value - 1].Y());

    m_IsContrast = true;
}
void ContrastInspector::on_inControlX_valueChanged(double value)
{
    upDataContrast();
}
void ContrastInspector::on_inControlY_valueChanged(double value)
{
    upDataContrast();
}
void ContrastInspector::on_btnShowCoupling_clicked()
{
    vector<XY<double>>& info = m_model->GetContrastList();

    for (int i = 0; i < info.size() - 2; ++i)
    {
        info[i].Y(0);
    }
    info[info.size() - 2].Y(0);
    info[info.size() - 2].X(254);

    for (int i = 0; i < info.size(); ++i)
    {
        if (info[i].Y() != 0)
        {
            int index = (i - 1) >= 0 ? i - 1 : 0;
            ui.inMin->setValue(info[index].X());

            break;
        }
    }
    for (int i = 0; i < info.size(); ++i)
    {
        if (info[i].Y() == 1)
        {
            ui.inMax->setValue(info[i].X());
            break;
        }
    }

    //ui.inWindow->setValue(ui.inMax->value() - ui.inMin->value());
    //ui.inLevel->setValue(ui.inMin->value() + ui.inWindow->value() / 2);


    m_PlotTable->SetNumberOfRows(info.size());

    // Sample the curve
    int i = 0;
    for (auto it : m_model->GetContrastList())
    {
        m_PlotTable->SetValue(i, 0, it.X());
        m_PlotTable->SetValue(i, 1, it.Y());
        ++i;
    }
    m_PlotTable->Modified();
    m_view->GetRenderWindow()->Render();
    emit ContrastSig();
}

void ContrastInspector::upDataContrast()
{
    if (m_model == NULL) return;
    if (!m_IsContrast) return;

    std::vector<XY<double>>& info = m_model->GetContrastList();
    info[ui.inControlId->value()].X(ui.inControlX->value());
    info[ui.inControlId->value()].Y(ui.inControlY->value());


    for (int i = 0; i < info.size() ; ++i)
    {
        if (info[i].Y() != 0)
        {
            int index = (i - 1) >= 0 ? i - 1 : 0;
            ui.inMin->setValue(info[index].X());

            break;
        }
    }
    for (int i = 0; i < info.size(); ++i)
    {
        if (info[i].Y() == 1)
        {
            ui.inMax->setValue(info[i].X());
            break;
        }
    }

    //ui.inWindow->setValue(ui.inMax->value() - ui.inMin->value());
    //ui.inLevel->setValue(ui.inMin->value()+ui.inWindow->value()/ 2);


    m_PlotTable->SetNumberOfRows(info.size());

    // Sample the curve
    int i = 0;
    for (auto it : m_model->GetContrastList())
    {
        m_PlotTable->SetValue(i, 0, it.X());
        m_PlotTable->SetValue(i, 1, it.Y());
        ++i;
    }
    m_PlotTable->Modified();
    m_view->GetRenderWindow()->Render();
    emit ContrastSig();
}