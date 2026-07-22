#include "DraggableVerticalLineWidget.h"
#include <QMouseEvent>
#include <QPainterPath>
#include <QCoreApplication>
#include <QHoverEvent>

DraggableVerticalLineWidget::DraggableVerticalLineWidget(QWidget* parent)
    : QWidget(parent)
    , m_lineX(1)
    , m_isDragging(false)
    , m_isHovered(false)
    , m_dragEnabled(true)
    , m_isVisible(true)
    , m_pendingX(-1)
    , m_hasPendingSignal(false)
    , m_minX(1)
    , m_maxX(775)
    , m_minY(0)
    , m_maxY(776)
    , m_lineColor(0, 255, 0)
    , m_lineStyle(Qt::SolidLine)
    , m_arrowDirection(ArrowUp)
    , m_hotZoneExpand(DEFAULT_HOT_ZONE_EXPAND)
    , m_highlightOnHover(true)
    , m_offsetX(0)
    , m_offsetY(0)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(1);
    connect(m_debounceTimer, &QTimer::timeout, this, &DraggableVerticalLineWidget::onDebounceTimeout);
}

DraggableVerticalLineWidget::~DraggableVerticalLineWidget()
{
    if (m_debounceTimer)
    {
        m_debounceTimer->stop();
        delete m_debounceTimer;
        m_debounceTimer = nullptr;
    }
}

// ==================== 高亮开关 ====================
void DraggableVerticalLineWidget::setHighlightOnHover(bool enabled)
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

bool DraggableVerticalLineWidget::getHighlightOnHover() const
{
    return m_highlightOnHover;
}

// ==================== 多目标穿透接口 ====================
void DraggableVerticalLineWidget::addPassThroughTarget(QWidget* targetWidget)
{
    if (targetWidget && !m_passThroughTargets.contains(targetWidget))
        m_passThroughTargets.append(targetWidget);
}

void DraggableVerticalLineWidget::removePassThroughTarget(QWidget* targetWidget)
{
    m_passThroughTargets.removeAll(targetWidget);
    clearHoverTargetForWidget(targetWidget);
}

void DraggableVerticalLineWidget::clearPassThroughTargets()
{
    clearAllHoverTargets();
    m_passThroughTargets.clear();
}

QList<QWidget*> DraggableVerticalLineWidget::getPassThroughTargets() const
{
    return m_passThroughTargets;
}

// 兼容旧接口
void DraggableVerticalLineWidget::setPassThroughTarget(QWidget* targetWidget)
{
    clearPassThroughTargets();
    if (targetWidget)
        addPassThroughTarget(targetWidget);
}

QWidget* DraggableVerticalLineWidget::getPassThroughTarget() const
{
    return m_passThroughTargets.isEmpty() ? nullptr : m_passThroughTargets.first();
}

// ==================== 多目标 hover 管理 ====================
void DraggableVerticalLineWidget::updateHoverTargetForWidget(QWidget* targetWidget, const QPoint& globalPos)
{
    if (!targetWidget || !targetWidget->isVisible()) {
        clearHoverTargetForWidget(targetWidget);
        return;
    }

    QPoint targetLocalPos = targetWidget->mapFromGlobal(globalPos);
    if (!targetWidget->rect().contains(targetLocalPos)) {
        clearHoverTargetForWidget(targetWidget);
        return;
    }

    // 递归找到最深子控件
    QWidget* target = targetWidget;
    while (QWidget* child = target->childAt(targetLocalPos)) {
        target = child;
        targetLocalPos = target->mapFromGlobal(globalPos);
    }

    QWidget* lastTarget = m_lastHoverTargets.value(targetWidget, nullptr);
    if (target == lastTarget)
        return;

    // 离开旧目标
    if (lastTarget) {
        lastTarget->setAttribute(Qt::WA_UnderMouse, false);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QHoverEvent leaveEvent(QEvent::HoverLeave, QPointF(-1, -1), QPointF(-1, -1), QPointF(-1, -1));
#else
        QHoverEvent leaveEvent(QEvent::HoverLeave, QPoint(-1, -1), QPoint(-1, -1));
#endif
        QCoreApplication::sendEvent(lastTarget, &leaveEvent);
    }

    // 进入新目标
    if (target) {
        target->setAttribute(Qt::WA_UnderMouse, true);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QHoverEvent enterEvent(QEvent::HoverEnter, QPointF(targetLocalPos), QPointF(targetLocalPos), QPointF(targetLocalPos));
#else
        QHoverEvent enterEvent(QEvent::HoverEnter, targetLocalPos, targetLocalPos);
#endif
        QCoreApplication::sendEvent(target, &enterEvent);
    }

    m_lastHoverTargets[targetWidget] = target;
}

void DraggableVerticalLineWidget::clearHoverTargetForWidget(QWidget* targetWidget)
{
    QWidget* lastTarget = m_lastHoverTargets.take(targetWidget);
    if (lastTarget) {
        lastTarget->setAttribute(Qt::WA_UnderMouse, false);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QHoverEvent leaveEvent(QEvent::HoverLeave, QPointF(-1, -1), QPointF(-1, -1), QPointF(-1, -1));
#else
        QHoverEvent leaveEvent(QEvent::HoverLeave, QPoint(-1, -1), QPoint(-1, -1));
#endif
        QCoreApplication::sendEvent(lastTarget, &leaveEvent);
    }
}

void DraggableVerticalLineWidget::clearAllHoverTargets()
{
    for (auto it = m_lastHoverTargets.begin(); it != m_lastHoverTargets.end(); ++it) {
        QWidget* lastTarget = it.value();
        if (lastTarget) {
            lastTarget->setAttribute(Qt::WA_UnderMouse, false);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            QHoverEvent leaveEvent(QEvent::HoverLeave, QPointF(-1, -1), QPointF(-1, -1), QPointF(-1, -1));
#else
            QHoverEvent leaveEvent(QEvent::HoverLeave, QPoint(-1, -1), QPoint(-1, -1));
#endif
            QCoreApplication::sendEvent(lastTarget, &leaveEvent);
        }
    }
    m_lastHoverTargets.clear();
}

// ==================== 多目标事件转发 ====================
bool DraggableVerticalLineWidget::forwardMouseEventToAllTargets(QMouseEvent* event)
{
    QPoint globalPos = mapToGlobal(event->pos());
    bool anyHandled = false;

    for (QWidget* targetWidget : m_passThroughTargets)
    {
        if (!targetWidget || !targetWidget->isVisible())
            continue;

        QPoint targetLocalPos = targetWidget->mapFromGlobal(globalPos);
        if (!targetWidget->rect().contains(targetLocalPos))
            continue;

        // 递归找到最深子控件
        QWidget* target = targetWidget;
        while (QWidget* child = target->childAt(targetLocalPos))
        {
            target = child;
            targetLocalPos = target->mapFromGlobal(globalPos);
        }

        QMouseEvent forwardedEvent(
            event->type(),
            QPointF(targetLocalPos),
            QPointF(globalPos),
            event->button(),
            event->buttons(),
            event->modifiers()
        );

        if (QCoreApplication::sendEvent(target, &forwardedEvent))
        {
            if (event->type() == QEvent::MouseButtonPress)
                target->setFocus(Qt::MouseFocusReason);
            anyHandled = true;
            // 不 break，允许多个目标同时处理
        }
    }
    return anyHandled;
}

bool DraggableVerticalLineWidget::forwardMouseMoveToAllTargets(QMouseEvent* event)
{
    QPoint globalPos = mapToGlobal(event->pos());
    bool anyHandled = false;

    for (QWidget* targetWidget : m_passThroughTargets)
    {
        if (!targetWidget || !targetWidget->isVisible())
            continue;

        QPoint targetLocalPos = targetWidget->mapFromGlobal(globalPos);
        if (!targetWidget->rect().contains(targetLocalPos))
            continue;

        // 递归找到最深子控件
        QWidget* target = targetWidget;
        while (QWidget* child = target->childAt(targetLocalPos))
        {
            target = child;
            targetLocalPos = target->mapFromGlobal(globalPos);
        }

        updateHoverTargetForWidget(targetWidget, globalPos);

        QMouseEvent forwardedEvent(
            event->type(),
            QPointF(targetLocalPos),
            QPointF(globalPos),
            event->button(),
            event->buttons(),
            event->modifiers()
        );

        if (QCoreApplication::sendEvent(target, &forwardedEvent))
            anyHandled = true;
    }

    if (!anyHandled)
        clearAllHoverTargets();

    return anyHandled;
}

// ==================== 重写 event ====================
bool DraggableVerticalLineWidget::event(QEvent* event)
{
    switch (event->type())
    {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);

        if (m_isDragging)
            break;

        if (isInHotZone(mouseEvent->pos()))
            break;

        if (!m_passThroughTargets.isEmpty())
        {
            if (forwardMouseEventToAllTargets(mouseEvent))
                return true;
        }
        return false;
    }

    case QEvent::MouseMove:
    {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);

        if (m_isDragging)
            break;

        // hover 高亮判断
        if (m_highlightOnHover)
        {
            bool wasHovered = m_isHovered;
            m_isHovered = isInHotZone(mouseEvent->pos());
            if (wasHovered != m_isHovered)
                update();

            if (m_isHovered) {
                clearAllHoverTargets();
                break;
            }
        }

        if (!m_passThroughTargets.isEmpty())
        {
            if (forwardMouseMoveToAllTargets(mouseEvent))
                return true;
        }
        else
        {
            clearAllHoverTargets();
        }
        return false;
    }

    case QEvent::HoverEnter:
    case QEvent::HoverLeave:
    case QEvent::HoverMove:
    {
        if (!m_highlightOnHover)
            break;

        QHoverEvent* hoverEvent = static_cast<QHoverEvent*>(event);
        QPoint hoverPos = hoverEvent->position().toPoint();

        if (!isInHotZone(hoverPos))
        {
            if (m_isHovered)
            {
                m_isHovered = false;
                update();
            }
            if (cursor().shape() != Qt::ArrowCursor)
                setCursor(Qt::ArrowCursor);
            return false;
        }
        break;
    }

    default:
        break;
    }

    return QWidget::event(event);
}

// ==================== 热区设置 ====================
void DraggableVerticalLineWidget::setHotZoneExpand(int expand)
{
    m_hotZoneExpand = qMax(0, expand);
}

int DraggableVerticalLineWidget::getHotZoneExpand() const
{
    return m_hotZoneExpand;
}

// ==================== 线条位置 ====================
void DraggableVerticalLineWidget::setLineX(int x)
{
    x = qBound(m_minX, x, m_maxX);
    if (m_lineX != x)
    {
        m_lineX = x;
        update();
    }
}

int DraggableVerticalLineWidget::getLineX()
{
    return m_lineX;
}

// ==================== 拖拽使能 ====================
void DraggableVerticalLineWidget::setDragEnabled(bool enabled)
{
    m_dragEnabled = enabled;
    if (!enabled && m_isDragging)
    {
        m_isDragging = false;
        update();
    }
}

bool DraggableVerticalLineWidget::getDragEnabled() const
{
    return m_dragEnabled;
}

// ==================== 可见性 ====================
void DraggableVerticalLineWidget::setLineVisible(bool visible)
{
    m_isVisible = visible;
    setVisible(visible);
}

bool DraggableVerticalLineWidget::getVisible() const
{
    return m_isVisible;
}

// ==================== 范围设置 ====================
void DraggableVerticalLineWidget::setXRange(int minX, int maxX)
{
    if (minX < maxX)
    {
        m_minX = minX;
        m_maxX = maxX;
        if (m_lineX < m_minX)
            m_lineX = m_minX;
        else if (m_lineX > m_maxX)
            m_lineX = m_maxX;
        update();
    }
}

void DraggableVerticalLineWidget::setYRange(int minY, int maxY)
{
    if (minY < maxY)
    {
        m_minY = minY;
        m_maxY = maxY;
        update();
    }
}

// ==================== 范围获取 ====================
int DraggableVerticalLineWidget::getMinX() const
{
    return m_minX;
}

int DraggableVerticalLineWidget::getMaxX() const
{
    return m_maxX;
}

int DraggableVerticalLineWidget::getMinY() const
{
    return m_minY;
}

int DraggableVerticalLineWidget::getMaxY() const
{
    return m_maxY;
}

// ==================== 颜色设置 ====================
void DraggableVerticalLineWidget::setLineColor(const QColor& color)
{
    m_lineColor = color;
    update();
}

void DraggableVerticalLineWidget::setLineColor(int r, int g, int b, int alpha)
{
    m_lineColor = QColor(r, g, b, alpha);
    update();
}

// ==================== 线型 ====================
void DraggableVerticalLineWidget::setLineStyle(Qt::PenStyle style)
{
    m_lineStyle = style;
    update();
}

// ==================== 箭头 ====================
void DraggableVerticalLineWidget::setArrowVisible(bool visible)
{
    setArrowDirection(visible ? ArrowUp : NoArrow);
}

void DraggableVerticalLineWidget::setArrowDirection(ArrowDirection dir)
{
    m_arrowDirection = dir;
    update();
}

void DraggableVerticalLineWidget::setOffset(int x, int y)
{
    int tmp = qBound(m_minX, m_lineX + x, m_maxX);
    m_offsetX = tmp - m_lineX;
    tmp = qBound(m_minY, (m_maxY - m_minY) / 2 + y, m_maxY);
    m_offsetY = tmp - (m_maxY - m_minY) / 2;
}

// ==================== 绘制 ====================
void DraggableVerticalLineWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)

        if (!m_isVisible)
            return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    drawLine(painter);
    drawArrows(painter);
}

void DraggableVerticalLineWidget::drawLine(QPainter& painter)
{
    bool highlight = m_highlightOnHover && (m_isHovered || m_isDragging);
    int lineWidth = highlight ? 2 : 2;
    int alpha = highlight ? 255 : 128;
    QColor lineColor = m_lineColor;
    lineColor.setAlpha(alpha);

    QPen pen(lineColor, lineWidth);
    pen.setStyle(m_lineStyle);
    painter.setPen(pen);

    double lineCenterX = m_lineX + lineWidth / 2.0 + m_offsetX;

    int lineStartY = m_minY + m_offsetY;
    int lineEndY = m_maxY + m_offsetY;
    int arrowHeight = highlight ? 6 : 5;

    if (m_arrowDirection == ArrowUp || m_arrowDirection == ArrowBoth)
        lineStartY = qMax(lineStartY + arrowHeight, m_minY + m_offsetY);
    if (m_arrowDirection == ArrowDown || m_arrowDirection == ArrowBoth)
        lineEndY = qMin(lineEndY - arrowHeight, m_maxY + m_offsetY);

    if (lineStartY < lineEndY)
        painter.drawLine(QPointF(lineCenterX, lineStartY), QPointF(lineCenterX, lineEndY));
}

void DraggableVerticalLineWidget::drawArrows(QPainter& painter)
{
    if (m_arrowDirection == NoArrow)
        return;

    bool highlight = m_highlightOnHover && (m_isHovered || m_isDragging);
    int arrowWidth = highlight ? 5 : 4;
    int arrowHeight = highlight ? 6 : 5;
    int lineWidth = highlight ? 2 : 2;
    int alpha = highlight ? 255 : 220;

    QColor arrowColor = m_lineColor;
    arrowColor.setAlpha(alpha);
    painter.setPen(Qt::NoPen);
    painter.setBrush(arrowColor);

    double centerX = m_lineX + lineWidth / 2.0 + m_offsetX;

    // 上箭头
    if (m_arrowDirection == ArrowUp || m_arrowDirection == ArrowBoth)
    {
        int topArrowTipY = qMin(m_minY + m_offsetY, m_minY);
        int topArrowBodyY = topArrowTipY + arrowHeight;
        if (topArrowBodyY < m_maxY + m_offsetY && topArrowTipY >= 0)
        {
            QPainterPath topArrow;
            topArrow.moveTo(centerX, topArrowTipY);
            topArrow.lineTo(centerX - arrowWidth / 2.0, topArrowBodyY);
            topArrow.lineTo(centerX + arrowWidth / 2.0, topArrowBodyY);
            topArrow.closeSubpath();
            painter.drawPath(topArrow);
        }
    }

    // 下箭头
    if (m_arrowDirection == ArrowDown || m_arrowDirection == ArrowBoth)
    {
        int bottomArrowTipY = qMin(m_maxY + m_offsetY, m_maxY);
        int bottomArrowBodyY = bottomArrowTipY - arrowHeight;
        if (bottomArrowBodyY > m_minY + m_offsetY && bottomArrowTipY <= height())
        {
            QPainterPath bottomArrow;
            bottomArrow.moveTo(centerX, bottomArrowTipY);
            bottomArrow.lineTo(centerX - arrowWidth / 2.0, bottomArrowBodyY);
            bottomArrow.lineTo(centerX + arrowWidth / 2.0, bottomArrowBodyY);
            bottomArrow.closeSubpath();
            painter.drawPath(bottomArrow);
        }
    }
}

// ==================== 热区判断 ====================
bool DraggableVerticalLineWidget::isInHotZone(const QPoint& pos) const
{
    int hotZoneLeft = m_lineX - m_hotZoneExpand;
    int hotZoneRight = m_lineX + 1 + m_hotZoneExpand;
    return (pos.x() >= hotZoneLeft && pos.x() <= hotZoneRight);
}

// ==================== 鼠标事件 ====================
void DraggableVerticalLineWidget::mousePressEvent(QMouseEvent* event)
{
    if (!m_dragEnabled || !m_isVisible)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    if (event->button() == Qt::LeftButton)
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

void DraggableVerticalLineWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_isVisible)
    {
        QWidget::mouseMoveEvent(event);
        return;
    }

    // 拖动时跳过 hover 判断
    if (!m_isDragging && m_highlightOnHover)
    {
        bool wasHovered = m_isHovered;
        m_isHovered = isInHotZone(event->pos());
        if (wasHovered != m_isHovered)
            update();
    }

    if (m_isDragging && m_dragEnabled)
    {
        updateLineX(event->pos().x());
        event->accept();
    }
    else
    {
        QWidget::mouseMoveEvent(event);
    }
}

void DraggableVerticalLineWidget::mouseReleaseEvent(QMouseEvent* event)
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

void DraggableVerticalLineWidget::enterEvent(QEnterEvent* event)
{
    QWidget::enterEvent(event);
}

void DraggableVerticalLineWidget::leaveEvent(QEvent* event)
{
    if (m_isHovered)
    {
        m_isHovered = false;
        update();
    }
    // 鼠标离开竖线控件时，清除下层所有 hover 状态
    clearAllHoverTargets();
    QWidget::leaveEvent(event);
}

// ==================== 线条位置更新 ====================
void DraggableVerticalLineWidget::updateLineX(int newX)
{
    newX = qBound(m_minX, newX, m_maxX);
    if (m_lineX != newX)
    {
        m_lineX = newX;
        update();

        m_pendingX = newX;
        m_hasPendingSignal = true;
        m_debounceTimer->start();
    }
}

// ==================== 防抖信号 ====================
void DraggableVerticalLineWidget::onDebounceTimeout()
{
    if (m_hasPendingSignal)
    {
        emit lineXChanged(m_pendingX);
        m_hasPendingSignal = false;
    }
}