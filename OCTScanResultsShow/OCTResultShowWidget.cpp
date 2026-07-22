#include "OCTResultShowWidget.h"

#include <QStackedWidget>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QVBoxLayout>

#include "OCTInfoWidget.h"
#include "ScanStructWidget.h"
#include "Show3DModelThread.h"
#include "OCTAPrintWidget.h"

#include "../3D-Viewer/WaitTimeDialog.h"
#include "../ImageProcess/Registrator.h"
#include "../3D-Viewer/GOYI_3DViewer.h"
#include <opencv2/opencv.hpp>
#include "../DBControl/ExamRecordManager.h"
//#include "../QtCommon/LogManager.h"

//#define LOG_DEBUG(msg) LogManager::getInstance().debug(msg)

// 获取3D查看器实例
GOYI_3DViewer* OCTResultShowWidget::Get3DViewer()
{
	return qobject_cast<GOYI_3DViewer*>(ui->VTKWidget);
}

OCTResultShowWidget::OCTResultShowWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::OCTResultShowWidget())
	, p_Registrator(nullptr)
	, p_3DThread(nullptr)
	, m_is3DModelLoaded(false)
	, m_last3DModelPath("")
{
	ui->setupUi(this);

	InitWidget();
}

OCTResultShowWidget::~OCTResultShowWidget()
{
	if (ui && ui->OCTAWidget) {
		disconnect(ui->OCTAWidget, nullptr, nullptr, nullptr);

		qDebug() << "OCTAPrintWidget connections cleared";
	}
	if (p_3DThread)
	{
		disconnect(p_3DThread, nullptr, this, nullptr);

		if (p_3DThread->isRunning())
		{
			// 请求线程中断
			p_3DThread->requestInterruption();

			// 等待线程正常结束（最多3秒）
			if (!p_3DThread->wait(3000))
			{
				// 超时则强制终止线程
				qWarning() << "3D thread did not finish gracefully, terminating...";
				p_3DThread->terminate();
				p_3DThread->wait(1000);
			}
		}
		delete p_3DThread;
		p_3DThread = nullptr;
	}

	if (p_Registrator)
	{
		delete p_Registrator;
		p_Registrator = nullptr;
	}

	delete ui;
}

std::vector<int> OCTResultShowWidget::GetCheckBoxIndex()
{
	return ui->StructWidget->GetCheckBoxIndex();
}

void OCTResultShowWidget::SetSingleEyeShow(int id)
{
	if (id == 0)
	{
		ui->stackedWidget->setCurrentIndex(0);
	}
	else if (id == 1)
	{
		//LOG_DEBUG(QString::fromLocal8Bit("3D is start!!!"));
		ui->stackedWidget->setCurrentIndex(3);
		QString oriPath = m_SingRecord.original_file_path + "/original";
		if (!hasNonFolderFiles(oriPath))
		{
			//可在这里做出提示
			return;
		}

		int is_fixed = ExamRecordManager::GetInstance()->getIsFixed(m_SingRecord.record_id);
		p_3DThread->GetCurrentFixedStatus(is_fixed);

		// 检查是否是相同路径且已经加载过
		if (m_last3DModelPath == m_SingRecord.original_file_path && m_is3DModelLoaded)
		{
			// 如果加载过且路径相同，直接显示，不需要重新渲染
			return;
		}
		else
		{
			// 路径不同，需要先清理之前的3D模型

			// 获取3D查看器并清理场景
			GOYI_3DViewer* viewer = Get3DViewer();
			if (!viewer) {
				qWarning() << "Failed to get GOYI_3DViewer instance!";
				return;
			}
			viewer->Clear3DScene();

			// 重置加载状态
			m_is3DModelLoaded = false;
			m_last3DModelPath = m_SingRecord.original_file_path;
		}

		// 设置3D截图保存路径
		GOYI_3DViewer* viewer = Get3DViewer();
		if (viewer) {
			// 查找 ViewPanel3D 实例
			ViewPanel3D* viewPanel = viewer->findChild<ViewPanel3D*>();
			if (viewPanel) {
				//viewPanel->SetScreenshotBasePath(m_SingRecord.original_file_path);
				qDebug() << "Set 3D screenshot base path:" << m_SingRecord.original_file_path;
			}
		}

		//启动线程及3D渲染
		p_3DThread->SetOriginPath(m_SingRecord.original_file_path);
		p_3DThread->start();
		WaitTimeDialogInstance->ShowWaitTimeDialog();
		//LOG_DEBUG(QString::fromLocal8Bit("3D is end!!!"));
	}
	else if (id == 3)
	{
		ui->stackedWidget->setCurrentIndex(4);
		ui->OCTAWidget->LoadPNGImages();
		ui->OCTAWidget->LoadTIFFImage();
		// 默认显示第一张图片的放大图
		if (!ui->OCTAWidget->m_PNGPaths.isEmpty())
		{
			ui->OCTAWidget->UpdateEnlargeImage(0);
		}
		if (!ui->OCTAWidget->m_OctPicPaths.isEmpty())  //默认显示第一张octpic图片
		{
			ui->OCTAWidget->UpdateOctPicImage(0);
		}
		emit signalOCTAModeActivated();
	}
	else if (id == 6) 
	{
		ui->stackedWidget->setCurrentIndex(5);		
	}
	else
	{
		ui->stackedWidget->setCurrentIndex(0);
	}
}

void OCTResultShowWidget::Reset3DModeState()
{
	m_is3DModelLoaded = false;
	m_last3DModelPath = "";
}

void OCTResultShowWidget::Stop3DThread()
{
	if (p_3DThread && p_3DThread->isRunning())
	{
		p_3DThread->requestInterruption();

		if (!p_3DThread->wait(3000))
		{
			p_3DThread->terminate();
			p_3DThread->wait(1000);
		}
		delete p_3DThread;
		p_3DThread = nullptr;
	}
	/*
	qDebug() << "开始清理3D场景...";

	try {
		// 清理widgetVolume的渲染场景
		if (ui.widgetVolume) {
			ui.widgetVolume->ClearScene();
			qDebug() << "ViewPanel3D场景已清理";
		}

		// 重置相关状态
		m_lastPath.clear();

		// 清理reader和相关过滤器
		if (m_pReader) {
			try {
				m_pReader->SetFileName(""); // 清空文件名
				m_pReader->ReleaseDataFlagOn(); // 允许释放输出数据
				m_pReader->Modified();          // 标记修改
				qDebug() << "Reader已清理";
			}
			catch (const std::exception& e) {
				qWarning() << "清理Reader时发生异常:" << e.what();
			}
		}

		if (m_pImageResample) {
			try {
				m_pImageResample->RemoveAllInputs();
				qDebug() << "ImageResample已清理";
			}
			catch (const std::exception& e) {
				qWarning() << "清理ImageResample时发生异常:" << e.what();
			}
		}

		if (m_pImageChange) {
			try {
				m_pImageChange->RemoveAllInputs();
				qDebug() << "ImageChange已清理";
			}
			catch (const std::exception& e) {
				qWarning() << "清理ImageChange时发生异常:" << e.what();
			}
		}

		qDebug() << "3D场景清理完成";
	}
	catch (const std::exception& e) {
		qCritical() << "清理3D场景时发生异常:" << e.what();
	}
	catch (...) {
		qCritical() << "清理3D场景时发生未知异常";
	}
	*/
}

void OCTResultShowWidget::AddOriginDisplayTiffWidget()
{
	ui->StructWidget->AddOriginDisplayTiffWidget();
}

void OCTResultShowWidget::AddSnapDisplayTiffWidget()
{
	ui->StructWidget->AddSnapDisplayTiffWidget();
}

void OCTResultShowWidget::ClearDisplayTiffWidget()
{
	ui->StructWidget->ClearDisplayTiffWidget();
}

void OCTResultShowWidget::ClearEnfaceWidget()
{
	ui->StructWidget->ClearEnfaceWidget();
}

void OCTResultShowWidget::SetSingPatientInfo(const ExamReport& report, const ExamRecord& record)
{
	// 如果是不同的患者或记录，重置3D加载状态
	if (m_SingRecord.original_file_path != record.original_file_path)
	{
		m_is3DModelLoaded = false;
		m_last3DModelPath = "";
	}

	m_SingReport = report;
	m_SingRecord = record;
	ui->StructWidget->SetPatientInfo(report, record);
	ui->OCTAWidget->SetPatientInfoOCTA(report, record);
	ui->ThicknessDynamicWidget->SetPatientInfoTT(report, record);
}

void OCTResultShowWidget::SetLargerTiffScaleType(int type)
{
	ui->StructWidget->SetLargerTiffScaleType(type);
}

void OCTResultShowWidget::AddSingleTiffPic(const QString& filepath)
{
	ui->StructWidget->AddTiffPic(filepath);
}

void OCTResultShowWidget::PlaySingleImageAt(int index)
{
	ui->StructWidget->PlayToIndex(index);
}

void OCTResultShowWidget::SetLayerLine(std::vector<std::vector<std::vector<int>>> layerLine)
{
	ui->StructWidget->SetLargerLayerLine(layerLine);
}

Qt::CheckState OCTResultShowWidget::Get3DViewCheckedState()
{
	return ui->VTKWidget->GetViewPanel3DState();
}

QWidget* OCTResultShowWidget::GetViewVolume()
{
	return ui->VTKWidget->GetViewVolume();
}

QString OCTResultShowWidget::GetLargeTiffPath()
{
	return ui->StructWidget->GetCurrentImagePathForMeasurement();
}

void OCTResultShowWidget::SetLargeLayerLineFlag(bool isShow)
{
	ui->StructWidget->SetLargeLayerLineFlag(isShow);
}

void OCTResultShowWidget::ClearLayerTrendGraph()
{
	ui->StructWidget->ClearLayerTrendGraph();
}

void OCTResultShowWidget::ResetAllCheckBoxes()
{
	ui->StructWidget->ResetAllCheckBoxes();
}

void OCTResultShowWidget::SendExamId(int id)
{
	ui->StructWidget->GetExamId(id);
}

OCTAPrintWidget* OCTResultShowWidget::GetOCTAPrintWidget()
{
	return ui->OCTAWidget;
}

ThicknessThermodynamic* OCTResultShowWidget::GetThicknessWidget()
{
	return ui->ThicknessDynamicWidget;
}


QString OCTResultShowWidget::GetImagePath(int value)
{
	return ui->StructWidget->GetImagePathByIndex(value);
}

void OCTResultShowWidget::ResetShowWidget()
{
	ui->StructWidget->ResetShowWidget();
}

void OCTResultShowWidget::SetVerticalLineVisible(bool visible)
{
	if (ui->StructWidget)
	{
		ui->StructWidget->SetVerticalLineVisible(visible);
	}
}

void OCTResultShowWidget::SetEtdrs(bool set)
{
	if (ui->ThicknessDynamicWidget)
	{
		ui->ThicknessDynamicWidget->SetEtdrs(set);
	}
}

void OCTResultShowWidget::SetGrid(bool set)
{
	if (ui->ThicknessDynamicWidget)
	{
		ui->ThicknessDynamicWidget->SetGrid(set);
	}
}

void OCTResultShowWidget::SetData(bool set)
{
	if (ui->ThicknessDynamicWidget)
	{
		ui->ThicknessDynamicWidget->SetData(set);
	}
}

void OCTResultShowWidget::SetAutoCalCenter(bool set)
{
	if (ui->ThicknessDynamicWidget)
	{
		ui->ThicknessDynamicWidget->SetAutoCalCenter(set);
	}
}
void OCTResultShowWidget::SetThickMap(bool set)
{
	if (ui->ThicknessDynamicWidget)
	{
		ui->ThicknessDynamicWidget->SetThickMap(set);
	}
}

void OCTResultShowWidget::SetCrossDualAxisMode(bool isCross)
{
	if (ui->StructWidget) {
		ui->StructWidget->SetCrossDualAxisMode(isCross);
	}
}

void OCTResultShowWidget::UpdateCrossDualAxisImages(int index)
{
	if (ui->StructWidget) {
		ui->StructWidget->UpdateCrossDualAxisImages(index);
	}
}

QMap<int, QStringList> OCTResultShowWidget::getCheckedFileDatas() const
{
	if (ui->StructWidget) {
		return ui->StructWidget->getCheckedFileDatas();
	}
	return QMap<int, QStringList>();
}

int OCTResultShowWidget::GetCrossDualAxisImageCount() const
{
	return ui->StructWidget ? ui->StructWidget->GetCrossDualAxisImageCount() : 0;
}

void OCTResultShowWidget::SaveCurrentIndexToIni()
{
	if (ui->StructWidget)
		ui->StructWidget->SaveLastIndexToIni();
}

void OCTResultShowWidget::ShowImageAt(int index)
{
	ui->StructWidget->ShowImageAt(index);
}

double OCTResultShowWidget::GetUnifiedVerticalLineOffX()
{
	return ui->StructWidget->GetUnifiedVerticalLineOffX();
}

void OCTResultShowWidget::InitWidget()
{
	ui->stackedWidget->setCurrentIndex(0);

	m_last3DModelPath.clear();
	m_is3DModelLoaded = false;

	p_Registrator = new Registrator;
	p_3DThread = new Show3DModelThread;

	connect(ui->StructWidget, &ScanStructWidget::signalSetSliderTiffIndex, this, &OCTResultShowWidget::signalSingSetSliderTiff);
	connect(ui->StructWidget, &ScanStructWidget::signalNoDataAvailable, this, &OCTResultShowWidget::signalSingNoDataAvailable);
	connect(ui->StructWidget, &ScanStructWidget::signalUpdateSliderAndLabel, this, &OCTResultShowWidget::signalSingUpdateSliderAndLabel);
	connect(ui->StructWidget, &ScanStructWidget::signalPausePlay, this, &OCTResultShowWidget::signalPausePlay111);
	connect(p_3DThread, &Show3DModelThread::signalShow3DModel, this, &OCTResultShowWidget::slotShow3DModel);
	connect(p_3DThread, &Show3DModelThread::signalShowDialog, this, &OCTResultShowWidget::slotShowDialog);
	// 设置单眼模式标识
	ui->StructWidget->SetViewMode("SingleEye");
}

void OCTResultShowWidget::slotShow3DModel(const QString& oriPath, int fixedStauts)
{
	ui->VTKWidget->Load3DModel(oriPath, fixedStauts);

	m_is3DModelLoaded = true;
	m_last3DModelPath = oriPath;

}

void OCTResultShowWidget::slotShowDialog()
{
	if (!WaitTimeDialogInstance) {
		qCritical() << "WaitTimeDialogInstance is not initialized!";
		return;
	}
	WaitTimeDialogInstance->ShowWaitTimeDialog();
}

bool OCTResultShowWidget::hasNonFolderFiles(const QString& path) 
{
	QFileInfo fileInfo(path);

	if (!fileInfo.exists() || !fileInfo.isDir()) {
		qDebug() << "路径不存在，或不是有效目录：" << path;
		return false;
	}

	QDir targetDir(path);

	QStringList fileList = targetDir.entryList(QDir::Files | QDir::NoDotAndDotDot);

	return !fileList.isEmpty();
}
