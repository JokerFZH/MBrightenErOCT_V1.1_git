#include "ReportTiffView.h"
#include "ui_ReportTiffView.h"

#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsView>
#include <QImageReader>
#include <QTimer>
#include <QDomDocument>
#include <QPainter>
#include <QPrinter>
#include <QFontMetrics>

#include <fstream>
#include <iostream>

#include "tiff.h"
#include "tiffio.h"

#include "../DBControl/ExamItemManager.h"
#include "../DBControl/Common.h"
#include "../QtCommon/XmlCfgRecord.h"
#include "ScaleBarWidget.h"
#include "../ImageProcess/LayerSegInference.h"
#include "../ImageProcess/LayerHandle.h"
ReportTiffView::ReportTiffView(QWidget* parent)
	:ReportDetailBase(parent)
	, ui(new Ui::ReportTiffView())
	, p_Scene1(nullptr)
	, p_Scene2(nullptr)
	, m_ScaleType(1)
	// 比例尺----------------------------
	, p_ScaleBar1(nullptr)
	, p_ScaleBar2(nullptr)
	, m_OriginalImageHeight1(0)
	, m_OriginalImageHeight2(0)
	// ----------------------------------
{
	ui->setupUi(this);

	InitWidget();

	// 比例尺----------------------------
	p_ScaleBar1 = new ScaleBarWidget(ui->graphicsView_1);
	p_ScaleBar1->setVisible(false);
	p_ScaleBar1->raise();

	p_ScaleBar2 = new ScaleBarWidget(ui->graphicsView_2);
	p_ScaleBar2->setVisible(false);
	p_ScaleBar2->raise();
	// ----------------------------------
}

ReportTiffView::~ReportTiffView()
{
	// 比例尺----------------------------
	if (p_ScaleBar1)
	{
		delete p_ScaleBar1;
		p_ScaleBar1 = nullptr;
	}
	if (p_ScaleBar2)
	{
		delete p_ScaleBar2;
		p_ScaleBar2 = nullptr;
	}
	// ----------------------------------
	p_Scene1 = nullptr;
	p_Scene2 = nullptr;

	// 删除UI
	delete ui;
}

void ReportTiffView::AddTiffShow(const QStringList& pathList)
{
	HideViewShow(pathList.size());

	for (int i = 0; i < pathList.size(); i++)
	{
		if (i == 0)
			AddSingleTiffShow(pathList[i], p_Scene1, ui->graphicsView_1);
		else if (i == 1)
			AddSingleTiffShow(pathList[i], p_Scene2, ui->graphicsView_2);
	}
}

void ReportTiffView::AddDoubleOrRanDomTiffShow(const QStringList& pathlist1, const QStringList& pathlist2)
{
	//左眼或者上次随访
	for (int i = 0; i < pathlist1.size(); i++)
	{
		if (i == 0)
			AddSingleTiffShow(pathlist1[i], p_Scene1, ui->graphicsView_1);
	}
	//右眼或者现在随访
	for (int i = 0; i < pathlist2.size(); i++)
	{
		if (i == 0)
			AddSingleTiffShow(pathlist2[i], p_Scene2, ui->graphicsView_2);
	}
}

void ReportTiffView::SetBackColor(QColor color)
{
	p_Scene1->setBackgroundBrush(color);
	p_Scene2->setBackgroundBrush(color);
}

void ReportTiffView::SetScaleType(int type)
{
	m_ScaleType = type;
}

void ReportTiffView::SetLabelText(const QString& text1, const QString& text2)
{
	ui->label_Left->setText(text1);
	ui->label_Right->setText(text2);
}

void ReportTiffView::SetReportModeType(int index)
{
	m_ComBoxIndex = index;
}

void ReportTiffView::StrongerRender(QPainter* painter)
{
	/*p_Scene1->render(painter);
	p_Scene2->render(painter);*/
	/*
	if (!painter) return;

	// 保存painter的状态
	painter->save();

	// 计算当前视图在父窗口中的位置
	QPoint viewPos = this->mapToGlobal(QPoint(0, 0));
	QPoint dialogPos = this->window()->mapToGlobal(QPoint(0, 0));
	QPoint relativePos = viewPos - dialogPos;

	// 平移painter到正确的位置
	painter->translate(relativePos);

	// 渲染场景内容
	if (p_Scene1 && ui->graphicsView_1->isVisible()) {
		p_Scene1->render(painter, ui->graphicsView_1->rect(), ui->graphicsView_1->rect());
	}

	if (p_Scene2 && ui->graphicsView_2->isVisible()) {
		p_Scene2->render(painter, ui->graphicsView_2->rect(), ui->graphicsView_2->rect());
	}

	// 恢复painter状态
	painter->restore();
	*/
	// 确保场景正确渲染
	if (p_Scene1 && ui->graphicsView_1->isVisible()) {
		// 先检查设备类型
		bool isPrinter = false;
		ExamRecord record;
		if (painter->device()) {
			QPrinter* printer = dynamic_cast<QPrinter*>(painter->device());
			isPrinter = (printer != nullptr) || (painter->device()->devType() == QInternal::Printer);
			record = GetCurrentRecordForView1();
		}

		// 渲染场景
		p_Scene1->render(painter);

		// 如果是打印机，再绘制比例尺
		if (isPrinter && record.mode_id != 0) {
			DrawScaleBarInPainter(painter, ui->graphicsView_1, p_Scene1, GetCurrentRecordForView1());
		}
	}

	if (p_Scene2 && ui->graphicsView_2->isVisible()) {
		// 先检查设备类型
		bool isPrinter = false;
		ExamRecord record;
		if (painter->device()) {
			QPrinter* printer = dynamic_cast<QPrinter*>(painter->device());
			isPrinter = (printer != nullptr) || (painter->device()->devType() == QInternal::Printer);
			record = GetCurrentRecordForView2();
		}

		// 渲染场景
		p_Scene2->render(painter);

		// 如果是打印机，再绘制比例尺
		if (isPrinter && record.mode_id != 0) {
			DrawScaleBarInPainter(painter, ui->graphicsView_2, p_Scene2, GetCurrentRecordForView2());
		}
	}

	// 确保坐标轴视图也正确渲染
	if (ui->graphicsView_Axes1->isVisible()) {
		ui->graphicsView_Axes1->render(painter);
	}

	if (ui->graphicsView_Axes2->isVisible()) {
		ui->graphicsView_Axes2->render(painter);
	}

}

void ReportTiffView::SetPatientInfoDialog(const ExamRecord& record, const ExamReport& report)
{
	m_Record = record;
	m_Report = report;
}

void ReportTiffView::SetDoubleInfoDialog(std::vector<ExamRecord> recordVec)
{
	m_DoubleRecordVec = recordVec;
}

void ReportTiffView::SetRanDomInfoDialog(std::vector<ExamRecord> recordVec)
{
	m_RanDomRecordVec = recordVec;
}

void ReportTiffView::DrawPrintAxes(const QStringList& strList)
{
	ExamItem examItem;
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (itemPtr != nullptr) {
		examItem = *itemPtr;
	}
	bool averagingMode = (examItem.exam_item_id == 5 || examItem.mode == "single" || examItem.mode == "cross" || examItem.mode == "scatter" || examItem.mode == "grid" );
	if (averagingMode)
	{
		//绘制单眼坐标轴以及厚度趋势图
		if (m_ComBoxIndex == 1)
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
			//厚度趋势表
			if (strList.size() > 1)
			{
				if (item)
				{
					auto length = item->length_a;
					auto xM = length / 20;
					ui->graphicsView_Axes1->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
					if (length != 0)
					{
						ui->graphicsView_Axes1->AddCustomAxes();
					}
				}
			}
			else
			{
				if (item)
				{
					auto length = item->length_a;
					auto xM = length / 20;
					ui->graphicsView_Axes1->SetAxesInfomation(1000, 184, 36, 24, 5, 50, 23, xM, 100);
					if (length != 0)
					{
						ui->graphicsView_Axes1->AddCustomAxes();
					}
				}
			}

			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes2->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes2->AddCustomAxes();
				}
			}

			//分层趋势曲线
			//if (m_DelaminationStatus == Qt::Checked)
			//{
			auto DataVec = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString()+ "/LayerSeg/layerseg.bin");
			if (!DataVec.empty())
			{
				for (int i = 0; i < strList.size(); i++)
				{
					QString filePath = strList[i];
					int originalIndexForLayer = -1;

					// 检查是否为平均图像文件
					if (filePath.contains("averaged_", Qt::CaseInsensitive))
					{
						// 从文件路径中提取 processedIndex 和窗口大小
						QFileInfo fileInfo(filePath);
						QString fileName = fileInfo.fileName();
						QString nameWithoutSuffix = fileName.left(fileName.length() - fileInfo.suffix().length() - 1);

						// 使用正则表达式提取 averaged_(\d+)_(\d+)
						QRegularExpression regex(R"(averaged_(\d+)_(\d+))");
						QRegularExpressionMatch match = regex.match(nameWithoutSuffix);

						if (match.hasMatch())
						{
							bool ok1, ok2;
							int processedIndex = match.captured(1).toInt(&ok1);
							int windowSize = match.captured(2).toInt(&ok2);

							if (ok1 && ok2 && processedIndex >= 0)
							{
								// 计算原始图像索引列表
								const ExamItem* examItemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
								QList<int> originalIndices;
								if (examItemPtr)
								{
									originalIndices = CalculateOriginalIndicesForReport(processedIndex, windowSize, examItemPtr->num_bscan, examItemPtr->bscan_repeat, DataVec.size());
								}

								if (!originalIndices.isEmpty())
								{
									// 使用中心索引
									int centerIndex = originalIndices.size() / 2;
									originalIndexForLayer = originalIndices[centerIndex];
								}
							}
						}
					}
					else
					{
						// 非平均模式：直接使用文件路径中的数字
						originalIndexForLayer = GetFilePathNumber(filePath);
					}

					// 验证索引有效性
					if (originalIndexForLayer >= 0 && originalIndexForLayer < DataVec.size())
					{
						auto data = DataVec[originalIndexForLayer];
						// 绘制厚度趋势图
						std::vector<int> Thickness;
						// 最上层
						auto ILM = data[ui->graphicsView_Axes1->GetFirstComboxCurrentIndex()];
						// 最下层
						auto BM = data[ui->graphicsView_Axes1->GetSecondComboxCurrentIndex()];

						for (int j = 0; j < ILM.size(); j++)
						{
							auto Distance = std::abs(BM[j] - ILM[j]) * 0.0033 * 1000;
							Thickness.push_back(Distance);
						}

						if (i == 0)
						{
							ui->graphicsView_Axes1->SetThicknessVec(Thickness);
							ui->graphicsView_Axes1->DrawCustomTrendGraph();
							ui->graphicsView_Axes1->SetAllThicknessVec(data);
						}
						else if (i == 1)
						{
							ui->graphicsView_Axes2->SetThicknessVec(Thickness);
							ui->graphicsView_Axes2->DrawCustomTrendGraph();
							ui->graphicsView_Axes2->SetAllThicknessVec(data);
						}
					}
				}
				//	}
			}
		}
		if (m_DelaminationStatus == Qt::Checked)
		{
			// 优先使用主界面的分层线数据
			if (!m_MainWindowLayerData.empty())
			{
				for (int i = 0; i < strList.size(); i++)
				{
					QString filePath = strList[i];
					int originalIndexForLayer = -1;

					if (filePath.contains("averaged_", Qt::CaseInsensitive))
					{
						// 同样的处理逻辑
						QFileInfo fileInfo(filePath);
						QString fileName = fileInfo.fileName();
						QString nameWithoutSuffix = fileName.left(fileName.length() - fileInfo.suffix().length() - 1);

						QRegularExpression regex(R"(averaged_(\d+)_(\d+))");
						QRegularExpressionMatch match = regex.match(nameWithoutSuffix);

						if (match.hasMatch())
						{
							bool ok1, ok2;
							int processedIndex = match.captured(1).toInt(&ok1);
							int windowSize = match.captured(2).toInt(&ok2);

							if (ok1 && ok2 && processedIndex >= 0)
							{
								const ExamItem* examItemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
								QList<int> originalIndices;
								if (examItemPtr)
								{
									originalIndices = CalculateOriginalIndicesForReport(processedIndex, windowSize, examItemPtr->num_bscan, examItemPtr->bscan_repeat, m_MainWindowLayerData.size());
								}

								if (!originalIndices.isEmpty())
								{
									int centerIndex = originalIndices.size() / 2;
									originalIndexForLayer = originalIndices[centerIndex];
								}
							}
						}
					}
					else
					{
						originalIndexForLayer = GetFilePathNumber(filePath);
					}

					if (originalIndexForLayer >= 0 && originalIndexForLayer < m_MainWindowLayerData.size())
					{
						auto data = m_MainWindowLayerData[originalIndexForLayer];
						if (i == 0)
						{
							SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
						}
						else if (i == 1)
						{
							SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
						}
					}
				}
			}
			else
			{
				// 从文件读取（保持原有逻辑）
				auto DataVec = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
				if (!DataVec.empty())
				{
					for (int i = 0; i < strList.size(); i++)
					{
						QString filePath = strList[i];
						int originalIndexForLayer = -1;

						if (filePath.contains("averaged_", Qt::CaseInsensitive))
						{
							// 同样的处理逻辑
							QFileInfo fileInfo(filePath);
							QString fileName = fileInfo.fileName();
							QString nameWithoutSuffix = fileName.left(fileName.length() - fileInfo.suffix().length() - 1);

							QRegularExpression regex(R"(averaged_(\d+)_(\d+))");
							QRegularExpressionMatch match = regex.match(nameWithoutSuffix);

							if (match.hasMatch())
							{
								bool ok1, ok2;
								int processedIndex = match.captured(1).toInt(&ok1);
								int windowSize = match.captured(2).toInt(&ok2);

								if (ok1 && ok2 && processedIndex >= 0)
								{
									const ExamItem* examItemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
									QList<int> originalIndices;
									if (examItemPtr)
									{
										originalIndices = CalculateOriginalIndicesForReport(processedIndex, windowSize, examItemPtr->num_bscan, examItemPtr->bscan_repeat, DataVec.size());
									}

									if (!originalIndices.isEmpty())
									{
										int centerIndex = originalIndices.size() / 2;
										originalIndexForLayer = originalIndices[centerIndex];
									}
								}
							}
						}
						else
						{
							originalIndexForLayer = GetFilePathNumber(filePath);
						}

						if (originalIndexForLayer >= 0 && originalIndexForLayer < DataVec.size())
						{
							auto data = DataVec[originalIndexForLayer];
							if (i == 0)
							{
								SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
							}
							else if (i == 1)
							{
								SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
							}
						}
					}
				}
			}
		}
	}
	else
	{
		//绘制单眼坐标轴以及厚度趋势图
		if (m_ComBoxIndex == 1)
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
			//厚度趋势表
			if (strList.size() > 1)
			{
				if (item)
				{
					auto length = item->length_a;
					auto xM = length / 20;
					ui->graphicsView_Axes1->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
					if (length != 0)
					{
						ui->graphicsView_Axes1->AddCustomAxes();
					}
				}
			}
			else
			{
				if (item)
				{
					auto length = item->length_a;
					auto xM = length / 20;
					ui->graphicsView_Axes1->SetAxesInfomation(1000, 184, 36, 24, 5, 50, 23, xM, 100);
					if (length != 0)
					{
						ui->graphicsView_Axes1->AddCustomAxes();
					}
				}
			}

			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes2->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes2->AddCustomAxes();
				}
			}

			//分层趋势曲线
			//if (m_DelaminationStatus == Qt::Checked)
			//{
			auto DataVec = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
			if (!DataVec.empty())
			{
				for (int i = 0; i < strList.size(); i++)
				{
					int index = GetFilePathNumber(strList[i]);
					//分层线
					auto data = DataVec[index];
					//绘制厚度趋势图
					std::vector<int> Thickness;
					//最上面层
					auto ILM = data[ui->graphicsView_Axes1->GetFirstComboxCurrentIndex()];
					//最下面层
					auto BM = data[ui->graphicsView_Axes1->GetSecondComboxCurrentIndex()];

					for (int j = 0; j < ILM.size(); j++)
					{
						auto Distance = std::abs(BM[j] - ILM[j]) * 0.0033 * 1000;
						Thickness.push_back(Distance);
					}

					if (i == 0)
					{
						ui->graphicsView_Axes1->SetThicknessVec(Thickness);
						ui->graphicsView_Axes1->DrawCustomTrendGraph();
						ui->graphicsView_Axes1->SetAllThicknessVec(data);
						//SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
					}
					else if (i == 1)
					{
						ui->graphicsView_Axes2->SetThicknessVec(Thickness);
						ui->graphicsView_Axes2->DrawCustomTrendGraph();
						ui->graphicsView_Axes2->SetAllThicknessVec(data);
						//SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
					}
				}
				//	}
			}
		}
		if (m_DelaminationStatus == Qt::Checked)
		{
			// 优先使用主界面的分层线数据
			if (!m_MainWindowLayerData.empty())
			{
				for (int i = 0; i < strList.size(); i++)
				{
					int index = GetFilePathNumber(strList[i]);
					if (index >= 0 && index < m_MainWindowLayerData.size())
					{
						auto data = m_MainWindowLayerData[index];
						if (i == 0)
						{
							SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
						}
						else if (i == 1)
						{
							SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
						}
					}
				}
			}
			else
			{
				// 从文件读取（保持原有逻辑）
				auto DataVec = LayerHandle::GetLayerSegData(m_Record.original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
				if (!DataVec.empty())
				{
					for (int i = 0; i < strList.size(); i++)
					{
						int index = GetFilePathNumber(strList[i]);
						if (index >= 0 && index < DataVec.size())
						{
							auto data = DataVec[index];
							if (i == 0)
							{
								SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
							}
							else if (i == 1)
							{
								SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
							}
						}
					}
				}
			}
		}
	}
}

void ReportTiffView::DrawDoublePrintAxes(const QStringList& strList1, const QStringList& strList2)
{
	//绘制双眼坐标轴以及厚度趋势图
	if (m_ComBoxIndex == 1)
	{
		//分层趋势表（坐标轴）
		if (strList1.size() >= 1)
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_DoubleRecordVec[0].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes1->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes1->AddCustomAxes();
				}
			}
		}
		else
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_DoubleRecordVec[0].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes1->SetAxesInfomation(1000, 184, 36, 24, 5, 50, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes1->AddCustomAxes();
				}
			}
		}

		if (strList2.size() >= 1)
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_DoubleRecordVec[1].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes2->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes2->AddCustomAxes();
				}
			}
		}
		else
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_DoubleRecordVec[1].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes2->SetAxesInfomation(1000, 184, 36, 24, 5, 50, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes2->AddCustomAxes();
				}
			}
		}
		//表中绘制分层趋势曲线
		auto DataVec1 = LayerHandle::GetLayerSegData(m_DoubleRecordVec[0].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
		auto DataVec2 = LayerHandle::GetLayerSegData(m_DoubleRecordVec[1].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
		if (!DataVec1.empty() && strList1.size() >= 1)
		{
			int index = GetFilePathNumber(strList1[0]);
			auto data = DataVec1[index];
			std::vector<int> Thickness;
			auto ILM = data[ui->graphicsView_Axes1->GetFirstComboxCurrentIndex()];
			auto BM = data[ui->graphicsView_Axes1->GetSecondComboxCurrentIndex()];

			for (int j = 0; j < ILM.size(); j++)
			{
				auto Distance = std::abs(BM[j] - ILM[j]) * 0.0033 * 1000;
				Thickness.push_back(Distance);
			}

			ui->graphicsView_Axes1->SetThicknessVec(Thickness);
			ui->graphicsView_Axes1->DrawCustomTrendGraph();
			ui->graphicsView_Axes1->SetAllThicknessVec(data);
		}

		if (!DataVec2.empty() && strList2.size() >= 1)
		{
			int index = GetFilePathNumber(strList2[0]);
			auto data = DataVec2[index];
			std::vector<int> Thickness;
			auto ILM = data[ui->graphicsView_Axes2->GetFirstComboxCurrentIndex()];
			auto BM = data[ui->graphicsView_Axes2->GetSecondComboxCurrentIndex()];

			for (int j = 0; j < ILM.size(); j++)
			{
				auto Distance = std::abs(BM[j] - ILM[j]) * 0.0033 * 1000;
				Thickness.push_back(Distance);
			}

			ui->graphicsView_Axes2->SetThicknessVec(Thickness);
			ui->graphicsView_Axes2->DrawCustomTrendGraph();
			ui->graphicsView_Axes2->SetAllThicknessVec(data);
		}
	}
	// 根据复选框状态是否显示图像分层线
	if (m_DelaminationStatus == Qt::Checked)
	{
		/*
		// 优先使用主界面的分层线数据
		if (!m_MainWindowLayerData.empty())
		{
			if (strList1.size() >= 1 && !m_MainWindowLayerData.empty())
			{
				int index = GetFilePathNumber(strList1[0]);
				if (index >= 0 && index < m_MainWindowLayerData.size())
				{
					auto data = m_MainWindowLayerData[index];
					SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
				}
			}

			if (strList2.size() >= 1 && !m_MainWindowLayerData.empty())
			{
				int index = GetFilePathNumber(strList2[0]);
				if (index >= 0 && index < m_MainWindowLayerData.size())
				{
					auto data = m_MainWindowLayerData[index];
					SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
				}
			}
		}
		else
		{
		*/

			// 从文件读取
			auto DataVec1 = LayerHandle::GetLayerSegData(m_DoubleRecordVec[0].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
			auto DataVec2 = LayerHandle::GetLayerSegData(m_DoubleRecordVec[1].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");

			if (!DataVec1.empty() && strList1.size() >= 1)
			{
				int index = GetFilePathNumber(strList1[0]);
				if (index >= 0 && index < DataVec1.size())
				{
					auto data = DataVec1[index];
					SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
				}
			}

			if (!DataVec2.empty() && strList2.size() >= 1)
			{
				int index = GetFilePathNumber(strList2[0]);
				if (index >= 0 && index < DataVec2.size())
				{
					auto data = DataVec2[index];
					SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
				}
			}
		//}
	}
}

void ReportTiffView::DrawRanDomPrintAxes(const QStringList& strList1, const QStringList& strList2)
{
	//绘制随访坐标轴以及厚度趋势图
	if (m_ComBoxIndex == 1)
	{
		//分层趋势表（坐标轴）
		if (strList1.size() >= 1)
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_RanDomRecordVec[0].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes1->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes1->AddCustomAxes();
				}
			}
		}
		else
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_RanDomRecordVec[0].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes1->SetAxesInfomation(1000, 184, 36, 24, 5, 50, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes1->AddCustomAxes();
				}
			}
		}

		if (strList2.size() >= 1)
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_RanDomRecordVec[1].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes2->SetAxesInfomation(480, 184, 32, 24, 5, 24, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes2->AddCustomAxes();
				}
			}
		}
		else
		{
			auto item = ExamItemManager::GetInstance()->getExamItemById(m_RanDomRecordVec[1].mode_id);
			if (item)
			{
				auto length = item->length_a;
				auto xM = length / 20;
				ui->graphicsView_Axes2->SetAxesInfomation(1000, 184, 36, 24, 5, 50, 23, xM, 100);
				if (length != 0)
				{
					ui->graphicsView_Axes2->AddCustomAxes();
				}
			}
		}
		//表中绘制分层趋势曲线
		auto DataVec1 = LayerHandle::GetLayerSegData(m_RanDomRecordVec[0].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
		auto DataVec2 = LayerHandle::GetLayerSegData(m_RanDomRecordVec[1].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
		if (!DataVec1.empty() && strList1.size() >= 1)
		{
			int index = GetFilePathNumber(strList1[0]);
			auto data = DataVec1[index];
			std::vector<int> Thickness;
			auto ILM = data[ui->graphicsView_Axes1->GetFirstComboxCurrentIndex()];
			auto BM = data[ui->graphicsView_Axes1->GetSecondComboxCurrentIndex()];

			for (int j = 0; j < ILM.size(); j++)
			{
				auto Distance = std::abs(BM[j] - ILM[j]) * 0.0033 * 1000;
				Thickness.push_back(Distance);
			}

			ui->graphicsView_Axes1->SetThicknessVec(Thickness);
			ui->graphicsView_Axes1->DrawCustomTrendGraph();
			ui->graphicsView_Axes1->SetAllThicknessVec(data);
		}

		if (!DataVec2.empty() && strList2.size() >= 1)
		{
			int index = GetFilePathNumber(strList2[0]);
			auto data = DataVec2[index];
			std::vector<int> Thickness;
			auto ILM = data[ui->graphicsView_Axes2->GetFirstComboxCurrentIndex()];
			auto BM = data[ui->graphicsView_Axes2->GetSecondComboxCurrentIndex()];

			for (int j = 0; j < ILM.size(); j++)
			{
				auto Distance = std::abs(BM[j] - ILM[j]) * 0.0033 * 1000;
				Thickness.push_back(Distance);
			}

			ui->graphicsView_Axes2->SetThicknessVec(Thickness);
			ui->graphicsView_Axes2->DrawCustomTrendGraph();
			ui->graphicsView_Axes2->SetAllThicknessVec(data);
		}
	}

	// 根据复选框状态是否显示图像分层线
	if (m_DelaminationStatus == Qt::Checked)
	{
		/*
		// 优先使用主界面的分层线数据
		if (!m_MainWindowLayerData.empty())
		{
			if (strList1.size() >= 1 && !m_MainWindowLayerData.empty())
			{
				int index = GetFilePathNumber(strList1[0]);
				if (index >= 0 && index < m_MainWindowLayerData.size())
				{
					auto data = m_MainWindowLayerData[index];
					SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
				}
			}

			if (strList2.size() >= 1 && !m_MainWindowLayerData.empty())
			{
				int index = GetFilePathNumber(strList2[0]);
				if (index >= 0 && index < m_MainWindowLayerData.size())
				{
					auto data = m_MainWindowLayerData[index];
					SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
				}
			}
		}
		else
		{
		*/
			// 从文件读取
			auto DataVec1 = LayerHandle::GetLayerSegData(m_RanDomRecordVec[0].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");
			auto DataVec2 = LayerHandle::GetLayerSegData(m_RanDomRecordVec[1].original_file_path.toStdString() + "/LayerSeg/layerseg.bin");

			if (!DataVec1.empty() && strList1.size() >= 1)
			{
				int index = GetFilePathNumber(strList1[0]);
				if (index >= 0 && index < DataVec1.size())
				{
					auto data = DataVec1[index];
					SetPrintLayerLine(data, p_Scene1, ui->graphicsView_1);
				}
			}

			if (!DataVec2.empty() && strList2.size() >= 1)
			{
				int index = GetFilePathNumber(strList2[0]);
				if (index >= 0 && index < DataVec2.size())
				{
					auto data = DataVec2[index];
					SetPrintLayerLine(data, p_Scene2, ui->graphicsView_2);
				}
			}
		//}
	}
}

void ReportTiffView::SetPrintLayerLine(std::vector<std::vector<int>> indexVec, QGraphicsScene* scene, QGraphicsView* view)
{
	if (indexVec.empty())
		return;

	// 清除现有分层线
	ClearLayerLine(scene);

	// 获取颜色配置
	QDomDocument doc;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
	auto color1 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet1");
	auto color2 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet2");
	auto color3 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet3");
	auto color4 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet4");
	auto color5 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet5");
	auto color6 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet6");

	//从配置文件获取颜色
	QList<QColor> lineColor;
	auto list1 = QString::fromStdString(color1).split(".");
	if (list1.size() >= 3) {
		QColor layercolor1(list1[0].toInt(), list1[1].toInt(), list1[2].toInt());
		lineColor.push_back(layercolor1);
	}

	auto list2 = QString::fromStdString(color2).split(".");
	if (list2.size() >= 3) {

		QColor layercolor2(list2[0].toInt(), list2[1].toInt(), list2[2].toInt());
		lineColor.push_back(layercolor2);
	}

	auto list3 = QString::fromStdString(color3).split(".");
	if (list3.size() >= 3) {
		QColor layercolor3(list3[0].toInt(), list3[1].toInt(), list3[2].toInt());
		lineColor.push_back(layercolor3);
	}

	auto list4 = QString::fromStdString(color4).split(".");
	if (list4.size() >= 3) {
		QColor layercolor4(list4[0].toInt(), list4[1].toInt(), list4[2].toInt());
		lineColor.push_back(layercolor4);
	}

	auto list5 = QString::fromStdString(color5).split(".");
	if (list5.size() >= 3) {
		QColor layercolor5(list5[0].toInt(), list5[1].toInt(), list5[2].toInt());
		lineColor.push_back(layercolor5);
	}

	auto list6 = QString::fromStdString(color6).split(".");
	if (list6.size() >= 3) {
		QColor layercolor6(list6[0].toInt(), list6[1].toInt(), list6[2].toInt());
		lineColor.push_back(layercolor6);
	}
	
	// 绘制分层线
	for (int i = 0; i < indexVec.size() && i < lineColor.size(); i++)
	{
		if (indexVec[i].empty())
			continue;

		QPainterPath Path;
		Path.moveTo(0, indexVec[i][0]);
		for (int j = 1; j < indexVec[i].size(); j++)
		{
			Path.lineTo(j, indexVec[i][j]);
		}

		auto Item = scene->addPath(Path);
		Item->setZValue(1);//保证分层线在最上层
		QPen pen(lineColor[i]);
		pen.setWidth(2);
		Item->setPen(pen);
	}

	// 更新视图
	view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
	view->viewport()->update();
	
}

void ReportTiffView::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	QTimer::singleShot(10, this, [this]() {
		FitAllViews();
		QApplication::processEvents();

		if (p_ScaleBar1 && p_Scene1 && ui->graphicsView_1->isVisible()) {
			QRect viewGeometry = ui->graphicsView_1->geometry();
			p_ScaleBar1->setGeometry(viewGeometry);
			ExamRecord record = GetCurrentRecordForView1();
			if (record.mode_id != 0) 
			{
				UpdateScaleBar(ui->graphicsView_1, p_Scene1, p_ScaleBar1, record);
			}
		}

		if (p_ScaleBar2 && p_Scene2 && ui->graphicsView_2->isVisible()) {
			QRect viewGeometry = ui->graphicsView_2->geometry();
			p_ScaleBar2->setGeometry(viewGeometry);
			ExamRecord record = GetCurrentRecordForView2();
			if (record.mode_id != 0)
			{
				UpdateScaleBar(ui->graphicsView_2, p_Scene2, p_ScaleBar2, record);
			}
		}
		});
}

bool ReportTiffView::eventFilter(QObject* obj, QEvent* event)
{
	if (event->type() == QEvent::Wheel)
	{
		return true;
	}
	return false;
}

void ReportTiffView::InitWidget()
{
	p_Scene1 = new QGraphicsScene(this);
	ui->graphicsView_1->setScene(p_Scene1);
	p_Scene1->setBackgroundBrush(QColor(20, 20, 20));
	ui->graphicsView_1->viewport()->installEventFilter(this);

	p_Scene2 = new QGraphicsScene(this);
	ui->graphicsView_2->setScene(p_Scene2);
	p_Scene2->setBackgroundBrush(QColor(20, 20, 20));
	ui->graphicsView_2->viewport()->installEventFilter(this);
}

void ReportTiffView::AddSingleTiffShow(const QString& path, QGraphicsScene* scene, QGraphicsView* view)
{
	/*
	//view->setAlignment(Qt::AlignBottom);
	TIFF* oneTiff = TIFFOpen(path.toStdString().c_str(), "r");
	if (!oneTiff)
		return;
	int width, height = 0;
	TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);
	TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);

	QImageReader reader(path);
	if (!reader.canRead())
		return;

	QImage image = reader.read();
	if (image.isNull())
		return;
	
	scene->clear();
	int type = m_ScaleType;
	ExamRecord record = m_Record;

	switch (m_ScaleType)
	{
	case 1:
	{
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto item = scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		scene->setSceneRect(scaledPixmap.rect());
		view->setScene(scene);
		view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
		view->viewport()->update();
	}
	break;
	case 2:
	{
		double imageScaleWidth = 0.0;
		double imageScaleHeight = 0.0;
		auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		if (!examitem)
		{
			ExamItem item;
			imageScaleWidth = item.image_ratio_x;
			imageScaleHeight = item.image_ratio_y;
		}
		else
		{
			imageScaleWidth = examitem->image_ratio_x;
			imageScaleHeight = examitem->image_ratio_y;
		}
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto item = scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		scene->setSceneRect(scaledPixmap.rect());
		view->setScene(scene);
		view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
		view->viewport()->update();
	}
	break;
	case 3: 
	{
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto item = scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		scene->setSceneRect(scaledPixmap.rect());
		view->setScene(scene);
		view->fitInView(scene->sceneRect(), Qt::IgnoreAspectRatio);
		view->viewport()->update();
	}
	break;
	default:
		break;
	}

	view->viewport()->update();
	view->setTransformationAnchor(QGraphicsView::NoAnchor);
	view->setRenderHint(QPainter::Antialiasing, true);
	view->setRenderHint(QPainter::SmoothPixmapTransform, true);
	
	QTimer::singleShot(0, [view, path, scene, type, record]() {
		TIFF* oneTiff = TIFFOpen(path.toStdString().c_str(), "r");
		if (!oneTiff)
			return;
		int width, height = 0;
		TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);
		TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);

		QImageReader reader(path);
		if (!reader.canRead())
			return;

		QImage image = reader.read();
		if (image.isNull())
			return;

		//scene->clear();
		view->setAlignment(Qt::AlignBottom);
		switch (type)
		{
		case 1:
		{
			QPixmap pm = QPixmap::fromImage(image);
			QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
			auto item = scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			scene->setSceneRect(scaledPixmap.rect());
			view->setScene(scene);
			view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
			view->viewport()->update();
		}
		break;
		case 2:
		{
			double imageScaleWidth = 0.0;
			double imageScaleHeight = 0.0;
			auto examitem = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
			if (!examitem)
			{
				ExamItem item;
				imageScaleWidth = item.image_ratio_x;
				imageScaleHeight = item.image_ratio_y;
			}
			else
			{
				imageScaleWidth = examitem->image_ratio_x;
				imageScaleHeight = examitem->image_ratio_y;
			}
			QPixmap pm = QPixmap::fromImage(image);
			QPixmap scaledPixmap = pm.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
			auto item = scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			scene->setSceneRect(scaledPixmap.rect());
			view->setScene(scene);
			view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
			view->viewport()->update();
		}
		break;
		case 3:
		{
			QPixmap pm = QPixmap::fromImage(image);
			QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
			auto item = scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			scene->setSceneRect(scaledPixmap.rect());
			view->setScene(scene);
			view->fitInView(scene->sceneRect(), Qt::IgnoreAspectRatio);
			view->viewport()->update();
		}
		break;
		default:
			break;
		}
		view->viewport()->update();
	});*/
loadTiffAndScale(path, scene, view);
view->setAlignment(Qt::AlignBottom); // 仅保留差异化逻辑
	
}

void ReportTiffView::HideViewShow(const int& size)
{
	ui->graphicsView_1->setVisible(size >= 1);
	if (size >= 1 && m_ComBoxIndex == 1)
		ui->graphicsView_Axes1->setVisible(true);
	else
		ui->graphicsView_Axes1->setVisible(false);

	ui->graphicsView_2->setVisible(size >= 2);
	if (size >= 2 && m_ComBoxIndex == 1)
		ui->graphicsView_Axes2->setVisible(true);
	else
		ui->graphicsView_Axes2->setVisible(false);
	
	/*if(m_ShouldPrint3DModel)
		ui->graphicsView_Axes2->setVisible(false);*/
}

void ReportTiffView::HideViewShow(const int& size1, const int& size2)
{
	ui->graphicsView_1->setVisible(size1 >= 1);
	if (size1 >= 1 && m_ComBoxIndex == 1)
		ui->graphicsView_Axes1->setVisible(true);
	else
		ui->graphicsView_Axes1->setVisible(false);

	ui->graphicsView_2->setVisible(size2 >= 1);
	if (size2 >= 1 && m_ComBoxIndex == 1)
		ui->graphicsView_Axes2->setVisible(true);
	else
		ui->graphicsView_Axes2->setVisible(false);
}

void ReportTiffView::SetDelaminationStatus(Qt::CheckState state)
{
	m_DelaminationStatus = state;
}

void ReportTiffView::FitAllViews()
{
	if (ui->graphicsView_1->scene())
	{
		switch (m_ScaleType)
		{
		case 1:ui->graphicsView_1->fitInView(p_Scene1->sceneRect(), Qt::KeepAspectRatio); break;
		case 2:ui->graphicsView_1->fitInView(p_Scene1->sceneRect(), Qt::KeepAspectRatioByExpanding); break;
		case 3:ui->graphicsView_1->fitInView(p_Scene1->sceneRect(), Qt::IgnoreAspectRatio); break;
		default:
			break;
		}
		ui->graphicsView_1->viewport()->update();
	}

	if ( ui->graphicsView_2->scene())
	{
		switch (m_ScaleType)
		{
		case 1:ui->graphicsView_2->fitInView(p_Scene2->sceneRect(), Qt::KeepAspectRatio);	break;
		case 2:ui->graphicsView_2->fitInView(p_Scene2->sceneRect(), Qt::KeepAspectRatioByExpanding);break;
		case 3:ui->graphicsView_2->fitInView(p_Scene2->sceneRect(), Qt::IgnoreAspectRatio);break;
		default:
			break;
		}
		ui->graphicsView_2->viewport()->update();
	}	
}

void ReportTiffView::ClearLayerLine(QGraphicsScene* scene)
{
	/*auto items = scene->items();
	for (auto& item : items)
	{
		if (item->type() == QGraphicsPathItem::Type)
		{
			scene->removeItem(item);
			delete item;
			item = nullptr;
		}
	}*/
	if (!scene) return;
	// 遍历副本，避免迭代中修改场景
	QList<QGraphicsItem*> items = scene->items();
	for (QGraphicsItem* item : items) {
		if (item->type() == QGraphicsPathItem::Type) {
			scene->removeItem(item);
			delete item; // 仅删除场景已移除的项，安全无风险
		}
	}

}

int ReportTiffView::GetFilePathNumber(QString filepath)
{
	int number = -1;
	QStringList parts = filepath.split('/').last().split('.');
	if (parts.size() >= 1)
	{
		QString numberStr = parts[0];
		number = numberStr.toInt();
	}
	return number;
}

bool ReportTiffView::loadTiffAndScale(const QString& path, QGraphicsScene* scene, QGraphicsView* view)
{
	// 一次读取 TIFF 宽高和图像数据（避免重复 IO）
	QImageReader reader(path);
	if (!reader.canRead()) {
		QMessageBox::warning(this, "错误", "无法读取 TIFF 文件：" + path);
		return false;
	}
	// 获取宽高（无需单独调用 TIFFOpen）
	QSize imageSize = reader.size();
	if (imageSize.isEmpty()) {
		QMessageBox::warning(this, "错误", "TIFF 文件尺寸无效：" + path);
		return false;
	}
	int width = imageSize.width();
	int height = imageSize.height();

	// 保存图像原始高度
	if (scene == p_Scene1)
	{
		m_OriginalImageHeight1 = height;
	}
	else if (scene == p_Scene2)
	{
		m_OriginalImageHeight2 = height;
	}

	// 读取图像
	QImage image = reader.read();
	if (image.isNull()) {
		QMessageBox::warning(this, "错误", "TIFF 文件损坏：" + path);
		return false;
	}

	// 按缩放模式处理
	QPixmap pm = QPixmap::fromImage(image);
	QPixmap scaledPixmap;
	Qt::AspectRatioMode aspectMode = Qt::IgnoreAspectRatio;
	switch (m_ScaleType) {
	case 1: aspectMode = Qt::KeepAspectRatio; break;
	case 2: { // 物理缩放：按检查项比例
		auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		double scaleW = examitem ? examitem->image_ratio_x : 1.0;
		double scaleH = examitem ? examitem->image_ratio_y : 1.0;
		scaledPixmap = pm.scaled(width * scaleW, height * scaleH, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		break;
	}
	case 3: aspectMode = Qt::IgnoreAspectRatio; break;
	default: aspectMode = Qt::KeepAspectRatio; break;
	}
	if (m_ScaleType != 2) { // 非物理缩放，用统一逻辑
		scaledPixmap = pm.scaled(width, height, aspectMode, Qt::SmoothTransformation);
	}

	// 更新场景
	scene->clear();
	auto item = scene->addPixmap(scaledPixmap);
	item->setTransformationMode(Qt::SmoothTransformation);
	scene->setSceneRect(scaledPixmap.rect());
	view->setScene(scene);
	view->fitInView(scene->sceneRect(), aspectMode);
	view->viewport()->update();

	// 更新比例尺-------------------------------
	if (scene == p_Scene1 && p_ScaleBar1)
	{
		ExamRecord record = GetCurrentRecordForView1();
		if (record.mode_id != 0) 
		{
			UpdateScaleBar(view, scene, p_ScaleBar1, record);
		}
	}
	else if (scene == p_Scene2 && p_ScaleBar2)
	{
		ExamRecord record = GetCurrentRecordForView2();
		if (record.mode_id != 0) 
		{
			UpdateScaleBar(view, scene, p_ScaleBar2, record);
		}
	}
	//------------------------------------------

	return true;
}

QList<int> ReportTiffView::CalculateOriginalIndicesForReport(int processedIndex, int windowSize, int numBscan, int bscanRepeat, int originalImageCount)
{
	QList<int> indices;

	if (numBscan <= 0 || bscanRepeat <= 0)
		return indices;

	// 计算组数和每组图像数量
	int groupCount = numBscan;
	int imagesPerGroup = bscanRepeat;

	// 计算每组处理后图像数量
	int processedPerGroup = imagesPerGroup - windowSize + 1;
	if (processedPerGroup < 0)
		processedPerGroup = 0;

	// 确定 processedIndex 属于哪个组
	int currentGroupIndex = 0;
	int accumulatedProcessedCount = 0;

	for (int i = 0; i < groupCount; ++i)
	{
		if (processedIndex < accumulatedProcessedCount + processedPerGroup)
		{
			currentGroupIndex = i;
			break;
		}
		accumulatedProcessedCount += processedPerGroup;
	}

	if (currentGroupIndex >= groupCount)
		return indices;

	// 计算在该组内的相对索引
	int relativeProcessedIndex = processedIndex - accumulatedProcessedCount;

	// 计算该组对应的原始图像索引
	int groupStartIndex = currentGroupIndex * imagesPerGroup;
	for (int i = 0; i < windowSize; ++i)
	{
		int originalIndex = groupStartIndex + relativeProcessedIndex + i;
		if (originalIndex >= groupStartIndex &&
			originalIndex < groupStartIndex + imagesPerGroup &&
			originalIndex < originalImageCount)
		{
			indices.append(originalIndex);
		}
	}

	return indices;
}

void ReportTiffView::SetMainWindowLayerLineData(const std::vector<std::vector<std::vector<int>>>& layerData)
{
	m_MainWindowLayerData = layerData;
}

void ReportTiffView::UpdateScaleBar(QGraphicsView* view, QGraphicsScene* scene, ScaleBarWidget* scaleBar, const ExamRecord& record)
{
if (!scaleBar || !view || !scene || scene->sceneRect().isEmpty()) {
		if (scaleBar) {
			scaleBar->setVisible(false);
		}
		return;
	}

	int viewportWidth = view->viewport()->width();
	int viewportHeight = view->viewport()->height();
	if (viewportHeight <= 0) {
		scaleBar->setVisible(false);
		return;
	}

	// 获取sceneRect在viewport中的实际显示尺寸
	QPointF topLeft = view->mapFromScene(scene->sceneRect().topLeft());
	QPointF bottomRight = view->mapFromScene(scene->sceneRect().bottomRight());

	double displayedSceneHeight = qAbs(bottomRight.y() - topLeft.y());
	double displayedSceneWidth = qAbs(bottomRight.x() - topLeft.x());

	// 获取原始图像高度
	int originalImageHeight = 0;
	if (scene == p_Scene1) {
		originalImageHeight = m_OriginalImageHeight1;
	} else if (scene == p_Scene2) {
		originalImageHeight = m_OriginalImageHeight2;
	}

	if (originalImageHeight <= 0) {
		scaleBar->setVisible(false);
		return;
	}

	// 计算缩放比例
	double verticalScaleRatio = displayedSceneHeight / originalImageHeight;
	double horizontalScaleRatio = displayedSceneWidth / scene->sceneRect().width();

	QRectF sceneRect = scene->sceneRect();
	
	// 获取scene的底部左下角（Scene坐标系）
	QPointF sceneBottomLeft(sceneRect.left(), sceneRect.bottom());
	
	// 转换为viewport坐标
	QPointF viewportBottomLeft = view->mapFromScene(sceneBottomLeft);
	
	// 获取viewport在graphicsView中的位置
	QPoint viewportPos = view->viewport()->pos();
	
	// 计算图像左下角在graphicsView坐标系中的位置
	int imageBottomLeftX = viewportPos.x() + static_cast<int>(viewportBottomLeft.x());
	int imageBottomLeftY = viewportPos.y() + static_cast<int>(viewportBottomLeft.y());
	
	// 边界检查：确保比例尺位置在viewport范围内
	// ScaleBarWidget是相对于graphicsView的，需要考虑viewport的位置
	imageBottomLeftX = qBound(viewportPos.x(), imageBottomLeftX, viewportPos.x() + viewportWidth);
	imageBottomLeftY = qBound(viewportPos.y(), imageBottomLeftY, viewportPos.y() + viewportHeight);
	
	ExamRecord nonConstRecord = record;
	
	QRect viewGeometry = view->geometry();
	scaleBar->setGeometry(viewGeometry);
	
	scaleBar->getRecord(nonConstRecord);
	scaleBar->setImagePositon(imageBottomLeftX, imageBottomLeftY);
	scaleBar->updateScaleBar(verticalScaleRatio, horizontalScaleRatio);
	scaleBar->setVisible(true);
	scaleBar->raise();
}

void ReportTiffView::DrawScaleBarInPainter(QPainter* painter, QGraphicsView* view, QGraphicsScene* scene, const ExamRecord& record)
{
	if (!painter || !view || !scene || scene->sceneRect().isEmpty()) {
		return;
	}

	// 获取viewport在painter中的位置
	QPoint viewPos = view->mapTo(this, QPoint(0, 0));
	painter->save();
	painter->translate(viewPos);

	// 计算缩放比例
	QPointF topLeft = view->mapFromScene(scene->sceneRect().topLeft());
	QPointF bottomRight = view->mapFromScene(scene->sceneRect().bottomRight());

	double displayedSceneHeight = qAbs(bottomRight.y() - topLeft.y());
	double displayedSceneWidth = qAbs(bottomRight.x() - topLeft.x());

	// 获取原始图像高度
	int originalImageHeight = 0;
	if (scene == p_Scene1) {
		originalImageHeight = m_OriginalImageHeight1;
	}
	else if (scene == p_Scene2) {
		originalImageHeight = m_OriginalImageHeight2;
	}

	if (originalImageHeight <= 0) {
		painter->restore();
		return;
	}

	double verticalScaleRatio = displayedSceneHeight / originalImageHeight;
	double horizontalScaleRatio = displayedSceneWidth / scene->sceneRect().width();

	QRectF sceneRect = scene->sceneRect();

	// Scene的底部左下角
	QPointF sceneBottomLeft(sceneRect.left(), sceneRect.bottom());

	// 转换为Viewport坐标
	QPointF viewportBottomLeft = view->mapFromScene(sceneBottomLeft);

	// 获取viewport在graphicsView中的位置
	QPoint viewportPos = view->viewport()->pos();

	// 计算图像左下角在graphicsView坐标系中的位置
	int imageBottomLeftX = viewportPos.x() + static_cast<int>(viewportBottomLeft.x());
	int imageBottomLeftY = viewportPos.y() + static_cast<int>(viewportBottomLeft.y());

	// 边界检查
	int viewportWidth = view->viewport()->width();
	int viewportHeight = view->viewport()->height();
	imageBottomLeftX = qBound(viewportPos.x(), imageBottomLeftX, viewportPos.x() + viewportWidth);
	imageBottomLeftY = qBound(viewportPos.y(), imageBottomLeftY, viewportPos.y() + viewportHeight);

	// 获取ExamItem信息
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
	if (!itemPtr) {
		painter->restore();
		return;
	}
	ExamItem itemImage = *itemPtr;

	// 计算比例尺长度
	constexpr double SCALE_LENGTH_UM = 200.0;
	constexpr double PIXEL_TO_MM = 4.00;
	constexpr int MARGIN = 10;
	constexpr int LINE_WIDTH = 2;
	constexpr int TEXT_OFFSET = 5;

	double originalVerticalPixels = SCALE_LENGTH_UM / 1000.0 / (PIXEL_TO_MM / 1000);
	double verticalLength = originalVerticalPixels * verticalScaleRatio;

	double originalHorizontalPixels = SCALE_LENGTH_UM / 1000.0 / (itemImage.length_a / itemImage.num_ascan);
	double horizontalLength = originalHorizontalPixels * horizontalScaleRatio;

	int startX = imageBottomLeftX + MARGIN;
	int startY = imageBottomLeftY - MARGIN;

	// 边界检查（相对于graphicsView的坐标系）
	QRect viewGeometry = view->geometry();
	int maxX = viewGeometry.width();
	int maxY = viewGeometry.height();

	startX = qBound(MARGIN, startX, maxX - MARGIN);
	startY = qBound(MARGIN, startY, maxY - MARGIN);

	int maxHorizontalLength = maxX - startX - MARGIN;
	int actualHorizontalLength = qMin(static_cast<int>(horizontalLength), maxHorizontalLength);

	int maxVerticalLength = startY - MARGIN;
	int actualVerticalLength = qMin(static_cast<int>(verticalLength), maxVerticalLength);

	// 绘制比例尺
	QPen pen(Qt::white);
	pen.setWidth(LINE_WIDTH);
	painter->setPen(pen);
	painter->setRenderHint(QPainter::Antialiasing, true);

	// 绘制垂直线
	int verticalEndY = startY - actualVerticalLength;
	painter->drawLine(startX, startY, startX, verticalEndY);

	// 绘制水平线
	int horizontalEndX = startX + actualHorizontalLength;
	painter->drawLine(startX, startY, horizontalEndX, startY);

	// 绘制文字
	QFont font = painter->font();
	font.setPointSize(10);
	painter->setFont(font);
	painter->setPen(Qt::white);

	QFontMetrics fm(font);
	QString text = QString::fromLocal8Bit("200μm");
	int textX = startX + static_cast<int>(horizontalLength / 2.0);
	int textY = startY + TEXT_OFFSET - fm.height();

	painter->drawText(textX, textY, text);

	painter->restore();
}

ExamRecord ReportTiffView::GetCurrentRecordForView1()
{
	// 单眼模式
	if (m_Record.mode_id != 0) {
		return m_Record;
	}
	// 双眼模式
	if (!m_DoubleRecordVec.empty() && m_DoubleRecordVec.size() > 0) {
		return m_DoubleRecordVec[0];
	}
	// 随访模式
	if (!m_RanDomRecordVec.empty() && m_RanDomRecordVec.size() > 0) {
		return m_RanDomRecordVec[0];
	}
	static ExamRecord emptyRecord;
	return emptyRecord;  // 返回空记录
}

ExamRecord ReportTiffView::GetCurrentRecordForView2()
{
	// 检查是否存在第二张图
	if (p_Scene2 && !p_Scene2->sceneRect().isEmpty() && m_Record.mode_id != 0)
	{
		return m_Record;
	}
	// 双眼模式
	if (!m_DoubleRecordVec.empty() && m_DoubleRecordVec.size() > 1) {
		return m_DoubleRecordVec[1];
	}
	// 随访模式
	if (!m_RanDomRecordVec.empty() && m_RanDomRecordVec.size() > 1) {
		return m_RanDomRecordVec[1];
	}
	static ExamRecord emptyRecord;
	return emptyRecord;  // 返回空记录
}