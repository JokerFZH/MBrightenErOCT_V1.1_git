#include "MeasureWidget.h"

#include "DistanceWidgetCallBack.h"

#include <QTableWidgetItem>
#include <vtkDistanceWidget.h>
#include "vtkSmartPointer.h"
#include "vtkGenericRenderWindowInteractor.h"
#include <vtkDistanceRepresentation.h>
#include <vtkPointHandleRepresentation2D.h>
#include <vtkDistanceRepresentation2D.h>
#include <vtkAngleWidget.h>
#include <vtkAngleRepresentation2D.h>
#include <vtkRenderWindow.h>
#include <vtkLeaderActor2D.h>
#include <vtkProperty2D.h>
#include <vtkAxisActor2D.h>
#include <vtkTextProperty.h>
#include <vtkBiDimensionalWidget.h>
#include "string.h"
using namespace std;
MeasureWidget::MeasureWidget(QWidget *parent)
    : QWidget(parent)
    , m_MeaSureType(0)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(QString::fromUtf8(":/logo/resource/3D.ico")));

    // WindowMinimizeButtonHint 属性设置在窗口最小化时，点击任务栏窗口可以显示出原窗口;
    this->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);
    this->setFixedWidth(60);
    QString strlistColor = "background-color:#202020;";
    ui.listDistance->setEditTriggers(QAbstractItemView::NoEditTriggers); //设置表格内容不可编辑
    ui.listDistance->setSelectionBehavior(QAbstractItemView::SelectRows);//设置选择行为时每次一行
    ui.listDistance->setShowGrid(false); //设置不显示格子线
    ui.listDistance->setFrameShape(QFrame::NoFrame);//设置无边框
    ui.listDistance->viewport()->setStyleSheet(strlistColor);
    
    ui.listAngle->setEditTriggers(QAbstractItemView::NoEditTriggers); //设置表格内容不可编辑
    ui.listAngle->setSelectionBehavior(QAbstractItemView::SelectRows);//设置选择行为时每次一行
    ui.listAngle->setShowGrid(false); //设置不显示格子线
    ui.listAngle->setFrameShape(QFrame::NoFrame);//设置无边框
    ui.listAngle->viewport()->setStyleSheet(strlistColor);

    ui.listBiDimensional->setEditTriggers(QAbstractItemView::NoEditTriggers); //设置表格内容不可编辑
    ui.listBiDimensional->setSelectionBehavior(QAbstractItemView::SelectRows);//设置选择行为时每次一行
    ui.listBiDimensional->setShowGrid(false); //设置不显示格子线
    ui.listBiDimensional->setFrameShape(QFrame::NoFrame);//设置无边框
    ui.listBiDimensional->viewport()->setStyleSheet(strlistColor);


    ui.label->setStyleSheet("color:white");
    ui.label_3->setStyleSheet("color:white");
    ui.label_2->setStyleSheet("color:white");
    m_iDistanceLineNum = 1;
    m_iAngleLineNum = 1;
    m_iBiDimensionalNum = 1;
    ui.frameAngle->setStyleSheet("background-color:#303030;");
    ui.frameDis->setStyleSheet("background-color:#303030;");
    ui.frameBiDimensional->setStyleSheet("background-color:#303030;");
}

MeasureWidget::~MeasureWidget()
{
    for (auto& pair : m_distanceWidget) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(nullptr);
        }
    }
    m_distanceWidget.clear();

    for (auto& pair : m_angleWidget) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(nullptr);
        }
    }
    m_angleWidget.clear();

    for (auto& pair : m_bidimensionalWidget) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(nullptr);
        }
    }
    m_bidimensionalWidget.clear();

    renderWindowInteractor = nullptr;
}

void MeasureWidget::SetInteractor(vtkSmartPointer<vtkGenericRenderWindowInteractor> renderWindowInteractor)
{
    this->renderWindowInteractor = renderWindowInteractor;
}

void MeasureWidget::on_btnAddDis_clicked()
{
    int iRow = ui.listDistance->rowCount();
    ui.listDistance->setRowCount(iRow + 1);//总行数增加1

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(QString::number(m_iDistanceLineNum));
    item->setForeground(QBrush(Qt::white));//#设置字体颜色为绿色
    ui.listDistance->setItem(iRow, 0, item); //添加到界面

    vtkSmartPointer<vtkDistanceWidget> distanceWidget = vtkSmartPointer<vtkDistanceWidget>::New();
    m_distanceWidget[item->text().toStdString()] = distanceWidget;

    // 指定渲染窗口交互器，用于监听用户事件
    distanceWidget->SetInteractor(renderWindowInteractor);

    vtkSmartPointer< vtkPointHandleRepresentation2D > handleRep = vtkSmartPointer< vtkPointHandleRepresentation2D >::New();
    vtkSmartPointer< vtkDistanceRepresentation2D > distanceRep = vtkSmartPointer< vtkDistanceRepresentation2D >::New();
    distanceRep->SetHandleRepresentation(handleRep);
    distanceWidget->SetRepresentation(distanceRep);

    // 必要时使用观察者/命令模式创建回调函数
    // 创建几何表达式实体，用SetRepresentation()把事件与Widget关联起来
    // 或者使用默认的几何表达实体
 
    //长度  
    string str;
    if (m_MeaSureType == 1)
    {
        //物理长度
        string str = "L:" + to_string(m_iDistanceLineNum) + "  %-#6.3g mm";
    }
    else
    {
        string str = "L:" + to_string(m_iDistanceLineNum) + "  %-#6.3g px";
    }
    distanceWidget->CreateDefaultRepresentation();
    vtkDistanceRepresentation * Representation = static_cast<vtkDistanceRepresentation*>(distanceWidget->GetRepresentation());
    Representation->SetLabelFormat(str.c_str());

    if (m_MeaSureType == 1)
    {
        vtkSmartPointer<DistanceWidgetCallBack> disCallBack = vtkSmartPointer<DistanceWidgetCallBack>::New();
        disCallBack->SetXSpacing(0.0033);
        disCallBack->SetYSpacing(0.0033);
        disCallBack->SetLineNumber(m_iDistanceLineNum);
        distanceWidget->AddObserver(vtkCommand::InteractionEvent, disCallBack);
    }

    vtkAxisActor2D* axis = static_cast<vtkDistanceRepresentation2D*>(distanceWidget->GetDistanceRepresentation())->GetAxis();
    vtkPointHandleRepresentation2D* h1 = (vtkPointHandleRepresentation2D*)static_cast<vtkDistanceRepresentation2D*>(distanceWidget->GetDistanceRepresentation())->GetPoint1Representation();
    vtkPointHandleRepresentation2D* h2 = (vtkPointHandleRepresentation2D*)static_cast<vtkDistanceRepresentation2D*>(distanceWidget->GetDistanceRepresentation())->GetPoint2Representation();
    if (h1) h1->GetProperty()->SetColor(0, 1, 0);
    if (h2) h2->GetProperty()->SetColor(0, 1, 0);
    axis->GetProperty()->SetColor(0,1,0);

    //文本属性
    auto _textProperty = vtkSmartPointer<vtkTextProperty>::New();
    _textProperty->SetColor(0, 1, 0);
    _textProperty->SetFontSize(10);
    _textProperty->SetOrientation(0.0);
    _textProperty->SetShadow(true);
    _textProperty->SetBold(false);
    _textProperty->SetItalic(false);
    _textProperty->SetFontFamilyAsString("Segoe UI");
    axis->SetTitleTextProperty(_textProperty);

    distanceWidget->On();
    m_iDistanceLineNum++;
}

void MeasureWidget::SetMeasureType(int type)
{
    m_MeaSureType = type;
}

void MeasureWidget::on_btnDelDis_clicked()
{
    QList<QTableWidgetItem*> items = ui.listDistance->selectedItems();
    int count = items.count();
    if (count == 0)
    {
        return;
    }
    QTableWidgetItem* item = ui.listDistance->currentItem();
    QString text = item->text(); //获取内容

    auto it = m_distanceWidget.find(text.toStdString());
    if (it != m_distanceWidget.end() && it->second) {
        it->second->Off();
        it->second->SetInteractor(nullptr);
        it->second = nullptr;
    }

    m_distanceWidget[item->text().toStdString()] = NULL;
    ui.listDistance->removeRow(ui.listDistance->currentItem()->row());

    if (renderWindowInteractor && renderWindowInteractor->GetRenderWindow())
    {
        renderWindowInteractor->GetRenderWindow()->Render();
    }
}

void MeasureWidget::on_btnAddAngle_clicked()
{
    int iRow = ui.listAngle->rowCount();
    ui.listAngle->setRowCount(iRow + 1);//总行数增加1

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(QString::number(m_iAngleLineNum));
    item->setForeground(QBrush(Qt::white));//#设置字体颜色为绿色
    ui.listAngle->setItem(iRow, 0, item); //添加到界面

    vtkSmartPointer<vtkAngleWidget> angleWidget = vtkSmartPointer<vtkAngleWidget>::New();

    // 指定渲染窗口交互器，用于监听用户事件
    angleWidget->SetInteractor(renderWindowInteractor);

    // 创建个性化的几何表达实体
    vtkSmartPointer<vtkAngleRepresentation2D> angleRep = vtkSmartPointer<vtkAngleRepresentation2D>::New();
    angleRep->GetRay1()->GetProperty()->SetColor(1, 0, 0);
    angleRep->GetRay1()->GetProperty()->SetLineWidth(2);
    angleRep->GetRay2()->GetProperty()->SetColor(1, 0, 0);
    angleRep->GetRay2()->GetProperty()->SetLineWidth(2);
    angleRep->GetArc()->GetProperty()->SetColor(1, 0, 0);
    angleRep->GetArc()->GetProperty()->SetLineWidth(2);

    angleRep->GetArc()->GetLabelTextProperty()->SetBold(false);
    angleRep->GetArc()->GetLabelTextProperty()->SetItalic(false);
    angleRep->GetArc()->GetLabelTextProperty()->SetFontSize(12);
    angleRep->GetArc()->GetLabelTextProperty()->SetColor(1, 0, 0);

    string str = "A:" + to_string(m_iAngleLineNum) + " %-#6.3g ";
    angleRep->SetLabelFormat(str.c_str());
    angleWidget->SetRepresentation(angleRep);
    // 激活
    angleWidget->On();


    m_angleWidget[item->text().toStdString()] = angleWidget;

    m_iAngleLineNum++;
}

void MeasureWidget::on_btnDelAngle_clicked()
{
    QList<QTableWidgetItem*> items = ui.listAngle->selectedItems();
    int count = items.count();
    if (count == 0)
    {
        return;
    }
    QTableWidgetItem* item = ui.listAngle->currentItem();
    QString text = item->text(); //获取内容

    auto it = m_distanceWidget.find(text.toStdString());
    if (it != m_distanceWidget.end() && it->second) {
        it->second->Off();
        it->second->SetInteractor(nullptr);
        it->second = nullptr;
    }

    m_angleWidget[item->text().toStdString()] = NULL;
    ui.listAngle->removeRow(ui.listAngle->currentItem()->row());

    if (renderWindowInteractor && renderWindowInteractor->GetRenderWindow())
    {
        renderWindowInteractor->GetRenderWindow()->Render();
    }
}

void MeasureWidget::on_btnAddBiDimensional_clicked()
{
    int iRow = ui.listBiDimensional->rowCount();
    ui.listBiDimensional->setRowCount(iRow + 1);//总行数增加1

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(QString::number(m_iBiDimensionalNum));
    item->setForeground(QBrush(Qt::white));//#设置字体颜色为绿色
    ui.listBiDimensional->setItem(iRow, 0, item); //添加到界面


    vtkSmartPointer<vtkBiDimensionalWidget> bidimensionalWidget = vtkSmartPointer<vtkBiDimensionalWidget>::New();
    bidimensionalWidget->SetInteractor(renderWindowInteractor);


    //采用默认的图标
    bidimensionalWidget->CreateDefaultRepresentation();

    vtkBiDimensionalRepresentation2D* representation = static_cast<vtkBiDimensionalRepresentation2D*>(bidimensionalWidget->GetRepresentation());
    representation->GetTextProperty()->SetBold(false);
    representation->GetTextProperty()->SetItalic(false);
    representation->GetTextProperty()->SetFontSize(12);
    representation->GetTextProperty()->SetColor(0, 0, 1);
    representation->GetLineProperty()->SetColor(0, 0, 1);
    representation->GetLineProperty()->SetLineWidth(2);

    /*string str = "D:" + to_string(m_iBiDimensionalNum) + " %-#6.3g ";
    representation->SetLabelFormat(str.c_str());*/

    // bidimensionalWidget->set
    //添加“观察者-命令模式（命令子类方案）”
    vtkSmartPointer<vtkBiDimensionalCallback> bidiCallback = vtkSmartPointer<vtkBiDimensionalCallback>::New();
    bidimensionalWidget->AddObserver(vtkCommand::InteractionEvent, bidiCallback);
    bidiCallback->SetLineNumber(m_iBiDimensionalNum);  // 设置行号
    bidimensionalWidget->On();
    m_bidimensionalWidget[item->text().toStdString()] = bidimensionalWidget;
    m_iBiDimensionalNum++;
}
void MeasureWidget::on_btnDelBiDimensional_clicked()
{
    QList<QTableWidgetItem*> items = ui.listBiDimensional->selectedItems();
    int count = items.count();
    if (count == 0)
    {
        return;
    }
    QTableWidgetItem* item = ui.listBiDimensional->currentItem();
    QString text = item->text(); //获取内容

    auto it = m_distanceWidget.find(text.toStdString());
    if (it != m_distanceWidget.end() && it->second) {
        it->second->Off();
        it->second->SetInteractor(nullptr);
        it->second = nullptr;
    }

    m_bidimensionalWidget[item->text().toStdString()] = NULL;
    ui.listBiDimensional->removeRow(ui.listBiDimensional->currentItem()->row());
    if (renderWindowInteractor && renderWindowInteractor->GetRenderWindow())
    {
        renderWindowInteractor->GetRenderWindow()->Render();
    }
}