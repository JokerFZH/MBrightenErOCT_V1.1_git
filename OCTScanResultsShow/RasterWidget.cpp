#include "RasterWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <cmath>
#include <QDebug>
#include "../Common/Pubh/CfgPara.h"

RasterWidget::RasterWidget(QLabel* targetLabel,
    double xOffset, double yOffset,
    QWidget* parent)
    : QWidget(parent),
    m_targetLabel(targetLabel),
    m_xOffset(xOffset),
    m_yOffset(yOffset)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);

    m_pen.setColor(QColor(0, 255, 0, 100));
    m_pen.setWidth(0);

    if (m_targetLabel) {
        setParent(m_targetLabel);
        // 始终铺满 targetLabel（218×218），不缩小
        resize(m_targetLabel->size());
        move(0, 0);
        m_distributionWidth = width();
        m_distributionHeight = height();
    }

    m_highlightTimer = new QTimer(this);
    m_highlightTimer->setSingleShot(false);
    connect(m_highlightTimer, &QTimer::timeout, this, [this]() {
        int nextLine = m_currentHighlightLine + 1;
        if (nextLine >= totalLineCount()) {
            stopLineHighlight();
        }
        else {
            m_currentHighlightLine = nextLine;
            update();
        }
        });
}

// ====================== 根据中心点更新控件几何 ======================
void RasterWidget::updateGeometryByCenter()
{
    if (!m_targetLabel) return;

    // 始终铺满 targetLabel，保持坐标系一致（218×218）
    if (size() != m_targetLabel->size()) {
        resize(m_targetLabel->size());
    }
    if (pos() != QPoint(0, 0)) {
        move(0, 0);
    }
}

// ====================== 线模式设置 ======================
void RasterWidget::setLineMode(int lineCount, bool horizontalMode, bool verticalMode)
{
    if (lineCount < 1) {
        qWarning() << "[RasterWidget] 无效线数量：" << lineCount << "，必须>=1";
        return;
    }
    m_lineCount = lineCount;
    m_horizontalMode = horizontalMode;
    m_verticalMode = verticalMode;

    int total = totalLineCount();
    if (m_selectedLineIndex >= total) {
        m_selectedLineIndex = (total > 0) ? 0 : -1;
    }
    if (m_currentHighlightLine >= total) {
        m_currentHighlightLine = -1;
    }

    updateGeometryByCenter();
    update();
}

// ====================== 设置控件宽高 ======================
void RasterWidget::setFrameSize(int width, int height)
{
    if (width <= 0 || height <= 0) {
        qWarning() << "[RasterWidget] 无效尺寸：" << width << "x" << height;
        return;
    }
    m_frameSizeExplicit = true;

    qreal scaleW = static_cast<qreal>(CfgPara::GetInstance()->qlabel_Width)
        / CfgPara::GetInstance()->basemap_Width * 218.0 / 261.0;
    qreal scaleH = static_cast<qreal>(CfgPara::GetInstance()->qlabel_Length)
        / CfgPara::GetInstance()->basemap_Lenth * 218.0 / 261.0;

    m_distributionWidth = width * scaleW;
    m_distributionHeight = height * scaleH;

    updateGeometryByCenter();
    update();
}

void RasterWidget::setFrameSize(const QSize& size)
{
    setFrameSize(size.width(), size.height());
}

void RasterWidget::setLineColor(const QColor& color)
{
    if (m_pen.color() != color) {
        m_pen.setColor(color);
        update();
    }
}

void RasterWidget::setSelectedLine(int index)
{
    int total = totalLineCount();
    if (total <= 0) {
        m_selectedLineIndex = -1;
        update();
        return;
    }
    if (index < 0 || index >= total) {
        qWarning() << "Invalid line index:" << index << "total:" << total;
        return;
    }
    if (m_selectedLineIndex != index) {
        m_selectedLineIndex = index;
        update();
    }
}

void RasterWidget::centerAtLabelCenter()
{
    if (m_targetLabel) {
        // 重置偏移为 0，栅格线回到中心
        m_xOffset = 0.0;
        m_yOffset = 0.0;
        updateGeometryByCenter();
        update();
    }
}

// ====================== 端点计算 ======================
void RasterWidget::getLineEndpoints(int index, QPointF& a, QPointF& b) const
{
    // 始终用 targetLabel 尺寸（218）作为基准，不要用可能被缩小的控件尺寸
    int w = m_targetLabel ? m_targetLabel->width() : width();
    int h = m_targetLabel ? m_targetLabel->height() : height();

    int total = totalLineCount();
    if (index < 0 || index >= total) {
        a = b = QPointF(0, 0);
        return;
    }

    qreal distW = (m_distributionWidth > 0) ? m_distributionWidth : w;
    qreal distH = (m_distributionHeight > 0) ? m_distributionHeight : h;

    if (index < m_lineCount) {
        // ===== 横线 =====
        if (m_lineCount >= 2 && distH > 0) {
            qreal step = distH / (m_lineCount - 1);
            qreal y = (h - distH) / 2.0 + m_yOffset + step * index;
            qreal x1 = (w - distW) / 2.0 + m_xOffset;
            qreal x2 = x1 + distW;
            a = QPointF(x1, y);
            b = QPointF(x2, y);
        }
        else if (m_lineCount == 1) {
            qreal y = h / 2.0 + m_yOffset;
            qreal x1 = (w - distW) / 2.0 + m_xOffset;
            qreal x2 = x1 + distW;
            a = QPointF(x1, y);
            b = QPointF(x2, y);
        }
    }
    else {
        // ===== 竖线 =====
        int vIndex = index - m_lineCount;

        if (m_lineCount >= 2 && distH > 0) {
            qreal step = distH / (m_lineCount - 1);
            qreal x = (w - distH) / 2.0 + m_xOffset + step * vIndex;
            qreal y1 = (h - distW) / 2.0 + m_yOffset;
            qreal y2 = y1 + distW;
            a = QPointF(x, y1);
            b = QPointF(x, y2);
        }
        else if (m_lineCount == 1) {
            qreal x = w / 2.0 + m_xOffset;
            qreal y1 = (h - distW) / 2.0 + m_yOffset;
            qreal y2 = y1 + distW;
            a = QPointF(x, y1);
            b = QPointF(x, y2);
        }
    }
}

void RasterWidget::drawArrow(QPainter& painter, const QPointF& from, const QPointF& to) const
{
    QPointF dir = to - from;
    double len = hypot(dir.x(), dir.y());
    if (len < 1e-6) return;
    dir /= len;

    constexpr double arrowLen = 8.0;
    constexpr double arrowAngle = M_PI / 6.0;

    QPointF wingDir1(
        dir.x() * cos(arrowAngle) - dir.y() * sin(arrowAngle),
        dir.x() * sin(arrowAngle) + dir.y() * cos(arrowAngle)
    );
    QPointF wingDir2(
        dir.x() * cos(-arrowAngle) - dir.y() * sin(-arrowAngle),
        dir.x() * sin(-arrowAngle) + dir.y() * cos(-arrowAngle)
    );

    QPointF wing1 = to - arrowLen * wingDir1;
    QPointF wing2 = to - arrowLen * wingDir2;

    QPolygonF arrow;
    arrow << to << wing1 << wing2;

    QBrush oldBrush = painter.brush();
    painter.setBrush(painter.pen().color());
    painter.drawPolygon(arrow);
    painter.setBrush(oldBrush);
}

// ====================== 绘制 ======================
void RasterWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    int w = width();
    int h = height();
    if (w <= 0 || h <= 0) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int total = totalLineCount();
    for (int i = 0; i < total; ++i) {
        // 画笔优先级：定时器高亮(白) > 选中(黄) > 悬停(绿) > 默认
        if (m_currentHighlightLine == i) {
            QPen highlightPen(QColor(240, 240, 240, 255), 2);
            painter.setPen(highlightPen);
        }
        else if (m_selectedLineIndex == i) {
            QPen selectedPen(QColor(255, 200, 0, 255), 2);
            painter.setPen(selectedPen);
        }
        else if (m_hoverLineIndex == i) {
            QPen hoverPen(QColor(0, 255, 0, 255), 2);
            painter.setPen(hoverPen);
        }
        else {
            painter.setPen(m_pen);
        }

        QPointF a, b;
        getLineEndpoints(i, a, b);
        painter.drawLine(a, b);

        bool isHighlighted = (m_currentHighlightLine == i) ||
            (m_selectedLineIndex == i) ||
            (m_hoverLineIndex == i);
        if (isHighlighted) {
            drawArrow(painter, a, b);
        }
    }
}

// ====================== 鼠标交互 ======================
void RasterWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    int total = totalLineCount();

    // 优先使用悬停检测到的线
    if (m_hoverLineIndex != -1 && m_hoverLineIndex < total) {
        m_selectedLineIndex = m_hoverLineIndex;
        update();
        emit signalLineSelected(m_selectedLineIndex);
        return;
    }

    // 无悬停时：找距离最近的线
    int closestLine = -1;
    double minDist = 1e9;

    for (int i = 0; i < total; ++i) {
        QPointF a, b;
        getLineEndpoints(i, a, b);
        double dist = distanceToSegment(event->pos(), a, b);
        if (dist < minDist) {
            minDist = dist;
            closestLine = i;
        }
    }

    if (closestLine != -1 && minDist < 12.0) {
        m_selectedLineIndex = closestLine;
        update();
        emit signalLineSelected(m_selectedLineIndex);
    }
}

void RasterWidget::mouseMoveEvent(QMouseEvent* event)
{
    int oldHover = m_hoverLineIndex;
    m_hoverLineIndex = -1;
    double minDist = 1e9;
    int total = totalLineCount();

    for (int i = 0; i < total; ++i) {
        QPointF a, b;
        getLineEndpoints(i, a, b);
        double dist = distanceToSegment(event->pos(), a, b);
        if (dist < minDist) {
            minDist = dist;
            if (dist < 10.0) {
                m_hoverLineIndex = i;
            }
        }
    }

    if (oldHover != m_hoverLineIndex) {
        update();
    }
}

void RasterWidget::leaveEvent(QEvent* event)
{
    if (m_hoverLineIndex != -1) {
        m_hoverLineIndex = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

void RasterWidget::resizeEvent(QResizeEvent* event)
{
    // 未显式设置frameSize时，跟随父对象大小
    if (!m_frameSizeExplicit && m_targetLabel) {
        m_distributionWidth = m_targetLabel->width();
        m_distributionHeight = m_targetLabel->height();
        updateGeometryByCenter();
    }
    QWidget::resizeEvent(event);
}

double RasterWidget::distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b) const
{
    QPointF ab = b - a;
    QPointF ap = p - a;
    double ab2 = ab.x() * ab.x() + ab.y() * ab.y();
    if (ab2 < 1e-10) {
        return hypot(ap.x(), ap.y());
    }
    double t = qBound(0.0, (ap.x() * ab.x() + ap.y() * ab.y()) / ab2, 1.0);
    QPointF closest = a + t * ab;
    return hypot(p.x() - closest.x(), p.y() - closest.y());
}

// ====================== 定时器高亮 ======================
void RasterWidget::startLineHighlight(int totalSeconds, bool startImmediately)
{
    int total = totalLineCount();
    if (total <= 0 || totalSeconds <= 0) {
        qWarning() << "Line count is 0 or total seconds is invalid!";
        return;
    }
    m_highlightTotalSec = totalSeconds;
    m_singleLineMs = (totalSeconds * 1000) / total;
    m_currentHighlightLine = 0;
    m_highlightTimer->setInterval(m_singleLineMs);
    if (startImmediately) {
        m_highlightTimer->start();
    }
    update();
}

void RasterWidget::stopLineHighlight()
{
    m_highlightTimer->stop();
    m_currentHighlightLine = -1;
    m_highlightTotalSec = 0;
    m_singleLineMs = 0;
    update();
}