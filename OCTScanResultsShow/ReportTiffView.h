#pragma once

#include <QWidget>
#include <QMessageBox>
#include "../DBControl/Common.h"
#include "ReportDetailBase.h"

QT_BEGIN_NAMESPACE
namespace Ui { class ReportTiffView; };
QT_END_NAMESPACE

class QGraphicsScene;
class QGraphicsView;
class ScaleBarWidget;

class ReportTiffView : public ReportDetailBase
{
	Q_OBJECT

public:
	ReportTiffView(QWidget *parent = nullptr);
	~ReportTiffView();

	/*
					//view->SetLabelText(QString::fromUtf8(" "), QString::fromUtf8(" "));
					//view->SetScaleType(1);
					//view->SetPatientInfoDialog(m_Record, m_Report);
					//view->SetComboxIndex(m_ComboxIndex);
					//view->SetDelaminationStatus(m_DelaminationStatus);
					//view->SetMainWindowLayerLineData(m_MainWindowLayerData);
					//
					//// 使用平均图像路径
					//QStringList strList = averagedGroups[i];
					//
					//view->HideViewShow(strList.size());
					//view->AddTiffShow(strList);
					//view->DrawPrintAxes(strList);
*/
	private:

public:
	void AddTiffShow(const QStringList& pathList)  override;
	void SetBackColor(QColor color) override;
	void SetScaleType(int type) override;
	void SetLabelText(const QString& text1, const QString& text2) override;
	void SetReportModeType(int index) override;
	void SetPatientInfoDialog(const ExamRecord& record, const ExamReport& report) override;


	void DrawPrintAxes(const QStringList& strList) override;
	void HideViewShow(const int& size) override;
	void HideViewShow(const int& size1, const int& size2) override;

	void SetDelaminationStatus(Qt::CheckState state) override;
	// 设置主界面的分层线数据
	void SetMainWindowLayerLineData(const std::vector<std::vector<std::vector<int>>>& layerData) override;

	void AddDoubleOrRanDomTiffShow(const QStringList& pathlist1, const QStringList& pathlist2) override;
	void StrongerRender(QPainter* painter) override;

	void SetDoubleInfoDialog(std::vector<ExamRecord> recordVec) override;
	void SetRanDomInfoDialog(std::vector<ExamRecord> recordVec) override;
	void DrawDoublePrintAxes(const QStringList& strList1, const QStringList& strList2) override;
	void DrawRanDomPrintAxes(const QStringList& strList1, const QStringList& strList2) override;

	void SetPrintLayerLine(std::vector<std::vector<int>> indexVec, QGraphicsScene* scene, QGraphicsView* view) override;
protected:
	void resizeEvent(QResizeEvent* event) override;

	bool eventFilter(QObject* obj, QEvent* event) override;

private:
	void InitWidget();

	void AddSingleTiffShow(const QString& path, QGraphicsScene* scene, QGraphicsView* view);

	void FitAllViews();


	void ClearLayerLine(QGraphicsScene* scene);

	int GetFilePathNumber(QString filepath);

	bool loadTiffAndScale(const QString& path, QGraphicsScene* scene, QGraphicsView* view);

	QList<int> CalculateOriginalIndicesForReport(int processedIndex, int windowSize, int numBscan, int bscanRepeat, int originalImageCount);

	// 比例尺部分
	void UpdateScaleBar(QGraphicsView* view, QGraphicsScene* scene, ScaleBarWidget* scaleBar, const ExamRecord& record);
	void DrawScaleBarInPainter(QPainter* painter, QGraphicsView* view, QGraphicsScene* scene, const ExamRecord& record);
	ExamRecord GetCurrentRecordForView1();
	ExamRecord GetCurrentRecordForView2();

private:
	Ui::ReportTiffView *ui;

	QGraphicsScene* p_Scene1;
	QGraphicsScene* p_Scene2;

	std::vector<int> m_SceneVec;

	int m_ScaleType;

	int m_ComBoxIndex;

	ExamReport m_Report;
	ExamRecord m_Record;

	Qt::CheckState m_DelaminationStatus;

	std::vector<ExamRecord> m_DoubleRecordVec;
	std::vector<ExamRecord> m_RanDomRecordVec;
	// 存储主界面的分层线数据
	std::vector<std::vector<std::vector<int>>> m_MainWindowLayerData;

	// 比例尺相关-----------------------
	ScaleBarWidget* p_ScaleBar1;			// graphicsView1
	ScaleBarWidget* p_ScaleBar2;			// graphicsView2
	int m_OriginalImageHeight1;				// view1
	int m_OriginalImageHeight2;				// view2
	//----------------------------------
};
