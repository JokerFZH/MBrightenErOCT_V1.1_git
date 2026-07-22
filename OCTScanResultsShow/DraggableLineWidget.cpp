#include "DraggableLineWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>

DraggableLineWidget::DraggableLineWidget(QWidget* parent)
    : QWidget(parent)
    , m_lineY(1)
    , m_isDragging(false)
    , m_isHovered(false)
    , m_dragEnabled(true)
    , m_isVisible(true)
    , m_pendingY(-1)
    , m_hasPendingSignal(false)
    , m_minX(0)
    , m_maxX(776)
    , m_minY(1)
    , m_maxY(775)
    , m_lineColor(0, 255, 0)
    , m_lineStyle(Qt::SolidLine)          
    , m_arrowDirection(ArrowRight)
    , m_highlightOnHover(true)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(1);
    connect(m_debounceTimer, &QTimer::timeout, this, &DraggableLineWidget::onDebounceTimeout);

    m_offsetX = 0;
    m_offsetY = 0;
}

DraggableLineWidget::~DraggableLineWidget()
{
    if (m_debounceTimer)
    {
        m_debounceTimer->stop();
        delete m_debounceTimer;
        m_debounceTimer = nullptr;
    }
}

void DraggableLineWidget::setLineY(int y)
{
    y = qBound(m_minY, y, m_maxY);
    if (m_lineY != y)
    {
        m_lineY = y;
        update();
    }
}

void DraggableLineWidget::setOffset(int x, int y) {
    int tmp = qBound(m_minY, m_lineY + y, m_maxY);
    m_offsetY = tmp - m_lineY;
    tmp = qBound(m_minX, (m_maxX - m_minX) / 2 + x, m_maxX);
    m_offsetX = tmp - (m_maxX - m_minX) / 2;
}

void DraggableLineWidget::setDragEnabled(bool enabled)
{
    m_dragEnabled = enabled;
    if (!enabled && m_isDragging)
    {
        m_isDragging = false;
        update();
    }
}

void DraggableLineWidget::setLineVisible(bool visible)
{
    m_isVisible = visible;
    setVisible(visible);
}

void DraggableLineWidget::setYRanage(int minY, int maxY)
{
    if (minY < maxY)
    {
        m_minY = minY;
        m_maxY = maxY;
        if (m_lineY < m_minY)
        {
            m_lineY = m_minY;
            update();
        }
        else if (m_lineY > m_maxY)
        {
            m_lineY = m_maxY;
            update();
        }
    }
}

void DraggableLineWidget::setXRange(int minX, int maxX)
{
    if (minX < maxX)
    {
        m_minX = minX;
        m_maxX = maxX;
        update();
    }
}

void DraggableLineWidget::setLineColor(const QColor& color)
{
    m_lineColor = color;
    update();
}

void DraggableLineWidget::setLineColor(int r, int g, int b, int alpha)
{
    m_lineColor = QColor(r, g, b, alpha);
    update();
}

void DraggableLineWidget::setLineStyle(Qt::PenStyle style)
{
    m_lineStyle = style;
    update();
}

void DraggableLineWidget::setArrowVisible(bool visible)
{
    setArrowDirection(visible ? ArrowRight : NoArrow);
}

void DraggableLineWidget::setHighlightOnHover(bool enabled)
{
	if (m_highlightOnHover != enabled)
	{
		m_highlightOnHover = enabled;
		if (!enabled && m_isHovered)
		{
			m_isHovered = false;
			update();
		}
	}
}

bool DraggableLineWidget::getHighlightOnHover() const
{
	return m_highlightOnHover;
}

void DraggableLineWidget::setArrowDirection(ArrowDirection dir)
{
    m_arrowDirection = dir;
    update();
}
// ================================

void DraggableLineWidget::paintEvent(QPaintEvent* event)
{
    if (!m_isVisible)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    drawLine(painter);
    drawArrows(painter);
}

void DraggableLineWidget::drawLine(QPainter& painter)
{
	bool highlight = m_highlightOnHover && (m_isHovered || m_isDragging);
	int lineWidth = highlight ? 2 : 2;
	int alpha = highlight ? 255 : 128;
	QColor lineColor = m_lineColor;
	lineColor.setAlpha(alpha);

	QPen pen(lineColor);
	pen.setWidth(lineWidth);
	pen.setStyle(m_lineStyle);
	painter.setPen(pen);

	int arrowWidth = highlight ? 6 : 5;
	double lineCenterY = m_lineY + lineWidth / 2.0 + m_offsetY;

	int lineStartX = m_minX + m_offsetX;
	int lineEndX = m_maxX + m_offsetX;

	if (m_arrowDirection == ArrowLeft || m_arrowDirection == ArrowBoth)
		lineStartX = qMax(lineStartX + arrowWidth, m_minX + m_offsetX);
	if (m_arrowDirection == ArrowRight || m_arrowDirection == ArrowBoth)
		lineEndX = qMin(lineEndX - arrowWidth, m_maxX + m_offsetX);

	if (lineStartX < lineEndX)
		painter.drawLine(lineStartX, lineCenterY, lineEndX, lineCenterY);
}

void DraggableLineWidget::drawArrows(QPainter& painter)
{
	if (m_arrowDirection == NoArrow)
		return;

	bool highlight = m_highlightOnHover && (m_isHovered || m_isDragging);
	int arrowWidth = highlight ? 6 : 5;
	int arrowHeight = highlight ? 5 : 4;
	int lineWidth = highlight ? 2 : 1;
	int alpha = highlight ? 255 : 220;

	QColor arrowColor = m_lineColor;
	arrowColor.setAlpha(alpha);
	painter.setPen(Qt::NoPen);
	painter.setBrush(arrowColor);

	double centerY = m_lineY + lineWidth / 2.0 + m_offsetY;

	// 左箭头：tipX = m_minX + offsetX，但不能低于 m_minX（负 offset 可以向内，正 offset 被 clamp）
	if (m_arrowDirection == ArrowLeft || m_arrowDirection == ArrowBoth)
	{
		int leftArrowTipX = qMin(m_minX + m_offsetX, m_minX);
		int leftArrowBodyX = leftArrowTipX + arrowWidth;
		if (leftArrowBodyX < m_maxX + m_offsetX && leftArrowTipX >= 0)
		{
			QPainterPath leftArrow;
			leftArrow.moveTo(leftArrowTipX, centerY);
			leftArrow.lineTo(leftArrowBodyX, centerY - arrowHeight / 2.0);
			leftArrow.lineTo(leftArrowBodyX, centerY + arrowHeight / 2.0);
			leftArrow.closeSubpath();
			painter.drawPath(leftArrow);
		}
	}

	// 右箭头：tipX = m_maxX + offsetX，但不能超过 m_maxX（正 offset 被 clamp，负 offset 可以向内）
	if (m_arrowDirection == ArrowRight || m_arrowDirection == ArrowBoth)
	{
		int rightArrowTipX = qMin(m_maxX + m_offsetX, m_maxX);
		int rightArrowBodyX = rightArrowTipX - arrowWidth;
		if (rightArrowBodyX > m_minX + m_offsetX && rightArrowTipX <= width())
		{
			QPainterPath rightArrow;
			rightArrow.moveTo(rightArrowTipX, centerY);
			rightArrow.lineTo(rightArrowBodyX, centerY - arrowHeight / 2.0);
			rightArrow.lineTo(rightArrowBodyX, centerY + arrowHeight / 2.0);
			rightArrow.closeSubpath();
			painter.drawPath(rightArrow);
		}
	}
}

bool DraggableLineWidget::isInHotZone(const QPoint& pos) const
{
    int hotZoneTop = m_lineY - HOT_ZONE_EXPAND;
    int hotZoneBottom = m_lineY + 1 + HOT_ZONE_EXPAND;
    return (pos.y() >= hotZoneTop && pos.y() <= hotZoneBottom);
}

void DraggableLineWidget::mousePressEvent(QMouseEvent* event)
{
    if (!m_dragEnabled || !m_isVisible)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    if (event->button() == Qt::LeftButton && isInHotZone(event->pos()))
    {
        m_isDragging = true;
        update();
        event->accept();
    }
    else
    {
        QWidget::mousePressEvent(event);
    }
}

void DraggableLineWidget::mouseMoveEvent(QMouseEvent* event)
{
	if (!m_isVisible)
	{
		QWidget::mouseMoveEvent(event);
		return;
	}

	// 拖动时跳过 hover 判断，减少不必要的 update
	if (!m_isDragging && m_highlightOnHover)
	{
		bool wasHovered = m_isHovered;
		m_isHovered = isInHotZone(event->pos());
		if (wasHovered != m_isHovered)
			update();
	}

	if (m_isDragging && m_dragEnabled)
	{
		updateLineY(event->pos().y());
		event->accept();
	}
	else
	{
		QWidget::mouseMoveEvent(event);
	}
}

void DraggableLineWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_isDragging)
    {
        m_isDragging = false;
        update();
        event->accept();
    }
    else
    {
        QWidget::mouseReleaseEvent(event);
    }
}

void DraggableLineWidget::enterEvent(QEnterEvent* event)
{
    QWidget::enterEvent(event);
}

void DraggableLineWidget::leaveEvent(QEvent* event)
{
    if (m_isHovered)
    {
        m_isHovered = false;
        update();
    }
    QWidget::leaveEvent(event);
}

void DraggableLineWidget::updateLineY(int newY)
{
    newY = qBound(m_minY, newY, m_maxY);
    if (m_lineY != newY)
    {
        m_lineY = newY;
        update();

        m_pendingY = newY;
        m_hasPendingSignal = true;
        m_debounceTimer->start();
    }
}

void DraggableLineWidget::onDebounceTimeout()
{
    if (m_hasPendingSignal)
    {
        emit lineYChanged(m_pendingY);
        m_hasPendingSignal = false;
    }
}