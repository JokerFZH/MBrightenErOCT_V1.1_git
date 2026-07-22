#pragma once

#include <QWidget>
#include <QPixmap>
#include <QMenu>
#include <QAction>

#include "../DBControl/Common.h"
#include "DraggableVerticalLineWidget.h"
#include "DrawRectWidget.h"
#include <QGraphicsRectItem>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>

QT_BEGIN_NAMESPACE
namespace Ui { class LargerTiffOperaWidget; };
QT_END_NAMESPACE

class QGraphicsScene;
class ScaleBarWidget;

class LargerTiffOperaWidget : public QWidget
{
	Q_OBJECT
signals:
	void signalAddToPrint();
	void signalRemoveFromPrint();
	void signalClearAllPrint();
	void signalDenoising();
	void signalSelectBoxChanged(bool checked);
	void signalOptimize();

public:
	LargerTiffOperaWidget(QWidget *parent = nullptr);
	~LargerTiffOperaWidget();

public:
	void ResetSelectBoxState(bool checked);
	void LoadTiff(const QString& path);

	void LoadPixmap(const QPixmap& pixmap,bool isCrop = true);

	void RemoveTiff();

	void SetTiffShowType(int type, ExamRecord record,QString path = "");
	void SetRecord(ExamRecord record);

	void SetLayerLine(std::vector<std::vector<int>> layerLine);

	void ClearLayerLine();
	void SetMode(const QString mode);
	void painImageRect(QPixmap& scaledPixmap, const QColor& rectColor);

	DraggableVerticalLineWidget* getVerticalLineWidget() const { return m_LargerTiffOperaWidgetVerticalLine; }
	void UpdateVerticalLinePosition();
	void setVerticalLineVisible(bool visible);
	bool isVerticalLineVisible() const { return m_verticalLineVisible; }
	void SetCrossModeColors(const QColor& rectColor, const QColor& lineColor);
	void SetCrossDualAxisMode(bool enabled);  // 设置 cross 双轴对比模式
	bool isCrossDualAxisMode() const { return m_isCrossDualAxisMode; }
	cv::Rect getRect() { return m_3DAveragedRect; };
	void setLabelName(const QString& name);
	void setLabelVisible(bool visible);
	void setTypeLabel(const QString& text);
	// 根据 m_cropRect 校正分层线坐标
	std::vector<std::vector<int>> AdjustLayerLineForCrop(const std::vector<std::vector<int>>& layerLine) const;
	bool isSelectBoxChecked() { return m_selectBoxChecked; };
	bool HasDisplayImage()const;
	int GetGraphicsViewWidth();
	int getCropYValue() {
		return m_cropRect.y;
	};
protected:
	bool eventFilter(QObject* obj, QEvent* event) override;
	void resizeEvent(QResizeEvent* event) override;

private:
	void InitWidget();
	void UpdateScaleBar();
	void setupVerticalLineRange();   // 仅设置范围，不改变可见性
	cv::Mat QPixmapToMat(const QPixmap& pixmap);
	QPixmap MatToQPixmap(const cv::Mat& mat);

private slots:
	void slotCustomContextMenuRequested(const QPoint& pos);
	void on_pushButton_optimize_clicked();
private:
	Ui::LargerTiffOperaWidget *ui;

	QGraphicsScene* p_Scene;

	int m_type;
	QString m_mode;

	QString m_tiffPath;

	ExamRecord m_Record;

	std::vector<std::vector<int>> m_LayerLine;	// 当前显示用的分层线
	bool m_LayerFlag;

	ScaleBarWidget* p_ScaleBar;
	int m_originalImageHight;
	DraggableVerticalLineWidget* m_LargerTiffOperaWidgetVerticalLine;
	DrawRectWidget* m_LargerTiffOperaWidgetRect;
	QPixmap m_currentScaledPixmap;
	// 保存当前显示的Pixmap图像（用于平均模式）
	QPixmap m_curPixmap;
	bool m_isPixmapMode;
	bool m_verticalLineVisible;  //记录竖线是否应该可见
	bool m_hasVerticalLinePosition;  // 是否已记录过竖线位置
	bool m_isCrossMode;
	QColor m_crossRectColor;
	QColor m_crossLineColor;
	bool m_isCrossDualAxisMode;   // 是否为 id==5 的 cross 双轴对比模式

	cv::Rect m_3DAveragedRect;
	cv::Rect m_singleAveragedRect;
	// 当前自适应模式下的裁剪区域；width<=0 表示未裁剪
	cv::Rect m_cropRect;
	std::vector<std::vector<int>> m_rawLayerLine; // 原始分层线
	QMenu* m_contextMenu = nullptr;
	QAction* m_addPrintAction = nullptr;
	QAction* m_removePrintAction = nullptr;
	QAction* m_clearPrintAction = nullptr;
	QAction* m_denoisingAction = nullptr;
	QAction* m_separatorAction = nullptr;        // 横线分隔
	QAction* m_selectBoxAction = nullptr;        // 选择框 action
	bool m_selectBoxChecked = false;             // 记录选择框状态

};
