#include "ScanStructWidget.h"
#include "ui_ScanStructWidget.h"

#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm> 
#include <random> 

#include <QDir>
#include <QPixmap>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QFormLayout>
#include <QDirIterator>
#include <QRegularExpression>
#include <QSpacerItem>
#include <QCheckBox>
#include <QFileInfo>
#include <QFile>
#include <QImageWriter>
#include <QGraphicsOpacityEffect>
#include <QMessageBox>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "DisplayTiffWidget.h"
#include "AddTiffWidgetThread.h"
#include "ImageLoaderThread.h"
#include "ImageCache.h"

#include "../3D-Viewer/WaitTimeDialog.h"
#include "../DBControl/ExamItemManager.h"

#include <opencv2/imgproc.hpp>
#include <QMutexLocker>
#include <QDebug>
#include "tiff.h"
#include "tiffio.h"
#include "../ImageProcess/LayerSegInference.h"
#include "../ImageProcess/LayerHandle.h"
#include "../ImageProcess/PicCommonUtil.h"
#include "../DBControl/ExamRecordManager.h"
#include "GenerateEnfaceThread.h"
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>

static log4cplus::Logger g_octLogger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("log"));

//是否使用模拟数据
#define USE_MOCK 0
QSet<QString> ScanStructWidget::s_enfaceGenerationRequested;


ScanStructWidget::ScanStructWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::ScanStructWidget())
	, p_thread(nullptr)
	, m_mode(0)
	, m_Index(0)
	, m_loaderThreadCount(4)
	, m_currentLoaderIndex(0)
	, m_averageCalculatorThreadCount(2)
	, m_currentCalculatorIndex(0)
	, m_isAveragingMode(false)
	, m_averageWindowSize(8)
	, m_originalImageCount(0)
	, m_processedImageCount(0)
	, m_groupCount(0)
	, m_imagesPerGroup(0)
	, m_isUpdatingVerticalLine(false)
	, m_isUpdatingAxesVerticalLine(false)
	, m_verticalLineVisible(false)
	, m_unifiedVerticalLine(nullptr)
	, m_isCrossDualAxisMode(false)
	, m_largerTiffWidgetX(nullptr)
	, m_largerTiffWidgetY(nullptr)
	, m_crossLayout(nullptr)
	, m_ScanLine(nullptr)
	, m_enfaceLabelVerticalLineY(nullptr)
	, m_enfaceLabelHorizontalLineX(nullptr)
	, m_type(3)
	, m_isDraggingUnifiedLine(false)
	, m_isHoveringUnifiedLine(false)
	, m_radiation(nullptr)
	, m_raster(nullptr)
	, m_isInternalCall(false)
	, m_unifiedLinePosInitialized(false)
	, m_lastSelectedThumbnailIndex(-1)
	, m_isUpdatingCrosshair(false)
	, m_viewMode()
	, m_lineSaveDebouncer(nullptr)
	, m_isDenoisingRunning(false)
{
	ui->setupUi(this);

	ui->TiffMainWidget->setFocusPolicy(Qt::NoFocus);
	ui->TiffWidgetArea->setFocusPolicy(Qt::NoFocus);
	ui->MultipleTiffWidget->setFocusPolicy(Qt::NoFocus);

	//ui->widget_enface->setGeometry(0, 0, 218, 0);
	p_thread = new AddTiffWidgetThread;
	connect(p_thread, &AddTiffWidgetThread::signalCreateTiffWidget, this, &ScanStructWidget::slotCreateTiffWidget);
	connect(p_thread, &AddTiffWidgetThread::signalClearTiffWidget, this, &ScanStructWidget::slotClearTiffWidget, Qt::QueuedConnection);
	connect(p_thread, &AddTiffWidgetThread::signalCreateAxes, this, &ScanStructWidget::slotCreateAxes, Qt::QueuedConnection);
	connect(p_thread, &AddTiffWidgetThread::singalWorkStart, this, &ScanStructWidget::slotWorkStart, Qt::QueuedConnection);
	connect(p_thread, &AddTiffWidgetThread::singalWorkEnd, this, &ScanStructWidget::slotWorkEnd, Qt::QueuedConnection);
	//connect(p_thread, &AddTiffWidgetThread::finished, this, &ScanStructWidget::slotThreadFinished);
	connect(ui->AxesDisplayWidget, &DisplayAxesWidget::signalAverageWindowSizeChanged, this, &ScanStructWidget::slotAverageWindowSizeChanged, Qt::QueuedConnection);

	m_timer = new QTimer(this);
	m_timer->setInterval(10);
	connect(m_timer, &QTimer::timeout, this, &ScanStructWidget::slotShowPic);

	for (int i = 0; i < m_loaderThreadCount; ++i)
	{
		ImageLoaderThread* loaderThread = new ImageLoaderThread(this);
		connect(loaderThread, &ImageLoaderThread::imageLoaded,
			this, &ScanStructWidget::slotImageLoaded, Qt::QueuedConnection);
		connect(loaderThread, &ImageLoaderThread::loadFailed,
			this, &ScanStructWidget::slotImageLoadFailed, Qt::QueuedConnection);
		loaderThread->start();
		m_loaderThreads.append(loaderThread);
	}

	// 设置缓存大小
	ImageCacheInstance->setMaxCacheSize(200);

	InitMockData();

	m_unifiedVerticalLine = new DraggableVerticalLineWidget(ui->LargerTiffMainWidget);
	m_unifiedVerticalLine->setObjectName("UnifiedVerticalLine");
	m_unifiedVerticalLine->setLineColor(QColor(252, 91, 21));
	m_unifiedVerticalLine->setDragEnabled(true);
	m_unifiedVerticalLine->setLineVisible(false);  // 初始隐藏
	m_unifiedVerticalLine->setArrowDirection(DraggableVerticalLineWidget::NoArrow);
	m_unifiedVerticalLine->raise();
	m_unifiedVerticalLine->installEventFilter(this);
	connect(m_unifiedVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
		this, &ScanStructWidget::slotUnifiedVerticalLineXChanged);
	// 初始化cross双轴对比模式控件
	InitCrossDualAxisModeWidgets();
	ui->LargerTiffMainWidget->installEventFilter(this);

	if (ui->LargerTiffWidget) {
		ui->LargerTiffWidget->setTypeLabel("");
	}

	connect(ui->LargerTiffWidget, &LargerTiffOperaWidget::signalAddToPrint,
		this, &ScanStructWidget::slotLargerTiffAddToPrint);
	connect(ui->LargerTiffWidget, &LargerTiffOperaWidget::signalRemoveFromPrint,
		this, &ScanStructWidget::slotLargerTiffRemoveFromPrint);
	connect(ui->LargerTiffWidget, &LargerTiffOperaWidget::signalClearAllPrint,
		this, &ScanStructWidget::slotLargerTiffClearAllPrint);
	connect(ui->LargerTiffWidget, &LargerTiffOperaWidget::signalDenoising,
		this, &ScanStructWidget::slotLargerTiffDenoising);
	connect(ui->LargerTiffWidget, &LargerTiffOperaWidget::signalSelectBoxChanged,
		this, [this](bool checked) {
			qDebug() << "Select box changed:" << checked;
			if (m_Index >= 0) {
				ShowImageAt(m_Index);
			}
		});
	connect(ui->LargerTiffWidget, &LargerTiffOperaWidget::signalOptimize,this, &ScanStructWidget::slotLargerTiffOptimize);
	connect(this, &ScanStructWidget::signalNeedEnfaceSmOverlay,this, &ScanStructWidget::drawEnfaceSmOverlay,Qt::QueuedConnection);

	m_lineSaveDebouncer = new QTimer(this);
	m_lineSaveDebouncer->setSingleShot(true);
	connect(m_lineSaveDebouncer, &QTimer::timeout,this, &ScanStructWidget::doSaveLinePositionsToIni);
}

ScanStructWidget::~ScanStructWidget()
{
	for (ImageLoaderThread* thread : m_loaderThreads)
	{
		thread->stopThread();
		thread->wait(1000);  // 等待最多1秒
		delete thread;
	}
	m_loaderThreads.clear();

	DestroyAverageCalculatorThreads();

	if (p_thread)
	{
		delete p_thread;
		p_thread = nullptr;
	}
	ClearEnfaceWidget();
	if (m_crossAxisBatchTimer) {
		m_crossAxisBatchTimer->stop();
		delete m_crossAxisBatchTimer;
		m_crossAxisBatchTimer = nullptr;
	}
	delete ui;

}

void ScanStructWidget::AddOriginDisplayTiffWidget()
{
	if (m_isRebuilding) return;
	m_isRebuilding = true;
	if (!EnsureEnfaceGenerated()) {
		ClearDisplayTiffWidget();
		emit signalNoDataAvailable();
		return;
	}
	QString path = m_Record.original_file_path + SelectImagePath(m_Record);

	m_sortedFileList.clear();
	int fileCount = GetSequentialTiffFiles(path);

	if (fileCount == 0)
	{
		ClearDisplayTiffWidget();
		emit signalNoDataAvailable();
		return;
	}

	if (!p_thread)
	{
		p_thread = new AddTiffWidgetThread;
	}
	m_mode = 0;
	p_thread->SetAddTiffPath(path);
	p_thread->SetTiffCount(fileCount);
	p_thread->start();
	/*if (fileCount != 0)
		WaitTimeDialogInstance->ShowWaitTimeDialog();*/

	// 
	//if (fileCount > 0 && !m_sortedFileList.isEmpty())
	//{
	//	QString firstImagePath = path + "/" + m_sortedFileList.first();
	//	AddTiffPic(firstImagePath);
	//}
}

void ScanStructWidget::AddSnapDisplayTiffWidget()
{
	if (m_isRebuilding) return;
	m_isRebuilding = true;
	QString path = m_Record.original_file_path + "/snap";
	int fileCount = 0;
	QStringList nameList;
	QDirIterator it(m_Record.original_file_path + "/snap", QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);
	while (it.hasNext())
	{
		it.next();
		nameList.push_back(it.fileName());
		fileCount++;
	}
	if (!p_thread)
	{
		p_thread = new AddTiffWidgetThread;
	}
	m_mode = 1;
	m_fileNameList = nameList;
	p_thread->SetAddTiffPath(path);
	p_thread->SetTiffCount(fileCount);
	p_thread->start();
	//if (fileCount != 0)
		//WaitTimeDialogInstance->ShowWaitTimeDialog();

	// 模式下也加载第一张大图，避免切换回来大图空白
	//if (fileCount > 0 && !m_fileNameList.isEmpty())
	//{
	//	QString firstImagePath = path + "/" + m_fileNameList.first();
	//	AddTiffPic(firstImagePath);
	//}
}

void ScanStructWidget::AddTiffPic(const QString& filepath)
{
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (itemPtr != nullptr) {
		m_ExamItem = *itemPtr;
	}
	// 根据模式选择加载方式
	if (m_isAveragingMode)
	{
		int processedIndex = 0;

		if (filepath.contains("averaged_", Qt::CaseInsensitive)) // 忽略大小写判断包含关系
		{
			QFileInfo fileInfo(filepath);
			QString fileName = fileInfo.fileName();
			QString nameWithoutSuffix = fileName.left(fileName.length() - fileInfo.suffix().length() - 1);

			// 使用正则表达式，直接提取"averaged_"后的第一个整数
			QRegularExpression regex(R"(averaged_(\d+))"); 			// 匹配averaged_后接一个或多个数字
			QRegularExpressionMatch match = regex.match(nameWithoutSuffix);
			if (match.hasMatch())
			{
				bool ok;
				int index = match.captured(1).toInt(&ok); 			// captured(1)是匹配的数字部分，ok标记是否转换成功
				if (ok)
				{
					processedIndex = index;
				}
				// 转换失败则保持processedIndex为0
			}
		}

		// 平均模式：获取processedIndex的平均图像
		m_Index = processedIndex;  // processedIndex
		QPixmap displayPixmap = GetDenoisedImageByIndex(processedIndex);
		if (displayPixmap.isNull())
		{
			displayPixmap = GetAverageImageByIndex(processedIndex);
		}
		if (!displayPixmap.isNull())
		{
			m_LargeTiffPath = QString("averaged_%1_%2").arg(processedIndex).arg(m_averageWindowSize);
			ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
			ui->LargerTiffWidget->LoadPixmap(displayPixmap);
			is_first = true;
			UpdateLargerTiffColorsByIndex(processedIndex);
			// 层线数据处理：平均模式下，使用中心图像的层线数据
			if (m_FlagLargeLayerLine)
			{
				// 计算当前平均图像对应的中心原始索引
				QList<int> originalindices = CalculateOriginalIndices(processedIndex);
				if (!originalindices.isEmpty())
				{
					int centerIndex = originalindices.size() / 2;  // 例如窗口=10，中心索引=5
					int centerOriginalIndex = originalindices[centerIndex];

					auto layerData = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
					if (!layerData.empty() && centerOriginalIndex < layerData.size() && centerOriginalIndex >= 0)
					{
						auto data = layerData[centerOriginalIndex];
						std::vector<int> Thickness;
						//最上面层
						auto ILM = data[ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()];
						//最下面层
						auto BM = data[ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()];

						for (int i = 0; i < ILM.size(); i++)
						{
							// 最上层和最下层的距离  单位um
							auto Distance = std::abs(BM[i] - ILM[i]) * 0.0033 * 1000;
							Thickness.push_back(Distance);
						}

						ui->AxesDisplayWidget->SetThicknessVec(Thickness);
						ui->AxesDisplayWidget->DrawCustomTrendGraph();
						ui->AxesDisplayWidget->SetAllThicknessVec(data);

						ui->LargerTiffWidget->SetLayerLine(data);
					}
				}
			}
			SyncRadiationLineByImageIndex(m_Index);
		}
	}
	else
	{
		// 原始模式：使用原有逻辑
		m_LargeTiffPath = filepath;
		ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
		ui->LargerTiffWidget->LoadTiff(filepath);
		is_first = true;

		QFileInfo fileInfo(filepath);
		QString baseName = fileInfo.completeBaseName();
		bool ok;
		int index = baseName.toInt(&ok);
		if (ok)
		{
			m_Index = index;
			UpdateLargerTiffColorsByIndex(index);
			mapImageIndexToEnfaceY(m_Index);

			if (m_FlagLargeLayerLine)
			{
				auto layerData = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
				if (!layerData.empty() && index < layerData.size() && index >= 0)
				{
					auto data = layerData[index];
					std::vector<int> Thickness;
					//最上面层
					auto ILM = data[ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()];
					//最下面层
					auto BM = data[ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()];

					for (int i = 0; i < ILM.size(); i++)
					{
						// 最上层和最下层的距离  单位um
						auto Distance = std::abs(BM[i] - ILM[i]) * 0.0033 * 1000;
						Thickness.push_back(Distance);
					}

					ui->AxesDisplayWidget->SetThicknessVec(Thickness);
					ui->AxesDisplayWidget->DrawCustomTrendGraph();
					ui->AxesDisplayWidget->SetAllThicknessVec(data);

					ui->LargerTiffWidget->SetLayerLine(data);
				}
			}
		}
		else
		{
			qWarning() << "AddTiffPic: invalid filename format, cannot extract index:" << filepath;
			m_Index = 0;   // 防止后续越界
		}
		updateUnifiedVerticalLinePosition();
		SyncRadiationLineByImageIndex(m_Index);
	}
	if (m_ExamItem.mode == "grid" || m_ExamItem.name.contains(tr("栅格"))) {
		SyncGridRasterByImageIndex(m_Index);
	}
	ScrollToThumbnail(m_Index);
}

std::vector<int> ScanStructWidget::GetCheckBoxIndex()
{
	std::vector<int> indexVec;

	auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
	for (auto widget : widgetlist)
	{
		if (widget->GetCheckBoxStatusIndex() != -1)
		{
			indexVec.push_back(widget->GetCheckBoxStatusIndex()); 
		}
	}

	return indexVec;
}

void ScanStructWidget::ClearDisplayTiffWidget()
{
	m_isRebuilding = false;
	// ===== 防止清理过程中 LargerTiffWidget 的信号触发连锁反应 =====
	if (ui->LargerTiffWidget) {
		ui->LargerTiffWidget->blockSignals(true);
	}
	if (m_largerTiffWidgetX) {
		m_largerTiffWidgetX->blockSignals(true);
	}
	if (m_largerTiffWidgetY) {
		m_largerTiffWidgetY->blockSignals(true);
	}
	// ================================================================
	if (m_crossDualAxisInitPending) {
		m_crossDualAxisInitPending = false;
		//WaitTimeDialogInstance->CloseWaitTimeDialog();
	}
	m_checkedFileDatas.clear();
	// 1) 停止十字双轴分批定时器
	if (m_crossAxisBatchTimer && m_crossAxisBatchTimer->isActive())
		m_crossAxisBatchTimer->stop();
	m_crossAxisBatchIndex = 0;
	m_crossXWidgets.clear();
	m_crossYWidgets.clear();

	// 2) 清空十字双轴缓存
	{
		QMutexLocker locker(&m_crossAxisCacheMutex);
		m_crossAxisImageCache.clear();
	}
	//return;
	for (ImageLoaderThread* thread : m_loaderThreads)
	{
		if (thread)
		{
			thread->clearTasks();
		}
	}

	// 停止定时器
	if (m_timer && m_timer->isActive())
	{
		m_timer->stop();
	}
	// 清理enface图
	ClearEnfaceWidget();

	// 删除所有控件
	auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
	for (auto widget : widgetlist)
	{
		if (widget)
		{
			widget->clear();
			ui->gridLayout->removeWidget(widget);
			widget->setParent(nullptr);
		}
	}
	for (auto widget : widgetlist)
	{
		if (widget)
		{
			delete widget;
		}
	}

	int lastRow = ui->gridLayout->rowCount() - 1;
	QLayoutItem* item = ui->gridLayout->itemAtPosition(lastRow, 0);
	if (item && item->spacerItem())
	{
		ui->gridLayout->removeItem(item);
		delete item;
	}

	ui->LargerTiffWidget->RemoveTiff();

	ClearScanStructAxes();

	// 重置状态：清空 tiffWidgetArray 数组并重置 m_maxPic
	for (int i = 0; i < 2000; ++i)
	{
		tiffWidgetArray[i] = nullptr;
	}
	m_maxPic = 0;
	m_curPicIndex = 0;
	m_currentEnfacePath.clear();


	// 清理平均图像计算线程的任务队列
	for (AverageImageCalculatorThread* thred : m_averageCalculatorThreads)
	{
		if (thred)
		{
			thred->clearTasks();
		}
	}

	// 清理平均图像缓存
	ClearAveragedImageCache();
	ClearDenoisedImageCache();  // 清空去噪图像缓存

	// 平均模式下相关状态重置
	m_isAveragingMode = false;
	m_averageWindowSize = 8;
	m_originalImageCount = 0;
	m_processedImageCount = 0;
	m_imageGroups.clear();
	m_groupCount = 0;
	m_imagesPerGroup = 0;

	if (m_averageCalculatorThreadCount > 0)
	{
		DestroyAverageCalculatorThreads();
	}

	if (ui->AxesDisplayWidget)
	{
		ui->AxesDisplayWidget->ResetAverageWindowSize();
	}
	if (m_largerTiffWidgetX)
		m_largerTiffWidgetX->RemoveTiff();
	if (m_largerTiffWidgetY)
		m_largerTiffWidgetY->RemoveTiff();

	if (ui->LargerTiffWidget)           ui->LargerTiffWidget->setVisible(true);
	if (ui->AxesDisplayWidget)          ui->AxesDisplayWidget->setVisible(true);
	if (m_crossDualAxisContainer)       m_crossDualAxisContainer->setVisible(false);
	if (m_crossBottomPanel)             m_crossBottomPanel->setVisible(false);
	if (m_largerTiffWidgetX)            m_largerTiffWidgetX->setVisible(false);
	if (m_largerTiffWidgetY)            m_largerTiffWidgetY->setVisible(false);

	QVBoxLayout* layout = ui->MultipleTiffWidget->findChild<QVBoxLayout*>("verticalLayout_2");
	if (layout) {
		for (int i = layout->count() - 1; i >= 0; --i) {
			QLayoutItem* item = layout->itemAt(i);
			if (item && item->widget() && item->widget()->objectName() == "XYFormWidget") {
				QWidget* oldWidget = item->widget();
				layout->removeWidget(oldWidget);
				oldWidget->deleteLater();   
			}
		}
	}

	m_unifiedLinePosInitialized = false;
	m_isCrossDualAxisMode = false;
	m_crossDualAxisAutoSwitched = false;
	m_crossDualAxisHorizontal = false;
	m_lastSelectedThumbnailIndex = -1;
	// 最后恢复信号
	if (ui->LargerTiffWidget) {
		ui->LargerTiffWidget->blockSignals(false);
	}
	if (m_largerTiffWidgetX) {
		m_largerTiffWidgetX->blockSignals(false);
	}
	if (m_largerTiffWidgetY) {
		m_largerTiffWidgetY->blockSignals(false);
	}
}

void ScanStructWidget::AddScanStructAxes()
{
	ClearScanStructAxes();
	//宽度需乘以一个像素比例值  todo
	auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (item)
	{
		auto Length = item->length_a;
		auto xM = Length / 20;
		//ui->AxesDisplayWidget->SetAxesInfomation(1240, 280, 40, 10, 5, 62, 35, 1, 5);
		ui->AxesDisplayWidget->SetAxesInfomation(1240, 280, 40, 10, 5, 62, 35, xM, 100);
		if (Length != 0)
		{
			ui->AxesDisplayWidget->AddCustomAxes();
		}
	}
}

void ScanStructWidget::AddCompactScanStructAxes()
{
	ClearScanStructAxes();

	const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (!item) return;

	auto length = item->length_a;
	if (length == 0) return;

	auto xM = length / 8.0;

	ui->AxesDisplayWidget->SetAxesInfomation(400, 320, 60, 80, 5, 50, 40, xM, 100);
	ui->AxesDisplayWidget->AddCustomAxes();
}

void ScanStructWidget::ClearScanStructAxes()
{
	ui->AxesDisplayWidget->ClearCustomAxes();
}

void ScanStructWidget::SetPatientInfo(const ExamReport& report, const ExamRecord& record)
{
	if (m_Record.original_file_path != record.original_file_path)
	{
		if (m_timer && m_timer->isActive())
		{
			m_timer->stop();
		}

		for (AverageImageCalculatorThread * thred : m_averageCalculatorThreads)
		{
			if (thred)
			{
				thred->clearTasks();
			}
		}

		auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
		for (auto widget : widgetlist)
		{
			if (widget)
			{
				widget->clear();
			}
		}

		// 清理平均图像缓存
		ClearAveragedImageCache();
		m_checkedFileDatas.clear();

		// 平均模式下相关状态重置
		m_isAveragingMode = false;
		m_averageWindowSize = 8;
		m_originalImageCount = 0;
		m_processedImageCount = 0;
		m_imageGroups.clear();
		m_groupCount = 0;
		m_imagesPerGroup = 0;

		m_curPicIndex = 0;
		
		m_crossDualAxisAutoSwitched = false;
		m_unifiedLinePosInitialized = false;

		if (ui->AxesDisplayWidget)
		{
			ui->AxesDisplayWidget->ResetAverageWindowSize();
		}
	}
	m_Report = report;
	m_Record = record;
	ui->LargerTiffWidget->SetRecord(m_Record);
}

void ScanStructWidget::SetLargerTiffScaleType(int type)
{
	m_type = type;
	//if (m_isCrossDualAxisMode) return;
	if (m_isCrossDualAxisMode) {
		if (m_largerTiffWidgetX) {
			m_largerTiffWidgetX->SetTiffShowType(type, m_Record);
			m_largerTiffWidgetX->UpdateVerticalLinePosition();
		}		
		if (m_largerTiffWidgetY) {
			m_largerTiffWidgetY->SetTiffShowType(type, m_Record);
			m_largerTiffWidgetY->UpdateVerticalLinePosition();
		}
			m_largerTiffWidgetY->SetTiffShowType(type, m_Record);
		// 同步竖线位置（可选，若无竖线同步需求可省略）
		if (m_enfaceLabelVerticalLine && m_largerTiffWidgetX) {
			auto* lineX = m_largerTiffWidgetX->getVerticalLineWidget();
			if (lineX) {
				int xEnface = m_enfaceLabelVerticalLine->getLineX();
				int xLarger = mapEnfaceXToLargerTiffX(xEnface);
				lineX->setLineX(xLarger);
				lineX->update();
			}
		}
		if (m_enfaceLabelHorizontalLine && m_largerTiffWidgetY) {
			auto* lineY = m_largerTiffWidgetY->getVerticalLineWidget();
			if (lineY) {
				int yEnface = m_enfaceLabelHorizontalLine->getLineY();
				int xLarger = mapEnfaceYToLargerTiffX(yEnface);
				lineY->setLineX(xLarger);
				lineY->update();
			}
		}
		return;
	}
	if (ui->LargerTiffWidget)
	{
		ui->LargerTiffWidget->SetTiffShowType(type, m_Record, m_LargeTiffPath);

		// 重新连接信号并同步位置
		ensureVerticalLineConnections();

		// 同步位置
		if (m_LargerTiffOperaWidgetVerticalLine && m_LargerTiffOperaWidgetVerticalLine->isVisible())
		{
			int currentX = m_LargerTiffOperaWidgetVerticalLine->getLineX();
			int xEnface = mapLargerTiffXToEnfaceX(currentX);

			if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
			{
				m_isUpdatingVerticalLine = true;
				m_enfaceLabelVerticalLine->setLineX(xEnface);
				m_isUpdatingVerticalLine = false;
			}
		}
		QTimer::singleShot(0, this, &ScanStructWidget::updateUnifiedVerticalLinePosition);
	}
}

void ScanStructWidget::SetLargerLayerLine(std::vector<std::vector<std::vector<int>>> layerLine)
{
	//绘制分层线
#if USE_MOCK
	layerLine.clear();
	layerLine = m_MockLayerData;
	ui->LargerTiffWidget->SetLayerLine(m_MockLayerData[m_Index]);
#else	
	if (layerLine.size() == 0)
		return;
	// 防止 m_Index 越界
	if (m_Index < 0 || m_Index >= (int)layerLine.size())
		return;
	ui->LargerTiffWidget->SetLayerLine(layerLine[m_Index]);
	if (m_isCrossDualAxisMode)
	{
		// ---------- X 列 ----------
		if (m_largerTiffWidgetX)
		{
			int xLayerIdx = m_Index;
			if (m_isAveragingMode && m_imagesPerGroup > 0)
			{
				int processedPerGroup = m_imagesPerGroup - m_averageWindowSize + 1;
				if (processedPerGroup > 0)
				{
					int groupIndex = m_Index / processedPerGroup;
					int offsetInGroup = m_Index % processedPerGroup;
					int originalStart = groupIndex * m_imagesPerGroup + offsetInGroup;
					xLayerIdx = originalStart + m_averageWindowSize / 2;
				}
			}
			if (xLayerIdx >= 0 && xLayerIdx < (int)layerLine.size())
				m_largerTiffWidgetX->SetLayerLine(layerLine[xLayerIdx]);
		}

		// ---------- Y 列 ----------
		if (m_largerTiffWidgetY)
		{
			int yLayerIdx = m_Index;
			if (m_isAveragingMode && m_imagesPerGroup > 0)
			{
				int processedPerGroup = m_imagesPerGroup - m_averageWindowSize + 1;
				if (processedPerGroup > 0)
				{
					int xRawCount = GetXColumnImageCount();
					int groupIndex = m_Index / processedPerGroup;
					int offsetInGroup = m_Index % processedPerGroup;
					int originalStart = xRawCount + groupIndex * m_imagesPerGroup + offsetInGroup;
					yLayerIdx = originalStart + m_averageWindowSize / 2;
				}
			}
			else
			{
				// 非平均模式：Y 列原始索引 = X 列总数 + 当前行号
				int xRawCount = GetXColumnImageCount();
				yLayerIdx = xRawCount + m_Index;
			}
			if (yLayerIdx >= 0 && yLayerIdx < (int)layerLine.size())
				m_largerTiffWidgetY->SetLayerLine(layerLine[yLayerIdx]);
		}
	}
#endif

	//绘制厚度趋势图
	std::vector<int> Thickness;
	//最上面层
	auto ILM = layerLine[m_Index][ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()];
	//最下面层
	auto BM = layerLine[m_Index][ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()];

	int size = ILM.size();

	for (int i = 0;i < size; i++)
	{
		// 最上层和最下层的距离  单位um
		auto Distance = std::abs(BM[i] - ILM[i]) * 0.0033 * 1000;
		Thickness.push_back(Distance);
	}
	
	ui->AxesDisplayWidget->SetThicknessVec(Thickness);
	ui->AxesDisplayWidget->DrawCustomTrendGraph();
	ui->AxesDisplayWidget->SetAllThicknessVec(layerLine[m_Index]);
}

QString ScanStructWidget::GetLargeTiffPath()
{
	return m_LargeTiffPath;
}

QString ScanStructWidget::GetCurrentImagePathForMeasurement()
{
	if (m_isAveragingMode && m_Index >= 0 && m_Index < m_processedImageCount)
	{
		// 平均模式：获取当前平均图像并保存为临时文件
		QPixmap averagedPixmap = GetAverageImageByIndex(m_Index);
		if (!averagedPixmap.isNull())
		{
			// 创建临时文件路径
			QString tempDir = QDir::tempPath();
			QString tempFilePath = tempDir + "/averaged_temp_" + QString::number(m_Index) + "_" + QString::number(m_averageWindowSize) + ".tiff";

			// 先删除已存在的临时文件（如果存在）
			if (QFile::exists(tempFilePath))
			{
				QFile::remove(tempFilePath);
			}

			// 转换为QImage并确保是灰度格式
			QImage image = averagedPixmap.toImage();

			// 转换为8位灰度格式，与原始TIFF格式一致
			if (image.format() != QImage::Format_Grayscale8)
			{
				image = image.convertToFormat(QImage::Format_Grayscale8);
			}

			// 使用TIFF库直接写入，确保格式正确
			TIFF* tiff = TIFFOpen(tempFilePath.toStdString().c_str(), "w");
			if (!tiff)
			{
				qWarning() << "Failed to open TIFF file for writing:" << tempFilePath;
				return QString();
			}

			int width = image.width();
			int height = image.height();

			// 设置TIFF标签，与原始TIFF格式一致
			TIFFSetField(tiff, TIFFTAG_IMAGEWIDTH, width);
			TIFFSetField(tiff, TIFFTAG_IMAGELENGTH, height);
			TIFFSetField(tiff, TIFFTAG_BITSPERSAMPLE, 8);
			TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);  // 单通道灰度
			TIFFSetField(tiff, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_MINISBLACK);  // 灰度图像
			TIFFSetField(tiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
			TIFFSetField(tiff, TIFFTAG_COMPRESSION, COMPRESSION_NONE);  // 无压缩
			TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);

			// 设置行数每strip，使用整个图像作为一个strip
			TIFFSetField(tiff, TIFFTAG_ROWSPERSTRIP, height);

			// 写入图像数据
			// 由于图像已经是灰度格式，直接写入scanLine数据
			for (int y = 0; y < height; y++)
			{
				const uchar* line = image.constScanLine(y);
				if (TIFFWriteScanline(tiff, (tdata_t)line, y, 0) == -1)
				{
					TIFFClose(tiff);
					QFile::remove(tempFilePath);
					qWarning() << "Failed to write scanline" << y << "to TIFF file";
					return QString();
				}
			}

			TIFFClose(tiff);

			// 验证文件是否成功创建
			QFileInfo fileInfo(tempFilePath);
			if (fileInfo.exists() && fileInfo.size() > 0)
			{
				// 验证TIFF文件是否可以正常打开
				TIFF* testTiff = TIFFOpen(tempFilePath.toStdString().c_str(), "r");
				if (testTiff)
				{
					uint32 testWidth = 0, testHeight = 0;
					TIFFGetField(testTiff, TIFFTAG_IMAGEWIDTH, &testWidth);
					TIFFGetField(testTiff, TIFFTAG_IMAGELENGTH, &testHeight);
					TIFFClose(testTiff);

					if (testWidth == width && testHeight == height)
					{
						return tempFilePath;
					}
					else
					{
						qWarning() << "TIFF file verification failed: size mismatch";
						QFile::remove(tempFilePath);
						return QString();
					}
				}
				else
				{
					qWarning() << "TIFF file verification failed: cannot reopen";
					QFile::remove(tempFilePath);
					return QString();
				}
			}
			else
			{
				qWarning() << "Failed to create TIFF file or file is empty:" << tempFilePath;
				return QString();
			}
		}
		return QString();  // pixmap为空
	}
	else
	{
		// 非平均模式：返回原始路径
		return m_LargeTiffPath;
	}
}

void ScanStructWidget::SetLargeLayerLineFlag(bool isShow)
{
	m_FlagLargeLayerLine = isShow;
}

void ScanStructWidget::ClearLayerTrendGraph()
{
	ui->AxesDisplayWidget->ClearTrendGraph();
	ui->LargerTiffWidget->ClearLayerLine();
	if (m_largerTiffWidgetX) m_largerTiffWidgetX->ClearLayerLine();
	if (m_largerTiffWidgetY) m_largerTiffWidgetY->ClearLayerLine();
}

void ScanStructWidget::ClearEnfaceWidget()
{
	
	if (m_ScanLine) {
		delete m_ScanLine;
		m_ScanLine = nullptr;
	}
	if (m_radiation) {
		delete m_radiation;
		m_radiation = nullptr;
	}
	if (m_raster) {
		delete m_raster;
		m_raster = nullptr;
	}
	if (m_enfaceSmOverlay) {
		delete m_enfaceSmOverlay;
		m_enfaceSmOverlay = nullptr;
	}
	if (m_enfaceLabelVerticalLineY) {
		delete m_enfaceLabelVerticalLineY;
		m_enfaceLabelVerticalLineY = nullptr;

	}
	if (m_enfaceLabelHorizontalLineX) {
		delete m_enfaceLabelHorizontalLineX;
		m_enfaceLabelHorizontalLineX = nullptr;
	}
	if (m_enfaceLabelVerticalLine)
	{
		delete m_enfaceLabelVerticalLine;
		m_enfaceLabelVerticalLine = nullptr;
	}

	if (m_enfaceLabelHorizontalLine)  // 添加横线清理
	{
		delete m_enfaceLabelHorizontalLine;
		m_enfaceLabelHorizontalLine = nullptr;
	}

	if (m_EnfaceLabel)
	{
		delete m_EnfaceLabel;
		m_EnfaceLabel = nullptr;
	}

	//if (m_EnfaceLabel)
	//{
	//	QVBoxLayout* parentLayout = ui->MultipleTiffWidget->findChild<QVBoxLayout*>("verticalLayout_2");
	//	if (parentLayout)
	//	{
	//		parentLayout->removeWidget(m_EnfaceLabel);
	//	}

	//	QList<QWidget*> childWidgets = m_EnfaceLabel->findChildren<QWidget*>();
	//	foreach(QWidget * child, childWidgets)
	//	{
	//		if (child)
	//		{
	//			delete child;
	//			child = nullptr;
	//		}
	//	}

	//	delete m_EnfaceLabel;
	//	m_EnfaceLabel = nullptr;
	//}

	//ui->gridLayout->setEnabled(true);

	
	/*QVBoxLayout* parentLayout = ui->MultipleTiffWidget->findChild<QVBoxLayout*>("verticalLayout_2");
	if (parentLayout && !parentLayout->contains(ui->TiffWidgetArea))
	{
		parentLayout->addWidget(ui->TiffWidgetArea);
	}*/
}

int ScanStructWidget::GetSequentialTiffFiles(const QString& dirPath)
{
	/* 没有负数图像
	QDir dir(dirPath);
	QStringList filters;
	filters << "*.tiff" << "*.tif";
	QStringList fileList = dir.entryList(filters, QDir::Files, QDir::Name); // 按名称排序

	if (fileList.isEmpty())
	{
		return 0;
	}

	QRegularExpression re("(\\d+)\\.tiff?$", QRegularExpression::CaseInsensitiveOption);
	QList<int> numbers;
	bool allNumeric = true;

	for (const QString& fileName : fileList)
	{
		QRegularExpressionMatch match = re.match(fileName);
		if (match.hasMatch()) 
		{
			numbers.append(match.captured(1).toInt());
		}
		else 
		{
			allNumeric = false;
			break;
		}
	}

	if (!allNumeric || numbers.isEmpty()) 
	{
		return 0;
	}

	int consecutiveCount = 0; 
	for (int i = 0; i < numbers.size(); ++i) 
	{
		if (numbers[i] != numbers[i - 1] + 1 && i!=0) 
		{
			break;
		}
		consecutiveCount++;
	}

	return consecutiveCount;
	*/
	
	//有负数图像
	QDir dir(dirPath);
	QStringList filters;
	filters << "*.tiff" << "*.tif";
	QStringList fileList = dir.entryList(filters, QDir::Files, QDir::NoSort);

	if (fileList.isEmpty())
	{
		return 0;
	}

	// 分离负数和非负数文件
	QStringList negativeFiles;
	QStringList nonNegativeFiles;

	// 更灵活的正则表达式，匹配各种可能的负数格式
	QRegularExpression re("^(-?\\d+)\\.(tiff|tif)$", QRegularExpression::CaseInsensitiveOption);

	for (const QString& fileName : fileList)
	{
		QRegularExpressionMatch match = re.match(fileName);
		if (match.hasMatch())
		{
			QString fullNumber = match.captured(1);

			// 检查是否为负数
			if (fullNumber.startsWith("-"))
			{
				negativeFiles.append(fileName);
			}
			else
			{
				nonNegativeFiles.append(fileName);
			}
		}
	}

	// 对负数文件按数值从小到大排序（考虑负数）
	std::sort(negativeFiles.begin(), negativeFiles.end(), [](const QString& a, const QString& b) {
		QRegularExpression re("^(-?\\d+)\\.tiff?$");
		int aNum = re.match(a).captured(1).toInt();
		int bNum = re.match(b).captured(1).toInt();
		return aNum < bNum;
		});

	// 对非负数文件按数值从小到大排序
	std::sort(nonNegativeFiles.begin(), nonNegativeFiles.end(), [](const QString& a, const QString& b) {
		QRegularExpression re("^(\\d+)\\.(tiff|tif)$");
		int aNum = re.match(a).captured(1).toInt();
		int bNum = re.match(b).captured(1).toInt();
		return aNum < bNum;
		});

	// 合并列表：负数在前，非负数在后
	m_sortedFileList = negativeFiles + nonNegativeFiles;

	return m_sortedFileList.size();
}

int ScanStructWidget::CurrentIsDenois(const ExamRecord record) const
{
	// 获取基础路径
	QString basePath = record.original_file_path;

	QDir originalDir(basePath + "/original");
	QDir calibrat3DDir(basePath + "/calibrat3D");
	QDir denoisedDir(basePath + "/denoising");
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << record.mode_id;
		return false;
	}
	ExamItem itemImage = *itemPtr;
	if (itemImage.mode == "3D" && itemImage.bscan_repeat == 3) // OCTA
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取两个目录下的TIFF文件数量
			int calibrat3DCount = calibrat3DDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3; // /denoising
			}
			if (originalDir.exists() && calibrat3DDir.exists())
			{
				if (originalCount == calibrat3DCount && calibrat3DCount != 0)
				{
					return 2; // /calibrat
				}
			}
			return 0; // /original
		}
	}
	else if ((itemImage.mode == "3D" && itemImage.bscan_repeat == 1) || itemImage.mode != "3D" || itemImage.name.contains(tr("栅格"))) // 非OCTA
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取两个目录下的TIFF文件数量
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3; // /denoising
			}
		}

		return 0; // /original
	}
	else
	{
		return 0; // /original
	}
}

QString ScanStructWidget::SelectImagePath(ExamRecord record) const
{
	QString basePath = "";
	if (CurrentIsDenois(record) == 0)
	{
		basePath = "/original";
	}
	else if (CurrentIsDenois(record) == 1)
	{
		basePath = "/calibratDenoised3D";
	}
	else if (CurrentIsDenois(record) == 2)
	{
		basePath = "/calibrat3D";
	}
	else if (CurrentIsDenois(record) == 3)
	{
		basePath = "/denoising";
	}
	return basePath;
}



void ScanStructWidget::InitMockData()
{
	const std::vector<std::pair<int, int>> layer_ranges = {
	{511, 515},  {516, 520},  {521, 525}, {526, 530},  
	{531, 535}, {536, 540}};

	std::vector<std::vector<std::vector<int>>> layerLine(800,std::vector<std::vector<int>>(6,std::vector<int>(800)));

	// 随机数生成器
	std::random_device rd;
	std::mt19937 gen(rd());

	for (int i = 0; i < 800; ++i)
	{
		for (int j = 0; j < 6; ++j)
		{
			int min_val = layer_ranges[j].first;
			int max_val = layer_ranges[j].second;

			std::uniform_int_distribution<> dis(min_val, max_val);
			for (int pt = 0; pt < 800; ++pt) {
				layerLine[i][j][pt] = dis(gen);
			}
		}
	}

	m_MockLayerData.clear();
	m_MockLayerData = layerLine;

}

void ScanStructWidget::slotTiffPMClicked(const int& index)
{
	/* 无负数图像
	m_Index = index;

	QString path = m_Record.original_file_path;
	if (m_mode == 0)
	{
		auto basepath = CurrentIsDenois(m_Record) ? "/denoising" : "/original";
		path = path + basepath + "/" + QString("%1.tiff").arg(index, 4, 10, QLatin1Char('0'));
	}
	else if (m_mode == 1)
	{
		QDir dir(path + "/snap");
		QStringList files = dir.entryList(QDir::Files | QDir::NoDotAndDotDot);

		path = path + "/snap" + "/" + files.at(index);
	}

	ui->LargerTiffWidget->LoadTiff(path);

	m_LargeTiffPath = path;
	*/

	// 有负数图像
	m_Index = index;
	UpdateLargerTiffColorsByIndex(index);
	SyncRadiationLineByImageIndex(index);
	QString path = m_Record.original_file_path;

	if (m_isAveragingMode)
	{
		QPixmap averagedPixmap = GetAverageImageByIndex(index);
		if (!averagedPixmap.isNull())
		{
			ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
			ui->LargerTiffWidget->LoadPixmap(averagedPixmap);
			is_first = true;
			m_LargeTiffPath = QString("averaged_%1_%2").arg(index).arg(m_averageWindowSize);
		}
	}
	else
	{
		if (m_mode == 0)
		{
			// 使用排序后的文件列表
			if (index < m_sortedFileList.size())
			{
				path = path + SelectImagePath(m_Record) + "/" + m_sortedFileList[index];
			}
			else
			{
				// 错误处理
				return;
			}
		}
		else if (m_mode == 1)
		{
			QDir dir(path + "/snap");
			QStringList files = dir.entryList(QDir::Files | QDir::NoDotAndDotDot);
			if (index<files.size()) {
				path = path + "/snap" + "/" + files.at(index);
			}
			else {
				return;
			}
		}
		ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
		ui->LargerTiffWidget->LoadTiff(path);
		is_first = true;
		m_LargeTiffPath = path;
	}

	//// 重新获取并连接 m_LargerTiffOperaWidgetVerticalLine 的信号
	//// 断开之前的连接（如果存在）
	//if (m_LargerTiffOperaWidgetVerticalLine)
	//{
	//	disconnect(m_LargerTiffOperaWidgetVerticalLine, nullptr, this, nullptr);
	//}

	//// 重新获取竖线控件指针
	//m_LargerTiffOperaWidgetVerticalLine = ui->LargerTiffWidget->getVerticalLineWidget();
	//if (m_LargerTiffOperaWidgetVerticalLine)
	//{
	//	// 连接信号
	//	connect(m_LargerTiffOperaWidgetVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
	//		this, &ScanStructWidget::slotLargerTiffVerticalLineXChanged);

	//	// 同步位置：将 m_LargerTiffOperaWidgetVerticalLine 的位置映射到 m_enfaceLabelVerticalLine
	//	if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
	//	{
	//		int currentX = m_LargerTiffOperaWidgetVerticalLine->getLineX();
	//		int xEnface = mapLargerTiffXToEnfaceX(currentX);

	//		m_isUpdatingVerticalLine = true;
	//		m_enfaceLabelVerticalLine->setLineX(xEnface);
	//		m_isUpdatingVerticalLine = false;
	//	}
	//}
	//设置当前index图片的厚度  现在默认ILM-BM
	if (m_FlagLargeLayerLine)
	{
#if USE_MOCK
		auto layerData = m_MockLayerData;
#else
		auto layerData = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
#endif
		if (layerData.empty())
			return;
		
		// 平均模式下，根据实际病例类型来获取正确的原始索引
		int originalIndexForLayer = index;
		if (m_isAveragingMode)
		{
			// 计算中心原始索引
			QList<int> originalIndices = CalculateOriginalIndices(index);
			if (!originalIndices.isEmpty())
			{
				int centerIndex = originalIndices.size() / 2;
				originalIndexForLayer = originalIndices[centerIndex];
			}
		}

		if (originalIndexForLayer >= 0 && originalIndexForLayer < layerData.size())
		{
			auto data = layerData[originalIndexForLayer];
			std::vector<int> Thickness;
			auto ILM = data[ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()];
			auto BM = data[ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()];

			for (int i = 0; i < ILM.size(); i++)
			{
				auto Distance = std::abs(BM[i] - ILM[i]) * 0.0033 * 1000;
				Thickness.push_back(Distance);
			}

			//绘制坐标厚度
			ui->AxesDisplayWidget->SetThicknessVec(Thickness);
			ui->AxesDisplayWidget->DrawCustomTrendGraph();
			ui->AxesDisplayWidget->SetAllThicknessVec(data);

			//绘制分层线
			ui->LargerTiffWidget->SetLayerLine(data);
		}
	}

	if (m_isAveragingMode)
	{
		int sliderMaxValue = m_processedImageCount > 0 ? m_processedImageCount - 1 : 0;
		emit signalUpdateSliderAndLabel(sliderMaxValue, index);
	}
	else
	{
		if (m_viewMode == "SingleEye") {
			emit signalSetSliderTiffIndex(index);
		}
	}
	
	mapImageIndexToEnfaceY(index);
	updateUnifiedVerticalLinePosition();
	if (m_ExamItem.mode == "grid" || m_ExamItem.name.contains(tr("栅格"))) {
		SyncGridRasterByImageIndex(index);
	}
	ScrollToThumbnail(index);

	if (!m_isInternalCall) {
		SaveLastIndexToIni();
	}
	// 向外部转发（供双眼模式使用）
	if (!m_isInternalCall) {
		emit signalThumbnailClicked(index);
	}
}

// 图片索引 → 同步高亮 raster 对应的线
void ScanStructWidget::SyncGridRasterByImageIndex(int imageIndex)
{
	if ((m_ExamItem.mode != "grid" && !m_ExamItem.name.contains(tr("栅格"))) || !m_raster || m_ExamItem.num_bscan <= 0 || m_maxPic <= 0) {
		return;
	}
	int imagesPerLine = m_maxPic / m_ExamItem.num_bscan;
	if (imagesPerLine <= 0)
		return;

	int lineIndex = imageIndex / imagesPerLine;
	int maxIndex = m_ExamItem.num_bscan - 1;
	lineIndex = qBound(0, lineIndex, maxIndex);

	m_raster->setSelectedLine(lineIndex);
}

// 点击 raster 某条线 → 切换到对应图片索引
void ScanStructWidget::slotRasterLineSelected(int lineIndex)
{
	if ((m_ExamItem.mode != "grid" && !m_ExamItem.name.contains(tr("栅格"))) || m_maxPic <= 0 || m_ExamItem.num_bscan <= 0) {
		return;
	}
	int imagesPerLine = m_maxPic / m_ExamItem.num_bscan;
	if (imagesPerLine <= 0)
		return;

	int targetIndex = lineIndex * imagesPerLine;
	targetIndex = qBound(0, targetIndex, m_maxPic - 1);

	if (targetIndex != m_Index) {
		slotTiffPMClicked(targetIndex);
	}
}

void ScanStructWidget::SetViewMode(const QString& mode)
{
	m_viewMode = mode;
}

void ScanStructWidget::PlayToIndex(int index)
{
	if (index < 0 || index >= m_maxPic) return;

	// 1. 显式更新索引
	m_Index = index;

	// 2. 加载大图
	QString path = GetImagePathByIndex(index);
	if (!path.isEmpty()) {
		AddTiffPic(path);
	}

	// 3. 手动同步所有 UI
	UpdateLargerTiffColorsByIndex(index);
	SyncRadiationLineByImageIndex(index);
	mapImageIndexToEnfaceY(index);
	updateUnifiedVerticalLinePosition();
	if (m_ExamItem.mode == "grid" || m_ExamItem.name.contains(tr("栅格"))) {
		SyncGridRasterByImageIndex(index);
	}
	ScrollToThumbnail(index);
}

QString ScanStructWidget::GetRecordIniPath() const
{
	return m_Record.original_file_path + "/record.ini";
}

void ScanStructWidget::finishCrossDualAxisInit()
{
	if (!m_crossDualAxisInitPending) return;
	m_crossDualAxisInitPending = false;

	if (m_enfaceLabelVerticalLine) {
		QTimer::singleShot(500, this, [this] {
		int x = m_enfaceLabelVerticalLine->getLineX();
		slotCrossEnfaceVerticalLineMoved(x);
		});
	}
	if (m_enfaceLabelHorizontalLine) {
		QTimer::singleShot(500, this, [this] {
		int y = m_enfaceLabelHorizontalLine->getLineY();
		slotCrossEnfaceHorizontalLineMovedForYLarge(y);
		});
	}

	WaitTimeDialogInstance->CloseWaitTimeDialog();
}

void ScanStructWidget::SaveLastIndexToIni()
{
	if (m_Record.original_file_path.isEmpty() || m_viewMode.isEmpty())
		return;

	QString iniPath = GetRecordIniPath();
	QSettings settings(iniPath, QSettings::IniFormat);
	settings.setValue(m_viewMode + "/LastIndex", m_Index);
	settings.sync();
}

void ScanStructWidget::SaveLinePositionsToIni()
{
	if (!m_lineSaveDebouncer)
		return;
	m_lineSaveDebouncer->stop();
	m_lineSaveDebouncer->start(1000);
}

double ScanStructWidget::GetUnifiedVerticalLineOffX()
{
	double offx = (double)((m_unifiedVerticalLine->getLineX() - 40)) / (double)ui->LargerTiffWidget->GetGraphicsViewWidth();
	return offx;
}

void ScanStructWidget::doSaveLinePositionsToIni()
{
	if (m_Record.original_file_path.isEmpty() || m_viewMode.isEmpty())
		return;

	QString iniPath = GetRecordIniPath();
	QSettings settings(iniPath, QSettings::IniFormat);

	if (m_unifiedVerticalLine) {
		settings.setValue(m_viewMode + "/LastLineX", m_unifiedVerticalLine->getLineX());
	}

	if (m_isCrossDualAxisMode) {
		if (m_enfaceLabelVerticalLine) {
			settings.setValue(m_viewMode + "/LastEnfaceLineX", m_enfaceLabelVerticalLine->getLineX());
		}
		if (m_enfaceLabelHorizontalLine) {
			settings.setValue(m_viewMode + "/LastEnfaceLineY", m_enfaceLabelHorizontalLine->getLineY());
		}
	}
	settings.sync();
}

int ScanStructWidget::LoadLastIndexFromIni()
{
	if (m_Record.original_file_path.isEmpty() || m_viewMode.isEmpty())
		return 0;

	QString iniPath = GetRecordIniPath();
	if (!QFile::exists(iniPath))
		return 0;

	QSettings settings(iniPath, QSettings::IniFormat);

	// 读取并恢复竖线位置
	if (m_unifiedVerticalLine && !m_isCrossDualAxisMode) {
		int savedLineX = settings.value(m_viewMode + "/LastLineX", m_unifiedVerticalLine->getLineX()).toInt();
		m_unifiedVerticalLine->setLineX(savedLineX);
		if(m_isUpdatingVerticalLine)
			m_isUpdatingVerticalLine = false;
		QTimer::singleShot(1000, this, [this] {
			int x = m_unifiedVerticalLine->getLineX();
			slotUnifiedVerticalLineXChanged(x);
			});
	}
	if (m_isCrossDualAxisMode) {
		if (m_enfaceLabelVerticalLine) {
			int savedX = settings.value(m_viewMode + "/LastEnfaceLineX", m_enfaceLabelVerticalLine->getLineX()).toInt();
			m_enfaceLabelVerticalLine->setLineX(savedX);
		}
		if (m_enfaceLabelHorizontalLine) {
			int savedY = settings.value(m_viewMode + "/LastEnfaceLineY", m_enfaceLabelHorizontalLine->getLineY()).toInt();
			m_enfaceLabelHorizontalLine->setLineY(savedY);
		}
	}
	return settings.value(m_viewMode + "/LastIndex", 0).toInt();
}

bool ScanStructWidget::eventFilter(QObject* watched, QEvent* event)
{
	// ===== 可拖动叠加图事件（优先处理，避免被其他逻辑拦截） =====
	if (watched == m_enfaceSmOverlay) {
		// ---------- 鼠标按下 ----------
		if (event->type() == QEvent::MouseButtonPress) {
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);

			if (mouseEvent->button() == Qt::LeftButton) {
				m_isDraggingOverlay = true;
				m_dragStartPos = mouseEvent->pos();
				m_enfaceSmOverlay->setCursor(Qt::ClosedHandCursor);
				m_enfaceSmOverlay->setFocus();               // 点击后获得焦点
				return true;
			}
			else if (mouseEvent->button() == Qt::RightButton) {
				QMenu menu(m_enfaceSmOverlay);
				QAction* finishAction = menu.addAction(tr("位置确认"));
				QAction* selected = menu.exec(mouseEvent->globalPosition().toPoint());

				if (selected == finishAction) {
					qDebug() << "[手动匹配结束] 叠加图偏移值 -> X:"
						<< m_overlayMoveOffsetX
						<< "px, Y:" << m_overlayMoveOffsetY << "px";
					LOG4CPLUS_INFO(g_octLogger, ("move->X offset:") << m_overlayMoveOffsetX * 400 / 218 << "  " << ("move->Y offset:")<< m_overlayMoveOffsetY * 400 / 218);
					m_Record.offset_x = m_overlayMoveOffsetX * 400 / 218 + m_currOffsetX;
					m_Record.offset_y = m_overlayMoveOffsetY * 400 / 218 + m_currOffsetY;
					LOG4CPLUS_INFO(g_octLogger, ("end X offset:") << m_Record.offset_x << "  " << ("end Y offset:") << m_Record.offset_y);
					if (ExamRecordManager::GetInstance()->updateRecord(m_Record)) {
						qCritical() << "重测更新检测记录成功";
					}
					int offX = m_Record.offset_x * 218 / 400;
					int offY = m_Record.offset_y * 218 / 400;
					if (m_Record.mode_id == 3) {
						const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(3);
						m_radiation = new Radiation(m_EnfaceLabel, (item->length_a / 2) * (CfgPara::GetInstance()->qlabel_Length / CfgPara::GetInstance()->basemap_Lenth) * 218 / 261, offX, offY, this);
						m_radiation->setLineCount(m_ExamItem.num_bscan);
						m_radiation->centerAtLabelCenter();
						m_radiation->show();
						connect(m_radiation, &Radiation::signalLineSelected,
							this, &ScanStructWidget::slotRadiationLineSelected);
					}
					else if (m_Record.mode_id == 1) {
						m_ScanLine->setOffset(offX, offY);
						m_ScanLine->update();
					}
					else if (m_ExamItem.exam_item_id == 4) {
						m_raster = new RasterWidget(m_EnfaceLabel, m_Record.offset_x * 218 / 400, m_Record.offset_y * 218 / 400, this);

						m_raster->setFrameSize(m_ExamItem.length_a, m_ExamItem.width_b);
						m_raster->setLineMode(m_ExamItem.num_bscan / 2, true, true);
						m_raster->show();
						connect(m_raster, &RasterWidget::signalLineSelected, this, &ScanStructWidget::slotRasterLineSelected);
					}
					else if (m_ExamItem.exam_item_id == 5) {
						m_raster = new RasterWidget(m_EnfaceLabel, m_Record.offset_x * 218 / 400, m_Record.offset_y * 218 / 400, this);

						m_raster->setFrameSize(m_ExamItem.length_a, m_ExamItem.width_b);
						m_raster->setLineMode(m_ExamItem.num_bscan, true, false);
						m_raster->show();
						connect(m_raster, &RasterWidget::signalLineSelected, this, &ScanStructWidget::slotRasterLineSelected);
					}

					if (m_enfaceSmOverlay) {
						m_enfaceSmOverlay->deleteLater();
						m_enfaceSmOverlay = nullptr;
					}
				}
				return true;
			}
		}
		// ---------- 键盘上下左右（小幅度移动） ----------
		else if (event->type() == QEvent::KeyPress) {
			QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
			int key = keyEvent->key();

			if (key != Qt::Key_Up && key != Qt::Key_Down &&
				key != Qt::Key_Left && key != Qt::Key_Right) {
				return false;   // 不拦截其他键
			}

			int step = 1;        // 每次移动 1 像素
			QPoint newPos = m_enfaceSmOverlay->pos();

			if (key == Qt::Key_Up)       newPos.setY(newPos.y() - step);
			else if (key == Qt::Key_Down) newPos.setY(newPos.y() + step);
			else if (key == Qt::Key_Left) newPos.setX(newPos.x() - step);
			else if (key == Qt::Key_Right)newPos.setX(newPos.x() + step);

			// 复用与鼠标拖动相同的边界限制逻辑
			QPixmap basePixmap = m_EnfaceLabel->pixmap();
			int baseW = basePixmap.width();
			int baseH = basePixmap.height();
			int labelW = m_EnfaceLabel->width();
			int labelH = m_EnfaceLabel->height();
			int offsetX = (labelW - baseW) / 2;
			int offsetY = (labelH - baseH) / 2;

			int minX = offsetX;
			int minY = offsetY;
			int maxX = offsetX + baseW - m_enfaceSmOverlay->width();
			int maxY = offsetY + baseH - m_enfaceSmOverlay->height();

			newPos.setX(qBound(minX, newPos.x(), qMax(minX, maxX)));
			newPos.setY(qBound(minY, newPos.y(), qMax(minY, maxY)));

			m_enfaceSmOverlay->move(newPos);

			// 同步更新偏移值
			m_overlayMoveOffsetX = newPos.x() - m_enfaceSmOverlayInitPos.x();
			m_overlayMoveOffsetY = newPos.y() - m_enfaceSmOverlayInitPos.y();
			qDebug() << "键盘微调 -> X:" << m_overlayMoveOffsetX
				<< "px, Y:" << m_overlayMoveOffsetY << "px";

			return true;   // 拦截，不再继续传递
		}
		// ---------- 鼠标移动 ----------
		else if (event->type() == QEvent::MouseMove) {
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (m_isDraggingOverlay && (mouseEvent->buttons() & Qt::LeftButton)) {
				QPoint delta = mouseEvent->pos() - m_dragStartPos;
				QPoint newPos = m_enfaceSmOverlay->pos() + delta;

				QPixmap basePixmap = m_EnfaceLabel->pixmap();
				int baseW = basePixmap.width();
				int baseH = basePixmap.height();
				int labelW = m_EnfaceLabel->width();
				int labelH = m_EnfaceLabel->height();
				int offsetX = (labelW - baseW) / 2;
				int offsetY = (labelH - baseH) / 2;

				int minX = offsetX;
				int minY = offsetY;
				int maxX = offsetX + baseW - m_enfaceSmOverlay->width();
				int maxY = offsetY + baseH - m_enfaceSmOverlay->height();

				newPos.setX(qBound(minX, newPos.x(), qMax(minX, maxX)));
				newPos.setY(qBound(minY, newPos.y(), qMax(minY, maxY)));

				m_enfaceSmOverlay->move(newPos);

				m_overlayMoveOffsetX = newPos.x() - m_enfaceSmOverlayInitPos.x();
				m_overlayMoveOffsetY = newPos.y() - m_enfaceSmOverlayInitPos.y();
				qDebug() << "移动的X：" << m_overlayMoveOffsetX << " " << "移动的Y：" << m_overlayMoveOffsetY;

				return true;
			}
		}
		// ---------- 鼠标释放 ----------
		else if (event->type() == QEvent::MouseButtonRelease) {
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (mouseEvent->button() == Qt::LeftButton) {
				m_isDraggingOverlay = false;
				m_enfaceSmOverlay->setCursor(Qt::OpenHandCursor);
				return true;
			}
		}
		return false;
	}
	if (watched == m_unifiedVerticalLine)
	{
		if (event->type() == QEvent::MouseButtonPress)
		{
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (mouseEvent->button() == Qt::RightButton)
			{
				if (ui->LargerTiffWidget) {
					if (!ui->LargerTiffWidget->HasDisplayImage()) {
						return true;
					}
				}
				QMenu menu(m_unifiedVerticalLine);
				menu.setStyleSheet(
					"QMenu {"
					"   background-color: #2b2b2b;"
					"   border: 1px solid #3d3d3d;"
					"   border-radius: 4px;"
					"   padding: 4px;"
					"   font-size: 13px;"
					"   color: #e0e0e0;"
					"}"
					"QMenu::item {"
					"   padding: 6px 24px 6px 12px;"
					"   background-color: transparent;"
					"   border-radius: 3px;"
					"}"
					"QMenu::item:selected {"
					"   background-color: #2d99a1;"
					"   color: #ffffff;"
					"}"
					"QMenu::item:hover {"
					"   background-color: #37b6bd;"
					"   color: #ffffff;"
					"}"
					"QMenu::item:disabled {"
					"   color: #666666;"
					"}"
					// 分隔线样式
					"QMenu::separator {"
					"   height: 1px;"
					"   background-color: #4a4a4a;"
					"   margin: 4px 8px;"
					"}"
					// 菜单选择框indicator - 使用自定义图片
					"QMenu::indicator {"
					"   width: 16px;"
					"   height: 16px;"
					"   margin-left: 2px;"
					"   image: url(:/logo/resource/CheckBoxUnChecked.png);"
					"}"
					"QMenu::indicator:checked {"
					"   width: 16px;"
					"   height: 16px;"
					"   image: url(:/logo/resource/CheckBoxChecked.png);"
					"}"
					// 非checkable item的左边距补偿，让文字对齐
					"QMenu::icon {"
					"   width: 16px;"
					"   height: 16px;"
					"   margin-left: 2px;"
					"}"
				);
				QAction* addAction = menu.addAction(tr("加入打印"));
				QAction* removeAction = menu.addAction(tr("移除打印"));
				QAction* clearPrintAction = menu.addAction(tr("清空当前打印"));
				QAction* denoisingAction = menu.addAction(tr("去噪"));
				menu.addSeparator();
				QAction* selectBoxAction = menu.addAction(tr("原图自适应"));
				selectBoxAction->setCheckable(true);
				// 同步 LargerTiffWidget 的选择框状态
				if (ui->LargerTiffWidget) {
					selectBoxAction->setChecked(ui->LargerTiffWidget->isSelectBoxChecked());
				}
				QAction* selected = menu.exec(mouseEvent->globalPosition().toPoint());
				if (selected == addAction) {
					slotLargerTiffAddToPrint();
				}
				else if (selected == removeAction) {
					slotLargerTiffRemoveFromPrint();
				}
				else if (selected == clearPrintAction) {
					slotLargerTiffClearAllPrint();
				}
				else if (selected == denoisingAction) {
					slotLargerTiffDenoising();
				}
				else if (selected == selectBoxAction) {
					bool checked = selectBoxAction->isChecked();

					if (ui->LargerTiffWidget) {
						ui->LargerTiffWidget->ResetSelectBoxState(checked);
					}
					if (m_largerTiffWidgetX) {
						m_largerTiffWidgetX->ResetSelectBoxState(checked);
					}
					if (m_largerTiffWidgetY) {
						m_largerTiffWidgetY->ResetSelectBoxState(checked);
					}
					if (m_Index >= 0) {
						if (m_isCrossDualAxisMode) {
							UpdateCrossDualAxisImages(m_Index);
						}
						else {
							ShowImageAt(m_Index);
						}
					}
				}
				return true;   // 拦截右键，不再传给 DraggableVerticalLineWidget
			}
		}
		return false;   // 其他事件（左键拖动等）不拦截
	}

	// 1. 先处理 m_EnfaceLabel 的点击事件（原有逻辑）
	if (watched == m_EnfaceLabel && event->type() == QEvent::MouseButtonPress) {
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		if (mouseEvent->button() == Qt::LeftButton) {
			//if (m_ExamItem.mode != "3D")
			//	return true;
			// 检查是否点击在线上，如果是则让 handleEnfaceLabelEvents 处理
			QPoint pos = mouseEvent->pos();

			bool nearHorizontalLine = false;
			bool nearVerticalLine = false;

			if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible())
			{
				int lineY = m_enfaceLabelHorizontalLine->getLineY();
				nearHorizontalLine = (qAbs(pos.y() - lineY) <= 5);
			}

			if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
			{
				int lineX = m_enfaceLabelVerticalLine->getLineX();
				nearVerticalLine = (qAbs(pos.x() - lineX) <= 5);
			}

			// 如果点击在线上，让 handleEnfaceLabelEvents 处理
			if (nearHorizontalLine || nearVerticalLine)
			{
				return handleEnfaceLabelEvents(watched, event);
			}

			// 否则执行原有逻辑（加载图片）
			/*ui->LargerTiffWidget->LoadTiff(m_currentEnfacePath);
			m_LargeTiffPath = m_currentEnfacePath;*/
			const QPoint posClick = mouseEvent->pos();
			if (m_enfaceLabelVerticalLine)
			{
				if (m_enfaceLabelVerticalLine->getVisible()) {
					m_enfaceLabelVerticalLine->setLineX(posClick.x());
					slotEnfaceVerticalLineXChanged(posClick.x());
					slotCrossEnfaceVerticalLineMoved(posClick.x());
				}
				
				
			}
			if (m_enfaceLabelHorizontalLine)
			{
				if (m_enfaceLabelHorizontalLine->getVisible()) {
					m_enfaceLabelHorizontalLine->setLineY(posClick.y());
					slotCrossEnfaceHorizontalLineMovedForYLarge(posClick.y());
					slotEnfaceHorizontalLineYChanged(posClick.y());
					if (!m_isCrossDualAxisMode&&m_ExamItem.mode == "cross") {
						slotEnfaceVerticalLineXChanged(posClick.y());
					}	
				}
				
			}
			SaveLinePositionsToIni();
			return true;
		}
		else if (mouseEvent->button() == Qt::RightButton) {
			// 否则执行原有逻辑（加载图片）
			ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
			ui->LargerTiffWidget->LoadTiff(m_currentEnfacePath);
			is_first = true;
			m_LargeTiffPath = m_currentEnfacePath;
			updateUnifiedVerticalLinePosition();
			return true;
		}
	}
	// 2. 处理 m_EnfaceLabel 区域的事件（针对横线和竖线拖动）
	if (watched == m_EnfaceLabel && m_enfaceLabelHorizontalLine && m_enfaceLabelVerticalLine)
	{
		return handleEnfaceLabelEvents(watched, event);
	}
	return QWidget::eventFilter(watched, event); 
}

void ScanStructWidget::slotCreateTiffWidget(int index, QString path)
{
	m_timer->stop();
	m_dirPath = path;
	m_currentDisplayMode.clear();
	if (m_EnfaceLabel) {
		QVBoxLayout* layout = ui->MultipleTiffWidget->findChild<QVBoxLayout*>("verticalLayout_2");
		if (layout) {
			layout->removeWidget(m_EnfaceLabel);
		}
		delete m_EnfaceLabel;
		m_EnfaceLabel = nullptr;
	}

	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (itemPtr != nullptr) {
		m_ExamItem = *itemPtr;
	}
	// 如果路径发生改变，清理平均图像缓存
	QString currentRecordPath = m_Record.original_file_path;
	if (!currentRecordPath.isEmpty() && !path.isEmpty())
	{
		QString recordBasePath = currentRecordPath + SelectImagePath(m_Record);
		if (recordBasePath != path)
		{
			if (m_timer && m_timer->isActive())
			{
				m_timer->stop();
			}

			for (AverageImageCalculatorThread* thred : m_averageCalculatorThreads)
			{
				if (thred)
				{
					thred->clearTasks();
				}
			}

			auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
			for (auto widget : widgetlist)
			{
				if (widget)
				{
					widget->clear();
				}
			}

			ClearAveragedImageCache();
		}
	}

	// 判断是否为平均模式
	bool wasAveragingMode = m_isAveragingMode;
	m_isAveragingMode = ((m_ExamItem.mode == "single" || m_ExamItem.mode == "cross" || m_ExamItem.mode == "scatter" || m_ExamItem.mode == "grid" || m_ExamItem.name.contains(tr("栅格"))) && m_mode != 1);

	if (m_isAveragingMode && !wasAveragingMode)
	{
		InitializeImageGroup();
		// 进入平均模式：创建计算线程
		CreateAverageCalculatorThreads();		
		m_averageWindowSize = 8;
		ui->AxesDisplayWidget->IsAverageMode(true);
	}
	else if (!m_isAveragingMode && wasAveragingMode)
	{
		// 退出平均模式：销毁计算线程
		DestroyAverageCalculatorThreads();
		ClearAveragedImageCache();
		ui->AxesDisplayWidget->IsAverageMode(false);
	}
	else if (m_isAveragingMode)
	{
		// 平均切换到平均，路径发生改变，需要清理平均图像缓存
		if (wasAveragingMode)
		{
			QString recordBasePath = currentRecordPath + SelectImagePath(m_Record);
			if (recordBasePath != path)
			{
				ClearAveragedImageCache();
			}
		}
		// 确保线程已创建
		InitializeImageGroup();
		CreateAverageCalculatorThreads();
		ui->AxesDisplayWidget->IsAverageMode(true);
	}

	// 平均模式统一处理
	if (m_isAveragingMode)
	{
		//InitializeImageGroup();

		// 根据模式设置窗口大小
		if (m_ExamItem.mode == "cross" || m_ExamItem.mode == "scatter" || m_ExamItem.mode == "grid" || m_ExamItem.name.contains(tr("栅格")))
		{
			m_averageWindowSize = m_ExamItem.bscan_repeat;
			ui->AxesDisplayWidget->SetAverageWindowSize(m_averageWindowSize);
			OnAverageWindowSizeChanged(m_averageWindowSize);
		}
		else
			m_averageWindowSize = 8;

		if (m_processedImageCount == 0)
		{
			m_isAveragingMode = false;
			m_groupCount = 0;
			m_imagesPerGroup = 0;
			m_imageGroups.clear();

			if (ui->AxesDisplayWidget)
			{
				ui->AxesDisplayWidget->IsAverageMode(false);
			}
			DestroyAverageCalculatorThreads();
			ClearAveragedImageCache();
		}
		else
		{
			ui->AxesDisplayWidget->SetSpinBoxRange(m_imagesPerGroup);
			// 调整默认窗口大小（只在窗口大小为默认值5时才调整）->8
			if (m_averageWindowSize == 8)
			{
				// 如果每组图像数量 < 5 ->8，窗口大小设为2
				if (m_imagesPerGroup < 8)
				{
					m_averageWindowSize = 2;
					if (ui->AxesDisplayWidget)
					{
						/*if(m_ExamItem.mode == "single")
						{
							ui->AxesDisplayWidget->SetAverageWindowSize(m_averageWindowSize);
						}
						else if (m_ExamItem.mode == "cross")
						{
							ui->AxesDisplayWidget->SetAverageWindowSize(m_ExamItem.bscan_repeat);
						}
						else if (m_ExamItem.mode == "scatter")
						{
							ui->AxesDisplayWidget->SetAverageWindowSize(m_ExamItem.bscan_repeat);
						}
						else
						{
							ui->AxesDisplayWidget->SetAverageWindowSize(m_averageWindowSize);
						}*/
						ui->AxesDisplayWidget->SetAverageWindowSize(m_averageWindowSize);
					}
					// 重新初始化图像组
					InitializeImageGroup();
				}
			}
		}
	}
	else
	{
		// 非平均模式
		m_originalImageCount = index;
		m_processedImageCount = index;
		m_groupCount = 0;
		m_imagesPerGroup = 0;
		m_imageGroups.clear();

		ui->AxesDisplayWidget->IsAverageMode(false);
	}

	if (m_ExamItem.mode == "3D"&& !m_ExamItem.name.contains(tr("栅格")))
	{
		QString enfacePath0 = m_Record.original_file_path + "/enface0.tiff";
		QString enfacePath1 = m_Record.original_file_path + "/enface1.tiff";
		QFileInfo fileInfo0(enfacePath0);
		QFileInfo fileInfo1(enfacePath1);

		QString selectedEnfacePath;
		if (fileInfo0.exists() && fileInfo0.isFile())
		{
			selectedEnfacePath = enfacePath0;
		}
		else if (fileInfo1.exists() && fileInfo1.isFile())
		{
			selectedEnfacePath = enfacePath1;
		}
		else
		{
			selectedEnfacePath = QString();
		}

		if (!selectedEnfacePath.isEmpty())
		{
			// 固定宽度
			const int FIXED_WIDTH = 218;

			m_EnfaceLabel = new QLabel(ui->MultipleTiffWidget);
			m_enfaceLabelHorizontalLine = new DraggableLineWidget(m_EnfaceLabel);  // 创建横线
			m_enfaceLabelVerticalLine = new DraggableVerticalLineWidget(m_EnfaceLabel);			
			m_EnfaceLabel->installEventFilter(this);

			// 先设置固定宽度
			m_EnfaceLabel->setFixedWidth(FIXED_WIDTH);

			QVBoxLayout* layout = ui->MultipleTiffWidget->findChild<QVBoxLayout*>("verticalLayout_2");
			if (layout) {
				// 从后向前遍历，避免删除后索引错乱
				for (int i = layout->count() - 1; i >= 0; --i) {
					QLayoutItem* item = layout->itemAt(i);
					if (item && item->widget() && item->widget()->objectName() == "XYFormWidget") {
						QWidget* oldWidget = item->widget();
						layout->removeWidget(oldWidget);
						delete oldWidget;
					}
				}
				QWidget* tiffWidgetArea = ui->TiffWidgetArea;
				layout->removeWidget(tiffWidgetArea);
				layout->insertWidget(0, m_EnfaceLabel);
				layout->addWidget(tiffWidgetArea);
			}
			/*QLayoutItem* existingItem = layout->itemAt(1);
			if (existingItem && existingItem->widget() &&
				existingItem->widget()->objectName() == "XYFormWidget")
			{
				QWidget* oldWidget = existingItem->widget();
				layout->removeWidget(oldWidget);
				delete oldWidget;
			}*/
			m_EnfaceLabel->setAlignment(Qt::AlignCenter);

			m_currentEnfacePath = selectedEnfacePath;

			QPixmap enfacePixmap(selectedEnfacePath);

			if (enfacePixmap.isNull())
			{
				m_EnfaceLabel->setText(QString::fromLocal8Bit("无法加载图片"));
				m_EnfaceLabel->setStyleSheet("color: red; font-weight: bold;");
				m_EnfaceLabel->setFixedHeight(218); // 默认高度
			}
			else
			{
				// 使用QPixmap的scaled方法按比例缩放图像
				QPixmap scaledPixmap = enfacePixmap.scaled(
					FIXED_WIDTH,
					enfacePixmap.height(), // 暂时使用原始高度
					Qt::KeepAspectRatio,    // 保持宽高比
					Qt::SmoothTransformation // 平滑缩放
				);

				// 设置标签高度为缩放后的图像高度
				m_EnfaceLabel->setFixedHeight(scaledPixmap.height());

				// 显示缩放后的图像
				m_EnfaceLabel->setPixmap(scaledPixmap);

				m_enfaceLabelVerticalLine->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());
				// 设置横线控件（与竖线相同的几何尺寸）
				m_enfaceLabelHorizontalLine->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());
				int imageWidth = scaledPixmap.width();
				int imageHeight = scaledPixmap.height();
				int labelWidth = m_EnfaceLabel->width();
				int labelHeight = m_EnfaceLabel->height();
				int offsetX = (labelWidth - imageWidth) / 2;
				int offsetY = (labelHeight - imageHeight) / 2;
				int minX = offsetX;
				int maxX = offsetX + imageWidth;
				int minY = offsetY;
				int maxY = offsetY + imageHeight;
				m_enfaceLabelVerticalLine->setXRange(minX, maxX);
				m_enfaceLabelVerticalLine->setYRange(minY, maxY);
				m_enfaceLabelVerticalLine->setLineX((minX + maxX) / 2);
				// 设置横线的X和Y范围（严格限制在实际图片范围内）
				m_enfaceLabelHorizontalLine->setXRange(minX, maxX);
				m_enfaceLabelHorizontalLine->setYRanage(minY, maxY);
				// 初始位置设为图片中间
				m_enfaceLabelHorizontalLine->setLineY((minY + maxY) / 2);

				// 启用拖动和显示
				m_enfaceLabelVerticalLine->setDragEnabled(true);
				m_enfaceLabelVerticalLine->setLineVisible(m_verticalLineVisible);
				m_enfaceLabelVerticalLine->setLineStyle(Qt::DotLine);
				m_enfaceLabelVerticalLine->setArrowDirection(DraggableVerticalLineWidget::NoArrow);
				m_enfaceLabelHorizontalLine->setDragEnabled(true);
				m_enfaceLabelHorizontalLine->setLineVisible(true);

				// 确保在最上层
				m_enfaceLabelVerticalLine->raise();
				m_enfaceLabelHorizontalLine->raise();
			}

			m_EnfaceLabel->show();
			//m_enfaceLabelVerticalLine->show();
			m_enfaceLabelHorizontalLine->show();
			// 连接横线信号
			connect(m_enfaceLabelHorizontalLine, &DraggableLineWidget::lineYChanged,
				this, &ScanStructWidget::slotEnfaceHorizontalLineYChanged);
			// 确保信号连接（使用辅助函数）
			ensureVerticalLineConnections();
		}
	}
	else
	{
		QString enfacePath = m_Record.original_file_path + "/enface_merge.png";
		QFileInfo fileInfo0(enfacePath);

		QString selectedEnfacePath;
		if (fileInfo0.exists() && fileInfo0.isFile())
		{
			selectedEnfacePath = enfacePath;
		}
		else
		{
			selectedEnfacePath = QString();
		}

		if (!selectedEnfacePath.isEmpty())
		{

			// 固定宽度
			const int FIXED_WIDTH = 218;

			m_EnfaceLabel = new QLabel(ui->MultipleTiffWidget);
			m_EnfaceLabel->installEventFilter(this);

			// 先设置固定宽度
			m_EnfaceLabel->setFixedWidth(FIXED_WIDTH);

			QVBoxLayout* layout = ui->MultipleTiffWidget->findChild<QVBoxLayout*>("verticalLayout_2");
			if (layout)
			{
				QWidget* tiffWidgetArea = ui->TiffWidgetArea;
				layout->removeWidget(tiffWidgetArea);
				layout->insertWidget(0, m_EnfaceLabel);
				for (int i = layout->count() - 1; i >= 0; --i) {
					QLayoutItem* item = layout->itemAt(i);
					if (item && item->widget() && item->widget()->objectName() == "XYFormWidget") {
						QWidget* oldWidget = item->widget();
						layout->removeWidget(oldWidget);
						delete oldWidget;
					}
				}
				if (m_ExamItem.mode == "cross")
				{
					QWidget* formWidget = new QWidget();
					formWidget->setObjectName("XYFormWidget");
					QFormLayout* formLayout = new QFormLayout(formWidget);
					QLabel* labelX = new QLabel("X");
					QLabel* labelY = new QLabel("Y");
					QFont font;
					font.setPointSize(14);
					font.setBold(true);

					labelX->setFont(font);
					labelY->setFont(font);
					// 设置文本颜色为白色
					/*labelX->setStyleSheet("QLabel { color: #2d99a1; }");
					labelY->setStyleSheet("QLabel { color: #fc5b15; }");*/
					labelX->setStyleSheet("QLabel { color: white; }");
					labelY->setStyleSheet("QLabel { color: white; }");

					// 设置文本居中
					labelX->setAlignment(Qt::AlignCenter);
					labelY->setAlignment(Qt::AlignCenter);
					QHBoxLayout* xyLayout = new QHBoxLayout();
					xyLayout->addWidget(labelX);
					xyLayout->addWidget(labelY);
					formLayout->addRow(xyLayout);
					layout->insertWidget(1, formWidget);
					ui->LargerTiffWidget->setLabelVisible(true);
				}
				else {
					ui->LargerTiffWidget->setLabelVisible(false);
				}
				layout->addWidget(tiffWidgetArea);
			}

			m_EnfaceLabel->setAlignment(Qt::AlignCenter);

			m_currentEnfacePath = selectedEnfacePath;

			QPixmap enfacePixmap(selectedEnfacePath);

			if (enfacePixmap.isNull())
			{
				m_EnfaceLabel->setText(QString::fromLocal8Bit("无法加载图片"));
				m_EnfaceLabel->setStyleSheet("color: red; font-weight: bold;");
				m_EnfaceLabel->setFixedHeight(218); // 默认高度
			}
			else
			{
				// 使用QPixmap的scaled方法按比例缩放图像
				QPixmap scaledPixmap = enfacePixmap.scaled(
					FIXED_WIDTH,
					enfacePixmap.height(), // 暂时使用原始高度
					Qt::KeepAspectRatio,    // 保持宽高比
					Qt::SmoothTransformation // 平滑缩放
				);

				// 设置标签高度为缩放后的图像高度
				m_EnfaceLabel->setFixedHeight(scaledPixmap.height());

				// 显示缩放后的图像
				m_EnfaceLabel->setPixmap(scaledPixmap);

				if (m_ExamItem.mode == "single") {
					int offX = m_Record.offset_x * 218 / 400;
					int offY = m_Record.offset_y * 218 / 400;
					const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(1);
					painScanLine(scaledPixmap, item->length_a* (static_cast<qreal>(CfgPara::GetInstance()->qlabel_Length) / CfgPara::GetInstance()->basemap_Lenth) * 218.0 / 261.0, offX, offY, m_Record.angle_of_rotation);
					if (m_Record.offset_x > 90000 && m_Record.offset_y > 90000) {
						m_currOffsetX = m_Record.offset_x - 100000;
						m_currOffsetY = m_Record.offset_y - 100000;
						emit signalNeedEnfaceSmOverlay();
					}
					else {
						
					}
					
				}
				else if (m_ExamItem.mode == "scatter") {				
					//QString pathSM = m_Record.original_file_path + "/enface_sm.png";

					// ---------- 叠加可拖动半透明小图（按底图比例自适应） ----------
					if (m_Record.offset_x > 90000 && m_Record.offset_y > 90000) {
						m_currOffsetX = m_Record.offset_x - 100000;
						m_currOffsetY = m_Record.offset_y - 100000;
						emit signalNeedEnfaceSmOverlay();
					}
					else {
						int offX = m_Record.offset_x * 218 / 400;
						int offY = m_Record.offset_y * 218 / 400;
						const ExamItem* item = ExamItemManager::GetInstance()->getExamItemById(3);
						m_radiation = new Radiation(m_EnfaceLabel, (item->length_a / 2.0) * (static_cast<qreal>(CfgPara::GetInstance()->qlabel_Length) / CfgPara::GetInstance()->basemap_Lenth) * 218.0 / 261.0, offX, offY, this);
						m_radiation->setLineCount(m_ExamItem.num_bscan);
						m_radiation->centerAtLabelCenter();
						m_radiation->show();
						connect(m_radiation, &Radiation::signalLineSelected,
							this, &ScanStructWidget::slotRadiationLineSelected);
					}					
				}
				else if (m_ExamItem.mode == "grid") {
					if (m_Record.offset_x > 90000 && m_Record.offset_y > 90000) {
						m_currOffsetX = m_Record.offset_x - 100000;
						m_currOffsetY = m_Record.offset_y - 100000;
						emit signalNeedEnfaceSmOverlay();
					}
					else {
						m_raster = new RasterWidget(m_EnfaceLabel, m_Record.offset_x * 218 / 400, m_Record.offset_y * 218 / 400, this);

						m_raster->setFrameSize(m_ExamItem.length_a, m_ExamItem.width_b);
						m_raster->setLineMode(m_ExamItem.num_bscan / 2, true, true);
						m_raster->show();
						connect(m_raster, &RasterWidget::signalLineSelected, this, &ScanStructWidget::slotRasterLineSelected);
					}
					
				}
				else if (m_ExamItem.name.contains(tr("栅格"))) {
					if (m_Record.offset_x > 90000 && m_Record.offset_y > 90000) {
						m_currOffsetX = m_Record.offset_x - 100000;
						m_currOffsetY = m_Record.offset_y - 100000;
						emit signalNeedEnfaceSmOverlay();
					}
					else {
						m_raster = new RasterWidget(m_EnfaceLabel, m_Record.offset_x * 218 / 400, m_Record.offset_y * 218 / 400, this);

						m_raster->setFrameSize(m_ExamItem.length_a, m_ExamItem.width_b);
						m_raster->setLineMode(m_ExamItem.num_bscan, true, false);
						m_raster->show();
						connect(m_raster, &RasterWidget::signalLineSelected, this, &ScanStructWidget::slotRasterLineSelected);
					}
					
				}
				else if (m_ExamItem.mode == "cross") {
					int offX = m_Record.offset_x * 218 / 400;
					int offY = m_Record.offset_y * 218 / 400;
					painHorizontalLine(scaledPixmap, 0, 0, 0.0, QColor(252, 91, 21));//橙色
					painHorizontalLineY(scaledPixmap, offX, offY);
					painHorizontalLineX(scaledPixmap, offX, offY);
				}
				m_enfaceLabelVerticalLine = new DraggableVerticalLineWidget(m_EnfaceLabel);
				m_enfaceLabelVerticalLine->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());
				int imageWidth = scaledPixmap.width();
				int imageHeight = scaledPixmap.height();
				int labelWidth = m_EnfaceLabel->width();
				int labelHeight = m_EnfaceLabel->height();
				int offsetX = (labelWidth - imageWidth) / 2;
				int offsetY = (labelHeight - imageHeight) / 2;
				int minX = offsetX;
				int maxX = offsetX + imageWidth;
				int minY = offsetY;
				int maxY = offsetY + imageHeight;
				m_enfaceLabelVerticalLine->setXRange(minX, maxX);
				m_enfaceLabelVerticalLine->setYRange(minY, maxY);
				m_enfaceLabelVerticalLine->setLineX((minX + maxX) / 2);
				m_enfaceLabelVerticalLine->setLineColor(QColor(252, 91, 21));
				m_enfaceLabelVerticalLine->setDragEnabled(true);
				m_enfaceLabelVerticalLine->setLineVisible(m_verticalLineVisible);
				m_enfaceLabelVerticalLine->setLineStyle(Qt::DotLine);
				m_enfaceLabelVerticalLine->setArrowDirection(DraggableVerticalLineWidget::NoArrow);
				m_enfaceLabelVerticalLine->raise();
				connect(m_enfaceLabelVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
					this, &ScanStructWidget::slotEnfaceVerticalLineXChanged);
			}

		}
	}

	int widgetCount = m_isAveragingMode ? m_processedImageCount : index;

	if (m_maxPic != widgetCount)
	{
		auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
		for (auto& widget : widgetlist)
		{
			ui->gridLayout->removeWidget(widget);
			delete widget;
			widget = nullptr;
		}

		int lastRow = ui->gridLayout->rowCount() - 1;
		QLayoutItem* item = ui->gridLayout->itemAtPosition(lastRow, 0);
		if (item && item->spacerItem())
		{
			ui->gridLayout->removeItem(item);
			delete item;
		}

		ui->LargerTiffWidget->RemoveTiff();

		ClearScanStructAxes();
		int totalRows = (widgetCount + 1) / 2; // 计算行数
		for (int i = 0; i < widgetCount; ++i)
		{
			/*
			int row = int(i / 2);
			int column = i % 2;
			DisplayTiffWidget* tiffWidget = new DisplayTiffWidget(ui->TiffMainWidget);
			tiffWidgetArray[i] = tiffWidget;
			ui->gridLayout->addWidget(tiffWidget, row, column, Qt::AlignTop | Qt::AlignLeft);
			connect(tiffWidget, &DisplayTiffWidget::signalTiffPMClicked, this, &ScanStructWidget::slotTiffPMClicked);
			tiffWidget->SetCheckBoxIndex(i);
			//tiffWidget->ShowTiffPixmap(path);
			*/
			int row;
			int column;
			if (m_ExamItem.mode == "cross") {
				row = i % totalRows;
				column = (i / totalRows) % 2;
			}
			else {
				row = int(i / 2);
				column = i % 2;
			}

			DisplayTiffWidget* tiffWidget = new DisplayTiffWidget(ui->TiffMainWidget);
			tiffWidgetArray[i] = tiffWidget;
			ui->gridLayout->addWidget(tiffWidget, row, column, Qt::AlignTop | Qt::AlignLeft);
			connect(tiffWidget, &DisplayTiffWidget::signalTiffPMClicked, this, &ScanStructWidget::slotTiffPMClicked);
			tiffWidget->SetCheckBoxIndex(i);

			if (QCheckBox* cb = tiffWidget->findChild<QCheckBox*>("CheckBox_TiffIndex"))
			{
				connect(cb, &QCheckBox::stateChanged, this, [this, i](int state)
					{
						QString imgPath = GetImagePathByIndex(i);
						if (imgPath.isEmpty())
						{
							return;
						}
						if (state == Qt::Checked) {
							tiffWidgetArray[i]->signalTiffPMClicked(i);
						}
						HandleImageToScreenshotDir(imgPath, state == Qt::Checked, i);
					});
			}

			if (i == 0)
			{
				if (m_isAveragingMode)
				{
					QPixmap averagePixmap = GetAverageImageByIndex(0);
					if (!averagePixmap.isNull())
					{
						tiffWidget->SetScaledPixmap(averagePixmap);
					}
				}
				else if (!m_sortedFileList.isEmpty())
				{
					QString imagePath = path + "/" + m_sortedFileList[0];
					tiffWidget->ShowTiffPixmap(imagePath);
				}
			}
		}
		m_maxPic = widgetCount;

		int sliderMaxValue = m_isAveragingMode ? (m_processedImageCount > 0 ? m_processedImageCount - 1 : 0) : (index > 0 ? index - 1 : 0);
		int curIndex = 0;
		emit signalUpdateSliderAndLabel(sliderMaxValue, curIndex);
		m_curPicIndex = 0;
		m_timer->start();
	}
	else
	{
		ui->LargerTiffWidget->RemoveTiff();
		for (int i = 0; i < m_maxPic - 1; ++i)
		{
			tiffWidgetArray[i]->clear();
		}
	}
	m_curPicIndex = 0;
	m_timer->start();

	// 双眼/随访紧凑布局下，cross 模式自动启用横向十字双轴
	if (m_ExamItem.mode == "cross" && m_isCompactDualEyeLayout
		&& !m_isCrossDualAxisMode && !m_crossDualAxisAutoSwitched)
	{
		m_crossDualAxisAutoSwitched = true;
		SetCrossDualAxisMode(true, true);
	}
	updateUnifiedVerticalLinePosition();
	SetVerticalLineVisible(m_verticalLineVisible);

	/*
	//==========================================================
	// 将滚动条值设为最小值 → 回到顶部(图像列表回到最上方）
	QScrollArea* scrollArea = ui->TiffWidgetArea;
	if (scrollArea != nullptr) {
		QScrollBar* vScrollBar = scrollArea->verticalScrollBar();
		if (vScrollBar != nullptr) {
			vScrollBar->setValue(vScrollBar->minimum());
		}m_unifiedVerticalLine->installEventFilter(this);
	}
	//==========================================================
	*/
	//tiffWidget->ShowTiffPixmap(path);

	// 标记待处理索引
	int savedIndex = LoadLastIndexFromIni();
	if (savedIndex >= 0 && savedIndex < m_maxPic) {
		m_pendingInitialIndex = savedIndex;
	}
	else if (m_maxPic > 0) {
		m_pendingInitialIndex = 0;
	}
}

void ScanStructWidget::painScanLine(QPixmap& scaledPixmap, double length, int offX, int offY, float angle, const QColor& lineColor)
{
	m_ScanLine = new ScanLineWidget(m_EnfaceLabel);
	// 设置横线控件（与竖线相同的几何尺寸）
	m_ScanLine->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());
	int imageWidth = scaledPixmap.width();
	int imageHeight = scaledPixmap.height();
	int labelWidth = m_EnfaceLabel->width();
	int labelHeight = m_EnfaceLabel->height();
	int offsetX = (labelWidth - imageWidth) / 2;
	int offsetY = (labelHeight - imageHeight) / 2;
	int minY = offsetY;
	int maxY = offsetY + imageHeight;

	// X范围通过线长length计算，中心在Label中间，不限制在图片范围内
	int centerX = labelWidth / 2;
	int halfLen = static_cast<int>(length / 2.0);
	int minX = centerX - halfLen;
	int maxX = centerX + halfLen;

	// 设置横线的X和Y范围
	m_ScanLine->setXRange(minX, maxX);
	m_ScanLine->setYRanage(minY, maxY);
	// 初始位置设为图片中间
	m_ScanLine->setLineY((minY + maxY) / 2);
	m_ScanLine->setOffset(offX, offY);
	m_ScanLine->setAngle(angle);

	// 设置线条颜色
	m_ScanLine->setLineColor(lineColor);

	m_ScanLine->setLineVisible(true);

	m_ScanLine->raise();
}
void ScanStructWidget::painHorizontalLine(QPixmap& scaledPixmap, int offX, int offY, float angle, const QColor& lineColor)
{
	m_enfaceLabelHorizontalLine = new DraggableLineWidget(m_EnfaceLabel);
	// 设置横线控件（与竖线相同的几何尺寸）
	m_enfaceLabelHorizontalLine->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());
	int imageWidth = scaledPixmap.width();
	int imageHeight = scaledPixmap.height();
	int labelWidth = m_EnfaceLabel->width();
	int labelHeight = m_EnfaceLabel->height();
	int offsetX = (labelWidth - imageWidth) / 2;
	int offsetY = (labelHeight - imageHeight) / 2;
	int minX = offsetX;
	int maxX = offsetX + imageWidth;
	int minY = offsetY;
	int maxY = offsetY + imageHeight;
	// 设置横线的X和Y范围（严格限制在实际图片范围内）
	m_enfaceLabelHorizontalLine->setXRange(minX, maxX);
	m_enfaceLabelHorizontalLine->setYRanage(minY, maxY);
	// 初始位置设为图片中间
	m_enfaceLabelHorizontalLine->setLineY((minY + maxY) / 2);
	m_enfaceLabelHorizontalLine->setOffset(offX, offY);

	// 设置线条颜色
	m_enfaceLabelHorizontalLine->setLineColor(lineColor);

	m_enfaceLabelHorizontalLine->setDragEnabled(false);
	m_enfaceLabelHorizontalLine->setLineVisible(false);
	m_enfaceLabelHorizontalLine->setLineStyle(Qt::DotLine);
	m_enfaceLabelHorizontalLine->setArrowDirection(DraggableLineWidget::NoArrow);

	m_enfaceLabelHorizontalLine->raise();
}

void ScanStructWidget::painHorizontalLineX(QPixmap& scaledPixmap, int offX, int offY, const QColor& lineColor)
{
	if (!m_enfaceLabelHorizontalLineX) {
		m_enfaceLabelHorizontalLineX = new DraggableLineWidget(m_EnfaceLabel);
	}

	// 设置控件几何尺寸（覆盖整个 enface 标签）
	m_enfaceLabelHorizontalLineX->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());

	int imageWidth = scaledPixmap.width();
	int imageHeight = scaledPixmap.height();
	int labelWidth = m_EnfaceLabel->width();
	int labelHeight = m_EnfaceLabel->height();
	int offsetX = (labelWidth - imageWidth) / 2;
	int offsetY = (labelHeight - imageHeight) / 2;
	int minX = offsetX;
	int maxX = offsetX + imageWidth;
	int minY = offsetY;
	int maxY = offsetY + imageHeight;

	// 设置横线的可拖动范围（限制在图片区域内）
	m_enfaceLabelHorizontalLineX->setXRange(minX, maxX);
	m_enfaceLabelHorizontalLineX->setYRanage(minY, maxY);
	// 初始位置设为图片中间
	m_enfaceLabelHorizontalLineX->setLineY((minY + maxY) / 2);
	m_enfaceLabelHorizontalLineX->setOffset(offX, offY);

	// 设置线条颜色和样式
	m_enfaceLabelHorizontalLineX->setLineColor(lineColor);
	m_enfaceLabelHorizontalLineX->setDragEnabled(false);   // 根据需求设置是否可拖动
	m_enfaceLabelHorizontalLineX->setHighlightOnHover(false);
	m_enfaceLabelHorizontalLineX->setLineVisible(true);
	m_enfaceLabelHorizontalLineX->setLineStyle(Qt::SolidLine);  // 可根据需要修改
	m_enfaceLabelHorizontalLineX->setArrowDirection(DraggableLineWidget::ArrowRight);

	m_enfaceLabelHorizontalLineX->raise();
}

void ScanStructWidget::painHorizontalLineY(QPixmap& scaledPixmap, int offX, int offY, const QColor& lineColor)
{
	if (!m_enfaceLabelVerticalLineY) {
		m_enfaceLabelVerticalLineY = new DraggableVerticalLineWidget(m_EnfaceLabel);
	}

	// 设置控件几何尺寸
	m_enfaceLabelVerticalLineY->setGeometry(0, 0, m_EnfaceLabel->width(), m_EnfaceLabel->height());

	int imageWidth = scaledPixmap.width();
	int imageHeight = scaledPixmap.height();
	int labelWidth = m_EnfaceLabel->width();
	int labelHeight = m_EnfaceLabel->height();
	int offsetX = (labelWidth - imageWidth) / 2;
	int offsetY = (labelHeight - imageHeight) / 2;
	int minX = offsetX;
	int maxX = offsetX + imageWidth;
	int minY = offsetY;
	int maxY = offsetY + imageHeight;

	// 设置竖线的可拖动范围
	m_enfaceLabelVerticalLineY->setXRange(minX, maxX);
	m_enfaceLabelVerticalLineY->setYRange(minY, maxY);
	// 初始位置设为图片中间
	m_enfaceLabelVerticalLineY->setLineX((minX + maxX) / 2);
	m_enfaceLabelVerticalLineY->setOffset(offX, offY);

	// 设置线条颜色和样式
	m_enfaceLabelVerticalLineY->setLineColor(lineColor);
	m_enfaceLabelVerticalLineY->setDragEnabled(false);
	m_enfaceLabelVerticalLineY->setLineVisible(true);
	m_enfaceLabelVerticalLineY->setLineStyle(Qt::SolidLine);
	m_enfaceLabelVerticalLineY->setArrowDirection(DraggableVerticalLineWidget::ArrowDown);

	m_enfaceLabelVerticalLineY->raise();
}
void ScanStructWidget::slotClearTiffWidget()
{
	ClearDisplayTiffWidget();
}

void ScanStructWidget::slotCreateAxes()
{
	if (m_isCompactDualEyeLayout) {
		AddCompactScanStructAxes();
	}
	else {
		AddScanStructAxes();
	}
}

void ScanStructWidget::slotWorkStart()
{
	setUpdatesEnabled(false);
	ui->gridLayout->setEnabled(false);
}

void ScanStructWidget::slotWorkEnd()
{
	ui->gridLayout->setEnabled(true);
	setUpdatesEnabled(true);   

	for (int row = 0; row < ui->gridLayout->rowCount(); ++row) {
		ui->gridLayout->setRowStretch(row, 0);
	}
	for (int col = 0; col < ui->gridLayout->columnCount(); ++col) {
		ui->gridLayout->setColumnStretch(col, 0);
	}

	ui->gridLayout->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding),
		ui->gridLayout->rowCount(), 0);

	ui->gridLayout->activate();
	update();

	if (m_pendingInitialIndex >= 0) {
		QTimer::singleShot(10, this, [this]() {
			int idx = m_pendingInitialIndex;
			m_pendingInitialIndex = -1;
			ShowImageAt(idx);
			if (m_viewMode == "DoubleEye") {
				emit signalSetSliderTiffIndex(idx);
			}
		});
	}
	// ========== 通知关闭遮罩 ==========
	emit signalWorkFinished();
	// ==================================
}


void ScanStructWidget::slotShowPic()
{
	/*
	//有负数图像
	if (m_curPicIndex < m_maxPic)
	{
		QString pp;
		if (m_mode == 0)
		{
			// 使用排序后的文件列表
			if (m_curPicIndex < m_sortedFileList.size())
			{
				pp = m_dirPath + "/" + m_sortedFileList[m_curPicIndex];
			}
			else
			{
				m_curPicIndex++;
				return;
			}
		}
		else
		{
			if (!m_fileNameList.isEmpty())
			{
				pp = m_dirPath + "/" + m_fileNameList[m_curPicIndex];
			}
		}
		tiffWidgetArray[m_curPicIndex]->ShowTiffPixmap(pp);
		m_curPicIndex++;
	}
	else
	{
		m_timer->stop();
	}
	*/
	if (m_curPicIndex < m_maxPic)
	{
		QString pp;
		if (m_mode == 0)
		{
			if (m_isAveragingMode)
			{
				// 批量处理：每次处理多个图像，提高效率
				const int BATCH_SIZE = 10;  // 每次批量处理10张图像
				int processedCount = 0;
				QString recordPath = m_Record.original_file_path + SelectImagePath(m_Record);

				// 批量检查缓存并添加任务
				while (m_curPicIndex < m_maxPic && processedCount < BATCH_SIZE)
				{
					//pp = QString("averaged_%1_%2").arg(m_curPicIndex).arg(m_averageWindowSize);

					//// 检查平均图像缓存
					//QMutexLocker locker(&m_averagedCacheMutex);
					//if (m_averagedImageCache.contains(pp))
					//{
					//	QPixmap cachePixmap = m_averagedImageCache[pp];
					//	if (tiffWidgetArray[m_curPicIndex])
					//	{
					//		tiffWidgetArray[m_curPicIndex]->SetScaledPixmap(cachePixmap);
					//	}
					//	m_curPicIndex++;
					//	processedCount++;
					//	continue;  // 缓存命中，继续下一个
					//}
					//locker.unlock();

					// 如果缓存中没有，添加到异步计算队列
					if (m_averageCalculatorThreadCount > 0 && !m_averageCalculatorThreads.isEmpty())
					{
						QList<int> originalIndices = CalculateOriginalIndices(m_curPicIndex);
						if (!originalIndices.isEmpty())
						{
							// 使用轮询方式分配任务到不同线程
							AverageImageCalculatorThread* thread = m_averageCalculatorThreads[m_currentCalculatorIndex];
							if (thread)
							{
								thread->addTask(m_curPicIndex, m_averageWindowSize,
									originalIndices, recordPath, m_sortedFileList);

								// 轮询到下一个线程
								m_currentCalculatorIndex = (m_currentCalculatorIndex + 1) % m_averageCalculatorThreadCount;
							}
						}
					}
					else
					{
						// 没有异步计算线程，使用同步计算
						QPixmap averagedPixmap = GetAverageImageByIndex(m_curPicIndex);
						if (!averagedPixmap.isNull() && tiffWidgetArray[m_curPicIndex])
						{
							tiffWidgetArray[m_curPicIndex]->SetScaledPixmap(averagedPixmap);
						}
					}

					m_curPicIndex++;
					processedCount++;
				}

				// 批量处理完成，本次定时器触发结束
				return;
			}
			else
			{
				// 使用排序后的文件列表
				if (m_curPicIndex < m_sortedFileList.size())
				{
					pp = m_dirPath + "/" + m_sortedFileList[m_curPicIndex];
				}
				else
				{
					m_curPicIndex++;
					return;
				}

				// 检查缓存
				if (ImageCacheInstance->contains(pp))
				{
					// 缓存命中，直接显示
					QPixmap cachedPixmap = ImageCacheInstance->getCache(pp);
					if (tiffWidgetArray[m_curPicIndex])
					{
						tiffWidgetArray[m_curPicIndex]->SetScaledPixmap(cachedPixmap);
					}
				}
				else
				{
					// 缓存未命中，添加到加载队列
					// 使用轮询方式分配任务到不同线程
					ImageLoaderThread* thread = m_loaderThreads[m_currentLoaderIndex];
					if(thread && tiffWidgetArray[m_curPicIndex])
					{
						thread->addTask(pp, m_curPicIndex, 132);

						// 轮询到下一个线程
						m_currentLoaderIndex = (m_currentLoaderIndex + 1) % m_loaderThreadCount;
					}
				}
			}
		}
		else if (m_mode == 1)
		{
			if (!m_fileNameList.isEmpty() && m_curPicIndex < m_fileNameList.size())
			{
				pp = m_dirPath + "/" + m_fileNameList[m_curPicIndex];

				// 检查缓存
				if (ImageCacheInstance->contains(pp))
				{
					// 缓存命中，直接显示
					QPixmap cachedPixmap = ImageCacheInstance->getCache(pp);
					if (tiffWidgetArray[m_curPicIndex])
					{
						tiffWidgetArray[m_curPicIndex]->SetScaledPixmap(cachedPixmap);
					}
				}
				else
				{
					// 缓存未命中，添加到加载队列
					ImageLoaderThread* thread = m_loaderThreads[m_currentLoaderIndex];
					if (thread && tiffWidgetArray[m_curPicIndex])
					{
						thread->addTask(pp, m_curPicIndex, 132);
						// 轮询到下一个线程
						m_currentLoaderIndex = (m_currentLoaderIndex + 1) % m_loaderThreadCount;
					}
				}
			}
			else
			{
				m_curPicIndex++;
				return;
			}
		}
		m_curPicIndex++;
	}
	else
	{
		m_timer->stop();
	}
}

void ScanStructWidget::slotImageCheckBoxStateChanged(int imageIndex, bool isChecked)
{
	// 获取图像路径
	QString imagePath = GetImagePathByIndex(imageIndex);
	if (imagePath.isEmpty()) {
		qWarning() << "Cannot find image path for index:" << imageIndex;
		return;
	}

	// 处理添加/删除到截图目录
	HandleImageToScreenshotDir(imagePath, isChecked, imageIndex);
}

QString ScanStructWidget::GetImagePathByIndex(int index) const
{
	if (m_isAveragingMode)
	{
		QString screenshotDir = m_Record.original_file_path + "/calibratScreenshot3D";
		QString averageFileName = QString("averaged_%1_%2.tiff").arg(index).arg(m_averageWindowSize);
		return screenshotDir + "/" + averageFileName;
	}
	else
	{
		// 根据去噪状态选择路径
		QString dirPath = m_Record.original_file_path + SelectImagePath(m_Record);

		// 从已排序的文件列表中获取
		if (index >= 0 && index < m_sortedFileList.size()) {
			return dirPath + "/" + m_sortedFileList[index];
		}
	}
	
	return QString();
}

void ScanStructWidget::ResetShowWidget()
{
	ui->AxesDisplayWidget->ResetShowWidget();
}

void ScanStructWidget::SetVerticalLineVisible(bool visible)
{
	m_verticalLineVisible = visible;
	if (m_unifiedVerticalLine) {
		m_unifiedVerticalLine->setLineVisible(visible);
		if (m_Index < 0 || m_Index > m_maxPic -1) {
			return;
		}

		// 获取列号
		if (m_ExamItem.mode != "3D") {
			int column = GetColumnByImageIndex(m_Index);
			if (column == 1) {
				if (m_enfaceLabelHorizontalLine) {
					m_enfaceLabelHorizontalLine->setLineVisible(visible);
				}
				if (m_enfaceLabelVerticalLine) {
					m_enfaceLabelVerticalLine->setLineVisible(false);
				}
			}
			else {
				if (m_enfaceLabelHorizontalLine) {
					m_enfaceLabelHorizontalLine->setLineVisible(false);
				}
				if (m_enfaceLabelVerticalLine) {
					m_enfaceLabelVerticalLine->setLineVisible(visible);
				}
			}
			if (m_isCrossDualAxisMode) {
				if (m_enfaceLabelVerticalLine) {
					m_enfaceLabelVerticalLine->setLineVisible(visible);
				}
				if (m_enfaceLabelHorizontalLine) {
					m_enfaceLabelHorizontalLine->setLineVisible(visible);
				}
				if (m_unifiedVerticalLine) {
					m_unifiedVerticalLine->setLineVisible(false);
				}
				if (m_largerTiffWidgetX) {
					m_largerTiffWidgetX->setVerticalLineVisible(visible);
				}
				if (m_largerTiffWidgetY) {
					m_largerTiffWidgetY->setVerticalLineVisible(visible);
				}
			}
		}
		else {
			if (m_enfaceLabelVerticalLine) {
				m_enfaceLabelVerticalLine->setLineVisible(visible);
			}
		}
		
	}
}

int ScanStructWidget::GetColumnByImageIndex(int index)
{
	// 非cross模式，默认返回0（第一列）
	if (m_ExamItem.mode != "cross") {
		return 0;
	}

	// 索引有效性检查
	if (index < 0 || index >= m_maxPic) {
		return 0;
	}

	// 获取缩略图控件
	if (!tiffWidgetArray[index]) {
		return 0;
	}

	// 获取控件在gridLayout中的位置
	int row = -1, col = -1, rowSpan = -1, colSpan = -1;
	int layoutIndex = ui->gridLayout->indexOf(tiffWidgetArray[index]);
	if (layoutIndex >= 0) {
		ui->gridLayout->getItemPosition(layoutIndex, &row, &col, &rowSpan, &colSpan);
		return col;
	}

	return 0;
}

void ScanStructWidget::UpdateLargerTiffColorsByIndex(int index)
{
	// 非cross模式，不需要特殊处理
	/*const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (!itemPtr) {
		return;
	}
	if (itemPtr->mode != "cross") {
		if (m_unifiedVerticalLine) {
			m_unifiedVerticalLine->setLineColor(QColor(0, 255, 0));
			m_unifiedVerticalLine->update();
		}
		return;
	}*/
	// 索引有效性检查
	if (index < 0 || index > m_maxPic - 1) {
		return;
	}
	// 获取列号
	if (m_ExamItem.mode != "3D") {
		int column = GetColumnByImageIndex(index);
		if (column == 1) {
			if (m_enfaceLabelHorizontalLine) {
				m_enfaceLabelHorizontalLine->setLineVisible(m_verticalLineVisible);
				QTimer::singleShot(200, this, [this] {
					int x = m_unifiedVerticalLine->getLineX();
					slotUnifiedVerticalLineXChanged(x);
					});
			}
			if (m_enfaceLabelVerticalLine) {
				m_enfaceLabelVerticalLine->setLineVisible(false);
			}
			
		}
		else {
			if (m_enfaceLabelHorizontalLine) {
				m_enfaceLabelHorizontalLine->setLineVisible(false);
			}
			if (m_enfaceLabelVerticalLine) {
				m_enfaceLabelVerticalLine->setLineVisible(m_verticalLineVisible);
			}
		}
		if (m_isCrossDualAxisMode) {
			if (m_enfaceLabelVerticalLine) {
				m_enfaceLabelVerticalLine->setLineVisible(m_verticalLineVisible);
			}
			if (m_enfaceLabelHorizontalLine) {
				m_enfaceLabelHorizontalLine->setLineVisible(m_verticalLineVisible);
			}
			if (m_unifiedVerticalLine) {
				m_unifiedVerticalLine->setLineVisible(false);
			}
			if (m_largerTiffWidgetX) {
				m_largerTiffWidgetX->setVerticalLineVisible(m_verticalLineVisible);
			}
			if (m_largerTiffWidgetY) {
				m_largerTiffWidgetY->setVerticalLineVisible(m_verticalLineVisible);
			}
		}
	}
	else {
		if (m_enfaceLabelVerticalLine) {
			m_enfaceLabelVerticalLine->setLineVisible(m_verticalLineVisible);
		}
	}
	// 根据列号设置颜色
	QColor rectColor;
	QColor lineColor;
	int column = GetColumnByImageIndex(index);
	if (column == 1) {
		rectColor = QColor(252, 91, 21);
		lineColor = QColor(45, 153, 161);
	}
	else {
		rectColor = QColor(45, 153, 161);
		lineColor = QColor(252, 91, 21);
	}
	// 设置 LargerTiffWidget
	if (ui->LargerTiffWidget) {
		ui->LargerTiffWidget->SetCrossModeColors(rectColor, lineColor);
	}
}
void ScanStructWidget::UpdateCurrentImageColors()
{
	// 直接使用当前索引更新颜色
	UpdateLargerTiffColorsByIndex(m_Index);
}
void ScanStructWidget::HandleImageToScreenshotDir(const QString& imagePath, bool add, int index, int i, int totals)
{
	if (imagePath.isEmpty()) return;

	// ========== 获取当前界面上实际显示的图片 ==========
	QPixmap currentDisplayPixmap;
	bool gotPixmap = false;

	// 十字双轴模式：根据 i 判断从 X 还是 Y 列抓取
	QGraphicsView* targetView = nullptr;
	if (m_isCrossDualAxisMode && i == 2) {
		targetView = m_largerTiffWidgetY->findChild<QGraphicsView*>();
	}
	else if (m_isCrossDualAxisMode && i == 1) {
		targetView = m_largerTiffWidgetX->findChild<QGraphicsView*>();
	}
	else {
		targetView = ui->LargerTiffWidget->findChild<QGraphicsView*>();
	}

	if (targetView && targetView->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : targetView->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			currentDisplayPixmap = pixmapItem->pixmap();
			gotPixmap = true;
		}
	}

	if (!gotPixmap)
	{
		qWarning() << "[HandleImage] Failed to get current display pixmap for index:" << index;
		return;
	}
	// ============================================================

	qDebug() << m_Index;
	int imageW = 0;
	int imageH = 0;
	int currIndex = index;
	QString XY;
	int totalProcessed = m_processedImageCount;
	if (totalProcessed > 0 && index < totalProcessed) {
		int half = totalProcessed / 2;
		XY = (index < half) ? "0" : "90";
	}

	// ========== 图片是平均生成的（根据路径判断命名规则） ==========
	if (imagePath.contains("averaged_"))
	{
		QFileInfo fileInfo(imagePath);
		QString fileName = fileInfo.fileName();
		QStringList parts = fileName.replace(".tiff", "").split("_");

		if (parts.size() >= 3)
		{
			int processedIndex = parts[1].toInt();

			if (!currentDisplayPixmap.isNull())
			{
				QString screenshotDir = m_Record.original_file_path + "/calibratScreenshot3D";
				QDir dir;
				if (!dir.exists(screenshotDir)) {
					dir.mkpath(screenshotDir);
				}

				QString targetPath = screenshotDir + "/" + fileName + ".tiff";
				QString pngPath = screenshotDir + "/" + fileName + ".png";
				if (m_ExamItem.mode == "cross") {
					QString axisSuffix;
					if (i < 0) {
						int totalProcessed = m_processedImageCount;
						if (totalProcessed > 0 && processedIndex < totalProcessed) {
							int half = totalProcessed / 2;
							axisSuffix = (processedIndex < half) ? "_x" : "_y";
						}
					}
					else if (i == 1) {
						axisSuffix = "_x";
					}
					else {
						axisSuffix = "_y";
						fileName = parts[0] + "_" + QString::number(parts[1].toInt() - totals) + "_" + QString::number(parts[2].toInt());
						currIndex = currIndex - totals;
					}

					targetPath = screenshotDir + "/" + fileName + axisSuffix + ".tiff";
					pngPath = screenshotDir + "/" + fileName + axisSuffix + ".png";
				}

				if (add)
				{
					if (QFile::exists(targetPath))
					{
						qDebug() << "Display image already exists:" << targetPath;
					}

					if (SavePixmapAsTiff(currentDisplayPixmap, targetPath))
					{
						qDebug() << "Saved current display image to:" << targetPath;
					}
					else
					{
						qWarning() << "Failed to save current display image:" << targetPath;
					}

					if (convertTiffToPng(targetPath, pngPath, imageW, imageH))
					{
						qDebug() << "Saved convertTiffToPng to:" << pngPath;
					}
					else
					{
						qWarning() << "Failed to save convertTiffToPng image:" << pngPath;
					}

					QStringList checkedFileData;
					checkedFileData.append(pngPath);
					checkedFileData.append(QString::number(currIndex));
					checkedFileData.append(QString::number(imageW));
					checkedFileData.append(QString::number(imageH));
					if (m_isCrossDualAxisMode) {
						if (i == 1) {
							checkedFileData.append(QString::number(mapRange(m_largerTiffWidgetX->getVerticalLineWidget()->getLineX(),
								m_largerTiffWidgetX->getVerticalLineWidget()->getMinX(), m_largerTiffWidgetX->getVerticalLineWidget()->getMaxX(),
								0, imageW)));
							checkedFileData.append(QString::number(m_largerTiffWidgetX->getCropYValue()));
						}
						else if (i == 2) {
							checkedFileData.append(QString::number(mapRange(m_largerTiffWidgetY->getVerticalLineWidget()->getLineX(),
								m_largerTiffWidgetY->getVerticalLineWidget()->getMinX(), m_largerTiffWidgetY->getVerticalLineWidget()->getMaxX(),
								0, imageW)));
							checkedFileData.append(QString::number(m_largerTiffWidgetY->getCropYValue()));
						}
					}
					else {
						checkedFileData.append(QString::number(mapRange(m_unifiedVerticalLine->getLineX(), m_unifiedVerticalLine->getMinX(),
							m_unifiedVerticalLine->getMaxX(), 0, imageW)));
						checkedFileData.append(QString::number(ui->LargerTiffWidget->getCropYValue()));
					}
					checkedFileData.append(QString::number(ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()));
					checkedFileData.append(QString::number(ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()));
					if (m_ExamItem.mode == "cross") {
						if (i == 1) {
							checkedFileData.append("0");
						}
						else if (i == 2) {
							checkedFileData.append("90");
						}
						else {
							checkedFileData.append(XY);
						}
					}
					else if (m_ExamItem.mode == "scatter") {
						int counts = m_ExamItem.bscan_repeat - parts[2].toInt() + 1;
						double averagedAngle = 180.0 / m_ExamItem.num_bscan;
						int curIndex = currIndex / counts;
						double curAngle = curIndex * averagedAngle;
						checkedFileData.append(QString::number(curAngle));
					}
					else if (m_ExamItem.mode == "single") {
						checkedFileData.append(QString::number(m_Record.angle_of_rotation));
					}
					else {
						checkedFileData.append("0");
					}
					if (m_ExamItem.exam_item_id == 4 || m_ExamItem.exam_item_id == 5 || m_ExamItem.exam_item_id == 3) {
						int imagesPerLine = m_maxPic / m_ExamItem.num_bscan;
						if (imagesPerLine <= 0)
							checkedFileData.append("0");
						else {
							int lineIndex = currIndex / imagesPerLine;
							int maxIndex = m_ExamItem.num_bscan - 1;
							lineIndex = qBound(0, lineIndex, maxIndex);
							checkedFileData.append(QString::number(lineIndex));
						}

					}
					else {
						checkedFileData.append("0");
					}
					checkedFileData.append(QString::number(totalProcessed));
					m_checkedFileDatas.insert(index, checkedFileData);
				}
				else
				{
					QFile file(targetPath);
					if (file.exists() && file.remove())
					{
						qDebug() << "Removed display image:" << targetPath;
					}

					QFile filePng(pngPath);
					if (filePng.exists() && filePng.remove())
					{
						qDebug() << "Removed display image:" << pngPath;
					}
					m_checkedFileDatas.remove(index);
				}
			}
		}
		return;
	}

	// 非平均模式：使用界面上显示的图片保存
	QString screenshotDir = m_Record.original_file_path + "/calibratScreenshot3D";
	QDir dir;
	if (!dir.exists(screenshotDir)) {
		dir.mkpath(screenshotDir);
	}

	QFileInfo fileInfo(imagePath);
	QString targetPath = screenshotDir + "/" + fileInfo.fileName();
	QString pngPath = QFileInfo(targetPath).path() + "/"
		+ QFileInfo(targetPath).completeBaseName() + ".png";

	if (add)
	{
		if (SavePixmapAsTiff(currentDisplayPixmap, targetPath))
		{
			qDebug() << "Saved current display image to:" << targetPath;
		}
		else
		{
			qWarning() << "Failed to save current display image:" << targetPath;
		}

		if (convertTiffToPng(targetPath, pngPath, imageW, imageH))
		{
			qDebug() << "Saved convertTiffToPng to:" << pngPath;
		}
		else
		{
			qWarning() << "Failed to save convertTiffToPng image:" << pngPath;
		}

		QStringList checkedFileData;
		checkedFileData.append(pngPath);
		checkedFileData.append(QString::number(currIndex));
		checkedFileData.append(QString::number(imageW));
		checkedFileData.append(QString::number(imageH));
		checkedFileData.append(QString::number(mapRange(m_unifiedVerticalLine->getLineX(), m_unifiedVerticalLine->getMinX(),
			m_unifiedVerticalLine->getMaxX(), 0, imageW)));
		checkedFileData.append(QString::number(ui->LargerTiffWidget->getCropYValue()));
		checkedFileData.append(QString::number(ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()));
		checkedFileData.append(QString::number(ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()));
		if (m_ExamItem.mode == "cross") {
			if (i == 1) {
				checkedFileData.append("0");
			}
			else if (i == 2) {
				checkedFileData.append("90");
			}
			else {
				checkedFileData.append(XY);
			}
		}
		else if (m_ExamItem.mode == "scatter") {
			double averagedAngle = 180.0 / m_ExamItem.num_bscan;
			int curIndex = currIndex / m_ExamItem.bscan_repeat;
			double curAngle = curIndex * averagedAngle;
			checkedFileData.append(QString::number(curAngle));
		}
		else if (m_ExamItem.mode == "single") {
			checkedFileData.append(QString::number(m_Record.angle_of_rotation));
		}
		else {
			checkedFileData.append("0");
		}
		checkedFileData.append("0");//辐射，栅格，网格使用，这里占位
		checkedFileData.append(QString::number(totalProcessed));
		m_checkedFileDatas.insert(index, checkedFileData);
	}
	else
	{
		QFile file(targetPath);
		QFile filePng(pngPath);
		if (file.exists())
		{
			if (file.remove()) {
				qDebug() << "Removed image from screenshot dir:" << targetPath;
			}
			else {
				qWarning() << "Failed to remove image:" << targetPath;
			}
		}
		if (filePng.exists())
		{
			if (filePng.remove()) {
				qDebug() << "Removed image from screenshot dir:" << pngPath;
			}
			else {
				qWarning() << "Failed to remove image:" << pngPath;
			}
		}
		m_checkedFileDatas.remove(index);
	}
}

void ScanStructWidget::slotThreadFinished()
{
	//WaitTimeDialogInstance->CloseWaitTimeDialog();
}

void ScanStructWidget::ResetAllCheckBoxes()
{
	auto widgetList = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
	for (auto* widget : widgetList) {
		if (!widget)
		{
			qWarning() << "Found null DisplayTiffWidget pointer,skipping";
			continue;
		}
		if (widget->parent() == nullptr) {
			qWarning() << "DisplayTiffWidget has no parent, may be deleted, skipping";
			continue;
		}
		QCheckBox* cb = widget->findChild<QCheckBox*>("CheckBox_TiffIndex");
		if (cb) {
			// 阻止信号，避免触发 HandleImageToScreenshotDir
			cb->blockSignals(true);
			cb->setChecked(false);
			cb->blockSignals(false);
		}
	}
	qDebug() << "Reset all checkboxes in ScanStructWidget";
}

void ScanStructWidget::GetExamId(int id)
{
	m_examId = id;
}

void ScanStructWidget::slotImageLoaded(int index, const QPixmap& pixmap, const QString& filePath)
{
	// 检查索引有效性
	if (index < 0 || index >= m_maxPic)
	{
		return;
	}

	if (!tiffWidgetArray[index])
	{
		return;
	}

	// 添加到缓存
	ImageCacheInstance->addCache(filePath, pixmap);

	// 显示图片
	if (tiffWidgetArray[index])
	{
		tiffWidgetArray[index]->SetScaledPixmap(pixmap);
	}
}

void ScanStructWidget::slotImageLoadFailed(int index, const QString& filePath)
{
	if (index < 0 || index >= m_maxPic)
	{
		return;
	}

	if (!tiffWidgetArray[index])
	{
		return;
	}
	qWarning() << "Failed to load image at index" << index << ":" << filePath;
}

void ScanStructWidget::slotAverageImageCalculated(int processedIndex, const QPixmap& pixmap)
{
	// 检查索引有效性
	if (processedIndex < 0 || processedIndex >= m_maxPic)
	{
		return;
	}

	if (!tiffWidgetArray[processedIndex])
	{
		return;
	}

	if (m_processedImageCount == 0)
	{
		return;
	}

	if (processedIndex >= m_processedImageCount)
	{
		return;
	}

	// 存入缓存
	QString cacheKey = QString("averaged_%1_%2").arg(processedIndex).arg(m_averageWindowSize);
	{
		QMutexLocker locker(&m_averagedCacheMutex);
		int maxCacheSize = qMax(100, m_processedImageCount);
		if (m_averagedImageCache.size() >= maxCacheSize)
		{
			QString firstKey = m_averagedImageCache.keys().first();
			m_averagedImageCache.remove(firstKey);
		}
		m_averagedImageCache[cacheKey] = pixmap;
	}

	// 显示图片
	if (tiffWidgetArray[processedIndex])
	{
		tiffWidgetArray[processedIndex]->SetScaledPixmap(pixmap);
		if (processedIndex == m_Index && m_ExamItem.mode == "cross") {
			UpdateLargerTiffColorsByIndex(processedIndex);
		}
	}
}

void ScanStructWidget::slotAverageImageCalculationFailed(int processedIndex)
{
	if (processedIndex < 0 || processedIndex >= m_maxPic)
	{
		return;
	}

	if (!tiffWidgetArray[processedIndex])
	{
		return;
	}

	qWarning() << "Failed to calculate average image at index" << processedIndex;
}

QString ScanStructWidget::GetOriginalImagePath(int index) const
{
	if (m_mode == 0)
	{
		if (index >= 0 && index < m_sortedFileList.size())
		{
			return m_Record.original_file_path + SelectImagePath(m_Record) + "/" + m_sortedFileList[index];
		}
	}
	return QString();
}

QPixmap ScanStructWidget::GetAverageImageByIndex(int processedIndex)
{
	if (!m_isAveragingMode || processedIndex < 0)
		return QPixmap();
	// 防止超出现有平均图总数
	if (m_processedImageCount > 0 && processedIndex >= m_processedImageCount)
		return QPixmap();
	QString cacheKey = QString("averaged_%1_%2").arg(processedIndex).arg(m_averageWindowSize);

	// 检查缓存
	{
		QMutexLocker locker(&m_averagedCacheMutex);
		if (m_averagedImageCache.contains(cacheKey))
		{
			return m_averagedImageCache[cacheKey];
		}
	}

	// 计算原始图像索引列表
	QList<int> originalIndices = CalculateOriginalIndices(processedIndex);
	if (originalIndices.isEmpty())
		return QPixmap();

	// 计算平均图像
	QPixmap averagedPixmap = CalculateAveragedImage(originalIndices);
	if (averagedPixmap.isNull())
		return QPixmap();

	// 存入缓存
	{
		QMutexLocker locker(&m_averagedCacheMutex);
		int maxCacheSize = qMax(100, m_processedImageCount);
		if (m_averagedImageCache.size() >= maxCacheSize)
		{
			QString firstKey = m_averagedImageCache.keys().first();
			m_averagedImageCache.remove(firstKey);
		}
		m_averagedImageCache[cacheKey] = averagedPixmap;
	}

	return averagedPixmap;
}

QPixmap ScanStructWidget::CalculateAveragedImage(const QList<int>& originalIndices)
{
	if (originalIndices.isEmpty())
		return QPixmap();

	std::deque < cv::Mat > images;
	for (int idx : originalIndices)
	{
		QString path = GetOriginalImagePath(idx);
		if (path.isEmpty())
			continue;

		QImage qimg(path);
		if (qimg.isNull())
			continue;

		if (qimg.format() != QImage::Format_Grayscale8)
			qimg = qimg.convertToFormat(QImage::Format_Grayscale8);

		cv::Mat mat(qimg.height(), qimg.width(), CV_8UC1,
			(void*)qimg.constBits(), qimg.bytesPerLine());

		if (!mat.empty())
			images.push_back(mat.clone());
	}

	if (images.size() < 2)  // phaseCorrelate 至少需要 2 帧
		return QPixmap();

	cv::Mat result = scanFuseImagesPhaseAligned(images);  // 调用相位对齐
	if (result.empty())
		return QPixmap();

	return MatToQPixmap(result);
}

QList<int> ScanStructWidget::CalculateOriginalIndices(int processedIndex)
{
	QList<int> indices;
	if (!m_isAveragingMode || m_imageGroups.empty())
		return indices;

	// 确认processedIndex具体属于哪一个组
	int currentGroupIndex = 0;
	int accumulatedProcessedCount = 0;

	for (int i = 0; i < m_imageGroups.size(); ++i)
	{
		if (processedIndex < accumulatedProcessedCount + m_imageGroups[i].processedCount)
		{
			currentGroupIndex = i;
			break;
		}
		accumulatedProcessedCount += m_imageGroups[i].processedCount;
	}

	if (currentGroupIndex >= m_imageGroups.size())
		return indices;

	// 计算在该组内的相对索引
	int relativeProcessedIndex = processedIndex - accumulatedProcessedCount;

	// 计算该组对应的原始图像索引
	const ImageGroup& group = m_imageGroups[currentGroupIndex];
	for (int i = 0; i < m_averageWindowSize; ++i)
	{
		int originalIndex = group.originalStartIndex + relativeProcessedIndex + i;
		if (originalIndex >= group.originalStartIndex &&
			originalIndex < group.originalStartIndex + group.originalCount)
		{
			indices.append(originalIndex);
		}
	}

	return indices;
}

void ScanStructWidget::InitializeImageGroup()
{
	m_imageGroups.clear();

	if (!m_isAveragingMode || m_ExamItem.num_bscan <= 0 || m_ExamItem.bscan_repeat <= 0)
	{
		m_groupCount = 0;
		m_imagesPerGroup = 0;
		m_processedImageCount = 0;
		return;
	}

	// 计算组数和每组图像数量
	m_groupCount = m_ExamItem.num_bscan;
	m_imagesPerGroup = m_ExamItem.bscan_repeat;
	// 原始图像总数
	m_originalImageCount = m_groupCount * m_imagesPerGroup;
	// 初始化每一组的信息
	m_imageGroups.resize(m_groupCount);
	for (int i = 0; i < m_groupCount; ++i)
	{
		m_imageGroups[i].originalStartIndex = i * m_imagesPerGroup;
		m_imageGroups[i].originalCount = m_imagesPerGroup;
		m_imageGroups[i].processedCount = m_imagesPerGroup - m_averageWindowSize + 1;

		if (m_imageGroups[i].processedCount < 0)
		{
			m_imageGroups[i].processedCount = 0;
		}
	}

	// 处理后的图像总数量
	m_processedImageCount = 0;
	for (const auto& group : m_imageGroups)
	{
		m_processedImageCount += group.processedCount;
	}
}

void ScanStructWidget::ClearAveragedImageCache()
{
	QMutexLocker locker(&m_averagedCacheMutex);
	m_averagedImageCache.clear();
}

void ScanStructWidget::RefreshThumbnailList()
{
	if (!m_isAveragingMode)
		return;
	if (m_isCrossDualAxisMode)
		return;
	if (m_timer && m_timer->isActive())
	{
		m_timer->stop();
	}

	InitializeImageGroup();
	int newProcessedCount = m_processedImageCount;

	if (newProcessedCount == 0)
	{
		m_isAveragingMode = false;
		m_groupCount = 0;
		m_imagesPerGroup = 0;
		m_imageGroups.clear();

		if (ui->AxesDisplayWidget)
		{
			ui->AxesDisplayWidget->IsAverageMode(false);
		}
		DestroyAverageCalculatorThreads();
		ClearAveragedImageCache();
		return;
	}
	
	// 如果widget数量需要变化，重新创建widget
	if (m_maxPic != newProcessedCount)
	{
		// 删除所有现有widget
		auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
		for (auto& widget : widgetlist)
		{
			ui->gridLayout->removeWidget(widget);
			delete widget;
			widget = nullptr;
		}

		// 清理spacer
		int lastRow = ui->gridLayout->rowCount() - 1;
		QLayoutItem* item = ui->gridLayout->itemAtPosition(lastRow, 0);
		if (item && item->spacerItem())
		{
			ui->gridLayout->removeItem(item);
			delete item;
		}

		// 重置数组
		for (int i = 0; i < 2000; ++i)
		{
			tiffWidgetArray[i] = nullptr;
		}
		int row;
		int column;
		int totalRows = (newProcessedCount + 1) / 2;
		// 重新创建widget
		for (int i = 0; i < newProcessedCount; ++i)
		{
			if (m_ExamItem.mode == "cross") {
				row = i % totalRows;
				column = (i / totalRows) % 2;
			}
			else {
				row = int(i / 2);
				column = i % 2;
			}
			/*int row = int(i / 2);
			int column = i % 2;*/
			DisplayTiffWidget* tiffWidget = new DisplayTiffWidget(ui->TiffMainWidget);
			tiffWidgetArray[i] = tiffWidget;
			ui->gridLayout->addWidget(tiffWidget, row, column, Qt::AlignTop | Qt::AlignLeft);
			connect(tiffWidget, &DisplayTiffWidget::signalTiffPMClicked,
				this, &ScanStructWidget::slotTiffPMClicked);
			tiffWidget->SetCheckBoxIndex(i);

			if (QCheckBox* cb = tiffWidget->findChild<QCheckBox*>("CheckBox_TiffIndex"))
			{
				connect(cb, &QCheckBox::stateChanged, this, [this, i](int state)
					{
						QString imgPath = GetImagePathByIndex(i);
						if (imgPath.isEmpty())
						{
							return;
						}
						if (state == Qt::Checked) {
							tiffWidgetArray[i]->signalTiffPMClicked(i);
						}
						HandleImageToScreenshotDir(imgPath, state == Qt::Checked,i);
					});
			}
		}
	}

	m_processedImageCount = newProcessedCount;
	m_maxPic = newProcessedCount;

	// 清理平均图像计算线程的任务队列
	for (AverageImageCalculatorThread* thred : m_averageCalculatorThreads)
	{
		if (thred)
		{
			thred->clearTasks();
		}
	}

	ClearAveragedImageCache();
	m_curPicIndex = 0;

	auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
	for (auto widget : widgetlist)
	{
		if (widget)
		{
			widget->clear();
		}
	}
	// 批量预加载可见区域的图像（前20张）
	if (m_isAveragingMode && m_averageCalculatorThreadCount > 0 && !m_averageCalculatorThreads.isEmpty())
	{
		QString recordPath = m_Record.original_file_path + SelectImagePath(m_Record);
		int preloadCount = qMin(20, newProcessedCount);  // 预加载前20张

		for (int i = 0; i < preloadCount; ++i)
		{
			QList<int> originalIndices = CalculateOriginalIndices(i);
			if (!originalIndices.isEmpty())
			{
				AverageImageCalculatorThread* thread = m_averageCalculatorThreads[m_currentCalculatorIndex];
				if (thread)
				{
					thread->addTask(i, m_averageWindowSize,
						originalIndices, recordPath, m_sortedFileList);
					m_currentCalculatorIndex = (m_currentCalculatorIndex + 1) % m_averageCalculatorThreadCount;
				}
			}
		}
	}
	m_timer->start();

	int sliderMaxValue = newProcessedCount > 0 ? newProcessedCount - 1 : 0;
	int curIndex = m_Index >= 0 && m_Index < newProcessedCount ? m_Index : 0;
	emit signalUpdateSliderAndLabel(sliderMaxValue, curIndex);
}

void ScanStructWidget::RefreshLargeImage()
{
	if (!m_isAveragingMode)
		return;
	// 如果当前有大图展示，重新加载
	if (m_Index >= 0 && m_Index < m_processedImageCount)
	{
		UpdateLargerTiffColorsByIndex(m_Index);
		QPixmap averagedPixmap = GetAverageImageByIndex(m_Index);
		if (!averagedPixmap.isNull())
		{
			ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
			ui->LargerTiffWidget->LoadPixmap(averagedPixmap);
			is_first = true;
			// 层线数据处理：平均模式下，使用中心图像的层线数据
			if (m_FlagLargeLayerLine)
			{
				// 计算当前平均图像对应的中心原始索引
				QList<int> originalindices = CalculateOriginalIndices(m_Index);
				if (!originalindices.isEmpty())
				{
					int centerIndex = originalindices.size() / 2;  // 例如窗口=10，中心索引=5
					int centerOriginalIndex = originalindices[centerIndex];

					auto layerData = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
					if (!layerData.empty() && centerOriginalIndex < layerData.size() && centerOriginalIndex >= 0)
					{
						auto data = layerData[centerOriginalIndex];
						std::vector<int> Thickness;
						//最上面层
						auto ILM = data[ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()];
						//最下面层
						auto BM = data[ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()];

						for (int i = 0; i < ILM.size(); i++)
						{
							// 最上层和最下层的距离  单位um
							auto Distance = std::abs(BM[i] - ILM[i]) * 0.0033 * 1000;
							Thickness.push_back(Distance);
						}

						ui->AxesDisplayWidget->SetThicknessVec(Thickness);
						ui->AxesDisplayWidget->DrawCustomTrendGraph();
						ui->AxesDisplayWidget->SetAllThicknessVec(data);

						ui->LargerTiffWidget->SetLayerLine(data);
					}
				}
			}
		}
	}
}

void ScanStructWidget::OnAverageWindowSizeChanged(int newWindowSize)
{
	if (!m_isAveragingMode) return;

	if (newWindowSize < 2 || newWindowSize > m_imagesPerGroup)
	{
		if (ui->AxesDisplayWidget)
			ui->AxesDisplayWidget->SetAverageWindowSize(m_averageWindowSize);
		return;
	}

	int testProcessedPerGroup = m_imagesPerGroup - newWindowSize + 1;
	if (testProcessedPerGroup < 1)
	{
		if (ui->AxesDisplayWidget)
			ui->AxesDisplayWidget->SetAverageWindowSize(m_averageWindowSize);
		return;
	}

	m_averageWindowSize = newWindowSize;
	if (m_crossSwitchSpinBox) m_crossSwitchSpinBox->setValue(m_averageWindowSize);

	// 窗口大小变了，十字双轴缓存全部失效
	{
		QMutexLocker locker(&m_crossAxisCacheMutex);
		m_crossAxisImageCache.clear();
	}

	if (m_isCrossDualAxisMode) {
		RearrangeThumbnailsForCrossDualAxisMode();
		if (m_maxPic > 0) {
			if (m_Index < 0 || m_Index >= m_maxPic) m_Index = 0;
			UpdateCrossDualAxisImages(m_Index);
			emit signalUpdateSliderAndLabel(m_maxPic - 1, m_Index);
		}
	}
	else {
		RefreshThumbnailList();
	}

	if (m_Index >= 0 && m_Index < m_processedImageCount) {
		UpdateLargerTiffColorsByIndex(m_Index);
	}
	RefreshLargeImage();
}
int ScanStructWidget::CalculateOptimalThreadCount() const
{
	if (!m_isAveragingMode)
		return 1;

	int cpuCores = QThread::idealThreadCount();
	if (cpuCores <= 0)
		cpuCores = 4;

	int imageCount = m_processedImageCount;
	int threadCount = 1;

	if (imageCount < 20)
	{
		threadCount = 1;
	}
	//else if (imageCount < 100)
	//{
	//	threadCount = qMin(4, cpuCores / 2);
	//}
	else
	{
		threadCount = qMin(8, cpuCores - 1);
	}

	return qBound(1, threadCount, cpuCores);
}

void ScanStructWidget::CreateAverageCalculatorThreads()
{
	// 如果线程已经创建，直接返回
	if (m_averageCalculatorThreadCount > 0 && !m_averageCalculatorThreads.isEmpty())
	{
		DestroyAverageCalculatorThreads();
	}

	// 根据模式和数据量动态计算线程数
	int idealThreadCount = CalculateOptimalThreadCount();

	// 确保线程数在合理范围内
	idealThreadCount = qBound(1, idealThreadCount, QThread::idealThreadCount());

	m_averageCalculatorThreadCount = idealThreadCount;
	m_currentCalculatorIndex = 0;

	qDebug() << "Creating" << m_averageCalculatorThreadCount << "average calculator threads for mode:"
		<< m_ExamItem.mode << "processedCount:" << m_processedImageCount;

	for (int i = 0; i < m_averageCalculatorThreadCount; ++i)
	{
		AverageImageCalculatorThread* calcThread = new AverageImageCalculatorThread(this);
		connect(calcThread, &AverageImageCalculatorThread::averageImageCalculated,
			this, &ScanStructWidget::slotAverageImageCalculated, Qt::QueuedConnection);
		connect(calcThread, &AverageImageCalculatorThread::calculationFailed,
			this, &ScanStructWidget::slotAverageImageCalculationFailed, Qt::QueuedConnection);
		calcThread->start();
		m_averageCalculatorThreads.append(calcThread);
	}
}

void ScanStructWidget::DestroyAverageCalculatorThreads()
{
	// 停止并清理平均图像计算线程
	for (AverageImageCalculatorThread* thread : m_averageCalculatorThreads)
	{
		if (thread)
		{
			thread->stopThread();
			thread->wait(1000);
			delete thread;
		}
	}
	m_averageCalculatorThreads.clear();
	m_averageCalculatorThreadCount = 0;
	m_currentCalculatorIndex = 0;
}

cv::Mat ScanStructWidget::QImageToMat(const QImage& qimg)
{
	if (qimg.isNull())
		return cv::Mat();

	QImage image = qimg;
	if (image.format() != QImage::Format_Grayscale8)
	{
		image = image.convertToFormat(QImage::Format_Grayscale8);
	}

	cv::Mat mat(image.height(), image.width(), CV_8UC1, (void*)image.constBits(), image.bytesPerLine());

	return mat.clone();				// 深拷贝，避免QImage释放后数据失效
}

QImage ScanStructWidget::MatToQImage(const cv::Mat& mat)
{
	if (mat.empty())
		return QImage();

	QImage image;

	if (mat.type() == CV_8UC1)
	{
		// 灰度图：直接使用灰度格式
		image = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
		// 深拷贝，避免 cv::Mat 数据释放后图像数据无效
		image = image.copy();
	}
	else if (mat.type() == CV_8UC3)
	{
		// 彩色图：OpenCV 默认 BGR 顺序，需要转换为 RGB
		cv::Mat rgbMat;
		cv::cvtColor(mat, rgbMat, cv::COLOR_BGR2RGB);
		image = QImage(rgbMat.data, rgbMat.cols, rgbMat.rows, rgbMat.step, QImage::Format_RGB888);
		image = image.copy();
	}
	else
	{
		// 其他类型（如 CV_32F）可以先转换为 CV_8U
		cv::Mat converted;
		mat.convertTo(converted, CV_8U, 255.0);
		if (converted.type() == CV_8UC1)
		{
			image = QImage(converted.data, converted.cols, converted.rows, converted.step, QImage::Format_Grayscale8);
			image = image.copy();
		}
		else if (converted.type() == CV_8UC3)
		{
			cv::Mat rgbMat;
			cv::cvtColor(converted, rgbMat, cv::COLOR_BGR2RGB);
			image = QImage(rgbMat.data, rgbMat.cols, rgbMat.rows, rgbMat.step, QImage::Format_RGB888);
			image = image.copy();
		}
		else
		{
			qWarning() << "Unsupported cv::Mat type for conversion to QImage";
			return QImage();
		}
	}

	return image;
}

cv::Mat ScanStructWidget::QPixmapToMat(const QPixmap& pixmap)
{
	if (pixmap.isNull())
		return cv::Mat();

	// 将 QPixmap 转换为 QImage
	QImage image = pixmap.toImage();

	// 确保图像为 8 位灰度格式
	if (image.format() != QImage::Format_Grayscale8)
	{
		image = image.convertToFormat(QImage::Format_Grayscale8);
	}

	// 构造 cv::Mat，共享 QImage 的数据（但随后 clone 深拷贝）
	cv::Mat mat(image.height(), image.width(), CV_8UC1,
		(void*)image.constBits(), image.bytesPerLine());

	// 深拷贝，避免 QImage 释放后数据失效
	return mat.clone();
}

QPixmap ScanStructWidget::MatToQPixmap(const cv::Mat& mat)
{
	if(mat.empty())
		return QPixmap();
	
	QImage img;
	if (mat.type() == CV_8UC1)
	{
		img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
		img = img.copy();			// 深拷贝
	}
	else if (mat.type() == CV_8UC3)
	{
		img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
		img = img.rgbSwapped();		// BGR转RGB
		img = img.copy();			// 深拷贝
	}
	else
	{
		// 转换其他格式
		cv::Mat converted;
		mat.convertTo(converted, CV_8UC1);
		img = QImage(converted.data, converted.cols, converted.rows, converted.step, QImage::Format_Grayscale8);
		img = img.copy();			// 深拷贝
	}

	return QPixmap::fromImage(img);
}

cv::Mat ScanStructWidget::AverageImages(const std::vector<cv::Mat>& images)
{
	if(images.empty())
		return cv::Mat();
	
	// 检查所有图像尺寸是否一致
	cv::Size firstSize = images[0].size();
	for (const auto& img : images)
	{
		if (img.size() != firstSize)
		{
			qWarning() << "Image sizes don't match, cannot average";
			return cv::Mat();
		}
	}

	// 创建累加矩阵（浮点精度）
	cv::Mat sum = cv::Mat::zeros(firstSize, CV_32F);
	// 累加所有图像
	for (const auto& img : images)
	{
		cv::Mat floatImg;
		img.convertTo(floatImg, CV_32F);
		sum += floatImg;
	}
	// 计算平均值
	sum /= static_cast<float>(images.size());

	// 转换回8位
	cv::Mat result;
	sum.convertTo(result, CV_8U);

	return result;
}

void ScanStructWidget::slotAverageWindowSizeChanged(int windowSize)
{
	OnAverageWindowSizeChanged(windowSize);
}

void ScanStructWidget::slotEnfaceVerticalLineXChanged(int x)
{
	//if (m_ExamItem.mode != "cross")
	//	return;
	if (m_isUpdatingVerticalLine)
		return;  // 防止循环触发
	// 将 enface 坐标映射到统一竖线坐标
	int xUnified = mapEnfaceXToUnifiedX(x);

	if (m_unifiedVerticalLine && m_unifiedVerticalLine->isVisible())
	{
		m_isUpdatingVerticalLine = true;
		m_unifiedVerticalLine->setLineX(xUnified);
		m_isUpdatingVerticalLine = false;
		SaveLinePositionsToIni();
	}
}

void ScanStructWidget::slotLargerTiffVerticalLineXChanged(int x)
{
	if (m_isUpdatingVerticalLine)
		return;  // 防止循环触发

	// 将 LargerTiffOperaWidget 竖线X坐标映射到 m_EnfaceLabel 竖线X坐标
	int xEnface = mapLargerTiffXToEnfaceX(x);

	// 将 LargerTiffOperaWidget 竖线X坐标映射到 Axes 竖线X坐标
	int xAxes = mapLargerTiffXToAxesX(x);

	// 更新 m_EnfaceLabel 中的竖线位置
	if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
	{
		m_isUpdatingVerticalLine = true;
		m_enfaceLabelVerticalLine->setLineX(xEnface);
		m_isUpdatingVerticalLine = false;
	}
	SaveLinePositionsToIni();
}

void ScanStructWidget::slotEnfaceHorizontalLineYChanged(int y)
{
	if (m_ExamItem.mode != "3D")
		return;
	// 将横线Y坐标映射到图片索引
	int imageIndex = mapEnfaceYToImageIndex(y);

	// 如果索引有效且与当前索引不同，则加载对应的图片
	if (imageIndex >= 0 && imageIndex < m_maxPic && imageIndex != m_Index)
	{
		emit signalPausePlay();
		// 调用 slotTiffPMClicked 来加载对应的图片
		slotTiffPMClicked(imageIndex);
	}
}

void ScanStructWidget::slotAxesVerticalLineXChanged(int x)
{
	if (m_isUpdatingAxesVerticalLine)
		return;  // 防止循环触发

	// 将 Axes 竖线位置映射到 LargerTiff 竖线位置
	if (m_LargerTiffOperaWidgetVerticalLine && m_LargerTiffOperaWidgetVerticalLine->isVisible())
	{
		int xLargerTiff = mapAxesXToLargerTiffX(x);

		m_isUpdatingAxesVerticalLine = true;
		m_LargerTiffOperaWidgetVerticalLine->setLineX(xLargerTiff);
		m_isUpdatingAxesVerticalLine = false;
	}
}

void ScanStructWidget::slotUnifiedVerticalLineXChanged(int x)
{
	if (m_isUpdatingVerticalLine)
		return;

	// 将统一竖线坐标映射到 enface 坐标
	int xEnface = mapUnifiedXToEnfaceX(x);

	//if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
	if (m_enfaceLabelVerticalLine)
	{
		m_isUpdatingVerticalLine = true;
		m_enfaceLabelVerticalLine->setLineX(xEnface);
		m_isUpdatingVerticalLine = false;
	}
	if (m_ExamItem.mode == "cross") {
		int yEnface = mapUnifiedXToEnfaceY(x);
		//if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible())
		if (m_enfaceLabelHorizontalLine)
		{
			m_isUpdatingVerticalLine = true;
			m_enfaceLabelHorizontalLine->setLineY(yEnface);
			m_isUpdatingVerticalLine = false;
		}
	}
	SaveLinePositionsToIni();
}
// m_EnfaceLabel竖线X坐标映射到LargerTiffOperaWidget竖线X坐标
int ScanStructWidget::mapEnfaceXToLargerTiffX(int xEnface) const
{
	if (!m_EnfaceLabel || !m_largerTiffWidgetX) return 0;

	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull()) return 0;

	int enfaceImageWidth = enfacePixmap.width();
	int enfaceLabelWidth = m_EnfaceLabel->width();
	if (enfaceImageWidth <= 0) return 0;

	int enfaceOffsetX = (enfaceLabelWidth - enfaceImageWidth) / 2;
	int xInEnfaceImage = xEnface - enfaceOffsetX;
	xInEnfaceImage = qBound(0, xInEnfaceImage, enfaceImageWidth);

	double ratio = static_cast<double>(xInEnfaceImage) / enfaceImageWidth;

	QGraphicsView* view = m_largerTiffWidgetX->findChild<QGraphicsView*>();
	if (!view) return 0;
	QGraphicsScene* scene = view->scene();
	if (!scene) return 0;

	// 显式查找 QGraphicsPixmapItem，避免 scene 中有其他 item 时取错
	QGraphicsPixmapItem* pixmapItem = nullptr;
	for (QGraphicsItem* item : scene->items()) {
		if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
			break;
	}
	if (!pixmapItem || pixmapItem->pixmap().isNull()) return 0;

	QRectF sceneRect = pixmapItem->sceneBoundingRect();
	QPointF topLeft = view->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = view->mapFromScene(sceneRect.bottomRight());

	int displayedWidth = qAbs(bottomRight.x() - topLeft.x());
	int offsetX = qMin(topLeft.x(), bottomRight.x());

	if (displayedWidth <= 0) return offsetX;

	int xLarger = offsetX + static_cast<int>(ratio * displayedWidth);
	return qBound(offsetX, xLarger, offsetX + displayedWidth);
}

// LargerTiffOperaWidget竖线X坐标映射到m_EnfaceLabel竖线X坐标
int ScanStructWidget::mapLargerTiffXToEnfaceX(int xLarger) const
{
	if (!m_EnfaceLabel || !m_largerTiffWidgetX) return 0;

	QGraphicsView* view = m_largerTiffWidgetX->findChild<QGraphicsView*>();
	if (!view) return 0;
	QGraphicsScene* scene = view->scene();
	if (!scene || scene->items().isEmpty()) return 0;

	// 显式查找 QGraphicsPixmapItem，避免 scene 中有其他 item 时取错
	QGraphicsPixmapItem* pixmapItem = nullptr;
	for (QGraphicsItem* item : scene->items()) {
		if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
			break;
	}
	if (!pixmapItem || pixmapItem->pixmap().isNull()) return 0;

	QRectF sceneRect = pixmapItem->sceneBoundingRect();
	QPointF topLeft = view->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = view->mapFromScene(sceneRect.bottomRight());

	int displayedWidth = qAbs(bottomRight.x() - topLeft.x());
	int offsetX = qMin(topLeft.x(), bottomRight.x());
	if (displayedWidth <= 0) return 0;

	double ratio = static_cast<double>(xLarger - offsetX) / displayedWidth;
	ratio = qBound(0.0, ratio, 1.0);

	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull()) return 0;
	int enfaceImageWidth = enfacePixmap.width();
	int enfaceLabelWidth = m_EnfaceLabel->width();
	if (enfaceImageWidth <= 0) return 0;

	int enfaceOffsetX = (enfaceLabelWidth - enfaceImageWidth) / 2;
	int xInEnfaceImage = static_cast<int>(ratio * enfaceImageWidth);
	return enfaceOffsetX + xInEnfaceImage;
}

int ScanStructWidget::mapEnfaceYToImageIndex(int yEnface) const
{
	if (!m_EnfaceLabel || m_maxPic <= 0)
		return 0;

	// 获取 m_EnfaceLabel 中图像的实际显示范围
	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull())
		return 0;

	int imageHeight = enfacePixmap.height();
	int labelHeight = m_EnfaceLabel->height();
	int labelWidth = m_EnfaceLabel->width();

	// 计算图像在label中的偏移（居中显示）
	int offsetY = (labelHeight - imageHeight) / 2;

	// 将 yEnface 转换为相对于图像内部的坐标
	int yInImage = yEnface - offsetY;

	// 边界保护
	if (yInImage < 0) yInImage = 0;
	if (yInImage > imageHeight) yInImage = imageHeight;

	// 将图像内的Y坐标映射到图片索引
	// 假设图像高度对应 m_maxPic 张图片
	// 每张图片在图像中占据的高度 = imageHeight / m_maxPic
	if (imageHeight <= 0 || m_maxPic  <= 0)
		return 0;

	double ratio = static_cast<double>(yInImage) / imageHeight;
	int index = qRound(ratio * (m_maxPic - 1));

	// 边界保护
	return qBound(0, index, m_maxPic - 1);
}


void ScanStructWidget::mapImageIndexToEnfaceY(int index)
{
	if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible() && m_maxPic > 0)
	{
		QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
		if (!enfacePixmap.isNull())
		{
			int imageHeight = enfacePixmap.height();
			int labelHeight = m_EnfaceLabel->height();
			int offsetY = (labelHeight - imageHeight) / 2;

			// 将图片索引映射回Y坐标
			double ratio = static_cast<double>(index) / (m_maxPic - 1);
			int yInImage = qRound(ratio * imageHeight);
			int yEnface = offsetY + yInImage;

			// 更新横线位置（不触发信号，避免循环）
			m_enfaceLabelHorizontalLine->blockSignals(true);
			m_enfaceLabelHorizontalLine->setLineY(yEnface);
			m_enfaceLabelHorizontalLine->blockSignals(false);
			m_enfaceLabelHorizontalLine->update();
		}
	}
}

// 将LargerTiff的X坐标映射到Axes的X坐标
int ScanStructWidget::mapLargerTiffXToAxesX(int xLargerTiff) const
{
	if (!ui->AxesDisplayWidget || !ui->LargerTiffWidget)
		return 0;

	QGraphicsView* graphicsView = ui->LargerTiffWidget->findChild<QGraphicsView*>();
	if (!graphicsView)
		return 0;

	QGraphicsScene* scene = graphicsView->scene();
	if (!scene || scene->items().isEmpty())
		return 0;

	// 显式查找 QGraphicsPixmapItem
	QGraphicsPixmapItem* pixmapItem = nullptr;
	for (QGraphicsItem* item : scene->items()) {
		if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
			break;
	}
	if (!pixmapItem || pixmapItem->pixmap().isNull())
		return 0;

	QRectF sceneRect = pixmapItem->sceneBoundingRect();
	QPointF topLeft = graphicsView->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = graphicsView->mapFromScene(sceneRect.bottomRight());

	int largerTiffDisplayLeft = qMin(topLeft.x(), bottomRight.x());
	int largerTiffDisplayRight = qMax(topLeft.x(), bottomRight.x());
	int largerTiffDisplayWidth = largerTiffDisplayRight - largerTiffDisplayLeft;

	if (largerTiffDisplayWidth <= 0)
		return (largerTiffDisplayLeft + largerTiffDisplayRight) / 2;

	double ratio = 0.5;
	if (xLargerTiff >= largerTiffDisplayLeft && xLargerTiff <= largerTiffDisplayRight)
	{
		ratio = static_cast<double>(xLargerTiff - largerTiffDisplayLeft) / largerTiffDisplayWidth;
	}
	else if (xLargerTiff < largerTiffDisplayLeft)
	{
		ratio = 0.0;
	}
	else
	{
		ratio = 1.0;
	}

	int axesWidth = ui->AxesDisplayWidget->viewport()->width();
	int axesDrawAreaLeft = 40;
	int axesDrawAreaRight = axesWidth - 40;
	int axesDrawAreaWidth = axesDrawAreaRight - axesDrawAreaLeft;

	int xAxes = axesDrawAreaLeft + qRound(ratio * axesDrawAreaWidth);

	return qBound(axesDrawAreaLeft, xAxes, axesDrawAreaRight);
}

// 将Axes的X坐标映射到LargerTiff的X坐标
int ScanStructWidget::mapAxesXToLargerTiffX(int xAxes) const
{
	if (!ui->AxesDisplayWidget || !ui->LargerTiffWidget)
		return 0;

	int axesWidth = ui->AxesDisplayWidget->viewport()->width();
	int axesDrawAreaLeft = 40;
	int axesDrawAreaRight = axesWidth - 40;
	int axesDrawAreaWidth = axesDrawAreaRight - axesDrawAreaLeft;

	double ratio = 0.5;
	if (xAxes >= axesDrawAreaLeft && xAxes <= axesDrawAreaRight)
	{
		ratio = static_cast<double>(xAxes - axesDrawAreaLeft) / axesDrawAreaWidth;
	}
	else if (xAxes < axesDrawAreaLeft)
	{
		ratio = 0.0;
	}
	else
	{
		ratio = 1.0;
	}

	QGraphicsView* graphicsView = ui->LargerTiffWidget->findChild<QGraphicsView*>();
	if (!graphicsView)
		return 0;

	QGraphicsScene* scene = graphicsView->scene();
	if (!scene || scene->items().isEmpty())
		return 0;

	// 显式查找 QGraphicsPixmapItem
	QGraphicsPixmapItem* pixmapItem = nullptr;
	for (QGraphicsItem* item : scene->items()) {
		if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
			break;
	}
	if (!pixmapItem || pixmapItem->pixmap().isNull())
		return 0;

	QRectF sceneRect = pixmapItem->sceneBoundingRect();
	QPointF topLeft = graphicsView->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = graphicsView->mapFromScene(sceneRect.bottomRight());

	int largerTiffDisplayLeft = qMin(topLeft.x(), bottomRight.x());
	int largerTiffDisplayRight = qMax(topLeft.x(), bottomRight.x());
	int largerTiffDisplayWidth = largerTiffDisplayRight - largerTiffDisplayLeft;

	if (largerTiffDisplayWidth <= 0)
		return (largerTiffDisplayLeft + largerTiffDisplayRight) / 2;

	int xLargerTiff = largerTiffDisplayLeft + qRound(ratio * largerTiffDisplayWidth);

	return qBound(largerTiffDisplayLeft, xLargerTiff, largerTiffDisplayRight);
}

int ScanStructWidget::mapEnfaceXToUnifiedX(int xEnface) const
{
	if (!m_enfaceLabelVerticalLine || !m_unifiedVerticalLine || !m_EnfaceLabel)
		return 0;

	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull())
		return 0;

	int enfaceImageWidth = enfacePixmap.width();
	int enfaceLabelWidth = m_EnfaceLabel->width();
	if (enfaceImageWidth <= 0)
		return 0;

	int enfaceOffsetX = (enfaceLabelWidth - enfaceImageWidth) / 2;
	int xInEnfaceImage = xEnface - enfaceOffsetX;
	xInEnfaceImage = qBound(0, xInEnfaceImage, enfaceImageWidth);

	double ratio = static_cast<double>(xInEnfaceImage) / enfaceImageWidth;

	int minX = m_unifiedVerticalLine->getMinX();
	int maxX = m_unifiedVerticalLine->getMaxX();
	int range = maxX - minX;

	if (range <= 0)
		return minX;

	return minX + static_cast<int>(ratio * range);
}

int ScanStructWidget::mapUnifiedXToEnfaceX(int xUnified) const
{
	if (!m_enfaceLabelVerticalLine || !m_unifiedVerticalLine || !m_EnfaceLabel)
		return 0;

	int minX = m_unifiedVerticalLine->getMinX();
	int maxX = m_unifiedVerticalLine->getMaxX();
	int range = maxX - minX;

	if (range <= 0)
		return 0;

	double ratio = static_cast<double>(xUnified - minX) / range;
	ratio = qBound(0.0, ratio, 1.0);

	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull())
		return 0;

	double enfaceImageWidth = enfacePixmap.width();
	double enfaceLabelWidth = m_EnfaceLabel->width();

	if (enfaceImageWidth <= 0)
		return 0;

	double enfaceOffsetX = (enfaceLabelWidth - enfaceImageWidth) / 2.0;
	double xInEnfaceImage = static_cast<double>(ratio * enfaceImageWidth);

	return enfaceOffsetX + xInEnfaceImage;
}

int ScanStructWidget::mapUnifiedXToEnfaceY(int xUnified) const
{
	if (!m_unifiedVerticalLine || !m_enfaceLabelHorizontalLine)
		return 0;

	int minX = m_unifiedVerticalLine->getMinX();
	int maxX = m_unifiedVerticalLine->getMaxX();
	int rangeX = maxX - minX;

	if (rangeX <= 0)
		return 0;

	double ratio = static_cast<double>(xUnified - minX) / rangeX;
	ratio = qBound(0.0, ratio, 1.0);

	int minY = m_enfaceLabelHorizontalLine->getMinY();
	int maxY = m_enfaceLabelHorizontalLine->getMaxY();
	int rangeY = maxY - minY;

	if (rangeY <= 0)
		return minY;

	return minY + static_cast<int>(ratio * rangeY);
}

int ScanStructWidget::mapEnfaceYToLargerTiffX(int yEnface) const
{
	if (!m_EnfaceLabel || !m_largerTiffWidgetY) return 0;

	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull()) return 0;

	int enfaceImageHeight = enfacePixmap.height();
	int enfaceLabelHeight = m_EnfaceLabel->height();
	if (enfaceImageHeight <= 0) return 0;

	int enfaceOffsetY = (enfaceLabelHeight - enfaceImageHeight) / 2;
	int yInEnfaceImage = yEnface - enfaceOffsetY;
	yInEnfaceImage = qBound(0, yInEnfaceImage, enfaceImageHeight);

	double ratio = static_cast<double>(yInEnfaceImage) / enfaceImageHeight;

	QGraphicsView* view = m_largerTiffWidgetY->findChild<QGraphicsView*>();
	if (!view) return 0;
	QGraphicsScene* scene = view->scene();
	if (!scene) return 0;

	QGraphicsPixmapItem* pixmapItem = nullptr;
	for (QGraphicsItem* item : scene->items()) {
		if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
			break;
	}
	if (!pixmapItem || pixmapItem->pixmap().isNull()) return 0;

	QRectF sceneRect = pixmapItem->sceneBoundingRect();
	QPointF topLeft = view->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = view->mapFromScene(sceneRect.bottomRight());
	int displayedWidth = qAbs(bottomRight.x() - topLeft.x());
	int offsetX = qMin(topLeft.x(), bottomRight.x());

	if (displayedWidth <= 0) return offsetX;
	int xLarger = offsetX + static_cast<int>(ratio * displayedWidth);
	return qBound(offsetX, xLarger, offsetX + displayedWidth);
}

int ScanStructWidget::mapLargerTiffXToEnfaceY(int xLarger) const
{
	if (!m_EnfaceLabel || !m_largerTiffWidgetY) return 0;

	QGraphicsView* view = m_largerTiffWidgetY->findChild<QGraphicsView*>();
	if (!view) return 0;
	QGraphicsScene* scene = view->scene();
	if (!scene || scene->items().isEmpty()) return 0;

	// 显式查找 QGraphicsPixmapItem
	QGraphicsPixmapItem* pixmapItem = nullptr;
	for (QGraphicsItem* item : scene->items()) {
		if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
			break;
	}
	if (!pixmapItem || pixmapItem->pixmap().isNull()) return 0;

	QRectF sceneRect = pixmapItem->sceneBoundingRect();
	QPointF topLeft = view->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = view->mapFromScene(sceneRect.bottomRight());
	int displayedWidth = qAbs(bottomRight.x() - topLeft.x());
	int offsetX = qMin(topLeft.x(), bottomRight.x());

	if (displayedWidth <= 0) return 0;
	double ratio = static_cast<double>(xLarger - offsetX) / displayedWidth;
	ratio = qBound(0.0, ratio, 1.0);

	QPixmap enfacePixmap = m_EnfaceLabel->pixmap();
	if (enfacePixmap.isNull()) return 0;
	int enfaceImageHeight = enfacePixmap.height();
	int enfaceLabelHeight = m_EnfaceLabel->height();
	int enfaceOffsetY = (enfaceLabelHeight - enfaceImageHeight) / 2;
	int yInEnfaceImage = static_cast<int>(ratio * enfaceImageHeight);
	return enfaceOffsetY + yInEnfaceImage;
}

int ScanStructWidget::mapRange(int x1, int min1, int max1, int min2, int max2) const
{
	if (min1 >= max1) {
		// 源范围无效，返回目标范围的中点（或其他默认值）
		return (min2 + max2) / 2;
	}
	// 计算比例，限定在 [0, 1] 内
	double ratio = static_cast<double>(x1 - min1) / (max1 - min1);
	ratio = qBound(0.0, ratio, 1.0);
	// 计算目标值并四舍五入取整
	int result = min2 + qRound(ratio * (max2 - min2));
	// 确保结果在目标范围内（超出边界时裁剪）
	return qBound(min2, result, max2);
}

void ScanStructWidget::updateUnifiedVerticalLinePosition()
{
	if (!m_unifiedVerticalLine || !ui->LargerTiffMainWidget)
		return;

	QRect widgetRect = ui->LargerTiffMainWidget->rect();
	m_unifiedVerticalLine->setGeometry(widgetRect);

	int minValidX, maxValidX;
	int minValidY, maxValidY;

	if (m_isCompactDualEyeLayout && ui->LargerTiffWidget)
	{
		QGraphicsView* graphicsView = ui->LargerTiffWidget->findChild<QGraphicsView*>();
		if (graphicsView && graphicsView->scene())
		{
			QGraphicsPixmapItem* pixmapItem = nullptr;
			for (QGraphicsItem* item : graphicsView->scene()->items())
			{
				if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
					break;
			}

			if (pixmapItem && !pixmapItem->pixmap().isNull())
			{
				QRectF sceneRect = pixmapItem->sceneBoundingRect();
				QPoint vpLeft = graphicsView->mapFromScene(sceneRect.topLeft());
				QPoint vpRight = graphicsView->mapFromScene(sceneRect.bottomRight());

				QPoint gLeft = graphicsView->viewport()->mapToGlobal(vpLeft);
				QPoint gRight = graphicsView->viewport()->mapToGlobal(vpRight);

				QPoint mLeft = ui->LargerTiffMainWidget->mapFromGlobal(gLeft);
				QPoint mRight = ui->LargerTiffMainWidget->mapFromGlobal(gRight);

				minValidX = qMin(mLeft.x(), mRight.x());
				maxValidX = qMax(mLeft.x(), mRight.x());
			}
			else
			{
				if (graphicsView)
				{
					QPoint gvGlobal = graphicsView->mapToGlobal(QPoint(0, 0));
					QPoint gvMain = ui->LargerTiffMainWidget->mapFromGlobal(gvGlobal);
					minValidX = gvMain.x();
					maxValidX = gvMain.x() + graphicsView->width();
				}
				else
				{
					QRect tiffGeo = ui->LargerTiffWidget->geometry();
					minValidX = tiffGeo.left();
					maxValidX = tiffGeo.right();
				}
			}
		}
		else
		{
			if (graphicsView)
			{
				QPoint gvGlobal = graphicsView->mapToGlobal(QPoint(0, 0));
				QPoint gvMain = ui->LargerTiffMainWidget->mapFromGlobal(gvGlobal);
				minValidX = gvMain.x();
				maxValidX = gvMain.x() + graphicsView->width();
			}
			else
			{
				QRect tiffGeo = ui->LargerTiffWidget->geometry();
				minValidX = tiffGeo.left();
				maxValidX = tiffGeo.right();
			}
		}
		minValidY = 0;
		maxValidY = widgetRect.height();
	}
	else
	{
		QGraphicsView* graphicsView = ui->LargerTiffWidget->findChild<QGraphicsView*>();
		if (graphicsView && graphicsView->scene())
		{
			QGraphicsPixmapItem* pixmapItem = nullptr;
			for (QGraphicsItem* item : graphicsView->scene()->items())
			{
				if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
					break;
			}

			if (pixmapItem && !pixmapItem->pixmap().isNull())
			{
				QRectF sceneRect = pixmapItem->sceneBoundingRect();
				QPoint vpLeft = graphicsView->mapFromScene(sceneRect.topLeft());
				QPoint vpRight = graphicsView->mapFromScene(sceneRect.bottomRight());

				QPoint gLeft = graphicsView->viewport()->mapToGlobal(vpLeft);
				QPoint gRight = graphicsView->viewport()->mapToGlobal(vpRight);

				QPoint mLeft = ui->LargerTiffMainWidget->mapFromGlobal(gLeft);
				QPoint mRight = ui->LargerTiffMainWidget->mapFromGlobal(gRight);

				minValidX = qMin(mLeft.x(), mRight.x());
				maxValidX = qMax(mLeft.x(), mRight.x());
			}
			else
			{
				QPoint gvGlobal = graphicsView->mapToGlobal(QPoint(0, 0));
				QPoint gvMain = ui->LargerTiffMainWidget->mapFromGlobal(gvGlobal);
				minValidX = gvMain.x();
				maxValidX = gvMain.x() + graphicsView->width();
			}
		}
		else
		{
			if (graphicsView)
			{
				QPoint gvGlobal = graphicsView->mapToGlobal(QPoint(0, 0));
				QPoint gvMain = ui->LargerTiffMainWidget->mapFromGlobal(gvGlobal);
				minValidX = gvMain.x();
				maxValidX = gvMain.x() + graphicsView->width();
			}
			else
			{
				QRect tiffGeo = ui->LargerTiffWidget->geometry();
				minValidX = tiffGeo.left();
				maxValidX = tiffGeo.right();
			}
		}
		minValidY = 17;
		maxValidY = widgetRect.height() - 58;
	}

	int validRange = maxValidX - minValidX;
	if (validRange < 0) validRange = 0;

	// 只更新可拖动范围，不改动 lineX
	m_unifiedVerticalLine->setXRange(minValidX, maxValidX);
	m_unifiedVerticalLine->setYRange(minValidY, maxValidY);
	m_unifiedVerticalLine->addPassThroughTarget(ui->AxesDisplayWidget);  // 添加第一个
	m_unifiedVerticalLine->addPassThroughTarget(ui->LargerTiffWidget);  // 添加第二个
	//m_unifiedVerticalLine->setPassThroughTarget(ui->AxesDisplayWidget);

	// ---------- 只有从未同步过初始位置时，才从 enface 取 ----------
	if (!m_unifiedLinePosInitialized)
	{
		bool synced = false;

		if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
		{
			int xEnface = m_enfaceLabelVerticalLine->getLineX();
			int minX = m_enfaceLabelVerticalLine->getMinX();
			int maxX = m_enfaceLabelVerticalLine->getMaxX();
			if (maxX > minX)
			{
				double ratio = static_cast<double>(xEnface - minX) / (maxX - minX);
				ratio = qBound(0.0, ratio, 1.0);
				int newX = minValidX + static_cast<int>(ratio * validRange);
				m_unifiedVerticalLine->setLineX(newX);
				synced = true;
			}
		}
		else if (!m_isCrossDualAxisMode && m_ExamItem.mode == "cross"
			&& m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible())
		{
			int yEnface = m_enfaceLabelHorizontalLine->getLineY();
			int minY = m_enfaceLabelHorizontalLine->getMinY();
			int maxY = m_enfaceLabelHorizontalLine->getMaxY();
			if (maxY > minY)
			{
				double ratio = static_cast<double>(yEnface - minY) / (maxY - minY);
				ratio = qBound(0.0, ratio, 1.0);
				int newX = minValidX + static_cast<int>(ratio * validRange);
				m_unifiedVerticalLine->setLineX(newX);
				synced = true;
			}
		}

		if (!synced)
		{
			m_unifiedVerticalLine->setLineX(minValidX + validRange / 2);
		}

		m_unifiedLinePosInitialized = true;   // 标记已完成初始同步
	}
	else
	{
		// 已经初始化过：只把当前 lineX 限制在新的有效范围内即可
		int curX = m_unifiedVerticalLine->getLineX();
		curX = qBound(minValidX, curX, maxValidX);
		m_unifiedVerticalLine->setLineX(curX);
	}

	m_unifiedVerticalLine->raise();
	//SaveLinePositionsToIni();
}

void ScanStructWidget::ensureVerticalLineConnections()
{
	// 连接 enface 竖线到统一竖线
	if (m_enfaceLabelVerticalLine) {
		disconnect(m_enfaceLabelVerticalLine, nullptr, this, nullptr);
		connect(m_enfaceLabelVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
			this, &ScanStructWidget::slotEnfaceVerticalLineXChanged);
	}

	// 连接统一竖线到 enface 竖线
	if (m_unifiedVerticalLine) {
		disconnect(m_unifiedVerticalLine, nullptr, this, nullptr);
		connect(m_unifiedVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
			this, &ScanStructWidget::slotUnifiedVerticalLineXChanged);
	}
	//// 确保 m_enfaceLabelVerticalLine 的信号已连接
	//if (m_enfaceLabelVerticalLine)
	//{
	//	// 断开之前的连接（避免重复连接）
	//	disconnect(m_enfaceLabelVerticalLine, nullptr, this, nullptr);
	//	// 重新连接
	//	connect(m_enfaceLabelVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
	//		this, &ScanStructWidget::slotEnfaceVerticalLineXChanged);
	//}

	//// 确保 m_LargerTiffOperaWidgetVerticalLine 的信号已连接
	//if (ui->LargerTiffWidget)
	//{
	//	DraggableVerticalLineWidget* largerTiffLine = ui->LargerTiffWidget->getVerticalLineWidget();
	//	if (largerTiffLine)
	//	{
	//		// 断开之前的连接（避免重复连接）
	//		disconnect(largerTiffLine, nullptr, this, nullptr);
	//		// 重新连接
	//		connect(largerTiffLine, &DraggableVerticalLineWidget::lineXChanged,
	//			this, &ScanStructWidget::slotLargerTiffVerticalLineXChanged);

	//		// 更新成员变量指针
	//		m_LargerTiffOperaWidgetVerticalLine = largerTiffLine;
	//	}
	//}
}

bool ScanStructWidget::handleEnfaceLabelEvents(QObject* obj, QEvent* event)
{
	QWidget* widget = qobject_cast<QWidget*>(obj);
	if (!widget) return false;

	switch (event->type())
	{
	case QEvent::MouseButtonPress:
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		if (mouseEvent->button() == Qt::LeftButton)
		{
			QPoint pos = mouseEvent->pos();

			// 检查是否点击在横线附近（±5像素范围内）
			if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible())
			{
				int lineY = m_enfaceLabelHorizontalLine->getLineY();
				if (qAbs(pos.y() - lineY) <= 5)
				{
					// 点击在横线附近，激活横线拖动
					m_IsDraggingHorizontalLine = true;
					m_IsDraggingVerticalLine = false;

					// 设置鼠标样式
					widget->setCursor(Qt::SizeVerCursor);
					return true;
				}
			}

			// 检查是否点击在竖线附近（±5像素范围内）
			if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
			{
				int lineX = m_enfaceLabelVerticalLine->getLineX();
				if (qAbs(pos.x() - lineX) <= 5)
				{
					// 点击在竖线附近，激活竖线拖动
					m_IsDraggingHorizontalLine = false;
					m_IsDraggingVerticalLine = true;

					// 设置鼠标样式
					widget->setCursor(Qt::SizeHorCursor);
					return true;
				}
			}
		}
		break;
	}

	case QEvent::MouseMove:
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);

		if (mouseEvent->buttons() & Qt::LeftButton)
		{
			if (m_IsDraggingHorizontalLine && m_enfaceLabelHorizontalLine)
			{
				// 拖动横线
				int y = mouseEvent->pos().y();
				m_enfaceLabelHorizontalLine->setLineY(y);
				slotEnfaceHorizontalLineYChanged(y);  // 触发横线位置变化信号
				slotCrossEnfaceHorizontalLineMovedForYLarge(y);
				slotEnfaceVerticalLineXChanged(y);
				SaveLinePositionsToIni();
				return true;
			}
			else if (m_IsDraggingVerticalLine && m_enfaceLabelVerticalLine)
			{
				// 拖动竖线
				int x = mouseEvent->pos().x();
				m_enfaceLabelVerticalLine->setLineX(x);
				slotEnfaceVerticalLineXChanged(x);  // 触发竖线位置变化信号
				SaveLinePositionsToIni();
				return true;
			}
		}
		else
		{
			// 鼠标移动时显示不同的光标（悬停在线上时）
			QPoint pos = mouseEvent->pos();

			if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible())
			{
				int lineY = m_enfaceLabelHorizontalLine->getLineY();
				if (qAbs(pos.y() - lineY) <= 5)
				{
					widget->setCursor(Qt::SizeVerCursor);
					return true;
				}
			}

			if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible())
			{
				int lineX = m_enfaceLabelVerticalLine->getLineX();
				if (qAbs(pos.x() - lineX) <= 5)
				{
					widget->setCursor(Qt::SizeHorCursor);
					return true;
				}
			}

			// 不在线上时恢复默认光标
			widget->setCursor(Qt::ArrowCursor);
		}
		break;
	}

	case QEvent::MouseButtonRelease:
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		if (mouseEvent->button() == Qt::LeftButton)
		{
			// 释放鼠标时重置状态
			m_IsDraggingHorizontalLine = false;
			m_IsDraggingVerticalLine = false;
			widget->setCursor(Qt::ArrowCursor);
		}
		break;
	}

	default:
		break;
	}

	return false;
}
// 初始化cross双轴对比模式控件
void ScanStructWidget::InitCrossDualAxisModeWidgets()
{
	// ---------- 1. 创建 X 大图控件 ----------
	m_largerTiffWidgetX = new LargerTiffOperaWidget(ui->LargerTiffMainWidget);
	m_largerTiffWidgetX->setObjectName("LargerTiffWidgetX");
	m_largerTiffWidgetX->setLabelVisible(true);
	m_largerTiffWidgetX->setLabelName("X");
	m_largerTiffWidgetX->setTypeLabel(m_typeLabelText);   // X 图显示 OD/以前
	m_largerTiffWidgetX->setMinimumSize(0, 0);
	m_largerTiffWidgetX->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	m_largerTiffWidgetX->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	m_largerTiffWidgetX->setVisible(false);

	// ---------- 2. 创建 Y 大图控件 ----------
	m_largerTiffWidgetY = new LargerTiffOperaWidget(ui->LargerTiffMainWidget);
	m_largerTiffWidgetY->setObjectName("LargerTiffWidgetY");
	m_largerTiffWidgetY->setLabelVisible(true);
	m_largerTiffWidgetY->setLabelName("Y");
	m_largerTiffWidgetY->setTypeLabel("");                // Y 图不显示 label_type
	m_largerTiffWidgetY->setMinimumSize(0, 0);
	m_largerTiffWidgetY->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	m_largerTiffWidgetY->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	m_largerTiffWidgetY->setVisible(false);

	// ---------- 3. 创建十字双轴容器 ----------
	m_crossDualAxisContainer = new QWidget(ui->LargerTiffMainWidget);
	m_crossDualAxisContainer->setObjectName("CrossDualAxisContainer");
	m_crossDualAxisContainer->hide();

	// 容器内部默认竖向布局（单眼模式默认）
	QVBoxLayout* containerLayout = new QVBoxLayout(m_crossDualAxisContainer);
	containerLayout->setContentsMargins(0, 0, 0, 0);
	containerLayout->setSpacing(2);
	containerLayout->addWidget(m_largerTiffWidgetX, 1);
	containerLayout->addWidget(m_largerTiffWidgetY, 1);

	// ---------- 4. 获取或创建 LargerTiffMainWidget 的顶层布局 ----------
	QLayout* existing = ui->LargerTiffMainWidget->layout();
	if (!existing) {
		m_crossLayout = new QVBoxLayout(ui->LargerTiffMainWidget);
		m_crossLayout->setContentsMargins(0, 0, 0, 0);
		m_crossLayout->setSpacing(2);
	}
	else {
		m_crossLayout = qobject_cast<QBoxLayout*>(existing);
		if (!m_crossLayout) {
			// 如果现有布局不是 QBoxLayout，清空重建
			while (QLayoutItem* item = existing->takeAt(0)) {
				if (QWidget* w = item->widget())
					w->setParent(ui->LargerTiffMainWidget);
				delete item;
			}
			delete existing;
			m_crossLayout = new QVBoxLayout(ui->LargerTiffMainWidget);
			m_crossLayout->setContentsMargins(0, 0, 0, 0);
			m_crossLayout->setSpacing(2);
		}
	}

	// 确保普通大图和十字容器都在主布局里
	if (m_crossLayout->indexOf(ui->LargerTiffWidget) == -1)
		m_crossLayout->addWidget(ui->LargerTiffWidget, 1);
	if (m_crossLayout->indexOf(m_crossDualAxisContainer) == -1)
		m_crossLayout->addWidget(m_crossDualAxisContainer, 1);

	// ---------- 5. 创建底部控制面板（父控件改为容器） ----------
	m_crossBottomPanel = new QWidget(m_crossDualAxisContainer);
	m_crossBottomPanel->setObjectName("CrossBottomPanel");
	m_crossBottomPanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	m_crossBottomPanel->setFixedHeight(32);
	m_crossBottomPanel->setVisible(false);

	QHBoxLayout* bottomLayout = new QHBoxLayout(m_crossBottomPanel);
	bottomLayout->setContentsMargins(5, 2, 5, 2);
	bottomLayout->setSpacing(5);

	m_crossAverageLabel = new QLabel(QStringLiteral("平均"), m_crossBottomPanel);
	m_crossAverageLabel->setStyleSheet("color: #767681;");
	m_crossAverageLabel->setFixedSize(60, 20);

	m_cross10SwitchBtn = new QPushButton(QStringLiteral("10"), m_crossBottomPanel);
	m_cross10SwitchBtn->setFixedSize(60, 20);
	m_cross10SwitchBtn->setStyleSheet(
		"QPushButton {"
		"color: #f0f0f0; border: 2px solid #34b6bd; border-radius: 4px;"
		"background-color: #2d99a1; min-height: 20px;"
		"}"
		"QPushButton:hover { background-color: #37b6bd; }"
		"QPushButton:pressed { background-color: #134447; }"
	);

	m_cross20SwitchBtn = new QPushButton(QStringLiteral("20"), m_crossBottomPanel);
	m_cross20SwitchBtn->setFixedSize(60, 20);
	m_cross20SwitchBtn->setStyleSheet(
		"QPushButton {"
		"color: #f0f0f0; border: 2px solid #34b6bd; border-radius: 4px;"
		"background-color: #2d99a1; min-height: 20px;"
		"}"
		"QPushButton:hover { background-color: #37b6bd; }"
		"QPushButton:pressed { background-color: #134447; }"
	);

	m_crossSwitchSpinBox = new QSpinBox(m_crossBottomPanel);
	m_crossSwitchSpinBox->setRange(2, 10000);
	m_crossSwitchSpinBox->setValue(3);
	m_crossSwitchSpinBox->setFixedSize(60, 20);
	m_crossSwitchSpinBox->setStyleSheet(
		"QSpinBox {"
		"color: #f0f0f0;"
		"border: 2px solid #4c4d54;"
		"border-radius: 4px;"
		"background-color: #3f3f3f;"
		"padding-left: 6px;"
		"min-height: 20px;"
		"}"
		"QSpinBox:hover, QSpinBox:focus {"
		"border: 2px solid #2d99a1;"
		"}"
		"QSpinBox::up-button {"
		"subcontrol-origin: border;"
		"subcontrol-position: top right;"
		"width: 20px; border: none; background: transparent;"
		"}"
		"QSpinBox::up-arrow {"
		"image: url(:/OCTScanResultsShow/Resource/ComboxUp.png);"
		"width: 14px; height: 14px;"
		"}"
		"QSpinBox::down-button {"
		"subcontrol-origin: border;"
		"subcontrol-position: bottom right;"
		"width: 20px; border: none; background: transparent;"
		"}"
		"QSpinBox::down-arrow {"
		"image: url(:/OCTScanResultsShow/Resource/ComboxDown.png);"
		"width: 14px; height: 14px;"
		"}"
		"QSpinBox::up-button:hover, QSpinBox::down-button:hover {"
		"background-color: #2d99a1; border-radius: 2px;"
		"}"
	);

	m_crossSwitchBtn = new QPushButton(QStringLiteral("确定"), m_crossBottomPanel);
	m_crossSwitchBtn->setFixedSize(60, 20);
	m_crossSwitchBtn->setStyleSheet(
		"QPushButton {"
		"color: #f0f0f0; border: 2px solid #34b6bd; border-radius: 4px;"
		"background-color: #2d99a1; min-height: 20px;"
		"}"
		"QPushButton:hover { background-color: #37b6bd; }"
		"QPushButton:pressed { background-color: #134447; }"
	);

	bottomLayout->addStretch();
	bottomLayout->addWidget(m_crossAverageLabel);
	bottomLayout->addWidget(m_cross10SwitchBtn);
	bottomLayout->addWidget(m_cross20SwitchBtn);
	bottomLayout->addWidget(m_crossSwitchSpinBox);
	bottomLayout->addWidget(m_crossSwitchBtn);
	bottomLayout->addSpacerItem(new QSpacerItem(50, 20, QSizePolicy::Fixed, QSizePolicy::Minimum));

	// 按钮面板加入容器布局
	containerLayout->addWidget(m_crossBottomPanel, 0);

	// ---------- 6. 拉伸策略 ----------
	m_crossLayout->setStretchFactor(ui->LargerTiffWidget, 1);
	m_crossLayout->setStretchFactor(m_crossDualAxisContainer, 1);

	// ---------- 7. 初始可见性 ----------
	ui->LargerTiffWidget->setVisible(true);
	m_crossDualAxisContainer->setVisible(false);

	// ---------- 8. 信号连接 ----------
	connect(m_crossSwitchBtn, &QPushButton::clicked, this, [this]() {
		int value = m_crossSwitchSpinBox->value();
		OnAverageWindowSizeChanged(value);
		});
	connect(m_cross10SwitchBtn, &QPushButton::clicked, this, [this]() {
		m_crossSwitchSpinBox->setValue(10);
		OnAverageWindowSizeChanged(10);
		});
	connect(m_cross20SwitchBtn, &QPushButton::clicked, this, [this]() {
		m_crossSwitchSpinBox->setValue(20);
		OnAverageWindowSizeChanged(20);
		});
	connect(m_largerTiffWidgetX, &LargerTiffOperaWidget::signalOptimize, this, &ScanStructWidget::slotLargerTiffXOptimize);
	connect(m_largerTiffWidgetX, &LargerTiffOperaWidget::signalAddToPrint,
		this, &ScanStructWidget::slotLargerTiffXAddToPrint);
	connect(m_largerTiffWidgetX, &LargerTiffOperaWidget::signalRemoveFromPrint,
		this, &ScanStructWidget::slotLargerTiffXRemoveFromPrint);
	connect(m_largerTiffWidgetX, &LargerTiffOperaWidget::signalClearAllPrint,
		this, &ScanStructWidget::slotLargerTiffClearAllPrint);
	connect(m_largerTiffWidgetX, &LargerTiffOperaWidget::signalDenoising,
		this, &ScanStructWidget::slotLargerTiffDenoising);
	connect(m_largerTiffWidgetX, &LargerTiffOperaWidget::signalSelectBoxChanged,
		this, [this](bool checked) {
			if (ui->LargerTiffWidget) {
				ui->LargerTiffWidget->ResetSelectBoxState(checked);
			}
			if (m_largerTiffWidgetY) {
				m_largerTiffWidgetY->ResetSelectBoxState(checked);
			}
			if (m_Index >= 0 && m_isCrossDualAxisMode) {
				UpdateCrossDualAxisImages(m_Index);
			}
		});
	connect(m_largerTiffWidgetY, &LargerTiffOperaWidget::signalOptimize, this, &ScanStructWidget::slotLargerTiffYOptimize);
	connect(m_largerTiffWidgetY, &LargerTiffOperaWidget::signalAddToPrint,
		this, &ScanStructWidget::slotLargerTiffYAddToPrint);
	connect(m_largerTiffWidgetY, &LargerTiffOperaWidget::signalRemoveFromPrint,
		this, &ScanStructWidget::slotLargerTiffYRemoveFromPrint);
	connect(m_largerTiffWidgetY, &LargerTiffOperaWidget::signalClearAllPrint,
		this, &ScanStructWidget::slotLargerTiffClearAllPrint);
	connect(m_largerTiffWidgetY, &LargerTiffOperaWidget::signalDenoising,
		this, &ScanStructWidget::slotLargerTiffDenoising);
	connect(m_largerTiffWidgetY, &LargerTiffOperaWidget::signalSelectBoxChanged,
		this, [this](bool checked) {
			if (ui->LargerTiffWidget) {
				ui->LargerTiffWidget->ResetSelectBoxState(checked);
			}
			if (m_largerTiffWidgetX) {
				m_largerTiffWidgetX->ResetSelectBoxState(checked);
			}
			if (m_Index >= 0 && m_isCrossDualAxisMode) {
				UpdateCrossDualAxisImages(m_Index);
			}
		});
}

// 设置cross双轴对比模式
void ScanStructWidget::SetCrossDualAxisMode(bool isCross)
{
	SwitchToCrossDualAxisMode(isCross);
}
void ScanStructWidget::SetCrossDualAxisMode(bool isCross, bool horizontalLayout)
{
	m_crossDualAxisHorizontal = horizontalLayout;
	SwitchToCrossDualAxisMode(isCross);
}

// 切换cross双轴对比模式
void ScanStructWidget::SwitchToCrossDualAxisMode(bool isCross)
{
	if (m_isCrossDualAxisMode == isCross ) return;

	setUpdatesEnabled(false);
	m_isCrossDualAxisMode = isCross;

	if (m_isCrossDualAxisMode) {
		// 标记已经主动进入过十字双轴，后续 slotCreateTiffWidget 不再重复触发
		m_crossDualAxisAutoSwitched = true;

		// ---------- 1. 重建容器内部布局（横向 or 竖向） ----------
		if (m_crossDualAxisContainer) {
			QLayout* old = m_crossDualAxisContainer->layout();
			if (old) {
				while (QLayoutItem* item = old->takeAt(0)) {
					delete item; // 只删 item，不删 widget
				}
				delete old;
			}

			//按钮面板改为竖向（双眼/随访用）
			auto rebuildBottomVertical = [&]() {
				if (!m_crossBottomPanel) return;
				m_crossBottomPanel->setFixedWidth(70);
				m_crossBottomPanel->setFixedHeight(QWIDGETSIZE_MAX);
				m_crossBottomPanel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
				QLayout* oldBtn = m_crossBottomPanel->layout();
				if (oldBtn) {
					while (QLayoutItem* item = oldBtn->takeAt(0)) delete item;
					delete oldBtn;
				}
				QVBoxLayout* v = new QVBoxLayout(m_crossBottomPanel);
				v->setContentsMargins(3, 4, 3, 4);
				v->setSpacing(5);
				v->addWidget(m_crossAverageLabel, 0, Qt::AlignHCenter);
				v->addWidget(m_cross10SwitchBtn, 0, Qt::AlignHCenter);
				v->addWidget(m_cross20SwitchBtn, 0, Qt::AlignHCenter);
				v->addWidget(m_crossSwitchSpinBox, 0, Qt::AlignHCenter);
				v->addWidget(m_crossSwitchBtn, 0, Qt::AlignHCenter);
				v->addStretch();
			};

			// 按钮面板改为横向（单眼十字双轴用）
			auto rebuildBottomHorizontal = [&]() {
				if (!m_crossBottomPanel) return;
				m_crossBottomPanel->setFixedHeight(32);
				m_crossBottomPanel->setFixedWidth(QWIDGETSIZE_MAX);
				m_crossBottomPanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
				QLayout* oldBtn = m_crossBottomPanel->layout();
				if (oldBtn) {
					while (QLayoutItem* item = oldBtn->takeAt(0)) delete item;
					delete oldBtn;
				}
				QHBoxLayout* h = new QHBoxLayout(m_crossBottomPanel);
				h->setContentsMargins(5, 2, 5, 2);
				h->setSpacing(5);
				h->addStretch();
				h->addWidget(m_crossAverageLabel);
				h->addWidget(m_cross10SwitchBtn);
				h->addWidget(m_cross20SwitchBtn);
				h->addWidget(m_crossSwitchSpinBox);
				h->addWidget(m_crossSwitchBtn);
				h->addSpacerItem(new QSpacerItem(50, 20, QSizePolicy::Fixed, QSizePolicy::Minimum));
			};

			if (m_crossDualAxisHorizontal) {
				rebuildBottomVertical();   // 竖向按钮条
				QHBoxLayout* h = new QHBoxLayout(m_crossDualAxisContainer);
				h->setContentsMargins(0, 0, 0, 0);
				h->setSpacing(2);
				h->addWidget(m_largerTiffWidgetX, 1);
				h->addWidget(m_largerTiffWidgetY, 1);
				h->addWidget(m_crossBottomPanel, 0, Qt::AlignTop);
			}
			else {
				rebuildBottomHorizontal(); // 横向按钮条
				QVBoxLayout* v = new QVBoxLayout(m_crossDualAxisContainer);
				v->setContentsMargins(0, 0, 0, 0);
				v->setSpacing(2);
				v->addWidget(m_largerTiffWidgetX, 1);
				v->addWidget(m_largerTiffWidgetY, 1);
				v->addWidget(m_crossBottomPanel, 0);
			}
		}

		// ---------- 2. 断开旧连接 ----------
		if (m_enfaceLabelVerticalLine) disconnect(m_enfaceLabelVerticalLine, nullptr, this, nullptr);
		if (m_enfaceLabelHorizontalLine) disconnect(m_enfaceLabelHorizontalLine, nullptr, this, nullptr);
		if (m_largerTiffWidgetX) {
			if (auto* line = m_largerTiffWidgetX->getVerticalLineWidget())
				disconnect(line, nullptr, this, nullptr);
		}
		if (m_largerTiffWidgetY) {
			if (auto* line = m_largerTiffWidgetY->getVerticalLineWidget())
				disconnect(line, nullptr, this, nullptr);
		}

		// ---------- 3. 建立新连接 ----------
		if (m_enfaceLabelVerticalLine) {
			connect(m_enfaceLabelVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
				this, &ScanStructWidget::slotCrossEnfaceVerticalLineMoved);
		}
		if (m_enfaceLabelHorizontalLine) {
			connect(m_enfaceLabelHorizontalLine, &DraggableLineWidget::lineYChanged,
				this, &ScanStructWidget::slotCrossEnfaceHorizontalLineMovedForYLarge);
		}
		if (m_largerTiffWidgetX) {
			if (auto* line = m_largerTiffWidgetX->getVerticalLineWidget()) {
				connect(line, &DraggableVerticalLineWidget::lineXChanged,
					this, &ScanStructWidget::slotCrossLargerTiffXLineMoved);
			}
		}
		if (m_largerTiffWidgetY) {
			if (auto* line = m_largerTiffWidgetY->getVerticalLineWidget()) {
				connect(line, &DraggableVerticalLineWidget::lineXChanged,
					this, &ScanStructWidget::slotCrossLargerTiffYLineMoved);
			}
		}

		// ---------- 4. 显隐控制 ----------
		if (m_largerTiffWidgetX) {
			m_largerTiffWidgetX->setVisible(true);
			m_largerTiffWidgetX->SetCrossDualAxisMode(true);
			m_largerTiffWidgetX->SetCrossModeColors(QColor(), QColor(252, 91, 21));
			m_largerTiffWidgetX->setVerticalLineVisible(m_verticalLineVisible);
			m_largerTiffWidgetX->UpdateVerticalLinePosition();
		}
		if (m_largerTiffWidgetY) {
			m_largerTiffWidgetY->setVisible(true);
			m_largerTiffWidgetY->SetCrossDualAxisMode(true);
			m_largerTiffWidgetY->SetCrossModeColors(QColor(), QColor(252, 91, 21));
			m_largerTiffWidgetY->setVerticalLineVisible(m_verticalLineVisible);
			m_largerTiffWidgetY->UpdateVerticalLinePosition();
		}

		ui->LargerTiffWidget->setVisible(false);
		if (ui->AxesDisplayWidget) ui->AxesDisplayWidget->setVisible(false);
		if (m_crossDualAxisContainer) m_crossDualAxisContainer->setVisible(true);
		if (m_crossBottomPanel) m_crossBottomPanel->setVisible(true);

		// ---------- 5. 底部面板 spinBox 范围 ----------
		if (m_crossSwitchSpinBox) {
			if (m_imagesPerGroup >= 2)
				m_crossSwitchSpinBox->setRange(2, m_imagesPerGroup);
			else
				m_crossSwitchSpinBox->setRange(2, 2);
			m_crossSwitchSpinBox->setValue(m_averageWindowSize);
		}

		// ---------- 6. 刷新布局并加载默认图 ----------
		if (m_crossLayout) m_crossLayout->activate();
		ui->LargerTiffMainWidget->update();

		RearrangeThumbnailsForCrossDualAxisMode();
		// ========== 标记初始化开始并显示等待 ==========
		m_crossDualAxisInitPending = true;
		WaitTimeDialogInstance->CloseWaitTimeDialog();
		WaitTimeDialogInstance->ShowWaitTimeDialog();
		//if (m_viewMode == "SingleEye")
		//	WaitTimeDialogInstance->ShowWaitTimeDialog();
		// 优先使用 slotCreateTiffWidget 设置的待处理索引（自动进入双轴时)
		// 否则从 INI 读取（手动从切片/单线切换到双轴时）
		int targetIndex = 0;
		if (m_pendingInitialIndex >= 0 && m_pendingInitialIndex < m_maxPic) {
			targetIndex = m_pendingInitialIndex;
			m_pendingInitialIndex = -1;   // 防止 slotWorkEnd 重复加载
		}
		else if (!m_Record.original_file_path.isEmpty() && !m_viewMode.isEmpty()) {
			QString iniPath = GetRecordIniPath();
			if (QFile::exists(iniPath)) {
				QSettings settings(iniPath, QSettings::IniFormat);
				targetIndex = settings.value(m_viewMode + "/LastIndex", 0).toInt();
			}
		}
		targetIndex = qBound(0, targetIndex, qMax(0, m_maxPic - 1));

		// 恢复 enface 横竖线位置（十字双轴的导航源头）
		if (!m_Record.original_file_path.isEmpty() && !m_viewMode.isEmpty()) {
			QString iniPath = GetRecordIniPath();
			if (QFile::exists(iniPath)) {
				QSettings settings(iniPath, QSettings::IniFormat);
				if (m_enfaceLabelVerticalLine) {
					int savedX = settings.value(m_viewMode + "/LastEnfaceLineX",m_enfaceLabelVerticalLine->getLineX()).toInt();
					m_enfaceLabelVerticalLine->setLineX(savedX);
					/*QTimer::singleShot(1000, this, [this] {
						int x = m_enfaceLabelVerticalLine->getLineX();
						slotCrossEnfaceVerticalLineMoved(x);
						});*/

				}
				if (m_enfaceLabelHorizontalLine) {
					int savedY = settings.value(m_viewMode + "/LastEnfaceLineY",m_enfaceLabelHorizontalLine->getLineY()).toInt();
					m_enfaceLabelHorizontalLine->setLineY(savedY);
					/*QTimer::singleShot(1000, this, [this] {
						int y = m_enfaceLabelHorizontalLine->getLineY();
						slotCrossEnfaceHorizontalLineMovedForYLarge(y);
						});*/
					
				}
			}
		}
		//SaveLinePositionsToIni();
		if (m_maxPic > 0) {
			UpdateCrossDualAxisImages(targetIndex);
			emit signalSetSliderTiffIndex(targetIndex);
		}
	}
	else {
		// ---------- 退出十字双轴 ----------
		// 如果正在初始化中，强制清理
		if (m_crossDualAxisInitPending) {
			m_crossDualAxisInitPending = false;
			WaitTimeDialogInstance->CloseWaitTimeDialog();
		}
		ui->LargerTiffWidget->setVisible(true);

		// 紧凑布局下坐标轴必须跟着显示
		if (ui->AxesDisplayWidget) {
			ui->AxesDisplayWidget->setVisible(true);
			ui->AxesDisplayWidget->update();
		}

		if (m_crossDualAxisContainer) m_crossDualAxisContainer->setVisible(false);
		if (m_largerTiffWidgetX)
		{
			m_largerTiffWidgetX->setVisible(false);
		}
		if (m_largerTiffWidgetY)
		{
			m_largerTiffWidgetY->setVisible(false);
		}
		if (m_crossBottomPanel)  m_crossBottomPanel->setVisible(false);

		// 恢复缩略图
		RestoreOriginalThumbnails();

		// 如果当前有大图索引，刷新单线大图
		if (m_Index >= 0) {
			ShowImageAt(m_Index);
		}
	}

	if (m_crossLayout) m_crossLayout->activate();
	SetVerticalLineVisible(m_verticalLineVisible);
	ui->LargerTiffMainWidget->update();
	setUpdatesEnabled(true);
	update();
}
void ScanStructWidget::RearrangeThumbnailsForCrossDualAxisMode()
{
	if (m_timer && m_timer->isActive()) m_timer->stop();
	if (m_crossAxisBatchTimer && m_crossAxisBatchTimer->isActive()) m_crossAxisBatchTimer->stop();
	m_crossAxisBatchIndex = 0;

	// 计算 X/Y 列处理后的数量
	int xRawCount = GetXColumnImageCount();
	int yRawCount = GetYColumnImageCount();

	int xProcessedCount = xRawCount;
	int yProcessedCount = yRawCount;
	if (m_isAveragingMode && m_imagesPerGroup > 0) {
		int processedPerGroup = m_imagesPerGroup - m_averageWindowSize + 1;
		if (processedPerGroup > 0) {
			xProcessedCount = (xRawCount / m_imagesPerGroup) * processedPerGroup;
			yProcessedCount = (yRawCount / m_imagesPerGroup) * processedPerGroup;
		}
	}

	int totalCount = qMin(xProcessedCount, yProcessedCount);
	if (totalCount <= 0) return;

	// 清理旧缩略图
	auto allWidgets = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
	for (auto w : allWidgets) {
		if (w) {
			ui->gridLayout->removeWidget(w);
			w->deleteLater();
		}
	}
	for (int i = 0; i < 2000; ++i) tiffWidgetArray[i] = nullptr;
	m_crossXWidgets.clear();
	m_crossYWidgets.clear();

	ui->gridLayout->setColumnStretch(0, 1);
	ui->gridLayout->setColumnStretch(1, 1);

	const int THUMBNAIL_SIZE = 132;

	// 创建控件（只创建空壳，不加载图片）
	for (int i = 0; i < totalCount; ++i) {
		int row = i;

		// X 列
		DisplayTiffWidget* xWidget = new DisplayTiffWidget(ui->TiffMainWidget);
		xWidget->setFixedSize(THUMBNAIL_SIZE, THUMBNAIL_SIZE);
		tiffWidgetArray[i] = xWidget;
		ui->gridLayout->addWidget(xWidget, row, 0, Qt::AlignTop | Qt::AlignLeft);
		connect(xWidget, &DisplayTiffWidget::signalTiffPMClicked,
			this, &ScanStructWidget::slotCrossThumbnailClicked);
		xWidget->SetCheckBoxIndex(i);

		if (QCheckBox* cb = xWidget->findChild<QCheckBox*>("CheckBox_TiffIndex")) {
			connect(cb, &QCheckBox::stateChanged, this, [this, i](int state) {
				QString imgPath = GetImagePathByIndex(i);
				if (imgPath.isEmpty()) return;
				if (state == Qt::Checked) tiffWidgetArray[i]->signalTiffPMClicked(i);
				HandleImageToScreenshotDir(imgPath, state == Qt::Checked, i, 1);
				});
		}
		m_crossXWidgets.append(xWidget);

		// Y 列
		DisplayTiffWidget* yWidget = new DisplayTiffWidget(ui->TiffMainWidget);
		yWidget->setFixedSize(THUMBNAIL_SIZE, THUMBNAIL_SIZE);
		ui->gridLayout->addWidget(yWidget, row, 1, Qt::AlignTop | Qt::AlignLeft);
		connect(yWidget, &DisplayTiffWidget::signalTiffPMClicked,
			this, &ScanStructWidget::slotCrossThumbnailClicked);
		yWidget->SetCheckBoxIndex(i);

		if (QCheckBox* cb = yWidget->findChild<QCheckBox*>("CheckBox_TiffIndex")) {
			connect(cb, &QCheckBox::stateChanged, this, [this, i, xProcessedCount, yWidget](int state) {
				int globalIdx = i + xProcessedCount;
				QString imgPath = GetImagePathByIndex(globalIdx);
				if (imgPath.isEmpty()) return;
				if (state == Qt::Checked) yWidget->signalTiffPMClicked(i);
				HandleImageToScreenshotDir(imgPath, state == Qt::Checked, globalIdx, 2, xProcessedCount);
				});
		}
		m_crossYWidgets.append(yWidget);
	}

	m_maxPic = totalCount;
	ui->TiffMainWidget->updateGeometry();
	QApplication::processEvents();

	// 启动分批加载定时器（每 16ms 加载一批，避免一帧卡死）
	if (!m_crossAxisBatchTimer) {
		m_crossAxisBatchTimer = new QTimer(this);
		m_crossAxisBatchTimer->setInterval(16);
		connect(m_crossAxisBatchTimer, &QTimer::timeout,
			this, &ScanStructWidget::slotLoadCrossAxisBatch);
	}
	m_crossAxisBatchTimer->start();

	// 默认加载第 0 张大图
	if (m_maxPic > 0) {
		m_Index = 0;
		UpdateCrossDualAxisImages(0);
	}
}

// 恢复原始缩略图布局
void ScanStructWidget::RestoreOriginalThumbnails()
{
	if (m_timer && m_timer->isActive()) m_timer->stop();
	if (m_crossAxisBatchTimer && m_crossAxisBatchTimer->isActive()) m_crossAxisBatchTimer->stop();
	m_crossAxisBatchIndex = 0;
	m_crossXWidgets.clear();
	m_crossYWidgets.clear();

	// 清空十字双轴缓存
	{
		QMutexLocker locker(&m_crossAxisCacheMutex);
		m_crossAxisImageCache.clear();
	}

	for (ImageLoaderThread* thread : m_loaderThreads)
	{
		if (thread) thread->clearTasks();
	}

	auto widgetlist = ui->TiffMainWidget->findChildren<DisplayTiffWidget*>();
	for (auto widget : widgetlist) {
		if (widget) {
			widget->clear();
			ui->gridLayout->removeWidget(widget);
			widget->setParent(nullptr);
		}
	}
	for (auto widget : widgetlist) {
		if (widget) delete widget;
	}

	int lastRow = ui->gridLayout->rowCount() - 1;
	QLayoutItem* item = ui->gridLayout->itemAtPosition(lastRow, 0);
	if (item && item->spacerItem())
	{
		ui->gridLayout->removeItem(item);
		delete item;
	}

	for (int i = 0; i < 2000; ++i) tiffWidgetArray[i] = nullptr;

	m_maxPic = 0;

	// 限制当前索引在新范围内，防止越界崩溃
	int upperBound = qMax(0, m_processedImageCount - 1);
	if (!m_isAveragingMode) upperBound = qMax(0, m_sortedFileList.size() - 1);
	m_Index = qBound(0, m_Index, upperBound);

	if (m_isAveragingMode) {
		RefreshThumbnailList();

		// 平均模式下 RefreshThumbnailList 只重建缩略图，不会恢复大图，这里手动加载
		if (m_Index >= 0 && m_Index < m_processedImageCount) {
			QPixmap averagedPixmap = GetAverageImageByIndex(m_Index);
			if (!averagedPixmap.isNull()) {
				ui->LargerTiffWidget->SetMode(m_ExamItem.mode);
				ui->LargerTiffWidget->LoadPixmap(averagedPixmap);
				is_first = true;
				m_LargeTiffPath = QString("averaged_%1_%2").arg(m_Index).arg(m_averageWindowSize);

				// 恢复层线与趋势图
				if (m_FlagLargeLayerLine) {
					QList<int> originalindices = CalculateOriginalIndices(m_Index);
					if (!originalindices.isEmpty()) {
						int centerIndex = originalindices.size() / 2;
						int centerOriginalIndex = originalindices[centerIndex];
						auto layerData = LayerHandle::GetLayerSegData(
							m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
						if (!layerData.empty() && centerOriginalIndex >= 0
							&& centerOriginalIndex < (int)layerData.size()) {
							auto data = layerData[centerOriginalIndex];
							ui->LargerTiffWidget->SetLayerLine(data);

							std::vector<int> Thickness;
							auto ILM = data[ui->AxesDisplayWidget->GetFirstComboxCurrentIndex()];
							auto BM = data[ui->AxesDisplayWidget->GetSecondComboxCurrentIndex()];
							for (int i = 0; i < ILM.size(); i++) {
								auto Distance = std::abs(BM[i] - ILM[i]) * 0.0033 * 1000;
								Thickness.push_back(Distance);
							}
							ui->AxesDisplayWidget->SetThicknessVec(Thickness);
							ui->AxesDisplayWidget->DrawCustomTrendGraph();
							ui->AxesDisplayWidget->SetAllThicknessVec(data);
						}
					}
				}
			}
		}
	}
	else {
		if (m_mode == 0) AddOriginDisplayTiffWidget();
		else if (m_mode == 1) AddSnapDisplayTiffWidget();
	}
}

// 统一的缩略图点击槽函数
void ScanStructWidget::slotCrossThumbnailClicked(const int& index)
{
	UpdateCrossDualAxisImages(index);
	emit signalSetSliderTiffIndex(index);
	emit signalThumbnailClicked(index);   // 通知双眼/随访主界面更新滑块
	SaveLastIndexToIni();
}

void ScanStructWidget::slotCrossEnfaceVerticalLineMoved(int xEnface)
{
	if (m_isUpdatingVerticalLine) return;
	if (!m_largerTiffWidgetX) return;

	auto* line = m_largerTiffWidgetX->getVerticalLineWidget();
	if (!line) return;

	int xLarger = mapEnfaceXToLargerTiffX(xEnface);
	// 边界保护：确保新位置在有效范围内
	int minX = line->getMinX();
	int maxX = line->getMaxX();
	xLarger = qBound(minX, xLarger, maxX);

	m_isUpdatingVerticalLine = true;
	line->setLineX(xLarger);
	line->update();  // 强制刷新
	m_isUpdatingVerticalLine = false;
}

void ScanStructWidget::slotCrossEnfaceHorizontalLineMovedForYLarge(int yEnface)
{
	if (m_isUpdatingVerticalLine) return;
	if (m_largerTiffWidgetY) {
		int xLarger = mapEnfaceYToLargerTiffX(yEnface);
		m_isUpdatingVerticalLine = true;
		m_largerTiffWidgetY->getVerticalLineWidget()->setLineX(xLarger);
		m_isUpdatingVerticalLine = false;
	}
}

void ScanStructWidget::slotCrossLargerTiffXLineMoved(int xLarger)
{
	if (m_isUpdatingVerticalLine) return;
	int xEnface = mapLargerTiffXToEnfaceX(xLarger);
	if (m_enfaceLabelVerticalLine) {
		m_isUpdatingVerticalLine = true;
		m_enfaceLabelVerticalLine->setLineX(xEnface);
		m_isUpdatingVerticalLine = false;
		SaveLinePositionsToIni();
	}
}

void ScanStructWidget::slotCrossLargerTiffYLineMoved(int xLarger)
{
	if (m_isUpdatingVerticalLine) return;
	int yEnface = mapLargerTiffXToEnfaceY(xLarger);
	if (m_enfaceLabelHorizontalLine) {
		m_isUpdatingVerticalLine = true;
		m_enfaceLabelHorizontalLine->setLineY(yEnface);
		m_isUpdatingVerticalLine = false;
		SaveLinePositionsToIni();
	}
}

// 同时更新X和Y列大图
void ScanStructWidget::UpdateCrossDualAxisImages(int index)
{
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (itemPtr != nullptr) m_ExamItem = *itemPtr;

	// ---------- X 列大图 ----------
	if (m_largerTiffWidgetX && m_largerTiffWidgetX->isVisible()) {
		if (m_isAveragingMode) {
			QPixmap averagedPixmap = GetCrossAxisAveragePixmap(false, index);
			if (!averagedPixmap.isNull()) {
				m_largerTiffWidgetX->SetMode(m_ExamItem.mode);
				m_largerTiffWidgetX->LoadPixmap(averagedPixmap);
				is_xfirst = true;
				m_LargeTiffPath = QString("averaged_%1_%2").arg(index).arg(m_averageWindowSize);
				m_Index = index;
			}
			else {
				RequestCrossAxisAverageAsync(false, index);
				m_Index = index;
			}

			if (m_FlagLargeLayerLine) {
				int processedPerGroup = m_imagesPerGroup - m_averageWindowSize + 1;
				int groupIndex = index / processedPerGroup;
				int offsetInGroup = index % processedPerGroup;
				int originalStart = groupIndex * m_imagesPerGroup + offsetInGroup;
				int centerOriginalIndex = originalStart + m_averageWindowSize / 2;

				auto layerData = LayerHandle::GetLayerSegData(
					m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
				if (!layerData.empty() && centerOriginalIndex >= 0
					&& centerOriginalIndex < (int)layerData.size()) {
					m_largerTiffWidgetX->SetLayerLine(layerData[centerOriginalIndex]);
				}
			}
		}
		else {
			QString xImagePath = GetXColumnImagePath(index);
			if (!xImagePath.isEmpty()) {
				m_largerTiffWidgetX->SetMode(m_ExamItem.mode);
				m_largerTiffWidgetX->LoadTiff(xImagePath);
				is_xfirst = true;
				m_LargeTiffPath = xImagePath;
				m_Index = index;
			}
		}

		// 后视图一定已稳定，再手动计算图片实际边界并同步位置
				// 后视图一定已稳定，再手动计算图片实际边界并同步位置
		QTimer::singleShot(100, this, [this]() {
			if (!m_largerTiffWidgetX) return;
			auto* line = m_largerTiffWidgetX->getVerticalLineWidget();
			if (!line) return;

			// 显式查找图片 item，绝不使用 items().first()
			QGraphicsView* view = m_largerTiffWidgetX->findChild<QGraphicsView*>();
			if (!view || !view->scene()) return;

			QGraphicsPixmapItem* pixmapItem = nullptr;
			for (QGraphicsItem* item : view->scene()->items()) {
				if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
					break;
			}
			if (!pixmapItem || pixmapItem->pixmap().isNull()) return;

			// 计算图片在视口中的实际显示边界（这才是竖线应该活动的真实范围）
			QRectF sceneRect = pixmapItem->sceneBoundingRect();
			QPoint vpLeft = view->mapFromScene(sceneRect.topLeft());
			QPoint vpRight = view->mapFromScene(sceneRect.bottomRight());
			int minX = qMin(vpLeft.x(), vpRight.x());
			int maxX = qMax(vpLeft.x(), vpRight.x());

			// 直接设置竖线可拖动范围（绕过 LargerTiffOperaWidget::UpdateVerticalLinePosition）
			line->setXRange(minX, maxX);
			line->setYRange(0, m_largerTiffWidgetX->height());

			// 从 enface 竖线位置映射到 X 大图
			if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible()) {
				int xEnface = m_enfaceLabelVerticalLine->getLineX();
				int xLarger = mapEnfaceXToLargerTiffX(xEnface);
				xLarger = qBound(minX, xLarger, maxX);
				line->setLineX(xLarger);
				line->update();
			}
			m_largerTiffWidgetX->setVerticalLineVisible(m_verticalLineVisible);
			});
	}

	// ---------- Y 列大图 ----------
	if (m_largerTiffWidgetY && m_largerTiffWidgetY->isVisible()) {
		if (m_isAveragingMode) {
			QPixmap averagedPixmap = GetCrossAxisAveragePixmap(true, index);
			if (!averagedPixmap.isNull()) {
				m_largerTiffWidgetY->SetMode(m_ExamItem.mode);
				m_largerTiffWidgetY->LoadPixmap(averagedPixmap);
				is_yfirst = true;
			}
			else {
				RequestCrossAxisAverageAsync(true, index);
			}

			if (m_FlagLargeLayerLine) {
				int xRawCount = GetXColumnImageCount();
				int processedPerGroup = m_imagesPerGroup - m_averageWindowSize + 1;
				int groupIndex = index / processedPerGroup;
				int offsetInGroup = index % processedPerGroup;
				int originalStart = xRawCount + groupIndex * m_imagesPerGroup + offsetInGroup;
				int centerOriginalIndex = originalStart + m_averageWindowSize / 2;

				auto layerData = LayerHandle::GetLayerSegData(
					m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
				if (!layerData.empty() && centerOriginalIndex >= 0
					&& centerOriginalIndex < (int)layerData.size()) {
					m_largerTiffWidgetY->SetLayerLine(layerData[centerOriginalIndex]);
				}
			}
		}
		else {
			QString yImagePath = GetYColumnImagePath(index);
			if (!yImagePath.isEmpty()) {
				m_largerTiffWidgetY->SetMode(m_ExamItem.mode);
				m_largerTiffWidgetY->LoadTiff(yImagePath);
				is_yfirst = true;
			}
		}

		// 延迟 100ms 确保视图稳定后再同步
					// 延迟 100ms 确保视图稳定后再同步
		QTimer::singleShot(100, this, [this]() {
			if (!m_largerTiffWidgetY) return;
			auto* line = m_largerTiffWidgetY->getVerticalLineWidget();
			if (!line) return;

			QGraphicsView* view = m_largerTiffWidgetY->findChild<QGraphicsView*>();
			if (!view || !view->scene()) return;

			QGraphicsPixmapItem* pixmapItem = nullptr;
			for (QGraphicsItem* item : view->scene()->items()) {
				if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
					break;
			}

			int minX = line->getMinX();
			int maxX = line->getMaxX();

			if (pixmapItem && !pixmapItem->pixmap().isNull()) {
				QRectF sceneRect = pixmapItem->sceneBoundingRect();
				QPoint vpLeft = view->mapFromScene(sceneRect.topLeft());
				QPoint vpRight = view->mapFromScene(sceneRect.bottomRight());
				minX = qMin(vpLeft.x(), vpRight.x());
				maxX = qMax(vpLeft.x(), vpRight.x());
			}

			if (maxX <= minX) return;

			line->setXRange(minX, maxX);
			line->setYRange(0, m_largerTiffWidgetY->height());

			// 从 enface 横线位置比例直接映射到 Y 大图
			if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible()) {
				int yEnface = m_enfaceLabelHorizontalLine->getLineY();
				int enfaceMinY = m_enfaceLabelHorizontalLine->getMinY();
				int enfaceMaxY = m_enfaceLabelHorizontalLine->getMaxY();
				double ratio = 0.5;
				if (enfaceMaxY > enfaceMinY) {
					ratio = static_cast<double>(yEnface - enfaceMinY) / (enfaceMaxY - enfaceMinY);
					ratio = qBound(0.0, ratio, 1.0);
				}
				int xLarger = minX + static_cast<int>(ratio * (maxX - minX));
				line->setLineX(xLarger);
				line->update();
			}
			m_largerTiffWidgetY->setVerticalLineVisible(m_verticalLineVisible);
			});
	}
	if (m_crossDualAxisInitPending) {
		bool xReady = true;
		bool yReady = true;
		if (m_isAveragingMode) {
			if (m_largerTiffWidgetX && m_largerTiffWidgetX->isVisible())
				xReady = !GetCrossAxisAveragePixmap(false, index).isNull();
			if (m_largerTiffWidgetY && m_largerTiffWidgetY->isVisible())
				yReady = !GetCrossAxisAveragePixmap(true, index).isNull();
		}
		if (xReady && yReady) {
			finishCrossDualAxisInit();
		}
	}
	ScrollToThumbnail(index);
}
// 获取X列图片数量（前一半）
int ScanStructWidget::GetXColumnImageCount() const
{
	int totalCount = m_sortedFileList.size();
	return totalCount / 2;
}

// 获取Y列图片数量（后一半）
int ScanStructWidget::GetYColumnImageCount() const
{
	int totalCount = m_sortedFileList.size();
	return totalCount - GetXColumnImageCount();
}

// 获取X列图片路径（前一半）
QString ScanStructWidget::GetXColumnImagePath(int index) const
{
	if (m_mode == 0 && index >= 0) {
		int xCount = GetXColumnImageCount();
		if (index < xCount) {
			return m_dirPath + "/" + m_sortedFileList[index];
		}
	}
	return QString();
}

// 获取Y列图片路径（后一半）
QString ScanStructWidget::GetYColumnImagePath(int index) const
{
	if (m_mode == 0 && index >= 0) {
		int xCount = GetXColumnImageCount();
		int yIndex = xCount + index;  // Y列从第 xCount 个开始
		if (yIndex < m_sortedFileList.size()) {
			return m_dirPath + "/" + m_sortedFileList[yIndex];
		}
	}
	return QString();
}

bool ScanStructWidget::convertTiffToPng(const QString& tiffPath, const QString& pngPath, int& w, int& h, int compression /*= 9*/)
{
	// 1. 读取 TIFF 图像
	QImageReader reader(tiffPath);
	reader.setAutoTransform(true);   // 自动应用 EXIF 旋转信息
	QImage image = reader.read();
	if (image.isNull()) {
		qWarning() << "TIFF 加载失败:" << reader.errorString();
		return false;
	}
	QImage croppedPixmap;
	QImage converted;
	//线判断是否需要图片裁剪
	if (m_type == 4) {
		cv::Mat averagedMat = QImageToMat(image);
		cv::Rect averagedRect3D = ui->LargerTiffWidget->getRect();
		/*if (m_isCrossDualAxisMode) {

		}*/
		//else {
			if (m_ExamItem.mode == "3D") {
				if (averagedRect3D.width > 0 && averagedRect3D.height > 0) {
					cv::Mat croppedMat = averagedMat(averagedRect3D).clone();
					croppedPixmap = MatToQImage(croppedMat);
				}
			}
			else {
				cv::Rect averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
				if (averagedRect.width > 0 && averagedRect.height > 0) {
					cv::Mat croppedMat = averagedMat(averagedRect).clone();
					croppedPixmap = MatToQImage(croppedMat);
				}
			}
		//}		
		converted = croppedPixmap.convertToFormat(QImage::Format_ARGB32);
		w = croppedPixmap.width();
		h = croppedPixmap.height();
	}
	else {
		converted = image.convertToFormat(QImage::Format_ARGB32);
		w = image.width();
		h = image.height();
	}

	// 2. 转换为标准格式（确保 PNG 编码器兼容）
	if (converted.isNull()) {
		qWarning() << "图像格式转换失败";
		return false;
	}

	// 3. 保存为 PNG 文件
	QImageWriter writer(pngPath, "PNG");
	writer.setCompression(compression);   // 0～9，9为最高压缩（文件最小）
	writer.setQuality(100);               // PNG 无损，质量参数不影响保真度

	if (!writer.write(converted)) {
		qWarning() << "PNG 保存失败:" << writer.errorString();
		return false;
	}

	qDebug() << "转换成功:" << tiffPath << "->" << pngPath;
	return true;
}

QPixmap ScanStructWidget::GetCrossAxisAveragePixmap(bool isYColumn, int rowIndex)
{
	if (!m_isAveragingMode || m_imagesPerGroup <= 0 || m_averageWindowSize <= 1)
		return QPixmap();

	// 1) 查缓存（命中直接返回，微秒级）
	QString cacheKey = QStringLiteral("%1_%2_%3")
		.arg(isYColumn ? "Y" : "X")
		.arg(rowIndex)
		.arg(m_averageWindowSize);
	{
		QMutexLocker locker(&m_crossAxisCacheMutex);
		auto it = m_crossAxisImageCache.find(cacheKey);
		if (it != m_crossAxisImageCache.end())
			return it.value();
	}

	// 2) 缓存未命中：返回空，由外部调用 RequestCrossAxisAverageAsync 走异步线程
	return QPixmap();
}

void ScanStructWidget::RequestCrossAxisAverageAsync(bool isYColumn, int rowIndex)
{
	if (!m_isAveragingMode || m_imagesPerGroup <= 0 || m_averageWindowSize <= 1)
		return;

	int processedPerGroup = m_imagesPerGroup - m_averageWindowSize + 1;
	if (processedPerGroup <= 0) return;

	int groupIndex = rowIndex / processedPerGroup;
	int offsetInGroup = rowIndex % processedPerGroup;
	int columnStart = isYColumn ? GetXColumnImageCount() : 0;
	int columnEnd = isYColumn ? m_sortedFileList.size() : GetXColumnImageCount();
	int originalStart = columnStart + groupIndex * m_imagesPerGroup + offsetInGroup;

	QList<int> originalIndices;
	for (int i = 0; i < m_averageWindowSize; ++i)
	{
		int idx = originalStart + i;
		if (idx >= columnStart && idx < columnEnd)
			originalIndices.append(idx);
	}
	if (originalIndices.size() < m_averageWindowSize)
		return;

	// 异步计算：每个任务独立一个 QFutureWatcher，计算完自动 delete
	QFutureWatcher<QPixmap>* watcher = new QFutureWatcher<QPixmap>(this);
	connect(watcher, &QFutureWatcher<QPixmap>::finished, this,
		[this, watcher, isYColumn, rowIndex]()
		{
			QPixmap pixmap = watcher->result();
			if (!pixmap.isNull())
				slotCrossAxisAverageCalculated(isYColumn, rowIndex, pixmap);
			watcher->deleteLater();
		});

	QFuture<QPixmap> future = QtConcurrent::run([this, originalIndices]() -> QPixmap {
		return CalculateAveragedImage(originalIndices);
		});
	watcher->setFuture(future);
}

void ScanStructWidget::SyncRadiationLineByImageIndex(int imageIndex)
{
	if (m_ExamItem.mode != "scatter" || !m_radiation || m_ExamItem.num_bscan <= 0 || m_maxPic <= 0)
		return;

	int imagesPerLine = m_maxPic / m_ExamItem.num_bscan;
	if (imagesPerLine <= 0)
		return;

	int lineIndex = imageIndex / imagesPerLine;
	if (lineIndex < 0) lineIndex = 0;
	if (lineIndex >= m_ExamItem.num_bscan) lineIndex = m_ExamItem.num_bscan - 1;

	m_radiation->setSelectedLine(lineIndex);
}

void ScanStructWidget::drawEnfaceSmOverlay()
{
	QMessageBox msgBox(this);
	msgBox.setWindowTitle(tr("提示"));
	msgBox.setIcon(QMessageBox::Warning);
	msgBox.setText(tr("请人工确认扫描位置！"));
	// 设置样式表，修改 QLabel 文字颜色
	msgBox.setStyleSheet("QLabel { color: rgb(252, 91, 21); font-size: 14px; }");
	msgBox.setStandardButtons(QMessageBox::Ok);
	QTimer::singleShot(0, &msgBox, [&msgBox, this]() {
		if (!m_EnfaceLabel) return;

		QRect labelRect = m_EnfaceLabel->geometry();
		QPoint labelGlobal = m_EnfaceLabel->mapToGlobal(QPoint(0, 0));

		int x = labelGlobal.x() + (labelRect.width() - msgBox.width()) / 2;
		int y = labelGlobal.y() + (labelRect.height() - msgBox.height()) / 2;

		msgBox.move(x, y);
		});
	msgBox.exec();
	QString pathSM = m_Record.original_file_path + "/enface_sm.png";
	QFileInfo fiSM(pathSM);
	if (fiSM.exists() && fiSM.isFile()) {
		QPixmap pixSM(pathSM);
		if (!pixSM.isNull()) {
			// 1. 获取底图在控件中的实际显示尺寸和偏移
			QPixmap basePixmap = m_EnfaceLabel->pixmap();
			int baseW = basePixmap.width();
			int baseH = basePixmap.height();
			int labelW = m_EnfaceLabel->width();
			int labelH = m_EnfaceLabel->height();
			int offsetX = (labelW - baseW) / 2;
			int offsetY = (labelH - baseH) / 2;

			// 2. 计算底图缩放比例（原图 400x400 -> 实际显示 baseW x baseH）
			double scaleRatio = static_cast<double>(baseW) / 400.0;

			// 3. 上层图原尺寸 200x100，按相同比例缩放
			int overlayW = qRound(200.0 * scaleRatio);
			int overlayH = qRound(100.0 * scaleRatio);
			QPixmap scaledSM = pixSM.scaled(overlayW, overlayH,
				Qt::KeepAspectRatio, Qt::SmoothTransformation);

			// 4. 创建叠加图，初始位置在底图实际显示区域内居中
			m_enfaceSmOverlay = new QLabel(m_EnfaceLabel);
			m_enfaceSmOverlay->setObjectName("EnfaceSmOverlay");
			m_enfaceSmOverlay->setFixedSize(scaledSM.size());
			m_enfaceSmOverlay->setPixmap(scaledSM);
			m_enfaceSmOverlay->setAlignment(Qt::AlignCenter);

			int initX = offsetX + (baseW - overlayW) / 2;
			int initY = offsetY + (baseH - overlayH) / 2;
			m_enfaceSmOverlay->move(initX, initY);
			m_enfaceSmOverlayInitPos = QPoint(initX, initY);

			// 5. 半透明
			QGraphicsOpacityEffect* opacity = new QGraphicsOpacityEffect(m_enfaceSmOverlay);
			opacity->setOpacity(0.6);
			m_enfaceSmOverlay->setGraphicsEffect(opacity);

			// 6. 启用拖动
			m_enfaceSmOverlay->installEventFilter(this);
			m_enfaceSmOverlay->setCursor(Qt::OpenHandCursor);
			m_enfaceSmOverlay->setFocusPolicy(Qt::StrongFocus);
			m_enfaceSmOverlay->show();
			m_enfaceSmOverlay->raise();   // 保证在 radiation 之上
		}		
	}
	else {
		QMessageBox msgBox2(this);
		msgBox2.setWindowTitle(tr("提示"));
		msgBox2.setIcon(QMessageBox::Warning);
		msgBox2.setText(tr("未找到小的enface图"));
		// 设置样式表，修改 QLabel 文字颜色
		msgBox2.setStyleSheet("QLabel { color: rgb(252, 91, 21); font-size: 14px; }");
		msgBox2.setStandardButtons(QMessageBox::Ok);
		QTimer::singleShot(0, &msgBox2, [&msgBox2, this]() {
			if (!m_EnfaceLabel) return;

			QRect labelRect = m_EnfaceLabel->geometry();
			QPoint labelGlobal = m_EnfaceLabel->mapToGlobal(QPoint(0, 0));

			int x = labelGlobal.x() + (labelRect.width() - msgBox2.width()) / 2;
			int y = labelGlobal.y() + (labelRect.height() - msgBox2.height()) / 2;

			msgBox2.move(x, y);
			});
		msgBox2.exec();
	}
	
}


void ScanStructWidget::ScrollToThumbnail(int index)
{
	if (index < 0 || index >= m_maxPic || !tiffWidgetArray[index])
		return;

	DisplayTiffWidget* target = tiffWidgetArray[index];

	// 防御性检查：确保 widget 还活着且在正确的 parent 下
	if (!target->parentWidget() || target->parentWidget() != ui->TiffMainWidget) {
		qWarning() << "ScrollToThumbnail: invalid widget state at index" << index;
		tiffWidgetArray[index] = nullptr;
		return;
	}

	// 取消上一个高亮
	if (m_lastSelectedThumbnailIndex >= 0 && m_lastSelectedThumbnailIndex < m_maxPic
		&& tiffWidgetArray[m_lastSelectedThumbnailIndex]) {
		DisplayTiffWidget* last = tiffWidgetArray[m_lastSelectedThumbnailIndex];
		if (last->parentWidget() == ui->TiffMainWidget) {
			last->SetSelected(false);
		}
	}

	target->SetSelected(true);
	m_lastSelectedThumbnailIndex = index;

	if (ui->TiffWidgetArea) {
		ui->TiffWidgetArea->ensureWidgetVisible(target, 0, 0);
	}
	//if (ui->TiffWidgetArea && tiffWidgetArray[index]) {
	//	QWidget* target = tiffWidgetArray[index];
	//	QWidget* content = ui->TiffWidgetArea->widget();  // 即 TiffMainWidget

	//	if (content) {
	//		// 计算目标控件左上角在 content widget 坐标系中的 y 坐标
	//		QPoint pos = target->mapTo(content, QPoint(0, 0));
	//		int targetY = pos.y();

	//		QScrollBar* vScroll = ui->TiffWidgetArea->verticalScrollBar();
	//		// 边界保护，防止超出滚动范围
	//		targetY = qBound(vScroll->minimum(), targetY, vScroll->maximum());
	//		vScroll->setValue(targetY);
	//	}
	//}
}

void ScanStructWidget::slotCrossAxisAverageCalculated(bool isYColumn, int rowIndex, const QPixmap& pixmap)
{
	if (pixmap.isNull()) return;

	// 1) 存入缓存
	QString cacheKey = QStringLiteral("%1_%2_%3")
		.arg(isYColumn ? "Y" : "X")
		.arg(rowIndex)
		.arg(m_averageWindowSize);
	{
		QMutexLocker locker(&m_crossAxisCacheMutex);
		int maxCacheSize = qMax(200, m_maxPic * 2 + 50);
		if (m_crossAxisImageCache.size() >= maxCacheSize) {
			auto it = m_crossAxisImageCache.begin();
			m_crossAxisImageCache.erase(it);
		}
		m_crossAxisImageCache[cacheKey] = pixmap;
	}

	// 2) 更新缩略图（如果该行控件还在）
	if (rowIndex >= 0 && rowIndex < m_maxPic) {
		if (!isYColumn) {
			if (rowIndex < m_crossXWidgets.size() && m_crossXWidgets[rowIndex])
				m_crossXWidgets[rowIndex]->SetScaledPixmap(pixmap);
		}
		else {
			if (rowIndex < m_crossYWidgets.size() && m_crossYWidgets[rowIndex])
				m_crossYWidgets[rowIndex]->SetScaledPixmap(pixmap);
		}
	}

	// 3) 如果刚好是当前大图索引，同步更新大图（避免大图空白等待）
	if (m_Index == rowIndex && m_isCrossDualAxisMode) {
		if (!isYColumn && m_largerTiffWidgetX && m_largerTiffWidgetX->isVisible()) {
			m_largerTiffWidgetX->SetMode(m_ExamItem.mode);
			m_largerTiffWidgetX->LoadPixmap(pixmap);
			is_xfirst = true;
			// 异步加载完成后，LargerTiffOperaWidget 内部会重置竖线位置，这里补一次同步
			QTimer::singleShot(50, this, [this]() {
				if (!m_largerTiffWidgetX) return;
				auto* line = m_largerTiffWidgetX->getVerticalLineWidget();
				if (!line) return;
				QGraphicsView* view = m_largerTiffWidgetX->findChild<QGraphicsView*>();
				if (!view || !view->scene()) return;
				QGraphicsPixmapItem* pixmapItem = nullptr;
				for (QGraphicsItem* item : view->scene()->items()) {
					if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
						break;
				}
				int minX = line->getMinX();
				int maxX = line->getMaxX();
				if (pixmapItem && !pixmapItem->pixmap().isNull()) {
					QRectF sceneRect = pixmapItem->sceneBoundingRect();
					QPoint vpLeft = view->mapFromScene(sceneRect.topLeft());
					QPoint vpRight = view->mapFromScene(sceneRect.bottomRight());
					minX = qMin(vpLeft.x(), vpRight.x());
					maxX = qMax(vpLeft.x(), vpRight.x());
				}
				if (maxX <= minX) return;
				line->setXRange(minX, maxX);
				if (m_enfaceLabelVerticalLine && m_enfaceLabelVerticalLine->isVisible()) {
					int xEnface = m_enfaceLabelVerticalLine->getLineX();
					int enfaceMinX = m_enfaceLabelVerticalLine->getMinX();
					int enfaceMaxX = m_enfaceLabelVerticalLine->getMaxX();
					double ratio = 0.5;
					if (enfaceMaxX > enfaceMinX) {
						ratio = static_cast<double>(xEnface - enfaceMinX) / (enfaceMaxX - enfaceMinX);
						ratio = qBound(0.0, ratio, 1.0);
					}
					int xLarger = minX + static_cast<int>(ratio * (maxX - minX));
					line->setLineX(qBound(minX, xLarger, maxX));
					line->update();
				}
				});
		}
		else if (isYColumn && m_largerTiffWidgetY && m_largerTiffWidgetY->isVisible()) {
			m_largerTiffWidgetY->SetMode(m_ExamItem.mode);
			m_largerTiffWidgetY->LoadPixmap(pixmap);
			is_yfirst = true;
			// 异步加载完成后补一次同步
			QTimer::singleShot(50, this, [this]() {
				if (!m_largerTiffWidgetY) return;
				auto* line = m_largerTiffWidgetY->getVerticalLineWidget();
				if (!line) return;
				QGraphicsView* view = m_largerTiffWidgetY->findChild<QGraphicsView*>();
				if (!view || !view->scene()) return;
				QGraphicsPixmapItem* pixmapItem = nullptr;
				for (QGraphicsItem* item : view->scene()->items()) {
					if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
						break;
				}
				int minX = line->getMinX();
				int maxX = line->getMaxX();
				if (pixmapItem && !pixmapItem->pixmap().isNull()) {
					QRectF sceneRect = pixmapItem->sceneBoundingRect();
					QPoint vpLeft = view->mapFromScene(sceneRect.topLeft());
					QPoint vpRight = view->mapFromScene(sceneRect.bottomRight());
					minX = qMin(vpLeft.x(), vpRight.x());
					maxX = qMax(vpLeft.x(), vpRight.x());
				}
				if (maxX <= minX) return;
				line->setXRange(minX, maxX);
				if (m_enfaceLabelHorizontalLine && m_enfaceLabelHorizontalLine->isVisible()) {
					int yEnface = m_enfaceLabelHorizontalLine->getLineY();
					int enfaceMinY = m_enfaceLabelHorizontalLine->getMinY();
					int enfaceMaxY = m_enfaceLabelHorizontalLine->getMaxY();
					double ratio = 0.5;
					if (enfaceMaxY > enfaceMinY) {
						ratio = static_cast<double>(yEnface - enfaceMinY) / (enfaceMaxY - enfaceMinY);
						ratio = qBound(0.0, ratio, 1.0);
					}
					int xLarger = minX + static_cast<int>(ratio * (maxX - minX));
					line->setLineX(qBound(minX, xLarger, maxX));
					line->update();
				}
				});
		}
	}
	if (m_crossDualAxisInitPending) {
		bool xReady = !m_largerTiffWidgetX->isVisible()
			|| !GetCrossAxisAveragePixmap(false, m_Index).isNull();
		bool yReady = !m_largerTiffWidgetY->isVisible()
			|| !GetCrossAxisAveragePixmap(true, m_Index).isNull();
		if (xReady && yReady) {
			finishCrossDualAxisInit();
		}
	}
}

void ScanStructWidget::slotRadiationLineSelected(int lineIndex)
{
	if (m_ExamItem.mode != "scatter" || m_maxPic <= 0 || m_ExamItem.num_bscan <= 0)
		return;

	int imagesPerLine = m_maxPic / m_ExamItem.num_bscan;
	if (imagesPerLine <= 0)
		return;

	// 计算该线对应的第一张图索引
	int imageIndex = lineIndex * imagesPerLine;
	if (imageIndex < 0) imageIndex = 0;
	if (imageIndex >= m_maxPic) imageIndex = m_maxPic - 1;

	slotTiffPMClicked(imageIndex);
}

void ScanStructWidget::slotLoadCrossAxisBatch()
{
	const int BATCH_SIZE = 3; // 每帧最多 3 行（6 张图），可根据机器性能调
	int loaded = 0;

	while (m_crossAxisBatchIndex < m_maxPic && loaded < BATCH_SIZE) {
		int i = m_crossAxisBatchIndex;

		if (m_isAveragingMode) {
			// X 列：先查缓存，未命中则走异步
			QPixmap xAvg = GetCrossAxisAveragePixmap(false, i);
			if (!xAvg.isNull() && i < m_crossXWidgets.size() && m_crossXWidgets[i]) {
				m_crossXWidgets[i]->SetScaledPixmap(xAvg);
			}
			else {
				RequestCrossAxisAverageAsync(false, i);
			}

			// Y 列
			QPixmap yAvg = GetCrossAxisAveragePixmap(true, i);
			if (!yAvg.isNull() && i < m_crossYWidgets.size() && m_crossYWidgets[i]) {
				m_crossYWidgets[i]->SetScaledPixmap(yAvg);
			}
			else {
				RequestCrossAxisAverageAsync(true, i);
			}
		}
		else {
			// 非平均模式：直接加载原图
			if (i < m_crossXWidgets.size() && m_crossXWidgets[i]) {
				QString xPath = GetXColumnImagePath(i);
				if (!xPath.isEmpty()) m_crossXWidgets[i]->ShowTiffPixmap(xPath);
			}
			if (i < m_crossYWidgets.size() && m_crossYWidgets[i]) {
				QString yPath = GetYColumnImagePath(i);
				if (!yPath.isEmpty()) m_crossYWidgets[i]->ShowTiffPixmap(yPath);
			}
		}

		++m_crossAxisBatchIndex;
		++loaded;
	}

	if (m_crossAxisBatchIndex >= m_maxPic) {
		m_crossAxisBatchTimer->stop();
	}
}

void ScanStructWidget::ShowImageAt(int index)
{
	if (index < 0 || index >= m_maxPic) return;

	if (m_isCrossDualAxisMode) {
		UpdateCrossDualAxisImages(index);
		return;
	}

	m_isInternalCall = true;
	slotTiffPMClicked(index);
	m_isInternalCall = false;
}

QString ScanStructWidget::GetExamMode() const
{
	if (!m_currentDisplayMode.isEmpty())
		return m_currentDisplayMode;
	return m_ExamItem.mode;
}


void ScanStructWidget::ClearAndPrepareForModeSwitch(const QString& targetMode)
{
	// 1. 标准 UI 清理（删控件、停定时器、重置显隐为单线状态）
	ClearDisplayTiffWidget();

	// 2. 彻底清空路径与索引，防止旧数据被新布局复用
	m_sortedFileList.clear();
	m_fileNameList.clear();
	m_dirPath.clear();
	m_LargeTiffPath.clear();
	m_Index = 0;
	m_currentEnfacePath.clear();

	// 3. 清空平均模式缓存
	ClearAveragedImageCache();
	for (AverageImageCalculatorThread* thred : m_averageCalculatorThreads)
	{
		if (thred) thred->clearTasks();
	}
	m_isAveragingMode = false;
	m_averageWindowSize = 8;
	m_originalImageCount = 0;
	m_processedImageCount = 0;
	m_groupCount = 0;
	m_imagesPerGroup = 0;
	m_imageGroups.clear();

	// 4. 记录当前被强制同步的显示模式
	m_currentDisplayMode = targetMode;

	// 5. 根据目标模式预切布局（空白）
	if (targetMode == "cross") {
		// 双眼/随访用横向十字布局
		SetCrossDualAxisMode(true, true);
	}
}


void ScanStructWidget::SetTypeLabel(const QString& text)
{
	m_typeLabelText = text;
	if (ui->LargerTiffWidget) {
		ui->LargerTiffWidget->setTypeLabel(text);
	}
	if (m_largerTiffWidgetX) {
		m_largerTiffWidgetX->setTypeLabel(text);
	}
}

void ScanStructWidget::SetCompactDualEyeLayout(bool enable)
{
	// ---------- 1. 先拆除旧布局 ----------
	QLayout* old = ui->LargerTiffMainWidget->layout();
	if (old) {
		while (QLayoutItem* item = old->takeAt(0)) {
			if (QWidget* w = item->widget())
				w->setParent(ui->LargerTiffMainWidget);
			delete item;
		}
		delete old;
	}
	SetVerticalLineVisible(m_verticalLineVisible);
	if (!enable) {
		// 恢复为默认的垂直布局（单眼原始布局）
		QVBoxLayout* v = new QVBoxLayout(ui->LargerTiffMainWidget);
		v->setContentsMargins(0, 0, 0, 0);
		v->setSpacing(2);
		v->addWidget(ui->LargerTiffWidget, 1);
		v->addWidget(ui->AxesDisplayWidget, 0);
		v->addWidget(m_crossDualAxisContainer, 1); // 容器仍在布局内，只是默认隐藏

		ui->LargerTiffWidget->setVisible(!m_isCrossDualAxisMode);
		ui->AxesDisplayWidget->setVisible(!m_isCrossDualAxisMode);
		m_crossDualAxisContainer->setVisible(m_isCrossDualAxisMode);

		m_crossLayout = v;
		m_isCompactDualEyeLayout = false;
		m_crossDualAxisAutoSwitched = false;   
		m_crossDualAxisHorizontal = false;     
		return;
	}

	// ---------- 2. 创建紧凑水平布局（大图 | 坐标轴） ----------
	QHBoxLayout* h = new QHBoxLayout(ui->LargerTiffMainWidget);
	h->setContentsMargins(0, 0, 0, 0);
	h->setSpacing(0);

	ui->LargerTiffWidget->setMinimumSize(400, 400);
	ui->LargerTiffWidget->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	ui->LargerTiffWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

	ui->AxesDisplayWidget->setMinimumSize(542, 400);
	ui->AxesDisplayWidget->setMaximumSize(542, QWIDGETSIZE_MAX);
	ui->AxesDisplayWidget->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	ui->AxesDisplayWidget->setFixedWidth(542);

	h->addWidget(ui->LargerTiffWidget);
	h->addWidget(ui->AxesDisplayWidget);

	// ---------- 3. 确保十字双轴容器已创建并纳入同一布局 ----------
	if (!m_crossDualAxisContainer) {
		m_crossDualAxisContainer = new QWidget(ui->LargerTiffMainWidget);
		m_crossDualAxisContainer->setObjectName("CrossDualAxisContainer");
	}
	// 重建容器内部默认布局（竖向，单眼默认）
	if (m_crossDualAxisContainer->layout()) {
		QLayout* oldContainerLayout = m_crossDualAxisContainer->layout();
		while (QLayoutItem* item = oldContainerLayout->takeAt(0)) {
			if (QWidget* w = item->widget())
				w->setParent(m_crossDualAxisContainer);
			delete item;
		}
		delete oldContainerLayout;
	}
	QVBoxLayout* v = new QVBoxLayout(m_crossDualAxisContainer);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(2);
	if (m_largerTiffWidgetX) v->addWidget(m_largerTiffWidgetX, 1);
	if (m_largerTiffWidgetY) v->addWidget(m_largerTiffWidgetY, 1);
	if (m_crossBottomPanel)  v->addWidget(m_crossBottomPanel, 0);

	h->addWidget(m_crossDualAxisContainer, 1);

	// ---------- 4. 外层尺寸策略 ----------
	ui->LargerTiffMainWidget->setMinimumSize(600, 490);
	ui->LargerTiffMainWidget->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	ui->LargerTiffMainWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

	if (ui->ScanStructMainWidget) {
		ui->ScanStructMainWidget->setMinimumSize(800, 490);
		ui->ScanStructMainWidget->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
		ui->ScanStructMainWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	}
	this->setMinimumSize(800, 490);
	this->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
	this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

	// 缩略图区固定 218 宽
	ui->MultipleTiffWidget->setMinimumSize(218, 400);
	ui->MultipleTiffWidget->setMaximumSize(218, QWIDGETSIZE_MAX);
	ui->MultipleTiffWidget->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	if (ui->TiffWidgetArea) {
		ui->TiffWidgetArea->setMaximumSize(218, QWIDGETSIZE_MAX);
		ui->TiffWidgetArea->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	}

	m_crossLayout = h;
	m_isCompactDualEyeLayout = true;

	// ========== 5. 关键：根据当前模式同步初始显隐 ==========
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (itemPtr != nullptr) {
		m_ExamItem = *itemPtr;
	}
	if (m_ExamItem.mode == "cross") {
		// 当前是十字模式 -> 显示 X/Y 大图容器，隐藏普通大图+坐标轴
		ui->LargerTiffWidget->setVisible(false);
		ui->AxesDisplayWidget->setVisible(false);
		m_crossDualAxisContainer->setVisible(true);
		if (m_largerTiffWidgetX) m_largerTiffWidgetX->setVisible(true);
		if (m_largerTiffWidgetY) m_largerTiffWidgetY->setVisible(true);
		if (m_crossBottomPanel)  m_crossBottomPanel->setVisible(true);
	}
	else {
		// 当前是单线模式 -> 显示普通大图+坐标轴，隐藏十字容器
		ui->LargerTiffWidget->setVisible(true);
		ui->AxesDisplayWidget->setVisible(true);
		m_crossDualAxisContainer->setVisible(false);
		if (m_largerTiffWidgetX) m_largerTiffWidgetX->setVisible(false);
		if (m_largerTiffWidgetY) m_largerTiffWidgetY->setVisible(false);
		if (m_crossBottomPanel)  m_crossBottomPanel->setVisible(false);
	}
}

// 辅助：计算 X 列处理后的数量，用于得到 Y 列的全局索引
int ScanStructWidget::GetCrossXProcessedCount() const
{
	int xRaw = GetXColumnImageCount();
	if (!m_isAveragingMode || m_imagesPerGroup <= 0)
		return xRaw;

	int perGroup = m_imagesPerGroup - m_averageWindowSize + 1;
	return (perGroup > 0) ? (xRaw / m_imagesPerGroup) * perGroup : xRaw;
}

// ---------- 普通单线大图 ----------
void ScanStructWidget::slotLargerTiffAddToPrint()
{
	if (m_Index < 0 || m_Index >= m_maxPic || !tiffWidgetArray[m_Index])
		return;

	QString imgPath = GetImagePathByIndex(m_Index);
	if (imgPath.isEmpty()) return;

	tiffWidgetArray[m_Index]->SetCheckBoxChecked(true);
	HandleImageToScreenshotDir(imgPath, true, m_Index);
}

void ScanStructWidget::slotLargerTiffRemoveFromPrint()
{
	if (m_Index < 0 || m_Index >= m_maxPic || !tiffWidgetArray[m_Index])
		return;

	QString imgPath = GetImagePathByIndex(m_Index);
	if (imgPath.isEmpty()) return;

	tiffWidgetArray[m_Index]->SetCheckBoxChecked(false);
	HandleImageToScreenshotDir(imgPath, false, m_Index);
}

void ScanStructWidget::slotLargerTiffClearAllPrint()
{
	// 1. 遍历已选数据，删除截图目录中的 TIFF 和 PNG
	for (auto it = m_checkedFileDatas.begin(); it != m_checkedFileDatas.end(); ++it)
	{
		QStringList data = it.value();
		if (!data.isEmpty())
		{
			QString pngPath = data.at(0);
			QFile::remove(pngPath);

			// 同名 TIFF 一并删除
			QString tiffPath = pngPath;
			tiffPath.replace(".png", ".tiff");
			QFile::remove(tiffPath);
		}
	}

	// 2. 清空内部记录
	m_checkedFileDatas.clear();

	// 3. 清空界面上所有 DisplayTiffWidget 的 CheckBox
	ResetAllCheckBoxes();

	// 4. 删除 tempInfo.json，防止残留索引
	if (!m_Record.original_file_path.isEmpty())
	{
		QString jsonFilePath = m_Record.original_file_path + "/calibratScreenshot3D/tempInfo.json";
		if (QFile::exists(jsonFilePath))
		{
			if (QFile::remove(jsonFilePath))
				qDebug() << "Removed tempInfo.json:" << jsonFilePath;
			else
				qWarning() << "Failed to remove tempInfo.json:" << jsonFilePath;
		}
	}

	qDebug() << "Cleared all print selections from context menu.";
}

// ---------- 十字双轴 X 列大图 ----------
void ScanStructWidget::slotLargerTiffXAddToPrint()
{
	if (m_Index < 0 || m_Index >= m_maxPic) return;
	if (m_Index >= m_crossXWidgets.size() || !m_crossXWidgets[m_Index]) return;

	QString imgPath = GetImagePathByIndex(m_Index);
	if (imgPath.isEmpty()) return;

	m_crossXWidgets[m_Index]->SetCheckBoxChecked(true);
	HandleImageToScreenshotDir(imgPath, true, m_Index, 1);
}

void ScanStructWidget::slotLargerTiffXRemoveFromPrint()
{
	if (m_Index < 0 || m_Index >= m_maxPic) return;
	if (m_Index >= m_crossXWidgets.size() || !m_crossXWidgets[m_Index]) return;

	QString imgPath = GetImagePathByIndex(m_Index);
	if (imgPath.isEmpty()) return;

	m_crossXWidgets[m_Index]->SetCheckBoxChecked(false);
	HandleImageToScreenshotDir(imgPath, false, m_Index, 1);
}

// ---------- 十字双轴 Y 列大图 ----------
void ScanStructWidget::slotLargerTiffYAddToPrint()
{
	if (m_Index < 0 || m_Index >= m_maxPic) return;
	if (m_Index >= m_crossYWidgets.size() || !m_crossYWidgets[m_Index]) return;

	int xProcessedCount = GetCrossXProcessedCount();
	int globalIdx = m_Index + xProcessedCount;

	QString imgPath = GetImagePathByIndex(globalIdx);
	if (imgPath.isEmpty()) return;

	m_crossYWidgets[m_Index]->SetCheckBoxChecked(true);
	HandleImageToScreenshotDir(imgPath, true, globalIdx, 2, xProcessedCount);
}

void ScanStructWidget::slotLargerTiffYRemoveFromPrint()
{
	if (m_Index < 0 || m_Index >= m_maxPic) return;
	if (m_Index >= m_crossYWidgets.size() || !m_crossYWidgets[m_Index]) return;

	int xProcessedCount = GetCrossXProcessedCount();
	int globalIdx = m_Index + xProcessedCount;

	QString imgPath = GetImagePathByIndex(globalIdx);
	if (imgPath.isEmpty()) return;

	m_crossYWidgets[m_Index]->SetCheckBoxChecked(false);
	HandleImageToScreenshotDir(imgPath, false, globalIdx, 2, xProcessedCount);
}

QString ScanStructWidget::GetDenoisedCacheKey(int index) const
{
	if (m_isAveragingMode)
	{
		return QStringLiteral("denoised_averaged_%1_%2")
			.arg(index)
			.arg(m_averageWindowSize);
	}
	else
	{
		QString path = GetImagePathByIndex(index);
		if (path.isEmpty())
			return QStringLiteral("denoised_invalid_%1").arg(index);
		return QStringLiteral("denoised_%1").arg(path);
	}
}

QPixmap ScanStructWidget::GetDenoisedImageByIndex(int index)
{
	if (index < 0)
		return QPixmap();

	QString cacheKey = GetDenoisedCacheKey(index);

	{
		QMutexLocker locker(&m_denoisedCacheMutex);
		if (m_denoisedImageCache.contains(cacheKey))
		{
			qDebug() << "[Denoise] Cache hit for index:" << index << "key:" << cacheKey;
			return m_denoisedImageCache[cacheKey];
		}
	}

	return QPixmap();
}

QPixmap ScanStructWidget::GetDenoisedImageByPath(const QString& imagePath)
{
	if (imagePath.isEmpty())
		return QPixmap();

	QString cacheKey = QStringLiteral("denoised_%1").arg(imagePath);

	{
		QMutexLocker locker(&m_denoisedCacheMutex);
		if (m_denoisedImageCache.contains(cacheKey))
			return m_denoisedImageCache[cacheKey];
	}

	return QPixmap();
}

void ScanStructWidget::ClearDenoisedImageCache()
{
	QMutexLocker locker(&m_denoisedCacheMutex);
	m_denoisedImageCache.clear();
	qDebug() << "[Denoise] Cleared denoised image cache.";
}

QPixmap ScanStructWidget::PerformSingleImageDenoising(const QPixmap& sourcePixmap, RealTimeDenoised* denoiseEngine)
{
	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Source pixmap is null, cannot denoise.";
		return QPixmap();
	}

	std::vector < cv::Mat > inputImgs;
	cv::Mat mat = QPixmapToMat(sourcePixmap);
	if (!mat.empty()) {
		inputImgs.push_back(mat);
	}

	std::vector < cv::Mat > outputImgs;
	if (!denoiseEngine)
	{
		qWarning() << "[Denoise] Denoise engine is null!";
		return QPixmap();
	}

	const char* result = denoiseEngine->RunSession(inputImgs, outputImgs, 1);
	if (result != RET_OK || outputImgs.empty() || outputImgs[0].empty())
	{
		qWarning() << "[Denoise] RunSession failed:" << (result ? result : "unknown error");
		return QPixmap();
	}

	cv::Mat& outMat = outputImgs[0];

	QPixmap denoisedPixmap = MatToQPixmap(outMat);

	qDebug() << "[Denoise] Single image denoising completed. Size:"
		<< denoisedPixmap.width() << "x" << denoisedPixmap.height()
		<< "channels:" << outMat.channels();

	return denoisedPixmap;
}

void ScanStructWidget::slotLargerTiffDenoising()
{
	if (m_isDenoisingRunning)
	{
		qDebug() << "[Denoise] Denoising already in progress, ignoring duplicate request.";
		return;
	}

	m_isDenoisingRunning = true;
	qDebug() << "[Denoise] Starting single image denoising for index:" << m_Index;

	std::vector<const char*> inputNames = { "input_1" };
	std::vector<const char*> outputNames = { "subtract" };
	const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised_Deep_Shuffle.onnx";
	RealTimeDenoised* denoiseEngine = new RealTimeDenoised(inputNames, outputNames, modelPath);

	QPixmap sourcePixmap;

	QGraphicsView* view = ui->LargerTiffWidget->findChild<QGraphicsView*>();
	if (view && view->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : view->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			sourcePixmap = pixmapItem->pixmap();
		}
	}

	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Cannot get source image for denoising.";
		delete denoiseEngine;
		m_isDenoisingRunning = false;
		return;
	}

	QPixmap denoisedPixmap = PerformSingleImageDenoising(sourcePixmap, denoiseEngine);

	if (!denoisedPixmap.isNull())
	{
		ui->LargerTiffWidget->LoadPixmap(denoisedPixmap,false);
		is_first = false;
		qDebug() << "[Denoise] Denoised image displayed.";
	}
	else
	{
		qWarning() << "[Denoise] Denoising failed, keeping original image.";
	}

	delete denoiseEngine;
	m_isDenoisingRunning = false;
}
void ScanStructWidget::slotLargerTiffXDenoising()
{
	if (m_isDenoisingRunning)
	{
		qDebug() << "[Denoise] Denoising already in progress, ignoring duplicate request.";
		return;
	}

	m_isDenoisingRunning = true;
	qDebug() << "[Denoise] Starting single image denoising for index:" << m_Index;

	std::vector<const char*> inputNames = { "input_1" };
	std::vector<const char*> outputNames = { "subtract" };
	const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised_Deep_Shuffle.onnx";
	RealTimeDenoised* denoiseEngine = new RealTimeDenoised(inputNames, outputNames, modelPath);

	QPixmap sourcePixmap;

	QGraphicsView* view = m_largerTiffWidgetX->findChild<QGraphicsView*>();
	if (view && view->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : view->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			sourcePixmap = pixmapItem->pixmap();
		}
	}

	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Cannot get source image for denoising.";
		delete denoiseEngine;
		m_isDenoisingRunning = false;
		return;
	}

	QPixmap denoisedPixmap = PerformSingleImageDenoising(sourcePixmap, denoiseEngine);

	if (!denoisedPixmap.isNull())
	{
		m_largerTiffWidgetX->LoadPixmap(denoisedPixmap, false);
		is_xfirst = false;
		qDebug() << "[Denoise] Denoised image displayed.";
	}
	else
	{
		qWarning() << "[Denoise] Denoising failed, keeping original image.";
	}

	delete denoiseEngine;
	m_isDenoisingRunning = false;
}

void ScanStructWidget::slotLargerTiffYDenoising()
{
	if (m_isDenoisingRunning)
	{
		qDebug() << "[Denoise] Denoising already in progress, ignoring duplicate request.";
		return;
	}

	m_isDenoisingRunning = true;
	qDebug() << "[Denoise] Starting single image denoising for index:" << m_Index;

	std::vector<const char*> inputNames = { "input_1" };
	std::vector<const char*> outputNames = { "subtract" };
	const ORTCHAR_T* modelPath = L"../conf/DL_model/RealTimeDenoised_Deep_Shuffle.onnx";
	RealTimeDenoised* denoiseEngine = new RealTimeDenoised(inputNames, outputNames, modelPath);

	QPixmap sourcePixmap;

	QGraphicsView* view = m_largerTiffWidgetY->findChild<QGraphicsView*>();
	if (view && view->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : view->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			sourcePixmap = pixmapItem->pixmap();
		}
	}

	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Cannot get source image for denoising.";
		delete denoiseEngine;
		m_isDenoisingRunning = false;
		return;
	}

	QPixmap denoisedPixmap = PerformSingleImageDenoising(sourcePixmap, denoiseEngine);

	if (!denoisedPixmap.isNull())
	{
		m_largerTiffWidgetY->LoadPixmap(denoisedPixmap, false);
		is_yfirst = false;
		qDebug() << "[Denoise] Denoised image displayed.";
	}
	else
	{
		qWarning() << "[Denoise] Denoising failed, keeping original image.";
	}

	delete denoiseEngine;
	m_isDenoisingRunning = false;
}

bool ScanStructWidget::SavePixmapAsTiff(const QPixmap& pixmap, const QString& filePath)
{
	if (pixmap.isNull())
		return false;

	// 转换为灰度图
	QImage image = pixmap.toImage();
	if (image.isNull())
		return false;

	if (image.format() != QImage::Format_Grayscale8)
	{
		image = image.convertToFormat(QImage::Format_Grayscale8);
	}

	int width = image.width();
	int height = image.height();

	// 使用 libtiff 写入
	TIFF* tiff = TIFFOpen(filePath.toStdString().c_str(), "w");
	if (!tiff)
	{
		qWarning() << "[Denoise] Failed to open TIFF file for writing:" << filePath;
		return false;
	}

	// 设置 TIFF 标签
	TIFFSetField(tiff, TIFFTAG_IMAGEWIDTH, width);
	TIFFSetField(tiff, TIFFTAG_IMAGELENGTH, height);
	TIFFSetField(tiff, TIFFTAG_BITSPERSAMPLE, 8);
	TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);  // 单通道灰度
	TIFFSetField(tiff, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_MINISBLACK);  // 灰度图像
	TIFFSetField(tiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
	TIFFSetField(tiff, TIFFTAG_COMPRESSION, COMPRESSION_NONE);  // 无压缩
	TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
	TIFFSetField(tiff, TIFFTAG_ROWSPERSTRIP, height);  // 整个图像作为一个strip

	// 写入图像数据
	for (int y = 0; y < height; y++)
	{
		const uchar* line = image.constScanLine(y);
		if (TIFFWriteScanline(tiff, (tdata_t)line, y, 0) == -1)
		{
			qWarning() << "[Denoise] Failed to write scanline" << y << "to TIFF file";
			TIFFClose(tiff);
			QFile::remove(filePath);
			return false;
		}
	}

	TIFFClose(tiff);
	qDebug() << "[Denoise] TIFF saved successfully:" << filePath
		<< "Size:" << width << "x" << height;
	return true;
}

void ScanStructWidget::slotLargerTiffOptimize()
{
	qDebug() << "LargerTiff clicked magic";
	QPixmap sourcePixmap;

	QGraphicsView* view = ui->LargerTiffWidget->findChild<QGraphicsView*>();
	if (view && view->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : view->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			sourcePixmap = pixmapItem->pixmap();
		}
	}

	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Cannot get source image for denoising.";
		return;
	}
	QPixmap optimizePixmap = MatToQPixmap(Denoised::enhanceIterativePipeline(QPixmapToMat(sourcePixmap), is_first));
	if (!optimizePixmap.isNull())
	{
		ui->LargerTiffWidget->LoadPixmap(optimizePixmap, false);
		is_first = false;
		qDebug() << "[Optimize] Optimize image displayed.";
	}
}
void ScanStructWidget::slotLargerTiffXOptimize()
{
	QPixmap sourcePixmap;

	QGraphicsView* view = m_largerTiffWidgetX->findChild<QGraphicsView*>();
	if (view && view->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : view->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			sourcePixmap = pixmapItem->pixmap();
		}
	}

	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Cannot get source image for denoising.";
		return;
	}
	QPixmap optimizePixmap = MatToQPixmap(Denoised::enhanceIterativePipeline(QPixmapToMat(sourcePixmap),is_xfirst));
	if (!optimizePixmap.isNull())
	{
		m_largerTiffWidgetX->LoadPixmap(optimizePixmap, false);
		is_xfirst = false;
		qDebug() << "[Optimize] Optimize image displayed.";
	}
	qDebug() << "LargerTiffX clicked magic";
}
void ScanStructWidget::slotLargerTiffYOptimize()
{
	qDebug() << "LargerTiffY clicked magic";
	QPixmap sourcePixmap;

	QGraphicsView* view = m_largerTiffWidgetY->findChild<QGraphicsView*>();
	if (view && view->scene())
	{
		QGraphicsPixmapItem* pixmapItem = nullptr;
		for (QGraphicsItem* item : view->scene()->items())
		{
			if ((pixmapItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(item)))
				break;
		}
		if (pixmapItem && !pixmapItem->pixmap().isNull())
		{
			sourcePixmap = pixmapItem->pixmap();
		}
	}

	if (sourcePixmap.isNull())
	{
		qWarning() << "[Denoise] Cannot get source image for denoising.";
		return;
	}
	QPixmap optimizePixmap = MatToQPixmap(Denoised::enhanceIterativePipeline(QPixmapToMat(sourcePixmap),is_yfirst));
	if (!optimizePixmap.isNull())
	{
		m_largerTiffWidgetY->LoadPixmap(optimizePixmap, false);
		is_yfirst = false;
		qDebug() << "[Optimize] Optimize image displayed.";
	}
}

bool ScanStructWidget::EnsureEnfaceGenerated()
{
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (!itemPtr || itemPtr->mode != "3D") return true;

	QString enfacePath = m_Record.original_file_path + "/enface0.tiff";
	if (QFile::exists(enfacePath)) return true;
	if (s_enfaceGenerationRequested.contains(m_Record.original_file_path)) return false;

	QString originalPath = m_Record.original_file_path + "/original";
	QDir originalDir(originalPath);
	if (!originalDir.exists()) return true;

	QStringList filters; filters << "*.tiff" << "*.tif";
	QStringList fileList = originalDir.entryList(filters, QDir::Files);
	fileList.removeAll("10086.tiff");
	if (fileList.isEmpty()) return true;

	s_enfaceGenerationRequested.insert(m_Record.original_file_path);

	bool wasEmpty = (m_Index < 0 || m_maxPic == 0);

	GenerateEnfaceThread* thread = new GenerateEnfaceThread(this);
	connect(thread, &GenerateEnfaceThread::signalEnfaceGenerated,
		this, [this, thread, wasEmpty](bool success, const QString&) {
			thread->deleteLater();
			s_enfaceGenerationRequested.remove(m_Record.original_file_path);

			if (success) {
				QTimer::singleShot(300, this, [this, wasEmpty]() {
					const ExamItem* currentItem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
					if (!currentItem || currentItem->mode != "3D") return;

					if (wasEmpty) {
						AddOriginDisplayTiffWidget();
					}
					else {
						RefreshEnfaceDisplay();
					}
					});
			}
		}, Qt::QueuedConnection);

	thread->SetOriginalImagePath(originalPath);
	thread->SetOutputEnfacePath(enfacePath);
	thread->start();

	return false;
}

void ScanStructWidget::RefreshEnfaceDisplay()
{
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (!itemPtr || itemPtr->mode != "3D") return;

	QString enfacePath0 = m_Record.original_file_path + "/enface0.tiff";
	QString enfacePath1 = m_Record.original_file_path + "/enface1.tiff";
	QFileInfo fi0(enfacePath0), fi1(enfacePath1);

	QString selectedPath;
	if (fi0.exists()) selectedPath = enfacePath0;
	else if (fi1.exists()) selectedPath = enfacePath1;
	else return;

	m_currentEnfacePath = selectedPath;

	if (!m_EnfaceLabel) {
		// 如果 enface label 不存在，说明界面还没初始化，需要完整加载
		AddOriginDisplayTiffWidget();
		return;
	}

	QPixmap enfacePixmap(selectedPath);
	if (enfacePixmap.isNull()) return;

	const int FIXED_WIDTH = 218;
	QPixmap scaled = enfacePixmap.scaled(FIXED_WIDTH, enfacePixmap.height(),
		Qt::KeepAspectRatio, Qt::SmoothTransformation);
	m_EnfaceLabel->setFixedHeight(scaled.height());
	m_EnfaceLabel->setPixmap(scaled);

	// 更新线的范围
	int imgW = scaled.width(), imgH = scaled.height();
	int lblW = m_EnfaceLabel->width(), lblH = m_EnfaceLabel->height();
	int offX = (lblW - imgW) / 2, offY = (lblH - imgH) / 2;
	int minX = offX, maxX = offX + imgW, minY = offY, maxY = offY + imgH;

	if (m_enfaceLabelVerticalLine) {
		m_enfaceLabelVerticalLine->setXRange(minX, maxX);
		m_enfaceLabelVerticalLine->setYRange(minY, maxY);
		m_enfaceLabelVerticalLine->setLineX(qBound(minX, m_enfaceLabelVerticalLine->getLineX(), maxX));
	}
	if (m_enfaceLabelHorizontalLine) {
		m_enfaceLabelHorizontalLine->setXRange(minX, maxX);
		m_enfaceLabelHorizontalLine->setYRanage(minY, maxY);
		m_enfaceLabelHorizontalLine->setLineY(qBound(minY, m_enfaceLabelHorizontalLine->getLineY(), maxY));
	}

	m_EnfaceLabel->update();
}


