#include "FixationLampLabel.h"
#include "../Pubh/SettingInfo.h"

FixationLampLabel::FixationLampLabel(QWidget *parent)
	: QLabel(parent)
	, m_fontSize(DEFAULT_FONT_SIZE)
	, m_gridWidth(0.0f)
	, m_gridHeight(0.0f)
	, m_currentFixationGridX(GRID_CENTER)      // 当前位置初始化在中心
	, m_currentFixationGridY(GRID_CENTER)
	, m_guideFixationGridX(6)                  // 引导位置初始值
	, m_guideFixationGridY(6)
	, m_expectedFixationGridX(GRID_CENTER)     // 期望位置初始化在中心
	, m_expectedFixationGridY(GRID_CENTER)
	, m_currentAngleX(0.0)
	, m_currentAngleY(0.0)
	, m_guideAngleX(0.0)
	, m_guideAngleY(0.0)
	, m_expectedAngleX(0.0)
	, m_expectedAngleY(0.0)
{
    setMouseTracking(true);
}

FixationLampLabel::~FixationLampLabel()
{}

void FixationLampLabel::setGuideGazePosition(int gridX, int gridY)
{
	if (!isValidGridPosition(gridX, gridY)) {
		qWarning() << "Invalid guide grid position:" << gridX << gridY;
		return;
	}

	// 更新网格坐标
	m_guideFixationGridX = gridX;
	m_guideFixationGridY = gridY;

	// 更新引导角度值
	m_guideAngleX = gridToAngleX(m_guideFixationGridX);
	m_guideAngleY = gridToAngleY(m_guideFixationGridY);

	qDebug() << "Guide position set to grid:" << gridX << gridY
		<< "angles:" << m_guideAngleX << m_guideAngleY;

	update();  // 触发重绘

	// 发送引导位置改变信号
	emit guidePositionChanged(m_guideAngleX, m_guideAngleY);
}

void FixationLampLabel::updateGuideGazeFromSettings()
{
	//SettingInfo* settings = SettingInfo::GetInstance();

	//// 从设置中获取凝视位置并转换为网格坐标
	//int newGuideGridY = static_cast<int>(settings->gaze_X / 12.0);
	//int newGuideGridX = static_cast<int>(settings->gaze_Y / 12.0);

	//// 边界检查
	//newGuideGridX = qBound(0, newGuideGridX, GRID_COUNT - 1);
	//newGuideGridY = qBound(0, newGuideGridY, GRID_COUNT - 1);

	//// 设置引导位置
	//setGuideGazePosition(newGuideGridX, newGuideGridY);

	//qDebug() << "Guide position updated from settings:" << newGuideGridX << newGuideGridY;
	// 
	// 现在gaze_X/Y专门用作期望角度（OCT拍摄参数）
	// 引导角度将通过其他方式设置，不再从SettingInfo读取
	qDebug() << "Guide position update skipped - guide angles managed separately from expected angles";
}

void FixationLampLabel::updateExpectedGazeFromSettings()
{
	SettingInfo* settings = SettingInfo::GetInstance();

	// 从SettingInfo读取期望角度（OCT拍摄参数）
	double expectedX = settings->gaze_Y / HARDWARE_SCALE - GRID_CENTER;  // 注意XY映射
	double expectedY = settings->gaze_X / HARDWARE_SCALE - GRID_CENTER;

	// 转换为角度
	m_expectedAngleX = expectedX * DEGREES_PER_GRID;
	m_expectedAngleY = expectedY * DEGREES_PER_GRID;

	// 转换为网格坐标
	m_expectedFixationGridX = angleToGridX(m_expectedAngleX);
	m_expectedFixationGridY = angleToGridY(m_expectedAngleY);

	qDebug() << "Updated expected gaze from settings - angle:" << m_expectedAngleX << m_expectedAngleY
		<< "grid:" << m_expectedFixationGridX << m_expectedFixationGridY;

	update();  // 触发重绘
}


void FixationLampLabel::updateCurrentFixationFromPupilAngle(double angleX, double angleY)
{
	// 将角度值转换为网格坐标
   // 根据实际调试结果，angleX控制水平位置，angleY控制垂直位置
	int newGridX = angleToGridX(angleX);
	int newGridY = angleToGridY(angleY);

	// 更新当前角度值
	m_currentAngleX = angleX;
	m_currentAngleY = angleY;

#if 0
	// 边界检查，确保在有效范围内
	if (isValidGridPosition(newGridX, newGridY)) {
		m_currentFixationGridX = newGridX;
		m_currentFixationGridY = newGridY;
		update();  // 触发重绘

		// 发送固视点改变信号（包含当前位置和引导位置）
		emit fixationPointChanged(m_currentAngleX, m_currentAngleY,
			m_guideAngleX, m_guideAngleY);

		//qDebug() << "Current fixation updated from pupil angles:"
		//    << angleX << angleY << "-> grid:" << newGridX << newGridY;
	}
	else {
		qWarning() << "Pupil angle resulted in invalid grid position:" << newGridX << newGridY;
	}
#else
	// 不进行边界检查，直接更新
	m_currentFixationGridX = newGridX;
	m_currentFixationGridY = newGridY;
	update();  // 触发重绘

	// 发送固视点改变信号
	emit fixationPointChanged(m_currentAngleX, m_currentAngleY,
		m_guideAngleX, m_guideAngleY);
#endif
}

// *****************转换公式**********************
//  用于 UI 显示文本
double FixationLampLabel::gridToAngleX(int gridX) const
{
	return (gridX - GRID_CENTER) * DEGREES_PER_GRID;
}

double FixationLampLabel::gridToAngleY(int gridY) const
{
	return -(gridY - GRID_CENTER) * DEGREES_PER_GRID;  // Y轴需要取反
}

//  用于鼠标点击位置计算
int FixationLampLabel::angleToGridX(double angleX) const
{
	return static_cast<int>(angleX / DEGREES_PER_GRID + GRID_CENTER);
}

int FixationLampLabel::angleToGridY(double angleY) const
{
	return static_cast<int>(-angleY / DEGREES_PER_GRID + GRID_CENTER);  // Y轴需要取反，与gridToAngleY保持一致
}

bool FixationLampLabel::isValidGridPosition(int gridX, int gridY) const
{
	return gridX >= 0 && gridX < GRID_COUNT &&
		gridY >= 0 && gridY < GRID_COUNT;
}
// ************************************************

void FixationLampLabel::paintEvent(QPaintEvent* event)
{
	QLabel::paintEvent(event);

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);

	int width = this->width();
	int height = this->height();

	// 计算网格尺寸
	m_gridWidth = static_cast<float>(width - m_fontSize) / GRID_COUNT;
	m_gridHeight = static_cast<float>(height - m_fontSize) / GRID_COUNT;

	// 绘制网格
	drawGrid(painter, width, height);

	// 绘制固视点
	drawFixationPoints(painter);

	// 绘制角度文本
	drawAngleText(painter, width, height);
}

void FixationLampLabel::drawGrid(QPainter& painter, int width, int height)
{
	// 设置字体
	QFont font("Arial", 6);
	painter.setFont(font);

	// 设置画笔
	QPen gridPen(Qt::lightGray, 0.5);
	QPen centerLinePen(Qt::yellow, 1);

	// 计算圆心和半径
	int centerX = (width - m_fontSize) / 2 + m_fontSize;
	int centerY = (height - m_fontSize) / 2 + m_fontSize;
	float radius = std::min(centerX, centerY) - m_fontSize;

	// 绘制内接圆
	painter.setPen(centerLinePen);
	painter.drawEllipse(QRectF(centerX - radius, centerY - radius, radius * 2, radius * 2));

	// 绘制垂直网格线
	for (int i = 0; i <= GRID_COUNT; ++i) {
		float x = m_fontSize + m_gridWidth * i;

		// 计算与圆的交点
		float deltaX = (m_gridWidth * GRID_COUNT / 2) - (m_gridWidth * i);
		float deltaY = std::sqrt(std::pow(radius, 2) - std::pow(deltaX, 2));

		float y1 = m_fontSize + (m_gridHeight * GRID_COUNT) / 2 - deltaY;
		float y2 = m_fontSize + (m_gridHeight * GRID_COUNT) / 2 + deltaY;

		// 中心线用加粗黄色
		if (i == GRID_CENTER || i == GRID_CENTER + 1) {
			painter.setPen(centerLinePen);
			painter.drawLine(QPointF(x, m_fontSize),
				QPointF(x, m_fontSize + m_gridHeight * GRID_COUNT));
		}
		else {
			painter.setPen(gridPen);
			painter.drawLine(QPointF(x, y1), QPointF(x, y2));
		}

		// 绘制刻度数字（每隔2格显示）
		if (i % 2 == 0) {
			double angle = gridToAngleX(i);
			QString text = QString::number(angle, 'f', 0);
			QSizeF textSize = painter.fontMetrics().size(Qt::TextSingleLine, text);
			QPointF textPos(x - textSize.width() / 2, m_fontSize / 2);
			painter.drawText(textPos, text);
		}
	}

	// 绘制水平网格线
	for (int i = 0; i <= GRID_COUNT; ++i) {
		float y = m_fontSize + m_gridHeight * i;

		// 计算与圆的交点
		float deltaY = (m_gridHeight * GRID_COUNT / 2) - (m_gridHeight * i);
		float deltaX = std::sqrt(std::pow(radius, 2) - std::pow(deltaY, 2));

		float x1 = m_fontSize + (m_gridWidth * GRID_COUNT) / 2 - deltaX;
		float x2 = m_fontSize + (m_gridWidth * GRID_COUNT) / 2 + deltaX;

		// 中心线用加粗黄色
		if (i == GRID_CENTER || i == GRID_CENTER + 1) {
			painter.setPen(centerLinePen);
			painter.drawLine(QPointF(m_fontSize, y),
				QPointF(m_fontSize + m_gridWidth * GRID_COUNT, y));
		}
		else {
			painter.setPen(gridPen);
			painter.drawLine(QPointF(x1, y), QPointF(x2, y));
		}

		// 绘制刻度数字（每隔2格显示）
		if (i % 2 == 0) {
			double angle = gridToAngleY(i);
			QString text = QString::number(angle, 'f', 0);
			QPointF textPos(2, m_fontSize * 1.5 + y);
			painter.drawText(textPos, text);
		}
	}
}

void FixationLampLabel::drawFixationPoints(QPainter& painter)
{
	// 绘制期望固视点矩形（白色）- OCT拍摄流程使用参数
	QBrush expectedFixationBrush(QColor::fromRgb(255, 255, 255));  // 白色
	QRectF expectedRect(m_fontSize + m_expectedFixationGridX * m_gridWidth,
		m_fontSize + m_expectedFixationGridY * m_gridHeight,
		m_gridWidth, m_gridHeight);
	painter.setBrush(expectedFixationBrush);
	painter.setPen(Qt::NoPen);
	painter.drawRect(expectedRect);
	// 绘制当前固视点矩形（蓝色）- 基于瞳孔跟踪的实际位置
	QBrush currentFixationBrush(QColor::fromRgb(0, 0, 255));  // 蓝色
	QRectF currentRect(m_fontSize + m_currentFixationGridX * m_gridWidth,
		m_fontSize + m_currentFixationGridY * m_gridHeight,
		m_gridWidth, m_gridHeight);
	painter.setBrush(currentFixationBrush);
	painter.setPen(Qt::NoPen);
	painter.drawRect(currentRect);

	// 绘制引导固视点矩形（黄色）- 用于引导患者注视的目标位置
	QBrush guideFixationBrush(QColor::fromRgb(255, 255, 0));  // 黄色
	QRectF guideRect(m_fontSize + m_guideFixationGridX * m_gridWidth,
		m_fontSize + m_guideFixationGridY * m_gridHeight,
		m_gridWidth, m_gridHeight);
	painter.setBrush(guideFixationBrush);
	painter.setPen(Qt::NoPen);
	painter.drawRect(guideRect);

	// 如果引导位置和当前位置相同，添加一个边框提示
	if (m_guideFixationGridX == m_currentFixationGridX &&
		m_guideFixationGridY == m_currentFixationGridY) {
		painter.setPen(QPen(Qt::green, 2));  // 绿色边框表示对准
		painter.setBrush(Qt::NoBrush);
		painter.drawRect(currentRect);
	}
}

void FixationLampLabel::drawAngleText(QPainter& painter, int width, int height)
{
	// 绘制期望角度文本（白色）- OCT拍摄流程使用参数
	painter.setPen(QPen(Qt::white));
	painter.setFont(QFont("Arial", 8));
	QString expectedAngleText = QString("期望: (%1°, %2°)")
		.arg(m_expectedAngleX, 0, 'f', 1)
		.arg(m_expectedAngleY, 0, 'f', 1);
	painter.drawText(width - 80, 20, expectedAngleText);

	// 绘制实际角度文本（蓝色）- 基于瞳孔跟踪
	painter.setPen(QPen(Qt::blue));
	QString currentAngleText = QString("实际: (%1°, %2°)")
		.arg(m_currentAngleX, 0, 'f', 1)
		.arg(m_currentAngleY, 0, 'f', 1);
	painter.drawText(width - 80, 40, currentAngleText);

	// 绘制引导角度文本（黄色）- 引导目标
	painter.setPen(QPen(QColor(255, 200, 0)));
	QString guideAngleText = QString("引导: (%1°, %2°)")
		.arg(m_guideAngleX, 0, 'f', 1)
		.arg(m_guideAngleY, 0, 'f', 1);
	painter.drawText(width - 80, height, guideAngleText);

	//// 计算X和Y方向的偏差并显示
	//double deviationX = m_currentAngleX - m_guideAngleX;
	//double deviationY = m_currentAngleY - m_guideAngleY;

	//// 根据偏差大小选择颜色（阈值可以调整）
	//constexpr double GOOD_THRESHOLD = 2;    // 小于2度认为是好的
	//constexpr double WARNING_THRESHOLD = 5; // 小于5度认为是警告

	//// X方向偏差
	//QColor xColor = Qt::green;
	//if (std::abs(deviationX) > WARNING_THRESHOLD) {
	//	xColor = Qt::red;
	//}
	//else if (std::abs(deviationX) > GOOD_THRESHOLD) {
	//	xColor = Qt::yellow;
	//}

	//// Y方向偏差
	//QColor yColor = Qt::green;
	//if (std::abs(deviationY) > WARNING_THRESHOLD) {
	//	yColor = Qt::red;
	//}
	//else if (std::abs(deviationY) > GOOD_THRESHOLD) {
	//	yColor = Qt::yellow;
	//}

	//// 绘制X方向偏差
	//painter.setPen(QPen(xColor));
	//QString deviationXText = QString("X偏差: %1°")
	//	.arg(deviationX >= 0 ? QString("+%1").arg(deviationX, 0, 'f', 1)
	//		: QString("%1").arg(deviationX, 0, 'f', 1));
	//painter.drawText(width - 80, 60, deviationXText);

	//// 绘制Y方向偏差
	//painter.setPen(QPen(yColor));
	//QString deviationYText = QString("Y偏差: %1°")
	//	.arg(deviationY >= 0 ? QString("+%1").arg(deviationY, 0, 'f', 1)
	//		: QString("%1").arg(deviationY, 0, 'f', 1));
	//painter.drawText(width - 80, 80, deviationYText);
}

void FixationLampLabel::mouseDoubleClickEvent(QMouseEvent* event)
{
	if (event->button() != Qt::LeftButton) {
		QLabel::mouseDoubleClickEvent(event);
		return;
	}

	qDebug() << "Setting new guide position by double-click at:" << event->pos();

	QPoint mousePos = event->pos();
	int x = mousePos.x();
	int y = mousePos.y();

	// 检查点击是否在有效区域内
	if (x < m_fontSize || y < m_fontSize ||
		x >= m_fontSize + m_gridWidth * GRID_COUNT ||
		y >= m_fontSize + m_gridHeight * GRID_COUNT) {
		qDebug() << "Click outside valid area, ignoring";
		return;
	}

	// 计算新的网格位置(从上到下，从左到右的第几个格子)
	int newGridX = static_cast<int>((x - m_fontSize) / m_gridWidth);
	int newGridY = static_cast<int>((y - m_fontSize) / m_gridHeight);

	// 边界检查
	if (!isValidGridPosition(newGridX, newGridY)) {
		qWarning() << "Calculated grid position out of bounds:" << newGridX << newGridY;
		return;
	}

	// 设置新的引导位置
	setGuideGazePosition(newGridX, newGridY);


	QLabel::mouseDoubleClickEvent(event);
	update();  // 触发重绘
}