#include "Radiation.h"
#include <QPainter>
#include <QMouseEvent>
#include <QRectF>
#include <cmath>
#include <QDebug>

Radiation::Radiation(QLabel* targetLabel, double radius, QWidget* parent)
    : QWidget(parent),
    m_targetLabel(targetLabel),
    m_radius(qMax(20.0, radius)),  // 最小半径20，避免过小
    m_lineCount(0),
    m_editMode(Mode_None),
    m_isDragging(false),
    // 新增：初始化高亮相关变量
    m_currentHighlightLine(-1),  // 初始无高亮
    m_highlightTotalSec(0),
    m_singleLineMs(0)
{
    // 基础属性配置
    setAttribute(Qt::WA_TranslucentBackground);  // 透明背景，不遮挡Label
    setMouseTracking(false);  // 无需实时跟踪鼠标，按下时才触发交互
    m_pen.setColor(QColor(55, 182, 189,100));  // 默认线条颜色
    m_pen.setWidth(0);          // 默认线条宽度
    setLineCount(16);

    // 初始化：绑定Label并居中
    if (m_targetLabel) {
        setParent(m_targetLabel);          // 依附于目标Label
        resize(m_targetLabel->size());     // 与Label同大小，确保绘制范围完整
        m_center = m_targetLabel->rect().center();  // 圆心初始在Label中心
    }

    // 新增：初始化定时器
    m_highlightTimer = new QTimer(this);
    m_highlightTimer->setSingleShot(false);  // 非单次触发（循环执行）
    // 新增：初始化定时器
    connect(m_highlightTimer, &QTimer::timeout, this, [this]() {
        // 计算下一根要高亮的线条索引（当前索引 + 1）
        int nextLine = m_currentHighlightLine + 1;

        // 判断：如果下一根线的索引 ≥ 总线条数，说明已遍历完所有线
        if (nextLine >= m_lineCount) {
            stopLineHighlight();  // 停止高亮，重置状态
        }
        else {
            // 未遍历完，继续切换到下一根线
            m_currentHighlightLine = nextLine;
            update();  // 重绘以显示新高亮线
        }
        });
}

// 外部接口：设置等分线条数
void Radiation::setLineCount(int count)
{
    if (count < 0) return;  // 过滤无效值（负数不绘制）
    if (count != m_lineCount) {
        m_lineCount = count;
        update();  // 线条数变化，触发重绘
    }
}

// 外部接口：设置线条颜色
void Radiation::setLineColor(const QColor& color)
{
    if (m_pen.color() != color) {
        m_pen.setColor(color);
        update();  // 颜色变化，触发重绘
    }
}

// 外部接口：设置圆半径
void Radiation::setRadius(int radius)
{
    if (radius <= 0 || radius == m_radius) return;  // 过滤无效值
    m_radius = radius;
    // 重新约束圆心，确保新半径下圆仍在Label内
    if (m_targetLabel) {
        m_center = constrainToLabel(m_center);
    }
    update();  // 半径变化，触发重绘
}

// 绘制事件：核心绘制逻辑
// 绘制事件：核心修复逻辑
void Radiation::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    if (!m_targetLabel) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(m_pen);  // 默认画笔样式（未高亮的线用这个）

    // 1. 转换圆心坐标（原有逻辑不变）
    QPointF centerWidget = mapFromLabel(m_center);

    // 2. 绘制圆形边框（原有逻辑不变）
	painter.drawEllipse(centerWidget, m_radius, m_radius);  //控制是否绘制圆形边框


    // 3. 绘制等分线（核心修改：添加高亮判断）
    if (m_lineCount > 0) {
        double totalAngle = M_PI;
        double startAngle = -M_PI_2;
        double angleStep = totalAngle / m_lineCount;

        for (int i = 0; i < m_lineCount; ++i) {
            // 计算当前线的两个端点（原有逻辑不变）
            double currentAngle = startAngle + i * angleStep;
            QPointF endPoint1(
                centerWidget.x() + m_radius * cos(currentAngle),
                centerWidget.y() - m_radius * sin(currentAngle)
            );
            QPointF endPoint2(
                centerWidget.x() - m_radius * cos(currentAngle),
                centerWidget.y() + m_radius * sin(currentAngle)
            );

            // 新增：判断当前线是否需要高亮
            if (m_currentHighlightLine == i) {
                QPen highlightPen;
                highlightPen.setColor(QColor(240, 240, 240, 100));    // 高亮颜色
                highlightPen.setWidth(2);         // 高亮线条加粗
                painter.setPen(highlightPen);     // 切换为高亮画笔
            }
            else {
                // 非高亮线：恢复默认画笔样式
                painter.setPen(m_pen);
            }

            // 绘制当前线（无论是否高亮，都会绘制）
            painter.drawLine(endPoint1, endPoint2);
        }
    }

    //// 4. 绘制拖动控制点
    //if (m_editMode == Mode_DragCenter || m_isDragging) {
    //    painter.setBrush(Qt::red);
    //    painter.drawRect(centerWidget.x() - 4, centerWidget.y() - 4, 8, 8);
    //}
}

// 鼠标按下事件：启动拖动
void Radiation::mousePressEvent(QMouseEvent* event)
{
    if (!m_targetLabel || event->button() != Qt::LeftButton || m_dragState==false) return;

    QPointF mouseInLabel = mapToLabel(QPointF(event->pos()));
    double distanceToCenter = hypot(
        mouseInLabel.x() - m_center.x(),
        mouseInLabel.y() - m_center.y()
    );

    if (distanceToCenter <= m_radius) {
        m_editMode = Mode_DragCenter;
        m_lastMousePos = event->pos();
        m_isDragging = true;

        // 记录拖动开始时的圆心位置（关键：作为偏移量计算的起点）
        m_dragStartCenter = m_center;
        // 初始化总偏移量为0（每次拖动开始时重置）
        m_totalDragOffset = QPointF(0, 0);
    }
}

// 鼠标移动事件：处理拖动
void Radiation::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_isDragging || m_editMode != Mode_DragCenter) return;

    // 计算鼠标移动偏移（窗口坐标）：当前位置 - 上一次位置
    QPointF deltaWidget = event->pos() - m_lastMousePos;
    // 转换为Label坐标系偏移（确保拖动距离与Label匹配）
    QPointF deltaLabel = mapToLabel(QPointF(event->pos())) - mapToLabel(m_lastMousePos);

    // 更新圆心位置（圆随鼠标偏移移动）
    m_center += deltaLabel;
    // 约束圆心：确保整个圆不超出Label边界
    m_center = constrainToLabel(m_center);

    m_lastMousePos = event->pos();  // 更新鼠标位置记录
    update();  // 实时重绘，显示拖动效果
}

// 鼠标释放事件：结束拖动
void Radiation::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_isDragging) {
        m_editMode = Mode_None;
        m_isDragging = false;

        m_totalDragOffset = m_center - m_dragStartCenter;// 计算拖动前后的总偏移量（当前位置 - 拖动开始时的位置）
        QPointF centerTotalOffset = m_center - m_targetLabel->rect().center(); //偏移量 = 结束位置 - 控件中心位置
        m_radiation_dragPositionDelta_convert(centerTotalOffset);
        emit convert_m_dragPosnDelta(convert_m_dragPositionDelta.x(), convert_m_dragPositionDelta.y());
    }
}

// 大小变化事件：同步Label大小
void Radiation::resizeEvent(QResizeEvent* event)
{
    if (m_targetLabel) {
        resize(m_targetLabel->size());  // 与Label保持同大小
        // 重新约束圆心，避免Label缩放后圆超出边界
        m_center = constrainToLabel(m_center);
        update();  // 缩放后重绘
    }
    QWidget::resizeEvent(event);
}

// 坐标转换：窗口坐标 → Label坐标
QPointF Radiation::mapToLabel(const QPointF& widgetPos) const
{
    if (!m_targetLabel) return widgetPos;
    // 转换逻辑：窗口局部坐标 → 全局坐标 → Label局部坐标
    return m_targetLabel->mapFromGlobal(mapToGlobal(widgetPos.toPoint()));
}

// 坐标转换：Label坐标 → 窗口坐标
QPointF Radiation::mapFromLabel(const QPointF& labelPos) const
{
    if (!m_targetLabel) return labelPos;
    // 转换逻辑：Label局部坐标 → 全局坐标 → 窗口局部坐标
    return mapFromGlobal(m_targetLabel->mapToGlobal(labelPos.toPoint()));
}

// 约束圆心在Label内：确保圆不超出Label边界
QPointF Radiation::constrainToLabel(const QPointF& labelPos) const
{
    if (!m_targetLabel) return labelPos;

    QRectF labelRect = m_targetLabel->rect();
    // 计算安全区域：预留半径空间（圆的边缘不超出Label）
    qreal safeMinX = labelRect.left() + m_radius;
    qreal safeMaxX = labelRect.right() - m_radius;
    qreal safeMinY = labelRect.top() + m_radius;
    qreal safeMaxY = labelRect.bottom() - m_radius;

    // 约束圆心在安全区域内（qBound：限制值在[min, max]之间）
    return QPointF(
        qBound(safeMinX, labelPos.x(), safeMaxX),
        qBound(safeMinY, labelPos.y(), safeMaxY)
    );
}

// 启动高亮：计算单根线时长，启动定时器
void Radiation::startLineHighlight(int totalSeconds, bool startImmediately)
{
    if (m_lineCount <= 0 || totalSeconds <= 0) {
        qWarning() << "Line count is 0 or total seconds is invalid!";
        return;
    }
    m_highlightTotalSec = totalSeconds;
    m_singleLineMs = (totalSeconds * 1000) / m_lineCount;

    // 强制从第0根线开始高亮（无论上次停止时的索引）
    m_currentHighlightLine = 0;

    m_highlightTimer->setInterval(m_singleLineMs);
    if (startImmediately) {
        m_highlightTimer->start();
    }

    update();
}

// 停止高亮：重置状态，停止定时器
void Radiation::stopLineHighlight()
{
    m_highlightTimer->stop();          // 停止定时器
    m_currentHighlightLine = -1;       // 重置为无高亮
    m_highlightTotalSec = 0;           // 清空总时长
    m_singleLineMs = 0;                // 清空单根线时长
    update();                          // 触发重绘，恢复所有线默认样式
}

// 禁用拖动功能
void Radiation::NotDrag()
{
    m_dragState = false;
}

// 启用拖动功能
void Radiation::CanDrag()
{
    m_dragState = true;
}

void Radiation::centerAtLabelCenter()
{
    if (m_targetLabel) {
        m_center = m_targetLabel->rect().center();  // 圆心移动到Label中心
        update();  // 重绘显示更新后的圆心位置
	}
}

void Radiation::m_radiation_dragPositionDelta_convert(QPointF Pos)
{
    convert_m_dragPositionDelta.setX(Pos.x() / 15.686);
    convert_m_dragPositionDelta.setY(Pos.y() / 16.3);
}

void Radiation::mouseDoubleClickEvent(QMouseEvent* event)
{
    // 事件穿透控制
    // - 不可拖动时：忽略事件，让父控件(Label)处理双击
    // - 可拖动时：仅当双击落在圆(或圆心附近)时拦截；否则也忽略让父控件处理

    if (!m_dragState) {
        event->ignore();
        return;
    }

    if (!m_targetLabel) {
        QWidget::mouseDoubleClickEvent(event);
        return;
    }

    // 转到Label坐标系做命中判断
    QPointF mouseInLabel = mapToLabel(QPointF(event->pos()));

    // 1) 双击圆心附近：认为命中
    constexpr qreal kCenterHitRadius = 6.0;
    qreal distToCenter = std::hypot(mouseInLabel.x() - m_center.x(), mouseInLabel.y() - m_center.y());

    // 2) 双击在圆内：也认为命中
    bool hit = (distToCenter <= m_radius) || (distToCenter <= kCenterHitRadius);

    if (!hit) {
        // 未命中圆区域：忽略事件，允许传递给父控件
        event->ignore();
        return;
    }

    // 命中时不ignore：由本控件“拦截”双击，避免父控件响应
}
