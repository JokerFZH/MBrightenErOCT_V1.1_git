#include "PrintReportDialog.h"
#include "ui_PrintReportDialog.h"
#include "ImageSelectionPanel.h"
#include "HistoryPrintDialog.h"
#include <QCloseEvent>
#include <QFile>
#include <QHBoxLayout>
#include <algorithm>  
#include <QFileInfo>  
#include <QPdfWriter>
#include <algorithm>

#include "../DBControl/ExamItemManager.h"
#include "../DBControl/DoctorManager.h"
#include "../Common/Pubh/SettingInfo.h"
#include "../QtCommon/XmlCfgRecord.h"
#include "../3D-Viewer/ViewPanel3D.h"
#include "OCTAPrintWidget.h"

#include <QStackedWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QPixmap>
#include <QPrinter>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QThread>
#include <QMessageBox>
#include <QtWidgets/QGridLayout>
#include <QImageWriter>

#include <vector>
#include  "singleEnfaceDetail.h"
#include "FactoryReportDetail.h"
#include "ReportHtmlGenerator.h"
#include "ReportPreviewWidget.h"
#include "ImageProcessor.h"

namespace PrintFilePath{
	
	// B-Scan 图片路径 
	constexpr auto B_SCAN_PATH					=	"/calibratScreenshot3D";
	// 大范围Enface 图片
	constexpr auto WIDE_RANGE_ENFACE_PATH		= "/enface_merge.png";
	constexpr auto WIDE_RANGE_ENFACE_NAME		= "enface_merge.png";
	// 小范围Enface 图片
	constexpr auto WIDE_RANGE_ENFACE_3D_NAME			= "enface0.tiff";
	constexpr auto WIDE_RANGE_ENFACE_3D_PNG_NAME		= "enface0.png";
	// 大范围Enface X图片
	constexpr auto WIDE_RANGE_ENFACE_X_PATH		= "/enface_merge_X.png";
	// 大范围Enface Y图片
	constexpr auto WIDE_RANGE_ENFACE_Y_PATH		= "/enface_merge_Y.png";
	// 平均去噪后原图文件夹
	constexpr auto DENOISING_PATH				=	"/denoising";
	// 原图文件夹
	constexpr auto ORIGINAL_PATH				=	"/original";
	// 打印临时存图文件夹
	constexpr auto TEMPORARYFILE_PATH			=	"/TemporaryFile";

	// 配置文件路径
	constexpr auto DEFAULT_PATH					=	"../conf/OCT_params_default.xml";
}

static constexpr double EXAMITEM_LENGTH_A		= 20.00;							// 扫描范围
static constexpr double EXAMITEM_WIDTH_B		= 16.5;								// 扫描范围
static constexpr auto   OCT_IMAGE_PATH_NAME		= "octImagePath";					// html模板中，b-scan图的命名 用作查询模板图片大小
static constexpr auto   OCT_ENFACE_PATH_NAME	= "octEnfacePath";					// html模板中，octEnfacePath图的命名 用作查询模板图片大小
static constexpr auto   OCT_ENFACE_PRECISE_PATH = "octEnfacePrecisePath";			// html模板中，octEnfacePath图的命名 用作查询模板图片大小

Q_GLOBAL_STATIC(PrintReportDialog, p_StaticDialog);

PrintReportDialog::PrintReportDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::PrintReportDialog())
	, m_ComboxIndex(0)
	, p_ImageSelectionPanel(nullptr)
	, m_followUpJpgPages(0)
	, m_doubleEyeJpgPages(0)
	, m_averagePages(0)
	, p_OCTAPrintWidget(nullptr)

	, m_AllPage(0)
{
	ui->setupUi(this);
	init();
}

PrintReportDialog::~PrintReportDialog()
{
	delete ui;
}

PrintReportDialog* PrintReportDialog::GetInstance()
{
	return p_StaticDialog;
}

void PrintReportDialog::SetParentWidget(QWidget* w)
{
	this->setParent(w);
}

void PrintReportDialog::SetCheckBoxIndex(std::vector<int> index, std::vector<int> leftVec, std::vector<int> rightVec, std::vector<int> lastVec, std::vector<int> nowVec)
{
	m_checkBoxIndex = index;
	m_RightcheckBoxIndex = rightVec;
	m_LeftcheckBoxIndex = leftVec;
	m_LastcheckBoxIndex = lastVec;
	m_NowcheckBoxIndex = nowVec;
}

void PrintReportDialog::SetComboxIndex(int Index)
{
	m_ComboxIndex = Index;
}

void PrintReportDialog::ShowPrintReportDialog(bool isShow)
{
	PrintContentProcessing(isShow);

	if (isShow) {
		exec();
	}
}

int PrintReportDialog::GetStackWidgetNum()
{
	return ui->stackedWidget->count();
}

QSize PrintReportDialog::GetStackWidgetSize()
{
	QSize widgetSize = ui->stackedWidget->size();
	return ui->stackedWidget->size();
}

QSize PrintReportDialog::GetStackWidget1Size()
{
	return this->size();
}


void PrintReportDialog::UpdatePrintStyle()
{
	initStyle();
	this->update();
}

void PrintReportDialog::UpdatePreviewStyle()
{
	//主窗口
	ui->PrintReportMainWidget->setStyleSheet("QWidget#PrintReportMainWidget{background-color:#141414;}");

	//头部样式表
	ui->label_1->setStyleSheet("color:#f0f0f0");
	ui->label_2->setStyleSheet("color:#f0f0f0");
	ui->label_AllPage->setStyleSheet("color:#f0f0f0");
	ui->lineEdit_Page->setStyleSheet("QLineEdit{color: #f0f0f0;border-radius: 2px;background-color:#141414;} ");
	ui->Btn_Last->setVisible(true);
	ui->Btn_Next->setVisible(true);
	ui->Btn_histroyPrint->setVisible(true);
	ui->Btn_Print->setVisible(true);
	
	this->update();

}

void PrintReportDialog::SetStackWidgetIndex(int index)
{
	ui->stackedWidget->setCurrentIndex(index);
	ui->lineEdit_Page->setText(QString::number(index + 1));
	// 切页后强制刷新当前页的 WebEngine 渲染
	auto* page = qobject_cast < ReportPreviewWidget* > (ui->stackedWidget->currentWidget());
	if (page) {
		QTimer::singleShot(50, page, &ReportPreviewWidget::forceChromiumRepaint);
	}
}

void PrintReportDialog::SetPrint3DViewState(Qt::CheckState state)
{
	m_3DViewState = state;
}

void PrintReportDialog::ResetPrintDialog()
{
	ui->stackedWidget->setCurrentIndex(0);
	ui->lineEdit_Page->setText("1");
	this->UpdatePreviewStyle();
}

void PrintReportDialog::ResetPrint1Dialog()
{
	this->UpdatePreviewStyle();
	ui->stackedWidget->setCurrentIndex(0);
	ui->lineEdit_Page->setText("1");
}

void PrintReportDialog::SetDelaminationStatus(Qt::CheckState state)
{
	if (state == Qt::Checked)
		m_BdrawLayering = true;
}

void PrintReportDialog::SetLineStatusStatus(Qt::CheckState state)
{
	if (state == Qt::Checked)
		m_BdrawOffset = true;
}

void PrintReportDialog::StrongerRender(QPainter* painter)
{
	// 先渲染对话框本身
    this->render(painter);
}



void PrintReportDialog::HideRemarkControl()
{
	//ui->label_Remark->setVisible(false);
}

void PrintReportDialog::ShowRemarkControl()
{
	//ui->label_Remark->setVisible(true);
}

int PrintReportDialog::GetCurrentStackIndex() const
{
	return ui->stackedWidget->currentIndex();
}

int PrintReportDialog::CurrentIsDenois(ExamRecord record)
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
	if (itemImage.mode == "3D" && itemImage.bscan_repeat != 1) // OCTA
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
QString PrintReportDialog::SelectImagePath(ExamRecord record)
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


void PrintReportDialog::slotBtnLastClicked()
{
	// 当前页
	auto page = ui->lineEdit_Page->text().toInt();
	if(page > 1 && page <= m_AllPage)
	{
		ui->stackedWidget->setCurrentIndex(page - 2);
		if (ui->stackedWidget->currentIndex() == 0)
		{
			ui->Btn_Last->setEnabled(false);
			ui->Btn_Next->setEnabled(true);
		}
		else
		{
			ui->Btn_Last->setEnabled(true);
			ui->Btn_Next->setEnabled(true);
		}

		ui->lineEdit_Page->setText(QString::number(page - 1));
	}
}

void PrintReportDialog::slotBtnNextClicked()
{
	// 当前页
	int page = ui->lineEdit_Page->text().toInt();
	if (page < ui->stackedWidget->count())
	{
		ui->stackedWidget->setCurrentIndex(page);
		if (ui->stackedWidget->count() == ui->stackedWidget->currentIndex()+1)
		{
			ui->Btn_Last->setEnabled(true);
			ui->Btn_Next->setEnabled(false);
		}
		else
		{
			ui->Btn_Last->setEnabled(true);
			ui->Btn_Next->setEnabled(true);
		}

		ui->lineEdit_Page->setText(QString::number(page + 1));
	}
}

void PrintReportDialog::slotBtnPrintClicked()
{
	// === 1. 准备PDF保存目录和基础文件名 ===
	//QString pdfDirPath = m_Record.original_file_path + "/../printPDF";
	QString pdfDirPath;
	if (m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis) {
		pdfDirPath = m_Record.original_file_path + "/../printPDF";
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison) {
		pdfDirPath = m_NowRecord.original_file_path + "/../printPDF";  // 或 LastRecord
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison) {
		pdfDirPath = m_LeftRecord.original_file_path + "/../printPDF"; // 或 RightRecord
	}
	QDir pdfDir(pdfDirPath);
	if (!pdfDir.exists() && !pdfDir.mkpath(".")) {
		QMessageBox::critical(this, "错误", "无法创建PDF保存目录！");
		this->UpdatePreviewStyle();
		ui->stackedWidget->setCurrentIndex(0);
		ui->lineEdit_Page->setText("1");
		return;
	}

	QString baseName = pdfDirPath + "/" + m_Report.patient_name + "_"
		+ QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
	QString finalPdfPath = baseName + ".pdf";

	// === 2. 收集所有ReportPreviewWidget实例，并生成临时PDF路径 ===
	int totalPages = ui->stackedWidget->count();
	QList<ReportPreviewWidget*> previewWidgets;
	QStringList tempPdfPaths;

	for (int i = 0; i < totalPages; ++i) {
		ui->stackedWidget->setCurrentIndex(i);
		ReportPreviewWidget* w = qobject_cast<ReportPreviewWidget*>(ui->stackedWidget->currentWidget());
		if (w) {
			previewWidgets.append(w);
			tempPdfPaths.append(baseName + "_" + QString::number(i + 1) + ".pdf");
		}
	}

	// 恢复界面显示第一页
	ui->stackedWidget->setCurrentIndex(0);
	ui->lineEdit_Page->setText("1");

	// 如果没有任何预览页面，直接返回
	if (previewWidgets.isEmpty()) {
		QMessageBox::warning(this, "警告", "没有可打印的预览页面！");
		return;
	}

	// === 3. 异步生成所有PDF ===
	struct SharedState {
		int completedCount = 0;
		int totalCount = 0;
		bool hasFailure = false;
		QList<QString> successPaths;
	};
	auto state = QSharedPointer<SharedState>::create();
	state->totalCount = previewWidgets.size();

	// 连接信号并开始生成
	for (int i = 0; i < previewWidgets.size(); ++i) {
		ReportPreviewWidget* w = previewWidgets[i];
		QString tempPath = QDir::cleanPath(tempPdfPaths[i]);

		QMetaObject::Connection* conn = new QMetaObject::Connection();
		*conn = connect(w, &ReportPreviewWidget::pdfGenerated, this,
			[=](const QString& generatedPath) mutable {
				// 断开连接以清理
				disconnect(*conn);
				delete conn;

				// 记录生成结果
				if (!generatedPath.isEmpty()) {
					state->successPaths.append(generatedPath);
				}
				else {
					state->hasFailure = true;
				}

				state->completedCount++;

				// 当所有PDF生成完毕时执行后续操作
				if (state->completedCount == state->totalCount) {
					if (state->hasFailure) {
						QMessageBox::warning(this, "警告", "部分PDF生成失败，操作中止。");
						this->UpdatePreviewStyle();
						return;
					}

					// === 4. 所有PDF已生成，现在弹出打印机选择对话框 ===
					QPrinter printer(QPrinter::HighResolution);
					QPrintDialog printDialog(&printer, this);
					printDialog.setWindowTitle(QString("选择打印机"));

					bool doPrint = (printDialog.exec() == QDialog::Accepted);

					if (doPrint) {
						// 用户确认打印，设置打印机参数
						printer.setResolution(300);
						printer.setPageSize(QPageSize(QPageSize::A4));
						printer.setPageOrientation(QPageLayout::Landscape);
						printer.setPageMargins(QMargins(0, 0, 0, 4), QPageLayout::Millimeter);

						// 执行打印
						printPdfFilesToPrinter(state->successPaths, printer);
					}

					// === 5. 合并所有临时PDF为一个最终文件 ===
					mergePdfFiles(state->successPaths, finalPdfPath);

					// === 6. 删除临时PDF文件 ===
					for (const QString& path : state->successPaths) {
						QFile::remove(path);
					}

					// === 7. 提示用户结果 ===
					QString message;
					if (doPrint) {
						message = QString("PDF 已生成并打印完成！\n保存位置：%1").arg(finalPdfPath);
					}
					else {
						message = QString("PDF 已生成（未打印）。\n保存位置：%1").arg(finalPdfPath);
					}
					QMessageBox::information(this, "完成", message);

					this->UpdatePreviewStyle();
				}
			});

		// 开始生成当前页面的PDF（异步）
		w->printPDf(tempPath);
	}
}

void PrintReportDialog::slotBtnHistoryPrintClicked()
{
	qDebug() << "历史打印按钮被点击";

	ExamRecord targetRecord;
	bool hasRecord = false;

	if (m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis)
	{
		hasRecord = !m_Record.original_file_path.isEmpty();
		targetRecord = m_Record;
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison)
	{
		// 随访是同一患者不同时间，取"现在"的记录，如果没有则取"上次"
		hasRecord = !m_NowRecord.original_file_path.isEmpty()
			|| !m_LastRecord.original_file_path.isEmpty();
		targetRecord = m_NowRecord.original_file_path.isEmpty() ? m_LastRecord : m_NowRecord;
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison)
	{
		// 双眼是同一患者左右眼，任取一个非空的即可
		hasRecord = !m_LeftRecord.original_file_path.isEmpty()
			|| !m_RightRecord.original_file_path.isEmpty();
		targetRecord = m_LeftRecord.original_file_path.isEmpty() ? m_RightRecord : m_LeftRecord;
	}

	if (!hasRecord)
	{
		QMessageBox::warning(this, "警告", "当前没有加载患者数据，无法查看历史打印！");
		return;
	}

	HistoryPrintDialog* dialog = new HistoryPrintDialog(this);
	dialog->setPatientRecord(targetRecord);  
	dialog->loadPDFFiles();
	dialog->exec();
	delete dialog;
}

void PrintReportDialog::SetMainWindowLayerLineData(const std::vector<std::vector<std::vector<int>>>& layerData)
{
	m_MainWindowLayerData = std::move(layerData);
}

void PrintReportDialog::SetScreenShotPath(const QString& path)
{
	m_currentScreenShotPath = path;

	if (p_ImageSelectionPanel) {
		p_ImageSelectionPanel->LoadImages(path);
		if (m_DisplayType == DisplayType_Print::DisplayType_Print_OCTA)
		{
			ShowImageSelectionPanel(false);
		}
		else
		{
			ShowImageSelectionPanel(true);
		}
	}
}

void PrintReportDialog::SetMultiScreenShotPaths(const QStringList& paths, const QStringList& labels)
{
	if (p_ImageSelectionPanel) {
		p_ImageSelectionPanel->LoadMultiPathImages(paths, labels);
		ShowImageSelectionPanel(true);
	}

	// 更新当前路径记录
	m_currentScreenshotPaths = paths;
	m_currentScreenShotPath.clear(); // 清空单路径
}

void PrintReportDialog::CleanupModeSwitch(int oldMode, int newMode)
{
	if (oldMode == newMode) {
		return; // 没有模式切换，无需清理
	}

	qDebug() << "Cleaning up mode switch from" << oldMode << "to" << newMode;

	// 获取需要清理的路径
	QStringList pathsToClean;

	if (oldMode == 0) {
		// 从单眼模式切换：清理当前截图路径
		if (!m_currentScreenShotPath.isEmpty()) {
			pathsToClean.append(m_currentScreenShotPath);
		}
	}
	else if (oldMode == 1) {
		// 从随访模式切换：清理随访模式的截图路径
		if (!m_RanDomRecordVec.empty()) {
			for (const ExamRecord& record : m_RanDomRecordVec) {
				QString path = record.original_file_path + "/calibratScreenshot3D";
				pathsToClean.append(path);
			}
		}
	}
	else if (oldMode == 2) {
		// 从双眼模式切换：清理双眼模式的截图路径
		if (!m_DoubleRecordVec.empty()) {
			for (const ExamRecord& record : m_DoubleRecordVec) {
				QString path = record.original_file_path + "/calibratScreenshot3D";
				pathsToClean.append(path);
			}
		}
	}

	// 执行清理
	if (!pathsToClean.isEmpty() && p_ImageSelectionPanel) {
		p_ImageSelectionPanel->CleanupAndReset(pathsToClean);
	}

	// 重置相关状态
	m_checkBoxIndex.clear();
	m_LeftcheckBoxIndex.clear();
	m_RightcheckBoxIndex.clear();
	m_LastcheckBoxIndex.clear();
	m_NowcheckBoxIndex.clear();

	// 清空当前路径记录
	m_currentScreenShotPath.clear();
	m_currentScreenshotPaths.clear();

	// 当前显示列表清空
	m_ShowReportDataList.clear();
}

QString PrintReportDialog::DetermineRecordPathFromImagePath(const QString& imagePath) const
{
	// 根据图像路径判断属于哪个记录
	if (m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis) {
		// 单眼模式：只有当前记录
		return m_Record.original_file_path;
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison) {
		// 随访模式：比较两个记录的路径
		if (!m_RanDomRecordVec.empty()) {
			if (imagePath.contains(m_RanDomRecordVec[0].original_file_path)) {
				return m_RanDomRecordVec[0].original_file_path;
			}
			else if (imagePath.contains(m_RanDomRecordVec[1].original_file_path)) {
				return m_RanDomRecordVec[1].original_file_path;
			}
		}
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison) {
		// 双眼模式：比较两个记录的路径
		if (!m_DoubleRecordVec.empty()) {
			if (imagePath.contains(m_DoubleRecordVec[0].original_file_path)) {
				return m_DoubleRecordVec[0].original_file_path;
			}
			else if (imagePath.contains(m_DoubleRecordVec[1].original_file_path)) {
				return m_DoubleRecordVec[1].original_file_path;
			}
		}
	}

	return QString();
}

ExamRecord PrintReportDialog::GetRecordByPath(const QString& recordPath) const
{
	if (m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis) {
		// 单眼模式
		return m_Record;
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison) {
		// 随访模式
		if (!m_RanDomRecordVec.empty()) {
			if (recordPath == m_RanDomRecordVec[0].original_file_path) {
				return m_RanDomRecordVec[0];
			}
			else if (recordPath == m_RanDomRecordVec[1].original_file_path) {
				return m_RanDomRecordVec[1];
			}
		}
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison) {
		// 双眼模式
		if (!m_DoubleRecordVec.empty()) {
			if (recordPath == m_DoubleRecordVec[0].original_file_path) {
				return m_DoubleRecordVec[0];
			}
			else if (recordPath == m_DoubleRecordVec[1].original_file_path) {
				return m_DoubleRecordVec[1];
			}
		}
	}

	return ExamRecord();
}

QStringList PrintReportDialog::GetScreenshotPathsForMode(int mode) const
{
	QStringList paths;

	if (mode == 0) {
		// 单眼模式
		if (!m_Record.original_file_path.isEmpty()) {
			paths.append(m_Record.original_file_path + "/calibratScreenshot3D");
		}
	}
	else if (mode == 1) {
		// 随访模式
		if (!m_RanDomRecordVec.empty()) {
			for (const ExamRecord& record : m_RanDomRecordVec) {
				paths.append(record.original_file_path + "/calibratScreenshot3D");
			}
		}
	}
	else if (mode == 2) {
		// 双眼模式
		if (!m_DoubleRecordVec.empty()) {
			for (const ExamRecord& record : m_DoubleRecordVec) {
				paths.append(record.original_file_path + "/calibratScreenshot3D");
			}
		}
	}

	return paths;
}

void PrintReportDialog::ShowImageSelectionPanel(bool show)
{
	if (p_ImageSelectionPanel) {
		p_ImageSelectionPanel->setVisible(show);

		// 调整对话框大小以容纳侧边栏
		if (show) {
			// 增加宽度 220px（侧边栏宽度）
			this->setMinimumSize(1024 + 220, 780);
			this->setMaximumSize(1024 + 220, 780);
			this->resize(1024 + 220, 780);
		}
		else {
			// 恢复原始宽度
			this->setMinimumSize(1024, 780);
			this->setMaximumSize(1024, 780);
			this->resize(1024, 780);
		}
	}
}

void PrintReportDialog::onImageSelectionChanged(const QString& imagePath, bool isChecked)
{
	QFileInfo info(imagePath);
	QString path = info.dir().filePath(info.completeBaseName() + ".png");

	if (path.isEmpty())
		return;

	while (ui->stackedWidget->count() > 0)
	{
		QWidget* widget = ui->stackedWidget->widget(0);
		ui->stackedWidget->removeWidget(widget);
		if (widget)
		{
			delete widget;
			widget = nullptr;
		}
	}

	QList<Print_CheckedFileData> checkList = m_CheckedDataList;
	QList<Print_CheckedFileData> checkListRight = m_CheckedDataListRight;
	QList<Print_CheckedFileData> checkListLeft = m_CheckedDataListLeft;
	// 基础信息处理
	ReportData mReportData = PrintBasicInformationFilling();

	if (m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis)
	{
		// 先处理OCTA
		switch (m_DisplayType)
		{
		case DisplayType_Print::DisplayType_Print_OCTA:
		{
			OCTAPrint(mReportData);
			break;
		}
		case DisplayType_Print::DisplayType_Print_Struct:
		case DisplayType_Print::DisplayType_Print_Section:
		{
			if (!isChecked)
			{
				for (int i = 0; i < checkList.size(); ++i)
				{
					if (QDir::fromNativeSeparators((checkList.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
					{
						checkList.removeAt(i);
					}
				}
			}
			else
			{
				for (int i = 0; i < m_CheckedFileDataList.size(); ++i)
				{
					if (QDir::fromNativeSeparators((m_CheckedFileDataList.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
					{
						checkList.append(m_CheckedFileDataList.at(i));
					}
				}
			}
			SingleSheetPrinting(mReportData, checkList);
			m_CheckedDataList = checkList;
			break;
		}
		case DisplayType_Print::DisplayType_Print_BiaxialContrast:
		{
			if (!isChecked)
			{
				for (int i = 0; i < checkList.size(); ++i)
				{
					if (QDir::fromNativeSeparators((checkList.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
					{
						checkList.removeAt(i);
					}
				}
			}
			else
			{
				for (int i = 0; i < m_CheckedFileDataList.size(); ++i)
				{
					if (QDir::fromNativeSeparators((m_CheckedFileDataList.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
					{
						checkList.append(m_CheckedFileDataList.at(i));
					}
				}
			}
			BiaxialContrastPrinting(mReportData, checkList);
			m_CheckedDataList = checkList;
			break;
		}
		// 抓拍
		case DisplayType_Print::DisplayType_Print_Capture:
			break;
			// 3D显示
		case DisplayType_Print::DisplayType_Print_3D:
			break;
		default:
			break;
		}
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison
		|| m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison)
	{
		// ---------- 随访 / 双眼共用逻辑 ----------
		if (!isChecked)
		{
			for (int i = 0; i < checkListLeft.size(); ++i)
			{
				if (QDir::fromNativeSeparators((checkListLeft.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
				{
					checkListLeft.removeAt(i);
				}
			}
			for (int i = 0; i < checkListRight.size(); ++i)
			{
				if (QDir::fromNativeSeparators((checkListRight.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
				{
					checkListRight.removeAt(i);
				}
			}
		}
		else
		{
			for (int i = 0; i < m_CheckedFileDataList_Left_Now.size(); ++i)
			{
				if (QDir::fromNativeSeparators((m_CheckedFileDataList_Left_Now.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
				{
					checkListLeft.append(m_CheckedFileDataList_Left_Now.at(i));
				}
			}
			for (int i = 0; i < m_CheckedFileDataList_Right_Last.size(); ++i)
			{
				if (QDir::fromNativeSeparators((m_CheckedFileDataList_Right_Last.at(i)).PrintFileName) == QDir::fromNativeSeparators(path))
				{
					checkListRight.append(m_CheckedFileDataList_Right_Last.at(i));
				}
			}
		}

		// 十字模式 → 双轴对比打印；其他 → 单线对比打印
		if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_Cross)
		{
			DoubleBiaxialContrastPrinting(mReportData, checkListRight, checkListLeft);
		}
		else
		{
			BinocularContrastSingle(mReportData, checkListRight, checkListLeft);
		}
		m_CheckedDataListRight = checkListRight;
		m_CheckedDataListLeft = checkListLeft;
	}
}

void PrintReportDialog::closeEvent(QCloseEvent* event)
{
	// 退出时清理未选中的普通图像
	if (p_ImageSelectionPanel) {
		QStringList deselectedImages = p_ImageSelectionPanel->GetDeselectedNormalImages();

		// 删除这些图像文件
		for (const QString& imagePath : deselectedImages) {
			QFile file(imagePath);
			if (file.exists()) {
				if (file.remove()) {
					qDebug() << "Deleted deselected normal image:" << imagePath;

					// TODO: 同步更新主界面（ScanStructWidget）对应的复选框状态
					// 可以通过信号发送给主界面
				}
				else {
					qWarning() << "Failed to delete:" << imagePath;
				}
			}
		}

		// 清空图像选择面板
		p_ImageSelectionPanel->ClearImages();
	}

	// 隐藏侧边栏
	ShowImageSelectionPanel(false);

	// 彻底清理状态，防止下次打开时状态泄漏
	ClearDialogState();

	emit signalPreviewContentReady();
	// 调用基类的closeEvent
	QDialog::closeEvent(event);
}

void PrintReportDialog::ClearDialogState()
{
	// 清理所有索引向量
	m_checkBoxIndex.clear();
	m_LeftcheckBoxIndex.clear();
	m_RightcheckBoxIndex.clear();
	m_LastcheckBoxIndex.clear();
	m_NowcheckBoxIndex.clear();

	m_CheckedFileDataList.clear();
	m_CheckedFileDataList_Right_Last.clear();
	m_CheckedFileDataList_Left_Now.clear();
	m_ShowReportDataList.clear();

	// 清理路径记录
	m_currentScreenShotPath.clear();
	m_currentScreenshotPaths.clear();

	// 清理jpg页数
	m_followUpJpgPages = 0;
	m_doubleEyeJpgPages = 0;

	// 清理缓存键
	m_lastSelectionKey.clear();

	// 清理记录向量
	m_DoubleRecordVec.clear();
	m_RanDomRecordVec.clear();

	// 清理分层线数据
	m_MainWindowLayerData.clear();

	// 清理缓存html模板图片
	nowImages.clear();

	//// 清理可能残留的 tempInfo.json（单眼/双眼/随访）
	//QStringList possiblePaths;
	//if (!m_Record.original_file_path.isEmpty())
	//	possiblePaths << m_Record.original_file_path + "/calibratScreenshot3D/tempInfo.json";
	//if (!m_LeftRecord.original_file_path.isEmpty())
	//	possiblePaths << m_LeftRecord.original_file_path + "/calibratScreenshot3D/tempInfo.json";
	//if (!m_RightRecord.original_file_path.isEmpty())
	//	possiblePaths << m_RightRecord.original_file_path + "/calibratScreenshot3D/tempInfo.json";
	//if (!m_LastRecord.original_file_path.isEmpty())
	//	possiblePaths << m_LastRecord.original_file_path + "/calibratScreenshot3D/tempInfo.json";
	//if (!m_NowRecord.original_file_path.isEmpty())
	//	possiblePaths << m_NowRecord.original_file_path + "/calibratScreenshot3D/tempInfo.json";

	//for (const QString& path : possiblePaths)
	//{
	//	if (QFile::exists(path))
	//		QFile::remove(path);
	//}

	m_AllPage = 0;										// 总页数

	m_BdrawOffset = false;								// 是否绘制导航线
	m_BdrawLayering = false;							// 是否绘制分层线

	while (ui->stackedWidget->count() > 0)
	{
		QWidget* widget = ui->stackedWidget->widget(0);
		ui->stackedWidget->removeWidget(widget);
		if (widget)
		{
			delete widget;
			widget = nullptr;
		}
	}
	if (p_OCTAPrintWidget)
	{
		qDebug() << "Delete OCTAPrintWidget";
	}
	p_OCTAPrintWidget = nullptr;

	qDebug() << "Dialog state cleared";
}

PrintMode_Html PrintReportDialog::getPrintMode(const ScanningRange_Print& mode_id, const ViewMode_Print& m_HeadBtnMode, const PrintContent_Print& m_PrintContent, const ScanningMode_Print& m_ScanningMode_Print)
{
	PrintMode_Html myPrintMode = PrintMode_Html::PrintMode_Html_ErrorPrintMode;
	switch (mode_id)
	{
		// 大范围扫描，一张enface
		case ScanningRange_Print::ScanningRange_Print_LargeScale: 
		{
			// 查看模式
			switch (m_HeadBtnMode)
			{
				// 单眼
				case ViewMode_Print::ViewMode_Print_MonocularAnalysis:
				{
					// 打印内容
					switch (m_PrintContent)
					{
							// 无趋势图
						case PrintContent_Print::PrintContent_Print_NoTrendChart:
						{
							switch (m_ScanningMode_Print)
							{
									// 十字
								case ScanningMode_Print::ScanningMode_Print_Cross:
								{
									myPrintMode = PrintMode_Html::PrintMode_Html_Cross;
									break;
								}
								default: 
								{
									myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineNoTrend;
									break;
								}
							}
							break;
						}
						// 包含趋势图
						case PrintContent_Print::PrintContent_Print_IncludesTrendChart:
						{
							switch (m_ScanningMode_Print)
							{
								default:
								{
									myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineWithTrend;
									break;
								}
							}
							break;
						}
						default:
							break;
						}
						break;
				}
				// 随访 双眼
				case ViewMode_Print::ViewMode_Print_FollowUpComparison:
				{
					// 打印内容
					switch (m_PrintContent)
					{
						// 无趋势图
					case PrintContent_Print::PrintContent_Print_NoTrendChart:
					{
						switch (m_ScanningMode_Print)
						{
							// 十字
						case ScanningMode_Print::ScanningMode_Print_Cross:
						{
							myPrintMode = PrintMode_Html::PrintMode_Html_TimeCrossCompareNoTrend;
							break;
						}
						default:
						{
							myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineNoTrendFollowTimeUp;
							break;
						}
						}
						break;
					}
					// 包含趋势图
					case PrintContent_Print::PrintContent_Print_IncludesTrendChart:
					{
						switch (m_ScanningMode_Print)
						{
						default:
						{
							myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineWithTrendFollowUp;
							break;
						}
						}
						break;
					}
					default:
						break;
					}
					break;

				}
				case ViewMode_Print::ViewMode_Print_BinocularComparison:
				{
					// 打印内容
					switch (m_PrintContent)
					{
						// 无趋势图
						case PrintContent_Print::PrintContent_Print_NoTrendChart:
						{							
							switch (m_ScanningMode_Print)
							{
									// 十字
								case ScanningMode_Print::ScanningMode_Print_Cross:
								{
									myPrintMode = PrintMode_Html::PrintMode_Html_CrossCompareNoTrend;
									break;
								}
								default:
								{
									myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineNoTrendFollowUp;
									break;
								}
							}
							break;
						}
						// 包含趋势图
						case PrintContent_Print::PrintContent_Print_IncludesTrendChart:
						{
							switch (m_ScanningMode_Print)
							{
								default:
								{
									myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineWithTrendFollowUp;
									break;
								}
							}
							break;
						}
						default:
							break;
					}

					break;
				}
			}
			break;
		}

		// 精准扫描，整体enface+区域enface
		case ScanningRange_Print::ScanningRange_Print_PreciseScanning: 
		{
			// 查看模式
			switch (m_HeadBtnMode)
			{
				// 单眼
				case ViewMode_Print::ViewMode_Print_MonocularAnalysis:
				{
					// 打印内容
					switch (m_PrintContent)
					{
						// 无趋势图
					case PrintContent_Print::PrintContent_Print_NoTrendChart:
					{
						switch (m_ScanningMode_Print)
						{
								// 十字
							//case ScanningMode_Print::ScanningMode_Print_Cross:
							//{
							//	myPrintMode = PrintMode_Html::PrintMode_Html_PreciseCompareNoTrend3D;
							//	break;
							//}
							default:
							{
								myPrintMode = PrintMode_Html::PrintMode_Html_PreciseNoTrend_3D;
								break;
							}
						}
						break;
					}
					// 包含趋势图
					case PrintContent_Print::PrintContent_Print_IncludesTrendChart:
					{
						switch (m_ScanningMode_Print)
						{
							default:
							{
								myPrintMode = PrintMode_Html::PrintMode_Html_SingleLinePreciseTrend;
								break;
							}
						}
						break;
					}
					default:
						break;
					}

					break;
				}
				// 随访 双眼
				case ViewMode_Print::ViewMode_Print_FollowUpComparison:
				case ViewMode_Print::ViewMode_Print_BinocularComparison:
				{
					// 打印内容
					switch (m_PrintContent)
					{
						// 无趋势图
					case PrintContent_Print::PrintContent_Print_NoTrendChart:
					{
						switch (m_ScanningMode_Print)
						{
								// 十字
							//case ScanningMode_Print::ScanningMode_Print_Cross:
							//{
							//	myPrintMode = PrintMode_Html::PrintMode_Html_CrossPreciseCompare_NoTrend;
							//	break;
							//}
							default:
							{
								myPrintMode = PrintMode_Html::PrintMode_Html_PreciseCompareNoTrend3D;
								break;
							}
						}
						break;
					}
					// 包含趋势图
					case PrintContent_Print::PrintContent_Print_IncludesTrendChart:
					{
						myPrintMode = PrintMode_Html::PrintMode_Html_SingleLineWithTrendFollowUp;
						break;
					}
					default:
						break;
					}

					break;
				}
			}
			break;
		}
		case ScanningRange_Print::ScanningRange_Print_OCTAItems:
		{
			myPrintMode = PrintMode_Html::PrintMode_Html_OCTAPrintMode;
			break;
		}
		default:
			break;
	}
	return myPrintMode;
}

QString PrintReportDialog::formatDateTime(const QDateTime& time)
 {
	return time.toString("yyyy年MM月dd日 hh:mm:ss");
}

void PrintReportDialog::fillScanParams(const ExamItem* item, QString& scanLength, QString& scanWidth, QString& spec, const bool& mbool)
{
	if (!item) return;
	if(mbool)
	{
		if (item->width_b <= 0.0)
		{
			scanLength = QString("%1mm").arg(QString::number(item->length_a, 'f', 2));
			scanWidth.clear();
		}
		else
		{
			scanLength = QString("%1mm").arg(QString::number(item->length_a, 'f', 2));
			scanWidth = QString("%1mm").arg(QString::number(item->width_b, 'f', 2));
		}
	}
	else
	{
		if (item->width_b <= 0.0)
		{
			scanLength = QString("%1mm").arg(QString::number(item->length_a, 'f', 2));
			scanWidth.clear();
		}
		else
		{
			spec = QString("规格:%1mm*%2mm").arg(QString::number(item->length_a, 'f', 2)).arg(QString::number(item->width_b, 'f', 2));
			scanLength.clear();
			scanWidth.clear();
		}
	}
}

QString PrintReportDialog::calculateAgeOrWeeks(const QDate& birth, const QDate& current /*= QDate::currentDate()*/)
{
	if (!birth.isValid() || !current.isValid() || birth > current) {
		return QString();  // 无效日期
	}

	// 计算已满周岁
	int years = current.year() - birth.year();
	QDate thisYearsBirthday = birth.addYears(years);
	if (thisYearsBirthday > current) {
		--years;  // 今年生日还没到，周岁减1
	}

	if (years >= 1) {
		return QString::number(years) + "岁";
	}

	// 不满一岁：计算经过的总天数，换算成周数（向下取整）
	qint64 days = birth.daysTo(current);
	int weeks = static_cast<int>(days / 7);
	return QString::number(weeks) + "周";
}

void PrintReportDialog::printPdfFilesToPrinter(const QStringList& pdfPaths, QPrinter& printer)
{
	QPainter painter;
	if (!painter.begin(&printer)) {
		QMessageBox::critical(this, "打印失败", "无法启动打印任务！");
		return;
	}

	for (const QString& path : pdfPaths)
	{
		// 建议每次循环创建新的 QPdfDocument，避免状态残留
		QPdfDocument pdfDoc;
		pdfDoc.load(path);
		if (pdfDoc.status() != QPdfDocument::Status::Ready)
		{
			QMessageBox::warning(this, "打印错误", QString("无法加载临时PDF文件：%1").arg(path));
			continue;
		}

		int pageCount = pdfDoc.pageCount();
		for (int i = 0; i < pageCount; ++i)
		{
			if (i > 0 || &path != &pdfPaths.first()) // 除第一份第一页外，都要新建页
				printer.newPage();

			QSizeF pageSize = pdfDoc.pagePointSize(i);
			QRectF printableRect = printer.pageRect(QPrinter::DevicePixel);
			QSizeF scaledSize = pageSize.scaled(printableRect.size(), Qt::KeepAspectRatio);
			QPointF offset((printableRect.width() - scaledSize.width()) / 2.0,
				(printableRect.height() - scaledSize.height()) / 2.0);

			// 修正：直接传入设备像素尺寸，无需乘分辨率系数
			QImage image = pdfDoc.render(i, scaledSize.toSize());
			if (!image.isNull()) {
				painter.drawImage(QRectF(offset, scaledSize), image);
			}
			else {
				qWarning() << "PDF页面渲染失败，路径：" << path << " 页码：" << i;
			}
		}
	}
	painter.end();
}

void PrintReportDialog::mergePdfFiles(const QStringList& pdfPaths, const QString& outputPath)
{
	QPdfWriter merger(outputPath);
	merger.setResolution(300);
	merger.setPageSize(QPageSize(QPageSize::A1));
	merger.setPageOrientation(QPageLayout::Landscape);
	merger.setPageMargins(QMarginsF(0, 0, 0, 0));

	QPainter painter;
	if (!painter.begin(&merger)) {
		QMessageBox::critical(this, "合并失败", "无法创建合并PDF文件！");
		return;
	}

	QPdfDocument tempDoc;
	for (int i = 0; i < pdfPaths.size(); ++i) {
		tempDoc.load(pdfPaths[i]);
		if (tempDoc.status() != QPdfDocument::Status::Ready)
			continue;

		for (int pageIdx = 0; pageIdx < tempDoc.pageCount(); ++pageIdx) {
			if (i > 0 || pageIdx > 0)
				merger.newPage();

			QSizeF pageSize = tempDoc.pagePointSize(pageIdx);
			QImage pageImage = tempDoc.render(pageIdx, pageSize.toSize() * merger.resolution() / 72.0);
			if (!pageImage.isNull()) {
				painter.drawImage(QPointF(0, 0), pageImage);
			}
		}
	}
	painter.end();
}



void PrintReportDialog::SetOCTAPrintWidget(OCTAPrintWidget* widget)
{
	p_OCTAPrintWidget = widget;
}




void PrintReportDialog::getIndexId(int index)
{
	m_DisplayType = static_cast<DisplayType_Print>(index);
}

void PrintReportDialog::SetDiaplayMode(int mode)
{
	m_ViewMode = static_cast<ViewMode_Print>(mode);
}

void PrintReportDialog::SetPatientInfoDialog(const ExamRecord& record, const ExamReport& report)
{
	m_Record = record;
	m_Report = report;
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (itemPtr != nullptr) 
	{
		m_ExamItem = *itemPtr;
		if (itemPtr->mode == "single")
		{
			m_ScanningMode = ScanningMode_Print::ScanningMode_Print_Single;
		}
		else if (itemPtr->mode == "cross")
		{
			m_ScanningMode = ScanningMode_Print::ScanningMode_Print_Cross;
		}
		else if(itemPtr->mode == "scatter")
		{
			m_ScanningMode = ScanningMode_Print::ScanningMode_Print_scatter;
		}
		else if (itemPtr->mode == "grid")
		{
			m_ScanningMode = ScanningMode_Print::ScanningMode_Print_grid;
		}
		else
		{
			if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 1)
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_3D_OCT;
			}
			else if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 3)
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_3D_OCTA;
			}
			else if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 8)
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_grid;
			}
		}
	}
}

void PrintReportDialog::SetRanDomRecord(std::vector<ExamRecord> recordVec)
{
	if (m_ViewMode != ViewMode_Print::ViewMode_Print_FollowUpComparison) {
		return;
	}
	if (recordVec.size() > 1)
	{
		m_LastRecord = recordVec[0];
		m_NowRecord = recordVec[1];

		m_LeftRecord = recordVec[0];
		m_RightRecord = recordVec[1];

		const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_LastRecord.mode_id);
		if (itemPtr != nullptr)
		{
			if (itemPtr->mode == "single")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_Single;
			}
			else if (itemPtr->mode == "cross")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_Cross;
			}
			else if (itemPtr->mode == "scatter")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_scatter;
			}
			else if (itemPtr->mode == "grid")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_grid;
			}
			else
			{
				if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 1)
				{
					m_ScanningMode = ScanningMode_Print::ScanningMode_Print_3D_OCT;
				}
				else if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 3)
				{
					m_ScanningMode = ScanningMode_Print::ScanningMode_Print_3D_OCTA;
				}
			}
		}
	}
}

void PrintReportDialog::SetDoubleRecord(std::vector<ExamRecord> recordVec)
{
	if (m_ViewMode != ViewMode_Print::ViewMode_Print_BinocularComparison) {
		return;
	}
	m_DoubleRecordVec = recordVec;
	if (recordVec.size() > 1)
	{
		m_LeftRecord = recordVec[0];
		m_RightRecord = recordVec[1]; 
		const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_LeftRecord.mode_id);
		if (itemPtr != nullptr)
		{
			if (itemPtr->mode == "single")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_Single;
			}
			else if (itemPtr->mode == "cross")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_Cross;
			}
			else if (itemPtr->mode == "scatter")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_scatter;
			}
			else if (itemPtr->mode == "grid")
			{
				m_ScanningMode = ScanningMode_Print::ScanningMode_Print_grid;
			}
			else
			{
				if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 1)
				{
					m_ScanningMode = ScanningMode_Print::ScanningMode_Print_3D_OCT;
				}
				else if (itemPtr->mode == "3D" && itemPtr->bscan_repeat == 3)
				{
					m_ScanningMode = ScanningMode_Print::ScanningMode_Print_3D_OCTA;
				}
			}
		}
	}
}









void PrintReportDialog::SetCheckBoxIndexFileData(const QString& DataPath)
{
	QFile file(DataPath);
	if (!file.open(QIODevice::ReadOnly)) 
	{
		return;
	}
	QByteArray bytes = file.readAll();
	file.close();
	QList<Print_CheckedFileData> dataList;
	QJsonParseError error;
	QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
	if (error.error == QJsonParseError::NoError && doc.isArray()) 
	{
		for (const QJsonValue& val : doc.array()) 
		{
			QJsonObject obj = val.toObject();
			Print_CheckedFileData d;
			d.PrintFileName = obj["PrintFileName"].toString();
			d.FileIndex = obj["FileIndex"].toInt();
			d.ImageWidth = obj["ImageWidth"].toInt();
			d.ImageHeight = obj["ImageHeight"].toInt();
			d.OffsetDouble = obj["OffsetDouble"].toDouble();
			d.FirstIndex = obj["FirstIndex"].toInt();
			d.SecondIndex = obj["SecondIndex"].toInt();
			d.RotationAngle = obj["RotationAngle"].toDouble();
			d.CurHighlightIndex = obj["CurHighlightIndex"].toInt();
			d.ImageCounts = obj["ImageCounts"].toInt();
			d.CropYValue = obj["CropYValue"].toInt();
			dataList.append(d);
		}
	}
	m_CheckedFileDataList = dataList;
	m_CheckedDataList = m_CheckedFileDataList;
}



void PrintReportDialog::SetCheckBoxIndexFileDataCompare(const QString& RightDataPath, const QString& LeftDataPath)
{
	QList<Print_CheckedFileData> Right_LastDataList;
	QList<Print_CheckedFileData> Left_NowDataList;
	if (!RightDataPath.isEmpty())
	{
		QFile file(RightDataPath);
		if (!file.open(QIODevice::ReadOnly))
		{
			return;
		}
		QByteArray bytes = file.readAll();
		file.close();
		QJsonParseError error;
		QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
		if (error.error == QJsonParseError::NoError && doc.isArray())
		{
			for (const QJsonValue& val : doc.array())
			{
				QJsonObject obj = val.toObject();
				Print_CheckedFileData d;
				d.PrintFileName = obj["PrintFileName"].toString();
				d.FileIndex = obj["FileIndex"].toInt();
				d.ImageWidth = obj["ImageWidth"].toInt();
				d.ImageHeight = obj["ImageHeight"].toInt();
				d.OffsetDouble = obj["OffsetDouble"].toDouble();
				d.FirstIndex = obj["FirstIndex"].toInt();
				d.SecondIndex = obj["SecondIndex"].toInt();
				d.RotationAngle = obj["RotationAngle"].toDouble();
				d.CurHighlightIndex = obj["CurHighlightIndex"].toInt();
				d.CropYValue = obj["CropYValue"].toInt();
				d.ImageCounts = obj["ImageCounts"].toInt();
				Right_LastDataList.append(d);
			}
		}
	}
	if(!LeftDataPath.isEmpty())
	{
		QFile file(LeftDataPath);
		if (!file.open(QIODevice::ReadOnly))
		{
			return;
		}
		QByteArray bytes = file.readAll();
		file.close();
		QJsonParseError error;
		QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
		if (error.error == QJsonParseError::NoError && doc.isArray())
		{
			for (const QJsonValue& val : doc.array())
			{
				QJsonObject obj = val.toObject();
				Print_CheckedFileData d;
				d.PrintFileName = obj["PrintFileName"].toString();
				d.FileIndex = obj["FileIndex"].toInt();
				d.ImageWidth = obj["ImageWidth"].toInt();
				d.ImageHeight = obj["ImageHeight"].toInt();
				d.OffsetDouble = obj["OffsetDouble"].toDouble();
				d.FirstIndex = obj["FirstIndex"].toInt();
				d.SecondIndex = obj["SecondIndex"].toInt();
				d.RotationAngle = obj["RotationAngle"].toDouble();
				d.CurHighlightIndex = obj["CurHighlightIndex"].toInt();
				d.CropYValue = obj["CropYValue"].toInt();
				d.ImageCounts = obj["ImageCounts"].toInt();
				Left_NowDataList.append(d);
			}
		}
	}

	m_CheckedFileDataList_Right_Last	= Right_LastDataList;
	m_CheckedFileDataList_Left_Now		= Left_NowDataList;
	m_CheckedDataListRight = m_CheckedFileDataList_Right_Last;
	m_CheckedDataListLeft = m_CheckedFileDataList_Left_Now;
}

void PrintReportDialog::init()
{
	setModal(true);					// 模态禁用 当前窗口关闭前禁止与其他窗口交互
	setWindowTitle("报告预览");
	initData();
	initWidget();
	// initStyle();
	initSignalLink();
	setXMLDepthofFieldToPx();
}

void PrintReportDialog::initData()
{
	ClearDialogState();
}

void PrintReportDialog::initWidget()
{
	p_ImageSelectionPanel = new ImageSelectionPanel(this);
	p_ImageSelectionPanel->hide(); // 初始隐藏
	nowImages.clear();
	// 将图像选择面板添加到主布局最左侧
	QHBoxLayout* mainLayout = qobject_cast<QHBoxLayout*>(this->layout());
	if (mainLayout) {
		mainLayout->insertWidget(0, p_ImageSelectionPanel);
	}
}

void PrintReportDialog::initStyle()
{
	ui->PrintReportMainWidget->setStyleSheet("QWidget#PrintReportMainWidget{background-color:#ffffff}");
	ui->label_1->setStyleSheet("color:#343434");
	ui->label_2->setStyleSheet("color:#343434");
	ui->label_AllPage->setStyleSheet("color:#343434");
	ui->lineEdit_Page->setStyleSheet("QLineEdit{color: #343434;border-radius: 2px;background-color:#ffffff;} ");
	ui->Btn_Last->setVisible(false);
	ui->Btn_Next->setVisible(false);
	ui->Btn_histroyPrint->setVisible(false);
	ui->Btn_Print->setVisible(false);
}

void PrintReportDialog::initSignalLink()
{
	// 连接信号
	connect(p_ImageSelectionPanel, &ImageSelectionPanel::imageSelectionChanged, this, &PrintReportDialog::onImageSelectionChanged);
	connect(ui->Btn_Last, &QPushButton::clicked, this, &PrintReportDialog::slotBtnLastClicked);
	connect(ui->Btn_Next, &QPushButton::clicked, this, &PrintReportDialog::slotBtnNextClicked);
	connect(ui->Btn_Print, &QPushButton::clicked, this, &PrintReportDialog::slotBtnPrintClicked);
	connect(ui->Btn_histroyPrint, &QPushButton::clicked, this, &PrintReportDialog::slotBtnHistoryPrintClicked);
}

cv::Mat PrintReportDialog::QImageToMat(const QImage& qimg)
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

QImage PrintReportDialog::MatToQImage(const cv::Mat& mat)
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

bool PrintReportDialog::copyFileToPath(const QString& sourceFilePath, const QString& destFilePath)
{
	// 1. 检查源文件是否存在
	if (!QFile::exists(sourceFilePath)) 
	{
		qWarning() << "源文件不存在：" << sourceFilePath;
		return false;
	}

	// 2. 确保目标目录存在（自动创建多层目录）
	QFileInfo destInfo(destFilePath);
	QDir dir = destInfo.absoluteDir();
	if (!dir.exists()) 
	{
		if (!dir.mkpath(".")) 
		{
			qWarning() << "无法创建目标目录：" << dir.absolutePath();
			return false;
		}
	}

	// 3. 如果目标文件已存在，先删除（QFile::copy 要求目标不存在）
	if (QFile::exists(destFilePath)) 
	{
		if (!QFile::remove(destFilePath)) 
		{
			qWarning() << "无法删除已存在的目标文件：" << destFilePath;
			return false;
		}
	}

	// 4. 复制文件
	if (!QFile::copy(sourceFilePath, destFilePath)) 
	{
		qWarning() << "文件复制失败，可能权限不足或源文件被占用";
		return false;
	}

	qDebug() << "文件复制成功：" << destFilePath;
	return true;
}

QSize PrintReportDialog::getImageSlotSize(const QString& templatePath, const QString& placeholder)
{
	QFile file(templatePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		qWarning() << "无法打开模板文件:" << templatePath;
		return QSize(1024, 1536);  // 默认值
	}
	QString htmlContent = QString::fromUtf8(file.readAll());
	file.close();

	// 2. 移除 BOM 头（如果存在）
	if (htmlContent.startsWith(QChar::ByteOrderMark))
		htmlContent.remove(0, 1);
	// 构造正则：匹配 <img ... src="{{placeholder}}" ... style="... width: Wpx; height: Hpx ...">
	QString pattern = QString("<img\\b[^>]*\\bsrc\\s*=\\s*\"\\{\\{%1\\}\\}\"[^>]*\\bstyle\\s*=\\s*\"([^\"]*)\"").arg(placeholder);
	QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
	QString str = htmlContent.left(200);
	QRegularExpressionMatch match = re.match(htmlContent);
	if (!match.hasMatch()) return QSize(1024, 1536);

	QString style = match.captured(1);

	// 提取宽度
	QRegularExpression wRe(R"(\bwidth\s*:\s*(\d+)\s*px)", QRegularExpression::CaseInsensitiveOption);
	// 提取高度
	QRegularExpression hRe(R"(\bheight\s*:\s*(\d+)\s*px)", QRegularExpression::CaseInsensitiveOption);

	int w = 0, h = 0;
	QRegularExpressionMatch wm = wRe.match(style);
	if (wm.hasMatch()) w = wm.captured(1).toInt();
	QRegularExpressionMatch hm = hRe.match(style);
	if (hm.hasMatch()) h = hm.captured(1).toInt();

	return QSize(w, h);
}

void PrintReportDialog::setXMLDepthofFieldToPx()
{
	QString xmlPath = PrintFilePath::DEFAULT_PATH;
	qDebug() << "Loading XML from:" << xmlPath;

	QFile file(xmlPath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		qWarning() << "Failed to open XML file";
		return;
	}

	QByteArray rawData = file.readAll();
	file.close();

	// 移除可能的 BOM
	if (rawData.startsWith("\xEF\xBB\xBF"))
		rawData.remove(0, 3);

	QDomDocument doc;
	QString errorMsg;
	int errorLine, errorColumn;
	if (!doc.setContent(rawData, &errorMsg, &errorLine, &errorColumn)) {
		qWarning() << "XML parse error:" << errorMsg
			<< "at line" << errorLine << "column" << errorColumn;
		return;
	}

	QDomNodeList listStart = doc.elementsByTagName("aiStartPixel");
	QDomNodeList listEnd = doc.elementsByTagName("aiEndPixel");
	QDomNodeList listUnit_6 = doc.elementsByTagName("mmStandardPixelUnit6");
	QDomNodeList listUnit_12 = doc.elementsByTagName("mmStandardPixelUnit12");

	if (listStart.isEmpty() || listEnd.isEmpty() || listUnit_6.isEmpty() || listUnit_12.isEmpty())
		return ;

	QDomElement aiStartPixel	= listStart.at(0).toElement();
	QDomElement aiEndPixel		= listEnd.at(0).toElement();
	QDomElement aiUnit_6		= listUnit_6.at(0).toElement();
	QDomElement aiUnit_12		= listUnit_12.at(0).toElement();

	QDomNodeList dataListStart	= aiStartPixel.elementsByTagName("Data");
	QDomNodeList dataListEnd	= aiEndPixel.elementsByTagName("Data");
	QDomNodeList dataUnit_6		= aiUnit_6.elementsByTagName("Data");
	QDomNodeList dataUnit_12	= aiUnit_12.elementsByTagName("Data");

	if (dataListStart.isEmpty() || dataListEnd.isEmpty() || dataUnit_6.isEmpty() || dataUnit_12.isEmpty())
		return ;

	QString PngHeightStart	= dataListStart.at(0).toElement().text();	// "39,29,30,0,0"
	QString PngHeightEnd	= dataListEnd.at(0).toElement().text();		// "1024,1609,2407,0,0"
	m_6mmStandardPixelUnit	= QString(dataUnit_6.at(0).toElement().text()).toDouble();	// 3.8
	m_12mmStandardPixelUnit = QString(dataUnit_12.at(0).toElement().text()).toDouble(); // 3.8

	QStringList startList	= PngHeightStart.split(",");
	QStringList endList		= PngHeightEnd.split(",");
	if (startList.size() == endList.size()
		&& (startList.isEmpty() || startList.size() < 3))
		return;
	m_3mmHeight = QString(endList.at(0)).toInt() - QString(startList.at(0)).toInt();
	m_6mmHeight = QString(endList.at(1)).toInt() - QString(startList.at(1)).toInt();
	m_12mmHeight = QString(endList.at(2)).toInt() - QString(startList.at(2)).toInt();
}

void PrintReportDialog::setAllPage()
{
	m_AllPage = ui->stackedWidget->count();
	ui->label_AllPage->setText(QString("共%1页").arg(QString::number(m_AllPage)));
	// 翻页按键禁用控制
	if (m_AllPage < 1)
	{
		ui->label_AllPage->setText(QString("共 页"));
		setNowPage(0);
	}
	else
	{
		setNowPage(1);
	}
}

void PrintReportDialog::setNowPage(const int& page)
{
	if (page > 0 && page <= m_AllPage)
	{
		ui->lineEdit_Page->setText(QString("%1").arg(QString::number(page)));
		// 翻页按键控制
		if (page == 1 && m_AllPage == page)
		{
			ui->Btn_Last->setEnabled(false);
			ui->Btn_Next->setEnabled(false);
		}
		else if(page == 1 && m_AllPage > 1)
		{
			ui->Btn_Last->setEnabled(false);
			ui->Btn_Next->setEnabled(true);
		}
		else if (page > 1 && page < m_AllPage)
		{
			ui->Btn_Last->setEnabled(true);
			ui->Btn_Next->setEnabled(true);
		}
		else if (page == m_AllPage)
		{
			ui->Btn_Last->setEnabled(true);
			ui->Btn_Next->setEnabled(false);
		}
	}
	else
	{
		ui->lineEdit_Page->setText("");
		ui->Btn_Last->setEnabled(false);
		ui->Btn_Next->setEnabled(false);
	}
}

void PrintReportDialog::WaitForPageLoaded(int index)
{
    if (index < 0 || index >= ui->stackedWidget->count())
        return;

    ui->stackedWidget->setCurrentIndex(index);
    ui->lineEdit_Page->setText(QString::number(index + 1));

    auto* page = qobject_cast<ReportPreviewWidget*>(ui->stackedWidget->currentWidget());
    if (!page)
        return;

    // 强制触发 Chromium 重绘，并启动图片加载轮询
    page->forceChromiumRepaint();
    page->startImageLoadCheck();

    // 阻塞等待该页图片加载完成信号，最多等 3 秒
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    timeout.setInterval(3000);

    QMetaObject::Connection conn1 = connect(page, &ReportPreviewWidget::signalImagesLoaded, &loop, &QEventLoop::quit);
    QMetaObject::Connection conn2 = connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

    timeout.start();
    loop.exec();

    disconnect(conn1);
    disconnect(conn2);

    // 再多给一帧时间，确保 backing store 落盘
    QApplication::processEvents();
    QThread::msleep(50);
}

void PrintReportDialog::PrintContentProcessing(const bool& flag)
{
	// ========== 清空旧页面，防止快速打印后再点预览出现累加 ==========
	while (ui->stackedWidget->count() > 0)
	{
		QWidget* w = ui->stackedWidget->widget(0);
		ui->stackedWidget->removeWidget(w);
		delete w;
		w = nullptr;
	}
	m_ShowReportDataList.clear();
	// 基础信息处理
	ReportData mReportData = PrintBasicInformationFilling();

	if (m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis)
	{
		// 先处理OCTA
		switch (m_DisplayType)
		{
			case DisplayType_Print::DisplayType_Print_OCTA:
			{
				OCTAPrint(mReportData);
				break;
			}
			case DisplayType_Print::DisplayType_Print_Struct:
			case DisplayType_Print::DisplayType_Print_Section:
			{
				SingleSheetPrinting(mReportData, m_CheckedFileDataList);
				break;
			}
			case DisplayType_Print::DisplayType_Print_BiaxialContrast:
			{
				BiaxialContrastPrinting(mReportData, m_CheckedFileDataList);
				break;
			}
				// 抓拍
			case DisplayType_Print::DisplayType_Print_Capture:
				break;
				// 3D显示
			case DisplayType_Print::DisplayType_Print_3D:
				break;
			default:
				break;
		}
	}
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison  || m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison)
	{
		// 十字模式 → 双轴对比打印；其他模式 → 单线对比打印
		if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_Cross)
		{
			DoubleBiaxialContrastPrinting(mReportData,m_CheckedFileDataList_Right_Last,m_CheckedFileDataList_Left_Now);
		}
		else
		{
			BinocularContrastSingle(mReportData,m_CheckedFileDataList_Right_Last,m_CheckedFileDataList_Left_Now);
		}
	}

	if (ui->stackedWidget->count() > 0)
	{
		auto* firstPage = qobject_cast < ReportPreviewWidget* > (ui->stackedWidget->widget(0));
		if (firstPage)
		{
			disconnect(firstPage, &ReportPreviewWidget::signalImagesLoaded,this, &PrintReportDialog::signalPreviewContentReady);
			connect(firstPage, &ReportPreviewWidget::signalImagesLoaded,this, &PrintReportDialog::signalPreviewContentReady,Qt::UniqueConnection);
			firstPage->startImageLoadCheck();
		}
		else
		{
			emit signalPreviewContentReady();
		}
	}
	else
	{
		emit signalPreviewContentReady();
	}
}

ReportData PrintReportDialog::PrintBasicInformationFilling()
{
	ReportData nowReportData;

	// 扫描模式
	nowReportData.reportType = ExamItemManager::GetInstance()->getNameById(m_Record.mode_id);
	// 医院名称
	QDomDocument doc;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
	nowReportData.hospitalName = QString::fromStdString(XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "hospital"));
	
	// 患者姓名
	nowReportData.patientName = m_Report.patient_name;
	// 患者ID
	nowReportData.patientId = m_Report.patient_id;
	// 性别
	nowReportData.gender = (m_Report.gender == 0) ? "男" : "女";
	// 出生日期
	QString date = QString("%1.%2.%3").arg(m_Report.birth.year()).arg(m_Report.birth.month()).arg(m_Report.birth.day());
	QString years = QString(calculateAgeOrWeeks(m_Report.birth)).isEmpty() ?  "" : QString("(%1)").arg(QString(calculateAgeOrWeeks(m_Report.birth)));
	nowReportData.birthDate = years.isEmpty() ? date : QString(date + years);


	// 采集参数
	// 景深信息 暂时未写入数据库，暂不显示

	// 单眼
	if(m_ViewMode == ViewMode_Print::ViewMode_Print_MonocularAnalysis)
	{
		// 长宽 / 规格
		fillScanParams(ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id), nowReportData.scanLength, nowReportData.scanWidth, nowReportData.spec, true);
		// 采集时间
		nowReportData.acquisitionTime = formatDateTime(m_Record.exam_time);
		// 十字是两个
		if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_Cross)
		{
			nowReportData.acquisitionTimeSecond = formatDateTime(m_Record.exam_time);
		}

		// 眼别
		nowReportData.eyeSide = QString::fromUtf8((m_Record.eye_type == 0) ? "OS(左)" : "OD(右)");
	}
	// 随访
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison)
	{
		fillScanParams(ExamItemManager::GetInstance()->getExamItemById(m_LastRecord.mode_id), nowReportData.scanLength, nowReportData.scanWidth, nowReportData.spec, true);		
		// 采集时间
		nowReportData.acquisitionTime		= formatDateTime(m_LastRecord.exam_time);			// 上 1
		nowReportData.acquisitionTimeSecond = formatDateTime(m_NowRecord.exam_time);			// 下 2
		// 十字是四个
		if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_Cross)
		{
			nowReportData.acquisitionTime		= formatDateTime(m_LastRecord.exam_time);		// 左上x 1	
			nowReportData.acquisitionTimeSecond = formatDateTime(m_LastRecord.exam_time);		// 右上y 2
			nowReportData.acquisitionTimeThird	= formatDateTime(m_NowRecord.exam_time);		// 左下x 3
			nowReportData.acquisitionTimeFourth = formatDateTime(m_NowRecord.exam_time);		// 右下y 4
		}

		// 随访
		nowReportData.eyeSide = QString("%1%2").arg(QString::fromUtf8("随访:")).arg(QString::fromUtf8((m_LastRecord.eye_type == 0) ? "OS(左)" : "OD(右)"));
	}
	// 双眼
	else if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison)
	{
		fillScanParams(ExamItemManager::GetInstance()->getExamItemById(m_LeftRecord.mode_id), nowReportData.scanLength, nowReportData.scanWidth, nowReportData.spec, true);
		// 采集时间
		nowReportData.acquisitionTime		= formatDateTime(m_RightRecord.exam_time);			// 右眼在上 1
		nowReportData.acquisitionTimeSecond = formatDateTime(m_LeftRecord.exam_time);			// 左眼在下 2
		// 十字是四个
		if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_Cross)
		{
			nowReportData.acquisitionTime		= formatDateTime(m_RightRecord.exam_time);		// 右眼x 左上 1	
			nowReportData.acquisitionTimeSecond = formatDateTime(m_RightRecord.exam_time);		// 右眼y 右上 2
			nowReportData.acquisitionTimeThird	= formatDateTime(m_LeftRecord.exam_time);		// 左眼x 左下 3
			nowReportData.acquisitionTimeFourth = formatDateTime(m_LeftRecord.exam_time);		// 左眼y 右下 4
		}

		// 双眼
		nowReportData.eyeSide = QString::fromUtf8("双眼对比");
	}

	// 医生	
	const Doctor* Docto = DoctorManager::GetInstance()->getDoctorById(m_Report.request_doctor_id);
	nowReportData.signature = Docto ? Docto->name : "";
	// 报告时间
	nowReportData.reportTime = QDateTime::currentDateTime().toString("yyyy年MM月dd日 hh:mm:ss");

	return nowReportData;
}

void PrintReportDialog::OCTAPrint(ReportData& mReportData)
{
	if (p_OCTAPrintWidget == NULL)
	{
		qWarning() << "p_OCTAPrintWidget is null!";
		return;
	}

	// 确保widget是可见的并且已经更新
	if (!p_OCTAPrintWidget->isVisible())
	{
		p_OCTAPrintWidget->show();
	}
	p_OCTAPrintWidget->update();
	p_OCTAPrintWidget->repaint();

	// 处理事件循环，确保渲染完成
	QApplication::processEvents();

	QWidget* mainWidget = p_OCTAPrintWidget->getOCTAPrintMainWidget();

	if (!mainWidget) {
		qWarning() << "OCTAPrintMainWidget is null!";
		return;
	}
	// 创建截图
	QPixmap pixmap = mainWidget->grab();
	QString PngPath = m_Record.original_file_path + "/TemporaryFile/OCTA.png";
	// 确保目录存在
	QFileInfo fi(PngPath);
	QDir dir = fi.absoluteDir();
	if (!dir.exists())
	{
		if (!dir.mkpath("."))
		{
			qWarning() << "Cannot create directory:" << dir.absolutePath();
			return;
		}
	}
	pixmap.save(PngPath, "PNG");
	mReportData.OCTAPath = PngPath;
	// 扫描参数
	fillScanParams(ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id), mReportData.scanLength, mReportData.scanWidth, mReportData.spec, false);
	ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(ScanningRange_Print::ScanningRange_Print_OCTAItems, (ViewMode_Print)m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_3D_OCTA));
	ui->stackedWidget->addWidget(ImageHtmlWidget);
	// 设置总页数
	setAllPage();
	return;
}

void PrintReportDialog::SingleSheetPrinting(ReportData& mReportData, const QList<Print_CheckedFileData>& CheckedList)
{
	// 读取图像路径
	QString screenshotDir = m_Record.original_file_path + QString(PrintFilePath::B_SCAN_PATH);
	QDir dir(screenshotDir);

	if (dir.exists())
	{
		if (CheckedList.isEmpty())
			return;
		// start----------------------原图查询复制----------------------

		// enface图片地址
		QString MaxEnfacePath		= m_Record.original_file_path + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);
		QString MinEnfacePath		= m_Record.original_file_path + QString("/") + QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_NAME);

		// 绘制后Enface地址
		QString drawMaxEnfacePath	= m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		// 绘制后EnfaceX地址
		QString drawMaxEnfacePath_X = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_X_PATH);

		// 绘制后EnfaceY地址
		QString drawMaxEnfacePath_Y = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_Y_PATH);

		// B-Scan 绘制
		// 获取模板中B-Scan大小
		QString HtmlPathLargeScale = PrintModePaths::SINGLE_LINE_NO_TREND_PATH;
		QString HtmlPathPreciseScanning = PrintModePaths::LINE_PRECISE_NO_TREND_PATH_3D;
		QString B_ScanName = QString(OCT_IMAGE_PATH_NAME);
		QString EnfaceName = QString(OCT_ENFACE_PATH_NAME);
		QString EnfacePreciseName = QString(OCT_ENFACE_PRECISE_PATH);
		QSize b_ScanSizeLargeScale		= getImageSlotSize(HtmlPathLargeScale, B_ScanName);
		QSize EnfaceSizeLargeScale		= getImageSlotSize(HtmlPathLargeScale, EnfaceName);
		QSize b_ScanSizePreciseScanning = getImageSlotSize(HtmlPathPreciseScanning, B_ScanName);
		QSize EnfaceSizePreciseScanning = getImageSlotSize(HtmlPathPreciseScanning, EnfacePreciseName);

		ScanningRange_Print mScanningRange = ScanningRange_Print::ScanningRange_Print_LargeScale;
		switch (m_ScanningMode)
		{
		case ScanningMode_Print::ScanningMode_Print_Single:
		{
			// enface 绘制
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath, m_Record.angle_of_rotation, m_Record.offset_x, m_Record.offset_y,true,false, m_ExamItem.length_a);

			// 图像处理
			for (const Print_CheckedFileData& Data : CheckedList)
			{
				QString octPath = QString("%1%2/%3").arg(m_Record.original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
				bool drawFlag = false;

				// 分层绘制
				if (m_BdrawLayering)
				{
					ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex,Data.CropYValue);
					drawFlag = true;
				}

				// 导航线绘制
				if (m_BdrawOffset && drawFlag)
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath, drawMaxEnfacePath);
				}
				else if (m_BdrawOffset && !drawFlag)
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath, drawMaxEnfacePath);
				}

				// 图注绘制 比例尺 方向角
				QString pngPath = octPath;
				if (!drawFlag && !m_BdrawOffset)
				{
					pngPath = Data.PrintFileName;
				}
				// 先裁剪
				QImage octImage(pngPath);
				// 再绘制
				ImageProcessor::saveFileToPath(octImage, octPath);
				auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
				if (QImage(Data.PrintFileName).height() < 2000)
					ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), m_Record.angle_of_rotation);
				else
					ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), m_Record.angle_of_rotation);
				mReportData.octImagePath = octPath;
				mReportData.octEnfacePath = drawMaxEnfacePath;
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, m_ScanningMode));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
			break;
		case ScanningMode_Print::ScanningMode_Print_3D_OCT: 
		case ScanningMode_Print::ScanningMode_Print_grid:
		{
			// 先判断扫描范围，决定使用哪个 enface 路径
			if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT) {
				if (m_ExamItem.length_a < EXAMITEM_LENGTH_A || m_ExamItem.width_b < EXAMITEM_WIDTH_B)
				{
				}
				else
				{
					// 大范围扫描：使用小 enface 路径
					MaxEnfacePath = m_Record.original_file_path + QString("/") + QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_NAME);
				}
			}			
			QImage maxEnfaceImg(MaxEnfacePath);
			int imgW = maxEnfaceImg.width();
			int imgH = maxEnfaceImg.height();
			//int totalLines = m_ExamItem.num_bscan * m_ExamItem.bscan_repeat;
			//int half = totalLines / 2;          
			//int xCount = half;
			//int yCount = totalLines - half;    

			// 图像处理
			for (const Print_CheckedFileData& Data : CheckedList)
			{
				int totalLines = Data.ImageCounts;
				// 绘制后Enface地址
				drawMaxEnfacePath = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH)
					+ QString("/%1_%2").arg(Data.FileIndex).arg(QString(PrintFilePath::WIDE_RANGE_ENFACE_NAME));
				// 绘制后Enface3D地址
				QString drawMaxEnfacePath_3D = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH)
					+ QString("/%1_%2").arg(Data.FileIndex).arg(QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_PNG_NAME));

				double enfaceAngle = m_Record.angle_of_rotation;
				double offsetX = 0.0;
				double offsetY = 0.0;
				double ratio = (totalLines > 1) ? static_cast<double>(Data.FileIndex) / (totalLines - 1) : 0.0;
				double yPos = imgH * ratio;
				offsetY = yPos - imgH / 2.0;

				if ((m_ExamItem.length_a < EXAMITEM_LENGTH_A || m_ExamItem.width_b < EXAMITEM_WIDTH_B) && m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT)
				{
					QImage minEnfaceImg(MinEnfacePath);
					int minW = minEnfaceImg.width();
					int minH = minEnfaceImg.height();

					double minOffsetX = 0.0;
					double minOffsetY = 0.0;
					double minAngle = m_Record.angle_of_rotation;
					double minRatio = (totalLines > 1) ? static_cast<double>(Data.FileIndex) / (totalLines - 1) : 0.0;
					double minYPos = minH * minRatio;
					minOffsetY = minYPos - minH / 2.0;

					ImageProcessor::drawEnfaceDirectionIndicator(MinEnfacePath, drawMaxEnfacePath_3D, minAngle, minOffsetX, minOffsetY);
					ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath, enfaceAngle, offsetX, offsetY,false);
					mScanningRange = ScanningRange_Print::ScanningRange_Print_PreciseScanning;
				}
				else {
					drawMaxEnfacePath_3D = drawMaxEnfacePath;
					if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT) {
						ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath, enfaceAngle, offsetX, offsetY);
					}
					else {
						if (m_ExamItem.name.contains(tr("栅格"))) {
							ImageProcessor::drawRasterLinesOnImage(MaxEnfacePath, drawMaxEnfacePath,
								m_ExamItem.length_a, m_ExamItem.width_b, m_ExamItem.num_bscan, true, false, Data.CurHighlightIndex, m_Record.offset_x, m_Record.offset_y);
						}
						else if (m_ExamItem.name.contains(tr("网格"))) {
							ImageProcessor::drawRasterLinesOnImage(MaxEnfacePath, drawMaxEnfacePath,
								m_ExamItem.length_a, m_ExamItem.width_b, m_ExamItem.num_bscan/2, true, true, Data.CurHighlightIndex, m_Record.offset_x, m_Record.offset_y);
						}
						
					}
					
				}
				QString octPath = QString("%1%2/%3").arg(m_Record.original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
				bool drawFlag = false;

				// 分层绘制
				if (m_BdrawLayering)
				{
					ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
					drawFlag = true;
				}

				// 导航线绘制
				if (m_BdrawOffset && drawFlag)
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_3D, drawMaxEnfacePath_3D);
				}
				else if(m_BdrawOffset && !drawFlag)
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_3D, drawMaxEnfacePath_3D);
				}

				// 图注绘制 比例尺 方向角
				QString pngPath = octPath;
				if (!drawFlag && !m_BdrawOffset)
				{
					pngPath = Data.PrintFileName;
				}
				// 先裁剪
				QImage octImage(pngPath);

				// 再绘制
				ImageProcessor::saveFileToPath(octImage, octPath);
				auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
				if (mScanningRange == ScanningRange_Print::ScanningRange_Print_LargeScale)
				{
					if (QImage(Data.PrintFileName).height() < 2000)
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), m_Record.angle_of_rotation);
					else
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), m_Record.angle_of_rotation);
					mReportData.octImagePath = octPath;
					mReportData.octEnfacePath = drawMaxEnfacePath;
				}
				else if(mScanningRange == ScanningRange_Print::ScanningRange_Print_PreciseScanning)
				{
					if (QImage(Data.PrintFileName).height() < 2000)
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizePreciseScanning.width(), b_ScanSizePreciseScanning.height(), m_Record.angle_of_rotation);
					else
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizePreciseScanning.width(), b_ScanSizePreciseScanning.height(), m_Record.angle_of_rotation);
					mReportData.octImagePath			= octPath;
					mReportData.octEnfacePath			= drawMaxEnfacePath;
					mReportData.octEnfacePrecisePath	= drawMaxEnfacePath_3D;
				}
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, m_ScanningMode));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
			break;
		case ScanningMode_Print::ScanningMode_Print_Cross:
		{
			// enface 绘制
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath_X, 0, m_Record.offset_x, m_Record.offset_y);
			// enface 绘制
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath_Y, 90, m_Record.offset_x, m_Record.offset_y);

			// 图像处理
			for (const Print_CheckedFileData& Data : CheckedList)
			{

				QString octPath = QString("%1%2/%3").arg(m_Record.original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
				bool drawFlag = false;

				// 分层绘制
				if (m_BdrawLayering)
				{
					ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
					drawFlag = true;
				}

				// 导航线绘制
				bool isY = false;
				int pngIndex = octPath.lastIndexOf(".png");
				if (pngIndex > 0)
				{
					QChar ch = octPath[pngIndex - 1].toLower();
					if (ch == 'y')
					{
						isY = true;
					}
					else if (ch == 'x')
					{
						isY = false;
					}
				}
				if (m_BdrawOffset && drawFlag)
				{
					if (isY)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y, drawMaxEnfacePath_Y, true);
					}
					else
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X, drawMaxEnfacePath_X);
					}
				}
				else if (m_BdrawOffset && !drawFlag)
				{
					if (isY)
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y, drawMaxEnfacePath_Y, true);
					}
					else
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X, drawMaxEnfacePath_X);
					}
				}

				// 图注绘制 比例尺 方向角
				QString pngPath = octPath;
				if (!drawFlag && !m_BdrawOffset)
				{
					pngPath = Data.PrintFileName;
				}
				// 先裁剪
				QImage octImage(pngPath);

				// 再绘制
				ImageProcessor::saveFileToPath(octImage, octPath);
				auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
				double StandardPixelUnit = m_6mmStandardPixelUnit;
				if (QImage(Data.PrintFileName).height() > 2000)
				{
					StandardPixelUnit = m_12mmStandardPixelUnit;
				}
				double rotationD = 0.0;
				QString octEnfacePath = drawMaxEnfacePath_X;
				if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
				{
					rotationD = 90.0;
					octEnfacePath = drawMaxEnfacePath_Y;
				}
				ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), rotationD);
				mReportData.octImagePath = octPath;
				mReportData.octEnfacePath = octEnfacePath;
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Single));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
			break;
		case ScanningMode_Print::ScanningMode_Print_scatter:
		{
			// 图像处理
			for (const Print_CheckedFileData& Data : CheckedList)
			{
				// enface 地址
				QString drawMaxEnfacePathScatter = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString("/enface_merge_%1.png").arg(static_cast<int>(Data.RotationAngle));
				QString drawMinEnfacePathScatter = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString("/enface_sm_%1.png").arg(static_cast<int>(Data.RotationAngle));
				// enface 绘制
				//ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePathScatter, Data.RotationAngle, 0, 0);
				ImageProcessor::drawRadiationLinesOnImage(MaxEnfacePath,drawMaxEnfacePathScatter, m_ExamItem.length_a/2,m_ExamItem.num_bscan, Data.CurHighlightIndex, m_Record.offset_x, m_Record.offset_y);

				QString octPath = QString("%1%2/%3").arg(m_Record.original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
				bool drawFlag = false;

				// 分层绘制
				if (m_BdrawLayering)
				{
					ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
					drawFlag = true;
				}

				// 导航线绘制
				if (m_BdrawOffset && drawFlag)
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathScatter, drawMaxEnfacePathScatter);
				}
				else if (m_BdrawOffset && !drawFlag)
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathScatter, drawMaxEnfacePathScatter);
				}

				// 图注绘制 比例尺 方向角
				QString pngPath = octPath;
				if (!drawFlag && !m_BdrawOffset)
				{
					pngPath = Data.PrintFileName;
				}
				// 先裁剪
				QImage octImage(pngPath);
				
				// 再绘制
				ImageProcessor::saveFileToPath(octImage, octPath);
				auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
				double StandardPixelUnit = m_6mmStandardPixelUnit;
				if (QImage(Data.PrintFileName).height() > 2000)
				{
					StandardPixelUnit = m_12mmStandardPixelUnit;
				}
				ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), Data.RotationAngle);
				mReportData.octImagePath = octPath;
				mReportData.octEnfacePath = drawMaxEnfacePathScatter;
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Single));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
			break;
		case ScanningMode_Print::ScanningMode_Print_3D_OCTA:
		case ScanningMode_Print::ScanningMode_Print_ERROR:
			break;
		default:
			break;
		}
		setAllPage();
	}
}

void PrintReportDialog::BiaxialContrastPrinting(ReportData& mReportData, const QList<Print_CheckedFileData>& CheckedList)
{
	// 读取图像路径
	QString screenshotDir = m_Record.original_file_path + QString(PrintFilePath::B_SCAN_PATH);
	QDir dir(screenshotDir);

	if (dir.exists())
	{
		if (CheckedList.isEmpty())
			return;
		// start----------------------原图查询复制----------------------

		// enface图片地址
		QString MaxEnfacePath = m_Record.original_file_path + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		// 绘制后Enface地址
		QString drawMaxEnfacePath = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		// 绘制后EnfaceX地址
		QString drawMaxEnfacePath_X = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_X_PATH);

		// 绘制后EnfaceY地址
		QString drawMaxEnfacePath_Y = m_Record.original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_Y_PATH);

		// B-Scan 绘制
		// 获取模板中B-Scan大小
		QString HtmlPathLargeScale	= PrintModePaths::SINGLE_LINE_NO_TREND_PATH;
		QString HtmlPathCross		= PrintModePaths::CROSS_PATH_PATH;
		QString B_ScanName = QString(OCT_IMAGE_PATH_NAME);
		QSize b_ScanSizeLargeScale = getImageSlotSize(HtmlPathLargeScale, B_ScanName);
		QSize b_ScanSizeCross = getImageSlotSize(HtmlPathCross, B_ScanName);

		ScanningRange_Print mScanningRange = ScanningRange_Print::ScanningRange_Print_LargeScale;

		// enface 绘制
		ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath_X, 0, m_Record.offset_x, m_Record.offset_y);
		// enface 绘制
		ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePath, drawMaxEnfacePath_Y, 90, m_Record.offset_x, m_Record.offset_y);

		// 图像处理

		// 区分X轴和Y轴
		QStringList XList, YList;
		for (const Print_CheckedFileData& Data : CheckedList)
		{			
			QString octPath = QString("%1%2/%3").arg(m_Record.original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
			bool drawFlag = false;

			// 分层绘制
			if (m_BdrawLayering)
			{
				ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
				drawFlag = true;
			}

			// 导航线绘制
			bool isY = false;
			int pngIndex = octPath.lastIndexOf(".png");
			if (pngIndex > 0)
			{
				QChar ch = octPath[pngIndex - 1].toLower();
				if (ch == 'y')
				{
					isY = true;
				}
				else if (ch == 'x')
				{
					isY = false;
				}
			}

			if (m_BdrawOffset && drawFlag)
			{
				if (isY)
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y, drawMaxEnfacePath_Y, true);
				}
				else
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble),drawMaxEnfacePath_X, drawMaxEnfacePath_X);
				}
				
			}
			else if (m_BdrawOffset && !drawFlag)
			{
				if (isY)
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y, drawMaxEnfacePath_Y, true);
				}
				else
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X, drawMaxEnfacePath_X);
				}
			}

			// 图注绘制 比例尺 方向角
			QString pngPath = octPath;
			if (!drawFlag && !m_BdrawOffset)
			{
				pngPath = Data.PrintFileName;
			}
			// 先裁剪
			QImage octImage(pngPath);
			
			// 再绘制
			ImageProcessor::saveFileToPath(octImage, octPath);
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
			double StandardPixelUnit = m_6mmStandardPixelUnit;
			if (QImage(Data.PrintFileName).height() > 2000)
			{
				StandardPixelUnit = m_12mmStandardPixelUnit;
			}
			double rotationD = 0.0;
			if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
			{
				rotationD = 90.0;
			}

			ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeCross.width(), b_ScanSizeCross.height(), rotationD);
			if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
			{
				YList.push_back(octPath);
			}
			else if(QFileInfo(Data.PrintFileName).fileName().endsWith("X.png", Qt::CaseInsensitive))
			{
				XList.push_back(octPath);
			}
		}

		if (YList.size() == XList.size())
		{
			for (int i = 0; i < YList.size(); ++i)
			{
				mReportData.octImagePath		= XList.at(i);
				mReportData.octImagePathSecond	= YList.at(i);
				mReportData.octEnfacePath		= drawMaxEnfacePath_X;
				mReportData.octEnfacePathSecond		= drawMaxEnfacePath_Y;
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Cross));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
		else if(YList.size() > XList.size())
		{
			for (int i = 0; i < XList.size(); ++i)
			{
				mReportData.octImagePath = XList.at(i);
				mReportData.octImagePathSecond = YList.at(i);
				mReportData.octEnfacePath = drawMaxEnfacePath_X;
				mReportData.octEnfacePathSecond = drawMaxEnfacePath_Y;
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Cross));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}

			for (int i = XList.size(); i < YList.size(); ++i)
			{
				mReportData.octImagePath				= "";
				mReportData.acquisitionTime				= "";
				mReportData.octImagePathSecond			= YList.at(i);
				mReportData.octEnfacePath				= "";
				mReportData.octEnfacePathSecond			= drawMaxEnfacePath_Y;
				ReportPreviewWidget* ImageHtmlWidget	= new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Cross));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
		else if (XList.size() > YList.size())
		{
			for (int i = 0; i < YList.size(); ++i)
			{
				mReportData.octImagePath				= XList.at(i);
				mReportData.octImagePathSecond			= YList.at(i);
				mReportData.octEnfacePath				= drawMaxEnfacePath_X;
				mReportData.octEnfacePathSecond			= drawMaxEnfacePath_Y;
				ReportPreviewWidget* ImageHtmlWidget	= new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Cross));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}

			for (int i = YList.size(); i < XList.size(); ++i)
			{
				mReportData.octImagePath				= XList.at(i);
				mReportData.octImagePathSecond			= "";
				mReportData.octEnfacePath				= drawMaxEnfacePath_X;
				mReportData.octEnfacePathSecond			= "";
				mReportData.acquisitionTimeSecond		= "";
				ReportPreviewWidget* ImageHtmlWidget	= new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Cross));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
			setAllPage();
	}
}

void PrintReportDialog::BinocularContrastSingle(ReportData& mReportData, const QList < Print_CheckedFileData > &RightCheckedList, const QList < Print_CheckedFileData > &LeftCheckedList)
{
	// ========== 根据模式确定实际使用的记录 ==========
	ExamRecord* recordTop = nullptr;      // 上排：双眼=右眼，随访=上次(Last)
	ExamRecord* recordBottom = nullptr;   // 下排：双眼=左眼，随访=现在(Now)

	if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison)
	{
		recordTop = &m_LastRecord;
		recordBottom = &m_NowRecord;
	}
	else // ViewMode_Print_BinocularComparison
	{
		recordTop = &m_RightRecord;
		recordBottom = &m_LeftRecord;
	}

	// 读取图像路径
	QString screenshotTopDir = recordTop->original_file_path + QString(PrintFilePath::B_SCAN_PATH);
	QString screenshotBottomDir = recordBottom->original_file_path + QString(PrintFilePath::B_SCAN_PATH);
	QDir dirTop(screenshotTopDir);
	QDir dirBottom(screenshotBottomDir);

	if (dirTop.exists() && dirBottom.exists())
	{
		if (RightCheckedList.isEmpty() && LeftCheckedList.isEmpty())
			return;

		// 获取所有图像文件
		QStringList filters;
		filters << "*.png";
		QFileInfoList fileListTop = dirTop.entryInfoList(filters, QDir::Files, QDir::Name);
		QFileInfoList fileListBottom = dirBottom.entryInfoList(filters, QDir::Files, QDir::Name);

		// enface图片地址
		QString MaxEnfacePathTop = recordTop->original_file_path + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);
		QString MaxEnfacePathBottom = recordBottom->original_file_path + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		QString MinEnfacePathTop = recordTop->original_file_path + QString("/") + QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_NAME);
		QString MinEnfacePathBottom = recordBottom->original_file_path + QString("/") + QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_NAME);

		// 绘制后Enface地址
		QString drawMaxEnfacePathTop = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);
		QString drawMaxEnfacePathBottom = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		// 绘制后EnfaceX地址
		QString drawMaxEnfacePath_XTop = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_X_PATH);
		QString drawMaxEnfacePath_XBottom = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_X_PATH);

		// 绘制后EnfaceY地址
		QString drawMaxEnfacePath_YTop = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_Y_PATH);
		QString drawMaxEnfacePath_YBottom = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_Y_PATH);

		// B-Scan 绘制
		// 获取模板中B-Scan大小
		QString HtmlPathLargeScale = PrintModePaths::SINGLE_LINE_NO_TREND_COMPARE_PATH;
		QString HtmlPathPreciseScanning = PrintModePaths::PRECISE_COMPARE_PATH_3D;
		QString B_ScanName = QString(OCT_IMAGE_PATH_NAME);
		QString EnfaceName = QString(OCT_ENFACE_PATH_NAME);
		QString EnfacePreciseName = QString(OCT_ENFACE_PRECISE_PATH);
		QSize b_ScanSizeLargeScale = getImageSlotSize(HtmlPathLargeScale, B_ScanName);
		QSize EnfaceSizeLargeScale = getImageSlotSize(HtmlPathLargeScale, EnfaceName);
		QSize b_ScanSizePreciseScanning = getImageSlotSize(HtmlPathPreciseScanning, B_ScanName);
		QSize EnfaceSizePreciseScanning = getImageSlotSize(HtmlPathPreciseScanning, EnfacePreciseName);

		ScanningRange_Print mScanningRange = ScanningRange_Print::ScanningRange_Print_LargeScale;

		// list最大长度
		int counts = RightCheckedList.size() > LeftCheckedList.size() ? RightCheckedList.size() : LeftCheckedList.size();

		// 左右眼 眼别是否显示
		if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison)
		{
			mReportData.reportTag = "1";
		}

		switch (m_ScanningMode)
		{
		case ScanningMode_Print::ScanningMode_Print_Single:
		{
			// enface 绘制
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePathTop, recordTop->angle_of_rotation, recordTop->offset_x, recordTop->offset_y, true, false, m_ExamItem.length_a);
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePathBottom, recordBottom->angle_of_rotation, recordBottom->offset_x, recordBottom->offset_y, true, false, m_ExamItem.length_a);

			// 图像处理
			for (int i = 0; i < counts; ++i)
			{
				// ========== 上排（双眼=右眼，随访=上次） ==========
				if (RightCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = RightCheckedList.at(i);
					QString octPath = QString("%1%2/%3").arg(recordTop->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo((Data).PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage((Data).PrintFileName, octPath, (Data).FileIndex, (Data).FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					if (m_BdrawOffset && drawFlag)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>((Data).OffsetDouble), drawMaxEnfacePathTop, drawMaxEnfacePathTop);
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						ImageProcessor::drawNavigationLine((Data).PrintFileName, octPath, static_cast<int>((Data).OffsetDouble), drawMaxEnfacePathTop, drawMaxEnfacePathTop);
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = (Data).PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordTop->mode_id);
					if (QImage((Data).PrintFileName).height() < 2000)
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordTop->angle_of_rotation);
					else
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordTop->angle_of_rotation);
					mReportData.octImagePath = octPath;
					mReportData.octEnfacePath = drawMaxEnfacePathTop;
				}
				else
				{
					mReportData.octImagePath = "";
					mReportData.octEnfacePath = "";
					mReportData.acquisitionTime = "";
				}

				// ========== 下排（双眼=左眼，随访=现在） ==========
				if (LeftCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = LeftCheckedList.at(i);
					QString octPath = QString("%1%2/%3").arg(recordBottom->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					if (m_BdrawOffset && drawFlag)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathBottom, drawMaxEnfacePathBottom);
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathBottom, drawMaxEnfacePathBottom);
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordBottom->mode_id);
					if (QImage(Data.PrintFileName).height() < 2000)
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordBottom->angle_of_rotation);
					else
						ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordBottom->angle_of_rotation);
					mReportData.octImagePathSecond = octPath;
					mReportData.octEnfacePathSecond = drawMaxEnfacePathBottom;
				}
				else
				{
					mReportData.octImagePathSecond = "";
					mReportData.octEnfacePathSecond = "";
					mReportData.acquisitionTimeSecond = "";
				}

				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, m_ScanningMode));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
		break;
		case ScanningMode_Print::ScanningMode_Print_3D_OCT:
		case ScanningMode_Print::ScanningMode_Print_grid:
		{
			// 先判断扫描范围，决定使用哪个 enface 路径（上排）
			if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT) {
				if (m_ExamItem.length_a < EXAMITEM_LENGTH_A || m_ExamItem.width_b < EXAMITEM_WIDTH_B)
				{
				}
				else
				{
					// 大范围扫描：使用小 enface 路径
					MaxEnfacePathTop = recordTop->original_file_path + QString("/") + QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_NAME);
					MaxEnfacePathBottom = recordBottom->original_file_path + QString("/") + QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_NAME);
				}
			}
			QImage maxEnfaceImgTop(MaxEnfacePathTop);
			QImage maxEnfaceImgBottom(MaxEnfacePathBottom);
			int imgW_Top = maxEnfaceImgTop.width();
			int imgH_Top = maxEnfaceImgTop.height();
			int imgW_Bottom = maxEnfaceImgBottom.width();
			int imgH_Bottom = maxEnfaceImgBottom.height();

			//int totalLines = m_ExamItem.num_bscan * m_ExamItem.bscan_repeat;
			//int half = totalLines / 2;
			//int xCount = half;
			//int yCount = totalLines - half;
			int totalLines;
			// 图像处理
			for (int i = 0; i < counts; ++i)
			{
				// ========== 上排（双眼=右眼，随访=上次） ==========
				if (RightCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = RightCheckedList.at(i);
					totalLines = Data.ImageCounts;
					drawMaxEnfacePathTop = recordTop->original_file_path
						+ QString(PrintFilePath::TEMPORARYFILE_PATH)
						+ QString("/%1_%2").arg(Data.FileIndex).arg(QString(PrintFilePath::WIDE_RANGE_ENFACE_NAME));

					QString drawMaxEnfacePath_3DTop = recordTop->original_file_path
						+ QString(PrintFilePath::TEMPORARYFILE_PATH)
						+ QString("/%1_%2").arg(Data.FileIndex).arg(QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_PNG_NAME));

					double enfaceAngle_Top = recordTop->angle_of_rotation;
					double offsetX_Top = 0.0;
					double offsetY_Top = 0.0;
					double ratio = (totalLines > 1) ? static_cast<double>(Data.FileIndex) / (totalLines - 1) : 0.0;
					double yPos = imgH_Top * ratio;
					offsetY_Top = yPos - imgH_Top / 2.0;

					if (m_ExamItem.length_a < EXAMITEM_LENGTH_A || m_ExamItem.width_b < EXAMITEM_WIDTH_B && m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT)
					{
						QImage minEnfaceImgTop(MinEnfacePathTop);
						int minW_Top = minEnfaceImgTop.width();
						int minH_Top = minEnfaceImgTop.height();

						double minOffsetX_Top = 0.0;
						double minOffsetY_Top = 0.0;
						double minAngle_Top = recordTop->angle_of_rotation;
						double ratio = (totalLines > 1) ? static_cast<double>(Data.FileIndex) / (totalLines - 1) : 0.0;
						double yPos = minH_Top * ratio;
						minOffsetY_Top = yPos - minH_Top / 2.0;

						ImageProcessor::drawEnfaceDirectionIndicator(MinEnfacePathTop, drawMaxEnfacePath_3DTop, minAngle_Top, minOffsetX_Top, minOffsetY_Top);
						ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePathTop, enfaceAngle_Top, offsetX_Top, offsetY_Top, false);
						mScanningRange = ScanningRange_Print::ScanningRange_Print_PreciseScanning;
					}
					else {
						if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT) {
							ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePathTop, enfaceAngle_Top, offsetX_Top, offsetY_Top);
						}
						else {
							if (m_ExamItem.name.contains(tr("栅格"))) {
								ImageProcessor::drawRasterLinesOnImage(MaxEnfacePathTop, drawMaxEnfacePathTop,
									m_ExamItem.length_a, m_ExamItem.width_b, m_ExamItem.num_bscan, true, false, Data.CurHighlightIndex, recordTop->offset_x, recordTop->offset_y);
							}
							else if (m_ExamItem.name.contains(tr("网格"))) {
								ImageProcessor::drawRasterLinesOnImage(MaxEnfacePathTop, drawMaxEnfacePathTop,
									m_ExamItem.length_a, m_ExamItem.width_b, m_ExamItem.num_bscan / 2, true, true, Data.CurHighlightIndex, recordTop->offset_x, recordTop->offset_y);
							}

						}
					}
					QString octPath = QString("%1%2/%3").arg(recordTop->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					if (m_BdrawOffset && drawFlag)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_3DTop, drawMaxEnfacePath_3DTop);
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_3DTop, drawMaxEnfacePath_3DTop);
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordTop->mode_id);
					if (mScanningRange == ScanningRange_Print::ScanningRange_Print_LargeScale)
					{
						if (QImage(Data.PrintFileName).height() < 2000)
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordTop->angle_of_rotation);
						else
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordTop->angle_of_rotation);
						mReportData.octImagePath = octPath;
						mReportData.octEnfacePath = drawMaxEnfacePathTop;
					}
					else if (mScanningRange == ScanningRange_Print::ScanningRange_Print_PreciseScanning)
					{
						if (QImage(Data.PrintFileName).height() < 2000)
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizePreciseScanning.width(), b_ScanSizePreciseScanning.height(), recordTop->angle_of_rotation);
						else
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizePreciseScanning.width(), b_ScanSizePreciseScanning.height(), recordTop->angle_of_rotation);
						mReportData.octImagePath = octPath;
						mReportData.octEnfacePath = drawMaxEnfacePathTop;
						mReportData.octEnfacePrecisePath = drawMaxEnfacePath_3DTop;
					}
				}
				else
				{
					if (mScanningRange == ScanningRange_Print::ScanningRange_Print_LargeScale)
					{
						mReportData.octImagePath = "";
						mReportData.octEnfacePath = "";
						mReportData.acquisitionTime = "";
					}
					else
					{
						mReportData.octImagePath = "";
						mReportData.octEnfacePath = "";
						mReportData.octEnfacePrecisePath = "";
						mReportData.acquisitionTime = "";
					}
				}

				// ========== 下排（双眼=左眼，随访=现在） ==========
				if (LeftCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = LeftCheckedList.at(i);
					drawMaxEnfacePathBottom = recordBottom->original_file_path
						+ QString(PrintFilePath::TEMPORARYFILE_PATH)
						+ QString("/%1_%2").arg(Data.FileIndex).arg(QString(PrintFilePath::WIDE_RANGE_ENFACE_NAME));

					QString drawMaxEnfacePath_3DBottom = recordBottom->original_file_path
						+ QString(PrintFilePath::TEMPORARYFILE_PATH)
						+ QString("/%1_%2").arg(Data.FileIndex).arg(QString(PrintFilePath::WIDE_RANGE_ENFACE_3D_PNG_NAME));

					double enfaceAngle_Bottom = recordBottom->angle_of_rotation;
					double offsetX_Bottom = 0.0;
					double offsetY_Bottom = 0.0;
					double ratio = (totalLines > 1) ? static_cast<double>(Data.FileIndex) / (totalLines - 1) : 0.0;
					double yPos = imgH_Bottom * ratio;
					offsetY_Bottom = yPos - imgH_Bottom / 2.0;

					if (m_ExamItem.length_a < EXAMITEM_LENGTH_A || m_ExamItem.width_b < EXAMITEM_WIDTH_B && m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT)
					{
						QImage minEnfaceImgBottom(MinEnfacePathBottom);
						int minW_Bottom = minEnfaceImgBottom.width();
						int minH_Bottom = minEnfaceImgBottom.height();

						double minOffsetX_Bottom = 0.0;
						double minOffsetY_Bottom = 0.0;
						double minAngle_Bottom = recordBottom->angle_of_rotation;
						double ratio = (totalLines > 1) ? static_cast<double>(Data.FileIndex) / (totalLines - 1) : 0.0;
						double yPos = minH_Bottom * ratio;
						minOffsetY_Bottom = yPos - minH_Bottom / 2.0;

						ImageProcessor::drawEnfaceDirectionIndicator(MinEnfacePathBottom, drawMaxEnfacePath_3DBottom, minAngle_Bottom, minOffsetX_Bottom, minOffsetY_Bottom);
						ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePathBottom, enfaceAngle_Bottom, offsetX_Bottom, offsetY_Bottom, false);
						mScanningRange = ScanningRange_Print::ScanningRange_Print_PreciseScanning;
					}
					else {
						if (m_ScanningMode == ScanningMode_Print::ScanningMode_Print_3D_OCT) {
							ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePathBottom, enfaceAngle_Bottom, offsetX_Bottom, offsetY_Bottom);
						}
						else {
							if (m_ExamItem.name.contains(tr("栅格"))) {
								ImageProcessor::drawRasterLinesOnImage(MaxEnfacePathBottom, MaxEnfacePathBottom,
									m_ExamItem.length_a, m_ExamItem.width_b, m_ExamItem.num_bscan, true, false, Data.CurHighlightIndex, recordBottom->offset_x, recordBottom->offset_y);
							}
							else if (m_ExamItem.name.contains(tr("网格"))) {
								ImageProcessor::drawRasterLinesOnImage(MaxEnfacePathBottom, MaxEnfacePathBottom,
									m_ExamItem.length_a, m_ExamItem.width_b, m_ExamItem.num_bscan / 2, true, true, Data.CurHighlightIndex, recordBottom->offset_x, recordBottom->offset_y);
							}

						}
					}
					QString octPath = QString("%1%2/%3").arg(recordBottom->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					if (m_BdrawOffset && drawFlag)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_3DBottom, drawMaxEnfacePath_3DBottom);
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_3DBottom, drawMaxEnfacePath_3DBottom);
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordBottom->mode_id);
					if (mScanningRange == ScanningRange_Print::ScanningRange_Print_LargeScale)
					{
						if (QImage(Data.PrintFileName).height() < 2000)
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordBottom->angle_of_rotation);
						else
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), recordBottom->angle_of_rotation);
						mReportData.octImagePathSecond = octPath;
						mReportData.octEnfacePathSecond = drawMaxEnfacePathBottom;
					}
					else if (mScanningRange == ScanningRange_Print::ScanningRange_Print_PreciseScanning)
					{
						if (QImage(Data.PrintFileName).height() < 2000)
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_6mmStandardPixelUnit, b_ScanSizePreciseScanning.width(), b_ScanSizePreciseScanning.height(), recordBottom->angle_of_rotation);
						else
							ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, m_12mmStandardPixelUnit, b_ScanSizePreciseScanning.width(), b_ScanSizePreciseScanning.height(), recordBottom->angle_of_rotation);
						mReportData.octImagePathSecond = octPath;
						mReportData.octEnfacePathSecond = drawMaxEnfacePathBottom;
						mReportData.octEnfacePrecisePathSecond = drawMaxEnfacePath_3DBottom;
					}
				}
				else
				{
					if (mScanningRange == ScanningRange_Print::ScanningRange_Print_LargeScale)
					{
						mReportData.octImagePathSecond = "";
						mReportData.octEnfacePathSecond = "";
						mReportData.acquisitionTimeSecond = "";
					}
					else
					{
						mReportData.octImagePathSecond = "";
						mReportData.octEnfacePathSecond = "";
						mReportData.octEnfacePrecisePathSecond = "";
						mReportData.acquisitionTimeSecond = "";
					}
				}
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, m_ScanningMode));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
		break;
		case ScanningMode_Print::ScanningMode_Print_Cross:
		{
			// enface 绘制
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePath_XTop, 0, recordTop->offset_x, recordTop->offset_y);
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePath_XBottom, 0, recordBottom->offset_x, recordBottom->offset_y);
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePath_YTop, 90, recordTop->offset_x, recordTop->offset_y);
			ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePath_YBottom, 90, recordBottom->offset_x, recordBottom->offset_y);

			// 图像处理
			for (int i = 0; i < counts; ++i)
			{
				// ========== 上排（双眼=右眼，随访=上次） ==========
				if (RightCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = RightCheckedList.at(i);
					QString octPath = QString("%1%2/%3").arg(recordTop->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					bool isY = false;
					int pngIndex = octPath.lastIndexOf(".png");
					if (pngIndex > 0)
					{
						QChar ch = octPath[pngIndex - 1].toLower();
						if (ch == 'y')
						{
							isY = true;
						}
						else if (ch == 'x')
						{
							isY = false;
						}
					}
					if (m_BdrawOffset && drawFlag)
					{
						if (isY)
						{
							ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_YTop, drawMaxEnfacePath_YTop, true);
						}
						else
						{
							ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_XTop, drawMaxEnfacePath_XTop);
						}
					}
					else if (m_BdrawOffset && !drawFlag)
					{

						if (isY)
						{
							ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_YTop, drawMaxEnfacePath_YTop, true);
						}
						else
						{
							ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_XTop, drawMaxEnfacePath_XTop);
						}
						
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordTop->mode_id);
					double StandardPixelUnit = m_6mmStandardPixelUnit;
					if (QImage(Data.PrintFileName).height() > 2000)
					{
						StandardPixelUnit = m_12mmStandardPixelUnit;
					}
					double rotationD = 0.0;
					QString octEnfacePath = drawMaxEnfacePath_XTop;
					if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
					{
						rotationD = 90.0;
						octEnfacePath = drawMaxEnfacePath_YTop;
					}
					ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), rotationD);
					mReportData.octImagePath = octPath;
					mReportData.octEnfacePath = octEnfacePath;
				}
				else
				{
					mReportData.octImagePath = "";
					mReportData.octEnfacePath = "";
					mReportData.acquisitionTime = "";
				}

				// ========== 下排（双眼=左眼，随访=现在） ==========
				if (LeftCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = LeftCheckedList.at(i);
					QString octPath = QString("%1%2/%3").arg(recordBottom->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					bool isY = false;
					int pngIndex = octPath.lastIndexOf(".png");
					if (pngIndex > 0)
					{
						QChar ch = octPath[pngIndex - 1].toLower();
						if (ch == 'y')
						{
							isY = true;
						}
						else if (ch == 'x')
						{
							isY = false;
						}
					}
					if (m_BdrawOffset && drawFlag)
					{
						if (isY)
						{
							ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_YBottom, drawMaxEnfacePath_YBottom, true);
						}
						else
						{
							ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_XBottom, drawMaxEnfacePath_XBottom);
						}
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						if (isY)
						{
							ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_YBottom, drawMaxEnfacePath_YBottom, true);
						}
						else
						{
							ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_XBottom, drawMaxEnfacePath_XBottom);
						}
						
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordBottom->mode_id);
					double StandardPixelUnit = m_6mmStandardPixelUnit;
					if (QImage(Data.PrintFileName).height() > 2000)
					{
						StandardPixelUnit = m_12mmStandardPixelUnit;
					}
					double rotationD = 0.0;
					QString octEnfacePath = drawMaxEnfacePath_XBottom;
					if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
					{
						rotationD = 90.0;
						octEnfacePath = drawMaxEnfacePath_YBottom;
					}
					ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), rotationD);
					mReportData.octImagePathSecond = octPath;
					mReportData.octEnfacePathSecond = octEnfacePath;
				}
				else
				{
					mReportData.octImagePathSecond = "";
					mReportData.octEnfacePathSecond = "";
					mReportData.acquisitionTimeSecond = "";
				}
				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Single));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
		break;
		case ScanningMode_Print::ScanningMode_Print_scatter:
		{
			// 图像处理
			for (int i = 0; i < counts; ++i)
			{
				// ========== 上排（双眼=右眼，随访=上次） ==========
				if (RightCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = RightCheckedList.at(i);
					QString drawMaxEnfacePathScatter = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString("/enface_merge_%1.png").arg(static_cast<int>(Data.RotationAngle));
					QString drawMinEnfacePathScatter = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString("/enface_sm_%1.png").arg(static_cast<int>(Data.RotationAngle));
					ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePathScatter, Data.RotationAngle, 0, 0);

					QString octPath = QString("%1%2/%3").arg(recordTop->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					if (m_BdrawOffset && drawFlag)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathScatter, drawMaxEnfacePathScatter);
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathScatter, drawMaxEnfacePathScatter);
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordTop->mode_id);
					double StandardPixelUnit = m_6mmStandardPixelUnit;
					if (QImage(Data.PrintFileName).height() > 2000)
					{
						StandardPixelUnit = m_12mmStandardPixelUnit;
					}
					ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), Data.RotationAngle);
					mReportData.octImagePath = octPath;
					mReportData.octEnfacePath = drawMaxEnfacePathScatter;
				}
				else
				{
					mReportData.octImagePath = "";
					mReportData.octEnfacePath = "";
					mReportData.acquisitionTime = "";
				}

				// ========== 下排（双眼=左眼，随访=现在） ==========
				if (LeftCheckedList.size() > i)
				{
					const Print_CheckedFileData& Data = LeftCheckedList.at(i);
					QString drawMaxEnfacePathScatter = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString("/enface_merge_%1.png").arg(static_cast<int>(Data.RotationAngle));
					QString drawMinEnfacePathScatter = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString("/enface_sm_%1.png").arg(static_cast<int>(Data.RotationAngle));
					ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePathScatter, Data.RotationAngle, 0, 0);

					QString octPath = QString("%1%2/%3").arg(recordBottom->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
					bool drawFlag = false;

					// 分层绘制
					if (m_BdrawLayering)
					{
						ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
						drawFlag = true;
					}

					// 导航线绘制
					if (m_BdrawOffset && drawFlag)
					{
						ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathScatter, drawMaxEnfacePathScatter);
					}
					else if (m_BdrawOffset && !drawFlag)
					{
						ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePathScatter, drawMaxEnfacePathScatter);
					}

					// 图注绘制 比例尺 方向角
					QString pngPath = octPath;
					if (!drawFlag && !m_BdrawOffset)
					{
						pngPath = Data.PrintFileName;
					}
					// 先裁剪
					QImage octImage(pngPath);

					// 再绘制
					ImageProcessor::saveFileToPath(octImage, octPath);
					auto item = ExamItemManager::GetInstance()->getExamItemById(recordBottom->mode_id);
					double StandardPixelUnit = m_6mmStandardPixelUnit;
					if (QImage(Data.PrintFileName).height() > 2000)
					{
						StandardPixelUnit = m_12mmStandardPixelUnit;
					}
					ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeLargeScale.width(), b_ScanSizeLargeScale.height(), Data.RotationAngle);
					mReportData.octImagePathSecond = octPath;
					mReportData.octEnfacePathSecond = drawMaxEnfacePathScatter;
				}
				else
				{
					mReportData.octImagePathSecond = "";
					mReportData.octEnfacePathSecond = "";
					mReportData.acquisitionTimeSecond = "";
				}

				ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Single));
				ui->stackedWidget->addWidget(ImageHtmlWidget);
				m_ShowReportDataList.push_back(mReportData);
			}
		}
		break;
		case ScanningMode_Print::ScanningMode_Print_3D_OCTA:
		case ScanningMode_Print::ScanningMode_Print_ERROR:
			break;
		default:
			break;
		}
		setAllPage();
	}
}

void PrintReportDialog::DoubleBiaxialContrastPrinting(ReportData& mReportData, const QList < Print_CheckedFileData > &RightCheckedList, const QList < Print_CheckedFileData > &LeftCheckedList)
{
	// ========== 根据模式确定实际使用的记录和路径 ==========
	ExamRecord* recordTop = nullptr;      // 上排：双眼=右眼，随访=上次(Last)
	ExamRecord* recordBottom = nullptr;   // 下排：双眼=左眼，随访=现在(Now)

	if (m_ViewMode == ViewMode_Print::ViewMode_Print_FollowUpComparison)
	{
		recordTop = &m_LastRecord;
		recordBottom = &m_NowRecord;
	}
	else // ViewMode_Print_BinocularComparison
	{
		recordTop = &m_RightRecord;
		recordBottom = &m_LeftRecord;
	}

	// 读取图像路径
	QString screenshotDirTop = recordTop->original_file_path + QString(PrintFilePath::B_SCAN_PATH);
	QString screenshotDirBottom = recordBottom->original_file_path + QString(PrintFilePath::B_SCAN_PATH);
	QDir dirR(screenshotDirTop);
	QDir dirL(screenshotDirBottom);

	if (dirR.exists() && dirL.exists())
	{
		if (RightCheckedList.isEmpty() && LeftCheckedList.isEmpty())
			return;

		// enface图片地址
		QString MaxEnfacePathTop = recordTop->original_file_path + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);
		QString MaxEnfacePathBottom = recordBottom->original_file_path + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		// 绘制后Enface地址
		QString drawMaxEnfacePathTop = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);
		QString drawMaxEnfacePathBottom = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_PATH);

		// 绘制后EnfaceX地址
		QString drawMaxEnfacePath_X_Top = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_X_PATH);
		QString drawMaxEnfacePath_X_Bottom = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_X_PATH);

		// 绘制后EnfaceY地址
		QString drawMaxEnfacePath_Y_Top = recordTop->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_Y_PATH);
		QString drawMaxEnfacePath_Y_Bottom = recordBottom->original_file_path + QString(PrintFilePath::TEMPORARYFILE_PATH) + QString(PrintFilePath::WIDE_RANGE_ENFACE_Y_PATH);

		// B-Scan 绘制
		// 获取模板中B-Scan大小
		QString HtmlPathLargeScale = PrintModePaths::SINGLE_LINE_NO_TREND_PATH;
		QString HtmlPathCross = PrintModePaths::CROSS_PATH_PATH;
		QString B_ScanName = QString(OCT_IMAGE_PATH_NAME);
		QSize b_ScanSizeLargeScale = getImageSlotSize(HtmlPathLargeScale, B_ScanName);
		QSize b_ScanSizeCross = getImageSlotSize(HtmlPathCross, B_ScanName);

		ScanningRange_Print mScanningRange = ScanningRange_Print::ScanningRange_Print_LargeScale;

		// enface 绘制
		ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePath_X_Top, 0, recordTop->offset_x, recordTop->offset_y);
		ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePath_X_Bottom, 0, recordBottom->offset_x, recordBottom->offset_y);
		ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathTop, drawMaxEnfacePath_Y_Top, 90, recordTop->offset_x, recordTop->offset_y);
		ImageProcessor::drawEnfaceDirectionIndicator(MaxEnfacePathBottom, drawMaxEnfacePath_Y_Bottom, 90, recordBottom->offset_x, recordBottom->offset_y);

		// 左右眼 眼别是否显示
		if (m_ViewMode == ViewMode_Print::ViewMode_Print_BinocularComparison)
		{
			mReportData.reportTag = "1";
		}

		// 图像处理

		// 区分X轴和Y轴 - 上排（双眼=右眼，随访=上次）
		QStringList XListTop, YListTop;
		for (const Print_CheckedFileData& Data : RightCheckedList)
		{
			QString octPath = QString("%1%2/%3").arg(recordTop->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
			bool drawFlag = false;

			// 分层绘制
			if (m_BdrawLayering)
			{
				ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
				drawFlag = true;
			}

			// 导航线绘制
			bool isY = false;
			int pngIndex = octPath.lastIndexOf(".png");
			if (pngIndex > 0)
			{
				QChar ch = octPath[pngIndex - 1].toLower();
				if (ch == 'y')
				{
					isY = true;
				}
				else if (ch == 'x')
				{
					isY = false;
				}
			}
			if (m_BdrawOffset && drawFlag)
			{
				if (isY)
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y_Top, drawMaxEnfacePath_Y_Top, true);
				}
				else
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X_Top, drawMaxEnfacePath_X_Top);
				}
			}
			else if (m_BdrawOffset && !drawFlag)
			{

				if (isY)
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y_Top, drawMaxEnfacePath_Y_Top, true);
				}
				else
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X_Top, drawMaxEnfacePath_X_Top);
				}	
			}

			// 图注绘制 比例尺 方向角
			QString pngPath = octPath;
			if (!drawFlag && !m_BdrawOffset)
			{
				pngPath = Data.PrintFileName;
			}
			// 先裁剪
			QImage octImage(pngPath);

			// 再绘制
			ImageProcessor::saveFileToPath(octImage, octPath);
			auto item = ExamItemManager::GetInstance()->getExamItemById(recordTop->mode_id);
			double StandardPixelUnit = m_6mmStandardPixelUnit;
			if (QImage(Data.PrintFileName).height() > 2000)
			{
				StandardPixelUnit = m_12mmStandardPixelUnit;
			}
			double rotationD = 0.0;
			if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
			{
				rotationD = 90.0;
			}

			ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeCross.width(), b_ScanSizeCross.height(), rotationD);
			if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
			{
				YListTop.push_back(octPath);
			}
			else if (QFileInfo(Data.PrintFileName).fileName().endsWith("X.png", Qt::CaseInsensitive))
			{
				XListTop.push_back(octPath);
			}
		}


		// 区分X轴和Y轴 - 下排（双眼=左眼，随访=现在）
		QStringList XListBottom, YListBottom;
		for (const Print_CheckedFileData& Data : LeftCheckedList)
		{
			QString octPath = QString("%1%2/%3").arg(recordBottom->original_file_path).arg(QString(PrintFilePath::TEMPORARYFILE_PATH)).arg(QFileInfo(Data.PrintFileName).fileName());
			bool drawFlag = false;

			// 分层绘制
			if (m_BdrawLayering)
			{
				ImageProcessor::drawLayerLinesOnOriginalImage(Data.PrintFileName, octPath, Data.FileIndex, Data.FirstIndex, Data.SecondIndex, Data.CropYValue);
				drawFlag = true;
			}

			// 导航线绘制
			bool isY = false;
			int pngIndex = octPath.lastIndexOf(".png");
			if (pngIndex > 0)
			{
				QChar ch = octPath[pngIndex - 1].toLower();
				if (ch == 'y')
				{
					isY = true;
				}
				else if (ch == 'x')
				{
					isY = false;
				}
			}
			if (m_BdrawOffset && drawFlag)
			{
				if (isY)
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y_Bottom, drawMaxEnfacePath_Y_Bottom, true);
				}
				else
				{
					ImageProcessor::drawNavigationLine(octPath, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X_Bottom, drawMaxEnfacePath_X_Bottom);
				}
			}
			else if (m_BdrawOffset && !drawFlag)
			{
				if (isY)
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_Y_Bottom, drawMaxEnfacePath_Y_Bottom, true);
				}
				else
				{
					ImageProcessor::drawNavigationLine(Data.PrintFileName, octPath, static_cast<int>(Data.OffsetDouble), drawMaxEnfacePath_X_Bottom, drawMaxEnfacePath_X_Bottom);
				}
	
			}

			// 图注绘制 比例尺 方向角
			QString pngPath = octPath;
			if (!drawFlag && !m_BdrawOffset)
			{
				pngPath = Data.PrintFileName;
			}
			// 先裁剪
			QImage octImage(pngPath);

			// 再绘制
			ImageProcessor::saveFileToPath(octImage, octPath);
			auto item = ExamItemManager::GetInstance()->getExamItemById(recordBottom->mode_id);
			double StandardPixelUnit = m_6mmStandardPixelUnit;
			if (QImage(Data.PrintFileName).height() > 2000)
			{
				StandardPixelUnit = m_12mmStandardPixelUnit;
			}
			double rotationD = 0.0;
			if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
			{
				rotationD = 90.0;
			}

			ImageProcessor::drawScaleBarAndReplaceScaled(octPath, item, StandardPixelUnit, b_ScanSizeCross.width(), b_ScanSizeCross.height(), rotationD);
			if (QFileInfo(Data.PrintFileName).fileName().endsWith("Y.png", Qt::CaseInsensitive))
			{
				YListBottom.push_back(octPath);
			}
			else if (QFileInfo(Data.PrintFileName).fileName().endsWith("X.png", Qt::CaseInsensitive))
			{
				XListBottom.push_back(octPath);
			}
		}

		int maxCounts = std::max(std::max(XListTop.count(), XListBottom.count()), std::max(YListTop.count(), YListBottom.count()));
		for (int i = 0; i < maxCounts; ++i)
		{
			// 第一：左上X = 上排（双眼=右眼，随访=上次）
			if (XListTop.size() > i)
			{
				mReportData.octImagePath = XListTop.at(i);
				mReportData.octEnfacePath = drawMaxEnfacePath_X_Top;
			}
			else
			{
				mReportData.octImagePath = "";
				mReportData.octEnfacePath = "";
				mReportData.acquisitionTime = "";
			}

			// 第二：右上Y = 上排（双眼=右眼，随访=上次）
			if (YListTop.size() > i)
			{
				mReportData.octImagePathSecond = YListTop.at(i);
				mReportData.octEnfacePathSecond = drawMaxEnfacePath_Y_Top;
			}
			else
			{
				mReportData.octImagePathSecond = "";
				mReportData.octEnfacePathSecond = "";
				mReportData.acquisitionTimeSecond = "";
			}

			// 第三：左下X = 下排（双眼=左眼，随访=现在）
			if (XListBottom.size() > i)
			{
				mReportData.octImagePathThird = XListBottom.at(i);
				mReportData.octEnfacePathThird = drawMaxEnfacePath_X_Bottom;
			}
			else
			{
				mReportData.octImagePathThird = "";
				mReportData.octEnfacePathThird = "";
				mReportData.acquisitionTimeThird = "";
			}

			// 第四：右下Y = 下排（双眼=左眼，随访=现在）
			if (YListBottom.size() > i)
			{
				mReportData.octImagePathFourth = YListBottom.at(i);
				mReportData.octEnfacePathFourth = drawMaxEnfacePath_Y_Bottom;
			}
			else
			{
				mReportData.octImagePathFourth = "";
				mReportData.octEnfacePathFourth = "";
				mReportData.acquisitionTimeFourth = "";
			}

			ReportPreviewWidget* ImageHtmlWidget = new ReportPreviewWidget(mReportData, getPrintMode(mScanningRange, m_ViewMode, PrintContent_Print::PrintContent_Print_NoTrendChart, ScanningMode_Print::ScanningMode_Print_Cross));
			ui->stackedWidget->addWidget(ImageHtmlWidget);
			m_ShowReportDataList.push_back(mReportData);
		}
		setAllPage();
	}
}

void PrintReportDialog::TemporaryBinocularContrast()
{
	if (m_RightcheckBoxIndex.size() > 0 || m_LeftcheckBoxIndex.size() > 0)
	{
		// 读取图像路径
		QString screenshotDirRight = m_RightRecord.original_file_path + QString(PrintFilePath::B_SCAN_PATH);
		QString screenshotDirLeft = m_LeftRecord.original_file_path + QString(PrintFilePath::B_SCAN_PATH);
		QDir dirRight(screenshotDirRight);
		QDir dirLeft(screenshotDirLeft);
		if (dirRight.exists() || dirLeft.exists())
		{
			// 获取所有图像文件
			QStringList filters;
			filters << "*.png";
			QFileInfoList fileListRight = dirRight.entryInfoList(filters, QDir::Files, QDir::Name);
			QFileInfoList fileListLeft = dirLeft.entryInfoList(filters, QDir::Files, QDir::Name);

			for (const QFileInfo& fileIn : fileListRight)
			{
				int indexNow;
				const QString fileName = fileIn.completeBaseName();
				if (fileName.contains('_'))
				{
					// 有下划线：取第2段（索引从0开始，故为1）
					const QStringList parts = fileName.split('_');
					if (parts.size() >= 2) {
						indexNow = parts.at(1).toInt();  // parts[1] 即 "2" 或 "3"
					}                       // 格式不符合预期
				}
				else 
				{
					// 纯数字：整个基础名尝试转整数
					indexNow = fileName.toInt();             // "0001" → 1
				}
				if (std::find(m_RightcheckBoxIndex.begin(), m_RightcheckBoxIndex.end(), indexNow) != m_RightcheckBoxIndex.end())
				{
					Print_CheckedFileData fileData;
					fileData.FileIndex = indexNow;
					fileData.PrintFileName = fileIn.absoluteFilePath();
					fileData.ImageWidth = QImage(fileIn.absoluteFilePath()).width();
					fileData.ImageHeight = QImage(fileIn.absoluteFilePath()).height();
					fileData.OffsetDouble = 0;
					fileData.FirstIndex = 0;
					fileData.SecondIndex = 0;
					fileData.RotationAngle = 0;
					m_CheckedFileDataList_Right_Last.push_back(fileData);
				}
			}
			for (const QFileInfo& fileIn : fileListLeft)
			{
				int indexNow;
				const QString fileName = fileIn.completeBaseName();
				if (fileName.contains('_'))
				{
					// 有下划线：取第2段（索引从0开始，故为1）
					const QStringList parts = fileName.split('_');
					if (parts.size() >= 2) {
						indexNow = parts.at(1).toInt();  // parts[1] 即 "2" 或 "3"
					}                       // 格式不符合预期
				}
				else
				{
					// 纯数字：整个基础名尝试转整数
					indexNow = fileName.toInt();             // "0001" → 1
				}
				if (std::find(m_LeftcheckBoxIndex.begin(), m_LeftcheckBoxIndex.end(), indexNow) != m_LeftcheckBoxIndex.end())
				{
					Print_CheckedFileData fileData;
					fileData.FileIndex = indexNow;
					fileData.PrintFileName = fileIn.absoluteFilePath();
					fileData.ImageWidth = QImage(fileIn.absoluteFilePath()).width();
					fileData.ImageHeight = QImage(fileIn.absoluteFilePath()).height();
					fileData.OffsetDouble = 0;
					fileData.FirstIndex = 0;
					fileData.SecondIndex = 0;
					fileData.RotationAngle = 0;
					m_CheckedFileDataList_Left_Now.push_back(fileData);
				}
			}
		}
		m_CheckedDataListRight = m_CheckedFileDataList_Right_Last;
		m_CheckedDataListLeft = m_CheckedFileDataList_Left_Now;
	}
}