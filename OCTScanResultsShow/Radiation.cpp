#include "Radiation.h"
#include <QPainter>
#include <QMouseEvent>
#include <QRectF>
#include <cmath>
#include <QDebug>

Radiation::Radiation(QLabel* targetLabel, double radius,
    double xOffset, double yOffset, QWidget* parent)
    : QWidget(parent),
    m_targetLabel(targetLabel),
    m_radius(qMax(20.0, radius)),
    m_lineCount(0),
    m_editMode(Mode_None),
    m_isDragging(false),
    m_currentHighlightLine(-1),
    m_highlightTotalSec(0),
    m_singleLineMs(0),
    m_xOffset(xOffset),
    m_yOffset(yOffset),
    m_hoverLineIndex(-1),
    m_selectedLineIndex(0)          // 默认第一条线高亮
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);

    // 默认颜色改为绿色
    m_pen.setColor(QColor(0, 255, 0, 100));
    m_pen.setWidth(0);
    setLineCount(16);

    if (m_targetLabel) {
        setParent(m_targetLabel);
        resize(m_targetLabel->size());
        // x正=向下，y正=向右
        m_center = m_targetLabel->rect().center() + QPointF(m_yOffset, m_xOffset);
    }

    m_highlightTimer = new QTimer(this);
    m_highlightTimer->setSingleShot(false);
    connect(m_highlightTimer, &QTimer::timeout, this, [this]() {
        int nextLine = m_currentHighlightLine + 1;
        if (nextLine >= m_lineCount) {
            stopLineHighlight();
        }
        else {
            m_currentHighlightLine = nextLine;
            update();
        }
        });
}

void Radiation::setLineCount(int count)
{
    if (count < 0) return;
    if (count != m_lineCount) {
        m_lineCount = count;
        if (m_selectedLineIndex >= m_lineCount) {
            m_selectedLineIndex = (m_lineCount > 0) ? 0 : -1;
        }
        update();
    }
}

void Radiation::setLineColor(const QColor& color)
{
    if (m_pen.color() != color) {
        m_pen.setColor(color);
        update();
    }
}

void Radiation::setRadius(int radius)
{
    if (radius <= 0 || radius == m_radius) return;
    m_radius = radius;
    if (m_targetLabel) {
        m_center = constrainToLabel(m_center);
    }
    update();
}

void Radiation::setSelectedLine(int index)
{
    if (m_lineCount <= 0) {
        m_selectedLineIndex = -1;
        update();
        return;
    }
    if (index < 0 || index >= m_lineCount) {
        qWarning() << "Invalid line index:" << index;
        return;
    }
    if (m_selectedLineIndex != index) {
        m_selectedLineIndex = index;
        update();
    }
}

void Radiation::drawArrow(QPainter& painter, const QPointF& from, const QPointF& to) const
{
    QPointF dir = to - from;
    double len = hypot(dir.x(), dir.y());
    if (len < 1e-6) return;
    dir /= len; // 单位方向向量

    constexpr double arrowLen = 8.0;      // 箭头翼长
    constexpr double arrowAngle = M_PI / 6.0; // 30°张角

    // 旋转 dir 向量 ±30° 得到两翼方向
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

    // 用当前画笔颜色填充箭头
    QBrush oldBrush = painter.brush();
    painter.setBrush(painter.pen().color());
    painter.drawPolygon(arrow);
    painter.setBrush(oldBrush);
}

void Radiation::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    if (!m_targetLabel) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(m_pen);

    QPointF centerWidget = mapFromLabel(m_center);
    painter.drawEllipse(centerWidget, m_radius, m_radius);

    if (m_lineCount > 0) {
        // 第一条线水平向右，顺时针增加（角度递减）
        double totalAngle = M_PI;
        double startAngle = 0.0;
        double angleStep = -totalAngle / m_lineCount;

        for (int i = 0; i < m_lineCount; ++i) {
            double currentAngle = startAngle + i * angleStep;

            // endPoint1 始终位于圆的下半部分（或右/左边界）
            QPointF endPoint1(
                centerWidget.x() + m_radius * cos(currentAngle),
                centerWidget.y() - m_radius * sin(currentAngle)
            );
            QPointF endPoint2(
                centerWidget.x() - m_radius * cos(currentAngle),
                centerWidget.y() + m_radius * sin(currentAngle)
            );

            // 设置画笔颜色（优先级：定时器 > 选中 > 悬停 > 默认）
            if (m_currentHighlightLine == i) {
                QPen highlightPen;
                highlightPen.setColor(QColor(240, 240, 240, 255)); // 白色
                highlightPen.setWidth(2);
                painter.setPen(highlightPen);
            }
            else if (m_selectedLineIndex == i) {
                QPen selectedPen;
                selectedPen.setColor(QColor(255, 200, 0, 255)); // 黄色
                selectedPen.setWidth(2);
                painter.setPen(selectedPen);
            }
            else if (m_hoverLineIndex == i) {
                QPen hoverPen;
                hoverPen.setColor(QColor(0, 255, 0, 255)); // 亮绿
                hoverPen.setWidth(2);
                painter.setPen(hoverPen);
            }
            else {
                painter.setPen(m_pen); // 默认绿
            }

            painter.drawLine(endPoint1, endPoint2);

            // 高亮时在最后面（endPoint1，始终位于下半部分）画箭头
            bool isHighlighted = (m_currentHighlightLine == i) ||
                (m_selectedLineIndex == i) ||
                (m_hoverLineIndex == i);
            if (isHighlighted) {
                drawArrow(painter, centerWidget, endPoint1);
            }
        }
    }
}

void Radiation::mousePressEvent(QMouseEvent* event)
{
    if (!m_targetLabel || event->button() != Qt::LeftButton || m_dragState == false) return;

    // 优先使用悬停检测到的线（最准确，避免重新计算误差）
    if (m_hoverLineIndex != -1) {
        m_selectedLineIndex = m_hoverLineIndex;
        update();
        emit signalLineSelected(m_selectedLineIndex);   // ← 新增
        return;
    }

    // 无悬停时：找距离最近的线
    if (m_lineCount > 0) {
        QPointF centerWidget = mapFromLabel(m_center);
        double totalAngle = M_PI;
        double startAngle = 0.0;
        double angleStep = -totalAngle / m_lineCount;

        int closestLine = -1;
        double minDist = 1e9;

        for (int i = 0; i < m_lineCount; ++i) {
            double currentAngle = startAngle + i * angleStep;
            QPointF endPoint1(
                centerWidget.x() + m_radius * cos(currentAngle),
                centerWidget.y() - m_radius * sin(currentAngle)
            );
            QPointF endPoint2(
                centerWidget.x() - m_radius * cos(currentAngle),
                centerWidget.y() + m_radius * sin(currentAngle)
            );

            double dist = distanceToSegment(event->pos(), endPoint1, endPoint2);
            if (dist < minDist) {
                minDist = dist;
                closestLine = i;
            }
        }

        if (closestLine != -1 && minDist < 12.0) {
            m_selectedLineIndex = closestLine;
            update();
            emit signalLineSelected(m_selectedLineIndex);   // ← 新增
            return;
        }
    }

    // 原有逻辑：点击圆内启动拖动
    QPointF mouseInLabel = mapToLabel(QPointF(event->pos()));
    double distanceToCenter = hypot(
        mouseInLabel.x() - m_center.x(),
        mouseInLabel.y() - m_center.y()
    );

    if (distanceToCenter <= m_radius) {
        m_editMode = Mode_DragCenter;
        m_lastMousePos = event->pos();
        m_isDragging = true;
        m_dragStartCenter = m_center;
        m_totalDragOffset = QPointF(0, 0);
    }
}

void Radiation::mouseMoveEvent(QMouseEvent* event)
{
    if (m_isDragging && m_editMode == Mode_DragCenter) {
        QPointF deltaWidget = event->pos() - m_lastMousePos;
        QPointF deltaLabel = mapToLabel(QPointF(event->pos())) - mapToLabel(m_lastMousePos);
        m_center += deltaLabel;
        m_center = constrainToLabel(m_center);
        m_lastMousePos = event->pos();
        update();
    }
    else {
        // 悬停高亮检测：找最小距离
        int oldHover = m_hoverLineIndex;
        m_hoverLineIndex = -1;

        if (m_lineCount > 0) {
            QPointF centerWidget = mapFromLabel(m_center);
            double totalAngle = M_PI;
            double startAngle = 0.0;
            double angleStep = -totalAngle / m_lineCount;
            double minDist = 1e9;

            for (int i = 0; i < m_lineCount; ++i) {
                double currentAngle = startAngle + i * angleStep;
                QPointF endPoint1(
                    centerWidget.x() + m_radius * cos(currentAngle),
                    centerWidget.y() - m_radius * sin(currentAngle)
                );
                QPointF endPoint2(
                    centerWidget.x() - m_radius * cos(currentAngle),
                    centerWidget.y() + m_radius * sin(currentAngle)
                );

                double dist = distanceToSegment(event->pos(), endPoint1, endPoint2);
                if (dist < minDist) {
                    minDist = dist;
                    if (dist < 10.0) { // 悬停阈值稍大，确保容易触发
                        m_hoverLineIndex = i;
                    }
                }
            }
        }

        if (oldHover != m_hoverLineIndex) {
            update();
        }
    }
}

void Radiation::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_isDragging) {
        m_editMode = Mode_None;
        m_isDragging = false;

        m_totalDragOffset = m_center - m_dragStartCenter;
        QPointF centerTotalOffset = m_center - m_targetLabel->rect().center();
        m_radiation_dragPositionDelta_convert(centerTotalOffset);
        emit convert_m_dragPosnDelta(convert_m_dragPositionDelta.x(), convert_m_dragPositionDelta.y());
    }
}

void Radiation::resizeEvent(QResizeEvent* event)
{
    if (m_targetLabel) {
        resize(m_targetLabel->size());
        m_center = constrainToLabel(m_center);
        update();
    }
    QWidget::resizeEvent(event);
}

void Radiation::leaveEvent(QEvent* event)
{
    if (m_hoverLineIndex != -1) {
        m_hoverLineIndex = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

QPointF Radiation::mapToLabel(const QPointF& widgetPos) const
{
    if (!m_targetLabel) return widgetPos;
    return m_targetLabel->mapFromGlobal(mapToGlobal(widgetPos.toPoint()));
}

QPointF Radiation::mapFromLabel(const QPointF& labelPos) const
{
    if (!m_targetLabel) return labelPos;
    return mapFromGlobal(m_targetLabel->mapToGlobal(labelPos.toPoint()));
}

QPointF Radiation::constrainToLabel(const QPointF& labelPos) const
{
    return labelPos;
    /*if (!m_targetLabel) return labelPos;

    QRectF labelRect = m_targetLabel->rect();
    qreal safeMinX = labelRect.left() + m_radius;
    qreal safeMaxX = labelRect.right() - m_radius;
    qreal safeMinY = labelRect.top() + m_radius;
    qreal safeMaxY = labelRect.bottom() - m_radius;

    return QPointF(
        qBound(safeMinX, labelPos.x(), safeMaxX),
        qBound(safeMinY, labelPos.y(), safeMaxY)
    );*/
}

double Radiation::distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b) const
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

void Radiation::startLineHighlight(int totalSeconds, bool startImmediately)
{
    if (m_lineCount <= 0 || totalSeconds <= 0) {
        qWarning() << "Line count is 0 or total seconds is invalid!";
        return;
    }
    m_highlightTotalSec = totalSeconds;
    m_singleLineMs = (totalSeconds * 1000) / m_lineCount;
    m_currentHighlightLine = 0;
    m_highlightTimer->setInterval(m_singleLineMs);
    if (startImmediately) {
        m_highlightTimer->start();
    }
    update();
}

void Radiation::stopLineHighlight()
{
    m_highlightTimer->stop();
    m_currentHighlightLine = -1;
    m_highlightTotalSec = 0;
    m_singleLineMs = 0;
    update();
}

void Radiation::NotDrag()
{
    m_dragState = false;
}

void Radiation::CanDrag()
{
    m_dragState = true;
}

void Radiation::centerAtLabelCenter()
{
    if (m_targetLabel) {
        m_center = m_targetLabel->rect().center() + QPointF(m_yOffset, m_xOffset);
        m_center = constrainToLabel(m_center);
        update();
    }
}

void Radiation::m_radiation_dragPositionDelta_convert(QPointF Pos)
{
    convert_m_dragPositionDelta.setX(Pos.x() / 15.686);
    convert_m_dragPositionDelta.setY(Pos.y() / 16.3);
}

void Radiation::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (!m_dragState) {
        event->ignore();
        return;
    }

    if (!m_targetLabel) {
        QWidget::mouseDoubleClickEvent(event);
        return;
    }

    QPointF mouseInLabel = mapToLabel(QPointF(event->pos()));
    constexpr qreal kCenterHitRadius = 6.0;
    qreal distToCenter = std::hypot(mouseInLabel.x() - m_center.x(), mouseInLabel.y() - m_center.y());
    bool hit = (distToCenter <= m_radius) || (distToCenter <= kCenterHitRadius);

    if (!hit) {
        event->ignore();
        return;
    }
}