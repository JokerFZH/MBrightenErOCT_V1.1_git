#include "OCTResultDoubleWidget.h"
#include "ui_OCTResultDoubleWidget.h"
#include "ScanStructWidget.h"
#include "../DBControl/ExamReportManager.h"

OCTResultDoubleWidget::OCTResultDoubleWidget(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::OCTResultDoubleWidget())
    , m_FlagDoubleLayerLine(false)
{
    ui->setupUi(this);
    InitWidget();
}

OCTResultDoubleWidget::~OCTResultDoubleWidget()
{
    delete ui;
}

void OCTResultDoubleWidget::InitWidget()
{
    // 右眼缩略图点击 -> 通知主界面当前激活右眼
    connect(ui->StructWidgetRight, &ScanStructWidget::signalThumbnailClicked,
        this, [this](int idx) {
            emit singalActiveEyeChange(false, idx);
            emit singalDoublePicChange(idx);
        });

    // 左眼缩略图点击 -> 通知主界面当前激活左眼
    connect(ui->StructWidgetLeft, &ScanStructWidget::signalThumbnailClicked,
        this, [this](int idx) {
            emit singalActiveEyeChange(true, idx);
            emit singalDoublePicChange(idx);
        });
	// 转发内部索引信号到外层，用于 INI 恢复后同步 label_page
	connect(ui->StructWidgetLeft, &ScanStructWidget::signalSetSliderTiffIndex,
		this, [this](int idx) { emit singalDoublePicChange(idx); });
	connect(ui->StructWidgetRight, &ScanStructWidget::signalSetSliderTiffIndex,
		this, [this](int idx) { emit singalDoublePicChange(idx); });
    ui->StructWidgetRight->SetTypeLabel("OD");
    ui->StructWidgetLeft->SetTypeLabel("OS");
	// 设置双眼模式标识
	ui->StructWidgetLeft->SetViewMode("DoubleEye");
	ui->StructWidgetRight->SetViewMode("DoubleEye");
}

void OCTResultDoubleWidget::SetDoublePatientLeftInfo(ExamRecord record)
{
    m_LeftRecord = record;
    auto report = ExamReportManager::GetInstance()->getReportById(record.exam_id);
    ExamReport rpt = report ? *report : ExamReport();

    ui->StructWidgetLeft->SetPatientInfo(rpt, record);
    ui->StructWidgetLeft->SetCompactDualEyeLayout(true);   // 内部改为左右紧凑布局
    ui->StructWidgetLeft->AddOriginDisplayTiffWidget();

    ui->StructWidgetLeft->AddCompactScanStructAxes();
}

void OCTResultDoubleWidget::SetDoublePatientRightInfo(ExamRecord record)
{
    m_RightRecord = record;
    auto report = ExamReportManager::GetInstance()->getReportById(record.exam_id);
    ExamReport rpt = report ? *report : ExamReport();

    ui->StructWidgetRight->SetPatientInfo(rpt, record);
    ui->StructWidgetRight->SetCompactDualEyeLayout(true);  // 内部改为左右紧凑布局
    ui->StructWidgetRight->AddOriginDisplayTiffWidget();

    ui->StructWidgetRight->AddCompactScanStructAxes();
}

void OCTResultDoubleWidget::SetDoubleScaleType(const int& type)
{
    ui->StructWidgetLeft->SetLargerTiffScaleType(type);
    ui->StructWidgetRight->SetLargerTiffScaleType(type);
}

std::vector<int> OCTResultDoubleWidget::GetLeftCheckedIndexs()
{
    return ui->StructWidgetLeft->GetCheckBoxIndex();
}

std::vector<int> OCTResultDoubleWidget::GetRightCheckedIndexs()
{
    return ui->StructWidgetRight->GetCheckBoxIndex();
}

void OCTResultDoubleWidget::SetDoubleLayerLineFlag(bool isShow)
{
    m_FlagDoubleLayerLine = isShow;
    ui->StructWidgetLeft->SetLargeLayerLineFlag(isShow);
    ui->StructWidgetRight->SetLargeLayerLineFlag(isShow);

    if (!isShow) {
        ui->StructWidgetLeft->ClearLayerTrendGraph();
        ui->StructWidgetRight->ClearLayerTrendGraph();
    }
    else {
        RefreshLayerLineDisplay();
    }
}

std::vector<ExamRecord> OCTResultDoubleWidget::GetDoublePatientInfo()
{
    std::vector<ExamRecord> v;
    v.push_back(m_LeftRecord);
    v.push_back(m_RightRecord);
    return v;
}

void OCTResultDoubleWidget::ResetAllCheckBoxes()
{
    ui->StructWidgetLeft->ResetAllCheckBoxes();
    ui->StructWidgetRight->ResetAllCheckBoxes();
}

QString OCTResultDoubleWidget::GetLeftTiffPath()
{
    return ui->StructWidgetLeft->GetLargeTiffPath();
}

QString OCTResultDoubleWidget::GetRightTiffPath()
{
    return ui->StructWidgetRight->GetLargeTiffPath();
}

void OCTResultDoubleWidget::RefreshLayerLineDisplay()
{
    int li = ui->StructWidgetLeft->GetCurrentIndex();
    int ri = ui->StructWidgetRight->GetCurrentIndex();
    if (li >= 0) ui->StructWidgetLeft->ShowImageAt(li);
    if (ri >= 0) ui->StructWidgetRight->ShowImageAt(ri);
}

void OCTResultDoubleWidget::usedClearLayerLine()
{
    ui->StructWidgetLeft->ClearLayerTrendGraph();
    ui->StructWidgetRight->ClearLayerTrendGraph();
}

void OCTResultDoubleWidget::ShowLeftImageAt(int index)
{
    ui->StructWidgetLeft->ShowImageAt(index);
}

void OCTResultDoubleWidget::ShowRightImageAt(int index)
{
    ui->StructWidgetRight->ShowImageAt(index);
}

int OCTResultDoubleWidget::GetLeftPicNumber() const
{
    return ui->StructWidgetLeft->GetMaxPic();
}

int OCTResultDoubleWidget::GetRightPicNumber() const
{
    return ui->StructWidgetRight->GetMaxPic();
}

void OCTResultDoubleWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    // ScaleBar / 标尺已在 LargerTiffOperaWidget 内部自管理，此处无需额外处理
}

void OCTResultDoubleWidget::SetVerticalLineVisible(bool visible)
{
    m_verticalLineVisible = visible;
    ui->StructWidgetLeft->SetVerticalLineVisible(visible);
    ui->StructWidgetRight->SetVerticalLineVisible(visible);
}

void OCTResultDoubleWidget::SetCrossDualAxisMode(bool isCross)
{
    ui->StructWidgetRight->SetCrossDualAxisMode(isCross, true);
    ui->StructWidgetLeft->SetCrossDualAxisMode(isCross, true);
    SetVerticalLineVisible(m_verticalLineVisible);
}

void OCTResultDoubleWidget::UpdateCrossDualAxisImages(int index)
{
    ui->StructWidgetRight->UpdateCrossDualAxisImages(index);
    ui->StructWidgetLeft->UpdateCrossDualAxisImages(index);
}

int OCTResultDoubleWidget::GetCrossDualAxisImageCount() const
{
    int left = ui->StructWidgetLeft->GetCrossDualAxisImageCount();
    int right = ui->StructWidgetRight->GetCrossDualAxisImageCount();
    return qMin(left, right);
}

QMap<int, QStringList> OCTResultDoubleWidget::GetLeftCheckedFileDatas() const
{
    return ui->StructWidgetLeft ? ui->StructWidgetLeft->getCheckedFileDatas()
        : QMap<int, QStringList>();
}

QMap<int, QStringList> OCTResultDoubleWidget::GetRightCheckedFileDatas() const
{
    return ui->StructWidgetRight ? ui->StructWidgetRight->getCheckedFileDatas()
        : QMap<int, QStringList>();
}

QString OCTResultDoubleWidget::GetLeftOriginalPath() const
{
    return m_LeftRecord.original_file_path;
}

QString OCTResultDoubleWidget::GetRightOriginalPath() const
{
    return m_RightRecord.original_file_path;
}

QString OCTResultDoubleWidget::GetLeftExamMode() const
{
    return ui->StructWidgetLeft ? ui->StructWidgetLeft->GetExamMode() : "";
}

QString OCTResultDoubleWidget::GetRightExamMode() const
{
    return ui->StructWidgetRight ? ui->StructWidgetRight->GetExamMode() : "";
}

void OCTResultDoubleWidget::ClearLeftDisplay()
{
    if (ui->StructWidgetLeft)
        ui->StructWidgetLeft->ClearDisplayTiffWidget();
}

void OCTResultDoubleWidget::ClearRightDisplay()
{
    if (ui->StructWidgetRight)
        ui->StructWidgetRight->ClearDisplayTiffWidget();
}

void OCTResultDoubleWidget::SyncOtherSideLayout(int activeSide, const QString& targetMode)
{
    if (activeSide == 0) // 即将加载左眼，同步右眼
    {
        QString rightMode = GetRightExamMode();

        // 右眼为空，或者当前显示模式与即将加载的左眼不同 → 清空并预切布局（空白）
        if (rightMode.isEmpty() || rightMode != targetMode)
        {
            ui->StructWidgetRight->ClearAndPrepareForModeSwitch(targetMode);
        }
    }
    else // 即将加载右眼，同步左眼
    {
        QString leftMode = GetLeftExamMode();

        if (leftMode.isEmpty() || leftMode != targetMode)
        {
            ui->StructWidgetLeft->ClearAndPrepareForModeSwitch(targetMode);
        }
    }
}

void OCTResultDoubleWidget::SaveCurrentIndexToIni()
{
	if (ui->StructWidgetLeft)
		ui->StructWidgetLeft->SaveLastIndexToIni();
	if (ui->StructWidgetRight)
		ui->StructWidgetRight->SaveLastIndexToIni();
}