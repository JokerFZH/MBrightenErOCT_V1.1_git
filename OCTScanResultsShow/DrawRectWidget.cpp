#include "DrawRectWidget.h"
#include <QPainter>

DrawRectWidget::DrawRectWidget(QWidget* parent)
    : QWidget(parent)
    , m_rect(0, 0, 0, 0)
    , m_rectColor(255, 0, 0, 255)  // 默认红色
    , m_borderWidth(2)
    , m_isVisible(true)
{
    // 设置透明背景，只显示矩形框
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);  // 让鼠标事件穿透，不干扰点击
}

DrawRectWidget::~DrawRectWidget()
{
}

void DrawRectWidget::setRect(int x, int y, int width, int height)
{
    m_rect = QRect(x, y, width, height);
    update();  // 触发重绘
}

void DrawRectWidget::setRect(const QRect& rect)
{
    m_rect = rect;
    update();
}

void DrawRectWidget::setRectColor(const QColor& color)
{
    m_rectColor = color;
    update();
}

void DrawRectWidget::setRectColor(int r, int g, int b, int alpha)
{
    m_rectColor = QColor(r, g, b, alpha);
    update();
}

void DrawRectWidget::setBorderWidth(int width)
{
    m_borderWidth = width;
    update();
}

void DrawRectWidget::setRectVisible(bool visible)
{
    m_isVisible = visible;
    update();
}

void DrawRectWidget::clearRect()
{
    m_rect = QRect(0, 0, 0, 0);
    update();
}

void DrawRectWidget::paintEvent(QPaintEvent* event)
{
    if (!m_isVisible || m_rect.isNull() || !m_rect.isValid())
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 设置画笔（只画边框，不填充）
    QPen pen(m_rectColor);
    pen.setWidth(m_borderWidth);
    pen.setStyle(Qt::SolidLine);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);  // 不填充

    // 绘制矩形
    painter.drawRect(m_rect);
}