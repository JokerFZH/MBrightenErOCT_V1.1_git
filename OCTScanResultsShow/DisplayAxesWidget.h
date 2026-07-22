#pragma once

#include <QGraphicsView>
#include "../DBControl/Common.h"

QT_BEGIN_NAMESPACE
namespace Ui { class DisplayAxesWidget; };
QT_END_NAMESPACE

class QGraphicsScene;
class QComboBox;
class QPushButton;
class QSpinBox;
class QLabel;
class DisplayAxesWidget : public QGraphicsView
{
	Q_OBJECT

public:
	DisplayAxesWidget(QWidget *parent = nullptr);
	~DisplayAxesWidget();

public:
	// 设置坐标轴信息（如果没有数据则全部设为0）
	void SetAxesInfomation(const int& xL, const int& yL, const int& xO, const int& yO,
		const int& sL, const int& xSI, const int& ySI, const double& xM, const double& yM);

	// 添加自定义坐标轴
	void AddCustomAxes();

	// 清除自定义坐标轴
	void ClearCustomAxes();

	// 设置厚度趋势图数组
	void SetThicknessVec(std::vector<int> thicknessVec);

	// 绘制厚度趋势图
	void DrawCustomTrendGraph();

	// 设置当前全部厚度
	void SetAllThicknessVec(std::vector<std::vector<int>> allThicknessVec);
	
	// 清除趋势图
	void ClearTrendGraph();

	int GetFirstComboxCurrentIndex();

	int GetSecondComboxCurrentIndex();

	// 判断是否为单线或十字
	void IsAverageMode(bool isAverage);

	void ResetAverageWindowSize();

	void SetAverageWindowSize(int windowSize);

	void ResetShowWidget();

	void SetSpinBoxRange(int maxValue);

signals:
	void signalAverageWindowSizeChanged(int windowSize);

private:
	void widgetShow();
	void widgetHide();

private slots:
	void slotFirstSelectionChanged(int index);

	void slotSecondSelectionChanged(int index);

	void slotSwitchBtnClicked();

	void slot10SwitchBtnClicked();

	void slot20SwitchBtnClicked();

protected:
	void resizeEvent(QResizeEvent* event) override;

private:
	Ui::DisplayAxesWidget *ui;

	QGraphicsScene* p_Scene;

	// x y轴长度
	int m_XLength;
	int m_YLength;
	// x y轴偏移量
	int m_XOffset;
	int m_YOffSet;
	// x y轴刻度长度
	int m_ScaleLength;
	// x y轴每刻度间隔
	int m_XScaleInterVal;
	int m_YScaleInterVal;

	// x y轴坐标轴颜色以及笔
	QColor m_LineColor;
	QPen m_LinePen;

	// x y网格线颜色以及笔
	QColor m_GridColor;
	QPen m_GridPen;

	// x y轴显示数字倍率
	double m_XMagn;
	double m_YMagn;

	// 厚度容器
	std::vector<int> m_ThicknessVec;

	// 全部厚度
	std::vector<std::vector<int>> m_AllThickNessVec;

	// 厚度区域控件 
	QComboBox* p_FirstLayerComboBox;
	QComboBox* p_SecondLayerComboBox;
	QStringList m_ComboBoxText;

	//ExamReport m_Report;

	ExamRecord m_Record;

	//ExamItem m_ExamItem;

	QLabel* p_AverageLabel;
	QSpinBox* p_SwitchSpinBox;
	QPushButton* p_SwitchBtn;
	QPushButton* p_10SwitchBtn;
	QPushButton* p_20SwitchBtn;

	bool m_bShowWidget;
};
