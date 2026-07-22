#include "OCTInfoWidget.h"
#include "ui_OCTInfoWidget.h"

#include "FtpCustomLoader.h"
#include "ExportFormatDialog.h"

#include <QMenu>
#include <QAction>
#include <QButtonGroup>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QDirIterator>
#include <QStandardItemModel>
#include <QDomDocument>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QFile>
#include <QDir>
#include <QDate>
#include <QDateTime>
#include <QSet>
#include <QPair>
#include <QScreen>
#include <QtConcurrent>
#include <algorithm>

#include <regex>

#include "UpdateRecordDialog.h"
#include "../DBControl/Common.h"
#include "../DBControl/ExamItemManager.h"
#include "../DBControl/ExamRecordManager.h"
#include "../QtCommon/XmlCfgRecord.h"
#include "../QtCommon/Thermodynamic.h"
#include "../ImageProcess/LayerHandle.h"
#include "../CustomQtWidgets/BaseDialog.h" 
#include "../Common/Pubh/CfgPara.h"

#include <curl/curl.h> 
#include <dcmtk/config/osconfig.h>
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <dcmtk/dcmnet/dimse.h>
#include <dcmtk/dcmnet/diutil.h>
#include <dcmtk/dcmnet/scu.h>
#include "../common/AcquirePara.h"
#include "../DBControl/ExamReportManager.h"

OCTInfoWidget::OCTInfoWidget(QWidget* parent)
	: QWidget(parent)
	, ui(new Ui::OCTInfoWidget())
	, p_model(nullptr)
	, p_modelMode(nullptr)
	, p_loader(nullptr)
	, m_IsAscending(true)
	, m_RecordBase(0)
{
	ui->setupUi(this);
	Init();
}

OCTInfoWidget::~OCTInfoWidget()
{
	delete p_loader;  // delete nullptr是安全的，无需额外检查
	delete ui;
}

void OCTInfoWidget::Init()
{
	this->setFocusPolicy(Qt::NoFocus);
	ui->tableView->setFocusPolicy(Qt::NoFocus);
	ui->tableView_2->setFocusPolicy(Qt::NoFocus);
	// 隐藏初始按钮
	ui->Btn_StructDisplay->hide();
	ui->Btn_3DDisplay->hide();
	ui->Btn_CaptureDisplay->hide();
	ui->Btn_OCTADisplay->hide();
	ui->Btn_SectionDisplay->hide();
	ui->Bnt_2AxisDisplay->hide();
	ui->Btn_RetinalThickness->hide();
	ui->Btn_Refresh->hide();

	// 初始化按钮组ID映射
	ui->BtnGroup_Display->setId(ui->Btn_StructDisplay, BUTTON_STRUCT);
	ui->BtnGroup_Display->setId(ui->Btn_3DDisplay, BUTTON_3D);
	ui->BtnGroup_Display->setId(ui->Btn_CaptureDisplay, BUTTON_CAPTURE);
	ui->BtnGroup_Display->setId(ui->Btn_OCTADisplay, BUTTON_OCTA);
	ui->BtnGroup_Display->setId(ui->Btn_SectionDisplay, BUTTON_SECTION);
	ui->BtnGroup_Display->setId(ui->Bnt_2AxisDisplay, BUTTON_2AXIS);
	ui->BtnGroup_Display->setId(ui->Btn_RetinalThickness, BUTTON_RetinalT);

	// 创建FTP加载器
	p_loader = new FtpCustomLoader;

	// 设置表格视图
	setupTableView();
	setupTableView2();

	// 连接信号槽
	connect(ui->Btn_Refresh, &QPushButton::clicked, this, &OCTInfoWidget::slotBtnRefreshClicked);
	//connect(ui->Btn_RetinalThickness, &QPushButton::clicked, this, &OCTInfoWidget::slotBtnRetinalThicknessClicked);
	connect(ui->BtnGroup_Display, &QButtonGroup::idToggled, this, &OCTInfoWidget::slotBtnGroupToggled);
	connect(ui->tableView->horizontalHeader(), &QHeaderView::sectionClicked, this, &OCTInfoWidget::slotHeaderClicked);

	// 连接表格1点击信号（日期列表）
	connect(ui->tableView, &QTableView::clicked, [this](const QModelIndex& index) {
		slotBtnDateTextClicked(index.row(), true);
		});
	// 连接表格2点击信号（模式列表）
	connect(ui->tableView_2, &QTableView::doubleClicked, [this](const QModelIndex& index) {
		if (!index.isValid()) return;
		// 点击同一行不重复触发
		if (m_RowIndex.isValid() && m_RowIndex.row() == index.row()) return;
		m_pendingClickRow = index.row();
		processPendingTableView2Click();
		});
}

void OCTInfoWidget::setupTableView()
{
	p_model = new QStandardItemModel(this);
	m_DateStrlist << "扫描日期(正序)";
	p_model->setHorizontalHeaderLabels(m_DateStrlist);
	ui->tableView->setModel(p_model);

	// 隐藏垂直表头
	ui->tableView->verticalHeader()->hide();
	// 水平表头自适应列宽
	ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	// 设置选择行为为整行选择
	ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
	// 禁用双击编辑（保留单击选择）
	ui->tableView->setEditTriggers(QAbstractItemView::EditTriggers(
		ui->tableView->editTriggers() & ~QAbstractItemView::DoubleClicked
	));
	// 超出范围时显示滚动条
	ui->tableView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
}

void OCTInfoWidget::setupTableView2()
{
	p_modelMode = new QStandardItemModel(this);
	m_ModeStrlist << "序号" << "眼别" << "模式" << "时间";
	p_modelMode->setHorizontalHeaderLabels(m_ModeStrlist);
	ui->tableView_2->setModel(p_modelMode);

	// 水平表头根据内容调整列宽
	ui->tableView_2->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
	// 最后一列自动拉伸
	ui->tableView_2->horizontalHeader()->setStretchLastSection(true);
	// 隐藏垂直表头
	ui->tableView_2->verticalHeader()->hide();
	// 超出范围时显示滚动条
	ui->tableView_2->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	// 设置选择行为为整行选择
	ui->tableView_2->setSelectionBehavior(QAbstractItemView::SelectRows);
	// 禁用双击编辑
	ui->tableView_2->setEditTriggers(QAbstractItemView::EditTriggers(
		ui->tableView_2->editTriggers() & ~QAbstractItemView::DoubleClicked
	));
	// 启用自定义上下文菜单
	ui->tableView_2->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui->tableView_2, &QTableView::customContextMenuRequested,
		this, &OCTInfoWidget::slotShowContextMenu);
}

void OCTInfoWidget::handleTableView2Clicked(const QModelIndex& index)
{
	int clickedRow = index.row();
	// 点击同一行直接忽略，避免无意义刷新
	if (m_RowIndex.isValid() && m_RowIndex.row() == index.row())
		return;
	m_RowIndex = index;  // 保存当前选中行索引

	// 验证行索引有效性
	if (m_RecordList.isEmpty() || clickedRow >= m_RecordList.size())
	{
		qWarning() << "无效的行索引或记录列表为空：" << clickedRow
			<< "，列表大小：" << m_RecordList.size();
		return;
	}

	const ExamRecord& record = m_RecordList[clickedRow];
	if (!record.original_file_path.isEmpty())
	{
		QString screenshotDir = record.original_file_path + "/calibratScreenshot3D";
		QDir dir(screenshotDir);
		if (dir.exists())
		{
			// 只删除 .tiff 和 .png，保留 .jpg（3D截图）
			QStringList filters;
			filters << "*.tiff" << "*.png" << "*.jpg";
			QFileInfoList files = dir.entryInfoList(filters, QDir::Files);
			for (const QFileInfo& fileInfo : files)
			{
				if (QFile::remove(fileInfo.absoluteFilePath()))
				{
					qDebug() << "Deleted screenshot file on record switch:" << fileInfo.absoluteFilePath();
				}
				else
				{
					qWarning() << "Failed to delete screenshot file:" << fileInfo.absoluteFilePath();
				}
			}
		}
		QString jsonFilePath = record.original_file_path + "/calibratScreenshot3D/tempInfo.json";
		if (QFile::exists(jsonFilePath))
		{
			if (QFile::remove(jsonFilePath))
				qDebug() << "Removed tempInfo.json:" << jsonFilePath;
			else
				qWarning() << "Failed to remove tempInfo.json:" << jsonFilePath;
		}
	}

	// 安全获取模型项（防止空指针）
	if (!isValidModelIndex(clickedRow, 2, p_modelMode) ||
		!isValidModelIndex(clickedRow, 3, p_modelMode) ||
		!isValidModelIndex(clickedRow, 1, p_modelMode))
	{
		qWarning() << "无效的模型索引：" << clickedRow;
		return;
	}

	// 获取扫描模式、时间、眼别信息
	auto scanMode = p_modelMode->item(clickedRow, 2)->text();
	auto dateTime = p_modelMode->item(clickedRow, 3)->text();
	auto eyeTypeText = p_modelMode->item(clickedRow, 1)->text();

	// 获取检查项目信息
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << record.mode_id;
		return;
	}
	m_ExamItem = *itemPtr;

	// 转换眼别文本为类型，并触发扫描模式显示
	int eyeType = getEyeTypeFromText(eyeTypeText);
	slotScanModelShowClicked(scanMode, dateTime, eyeType, record.exam_id,
		record.record_id, m_ExamItem.mode, m_ExamItem.bscan_repeat);
}

bool OCTInfoWidget::isValidModelIndex(int row, int col, QStandardItemModel* model)
{
	// 检查模型指针和索引范围
	if (!model || row < 0 || row >= model->rowCount() || col < 0 || col >= model->columnCount())
		return false;

	// 检查项是否存在
	QStandardItem* item = model->item(row, col);
	return item != nullptr;
}

int OCTInfoWidget::getEyeTypeFromText(const QString& eyeText)
{
	QString leftEye = QString::fromUtf8("左眼");
	QString rightEye = QString::fromUtf8("右眼");

	if (PriCompareString(eyeText, leftEye))
		return 0;
	else if (PriCompareString(eyeText, rightEye))
		return 1;
	return -1;
}

QString OCTInfoWidget::getEyeTextFromType(int eyeType)
{
	return (eyeType == 0) ? QString::fromUtf8("左眼") : QString::fromUtf8("右眼");
}

void OCTInfoWidget::resetDisplayButtons()
{
	setDisplayButtonsExclusive(false);  // 临时取消互斥，允许全部取消选中
	for (auto button : ui->BtnGroup_Display->buttons())
		button->setChecked(false);
	setDisplayButtonsExclusive(true);  // 恢复互斥状态
}

void OCTInfoWidget::setDisplayButtonsExclusive(bool exclusive)
{
	ui->BtnGroup_Display->setExclusive(exclusive);
}

void OCTInfoWidget::SetPatientInfo(const ExamReport& report, const ExamRecord& record)
{
	m_ExamReport = report;
	m_ExamRecord = record;

	auto date = report.date;
	// 格式化目标日期字符串（包含exam_id）
	QString targetDateStr = QString::fromUtf8("%1年%2月%3日 [%4]")
		.arg(date.year())
		.arg(date.month())
		.arg(date.day())
		.arg(report.exam_id);

	// 在日期列表中查找匹配的行（通过exam_id匹配，因为可能有相同日期）
	for (int row = 0; row < p_model->rowCount(); row++)
	{
		QStandardItem* item = p_model->item(row, 0);
		if (!item)
			continue;

		// 检查日期和exam_id是否匹配
		if (item->text() == targetDateStr)
		{
			// 如果已有选中项，不重复触发
			bool hasSelection = ui->tableView->selectionModel()->hasSelection();
			if (hasSelection)
				return;

			// 选中匹配的行并触发点击事件
			QModelIndex Index = ui->tableView->model()->index(row, 0);
			ui->tableView->setCurrentIndex(Index);
			slotBtnDateTextClicked(Index.row(), true);
			return;
		}
	}
}

void OCTInfoWidget::SetHeadBtnGroupCheckedId(int id)
{
	m_HeadCheckedID = id;
}

void OCTInfoWidget::SetCaseMode(int recordBase)
{
	m_RecordBase = recordBase;
}

void OCTInfoWidget::ResetFollowUpState()
{
	m_FollowUpFirstClick = true;
	m_FollowUpLocked = false;
}

void OCTInfoWidget::LockFollowUpSelection()
{
	m_FollowUpLocked = true;
}

void OCTInfoWidget::InitScanDate(QList<ExamReport> listExamReport)
{
	// 隐藏所有显示按钮
	ui->Btn_StructDisplay->hide();
	ui->Btn_3DDisplay->hide();
	ui->Btn_CaptureDisplay->hide();
	ui->Btn_OCTADisplay->hide();
	ui->Btn_RetinalThickness->hide();
	m_ListReport = listExamReport;

	// 默认为正序排序
	m_IsAscending = true;
	m_DateStrlist.clear();
	m_DateStrlist << "扫描日期(正序)";

	// 清空模型数据
	p_model->clear();
	p_model->setHorizontalHeaderLabels(m_DateStrlist);
	p_modelMode->clear();
	p_modelMode->setHorizontalHeaderLabels(m_ModeStrlist);

	// 清空映射关系
	m_RowToReportMap.clear();

	// 重置按钮状态
	resetDisplayButtons();

	if (m_ListReport.isEmpty())
		return;

	// 两种模式都展示ExamReport.date，每行对应一个ExamReport
	// 在日期后显示exam_id以便区分
	for (int i = 0; i < listExamReport.size(); i++)
	{
		QDate reportDate = listExamReport[i].date;
		if (!reportDate.isValid()) {
			continue;
		}

		// 格式化日期字符串，添加exam_id标识
		QString dateStr = QString::fromUtf8("%1年%2月%3日 [%4]")
			.arg(reportDate.year())
			.arg(reportDate.month())
			.arg(reportDate.day())
			.arg(listExamReport[i].exam_id);

		// 添加到tableView
		QStandardItem* item = new QStandardItem(dateStr);
		item->setTextAlignment(Qt::AlignCenter);
		p_model->setItem(i, 0, item);

		// 建立行索引到ExamReport的映射
		m_RowToReportMap[i] = listExamReport[i];
	}
	// 如果有数据，默认选中最后一行（最新的日期）并触发点击
	/*if (p_model->rowCount() > 0)
	{
		int lastRow = p_model->rowCount() - 1;
		QModelIndex lastIndex = p_model->index(lastRow, 0);
		ui->tableView->setCurrentIndex(lastIndex);
		ui->tableView->selectRow(lastRow);
		ui->tableView->scrollTo(lastIndex, QAbstractItemView::EnsureVisible);
		slotBtnDateTextClicked(lastRow, true);
	}*/
}

bool OCTInfoWidget::PriCompareString(const QString& s1, const QString& s2)
{
	if (s1.normalized(QString::NormalizationForm_D, QChar::Unicode_Unassigned).contains(s2.normalized(QString::NormalizationForm_D, QChar::Unicode_Unassigned)))
		return true;
	else
		return false;
}

int OCTInfoWidget::CurrentIsDenois(ExamRecord record)
{
	// 获取基础路径
	QString basePath = record.original_file_path;

	QDir originalDir(basePath + "/original");
	QDir calibrat3DDir(basePath + "/calibrat3D");
	QDir denoisedDir(basePath + "/denoising");

	// 获取检查项目信息
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << record.mode_id;
		return 0;
	}
	ExamItem itemImage = *itemPtr;

	// OCTA模式（3D且bscan_repeat != 1）
	if (itemImage.mode == "3D" && itemImage.bscan_repeat == 3)
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取各目录下的TIFF文件数量
			int calibrat3DCount = calibrat3DDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4（说明去噪完成）
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3;  // 使用去噪目录
			}
			// 检查校准3D目录
			if (originalDir.exists() && calibrat3DDir.exists())
			{
				if (originalCount == calibrat3DCount && calibrat3DCount != 0)
				{
					return 2;  // 使用校准3D目录
				}
			}
			return 0;  // 使用原始目录
		}
	}
	// 非OCTA模式（3D且bscan_repeat == 1，或非3D模式）
	else if ((itemImage.mode == "3D" && itemImage.bscan_repeat == 1) || itemImage.mode != "3D" || itemImage.name.contains(tr("栅格")))
	{
		if (originalDir.exists() && denoisedDir.exists())
		{
			// 获取各目录下的TIFF文件数量
			int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
			int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

			// 比较文件数量差是否小于4
			if (qAbs(originalCount - denoisedCount) < 4 && denoisedCount != 0)
			{
				return 3;  // 使用去噪目录
			}
		}

		return 0;  // 使用原始目录
	}
	else
	{
		return 0;  // 默认使用原始目录
	}
}

QString OCTInfoWidget::SelectImagePath(ExamRecord record)
{
	QString basePath = "";
	int denoisType = CurrentIsDenois(record);
	if (denoisType == 0)
	{
		basePath = "/original";
	}
	else if (denoisType == 1)
	{
		basePath = "/calibratDenoised3D";
	}
	else if (denoisType == 2)
	{
		basePath = "/calibrat3D";
	}
	else if (denoisType == 3)
	{
		basePath = "/denoising";
	}
	return basePath;
}

void OCTInfoWidget::ConvertTiffToDicom(const QString& tiffpath, const QString& dicomPath)
{
	// 1. 读取TIFF图片
	QImage image(tiffpath);
	if (image.isNull())
	{
		return;
	}

	// 2. 转换为灰度图像（DICOM通常使用灰度）
	QImage grayImage = image.convertToFormat(QImage::Format_Grayscale8);

	// 3. 创建DICOM文件格式对象
	DcmFileFormat fileformat;
	DcmDataset* dataset = fileformat.getDataset();

	char uid[100];

	// 4. 设置必要的DICOM标签（基本信息）
	dataset->putAndInsertString(DCM_SOPClassUID, UID_OphthalmicTomographyImageStorage);
	dataset->putAndInsertString(DCM_SOPInstanceUID, dcmGenerateUniqueIdentifier(uid, SITE_INSTANCE_UID_ROOT));
	dataset->putAndInsertString(DCM_PatientName, "pbo");
	dataset->putAndInsertUint16(DCM_Rows, grayImage.height());
	dataset->putAndInsertUint16(DCM_Columns, grayImage.width());
	dataset->putAndInsertUint16(DCM_BitsAllocated, 8);
	dataset->putAndInsertUint16(DCM_BitsStored, 8);
	dataset->putAndInsertUint16(DCM_HighBit, 7);
	dataset->putAndInsertUint16(DCM_PixelRepresentation, 0);
	dataset->putAndInsertString(DCM_PhotometricInterpretation, "MONOCHROME2");
	dataset->putAndInsertUint16(DCM_SamplesPerPixel, 1);
	dataset->putAndInsertString(DCM_StudyDate, "20250526");
	dataset->putAndInsertString(DCM_PatientID, "20250526");
	dataset->putAndInsertString(DCM_StudyInstanceUID, "20250526");
	dataset->putAndInsertString(DCM_SeriesInstanceUID, "20250526");

	// 5. 添加像素数据
	Uint8* pixelData = new Uint8[grayImage.width() * grayImage.height()];
	for (int y = 0; y < grayImage.height(); ++y) {
		memcpy(pixelData + y * grayImage.width(),
			grayImage.scanLine(y),
			grayImage.width());
	}

	dataset->putAndInsertUint8Array(DCM_PixelData, pixelData, grayImage.width() * grayImage.height());
	delete[] pixelData;

	// 6. 保存DICOM文件
	OFCondition status = fileformat.saveFile(dicomPath.toLocal8Bit().data(), EXS_LittleEndianExplicit);
	if (status.bad())
		return;
}

void OCTInfoWidget::UploadToOrthanc(const QString& orthancUrl, const QString& dicomFilePath)
{
	std::string username = "PC";
	std::string password = "pbo";
	std::string auth = username + ":" + password;

	CURL* curl;
	CURLcode res;
	std::string readBuffer;

	curl_global_init(CURL_GLOBAL_DEFAULT);
	curl = curl_easy_init();

	if (curl) {
		// 设置 Orthanc 的 /instances 接口用于上传 DICOM
		std::string url = orthancUrl.toStdString() + "/instances";

		// 设置 POST 请求
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_HTTPAUTH, CURLAUTH_BASIC);  // 启用 Basic Auth
		curl_easy_setopt(curl, CURLOPT_USERPWD, auth.c_str());     // 设置用户名密码
		curl_easy_setopt(curl, CURLOPT_POST, 1L);

		// 设置 DICOM 文件作为表单数据上传
		curl_mime* mime;
		curl_mimepart* part;
		mime = curl_mime_init(curl);
		part = curl_mime_addpart(mime);
		curl_mime_name(part, "file");
		curl_mime_filedata(part, dicomFilePath.toStdString().c_str());
		curl_easy_setopt(curl, CURLOPT_MIMEPOST, mime);

		// 设置接收响应数据的回调
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

		// 执行请求
		res = curl_easy_perform(curl);

		// 检查结果
		if (res != CURLE_OK) {
			std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
		}
		else {
			long http_code = 0;
			curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

			if (http_code == 200) {
				std::cout << "DICOM file uploaded successfully!" << std::endl;
				std::cout << "Orthanc response: " << readBuffer << std::endl;
			}
			else {
				std::cerr << "Upload failed! HTTP Status: " << http_code << std::endl;
				std::cerr << "Response: " << readBuffer << std::endl;
			}
		}

		// 清理资源
		curl_mime_free(mime);
		curl_easy_cleanup(curl);
	}

	curl_global_cleanup();
}

void OCTInfoWidget::writeOperationLog(const QString& filePath, const QString& operation,int recordId, const QString& details)
{
	QString logFilePath = filePath + "/operation_log.txt";
	QFile file(logFilePath);

	// 以追加方式打开，不存在则创建
	if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
		qWarning() << "Failed to open operation log file:" << logFilePath;
		return;
	}

	QTextStream stream(&file);

	QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
	QString userName = QString::fromStdString(CfgPara::GetInstance()->m_lastUserName);

	stream << "[" << timestamp << "] 用户: " << userName << "\n";
	stream << "操作: " << operation << "\n";
	stream << "记录ID: " << recordId << "\n";
	if (!details.isEmpty()) {
		stream << "详情: " << details << "\n";
	}
	stream << "----------------------------------------\n";

	file.close();
}

void OCTInfoWidget::HideBtnGroupDisplay()
{
	for (auto button : ui->BtnGroup_Display->buttons())
	{
		button->setVisible(false);
	}
}

void OCTInfoWidget::updateCalcPicUI(int state)
{
	const ExamReport* rpt = ExamReportManager::GetInstance()->getReportById(AcquirePara::GetInstance()->currentExamId);
	QString name;
	if (rpt)
	{
		name = rpt->patient_name;
	}

	if (state == 1)
	{
		QString str = QString("%1图像%2生成中...").arg(name).arg(AcquirePara::GetInstance()->sampleIndex);
		ui->tooltipLabel->setText(str);
	}
	else if (state == 2)
	{
		QString str = QString("%1图像%2生成失败.").arg(name).arg(AcquirePara::GetInstance()->sampleIndex);
		ui->tooltipLabel->setText(str);
	}
}

void OCTInfoWidget::updateExamUI(int curExamId)
{
	const ExamReport* rpt = ExamReportManager::GetInstance()->getReportById(AcquirePara::GetInstance()->currentExamId);
	QString name;
	if (rpt)
	{
		name = rpt->patient_name;
	}

	QString str = QString("%1图像%2生成成功.").arg(name).arg(AcquirePara::GetInstance()->sampleIndex);
	ui->tooltipLabel->setText(str);
	QModelIndex curIndex = ui->tableView->currentIndex();
	if (curIndex.isValid())
	{
		ui->tableView->clicked(curIndex);
	}
}

void OCTInfoWidget::slotBtnGroupToggled(int id, bool isChecked)
{
	if (!isChecked)
		return;

	// 如果是正常模式，发送重置信号
	if (m_HeadCheckedID == HEAD_MODE_NORMAL)
	{
		emit signalResetScanModelInfo(m_ExamId, m_InfoId);
	}

	// 发送显示按钮切换信号
	emit signalDisplayBtnToggled(id, isChecked, m_ExamRecord.original_file_path);

	// 如果文件路径为空，重置按钮状态
	if (m_ExamRecord.original_file_path.isEmpty())
	{
		resetDisplayButtons();
	}
}

void OCTInfoWidget::slotBtnDateTextClicked(int id, bool isChecked)
{
	if (!isChecked)
		return;

	// 重置显示按钮状态
	resetDisplayButtons();
	for (auto button : ui->BtnGroup_Display->buttons())
		button->setEnabled(true);

	// 清空模式表格
	p_modelMode->clear();
	p_modelMode->setHorizontalHeaderLabels(m_ModeStrlist);
	m_RowIndex = QModelIndex();

	// 切换日期后，重置随访点击状态，允许重新选"以前"
	m_FollowUpFirstClick = true;

	// 验证行索引有效性
	if (id < 0 || id >= p_model->rowCount())
		return;

	if (!m_RowToReportMap.contains(id))
	{
		qWarning() << "无效的行索引，找不到对应的ExamReport：" << id;
		return;
	}
	m_curDateTextId = id;
	ExamReport selectedReport = m_RowToReportMap[id];
	m_ExamReport = selectedReport;

	QList<ExamRecord> listInfo = ExamRecordManager::GetInstance()->getRecordsByExamId(selectedReport.exam_id);
	m_RecordList = listInfo;

	// 如果没有记录，则禁用所有按钮
	if (listInfo.isEmpty())
	{
		m_ExamRecord.original_file_path = "";
		for (auto Btn : ui->BtnGroup_Display->buttons())
			Btn->setEnabled(false);
		return;
	}

	// 填充模式表格
	fillModeTable(listInfo);

	// 尝试选中匹配的记录
	findAndSelectRecord(m_ExamRecord);
}

void OCTInfoWidget::fillModeTable(const QList<ExamRecord>& records)
{
	for (int i = 0; i < records.size(); i++)
	{
		const auto& info = records[i];

		// 序号列
		QStandardItem* itemIndex = new QStandardItem(QString::number(info.record_index));
		itemIndex->setTextAlignment(Qt::AlignCenter);
		p_modelMode->setItem(i, 0, itemIndex);

		// 眼别列
		QStandardItem* itemEye = new QStandardItem(getEyeTextFromType(info.eye_type));
		itemEye->setTextAlignment(Qt::AlignCenter);
		p_modelMode->setItem(i, 1, itemEye);

		// 模式列
		QStandardItem* itemMode = new QStandardItem(
			ExamItemManager::GetInstance()->getNameById(info.mode_id));
		itemMode->setTextAlignment(Qt::AlignCenter);
		p_modelMode->setItem(i, 2, itemMode);

		// 时间列
		QStandardItem* itemTime = new QStandardItem(info.exam_time.toString("HH:mm"));
		itemTime->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
		p_modelMode->setItem(i, 3, itemTime);
	}
}

bool OCTInfoWidget::findAndSelectRecord(const ExamRecord& record)
{
	// 遍历记录列表查找匹配的记录
	for (int i = 0; i < m_RecordList.size(); i++)
	{
		if (m_RecordList[i].record_id == record.record_id)
		{
			// 获取记录的匹配信息
			auto modeID = ExamItemManager::GetInstance()->getNameById(record.mode_id);
			auto time = record.exam_time.toString();
			auto eyeType = record.eye_type;

			// 在模式表格中查找匹配的行
			for (int row = 0; row < p_modelMode->rowCount(); row++)
			{
				// 验证索引有效性
				if (!isValidModelIndex(row, 1, p_modelMode) ||
					!isValidModelIndex(row, 2, p_modelMode) ||
					!isValidModelIndex(row, 3, p_modelMode))
					continue;

				// 获取表格中的信息
				auto text1 = p_modelMode->item(row, 2)->text();  // 模式
				auto text2 = p_modelMode->item(row, 3)->text();  // 时间
				int text3 = getEyeTypeFromText(p_modelMode->item(row, 1)->text());  // 眼别

				// 如果匹配，选中该行
				if (modeID == text1 && time == text2 && eyeType == text3)
				{
					QModelIndex Index = ui->tableView_2->model()->index(row, 0);
					ui->tableView_2->clicked(Index);
					ui->tableView_2->setCurrentIndex(Index);
					return true;
				}
			}
		}
	}
	return false;
}

bool OCTInfoWidget::hasSnapImages(const ExamRecord& record)
{
	QString snapPath = record.original_file_path + "/snap";
	QDirIterator snapIt(snapPath, QStringList() << "*.tiff" << "*.jpg", QDir::Files);
	return snapIt.hasNext();
}

ExamRecord* OCTInfoWidget::findRecordById(int examId, int recordId)
{
	for (auto& record : m_RecordList)
	{
		if (record.exam_id == examId && record.record_id == recordId)
			return &record;
	}
	return nullptr;
}

void OCTInfoWidget::updateButtonVisibility(const QString& mode, int bscanRepeat, bool hasSnap, const QString& ScanMode)
{
	// 先隐藏所有按钮
	ui->BtnGroup_Display->button(BUTTON_STRUCT)->setVisible(false);
	ui->BtnGroup_Display->button(BUTTON_3D)->setVisible(false);
	ui->BtnGroup_Display->button(BUTTON_CAPTURE)->setVisible(false);
	ui->BtnGroup_Display->button(BUTTON_OCTA)->setVisible(false);
	ui->BtnGroup_Display->button(BUTTON_SECTION)->setVisible(false);
	ui->BtnGroup_Display->button(BUTTON_2AXIS)->setVisible(false);
	ui->BtnGroup_Display->button(BUTTON_RetinalT)->setVisible(false);

	// 如果有抓拍图片，只显示抓拍按钮
	if (hasSnap)
	{
		ui->BtnGroup_Display->button(BUTTON_CAPTURE)->setVisible(true);
		//return;
	}

	// 根据扫描模式显示相应按钮
	if (mode != "3D" && mode != "cross")
	{
		// 非3D模式：只显示结构显示按钮
		ui->BtnGroup_Display->button(BUTTON_STRUCT)->setVisible(true);
	}
	else if (mode == "cross")
	{
		ui->BtnGroup_Display->button(BUTTON_SECTION)->setVisible(true);
		ui->BtnGroup_Display->button(BUTTON_2AXIS)->setVisible(true);

	}
	else if (mode == "3D" && bscanRepeat == 1)
	{
		// 非OCTA模式（3D且bscan_repeat == 1）：显示结构和3D按钮
		ui->BtnGroup_Display->button(BUTTON_STRUCT)->setVisible(true);
		ui->BtnGroup_Display->button(BUTTON_3D)->setVisible(true);
	}
	else if (mode == "3D" && bscanRepeat !=1)
	{
		// OCTA模式（3D且bscan_repeat != 1）：显示结构、3D和OCTA按钮
		ui->BtnGroup_Display->button(BUTTON_STRUCT)->setVisible(true);		
		if (bscanRepeat == 3) {
			ui->BtnGroup_Display->button(BUTTON_OCTA)->setVisible(true);
			ui->BtnGroup_Display->button(BUTTON_3D)->setVisible(true);
		}		
	}

	if (ScanMode.contains(tr("黄斑OCTA")) || ScanMode.contains(tr("3D黄斑"))) {
		ui->BtnGroup_Display->button(BUTTON_RetinalT)->setVisible(true);
	}
}

int OCTInfoWidget::determineDefaultButton(const QString& mode, int bscanRepeat, bool hasSnap)
{
	if (hasSnap)
		return BUTTON_CAPTURE;  // 有抓拍图片，默认选中抓拍按钮
	else if (mode == "3D" && bscanRepeat == 1)
		return BUTTON_STRUCT;  // 非OCTA模式，默认选中结构按钮
	else if (mode == "3D" && bscanRepeat == 3)
		return BUTTON_OCTA;  // OCTA模式，默认选中OCTA按钮
	else if (mode == "cross")
		return BUTTON_SECTION;//十字模式默认切片显示
	return BUTTON_STRUCT;  // 默认选中结构按钮
}

void OCTInfoWidget::selectDefaultButton(int buttonId, ExamRecord* record)
{
	QAbstractButton* button = ui->BtnGroup_Display->button(buttonId);
	if (button && button->isVisible())
	{
		// 临时阻塞信号，避免触发不必要的槽函数
		ui->BtnGroup_Display->blockSignals(true);
		button->setChecked(true);
		ui->BtnGroup_Display->blockSignals(false);

		// 如果是正常模式，发送重置信号
		if (m_HeadCheckedID == HEAD_MODE_NORMAL)
		{
			emit signalResetScanModelInfo(m_ExamId, m_InfoId);
		}
		// 发送显示按钮切换信号
		emit signalDisplayBtnToggled(buttonId, true,
			record ? record->original_file_path : QString());
	}
}

void OCTInfoWidget::slotScanModelShowClicked(const QString& ScanMode, const QString& Date,
	const int& EyeInfo, const int& examId, const int& infoId, const QString& mode,
	const int& bscan_repeat)
{
	if (m_HeadCheckedID == HEAD_MODE_NORMAL)
	{
		// 正常模式
		m_ExamId = examId;
		m_InfoId = infoId;
		HideBtnGroupDisplay();

		resetDisplayButtons();

		// 查找当前记录
		ExamRecord* currentRecord = findRecordById(examId, infoId);
		if (currentRecord)
			m_ExamRecord = *currentRecord;

		// 检查是否有抓拍图片
		bool hasSnap = currentRecord ? hasSnapImages(*currentRecord) : false;

		// 更新按钮可见性
		updateButtonVisibility(mode, bscan_repeat, hasSnap, ScanMode);

		// 确定并选中默认按钮
		int defaultButtonId = determineDefaultButton(mode, bscan_repeat, hasSnap);
		selectDefaultButton(defaultButtonId, currentRecord);
	}
	else if (m_HeadCheckedID == HEAD_MODE_FOLLOWUP)
	{
		// 如果随访已锁定（以前和现在都已成功设置），点击新的记录直接忽略
		if (m_FollowUpLocked) {
			return;
		}

		// 查找当前记录
		ExamRecord* currentRecord = findRecordById(examId, infoId);
		if (currentRecord)
			m_ExamRecord = *currentRecord;
		if (m_FollowUpFirstClick) {
			m_FollowUpFirstClick = false;
			emit signalFollowUpRecordSelected(true, m_ExamRecord);   // true = 以前
		}
		else {
			emit signalFollowUpRecordSelected(false, m_ExamRecord);  // false = 现在
		}
		// 随访模式：隐藏3D、抓拍和OCTA按钮
		ui->BtnGroup_Display->button(BUTTON_3D)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_CAPTURE)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_OCTA)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_2AXIS)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_RetinalT)->setVisible(false);
	}
	else if (m_HeadCheckedID == HEAD_MODE_BOTH_EYES)
	{
		// 双眼模式：隐藏3D、抓拍和OCTA按钮，发送双击信号
		ui->BtnGroup_Display->button(BUTTON_3D)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_CAPTURE)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_OCTA)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_2AXIS)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_RetinalT)->setVisible(false);
		emit signalResetScanModelInfo(examId, infoId);
		emit signalDoubleScanModelClicked(ScanMode, Date, EyeInfo);
	}
}


void OCTInfoWidget::slotBtnRetinalThicknessClicked()
{
	std::vector<cv::Mat> data;
	QString layerSegPath = m_ExamRecord.original_file_path + "/LayerSeg/layerseg.bin";
	if (!LayerHandle::GetLayerSegData(layerSegPath.toStdString(), data)) {
		return;
	}
	QImage img;
	Thermodynamic::GetInstance()->initJetColor();
	Thermodynamic::GetInstance()->drawThicknessMapByAll(data, 0, 5, img);
	QString imgPath = m_ExamRecord.original_file_path + "/LayerSeg/layerThickness.png";
	bool ok = img.save(imgPath);

}

void OCTInfoWidget::slotBtnRefreshClicked()
{
	// 如果是正常模式，发送重置信号
	if (m_HeadCheckedID == HEAD_MODE_NORMAL)
	{
		emit signalResetScanModelInfo(m_ExamId, m_InfoId);
	}

	// 发送显示按钮切换信号（使用当前选中的按钮ID）
	emit signalDisplayBtnToggled(ui->BtnGroup_Display->checkedId(), true,
		m_ExamRecord.original_file_path);

	// 如果文件路径为空，重置按钮状态
	if (m_ExamRecord.original_file_path.isEmpty())
	{
		resetDisplayButtons();
	}
}

void OCTInfoWidget::HideBtnRandom3D(int id)
{
	if (id != HEAD_MODE_NORMAL)
	{
		// 非正常模式，隐藏3D、抓拍和OCTA按钮
		ui->BtnGroup_Display->button(BUTTON_3D)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_CAPTURE)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_OCTA)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_2AXIS)->setVisible(false);
		ui->BtnGroup_Display->button(BUTTON_RetinalT)->setVisible(false);
	}
	else
	{
		// 正常模式，恢复之前选中的行
		if (m_RowIndex.isValid() &&
			m_RowIndex.row() < p_modelMode->rowCount() &&
			isValidModelIndex(m_RowIndex.row(), 0, p_modelMode))
		{
			ui->tableView_2->clicked(m_RowIndex);
			ui->tableView_2->setCurrentIndex(m_RowIndex);
		}
	}
}

bool OCTInfoWidget::SelectDateRowAndLoadData(const QDate& targetDate, int examId)
{
	QString targetDateStr = targetDate.toString("yyyy年MM月dd日");

	for (int row = 0; row < p_model->rowCount(); row++)
	{
		QStandardItem* item = p_model->item(row, 0);
		if (!item) continue;

		QString itemDateStr = item->text();
		QString itemDatePart = itemDateStr;
		int itemExamId = -1;

		// 解析exam_id
		if (itemDateStr.contains(" ["))
		{
			int index = itemDateStr.indexOf(" [");
			itemDatePart = itemDateStr.left(index);
			QString examIdStr = itemDateStr.mid(index + 2);
			examIdStr = examIdStr.left(examIdStr.length() - 1); // 移除 "]"
			itemExamId = examIdStr.toInt();
		}

		// 如果提供了examId，优先匹配examId
		if (examId > 0 && itemExamId == examId)
		{
			slotBtnDateTextClicked(row, true);
			return true;
		}
		// 否则只匹配日期（兼容旧逻辑）
		else if (examId <= 0 && itemDatePart == targetDateStr)
		{
			slotBtnDateTextClicked(row, true);
			return true;
		}
	}
	return false;
}

bool OCTInfoWidget::SelectTableView2RowForRecord(const ExamRecord& record)
{
	// 验证数据有效性
	if (p_modelMode->rowCount() == 0 || m_RecordList.isEmpty())
		return false;

	// 遍历记录列表查找匹配的记录
	for (int row = 0; row < m_RecordList.size(); row++)
	{
		if (m_RecordList[row].record_id == record.record_id)
		{
			// 获取记录的匹配信息
			auto modeID = ExamItemManager::GetInstance()->getNameById(record.mode_id);
			auto time = record.exam_time.toString("HH:mm");
			auto eyeType = record.eye_type;

			// 在模式表格中查找匹配的行
			for (int modelRow = 0; modelRow < p_modelMode->rowCount(); modelRow++)
			{
				// 验证索引有效性
				if (!isValidModelIndex(modelRow, 1, p_modelMode) ||
					!isValidModelIndex(modelRow, 2, p_modelMode) ||
					!isValidModelIndex(modelRow, 3, p_modelMode))
					continue;

				// 获取表格中的信息
				auto text1 = p_modelMode->item(modelRow, 2)->text();  // 扫描模式
				auto text2 = p_modelMode->item(modelRow, 3)->text();  // 时间
				int text3 = getEyeTypeFromText(p_modelMode->item(modelRow, 1)->text());  // 眼别

				// 如果匹配，选中该行并触发点击
				if (modeID == text1 && time == text2 && eyeType == text3)
				{
					QModelIndex Index = ui->tableView_2->model()->index(modelRow, 0);
					ui->tableView_2->selectRow(modelRow);
					ui->tableView_2->setCurrentIndex(Index);
					ui->tableView_2->scrollTo(Index, QAbstractItemView::EnsureVisible);
					ui->tableView_2->clicked(Index);
					return true;
				}
			}
		}
	}
	return false;
}

void OCTInfoWidget::slotShowContextMenu(const QPoint& pos)
{
	// 获取点击位置对应的索引
	QModelIndex index = ui->tableView_2->indexAt(pos);
	if (!index.isValid())
		return;

	// 创建上下文菜单
	QMenu menu(this);
	menu.setStyleSheet(R"(
        QMenu {
            background-color: #3f3f3f;
            color: #f0f0f0;
            border: 1px solid #2d99a1;
            border-radius: 8px;
            padding: 4px;
            font-size: 14px;
            min-width: 100px;
        }
        QMenu::item {
            background-color: transparent;
            color: #f0f0f0;
            padding: 6px 24px 6px 20px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #2d99a1;
            color: #fff;
        }
        QMenu::item:pressed {
            background-color: #134447;
        }
        QMenu::separator {
            height: 1px;
            background: #4c4d54;
            margin: 4px 8px 4px 8px;
        }
	)");

	// 添加菜单项
	QAction* action1 = menu.addAction(tr("上传ftp"));
	QAction* action2 = menu.addAction(tr("上传Orthanc"));
	QAction* action3 = menu.addAction(tr("导出"));
	QAction* deleteCurRecord = menu.addAction(tr("删除当前记录"));
	QAction* updateCurRecord = menu.addAction(tr("修改当前记录"));

	// 显示菜单并获取选中的动作
	QAction* selectedAction = menu.exec(ui->tableView_2->viewport()->mapToGlobal(pos));

	// 根据选中的动作执行相应操作
	if (selectedAction == action1)
	{
		handleFtpUpload(index);
	}
	else if (selectedAction == action2)
	{
		handleOrthancUpload();
	}
	else if (selectedAction == action3)
	{
		// 显示导出格式对话框
		ExportFormatDialogInstance->SetExamRecordId(m_ExamRecord.record_id);
		ExportFormatDialogInstance->ShowExportDialog();
	}
	else if (selectedAction == deleteCurRecord) {
		// 处理删除当前记录
		if (index.row() >= 0 && index.row() < m_RecordList.size()) {
			const ExamRecord& record = m_RecordList[index.row()];
			int recordId = record.record_id;

			// 先写日志（deleteRecord 可能删除目录，必须在删除前写入）
			writeOperationLog(record.original_file_path, tr("删除"), recordId);

			// 创建删除确认对话框
			BaseDialog* confirmDialog = new BaseDialog(this, BaseDialog::Warning);
			confirmDialog->setDialogTitle(tr("确认删除"));

			confirmDialog->setStyleSheet(confirmDialog->styleSheet() +
				R"(
			QFrame#titleFrame {
				background-color: #ffffff;
				border-bottom: 2px solid #f0f0f0;
			}
			QFrame#buttonFrame {
				background-color: #ffffff;
				border-top: 2px solid #f0f0f0;
			}
			)"
			);

			// 创建内容标签
			QLabel* contentLabel = new QLabel(tr("确定要删除此检查记录吗？\n此操作将同时删除所有相关的过程数据文件!!!\n此操作不可撤销!!!"));
			contentLabel->setAlignment(Qt::AlignLeft);
			contentLabel->setWordWrap(true);
			contentLabel->setStyleSheet(
				"QLabel {"
				"    color: #000000;"
				"    font-size: 14px;"
				"    padding: 10px;"
				"}"
			);

			confirmDialog->setContentWidget(contentLabel);

			confirmDialog->addButton(tr("确定"), 0);
			confirmDialog->addButton(tr("取消"), 2);
			confirmDialog->setDefaultButton(2);

			confirmDialog->setDialogSize(QSize(400, 220));
			confirmDialog->setResizable(false);

			// 居中
			QPoint centerPos = this->mapToGlobal(this->rect().center());
			confirmDialog->setDialogPosition(centerPos);

			// 连接按钮点击信号
			connect(confirmDialog, &BaseDialog::buttonClicked, this, [=](int role) {
				if (role == 0) {
					// 调用删除接口，同时删除数据库和内存中的记录
					ExamRecordManager* recordManager = ExamRecordManager::GetInstance();
					if (recordManager->deleteRecord(recordId)) {
						// 删除成功，重新加载列表以刷新UI
						slotBtnDateTextClicked(m_curDateTextId, true);
						qDebug() << "Record deleted successfully，record_id:" << recordId;
					}
					else {
						qWarning() << "Failed to delete record，record_id:" << recordId;
					}
				}
				confirmDialog->accept();
				});

			// 显示对话框
			confirmDialog->exec();
			confirmDialog->deleteLater();
		}
	}
	else if (selectedAction == updateCurRecord) {
		// 处理修改当前记录
		if (index.row() >= 0 && index.row() < m_RecordList.size()) {
			ExamRecord oldRecord = m_RecordList[index.row()];  // 保存旧值用于对比
			int recordId = oldRecord.record_id;

			QString modeName = ExamItemManager::GetInstance()->getNameById(oldRecord.mode_id);

			UpdateRecordDialog dialog(this);
			dialog.setRecordData(oldRecord, modeName);

			QScreen* screen = QApplication::primaryScreen();
			if (screen) {
				QRect screenRect = screen->geometry();
				dialog.move(screenRect.center() - dialog.rect().center());
			}

			if (dialog.exec() == QDialog::Accepted) {
				// 获取修改后的数据
				int newEyeType = dialog.getEyeType();
				QString newComment = dialog.getComment();

				bool hasChanged = false;
				QStringList changeDetails;

				// 眼别变化
				if (newEyeType != oldRecord.eye_type) {
					changeDetails << tr("眼别: %1->%2")
						.arg(getEyeTextFromType(oldRecord.eye_type))
						.arg(getEyeTextFromType(newEyeType));
					oldRecord.eye_type = newEyeType;
					hasChanged = true;
				}

				// 备注变化
				if (newComment != oldRecord.comment) {
					changeDetails << tr("备注: \"%1\"->\"%2\"")
						.arg(oldRecord.comment)
						.arg(newComment);
					oldRecord.comment = newComment;
					hasChanged = true;
				}

				// 如果有修改，保存到数据库
				if (hasChanged) {
					ExamRecordManager* recordManager = ExamRecordManager::GetInstance();
					if (recordManager->updateRecord(oldRecord)) {
						// 成功后写日志
						writeOperationLog(oldRecord.original_file_path,
							tr("修改"), recordId, changeDetails.join(", "));

						// 更新内存中的记录
						m_RecordList[index.row()] = oldRecord;
						m_ExamRecord = oldRecord;

						// 刷新表格显示
						slotBtnDateTextClicked(m_curDateTextId, true);

						qDebug() << "Record updated successfully, record_id:" << recordId;
					}
					else {
						qWarning() << "Failed to update record, record_id:" << recordId;
					}
				}
			}
		}
	}
}

void OCTInfoWidget::handleFtpUpload(const QModelIndex& index)
{
	// 验证索引有效性
	if (!isValidModelIndex(index.row(), 1, p_modelMode) ||
		!isValidModelIndex(index.row(), 2, p_modelMode) ||
		!isValidModelIndex(index.row(), 3, p_modelMode))
		return;

	// 从配置文件读取FTP信息
	QDomDocument docSys;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", docSys);
	auto user = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "ftpUser");
	auto password = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "ftpPassword");
	auto ip = XmlCfgRecord::GetCfgParaFromNodeStdString(docSys, "ftpIP");

	// 设置FTP连接参数
	p_loader->SetPassword(QString::fromStdString(password));
	p_loader->SetUserName(QString::fromStdString(user));
	auto ftpip = "ftp://" + ip;
	p_loader->SetServerUrl(QString::fromStdString(ftpip));
	p_loader->testConnection();

	// 获取选中行的信息
	int eyeType = getEyeTypeFromText(p_modelMode->item(index.row(), 1)->text());
	auto modeText = p_modelMode->item(index.row(), 2)->text();
	auto timeText = p_modelMode->item(index.row(), 3)->text();

	// 在记录列表中查找匹配的记录
	for (const auto& record : m_RecordList)
	{
		auto modeID = ExamItemManager::GetInstance()->getNameById(record.mode_id);
		auto time = record.exam_time.toString("HH:mm:ss");

		// 如果匹配，上传该记录的目录
		if (record.eye_type == eyeType && modeID == modeText && time == timeText)
		{
			// 转换Windows路径格式为Unix路径格式
			std::regex pattern(R"(^[a-zA-Z]:[/\\])");
			auto s = std::regex_replace(record.original_file_path.toStdString(), pattern, "");
			s = "/" + s;
			p_loader->uploadDirectory(record.original_file_path, QString::fromStdString(s));
			return;
		}
	}
}

void OCTInfoWidget::handleOrthancUpload()
{
	// 获取图片路径
	QString path = m_ExamRecord.original_file_path + SelectImagePath(m_ExamRecord);

	// 遍历目录下的所有TIFF文件
	QDirIterator it(path, QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);

	while (it.hasNext())
	{
		it.next();
		QString TiffPath = path + "/" + it.fileName();
		QString DCMPath = TiffPath.split(".").first() + ".dcm";
		QString orthancUrl = "http://192.168.2.121:8042";

		// 转换为DICOM格式
		ConvertTiffToDicom(TiffPath, DCMPath);

		// 上传到Orthanc服务器
		UploadToOrthanc(orthancUrl, DCMPath);

		// 删除临时DICOM文件
		QFile::remove(DCMPath);
	}
}

void OCTInfoWidget::slotHeaderClicked(int logicalIndex)
{
	// 只处理第一列（日期列）的点击
	if (logicalIndex != 0 || p_model->rowCount() == 0)
		return;

	// 保存当前选中行的日期文本和对应的ExamReport
	QString selectedDateText;
	ExamReport selectedReport;
	int currentSelectedRow = -1;
	QModelIndex currentIndex = ui->tableView->currentIndex();
	if (currentIndex.isValid())
	{
		currentSelectedRow = currentIndex.row();
		QStandardItem* currentItem = p_model->item(currentSelectedRow, 0);
		if (currentItem)
		{
			selectedDateText = currentItem->text();
			// 保存对应的ExamReport
			if (m_RowToReportMap.contains(currentSelectedRow))
			{
				selectedReport = m_RowToReportMap[currentSelectedRow];
			}
		}
	}

	// 收集所有日期项及其对应的ExamReport
	QList<QPair<QString, ExamReport>> dateReportPairs;
	for (int row = 0; row < p_model->rowCount(); ++row)
	{
		QStandardItem* item = p_model->item(row, 0);
		if (item && m_RowToReportMap.contains(row))
		{
			dateReportPairs.append(qMakePair(item->text(), m_RowToReportMap[row]));
		}
	}

	// 切换排序状态
	m_IsAscending = !m_IsAscending;

	// 根据日期字符串排序
	std::sort(dateReportPairs.begin(), dateReportPairs.end(),
		[this](const QPair<QString, ExamReport>& a, const QPair<QString, ExamReport>& b) {
			// 解析日期字符串，提取日期部分（格式：yyyy年MM月dd日 [exam_id]）
			QString dateStrA = a.first;
			QString dateStrB = b.first;

			// 移除exam_id部分
			if (dateStrA.contains(" ["))
			{
				int index = dateStrA.indexOf(" [");
				dateStrA = dateStrA.left(index);
			}
			if (dateStrB.contains(" ["))
			{
				int index = dateStrB.indexOf(" [");
				dateStrB = dateStrB.left(index);
			}

			QDate dateA = QDate::fromString(dateStrA, "yyyy年MM月dd日");
			QDate dateB = QDate::fromString(dateStrB, "yyyy年MM月dd日");
			return m_IsAscending ? (dateA < dateB) : (dateA > dateB);
		});

	// 重新填充模型并更新映射关系
	p_model->clear();
	m_RowToReportMap.clear();
	m_DateStrlist.clear();
	m_DateStrlist << (m_IsAscending ? "扫描日期(正序)" : "扫描日期(倒序)");
	p_model->setHorizontalHeaderLabels(m_DateStrlist);

	// 重新添加排序后的数据
	int targetRow = -1;
	for (int row = 0; row < dateReportPairs.size(); ++row)
	{
		QStandardItem* newItem = new QStandardItem(dateReportPairs[row].first);
		newItem->setTextAlignment(Qt::AlignCenter);
		p_model->setItem(row, 0, newItem);

		// 更新映射关系
		m_RowToReportMap[row] = dateReportPairs[row].second;

		// 如果这是之前选中的行，记录新位置（通过exam_id匹配）
		if (!selectedDateText.isEmpty() &&
			dateReportPairs[row].second.exam_id == selectedReport.exam_id)
		{
			targetRow = row;
			QModelIndex newIndex = p_model->index(row, 0);
			ui->tableView->setCurrentIndex(newIndex);
			ui->tableView->selectRow(row);
			ui->tableView->scrollTo(newIndex, QAbstractItemView::EnsureVisible);
		}
	}

	// 恢复选中状态或选择默认行
	if (targetRow == -1)
	{
		// 如果没有找到之前选中的行，选择默认行（正序时最后一行，倒序时第一行）
		int defaultRow = m_IsAscending ? (p_model->rowCount() - 1) : 0;
		if (defaultRow >= 0 && defaultRow < p_model->rowCount())
		{
			QModelIndex defaultIndex = p_model->index(defaultRow, 0);
			ui->tableView->setCurrentIndex(defaultIndex);
			ui->tableView->selectRow(defaultRow);
			ui->tableView->scrollTo(defaultIndex, QAbstractItemView::EnsureVisible);
			slotBtnDateTextClicked(defaultRow, true);
		}
	}
	else
	{
		// 如果找到了之前选中的行，触发点击事件以加载对应的数据
		slotBtnDateTextClicked(targetRow, true);
	}
}

void OCTInfoWidget::processPendingTableView2Click()
{
	int clickedRow = m_pendingClickRow;
	m_pendingClickRow = -1;
	if (clickedRow < 0 || clickedRow >= m_RecordList.size())
		return;

	if (m_RowIndex.isValid() && m_RowIndex.row() == clickedRow)
		return;
	emit signalRequestShowLoadingOverlay();
	const ExamRecord& record = m_RecordList[clickedRow];

	// 异步清理截图（保持后台）
	if (!record.original_file_path.isEmpty())
	{
		QString path = record.original_file_path;
		QtConcurrent::run([path]() {
			QString screenshotDir = path + "/calibratScreenshot3D";
			QDir dir(screenshotDir);
			if (dir.exists()) {
				QStringList filters; filters << "*.tiff" << "*.png" << "*.jpg";
				for (const QFileInfo& fi : dir.entryInfoList(filters, QDir::Files))
					QFile::remove(fi.absoluteFilePath());
			}
			QString jsonPath = path + "/calibratScreenshot3D/tempInfo.json";
			if (QFile::exists(jsonPath)) QFile::remove(jsonPath);
			});
	}

	if (!isValidModelIndex(clickedRow, 2, p_modelMode) ||
		!isValidModelIndex(clickedRow, 3, p_modelMode) ||
		!isValidModelIndex(clickedRow, 1, p_modelMode))
	{
		qWarning() << "无效的模型索引：" << clickedRow;
		return;
	}

	auto scanMode = p_modelMode->item(clickedRow, 2)->text();
	auto dateTime = p_modelMode->item(clickedRow, 3)->text();
	auto eyeTypeText = p_modelMode->item(clickedRow, 1)->text();

	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id：" << record.mode_id;
		return;
	}
	m_ExamItem = *itemPtr;

	int eyeType = getEyeTypeFromText(eyeTypeText);
	slotScanModelShowClicked(scanMode, dateTime, eyeType, record.exam_id,
		record.record_id, m_ExamItem.mode, m_ExamItem.bscan_repeat);

	// ========== 重建已触发，通知主界面显示遮罩 ==========
	m_RowIndex = p_modelMode->index(clickedRow, 0);
	
	// ===================================================
}
