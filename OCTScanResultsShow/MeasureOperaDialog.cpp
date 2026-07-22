#include "MeasureOperaDialog.h"
#include "ui_MeasureOperaDialog.h"

#include <QFile>
#include <QImage>
#include <QFileInfo>
#include <QMessageBox>
#include <QString>
#include <QDebug>

#include <vtkImageFlip.h>
#include <vtkImageReslice.h>
#include <vtkImageData.h>
#include <vtkRenderer.h>
#include <vtkImageActor.h>
#include <vtkCommand.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkGenericRenderWindowInteractor.h>
#include <vtkMatrix4x4.h>
#include <vtkCamera.h>
#include <vtkImageProperty.h>
#include <algorithm>

#include "../3D-Viewer/vtkOCTDataReader.h"
#include "tiff.h"
#include "tiffio.h"

#include <QTableWidgetItem>
#include <QBrush>

#include <vtkDistanceWidget.h>
#include <vtkInteractorStyleImage.h>
#include <vtkDistanceRepresentation.h>
#include <vtkDistanceRepresentation2D.h>
#include <vtkPointHandleRepresentation2D.h>
#include <vtkAngleWidget.h>
#include <vtkAngleRepresentation2D.h>
#include <vtkBiDimensionalWidget.h>
#include <vtkBiDimensionalRepresentation2D.h>
#include <vtkAxisActor2D.h>
#include <vtkTextProperty.h>
#include <vtkLeaderActor2D.h>
#include <vtkProperty2D.h>

#include <vtkSeedWidget.h>
#include <vtkSeedRepresentation.h>
#include <vtkHandleWidget.h>
#include <vtkHandleRepresentation.h>
#include <vtkPolyData.h>
#include <vtkPolyLine.h>
#include <vtkTextActor3D.h>
#include <vtkPolyDataMapper.h>
#include <vtkCellArray.h>
#include <vtkPoints.h>
#include <vtkProperty.h>
#include <vtkActor.h>
#include <vtkRenderWindow.h>

#include "../3D-Viewer/DistanceWidgetCallBack.h"
#include "../3D-Viewer/BiDimensionalWidgetCallback.h"

class AreaCtrlKeyCallback : public vtkCommand
{
public:
    static AreaCtrlKeyCallback* New() { return new AreaCtrlKeyCallback; }

    void SetMeasureDialog(MeasureOperaDialog* dialog) { m_dialog = dialog; }
    void SetAreaLabel(const std::string& label) { m_areaLabel = label; }

    virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData) override
    {
        if (!m_dialog) return;

        vtkRenderWindowInteractor* iren = vtkRenderWindowInteractor::SafeDownCast(caller);
        if (!iren) return;

        if (eventId == vtkCommand::KeyPressEvent)
        {
            // 检测Ctrl键按下
            if (iren->GetAltKey())
            {
                // 只需要设置激活状态
                std::string activeLabel = m_areaLabel.empty() ? m_dialog->m_currentActiveAreaLabel : m_areaLabel;

                if (!activeLabel.empty())
                {
                    auto it = m_dialog->m_areaWidgets.find(activeLabel);
                    if (it != m_dialog->m_areaWidgets.end())
                    {
                        AreaMeasurementData& areaData = it->second;

                        if (areaData.seedWidget && areaData.isActive)
                        {
                            // 设置当前激活的标签
                            m_dialog->m_currentActiveAreaLabel = activeLabel;
                            qDebug() << "Ctrl键按下，可以开始添加点";
                        }
                    }
                }
            }
        }
        else if (eventId == vtkCommand::KeyReleaseEvent)
        {
            // 检测Ctrl键释放
            if (!iren->GetAltKey())
            {
                // Ctrl键释放，完成面积测量
                std::string activeLabel = m_areaLabel.empty() ? m_dialog->m_currentActiveAreaLabel : m_areaLabel;

                if (!activeLabel.empty())
                {
                    m_dialog->completeAreaMeasurement(activeLabel);
                }
            }
        }
    }

private:
    MeasureOperaDialog* m_dialog = nullptr;
    std::string m_areaLabel;
};

// Seed Widget回调类（监听点的变化）
class AreaSeedCallback : public vtkCommand
{
public:
    static AreaSeedCallback* New() { return new AreaSeedCallback; }

    void SetMeasureDialog(MeasureOperaDialog* dialog) { m_dialog = dialog; }
    void SetAreaLabel(const std::string& label) { m_areaLabel = label; }

    virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData) override
    {
        if (!m_dialog) return;

        if (eventId == vtkCommand::InteractionEvent ||
            eventId == vtkCommand::PlacePointEvent ||
            eventId == vtkCommand::EndInteractionEvent)
        {
            // 点被移动或添加，更新多边形
            std::string activeLabel = m_areaLabel.empty() ?
                m_dialog->m_currentActiveAreaLabel : m_areaLabel;

            if (!activeLabel.empty()) {
                m_dialog->updateAreaPolygon(activeLabel);
            }
        }
    }

private:
    MeasureOperaDialog* m_dialog = nullptr;
    std::string m_areaLabel;
};

// 鼠标点击回调类（用于Ctrl+点击添加点）
class AreaMouseCallback : public vtkCommand
{
public:
    static AreaMouseCallback* New() { return new AreaMouseCallback; }

    void SetMeasureDialog(MeasureOperaDialog* dialog) { m_dialog = dialog; }
    void SetAreaLabel(const std::string& label) { m_areaLabel = label; }

    virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData) override
    {
        if (!m_dialog) return;

        vtkRenderWindowInteractor* iren = vtkRenderWindowInteractor::SafeDownCast(caller);
        if (!iren) return;

        std::string activeLabel = m_areaLabel.empty() ?
            m_dialog->m_currentActiveAreaLabel : m_areaLabel;

        if (activeLabel.empty()) {
            return;
        }

        auto it = m_dialog->m_areaWidgets.find(activeLabel);
        if (it == m_dialog->m_areaWidgets.end()) {
            return;
        }

        AreaMeasurementData& areaData = it->second;

        if (!areaData.seedWidget) {
            return;
        }

        if (eventId == vtkCommand::LeftButtonPressEvent)
        {
            int clickPos[2];
            iren->GetEventPosition(clickPos);

            if (iren->GetAltKey())
            {
                if (!areaData.isActive) {
                    return;
                }

                // 转换为世界坐标
                double worldPos[4] = { 0.0, 0.0, 0.0, 0.0 };
                vtkRenderer* ren = iren->FindPokedRenderer(clickPos[0], clickPos[1]);
                if (!ren) {
                    return;
                }

                ren->SetDisplayPoint(clickPos[0], clickPos[1], 0);
                ren->DisplayToWorld();
                ren->GetWorldPoint(worldPos);

                // 创建新点
                vtkHandleWidget* handle = nullptr;
                try {
                    handle = areaData.seedWidget->CreateNewHandle();
                }
                catch (...) {
                    qWarning() << "创建handle失败";
                    return;
                }

                if (!handle) {
                    return;
                }

                // 启用handle的事件处理和拖动功能
                handle->ProcessEventsOn();
                handle->SetEnabled(1);
                handle->EnableTranslationOn();

                vtkHandleRepresentation* rep = handle->GetHandleRepresentation();
                if (!rep) {
                    return;
                }

                rep->SetWorldPosition(worldPos);

                vtkSmartPointer<AreaSeedCallback> handleCallback =
                    vtkSmartPointer<AreaSeedCallback>::New();
                handleCallback->SetMeasureDialog(m_dialog);
                handleCallback->SetAreaLabel(activeLabel);

                // 监听handle的交互事件
                handle->AddObserver(vtkCommand::InteractionEvent, handleCallback);
                handle->AddObserver(vtkCommand::EndInteractionEvent, handleCallback);

                m_dialog->updateAreaPolygon(activeLabel);
                qDebug() << "添加点：" << worldPos[0] << worldPos[1] << worldPos[2];
            }
            else
            {
                vtkSeedRepresentation* seedRep = areaData.seedWidget->GetSeedRepresentation();
                if (!seedRep) {
                    return;
                }

                int numSeeds = seedRep->GetNumberOfSeeds();
                if (numSeeds == 0) {
                    return;
                }

                vtkRenderer* ren = iren->FindPokedRenderer(clickPos[0], clickPos[1]);
                if (!ren) {
                    return;
                }

                // 检查点击位置是否接近某个点
                double tolerance = 10.0; // 像素容差
                int clickedSeedIndex = -1;

                for (int i = 0; i < numSeeds; i++)
                {
                    double seedWorldPos[3];
                    seedRep->GetSeedWorldPosition(i, seedWorldPos);

                    // 转换为显示坐标
                    double displayPos[3];
                    ren->SetWorldPoint(seedWorldPos);
                    ren->WorldToDisplay();
                    ren->GetDisplayPoint(displayPos);

                    // 计算距离
                    double dist = sqrt(pow(clickPos[0] - displayPos[0], 2) + pow(clickPos[1] - displayPos[1], 2));

                    if (dist < tolerance)
                    {
                        clickedSeedIndex = i;
                        break;
                    }
                }

                if (clickedSeedIndex >= 0)
                {
                    // 点击在点上，启用该handle的拖动功能
                    vtkHandleWidget* handle = areaData.seedWidget->GetSeed(clickedSeedIndex);
                    if (handle) {
                        // 启用该handle的事件处理和拖动
                        handle->ProcessEventsOn();
                        handle->SetEnabled(1);
                        handle->EnableTranslationOn();

                        vtkSmartPointer<AreaSeedCallback> handleCallback = vtkSmartPointer<AreaSeedCallback>::New();
                        handleCallback->SetMeasureDialog(m_dialog);
                        handleCallback->SetAreaLabel(activeLabel);

                        handle->AddObserver(vtkCommand::InteractionEvent, handleCallback);
                        handle->AddObserver(vtkCommand::EndInteractionEvent, handleCallback);

                        qDebug() << "选中点，索引：" << clickedSeedIndex;
                    }
                }
            }
        }
    }

private:
    MeasureOperaDialog* m_dialog = nullptr;
    std::string m_areaLabel;
};

MeasureOperaDialog::MeasureOperaDialog(QWidget* parent)
    : QDialog(parent)
    , ui(std::make_unique<Ui::MeasureOperaDialog>())
{
    setWindowTitle("测量界面");
    initWidget();
}

MeasureOperaDialog::MeasureOperaDialog(const QString& tiffPath, const ExamRecord& record, QWidget* parent)
    : QDialog(parent)
    , ui(std::make_unique<Ui::MeasureOperaDialog>())
    , m_record(record)
    , m_currentTiffPath(tiffPath)
{
    setWindowTitle("测量界面");
    initWidget();
    setTiffPath(tiffPath, record);



}

MeasureOperaDialog::~MeasureOperaDialog()
{
    //safeCleanup();
    cleanup();
}

void MeasureOperaDialog::showMeasureDialog()
{
    if (m_currentTiffPath.isEmpty() || !QFile::exists(m_currentTiffPath)) {
        QMessageBox::warning(this, tr("Warning"), tr("No valid TIFF file loaded."));
        return;
    }
    exec();
}

void MeasureOperaDialog::setTiffPath(const QString& tiffPath, const ExamRecord& record)
{
    m_record = record;
    if (!validateTiffFile(tiffPath)) {
        return;
    }
    
    if (tiffPath.contains("original"))
    {
        m_picOriginal = 0;
    }
    else if (tiffPath.contains("octa"))
    {
        m_picOriginal = 1;
	}
	else if (tiffPath.contains("enface0.tiff"))
	{
		m_picOriginal = 1;
	}
    else
    {
        m_picOriginal = 0;
    }

    const QString previousPath = m_currentTiffPath;
    const bool switchingImage = !previousPath.isEmpty() && previousPath != tiffPath;

    if (switchingImage)
    {
        clearAllMeasurements();
    }

    m_currentTiffPath = tiffPath;
    setupImageTransformation(tiffPath);

    if (switchingImage)
    {
        resetCameraState();
    }

    restoreMeasurementWidgets();

    setMeasureInfo();
}

void MeasureOperaDialog::setMeasureInfo(/*const ExamRecord& record*/)
{
    //m_record = record;
    const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_record.mode_id);
    if (!itemPtr) {
        qWarning() << "无效的mode_id，无法获取ExamItem：" << m_record.mode_id;
        return;
    }
    ExamItem itemImage = *itemPtr;
    //m_xSpacing = itemImage.length_a / itemImage.num_ascan;
    //m_ySpacing = 4.00 / 1000; //  4.39    4.45
    //m_ySpacing = itemImage.width_b / itemImage.num_bscan;
    double ratio_y = itemImage.image_ratio_y;       // um
    double Rl = 0.00;
    QRegularExpression re("-?\\d+\\.?\\d*"); // 匹配整数或小数，可选负号
    QRegularExpressionMatch match = re.match(ui->cboxRI->currentText());
    if (match.hasMatch())
    {
        Rl = match.captured(0).toDouble();
    }
    if (Rl > 0)
    {
        if (m_picOriginal == 1)
        {
            m_xSpacing = itemImage.length_a / itemImage.num_ascan;
            m_ySpacing = itemImage.width_b / itemImage.num_bscan;
        }
        else
        {
            m_xSpacing = itemImage.length_a / itemImage.num_ascan;
            m_ySpacing = (ratio_y / 1000)/Rl; //  4.39    4.45
        }
    }
    else
    {
		if (m_picOriginal == 1)
		{
			m_xSpacing = itemImage.length_a / itemImage.num_ascan;
			m_ySpacing = itemImage.width_b / itemImage.num_bscan;
		}
		else
		{
			m_xSpacing = itemImage.length_a / itemImage.num_ascan;
			m_ySpacing = ratio_y / 1000; //  4.39    4.45
		}
    }
}

void MeasureOperaDialog::initWidget()
{
    ui->setupUi(this);
    m_bLeadingLine = false;
    m_dLeadingLineOffset = 0.0;
    // 初始化计数器
    m_distanceLineNum = 1;
    m_angleLineNum = 1;
    m_biDimensionalNum = 1;
    m_areaNum = 1;
    m_measureType = 1;  // 默认毫米模式

    // 初始化VTK对象
    octDataReader = vtkSmartPointer<vtkOCTDataReader>::New();
    octDataReader->SetReadertype(1);

    renderer = vtkSmartPointer<vtkRenderer>::New();
    renderer->SetBackground(0.1, 0.1, 0.1);

    imgActor = vtkSmartPointer<vtkImageActor>::New();

    renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    renderWindow->AddRenderer(renderer);

    renderWindowInteractor = vtkSmartPointer<vtkGenericRenderWindowInteractor>::New();
    auto imageStyle = vtkSmartPointer<vtkInteractorStyleImage>::New();
    renderWindowInteractor->SetInteractorStyle(imageStyle);
    renderWindowInteractor->SetRenderWindow(renderWindow);

    class CameraChangeCallback : public vtkCommand
    {
    public:
        static CameraChangeCallback* New() { return new CameraChangeCallback; }
        void SetMeasureDialog(MeasureOperaDialog* dialog) { m_dialog = dialog; }

        virtual void Execute(vtkObject* caller, unsigned long eventId, void* callData) override
        {
            if (eventId == vtkCommand::EndInteractionEvent && m_dialog) {
                try {
                    m_dialog->syncAllWidgetsAfterCameraChange();
                }
                catch (...) {
                    qWarning() << "Camera change callback failed safely";
                }
            }
        }
    private:
        MeasureOperaDialog* m_dialog = nullptr;
    };

    // 在InteractorStyle上添加事件监听
    vtkSmartPointer<CameraChangeCallback> cameraCallback =
        vtkSmartPointer<CameraChangeCallback>::New();
    cameraCallback->SetMeasureDialog(this);
    imageStyle->AddObserver(vtkCommand::EndInteractionEvent, cameraCallback);

    // 设置VTK窗口
    if (ui->MeasureVTK) {
        ui->MeasureVTK->setRenderWindow(renderWindow);
    }

    renderWindowInteractor->Initialize();

    // 初始化测量面板样式
    initMeasurePanel();

	connect(ui->cboxRI, SIGNAL(currentIndexChanged(int)), this, SLOT(onIndexChanged(int)));
	// 捕获输入
	connect(ui->cboxRI, SIGNAL(editTextChanged(const QString&)), this, SLOT(onEditTextChanged(const QString&)));
}

void MeasureOperaDialog::initMeasurePanel()
{
    // 设置样式
    QString strlistColor = "background-color:#202020;";
    QString frameBgColor = "background-color:#303030;";
    QString labelStyle = "color:white";

    // 距离列表样式
    ui->listDistance->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->listDistance->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->listDistance->setShowGrid(false);
    ui->listDistance->setFrameShape(QFrame::NoFrame);
    ui->listDistance->viewport()->setStyleSheet(strlistColor);

    // 角度列表样式
    ui->listAngle->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->listAngle->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->listAngle->setShowGrid(false);
    ui->listAngle->setFrameShape(QFrame::NoFrame);
    ui->listAngle->viewport()->setStyleSheet(strlistColor);

    // 二维列表样式
    ui->listBiDimensional->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->listBiDimensional->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->listBiDimensional->setShowGrid(false);
    ui->listBiDimensional->setFrameShape(QFrame::NoFrame);
    ui->listBiDimensional->viewport()->setStyleSheet(strlistColor);

    // 面积列表样式
    ui->listArea->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->listArea->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->listArea->setShowGrid(false);
    ui->listArea->setFrameShape(QFrame::NoFrame);
    ui->listArea->viewport()->setStyleSheet(strlistColor);

    // 标签样式
    ui->labelDis->setStyleSheet(labelStyle);
    ui->labelAngle->setStyleSheet(labelStyle);
    ui->labelBiDim->setStyleSheet(labelStyle);
    ui->labelArea->setStyleSheet(labelStyle);

    // Frame背景色
    ui->frameDis->setStyleSheet(frameBgColor);
    ui->frameAngle->setStyleSheet(frameBgColor);
    ui->frameBiDimensional->setStyleSheet(frameBgColor);
    ui->frameArea->setStyleSheet(frameBgColor);

    // ui->btnDelAngle
    ui->cboxRI->addItem("空气中(1.0)", 1.0);
	ui->cboxRI->addItem("组织中(1.3375)", 1.3375);
	ui->cboxRI->addItem("自定义", 0);

    // 初始位置 且不可编辑
    ui->cboxRI->setCurrentIndex(0);
    ui->cboxRI->setEditable(false);
}

void MeasureOperaDialog::on_btnAddDis_clicked()
{
    if (!renderWindowInteractor) {
        qWarning() << "renderWindowInteractor is null!";
        return;
    }

    // 添加到列表
    int row = ui->listDistance->rowCount();
    ui->listDistance->setRowCount(row + 1);

    int lineNumber = row + 1;
    QString label = QString::number(lineNumber);

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(label);
    item->setForeground(QBrush(Qt::white));
    ui->listDistance->setItem(row, 0, item);

    // 创建VTK距离widget
    vtkSmartPointer<vtkDistanceWidget> distanceWidget = vtkSmartPointer<vtkDistanceWidget>::New();
    m_distanceWidgets[label.toStdString()] = distanceWidget;

    // 设置interactor
    distanceWidget->SetInteractor(renderWindowInteractor);

    // 创建表示
    vtkSmartPointer<vtkPointHandleRepresentation2D> handleRep = vtkSmartPointer<vtkPointHandleRepresentation2D>::New();
    vtkSmartPointer<vtkDistanceRepresentation2D> distanceRep = vtkSmartPointer<vtkDistanceRepresentation2D>::New();
    distanceRep->SetHandleRepresentation(handleRep);
    distanceWidget->SetRepresentation(distanceRep);

    // 设置标签格式
    std::string labelFormat;
    if (m_measureType == 1) {
        labelFormat = "L:" + std::to_string(lineNumber) + "  %-#6.3g mm";
    }
    else {
        labelFormat = "L:" + std::to_string(lineNumber) + "  %-#6.3g px";
    }

    distanceWidget->CreateDefaultRepresentation();
    vtkDistanceRepresentation* rep = static_cast<vtkDistanceRepresentation*>(distanceWidget->GetRepresentation());
    rep->SetLabelFormat(labelFormat.c_str());

    //m_distanceWidgets = distanceWidget;;
    if (m_measureType == 1) {
        vtkSmartPointer<DistanceWidgetCallBack> callback = vtkSmartPointer<DistanceWidgetCallBack>::New();
        /*callback->SetXSpacing(0.0033);
        callback->SetYSpacing(0.0033);*/
        //callback = vtkSmartPointer<DistanceWidgetCallBack>::New();
        callback->SetXSpacing(m_xSpacing);
        callback->SetYSpacing(m_ySpacing);
        callback->SetLineNumber(lineNumber);
        callback->SetInteractor(renderWindowInteractor);
        distanceWidget->AddObserver(vtkCommand::InteractionEvent, callback);
    }

    //m_distanceWidgets[label.toStdString()] = entry;

    auto axis = static_cast<vtkDistanceRepresentation2D*>(distanceWidget->GetDistanceRepresentation())->GetAxis();
    auto h1 = static_cast<vtkPointHandleRepresentation2D*>(static_cast<vtkDistanceRepresentation2D*>(distanceWidget->GetDistanceRepresentation())->GetPoint1Representation());
    auto h2 = static_cast<vtkPointHandleRepresentation2D*>(static_cast<vtkDistanceRepresentation2D*>(distanceWidget->GetDistanceRepresentation())->GetPoint2Representation());

    if (h1) h1->GetProperty()->SetColor(0, 1, 0);
    if (h2) h2->GetProperty()->SetColor(0, 1, 0);
    axis->GetProperty()->SetColor(0, 1, 0);

    auto textProperty = vtkSmartPointer<vtkTextProperty>::New();
    textProperty->SetColor(0, 1, 0);
    textProperty->SetFontSize(10);
    textProperty->SetShadow(true);
    textProperty->SetBold(false);
    textProperty->SetItalic(false);
    textProperty->SetFontFamilyAsString("Segoe UI");
    axis->SetTitleTextProperty(textProperty);

    // 启用widget
    distanceWidget->On();

    m_distanceLineNum = ui->listDistance->rowCount() + 1;
}

void MeasureOperaDialog::on_btnDelDis_clicked()
{
    QList<QTableWidgetItem*> items = ui->listDistance->selectedItems();
    if (items.count() == 0) {
        return;
    }

    QTableWidgetItem* item = ui->listDistance->currentItem();
    if (!item) return;

    QString text = item->text();

    // 先禁用并删除VTK widget
    auto it = m_distanceWidgets.find(text.toStdString());
    if (it != m_distanceWidgets.end() && it->second) {
        it->second->Off();
        it->second->SetInteractor(nullptr);
        it->second = nullptr;
    }
    m_distanceWidgets.erase(text.toStdString());

    // 从列表移除
    ui->listDistance->removeRow(item->row());
    renumberDistanceItems();

    // 刷新渲染
    if (renderWindow) {
        renderWindow->Render();
    }
}

// 角度测量
void MeasureOperaDialog::on_btnAddAngle_clicked()
{
    if (!renderWindowInteractor) return;

    int row = ui->listAngle->rowCount();
    ui->listAngle->setRowCount(row + 1);

    int lineNumber = row + 1;
    QString label = QString::number(lineNumber);

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(label);
    item->setForeground(QBrush(Qt::white));
    ui->listAngle->setItem(row, 0, item);

    vtkSmartPointer<vtkAngleWidget> angleWidget = vtkSmartPointer<vtkAngleWidget>::New();
    m_angleWidgets[label.toStdString()] = angleWidget;

    angleWidget->SetInteractor(renderWindowInteractor);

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

    std::string labelFormat = "A:" + std::to_string(lineNumber) + " %-#6.3g ";
    angleRep->SetLabelFormat(labelFormat.c_str());
    angleWidget->SetRepresentation(angleRep);

    angleWidget->On();

    m_angleLineNum = ui->listAngle->rowCount() + 1;
}

void MeasureOperaDialog::on_btnDelAngle_clicked()
{
    QList<QTableWidgetItem*> items = ui->listAngle->selectedItems();
    if (items.count() == 0) return;

    QTableWidgetItem* item = ui->listAngle->currentItem();
    if (!item) return;

    auto it = m_angleWidgets.find(item->text().toStdString());
    if (it != m_angleWidgets.end() && it->second) {
        it->second->Off();
        it->second->SetInteractor(nullptr);
        it->second = nullptr;
    }
    m_angleWidgets.erase(item->text().toStdString());

    ui->listAngle->removeRow(item->row());
    renumberAngleItems();

    if (renderWindow) {
        renderWindow->Render();
    }
}

// 二维测量
void MeasureOperaDialog::on_btnAddBiDimensional_clicked()
{
    if (!renderWindowInteractor) return;

    int row = ui->listBiDimensional->rowCount();
    ui->listBiDimensional->setRowCount(row + 1);

    int lineNumber = row + 1;
    QString label = QString::number(lineNumber);

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(label);
    item->setForeground(QBrush(Qt::white));
    ui->listBiDimensional->setItem(row, 0, item);

    vtkSmartPointer<vtkBiDimensionalWidget> biWidget = vtkSmartPointer<vtkBiDimensionalWidget>::New();
    m_biDimensionalWidgets[label.toStdString()] = biWidget;

    biWidget->SetInteractor(renderWindowInteractor);
    biWidget->CreateDefaultRepresentation();

    auto rep = static_cast<vtkBiDimensionalRepresentation2D*>(biWidget->GetRepresentation());
    rep->GetTextProperty()->SetBold(false);
    rep->GetTextProperty()->SetItalic(false);
    rep->GetTextProperty()->SetFontSize(12);
    rep->GetTextProperty()->SetColor(0, 0, 1);
    rep->GetLineProperty()->SetColor(0, 0, 1);
    rep->GetLineProperty()->SetLineWidth(2);

    // ---------- 创建手动 3D 文本标签 ----------
    vtkSmartPointer<vtkTextActor3D> textActor = vtkSmartPointer<vtkTextActor3D>::New();
    textActor->GetTextProperty()->SetColor(0, 0, 1);   // 蓝色，和线一致
    textActor->GetTextProperty()->SetFontSize(62);
    textActor->GetTextProperty()->SetBold(true);
    textActor->GetTextProperty()->SetShadow(true);
    textActor->SetInput("");
    renderer->AddActor(textActor);
    m_biDimensionalTextActors[label.toStdString()] = textActor;
    // -------------------------------------------------

    if (m_measureType == 1) {
        vtkSmartPointer<BiDimensionalWidgetCallback> callback =
            vtkSmartPointer<BiDimensionalWidgetCallback>::New();
        callback->SetXSpacing(m_xSpacing);
        callback->SetYSpacing(m_ySpacing);
        callback->SetLineNumber(lineNumber);
        callback->SetTextActor(textActor);   // 把标签传给回调
        biWidget->AddObserver(vtkCommand::InteractionEvent, callback);
        callback->Execute(biWidget, vtkCommand::InteractionEvent, nullptr); // 立即显示
    }

    biWidget->On();
    m_biDimensionalNum = ui->listBiDimensional->rowCount() + 1;
}

void MeasureOperaDialog::on_btnDelBiDimensional_clicked()
{
    QList<QTableWidgetItem*> items = ui->listBiDimensional->selectedItems();
    if (items.count() == 0) return;

    QTableWidgetItem* item = ui->listBiDimensional->currentItem();
    if (!item) return;

    std::string label = item->text().toStdString();

    // ---------- 删除手动标签 ----------
    auto itText = m_biDimensionalTextActors.find(label);
    if (itText != m_biDimensionalTextActors.end()) {
        renderer->RemoveActor(itText->second);
        m_biDimensionalTextActors.erase(itText);
    }
    // ---------------------------------------

    auto it = m_biDimensionalWidgets.find(label);
    if (it != m_biDimensionalWidgets.end() && it->second) {
        it->second->Off();
        it->second->SetInteractor(nullptr);
        it->second = nullptr;
    }
    m_biDimensionalWidgets.erase(label);

    ui->listBiDimensional->removeRow(item->row());
    renumberBiDimensionalItems();

    if (renderWindow) {
        renderWindow->Render();
    }
}

void MeasureOperaDialog::on_btnAddArea_clicked()
{
    if (!renderWindowInteractor || !renderer) {
        qWarning() << "renderWindowInteractor or renderer is null!";
        return;
    }

    // 添加到列表
    int row = ui->listArea->rowCount();
    ui->listArea->setRowCount(row + 1);

    int lineNumber = row + 1;
    QString label = QString::number(lineNumber);

    QTableWidgetItem* item = new QTableWidgetItem();
    item->setText(label);
    item->setForeground(QBrush(Qt::white));
    ui->listArea->setItem(row, 0, item);

    // 创建面积测量数据结构
    AreaMeasurementData areaData;
    areaData.lineNumber = lineNumber;
    areaData.isActive = true;

    // 创建SeedWidget
    areaData.seedWidget = vtkSmartPointer<vtkSeedWidget>::New();
    areaData.seedWidget->SetInteractor(renderWindowInteractor);
    areaData.seedWidget->SetCurrentRenderer(renderer);

    // 禁用widget的默认事件处理，防止普通点击自动添加点
    areaData.seedWidget->ProcessEventsOff();

    // 创建SeedRepresentation
    vtkSmartPointer<vtkSeedRepresentation> seedRep = vtkSmartPointer<vtkSeedRepresentation>::New();
    vtkSmartPointer<vtkPointHandleRepresentation2D> handleRep = vtkSmartPointer<vtkPointHandleRepresentation2D>::New();
    seedRep->SetHandleRepresentation(handleRep);
    areaData.seedWidget->SetRepresentation(seedRep);

    // 设置handle的颜色（黄色）
    handleRep->GetProperty()->SetColor(1.0, 1.0, 0.0);
    handleRep->GetSelectedProperty()->SetColor(1.0, 1.0, 0.0);

    // 创建PolyData用于存储多边形
    areaData.polyData = vtkSmartPointer<vtkPolyData>::New();

    // 创建Mapper和Actor用于绘制多边形边
    vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputData(areaData.polyData);

    areaData.lineActor = vtkSmartPointer<vtkActor>::New();
    areaData.lineActor->SetMapper(mapper);
    areaData.lineActor->GetProperty()->SetColor(1.0, 1.0, 0.0); // 黄色
    areaData.lineActor->GetProperty()->SetLineWidth(2.0);
    areaData.lineActor->GetProperty()->SetOpacity(0.8);

    // 添加到渲染器
    renderer->AddActor(areaData.lineActor);

    // 创建文本actor
    areaData.textActor = vtkSmartPointer<vtkTextActor3D>::New();
    areaData.textActor->SetInput("");

    // 设置文本属性
    vtkTextProperty* textProp = areaData.textActor->GetTextProperty();
    textProp->SetFontSize(30);
    textProp->SetColor(1.0, 1.0, 0);
    textProp->SetBold(1);
    textProp->SetShadow(1);
    textProp->SetFontFamilyToArial();

    renderer->AddActor(areaData.textActor);

    // 创建回调
    vtkSmartPointer<AreaCtrlKeyCallback> ctrlCallback = vtkSmartPointer<AreaCtrlKeyCallback>::New();
    ctrlCallback->SetMeasureDialog(this);
    ctrlCallback->SetAreaLabel(label.toStdString());

    vtkSmartPointer<AreaMouseCallback> mouseCallback = vtkSmartPointer<AreaMouseCallback>::New();
    mouseCallback->SetMeasureDialog(this);
    mouseCallback->SetAreaLabel(label.toStdString());

    vtkSmartPointer<AreaSeedCallback> seedCallback = vtkSmartPointer<AreaSeedCallback>::New();
    seedCallback->SetMeasureDialog(this);
    seedCallback->SetAreaLabel(label.toStdString());

    // 绑定事件到interactor
    renderWindowInteractor->AddObserver(vtkCommand::KeyPressEvent, ctrlCallback);
    renderWindowInteractor->AddObserver(vtkCommand::KeyReleaseEvent, ctrlCallback);
    renderWindowInteractor->AddObserver(vtkCommand::LeftButtonPressEvent, mouseCallback);

    areaData.seedWidget->AddObserver(vtkCommand::InteractionEvent, seedCallback);
    areaData.seedWidget->AddObserver(vtkCommand::PlacePointEvent, seedCallback);
    areaData.seedWidget->AddObserver(vtkCommand::EndInteractionEvent, seedCallback);

    areaData.seedWidget->SetEnabled(1);

    // 保存到容器
    m_areaWidgets[label.toStdString()] = areaData;
    m_currentActiveAreaLabel = label.toStdString();

    // 更新计数器
    m_areaNum = ui->listArea->rowCount() + 1;

    // 渲染
    if (renderWindow) {
        renderWindow->Render();
    }
}

void MeasureOperaDialog::on_btnDelArea_clicked()
{
    QList<QTableWidgetItem*> items = ui->listArea->selectedItems();
    if (items.count() == 0) {
        return;
    }

    QTableWidgetItem* item = ui->listArea->currentItem();
    if (!item) return;

    QString text = item->text();
    std::string label = text.toStdString();

    // 查找并删除面积测量数据
    auto it = m_areaWidgets.find(label);
    if (it != m_areaWidgets.end()) {
        AreaMeasurementData& areaData = it->second;

        // 禁用并删除widget
        if (areaData.seedWidget) {
            areaData.seedWidget->SetEnabled(0);
            areaData.seedWidget->SetInteractor(nullptr);
        }

        // 从渲染器移除Actor
        if (areaData.lineActor && renderer) {
            renderer->RemoveActor(areaData.lineActor);
        }
        if (areaData.textActor && renderer) {
            renderer->RemoveActor(areaData.textActor);
        }
        /*if (areaData.fillActor && renderer) {
            renderer->RemoveActor(areaData.fillActor);
        }*/

        // 清除数据
        areaData.seedWidget = nullptr;
        areaData.polyData = nullptr;
        areaData.lineActor = nullptr;
        areaData.textActor = nullptr;
        //areaData.fillActor = nullptr;
    }

    // 从容器删除
    m_areaWidgets.erase(label);

    // 如果删除的是当前激活的，清除激活状态
    if (m_currentActiveAreaLabel == label) {
        m_currentActiveAreaLabel.clear();
    }

    // 从列表移除
    ui->listArea->removeRow(item->row());
    renumberAreaItems();

    // 刷新渲染
    if (renderWindow) {
        renderWindow->Render();
    }
}

void MeasureOperaDialog::onIndexChanged(int index)
{
	if (index < 0) return;

	QString text = ui->cboxRI->itemText(index);

	// 如果文本包含“自定义”，则设为可编辑，否则不可编辑
	if (text.contains("自定义")) {
		ui->cboxRI->setEditable(true);
		ui->cboxRI->setPlaceholderText("请输入数值(如:1.23)");

		// 若是“自定义(数值)”格式，提取数值填入编辑框方便修改
		if (text != "自定义") {
			QRegularExpression re("自定义\\(([\\d.]+)\\)");
			QRegularExpressionMatch match = re.match(text);
			if (match.hasMatch()) {
				ui->cboxRI->setEditText(match.captured(1));
			}
			else {
				ui->cboxRI->clearEditText();
			}
		}
		else {
			// 纯“自定义”则清空编辑框
			ui->cboxRI->clearEditText();
		}
	}
	else {
		ui->cboxRI->setEditable(false);
		// 恢复固定文本（防止意外修改）
		ui->cboxRI->setCurrentText(text);
	}
    setMeasureInfo();
    updateAllMeasurementLabels();
}

void MeasureOperaDialog::onEditTextChanged(const QString& text)
{
	int currentIdx = ui->cboxRI->currentIndex();
	if (currentIdx < 0) return;

	QString currentText = ui->cboxRI->itemText(currentIdx);
	// 只有包含“自定义”的项才可编辑（安全校验）
	if (!currentText.contains("自定义")) return;

	// 若编辑框为空，不做任何操作
	if (text.isEmpty()) return;

	bool ok;
	double val = text.toDouble(&ok);
	if (!ok || val <= 0) {
		// 无效输入，不做更改（保留原有内容，不干扰用户继续输入）
		return;
	}
}

void MeasureOperaDialog::cleanup()
{
    clearAllMeasurements();

    if (ui && ui->MeasureVTK) {
        vtkGenericOpenGLRenderWindow* nullWindow = nullptr;
        ui->MeasureVTK->setRenderWindow(nullWindow);
    }

    if (renderWindowInteractor) {
        renderWindowInteractor->Disable();
        renderWindowInteractor->TerminateApp();
        renderWindowInteractor->SetRenderWindow(nullptr);
    }

    if (renderer) {
        renderer->RemoveAllViewProps();
    }

    if (renderer && renderWindow) {
        renderWindow->RemoveRenderer(renderer);
    }

    if (renderWindow) {
        renderWindow->Finalize();
    }

    renderWindowInteractor = nullptr;
    imgActor = nullptr;
    renderer = nullptr;
    renderWindow = nullptr;
    octDataReader = nullptr;
}

bool MeasureOperaDialog::validateTiffFile(const QString& tiffPath)
{
    if (!QFile::exists(tiffPath)) {
        QMessageBox::warning(this, tr("Warning"),
            tr("TIFF file does not exist: %1").arg(tiffPath));
        return false;
    }
    // 检查文件扩展名
    QFileInfo fileInfo(tiffPath);
    QString suffix = fileInfo.suffix().toLower();

    if (suffix == "png") {
        // 验证 PNG 文件
        QImage image(tiffPath);
        if (image.isNull()) {
            QMessageBox::warning(this, tr("Warning"),
                tr("Failed to open PNG file: %1").arg(tiffPath));
            return false;
        }
        return true;
    }
    else if (suffix == "tif" || suffix == "tiff") {
        // 验证 TIFF 文件
        TIFF* tiffFile = TIFFOpen(tiffPath.toStdString().c_str(), "r");
        if (!tiffFile) {
            QMessageBox::warning(this, tr("Warning"),
                tr("Failed to open TIFF file: %1").arg(tiffPath));
            return false;
        }
        TIFFClose(tiffFile);
        return true;
    }
    else {
        QMessageBox::warning(this, tr("Warning"),
            tr("Unsupported file format. Only TIFF and PNG files are supported: %1").arg(tiffPath));
        return false;
    }
}

void MeasureOperaDialog::setupImageTransformation(const QString& tiffPath)
{
    if (!octDataReader || !renderer || !imgActor) {
        return;
    }

    try {
        int width = 0;

        QFileInfo fileInfo(tiffPath);
        QString suffix = fileInfo.suffix().toLower();
        if (suffix == "png")
        {
            QImage image(tiffPath);
            if (image.isNull()) {
                throw std::runtime_error("Failed to open PNG file");
            }
            width = image.width();
        }
        else if (suffix == "tif" || suffix == "tiff")
        {
            TIFF* tiffFile = TIFFOpen(tiffPath.toStdString().c_str(), "r");
            if (!tiffFile) {
                throw std::runtime_error("Failed to open TIFF file");
            }
            TIFFGetField(tiffFile, TIFFTAG_IMAGEWIDTH, &width);
            TIFFClose(tiffFile);
        }
        else
        {
            throw std::runtime_error("Unsupported file format. Only TIFF and PNG files are supported");
        }
        if (width <= 0) {
            throw std::runtime_error("Invalid image width");
        }

        // 获取长度信息
        auto examItem = ExamItemManager::GetInstance()->getExamItemById(m_record.mode_id);
        if (!examItem) {
            throw std::runtime_error("Failed to get exam item");
        }

        int length = examItem->length_a;
        if (length <= 0) {
            throw std::runtime_error("Invalid length value");
        }

        // 计算变换参数
        //double xSpacing = static_cast<double>(length) / width;
        //double ySpacing = 0.0033;
        //double ySpacing = m_ySpacing;
        //double xScale = ySpacing / xSpacing;
        //double yScale = 1.0;
        double xScale = m_xSpacing;
        double yScale = m_ySpacing;

        // 设置读取器并更新
        octDataReader->SetFileName(tiffPath.toStdString().c_str());
        octDataReader->Update();

        // 设置正确的间距
        vtkImageData* imageData = octDataReader->GetOutput();

        if (suffix == "png")
        {
            imgActor->SetInputData(imageData);
        }
        else if (suffix == "tif" || suffix == "tiff")
        {
            auto flipFilter = vtkSmartPointer<vtkImageFlip>::New();
            flipFilter->SetInputData(imageData);
            flipFilter->SetFilteredAxis(1); // Y轴翻转
            flipFilter->Update();
            //finalImageData = flipFilter->GetOutput();
            // 直接使用翻转后的图像，不需要额外缩放
            imgActor->SetInputData(flipFilter->GetOutput());
        }
        // 更新渲染
        updateRenderer();
        renderer->AddActor(imgActor);

        initializeCameraForImage();

		renderWindow->Render();
		// ===== 新增：图像就绪后，根据当前标志绘制导航线 =====
		updateLeadingLine();
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, tr("Error"),
            tr("Failed to process TIFF file: %1").arg(e.what()));
    }
}

void MeasureOperaDialog::updateRenderer()
{
    if (!renderer) {
        return;
    }

    // 清除之前的actor
    //renderer->RemoveAllViewProps();
    if (imgActor)
    {
        renderer->RemoveActor(imgActor);
    }

    // 设置背景色等
    renderer->SetBackground(0.1, 0.1, 0.1);
}

void MeasureOperaDialog::renumberDistanceItems()
{
    std::map<std::string, vtkSmartPointer<vtkDistanceWidget>> updatedWidgets;

    for (int row = 0; row < ui->listDistance->rowCount(); ++row) {
        QTableWidgetItem* item = ui->listDistance->item(row, 0);
        if (!item) {
            item = new QTableWidgetItem();
            ui->listDistance->setItem(row, 0, item);
        }

        QString oldLabel = item->text();
        QString newLabel = QString::number(row + 1);
        item->setText(newLabel);

        auto it = m_distanceWidgets.find(oldLabel.toStdString());
        if (it != m_distanceWidgets.end()) {
            updatedWidgets[newLabel.toStdString()] = it->second;
            updateDistanceWidgetLabel(it->second, row + 1);
        }
    }

    m_distanceWidgets.swap(updatedWidgets);
    m_distanceLineNum = ui->listDistance->rowCount() + 1;
}

void MeasureOperaDialog::updateDistanceWidgetLabel(const vtkSmartPointer<vtkDistanceWidget>& widget, int lineNumber)
{
    if (!widget) return;

    widget->RemoveObservers(vtkCommand::InteractionEvent);

    vtkDistanceRepresentation2D* rep = vtkDistanceRepresentation2D::SafeDownCast(widget->GetRepresentation());
    if (!rep) return;

    std::string labelFormat = (m_measureType == 1) ? "L:" + std::to_string(lineNumber) + "  %-#6.3g mm" : "L:" + std::to_string(lineNumber) + "  %-#6.3g px";
    rep->SetLabelFormat(labelFormat.c_str());

    if (m_measureType == 1) {
        vtkSmartPointer<DistanceWidgetCallBack> callback = vtkSmartPointer<DistanceWidgetCallBack>::New();
        callback->SetXSpacing(m_xSpacing);
        callback->SetYSpacing(m_ySpacing);
        callback->SetLineNumber(lineNumber);
        callback->SetInteractor(renderWindowInteractor);
        widget->AddObserver(vtkCommand::InteractionEvent, callback);
        callback->Execute(widget, vtkCommand::InteractionEvent, nullptr);
    }
}

void MeasureOperaDialog::updateAngleWidgetLabel(const vtkSmartPointer<vtkAngleWidget>& widget, int lineNumber)
{
    if (!widget) return;

    vtkAngleRepresentation2D* rep =
        vtkAngleRepresentation2D::SafeDownCast(widget->GetRepresentation());
    if (!rep) return;

    std::string labelFormat = "A:" + std::to_string(lineNumber) + " %-#6.3g ";
    rep->SetLabelFormat(labelFormat.c_str());
}

void MeasureOperaDialog::updateBiDimensionalWidgetLabel(
    const vtkSmartPointer<vtkBiDimensionalWidget>& widget, int lineNumber, vtkTextActor3D* textActor)
{
    if (!widget) return;

    widget->RemoveObservers(vtkCommand::InteractionEvent);

    vtkBiDimensionalRepresentation2D* rep =
        vtkBiDimensionalRepresentation2D::SafeDownCast(widget->GetRepresentation());
    if (!rep) return;

    if (m_measureType == 1) {
        vtkSmartPointer<BiDimensionalWidgetCallback> callback =
            vtkSmartPointer<BiDimensionalWidgetCallback>::New();
        callback->SetXSpacing(m_xSpacing);
        callback->SetYSpacing(m_ySpacing);
        callback->SetLineNumber(lineNumber);
        callback->SetTextActor(textActor);   // 绑定标签
        widget->AddObserver(vtkCommand::InteractionEvent, callback);
        callback->Execute(widget, vtkCommand::InteractionEvent, nullptr);
    }
}

void MeasureOperaDialog::updateAreaPolygon(const std::string& label)
{
    auto it = m_areaWidgets.find(label);
    if (it == m_areaWidgets.end()) {
        return;
    }

    AreaMeasurementData& areaData = it->second;
    if (!areaData.seedWidget || !areaData.polyData || !areaData.lineActor) {
        return;
    }

    vtkSeedRepresentation* seedRep = areaData.seedWidget->GetSeedRepresentation();
    if (!seedRep) {
        return;
    }

    int numSeeds = seedRep->GetNumberOfSeeds();

    if (numSeeds < 2) {
        // 少于2个点，清除多边形
        areaData.polyData->Initialize();
        if (renderWindow) {
            renderWindow->Render();
        }
        return;
    }

    areaData.polyData->Initialize();
    areaData.polyData->Reset();

    // 创建点集
    vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
    points->SetNumberOfPoints(numSeeds);  // 预分配空间

    for (int i = 0; i < numSeeds; i++) {
        double pos[3] = { 0.0, 0.0, 0.0 };

        // 优先使用GetSeed获取，确保按照添加顺序
        vtkHandleWidget* handle = areaData.seedWidget->GetSeed(i);
        if (handle && handle->GetHandleRepresentation()) {
            handle->GetHandleRepresentation()->GetWorldPosition(pos);
        }
        else {
            seedRep->GetSeedWorldPosition(i, pos);
        }

        // 直接设置点，不使用InsertNextPoint（避免continue导致的数量不匹配）
        points->SetPoint(i, pos);

        qDebug() << "点" << i << "位置:" << pos[0] << pos[1] << pos[2];
    }

    // 创建多边形单元（使用vtkPolyLine确保顺序）
    vtkSmartPointer<vtkPolyLine> polyLine = vtkSmartPointer<vtkPolyLine>::New();
    vtkSmartPointer<vtkIdList> ids = vtkSmartPointer<vtkIdList>::New();

    // 按顺序添加所有点的ID
    for (int i = 0; i < numSeeds; i++) {
        ids->InsertId(i, i);
    }

    // 闭合多边形：最后一个点连接到第一个点
    if (numSeeds >= 3) {
        ids->InsertId(numSeeds, 0);
    }

    polyLine->GetPointIds()->DeepCopy(ids);

    // 创建单元数组（使用Lines而不是Polys）
    vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
    lines->InsertNextCell(polyLine);

    // 更新PolyData
    areaData.polyData->SetPoints(points);

    // 清除旧的polys和lines
    areaData.polyData->GetPolys()->Reset();
    areaData.polyData->GetLines()->Reset();

    // 设置新的lines（使用SetLines而不是SetPolys）
    areaData.polyData->SetLines(lines);

    // 强制更新
    areaData.polyData->Modified();

    // 更新Mapper
    vtkPolyDataMapper* mapper = vtkPolyDataMapper::SafeDownCast(areaData.lineActor->GetMapper());
    if (mapper) {
        mapper->SetInputData(areaData.polyData);
        mapper->Update();
    }

    // 强制渲染
    if (renderWindow) {
        renderWindow->Render();

        double pixelArea = 0.0;
        double centerX = 0.0, centerY = 0.0, centerZ = 0.0;

        if (numSeeds >= 3)
        {
            double sum = 0.0;
            double sumX = 0.0, sumY = 0.0, sumZ = 0.0;

            for (int i = 0; i < numSeeds; ++i)
            {
                double pos1[3], pos2[3];
                points->GetPoint(i, pos1);
                int nextIdx = (i + 1) % numSeeds;
                points->GetPoint(nextIdx, pos2);

                sum += pos1[0] * pos2[1] - pos2[0] * pos1[1];

                // 中心点
                sumX += pos1[0];
                sumY += pos1[1];
                sumZ += pos1[2];
            }
            pixelArea = std::abs(sum) * 0.5;

            centerX = sumX / numSeeds;
            centerY = sumY / numSeeds;
            centerZ = sumZ / numSeeds;

            double physicalArea = pixelArea * m_xSpacing * m_ySpacing;

            // 更新文本
            if (areaData.textActor)
            {
                char labelText[256];
                if (m_measureType == 1)
                {
                    // 毫米
                    snprintf(labelText, sizeof(labelText), "M%d: %.3f mm²", areaData.lineNumber, physicalArea);
                }
                else
                {
                    snprintf(labelText, sizeof(labelText), "M%d: %.1f px²", areaData.lineNumber, pixelArea);
                }
                areaData.textActor->SetInput(labelText);
                areaData.textActor->SetPosition(centerX, centerY, centerZ);
            }
        }
        else
        {
            if (areaData.textActor)
            {
                areaData.textActor->SetInput("");
            }
        }
    }
}

void MeasureOperaDialog::completeAreaMeasurement(const std::string& label)
{
    auto it = m_areaWidgets.find(label);
    if (it == m_areaWidgets.end()) {
        return;
    }

    AreaMeasurementData& areaData = it->second;

    vtkSeedRepresentation* seedRep = areaData.seedWidget ? areaData.seedWidget->GetSeedRepresentation() : nullptr;
    int numSeeds = seedRep ? seedRep->GetNumberOfSeeds() : 0;

    // 检查是否有足够的点（至少3个点才能形成多边形）
    if (numSeeds < 3) {
        // 点数不足，可以选择清除或提示用户
        qWarning() << "面积测量需要至少3个点";
        areaData.isActive = false;
        if (m_currentActiveAreaLabel == label)
        {
            m_currentActiveAreaLabel.clear();
        }
        return;
    }

    // 完成绘制，禁用交互
    areaData.isActive = false;

    // 如果seedWidget存在，可以禁用添加新点的功能
    if (areaData.seedWidget) {
        areaData.seedWidget->CompleteInteraction();
    }

    // 更新多边形（确保闭合）
    updateAreaPolygon(label);

    // 清除当前激活状态
    if (m_currentActiveAreaLabel == label) {
        m_currentActiveAreaLabel.clear();
    }

    qDebug() << "面积测量完成，共" << numSeeds << "个点";
}

void MeasureOperaDialog::setLeadingLineStatus(const bool flag, double Offset /*= 0.0*/)
{
    m_bLeadingLine = flag;
    if (flag)
    {
        m_dLeadingLineOffset = Offset;
    }
	// ===== 新增：状态改变后立即刷新导航线 =====
	updateLeadingLine();
}

void MeasureOperaDialog::renumberAngleItems()
{
    std::map<std::string, vtkSmartPointer<vtkAngleWidget>> updatedWidgets;

    for (int row = 0; row < ui->listAngle->rowCount(); ++row) {
        QTableWidgetItem* item = ui->listAngle->item(row, 0);
        if (!item) {
            item = new QTableWidgetItem();
            ui->listAngle->setItem(row, 0, item);
        }

        QString oldLabel = item->text();
        QString newLabel = QString::number(row + 1);
        item->setText(newLabel);

        auto it = m_angleWidgets.find(oldLabel.toStdString());
        if (it != m_angleWidgets.end()) {
            updatedWidgets[newLabel.toStdString()] = it->second;
            updateAngleWidgetLabel(it->second, row + 1);
        }
    }

    m_angleWidgets.swap(updatedWidgets);
    m_angleLineNum = ui->listAngle->rowCount() + 1;
}

void MeasureOperaDialog::renumberBiDimensionalItems()
{
    std::map<std::string, vtkSmartPointer<vtkBiDimensionalWidget>> updatedWidgets;
    std::map<std::string, vtkSmartPointer<vtkTextActor3D>> updatedTextActors;

    for (int row = 0; row < ui->listBiDimensional->rowCount(); ++row) {
        QTableWidgetItem* item = ui->listBiDimensional->item(row, 0);
        if (!item) {
            item = new QTableWidgetItem();
            ui->listBiDimensional->setItem(row, 0, item);
        }

        QString oldLabel = item->text();
        QString newLabel = QString::number(row + 1);
        item->setText(newLabel);

        auto it = m_biDimensionalWidgets.find(oldLabel.toStdString());
        auto itText = m_biDimensionalTextActors.find(oldLabel.toStdString());

        if (it != m_biDimensionalWidgets.end()) {
            updatedWidgets[newLabel.toStdString()] = it->second;

            // 把对应的 textActor 也传进去，重新绑定回调
            vtkTextActor3D* textActor = (itText != m_biDimensionalTextActors.end())
                ? itText->second
                : nullptr;
            updateBiDimensionalWidgetLabel(it->second, row + 1, textActor);
        }
        if (itText != m_biDimensionalTextActors.end()) {
            updatedTextActors[newLabel.toStdString()] = itText->second;
        }
    }

    m_biDimensionalWidgets.swap(updatedWidgets);
    m_biDimensionalTextActors.swap(updatedTextActors);
    m_biDimensionalNum = ui->listBiDimensional->rowCount() + 1;
}

void MeasureOperaDialog::renumberAreaItems()
{
    std::map<std::string, AreaMeasurementData> updatedWidgets;

    for (int row = 0; row < ui->listArea->rowCount(); ++row) {
        QTableWidgetItem* item = ui->listArea->item(row, 0);
        if (!item) {
            item = new QTableWidgetItem();
            ui->listArea->setItem(row, 0, item);
        }

        QString oldLabel = item->text();
        QString newLabel = QString::number(row + 1);
        item->setText(newLabel);

        // 更新序号
        auto it = m_areaWidgets.find(oldLabel.toStdString());
        if (it != m_areaWidgets.end()) {
            it->second.lineNumber = row + 1;
            updatedWidgets[newLabel.toStdString()] = it->second;
        }
    }

    m_areaWidgets.swap(updatedWidgets);
    m_areaNum = ui->listArea->rowCount() + 1;
}

void MeasureOperaDialog::clearAllMeasurements()
{
    for (auto& pair : m_distanceWidgets) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(nullptr);
        }
    }
    m_distanceWidgets.clear();
    ui->listDistance->setRowCount(0);
    m_distanceLineNum = 1;

    for (auto& pair : m_angleWidgets) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(nullptr);
        }
    }
    m_angleWidgets.clear();
    ui->listAngle->setRowCount(0);
    m_angleLineNum = 1;

    for (auto& pair : m_biDimensionalWidgets) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(nullptr);
        }
    }
    m_biDimensionalWidgets.clear();
    ui->listBiDimensional->setRowCount(0);
    m_biDimensionalNum = 1;

    for (auto& pair : m_areaWidgets){
        AreaMeasurementData& areaData = pair.second;
        if (areaData.seedWidget) {
            areaData.seedWidget->SetEnabled(0);
            areaData.seedWidget->SetInteractor(nullptr);
        }
        if (areaData.lineActor && renderer) {
            renderer->RemoveActor(areaData.lineActor);
        }
        if (areaData.textActor && renderer) {
            renderer->RemoveActor(areaData.textActor);
        }
        /*if (areaData.fillActor && renderer) {
            renderer->RemoveActor(areaData.fillActor);
        }*/
    }
    for (auto& pair : m_biDimensionalTextActors) {
        if (pair.second && renderer) {
            renderer->RemoveActor(pair.second);
        }
    }
    m_biDimensionalTextActors.clear();
    m_areaWidgets.clear();
    ui->listArea->setRowCount(0);
    m_areaNum = 1;
    m_currentActiveAreaLabel.clear();

	// ===== 新增：移除导航线 =====
	if (m_leadingLineActor && renderer) {
		renderer->RemoveActor(m_leadingLineActor);
		m_leadingLineActor = nullptr;
		m_leadingLineMapper = nullptr;
		m_leadingLinePolyData = nullptr;
	}
}

void MeasureOperaDialog::restoreMeasurementWidgets()
{
    if (!renderWindowInteractor) {
        return;
    }

    for (auto& pair : m_distanceWidgets) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(renderWindowInteractor);
            pair.second->On();
        }
    }

    for (auto& pair : m_angleWidgets) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(renderWindowInteractor);
            pair.second->On();
        }
    }

    for (auto& pair : m_biDimensionalWidgets) {
        if (pair.second) {
            pair.second->Off();
            pair.second->SetInteractor(renderWindowInteractor);
            pair.second->On();
        }
    }

    for (auto& pair : m_areaWidgets) {
        AreaMeasurementData& areaData = pair.second;
        if (areaData.seedWidget) {
            /*areaData.seedWidget->Off();
            areaData.seedWidget->SetInteractor(renderWindowInteractor);
            areaData.seedWidget->On();*/
            areaData.seedWidget->SetInteractor(renderWindowInteractor);
            areaData.seedWidget->SetCurrentRenderer(renderer);
            areaData.seedWidget->SetEnabled(1);

            updateAreaPolygon(pair.first);
        }
        if (areaData.textActor && renderer)
        {
            renderer->AddActor(areaData.textActor);
            updateAreaPolygon(pair.first);
        }
    }

    if (renderWindow) {
        renderWindow->Render();
    }
}

void MeasureOperaDialog::syncAllWidgetsAfterCameraChange()
{
    if (!renderWindow) return;

    // 重新渲染，让VTK内部处理坐标同步
    renderWindow->Render();

    for (auto& pair : m_areaWidgets) {
        AreaMeasurementData& areaData = pair.second;
        if (areaData.seedWidget) {
            areaData.seedWidget->SetEnabled(0);
            areaData.seedWidget->SetEnabled(1);

            updateAreaPolygon(pair.first);
        }
    }
}

void MeasureOperaDialog::initializeCameraForImage()
{
    if (!renderer || !imgActor)
    {
        return;
    }
    vtkCamera* camera = renderer->GetActiveCamera();
    if (!camera)
    {
        return;
    }
    double bounds[6];
    imgActor->GetBounds(bounds);

    if (bounds[0] >= bounds[1] || bounds[2] >= bounds[3])
    {
        return;
    }

    double centerX = (bounds[0] + bounds[1]) / 2.0;
    double centerY = (bounds[2] + bounds[3]) / 2.0;
    double centerZ = (bounds[4] + bounds[5]) / 2.0;

    double imageWidth = bounds[1] - bounds[0];
    double imageLength = bounds[3] - bounds[2];

    // 平行投影
    camera->ParallelProjectionOn();
    // 重置相机位置和焦点到图像中心
    camera->SetFocalPoint(centerX, centerY, centerZ);

    double distance = camera->GetDistance();
    if (distance <= 0)
    {
        distance = 1.0;
    }
    camera->SetPosition(centerX, centerY, centerZ + distance);

    camera->SetViewUp(0.0, 1.0, 0.0);

    double parallelScale = std::max(imageWidth, imageLength) * 0.5;
    if (parallelScale > 0)
    {
        camera->SetParallelScale(parallelScale);
    }
   
    // 使用渲染器的resetCamera()自动调整相机
    renderer->ResetCamera();
}

void MeasureOperaDialog::resetCameraState()
{
    if (!renderer || !imgActor)
    {
        return;
    }
    vtkCamera* camera = renderer->GetActiveCamera();
    if (!camera)
    {
        return;
    }
    double bounds[6];
    imgActor->GetBounds(bounds);

    if (bounds[0] >= bounds[1] || bounds[2] >= bounds[3])
    {
        return;
    }

    double centerX = (bounds[0] + bounds[1]) / 2.0;
    double centerY = (bounds[2] + bounds[3]) / 2.0;
    double centerZ = (bounds[4] + bounds[5]) / 2.0;

    double imageWidth = bounds[1] - bounds[0];
    double imageLength = bounds[3] - bounds[2];

    // 平行投影
    camera->ParallelProjectionOn();
    // 重置相机位置和焦点到图像中心
    camera->SetFocalPoint(centerX, centerY, centerZ);

    double distance = camera->GetDistance();
    if (distance <= 0)
    {
        distance = 1.0;
    }
    camera->SetPosition(centerX, centerY, centerZ + distance);

    camera->SetViewUp(0.0, 1.0, 0.0);

    double parallelScale = std::max(imageWidth, imageLength) * 0.5;
    if (parallelScale > 0)
    {
        camera->SetParallelScale(parallelScale);
    }
    vtkImageProperty* imageProperty = imgActor->GetProperty();
    if (imageProperty)
    {
        vtkImageData* imageData = imgActor->GetInput();
        if (imageData)
        {
            double range[2];
            imageData->GetScalarRange(range);

            // 重置窗口
            double window = range[1] - range[0];
            double level = (range[0] + range[1]) / 2.0;
            if (window <= 0)
            {
                window = 255.0;
                level = 127.5;
            }
            imageProperty->SetColorWindow(window);
            imageProperty->SetColorLevel(level);
        }
        // 重置透明度和插值类型
        imageProperty->SetOpacity(1.0);
        imageProperty->SetInterpolationTypeToLinear();
    }
    // 使用渲染器的resetCamera()自动调整相机
    renderer->ResetCamera();

    // 重新渲染
    if (renderWindow)
    {
        renderWindow->Render();
    }
}

void MeasureOperaDialog::updateAllMeasurementLabels()
{
	// 1. 距离测量
	for (const auto& pair : m_distanceWidgets) 
    {
		// key 即为序号（例如 "1"）
		int lineNum = std::stoi(pair.first);
		updateDistanceWidgetLabel(pair.second, lineNum);
	}

	// 2. 二维测量
	for (const auto& pair : m_biDimensionalWidgets) 
    {
		int lineNum = std::stoi(pair.first);
		// 从对应的容器中取出 TextActor3D（如果有）
		vtkTextActor3D* textActor = nullptr;
		auto itText = m_biDimensionalTextActors.find(pair.first);
		if (itText != m_biDimensionalTextActors.end())
			textActor = itText->second;
		updateBiDimensionalWidgetLabel(pair.second, lineNum, textActor);
	}

	// 3. 面积测量（内部直接使用 m_xSpacing / m_ySpacing 计算文本）
	for (auto& pair : m_areaWidgets) 
    {
		updateAreaPolygon(pair.first);
	}

	// 角度测量不受间距影响，无需处理

	if (renderWindow)
		renderWindow->Render();
}

void MeasureOperaDialog::updateLeadingLine()
{
	// 不需要导航线时，清除已有 Actor 并返回
	if (!m_bLeadingLine) {
		if (m_leadingLineActor && renderer) {
			renderer->RemoveActor(m_leadingLineActor);
			m_leadingLineActor = nullptr;
			m_leadingLineMapper = nullptr;
			m_leadingLinePolyData = nullptr;
			if (renderWindow) renderWindow->Render();
		}
		return;
	}

	// 需要绘制导航线，但前提是渲染器和图像 Actor 已就绪
	if (!renderer || !imgActor) return;

	// 获取图像在世界坐标系中的 Y 范围（竖直方向）
	double bounds[6];
	imgActor->GetBounds(bounds);   // bounds[2] = ymin, bounds[3] = ymax
	if (bounds[0] >= bounds[1] || bounds[2] >= bounds[3]) return;

	// 导航线的 X 坐标：m_dLeadingLineOffset 是相对图像宽度的比例（0~1）
	double imageWidth = bounds[1] - bounds[0];               // 图像在世界坐标系中的宽度
	double xLine = bounds[0] + m_dLeadingLineOffset * imageWidth; // 转换为绝对世界坐标
	double yMin = bounds[2];
	double yMax = bounds[3];

	// ---------- 创建或更新导航线的几何数据 ----------
	if (!m_leadingLinePolyData) {
		m_leadingLinePolyData = vtkSmartPointer<vtkPolyData>::New();
	}

	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	points->InsertNextPoint(xLine, yMin, 0.0);   // 下端点
	points->InsertNextPoint(xLine, yMax, 0.0);   // 上端点

	vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
	vtkIdType pts[2] = { 0, 1 };
	lines->InsertNextCell(2, pts);               // 一条线段

	m_leadingLinePolyData->SetPoints(points);
	m_leadingLinePolyData->SetLines(lines);

	// ---------- 配置 Mapper 和 Actor ----------
	if (!m_leadingLineMapper) {
		m_leadingLineMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	}
	m_leadingLineMapper->SetInputData(m_leadingLinePolyData);

	if (!m_leadingLineActor) {
		m_leadingLineActor = vtkSmartPointer<vtkActor>::New();
		m_leadingLineActor->SetMapper(m_leadingLineMapper);

		// 设置视觉样式：黄色、半透明、线宽 1
		m_leadingLineActor->GetProperty()->SetColor(252.0 / 255, 91.0 / 255, 21.0 / 255);  // 黄色
		m_leadingLineActor->GetProperty()->SetLineWidth(1.0);
		m_leadingLineActor->GetProperty()->SetOpacity(0.2);

		renderer->AddActor(m_leadingLineActor);   // 首次创建时加入渲染器
	}
	// 若 Actor 已存在，只需更新数据（Mapper 会自动刷新）
	else {
		m_leadingLineMapper->Update();
	}

	if (renderWindow) renderWindow->Render();
}