#include "DisplayAxesWidget.h"
#include "ui_DisplayAxesWidget.h"

#include <QGraphicsScene>
#include <QGraphicsLineItem>
#include <QPen>
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>

#include "../DBControl/ExamItemManager.h"

DisplayAxesWidget::DisplayAxesWidget(QWidget* parent)
	: QGraphicsView(parent)
	, ui(new Ui::DisplayAxesWidget())
	, p_Scene(nullptr)
	, m_XLength(0)
	, m_YLength(0)
	, m_XOffset(0)
	, m_YOffSet(0)
	, m_XScaleInterVal(0)
	, m_YScaleInterVal(0)
	, m_ScaleLength(0)
	, m_XMagn(0)
	, m_YMagn(0)
	, p_FirstLayerComboBox(nullptr)
	, p_SecondLayerComboBox(nullptr)
	, p_AverageLabel(nullptr)
	, p_SwitchSpinBox(nullptr)
	, p_SwitchBtn(nullptr)
	, p_10SwitchBtn(nullptr)
	, p_20SwitchBtn(nullptr)
	, m_bShowWidget(false)
{
	ui->setupUi(this);

	this->setFocusPolicy(Qt::NoFocus);

	p_Scene = new QGraphicsScene(this);
	this->setScene(p_Scene);
	p_Scene->setBackgroundBrush(QColor(20, 20, 20));


	m_LineColor.setRgb(118, 120, 129);
	m_LinePen.setColor(m_LineColor);
	m_LinePen.setWidth(2);

	m_GridColor.setRgb(80, 80, 80, 125);
	m_GridPen.setColor(m_GridColor);
	m_GridPen.setStyle(Qt::DashLine);
	m_GridPen.setWidth(1);

	m_ComboBoxText << "ILM" << "IPL" << "OPL" << "ISOS" << "RPE" << "BM";

	p_FirstLayerComboBox = new QComboBox(this);
	p_FirstLayerComboBox->addItems(m_ComboBoxText);
	p_FirstLayerComboBox->setCurrentIndex(0);
	p_FirstLayerComboBox->setMinimumSize(QSize(80, 20));
	p_FirstLayerComboBox->setMaximumSize(QSize(80, 20));
	p_FirstLayerComboBox->setStyleSheet("QComboBox {"
		"color: #f0f0f0;"
		"border: 2px solid #4c4d54;"
		"border-radius: 4px;"
		"background-color: #3f3f3f;"
		"padding-left: 6px;"
		"min-height: 20px;"
		"}"
		"QComboBox:hover,QComboBox:focus{"
		"border: 2px solid #2d99a1;"
		"}"
		"QComboBox::drop-down{"
		"border: none;"
		"background: transparent;"
		"width: 20px;"
		"}"
		"QComboBox::down-arrow{"
		"image: url(:/OCTScanResultsShow/Resource/ComboxDown.png);"
		"width: 14px;"
		"height: 14px;"
		"}"
		"QComboBox QAbstractItemView{"
		"background-color: #343434;"
		"color: #f0f0f0;"
		"selection-background-color: #2d99a1;"
		"selection-color: #ffffff;"
		"border: 1px solid #2d99a1;"
		"border-radius: 4px;"
		"}"
		"QComboBox QAbstractItemView QScrollBar : vertical{"
		"background: #343434;"
		"width: 8px;"
		"margin: 2px 0 2px 0;"
		"border: none;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::handle:vertical{"
		"background: #2d99a1;"
		"border-radius: 4px;"
		"min-height: 20px;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::handle:vertical:pressed{"
		"background: #134447;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::handle : vertical : hover{"
		"background: #37b6bd;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::add-page : vertical,"
		"QComboBox QAbstractItemView QScrollBar::sub-page : vertical{"
		"background: #343434;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::sub-line : vertical,"
		"QComboBox QAbstractItemView QScrollBar::add-line : vertical{"
		"height: 0px"
		"background: none;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::up-arrow : vertical,"
		"QComboBox QAbstractItemView QScrollBar::down-arrow : vertical{"
		"width: 0px;"
		"height: 0px;}"
	);

	p_SecondLayerComboBox = new QComboBox(this);
	p_SecondLayerComboBox->addItems(m_ComboBoxText);
	p_SecondLayerComboBox->setCurrentIndex(5);
	p_SecondLayerComboBox->setMinimumSize(QSize(80, 20));
	p_SecondLayerComboBox->setMaximumSize(QSize(80, 20));
	p_SecondLayerComboBox->setStyleSheet("QComboBox {"
		"color: #f0f0f0;"
		"border: 2px solid #4c4d54;"
		"border-radius: 4px;"
		"background-color: #3f3f3f;"
		"padding-left: 6px;"
		"min-height: 20px;"
		"}"
		"QComboBox:hover,QComboBox:focus{"
		"border: 2px solid #2d99a1;"
		"}"
		"QComboBox::drop-down{"
		"border: none;"
		"background: transparent;"
		"width: 20px;"
		"}"
		"QComboBox::down-arrow{"
		"image: url(:/OCTScanResultsShow/Resource/ComboxDown.png);"
		"width: 14px;"
		"height: 14px;"
		"}"
		"QComboBox QAbstractItemView{"
		"background-color: #343434;"
		"color: #f0f0f0;"
		"selection-background-color: #2d99a1;"
		"selection-color: #ffffff;"
		"border: 1px solid #2d99a1;"
		"border-radius: 4px;"
		"}"
		"QComboBox QAbstractItemView QScrollBar : vertical{"
		"background: #343434;"
		"width: 8px;"
		"margin: 2px 0 2px 0;"
		"border: none;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::handle:vertical{"
		"background: #2d99a1;"
		"border-radius: 4px;"
		"min-height: 20px;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::handle:vertical:pressed{"
		"background: #134447;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::handle : vertical : hover{"
		"background: #37b6bd;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::add-page : vertical,"
		"QComboBox QAbstractItemView QScrollBar::sub-page : vertical{"
		"background: #343434;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::sub-line : vertical,"
		"QComboBox QAbstractItemView QScrollBar::add-line : vertical{"
		"height: 0px"
		"background: none;"
		"}"
		"QComboBox QAbstractItemView QScrollBar::up-arrow : vertical,"
		"QComboBox QAbstractItemView QScrollBar::down-arrow : vertical{"
		"width: 0px;"
		"height: 0px;}"
	);

	// 创建Label控件
	p_AverageLabel = new QLabel(QString::fromLocal8Bit("平均"), this);
	p_AverageLabel->setStyleSheet("color: #767681;");
	p_AverageLabel->setMinimumSize(QSize(40, 20));
	p_AverageLabel->setMaximumSize(QSize(40, 20));

	// 创建SpinBox控件
	p_SwitchSpinBox = new QSpinBox(this);
	p_SwitchSpinBox->setRange(2, 10000);
	p_SwitchSpinBox->setValue(8);
	p_SwitchSpinBox->setMinimumSize(QSize(60, 20));
	p_SwitchSpinBox->setMaximumSize(QSize(60, 20));
	p_SwitchSpinBox->setStyleSheet("QSpinBox {"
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
		"width: 20px;"
		"border: none;"
		"background: transparent;"
		"}"
		"QSpinBox::up-arrow {"
		"image: url(:/OCTScanResultsShow/Resource/ComboxUp.png);"
		"width: 14px;"
		"height: 14px;"
		"}"
		"QSpinBox::down-button {"
		"subcontrol-origin: border;"
		"subcontrol-position: bottom right;"
		"width: 20px;"
		"border: none;"
		"background: transparent;"
		"}"
		"QSpinBox::down-arrow {"
		"image: url(:/OCTScanResultsShow/Resource/ComboxDown.png);"
		"width: 14px;"
		"height: 14px;"
		"}"
		"QSpinBox::up-button:hover,"
		"QSpinBox::down-button:hover {"
		"background-color: #2d99a1;"
		"border-radius: 2px;"
		"}"
	);

	// 创建10张切换按钮
	p_10SwitchBtn = new QPushButton(QString::fromLocal8Bit("10"), this);
	p_10SwitchBtn->setMinimumSize(QSize(50, 20));
	p_10SwitchBtn->setMaximumSize(QSize(50, 20));
	p_10SwitchBtn->setStyleSheet("QPushButton {"
		"color: #f0f0f0;"
		"border: 2px solid #34b6bd;"
		"border-radius: 4px;"
		"background-color: #2d99a1;"
		"min-height: 20px;"
		"}"
		"QPushButton:hover {"
		"border-radius: 4px;;"
		"background-color: #37b6bd;"
		"color: #f0f0f0;"
		"}"
		"QPushButton:pressed {"
		"border - radius: 4px;"
		"background-color: #134447;"
		"}"
	);

	// 创建20张切换按钮
	p_20SwitchBtn = new QPushButton(QString::fromLocal8Bit("20"), this);
	p_20SwitchBtn->setMinimumSize(QSize(50, 20));
	p_20SwitchBtn->setMaximumSize(QSize(50, 20));
	p_20SwitchBtn->setStyleSheet("QPushButton {"
		"color: #f0f0f0;"
		"border: 2px solid #34b6bd;"
		"border-radius: 4px;"
		"background-color: #2d99a1;"
		"min-height: 20px;"
		"}"
		"QPushButton:hover {"
		"border-radius: 4px;;"
		"background-color: #37b6bd;"
		"color: #f0f0f0;"
		"}"
		"QPushButton:pressed {"
		"border - radius: 4px;"
		"background-color: #134447;"
		"}"
	);

	// 创建切换按钮
	p_SwitchBtn = new QPushButton(QString::fromLocal8Bit("确定"), this);
	p_SwitchBtn->setMinimumSize(QSize(50, 20));
	p_SwitchBtn->setMaximumSize(QSize(50, 20));
	p_SwitchBtn->setStyleSheet("QPushButton {"
		"color: #f0f0f0;"
		"border: 2px solid #34b6bd;"
		"border-radius: 4px;"
		"background-color: #2d99a1;"
		"min-height: 20px;"
		"}"
		"QPushButton:hover {"
		"border-radius: 4px;;"
		"background-color: #37b6bd;"
		"color: #f0f0f0;"
		"}"
		"QPushButton:pressed {"
		"border - radius: 4px;"
		"background-color: #134447;"
		"}"
	);

	p_FirstLayerComboBox->hide();
	p_SecondLayerComboBox->hide();
	p_AverageLabel->hide();
	p_SwitchSpinBox->hide();
	p_10SwitchBtn->hide();
	p_20SwitchBtn->hide();
	p_SwitchBtn->hide();

	connect(p_FirstLayerComboBox, &QComboBox::currentIndexChanged, this, &DisplayAxesWidget::slotFirstSelectionChanged);
	connect(p_SecondLayerComboBox, &QComboBox::currentIndexChanged, this, &DisplayAxesWidget::slotSecondSelectionChanged);
	connect(p_SwitchBtn, &QPushButton::clicked, this, &DisplayAxesWidget::slotSwitchBtnClicked);
	connect(p_10SwitchBtn, &QPushButton::clicked, this, &DisplayAxesWidget::slot10SwitchBtnClicked);
	connect(p_20SwitchBtn, &QPushButton::clicked, this, &DisplayAxesWidget::slot20SwitchBtnClicked);
}

DisplayAxesWidget::~DisplayAxesWidget()
{
	delete ui;
}

void DisplayAxesWidget::SetAxesInfomation(const int& xL, const int& yL, const int& xO, const int& yO,
		const int& sL, const int& xSI, const int& ySI, const double& xM, const double& yM)
{
	m_XLength = xL; 
	m_YLength = yL;
	m_XOffset = xO;
	m_YOffSet = yO;
	m_ScaleLength = sL;
	m_XScaleInterVal = xSI;
	m_YScaleInterVal = ySI;
	m_XMagn = xM;
	m_YMagn = yM;
}

void DisplayAxesWidget::AddCustomAxes()
{
	p_Scene->setSceneRect(this->rect());
	p_FirstLayerComboBox->show();
	p_SecondLayerComboBox->show();

	//x轴
	QGraphicsLineItem* xAxis = new QGraphicsLineItem(m_XOffset, m_YLength + m_YOffSet, m_XLength + m_XOffset, m_YLength + m_YOffSet);
	xAxis->setPen(m_LinePen);
	p_Scene->addItem(xAxis);
	//X轴网格线
	for (int i = m_XScaleInterVal; i <= m_XLength; i += m_XScaleInterVal)
	{
		p_Scene->addLine(i + m_XOffset, m_YOffSet, i + m_XOffset, m_YLength + m_YOffSet, m_GridPen);
	}
	//x轴刻度
	for (int i = 0; i <= m_XLength; i += m_XScaleInterVal)
	{
		p_Scene->addLine(i + m_XOffset, m_YLength + m_YOffSet, i + m_XOffset, m_YLength + m_YOffSet + m_ScaleLength, m_LinePen);
		QGraphicsTextItem* label = new QGraphicsTextItem(QString::number(i / m_XScaleInterVal * m_XMagn));
		label->setDefaultTextColor(m_LineColor);
		label->setPos(i + m_XOffset, m_YLength + m_YOffSet);
		p_Scene->addItem(label);
	}

	//y轴
	QGraphicsLineItem* yAxis = new QGraphicsLineItem(m_XOffset, m_YLength + m_YOffSet, m_XOffset, 0 + m_YOffSet);
	yAxis->setPen(m_LinePen);
	p_Scene->addItem(yAxis);
	//Y轴网格线
	for (int y = m_YScaleInterVal; y <= m_YLength; y += m_YScaleInterVal)
	{
		p_Scene->addLine(m_XOffset, m_YLength + m_YOffSet - y, m_XLength + m_XOffset, m_YLength + m_YOffSet - y, m_GridPen);
	}
	//Y轴刻度 
	for (int y = 0; y <= m_YLength; y += m_YScaleInterVal)
	{
		p_Scene->addLine(m_XOffset, m_YLength + m_YOffSet - y, m_XOffset - m_ScaleLength, m_YLength + m_YOffSet - y, m_LinePen);
		QGraphicsTextItem* label = new QGraphicsTextItem(QString::number(y / m_YScaleInterVal * m_YMagn));
		label->setDefaultTextColor(m_LineColor);
		label->setPos(-30 + m_XOffset, m_YLength + m_YOffSet - y - m_ScaleLength);
		p_Scene->addItem(label);
	}

	//添加轴标签
	QGraphicsTextItem* xLabel = new QGraphicsTextItem("mm");
	xLabel->setDefaultTextColor(m_LineColor);
	xLabel->setPos(m_XLength + 5 + m_XOffset, m_YLength + m_YOffSet - m_ScaleLength - 20);
	p_Scene->addItem(xLabel);

	QGraphicsTextItem* yLabel = new QGraphicsTextItem("um");
	yLabel->setDefaultTextColor(m_LineColor);
	yLabel->setPos(m_XOffset, m_YOffSet - 20);
	p_Scene->addItem(yLabel);

	QGraphicsTextItem* AxesLabel = new QGraphicsTextItem(QString::fromLocal8Bit("厚度趋势图"));
	AxesLabel->setDefaultTextColor(m_LineColor);
	AxesLabel->setPos(m_XLength / 2 - 20, m_YLength + m_YOffSet - m_ScaleLength + 22);
	p_Scene->addItem(AxesLabel);

	// ================== 底部 QWidget 控件布局==================
	int baseY = m_YLength + m_YOffSet - m_ScaleLength + 22;

	// 第一行：两个下拉框
	int firstComboX = m_XLength / 2 - 20 + 60 + 10;
	int secondComboX = firstComboX + 80 + 10;

	p_FirstLayerComboBox->setGeometry(firstComboX, baseY, 80, 20);
	p_FirstLayerComboBox->show();

	p_SecondLayerComboBox->setGeometry(secondComboX, baseY, 80, 20);
	p_SecondLayerComboBox->show();

	// 判断是否为紧凑模式：宽度较小时平均控件换到第二行
	bool isCompact = (m_XLength <= 400);
	int avgY = isCompact ? (baseY + 25) : baseY;   // 第二行下移 25px
	int startX = 0;

	if (isCompact)
	{
		// 紧凑模式：平均控件整体在绘图区域居中
		// 40 + 5 + 50 + 5 + 50 + 5 + 60 + 5 + 50 = 270
		int totalWidth = 270;
		startX = m_XOffset + (m_XLength - totalWidth) / 2;
		if (startX < m_XOffset) startX = m_XOffset + 5; // 保护性边界
	}
	else
	{
		// 标准模式（1240宽）：放在第一行，紧跟第二个下拉框
		startX = secondComboX + 80 + 170;
	}

	// 平均 Label
	p_AverageLabel->setGeometry(startX, avgY, 40, 20);

	// 10 按钮
	int btn10X = startX + 40 + 5;
	p_10SwitchBtn->setGeometry(btn10X, avgY, 50, 20);

	// 20 按钮
	int btn20X = btn10X + 50 + 5;
	p_20SwitchBtn->setGeometry(btn20X, avgY, 50, 20);

	// SpinBox
	int spinX = btn20X + 50 + 5;
	p_SwitchSpinBox->setGeometry(spinX, avgY, 60, 20);

	// 确定按钮
	int btnOkX = spinX + 60 + 5;
	p_SwitchBtn->setGeometry(btnOkX, avgY, 50, 20);

	// 根据平均模式状态统一控制显隐
	if (m_bShowWidget)
	{
		widgetShow();
	}
	else
	{
		widgetHide();
	}
}
void DisplayAxesWidget::ClearCustomAxes()
{
	ClearTrendGraph();

	m_ThicknessVec.clear();
	m_AllThickNessVec.clear();

	if (p_Scene)
	{
		p_Scene->clear();
	}

	m_XLength = 0;
	m_YLength = 0;
	m_XOffset = 0;
	m_YOffSet = 0;
	m_XScaleInterVal = 0;
	m_YScaleInterVal = 0;
	m_ScaleLength = 0;
	m_XMagn = 0;
	m_YMagn = 0;

	p_FirstLayerComboBox->hide();
	p_SecondLayerComboBox->hide();
	p_AverageLabel->hide();
	p_SwitchSpinBox->hide();
	p_10SwitchBtn->hide();
	p_20SwitchBtn->hide();
	p_SwitchBtn->hide();
}

void DisplayAxesWidget::SetThicknessVec(std::vector<int> thicknessVec)
{
	m_ThicknessVec = thicknessVec;
}

void DisplayAxesWidget::DrawCustomTrendGraph()
{
	if (m_ThicknessVec.empty())
		return;

	//清除趋势图
	ClearTrendGraph();

	double xStep = static_cast<double>(m_XLength) / (m_ThicknessVec.size() - 1);
	double yScale = m_YScaleInterVal / m_YMagn;

	QPainterPath path;
	bool firstPoint = true;
	
	QColor color;
	color.setRgb(124, 46, 160);
	QPen pen;
	pen.setColor(color);
	pen.setWidth(2);

	for (size_t i = 0; i < m_ThicknessVec.size();++i)
	{
		double x = m_XOffset + i * xStep;
		double y = m_YOffSet + m_YLength - m_ThicknessVec[i] * yScale;

		if (firstPoint)
		{
			path.moveTo(x, y);
			firstPoint = false;
		}
		else 
		{
			path.lineTo(x, y);
		}
	}

	QGraphicsPathItem* curveItem = new QGraphicsPathItem(path);
	curveItem->setPen(pen);
	p_Scene->addItem(curveItem);
}

void DisplayAxesWidget::SetAllThicknessVec(std::vector<std::vector<int>> allThicknessVec)
{
	m_AllThickNessVec = allThicknessVec;
}

void DisplayAxesWidget::ClearTrendGraph()
{
	if (!p_Scene)
		return;

	auto itemList = p_Scene->items();

	for (auto item : itemList)
	{
		if (item->type() == QGraphicsPathItem::Type)
		{
			p_Scene->removeItem(item);
			delete item;
			item = nullptr;
		}
	}
}

int DisplayAxesWidget::GetFirstComboxCurrentIndex()
{
	return p_FirstLayerComboBox->currentIndex();
}

int DisplayAxesWidget::GetSecondComboxCurrentIndex()
{
	return p_SecondLayerComboBox->currentIndex();
}

void DisplayAxesWidget::IsAverageMode(bool isAverage)
{
	if (isAverage)
	{
		//widgetShow();
		m_bShowWidget = true;
	}
	else
	{
		//widgetHide();
		m_bShowWidget = false;
	}
}

void DisplayAxesWidget::ResetAverageWindowSize()
{
	if (p_AverageLabel)
	{
		p_SwitchSpinBox->setValue(8);
	}
}

void DisplayAxesWidget::SetAverageWindowSize(int windowSize)
{
	if (p_SwitchSpinBox)
	{
		int currentMax = p_SwitchSpinBox->maximum();
		int currentMin = p_SwitchSpinBox->minimum();
		int valueToSet = qBound(currentMin, windowSize, currentMax);
		p_SwitchSpinBox->setValue(valueToSet);
	}
}

void DisplayAxesWidget::ResetShowWidget()
{
	m_bShowWidget = false;
}

void DisplayAxesWidget::SetSpinBoxRange(int maxValue)
{
	if (maxValue < 2)
	{
		p_SwitchSpinBox->setRange(2, 2);
		p_SwitchSpinBox->setEnabled(false);
		p_10SwitchBtn->setEnabled(false);
		p_20SwitchBtn->setEnabled(false);
		p_SwitchBtn->setEnabled(false);
	}
	else
	{
		p_SwitchSpinBox->setRange(2, maxValue);
		p_SwitchSpinBox->setEnabled(true);
		p_10SwitchBtn->setEnabled(true);
		p_20SwitchBtn->setEnabled(true);
		p_SwitchBtn->setEnabled(true);
	}
}

void DisplayAxesWidget::widgetShow()
{
	p_AverageLabel->show();
	p_SwitchSpinBox->show();
	p_10SwitchBtn->show();
	p_20SwitchBtn->show();
	p_SwitchBtn->show();
}

void DisplayAxesWidget::widgetHide()
{
	p_AverageLabel->hide();
	p_SwitchSpinBox->hide();
	p_10SwitchBtn->hide();
	p_20SwitchBtn->hide();
	p_SwitchBtn->hide();
}

void DisplayAxesWidget::slotFirstSelectionChanged(int index)
{
	if (m_AllThickNessVec.empty())
		return;

	auto layer1 = m_AllThickNessVec[index];
	auto layer2 = m_AllThickNessVec[p_SecondLayerComboBox->currentIndex()];

	std::vector<int> thick;
	for (int i = 0;i < layer1.size(); i++)
	{
		auto distance = std::abs(layer2[i] - layer1[i]) * 0.0033 * 1000;
		thick.push_back(distance);
	}

	m_ThicknessVec = thick;

	//重新绘制
	DrawCustomTrendGraph();
}
void DisplayAxesWidget::slotSecondSelectionChanged(int index)
{
	if (m_AllThickNessVec.empty())
		return;

	auto layer1 = m_AllThickNessVec[p_FirstLayerComboBox->currentIndex()];
	auto layer2 = m_AllThickNessVec[index];

	std::vector<int> thick;
	for (int i = 0;i < layer1.size(); i++)
	{
		auto distance = std::abs(layer2[i] - layer1[i]) * 0.0033 * 1000;
		thick.push_back(distance);
	}

	m_ThicknessVec = thick;

	//重新绘制
	DrawCustomTrendGraph();
}

void DisplayAxesWidget::slotSwitchBtnClicked()
{
	int switchValue = p_SwitchSpinBox->value();

	emit signalAverageWindowSizeChanged(switchValue);
}

void DisplayAxesWidget::slot10SwitchBtnClicked()
{
	p_SwitchSpinBox->setValue(10);
	emit signalAverageWindowSizeChanged(10);
}

void DisplayAxesWidget::slot20SwitchBtnClicked()
{
	p_SwitchSpinBox->setValue(20);
	emit signalAverageWindowSizeChanged(20);
}

void DisplayAxesWidget::resizeEvent(QResizeEvent* event)
{
	QGraphicsView::resizeEvent(event);
	if (p_Scene) {
		p_Scene->setSceneRect(this->rect());
	}
}
