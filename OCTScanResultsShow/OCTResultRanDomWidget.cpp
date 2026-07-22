#pragma execution_character_set("utf-8")  
#include "OCTResultRanDomWidget.h"
#include "ui_OCTResultRanDomWidget.h"
#include "ScanStructWidget.h"
#include "../DBControl/ExamReportManager.h"
#include <QMessageBox>

OCTResultRanDomWidget::OCTResultRanDomWidget(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::OCTResultRanDomWidget())
    , m_FlagRanDomLayerLine(false)
{
    ui->setupUi(this);
    InitWidget();
}

OCTResultRanDomWidget::~OCTResultRanDomWidget()
{
    delete ui;
}

void OCTResultRanDomWidget::InitWidget()
{
    connect(ui->StructWidgetNow, &ScanStructWidget::signalThumbnailClicked,
        this, [this](int idx) {
            emit singalActiveEyeChange(false, idx);   
            emit signalRandomPicChange(idx);
        });

    connect(ui->StructWidgetLast, &ScanStructWidget::signalThumbnailClicked,
        this, [this](int idx) {
            emit singalActiveEyeChange(true, idx);    
            emit signalRandomPicChange(idx);
        });

    ui->StructWidgetLast->SetTypeLabel(tr("以前"));
    ui->StructWidgetNow->SetTypeLabel(tr("现在"));
	// 设置随访模式标识
	ui->StructWidgetLast->SetViewMode("FollowUp");
	ui->StructWidgetNow->SetViewMode("FollowUp");
}

// ================== 上次眼（Last） ==================
void OCTResultRanDomWidget::SetRanDomPatientLastInfo(ExamRecord record)
{
    m_LastRecord = record;
    auto report = ExamReportManager::GetInstance()->getReportById(record.exam_id);
    ExamReport rpt = report ? *report : ExamReport();

    ui->StructWidgetLast->SetPatientInfo(rpt, record);
    ui->StructWidgetLast->SetCompactDualEyeLayout(true);   // 内部改为左右紧凑布局
    ui->StructWidgetLast->AddOriginDisplayTiffWidget();
    ui->StructWidgetLast->AddCompactScanStructAxes();
}

// ================== 当前眼（Now） ==================
bool OCTResultRanDomWidget::SetRanDompatientNowInfo(ExamRecord record)
{
	m_NowRecord = record;
	// ---------- 1. 拍摄模式一致性校验 ----------
	if (m_LastRecord.mode_id != m_NowRecord.mode_id) {
		QMessageBox::warning(this, tr("提示"), tr("当前记录与以前记录拍摄模式不一致，无法进行对比"));
		ClearNowDisplay();
		return false;
	}

	// ---------- 2. 眼别一致性校验 ----------
	if (m_LastRecord.eye_type != m_NowRecord.eye_type) {
		QMessageBox::warning(this, tr("提示"), tr("当前记录与以前记录眼别不一致，无法进行对比"));
		ClearNowDisplay();
		return false;
	}

	// ---------- 3. 时间校验：现在必须比以前晚 ----------
	if (m_NowRecord.exam_time <= m_LastRecord.exam_time) {
		QMessageBox::warning(this, tr("提示"),tr("当前记录时间必须晚于以前记录时间，无法进行对比"));
		ClearNowDisplay();
		return false;
	}

	auto report = ExamReportManager::GetInstance()->getReportById(record.exam_id);
	ExamReport rpt = report ? *report : ExamReport();

	ui->StructWidgetNow->SetPatientInfo(rpt, record);
	ui->StructWidgetNow->SetCompactDualEyeLayout(true);
	ui->StructWidgetNow->AddOriginDisplayTiffWidget();
	ui->StructWidgetNow->AddCompactScanStructAxes();
	return true;
}

// ================== 缩放类型 ==================
void OCTResultRanDomWidget::SetRanDomScaleType(const int& type)
{
    ui->StructWidgetLast->SetLargerTiffScaleType(type);
    ui->StructWidgetNow->SetLargerTiffScaleType(type);
}

// ================== 勾选索引 ==================
std::vector<int> OCTResultRanDomWidget::GetLastCheckedIndexs()
{
    return ui->StructWidgetLast->GetCheckBoxIndex();
}

std::vector<int> OCTResultRanDomWidget::GetNowCheckedIndexs()
{
    return ui->StructWidgetNow->GetCheckBoxIndex();
}

// ================== 分层线 ==================
void OCTResultRanDomWidget::SetRanDomLayerLineFlag(bool isShow)
{
    m_FlagRanDomLayerLine = isShow;
    ui->StructWidgetLast->SetLargeLayerLineFlag(isShow);
    ui->StructWidgetNow->SetLargeLayerLineFlag(isShow);

    if (!isShow) {
        ui->StructWidgetLast->ClearLayerTrendGraph();
        ui->StructWidgetNow->ClearLayerTrendGraph();
    }
    else {
        RefreshLayerLineDisplay();
    }
}

std::vector<ExamRecord> OCTResultRanDomWidget::GetRanDomPatientInfo()
{
    std::vector<ExamRecord> v;
    v.push_back(m_LastRecord);
    v.push_back(m_NowRecord);
    return v;
}

void OCTResultRanDomWidget::ResetAllCheckBoxes()
{
    ui->StructWidgetLast->ResetAllCheckBoxes();
    ui->StructWidgetNow->ResetAllCheckBoxes();
}

// ================== 大图路径 ==================
QString OCTResultRanDomWidget::GetLastTiffPath()
{
    return ui->StructWidgetLast->GetLargeTiffPath();
}

QString OCTResultRanDomWidget::GetNowTiffPath()
{
    return ui->StructWidgetNow->GetLargeTiffPath();
}

// ================== 刷新分层线 ==================
void OCTResultRanDomWidget::RefreshLayerLineDisplay()
{
    int li = ui->StructWidgetLast->GetCurrentIndex();
    int ri = ui->StructWidgetNow->GetCurrentIndex();
    if (li >= 0) ui->StructWidgetLast->ShowImageAt(li);
    if (ri >= 0) ui->StructWidgetNow->ShowImageAt(ri);
}

void OCTResultRanDomWidget::usedClearLayerLine()
{
    ui->StructWidgetLast->ClearLayerTrendGraph();
    ui->StructWidgetNow->ClearLayerTrendGraph();
}

// ================== 显示指定索引图像 ==================
void OCTResultRanDomWidget::ShowLastImageAt(int index)
{
    ui->StructWidgetLast->ShowImageAt(index);
}

void OCTResultRanDomWidget::ShowNowImageAt(int index)
{
    ui->StructWidgetNow->ShowImageAt(index);
}

// ================== 获取图片数量 ==================
int OCTResultRanDomWidget::GetLastPicNumber() const
{
    return ui->StructWidgetLast->GetMaxPic();
}

int OCTResultRanDomWidget::GetNowPicNumber() const
{
    return ui->StructWidgetNow->GetMaxPic();
}

void OCTResultRanDomWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
}

void OCTResultRanDomWidget::SetVerticalLineVisible(bool visible)
{
    m_verticalLineVisible = visible;
    ui->StructWidgetLast->SetVerticalLineVisible(visible);
    ui->StructWidgetNow->SetVerticalLineVisible(visible);
}

void OCTResultRanDomWidget::SetCrossDualAxisMode(bool isCross)
{
    ui->StructWidgetLast->SetCrossDualAxisMode(isCross, true);
    ui->StructWidgetNow->SetCrossDualAxisMode(isCross, true);
    SetVerticalLineVisible(m_verticalLineVisible);
}

void OCTResultRanDomWidget::UpdateCrossDualAxisImages(int index)
{
    ui->StructWidgetLast->UpdateCrossDualAxisImages(index);
    ui->StructWidgetNow->UpdateCrossDualAxisImages(index);
}

int OCTResultRanDomWidget::GetCrossDualAxisImageCount() const
{
    int last = ui->StructWidgetLast->GetCrossDualAxisImageCount();
    int now = ui->StructWidgetNow->GetCrossDualAxisImageCount();
    return qMin(last, now);
}

QMap<int, QStringList> OCTResultRanDomWidget::GetLastCheckedFileDatas() const
{
    return ui->StructWidgetLast ? ui->StructWidgetLast->getCheckedFileDatas()
        : QMap<int, QStringList>();
}

QMap<int, QStringList> OCTResultRanDomWidget::GetNowCheckedFileDatas() const
{
    return ui->StructWidgetNow ? ui->StructWidgetNow->getCheckedFileDatas()
        : QMap<int, QStringList>();
}

QString OCTResultRanDomWidget::GetLastOriginalPath() const
{
    return m_LastRecord.original_file_path;
}

QString OCTResultRanDomWidget::GetNowOriginalPath() const
{
    return m_NowRecord.original_file_path;
}

void OCTResultRanDomWidget::ClearNowDisplay()
{
	if (ui->StructWidgetNow)
		ui->StructWidgetNow->ClearDisplayTiffWidget();
}

void OCTResultRanDomWidget::ClearLastDisplay()
{
	if (ui->StructWidgetLast)
		ui->StructWidgetLast->ClearDisplayTiffWidget();
}

void OCTResultRanDomWidget::ClearAllFollowUpData()
{
	m_LastRecord = ExamRecord();
	m_NowRecord = ExamRecord();
	ClearLastDisplay();
	ClearNowDisplay();
}

void OCTResultRanDomWidget::SaveCurrentIndexToIni()
{
	if (ui->StructWidgetLast)
		ui->StructWidgetLast->SaveLastIndexToIni();
	if (ui->StructWidgetNow)
		ui->StructWidgetNow->SaveLastIndexToIni();
}