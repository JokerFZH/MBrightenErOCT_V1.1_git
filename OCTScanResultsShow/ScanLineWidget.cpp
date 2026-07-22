#include "ScanLineWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>

ScanLineWidget::ScanLineWidget(QWidget* parent)
    : QWidget(parent)
    , m_lineY(1)
    , m_angle(0.0)
    , m_isVisible(true)
    , m_minX(0)
    , m_maxX(776)
    , m_minY(1)
    , m_maxY(775)
    , m_lineColor(0, 255, 0)  // 默认为绿色
	, m_cx(0)      // 
	, m_cy(0)
{
    // 设置控件属性
    setAttribute(Qt::WA_TranslucentBackground);  // 透明背景

    m_offsetX = 0;
    m_offsetY = 0;
}

ScanLineWidget::~ScanLineWidget()
{
}

void ScanLineWidget::setLineY(int y)
{
    // 边界检查
    y = qBound(m_minY, y, m_maxY);

    if (m_lineY != y)
    {
        m_lineY = y;
        update();  // 触发重绘
    }
}

void ScanLineWidget::setOffset(int x, int y) {
    int tmp = qBound(m_minY, m_lineY + y, m_maxY);  
    m_offsetY = tmp - m_lineY;
    //m_cy += m_offsetY;
    m_cy = (m_minY + m_maxY) / 2 + m_offsetY;
    tmp = qBound(m_minX, (m_maxX- m_minX)/2 + x, m_maxX);
    m_offsetX = tmp - (m_maxX - m_minX) / 2;
    //m_cx += m_offsetX;
    m_cx = (m_minX + m_maxX) / 2 + m_offsetX;
}

void ScanLineWidget::setAngle(float angle) {
    m_angle = angle;
}


void ScanLineWidget::setLineVisible(bool visible)
{
    m_isVisible = visible;
    setVisible(visible);
}

void ScanLineWidget::setYRanage(int minY, int maxY)
{
    if (minY < maxY)
    {
        m_minY = minY;
        m_maxY = maxY;
        m_cy = (m_minY + m_maxY) / 2;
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

void ScanLineWidget::setXRange(int minX, int maxX)
{
    if (minX < maxX)
    {
        m_minX = minX;
        m_maxX = maxX;
        m_cx = (minX + maxX) / 2;
        update();
    }
}

void ScanLineWidget::paintEvent(QPaintEvent* event)
{
    if (!m_isVisible)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    drawLine(painter);

}

static inline float qBoundFloat(float min, float val, float max)
{
    return (val < min) ? min : (val > max) ? max : val;
}

void ScanLineWidget::rotatePoint(float& x, float& y, float deg, float cx, float cy)
{
    float rad = deg * static_cast<float>(M_PI) / 180.0f;

    float cosA = cosf(rad);
    float sinA = sinf(rad);

    float dx = x - cx;
    float dy = y - cy;

    float newX = dx * cosA - dy * sinA;
    float newY = dx * sinA + dy * cosA;

    x = qBoundFloat(m_minX, newX + cx, m_maxX);
    y = qBoundFloat(m_minY, newY + cy, m_maxY);
}

void ScanLineWidget::drawLine(QPainter& painter)
{
    // 确定线条粗细和透明度
    int lineWidth = 2;
    int alpha = 128;  // 100%:50%

    // 设置颜色（纯绿色 #00FF00）
    QColor lineColor = m_lineColor;
    lineColor.setAlpha(alpha);
    QPen pen(lineColor);
    pen.setWidth(lineWidth);
    painter.setPen(pen);

    // 箭头宽度
    int arrowWidth = 5;

    float lineCenterY = m_lineY + lineWidth / 2.0 + m_offsetY;
    float lineCenterEndY = lineCenterY;

    // 绘制横线（从左箭头末端到右箭头起点）
    float lineStartX = qMax(m_minX , m_minX + m_offsetX);
    float lineEndX = qMin(m_maxX - arrowWidth, m_maxX - arrowWidth + m_offsetX);

    if (fabs(m_angle) > 1e-6f) {
        rotatePoint(lineStartX, lineCenterY, m_angle, m_cx, m_cy);
        rotatePoint(lineEndX, lineCenterEndY, m_angle, m_cx, m_cy);
    }
    painter.drawLine(lineStartX, lineCenterY, lineEndX, lineCenterEndY);
    drawArrows(painter, lineStartX, lineCenterY, lineEndX, lineCenterEndY);
}

void ScanLineWidget::drawArrows(QPainter& painter, float x, float y, float cx, float cy)
{

    const float arrowLen = 10.0f;   
    const float arrowAngle = 0.5f;  

    // 计算线的方向
    float dx = cx - x;
    float dy = cy - y;
    float len = std::sqrt(dx * dx + dy * dy);

    if (len < 0.001f) {
        return;
    }

    float dirX = dx / len;
    float dirY = dy / len;

    float ax1 = cx - arrowLen * (dirX * cosf(arrowAngle) + dirY * sinf(arrowAngle));
    float ay1 = cy - arrowLen * (-dirX * sinf(arrowAngle) + dirY * cosf(arrowAngle));

    float ax2 = cx - arrowLen * (dirX * cosf(arrowAngle) - dirY * sinf(arrowAngle));
    float ay2 = cy - arrowLen * (dirX * sinf(arrowAngle) + dirY * cosf(arrowAngle));

    QPainterPath path;
    path.moveTo(cx, cy);
    path.lineTo(ax1, ay1);
    path.lineTo(ax2, ay2);
    path.closeSubpath();

    painter.drawPath(path);
}

void ScanLineWidget::setLineColor(const QColor& color)
{
    m_lineColor = color;
    update();
}

void ScanLineWidget::setLineColor(int r, int g, int b, int alpha)
{
    m_lineColor = QColor(r, g, b, alpha);
    update();
}