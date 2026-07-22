#include "OCTResultShowHead.h"
#include "ui_OCTResultShowHead.h"
#include "../DBControl/Common.h"
#include "../DBControl/ExamItemManager.h"
#include "../3D-Viewer/ViewPanel3D.h"

#include <QPushButton>
#include <QButtonGroup>
#include <QPrinter>
#include <QPrintDialog>
#include <QDateTime>
#include <QPainter>
#include <QPrintPreviewDialog>
#include <QThread>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QMessageBox>
#include <QFileInfo>
#include <QDir>

#include "PrintReportDialog.h"

OCTResultShowHead::OCTResultShowHead(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::OCTResultShowHead())
	, m_ComboxIndex(0)
	, m_CheckBoxAxesDelaminationStatus(Qt::Unchecked)
	, m_CheckBoxAxesLeadingLineStatus(Qt::Unchecked)
	, m_3DViewState(Qt::Unchecked)
	, m_ModeBtn(0)
{
	ui->setupUi(this);

	InitWidget();
}

OCTResultShowHead::~OCTResultShowHead()
{
	disconnect(this, nullptr, nullptr, nullptr);
	delete ui;
}

void OCTResultShowHead::SetCheckBoxIndex(std::vector<int> indeVec, std::vector<int> leftVec, std::vector<int> rightVec, std::vector<int> lastVec, std::vector<int> nowVec)
{
	m_checkBoxIndex = indeVec;
	m_LeftcheckBoxIndex = leftVec;
	m_RightcheckBoxIndex = rightVec;
	m_LastcheckBoxIndex = lastVec;
	m_NowcheckBoxIndex = nowVec;
}

int OCTResultShowHead::GetBtnGroupCheckedId()
{
	return ui->buttonGroup->checkedId();
}

void OCTResultShowHead::SetComboxIndex(int index)
{
	m_ComboxIndex = index;
}

void OCTResultShowHead::SetCheckBoxAxesDelamination(Qt::CheckState state)
{
	m_CheckBoxAxesDelaminationStatus = state;
}


void OCTResultShowHead::GetCheckBoxLeadingLineStatus(Qt::CheckState state)
{
	m_CheckBoxAxesLeadingLineStatus = state;
}

void OCTResultShowHead::SetHeadPatientInfo(ExamRecord record, ExamReport report)
{
	ui->Label_Name->setText(QString::fromUtf8("姓名:%1").arg(report.patient_name));

	int age = QDate::currentDate().year() - report.birth.year();
	if (report.birth.month() > QDate::currentDate().month() ||(report.birth.month() == QDate::currentDate().month() && report.birth.day() > QDate::currentDate().day()))
		age--;
	ui->Label_Age->setText(QString::fromUtf8("年龄:") + QString::number(age));

	if (report.gender == 0)
		ui->Label_Gender->setText(QString::fromUtf8("性别:男"));
	else
		ui->Label_Gender->setText(QString::fromUtf8("性别:女"));

	auto item = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!item)
	{
		ui->Label_Length->setText(QString::fromUtf8("长度:"));
	}
	else
	{
		if (item->width_b <= 0)
		{
			ui->Label_Length->setText(QString::fromUtf8("长度:%1mm").arg(item->length_a));
		}
		else
		{
			ui->Label_Length->setText(QString::fromUtf8("长度:%1mm*%2mm").arg(item->length_a).arg(item->width_b));
		}
	}
	// 暂时不需要
	//ui->Label_Image->setText(QString::fromUtf8("图像评分:") +  QString::number(record.quality_score));
}

void OCTResultShowHead::Set3DViewCheckedState(Qt::CheckState state)
{
	m_3DViewState = state;
}

void OCTResultShowHead::SetHeadBtnChecked(int btnID)
{
	//ui->buttonGroup->button(btnID)->setChecked(true);
	QAbstractButton* btn = ui->buttonGroup->button(btnID);
	if (btn->isChecked()) {
		// 已经是选中状态，手动 emit 信号
		emit signalBtnGroupToggled(btnID, true);
	}
	else {
		btn->setChecked(true);
	}
}

void OCTResultShowHead::SetDoubleRecordInfo(std::vector<ExamRecord> v)
{
	m_DoubleRecordVec = v;
}

void OCTResultShowHead::SetRanDomRecordInfo(std::vector<ExamRecord> v)
{
	m_RanDomRecordVec = v;
}

void OCTResultShowHead::InitWidget()
{
	ui->buttonGroup->setId(ui->Btn_Single, 0);
	ui->buttonGroup->setId(ui->Btn_Random, 1);
	ui->buttonGroup->setId(ui->Btn_Double, 2);

	//ui->buttonGroup->button(0)->setChecked(true);

	connect(ui->Btn_ResultPreview, &QPushButton::clicked, this, &OCTResultShowHead::slotBtnResultPreviewClicked);
	connect(ui->Btn_FastPrint, &QPushButton::clicked, this, &OCTResultShowHead::slotBtnFastPrintClicked);
	connect(ui->buttonGroup, &QButtonGroup::idToggled, this, &OCTResultShowHead::signalBtnGroupToggled);
	connect(ui->buttonGroup, &QButtonGroup::idToggled, this, &OCTResultShowHead::slotBtnGroupToggled);
}

void OCTResultShowHead::slotBtnResultPreviewClicked()
{
	emit signalReportPreView();

	PrintReportDialogInstance->SetCheckBoxIndex(m_checkBoxIndex, m_LeftcheckBoxIndex, m_RightcheckBoxIndex, m_LastcheckBoxIndex, m_NowcheckBoxIndex);
	PrintReportDialogInstance->SetComboxIndex(m_ComboxIndex);
	PrintReportDialogInstance->SetPrint3DViewState(m_3DViewState);
	PrintReportDialogInstance->SetDiaplayMode(m_ModeBtn);
	PrintReportDialogInstance->SetDelaminationStatus(m_CheckBoxAxesDelaminationStatus);
	PrintReportDialogInstance->SetLineStatusStatus(m_CheckBoxAxesLeadingLineStatus);
	PrintReportDialogInstance->SetDoubleRecord(m_DoubleRecordVec);
	PrintReportDialogInstance->SetRanDomRecord(m_RanDomRecordVec);

	// =========================================
	// 根据模式设置不同的截图路径
	if (m_ModeBtn == 0) 
	{
		if (m_currentRecordPath.isEmpty())
		{
			return;
		}
		// 单眼模式：使用单路径
		if (!m_currentRecordPath.isEmpty()) {
			QString screenshotPath = m_currentRecordPath + "/calibratScreenshot3D";
			PrintReportDialogInstance->SetScreenShotPath(screenshotPath);
		}
	}
	else if (m_ModeBtn == 1) {
		if (m_RanDomRecordVec.empty())
		{
			return;
		}
		// 随访模式：使用多路径
		if (!m_RanDomRecordVec.empty()) {
			QStringList screenshotPaths;
			QStringList pathLabels;

			for (const ExamRecord& record : m_RanDomRecordVec) {
				QString screenshotPath = record.original_file_path + "/calibratScreenshot3D";
				screenshotPaths.append(screenshotPath);
			}

			pathLabels.append(QString::fromUtf8("随访"));
			pathLabels.append(QString::fromUtf8("现在"));

			PrintReportDialogInstance->SetMultiScreenShotPaths(screenshotPaths, pathLabels);
		}
	}
	else if (m_ModeBtn == 2) {
		// 双眼模式：使用多路径
		if (m_DoubleRecordVec.empty())
		{
			return;
		}
		if (!m_DoubleRecordVec.empty()) {
			QStringList screenshotPaths;
			QStringList pathLabels;

			for (const ExamRecord& record : m_DoubleRecordVec) {
				QString screenshotPath = record.original_file_path + "/calibratScreenshot3D";
				screenshotPaths.append(screenshotPath);
			}

			pathLabels.append(QString::fromUtf8("右眼"));
			pathLabels.append(QString::fromUtf8("左眼"));

			PrintReportDialogInstance->SetMultiScreenShotPaths(screenshotPaths, pathLabels);
		}
	}
	//显示窗口
	PrintReportDialogInstance->ShowPrintReportDialog();
}

void OCTResultShowHead::slotBtnFastPrintClicked()
{
	emit signalReportPreView();

	QPoint originalPos = PrintReportDialogInstance->pos();
	PrintReportDialogInstance->SetCheckBoxIndex(m_checkBoxIndex, m_LeftcheckBoxIndex, m_RightcheckBoxIndex, m_LastcheckBoxIndex, m_NowcheckBoxIndex);
	PrintReportDialogInstance->SetComboxIndex(m_ComboxIndex);
	PrintReportDialogInstance->SetPrint3DViewState(m_3DViewState);
	PrintReportDialogInstance->SetDiaplayMode(m_ModeBtn);
	PrintReportDialogInstance->SetDelaminationStatus(m_CheckBoxAxesDelaminationStatus);
	PrintReportDialogInstance->SetLineStatusStatus(m_CheckBoxAxesLeadingLineStatus);
	PrintReportDialogInstance->SetDoubleRecord(m_DoubleRecordVec);
	PrintReportDialogInstance->SetRanDomRecord(m_RanDomRecordVec);

	// 显示窗口但不模态显示
	PrintReportDialogInstance->ShowPrintReportDialog(false);
	PrintReportDialogInstance->move(-10000, -10000);

	// 强制完成布局计算
	PrintReportDialogInstance->show(); // 确保窗口显示
	QApplication::processEvents(); // 处理所有待处理事件

	QScreen* primaryScreen = QGuiApplication::primaryScreen();
	if (primaryScreen == nullptr) {
		qWarning() << "未检测到屏幕";
		return;
	}

	QRect availableGeo = primaryScreen->availableGeometry();
	int availableWidth = availableGeo.width();  // 可用宽度
	int availableHeight = availableGeo.height();// 可用高度

	QPoint centerPos = { (availableWidth - PrintReportDialogInstance->width()) / 2, ((availableHeight - PrintReportDialogInstance->height()) / 2) };

	QApplication::processEvents(QEventLoop::AllEvents, 200); // 处理布局计算等事件，给足够时间

	// 等待布局完成
	QThread::msleep(100);
	QApplication::processEvents();

	PrintReportDialogInstance->HideRemarkControl();
	PrintReportDialogInstance->UpdatePrintStyle();
	QPrinter printer(QPrinter::HighResolution);
	
	QPrintDialog printerDialog(&printer, PrintReportDialogInstance);
	printerDialog.setWindowTitle(QString("选择打印机"));
	if (printerDialog.exec() == QDialog::Rejected())
	{
		QMessageBox::critical(this, "打印失败", "打印失败，用户取消打印或打印机故障！");
		PrintReportDialogInstance->ResetPrint1Dialog();
		PrintReportDialogInstance->hide(); // 隐藏窗口
		PrintReportDialogInstance->move(centerPos);
		return;
	}
	

	printer.setPageSize(QPageSize(QPageSize::A4));
	printer.setPageOrientation(QPageLayout::Landscape);
	printer.setPageMargins(QMargins(4, 4, 4, 4), QPageLayout::Millimeter);

	//========================PDF========================
	QPrinter pdfPrinter(QPrinter::HighResolution);
	pdfPrinter.setOutputFormat(QPrinter::PdfFormat);

	//QString pdfFileName = m_currentRecordPath + "/printPDF" + "/Report_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".pdf";
	QString pdfFileName = m_currentRecordPath + "/../printPDF" + "/" + m_patient_name + "_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".pdf";

	// 确保PDF目录存在
	QFileInfo pdfFileInfo(pdfFileName);
	QDir pdfDir = pdfFileInfo.absoluteDir();
	if (!pdfDir.exists()) {
		if (!pdfDir.mkpath(".")) {
			QMessageBox::critical(this, "错误", "无法创建PDF保存目录！");
			PrintReportDialogInstance->ResetPrint1Dialog();
			PrintReportDialogInstance->hide(); // 隐藏窗口
			PrintReportDialogInstance->move(centerPos);
			return;
		}
	}

	pdfPrinter.setOutputFileName(pdfFileName);

	pdfPrinter.setPageSize(QPageSize(QPageSize::A4));
	pdfPrinter.setPageOrientation(QPageLayout::Landscape);
	pdfPrinter.setPageMargins(QMargins(4, 4, 4, 4), QPageLayout::Millimeter);
	//========================PDF========================

	QPainter painter;
	if (!painter.begin(&printer))
	{
		QMessageBox::critical(this, "错误", "打印失败，无法初始化打印机！");
		PrintReportDialogInstance->ResetPrint1Dialog();
		PrintReportDialogInstance->hide(); // 隐藏窗口
		PrintReportDialogInstance->move(centerPos);
		return;
	}
	QRectF pageRect = printer.pageRect(QPrinter::DevicePixel);

	//========================PDF========================
	QPainter pdfPainter;
	if (!pdfPainter.begin(&pdfPrinter))
	{
		painter.end();
		QMessageBox::critical(this, "错误", "PDF生成失败，无法初始化PDF打印机！");
		PrintReportDialogInstance->ResetPrint1Dialog();
		PrintReportDialogInstance->hide(); // 隐藏窗口
		PrintReportDialogInstance->move(centerPos);
		return;
	}
	QRectF pdfPageRect = pdfPrinter.pageRect(QPrinter::DevicePixel);
	//========================PDF========================

	// +++ 在布局完成后获取尺寸 +++
	QSize countSize = PrintReportDialogInstance->GetStackWidget1Size();
	//QSize countSize = {1120, 818};
	auto pagecount = PrintReportDialogInstance->GetStackWidgetNum();

	bool printSuccess = true;
	for (int i = 0; i < pagecount; i++)
	{
		if (i == pagecount - 1)
		{
			PrintReportDialogInstance->ShowRemarkControl();
		}
		if (i > 0)
		{
			if (!printer.newPage())
			{
				printSuccess = false;
				break;
			}
			//========================PDF========================
			if (!pdfPrinter.newPage())
			{
				printSuccess = false;
				break;
			}
			//========================PDF========================
		}
		//PrintReportDialogInstance->SetStackWidgetIndex(i);
		PrintReportDialogInstance->WaitForPageLoaded(i);

		double scaleX = pageRect.width() / countSize.width();
		double scaleY = pageRect.height() / countSize.height();
		double scale = qMin(scaleX, scaleY) * 0.95; // 留5%边距

		//计算缩放后的大小
		double scaledWidth = countSize.width() * scale;
		double scaledHeight = countSize.height() * scale;

		//计算居中位置
		double offsetX = (pageRect.width() - scaledWidth) / 2;
		double offsetY = (pageRect.height() - scaledHeight) / 2;

		// ========================PDF========================
		double pdfScaleX = pdfPageRect.width() / countSize.width();
		double pdfScaleY = pdfPageRect.height() / countSize.height();
		double pdfScale = qMin(pdfScaleX, pdfScaleY) * 0.95;

		double pdfScaledWidth = countSize.width() * pdfScale;
		double pdfScaledHeight = countSize.height() * pdfScale;

		double pdfOffsetX = (pdfPageRect.width() - pdfScaledWidth) / 2;
		double pdfOffsetY = (pdfPageRect.height() - pdfScaledHeight) / 2;
		// ========================PDF========================

		painter.save();
		//平移到居中位置
		painter.translate(offsetX, offsetY);
		painter.scale(scale, scale);

		// ========================PDF========================
		pdfPainter.save();
		pdfPainter.translate(pdfOffsetX, pdfOffsetY);
		pdfPainter.scale(pdfScale, pdfScale);
		// ========================PDF========================

		QApplication::processEvents();
		PrintReportDialogInstance->render(&painter);

		// ========================PDF========================
		PrintReportDialogInstance->render(&pdfPainter);
		// ========================PDF========================

		painter.restore();

		// ========================PDF========================
		pdfPainter.restore();
		// ========================PDF========================
	}

	painter.end();

	// ========================PDF========================
	pdfPainter.end();
	// ========================PDF========================

	PrintReportDialogInstance->hide(); // 隐藏窗口
	PrintReportDialogInstance->move(centerPos);

	if (printSuccess)
	{
		QMessageBox::information(this, "成功", "报告已发送到打印机并生成PDF文件！");
	}
	else
	{
		QMessageBox::critical(this, "打印失败", "打印失败，用户取消打印或打印机故障！");
	}
	PrintReportDialogInstance->ResetPrintDialog();
}

void OCTResultShowHead::slotBtnGroupToggled(int id, bool ischecked)
{
	if (!ischecked)
		return;

	// 检测模式切换并执行清理
	int oldMode = m_ModeBtn;
	int newMode = id;

	if (oldMode != newMode) {
		PrintReportDialogInstance->CleanupModeSwitch(oldMode, newMode);
	}

	m_ModeBtn = id;
}
