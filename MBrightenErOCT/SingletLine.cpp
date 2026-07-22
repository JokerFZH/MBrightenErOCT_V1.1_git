#include "SingletLine.h"
#include <QPainter>
#include <QMouseEvent>
#include <QRectF>
#include <cmath>
#include <QVector2D>
#include <QDebug>
#include <QApplication> 

// 构造函数初始化
SingletLine::SingletLine(QLabel* parentLabel, int fixedLength, QWidget* parent)
    : QWidget(parent),
    m_parentLabel(parentLabel),
    m_editMode(Mode_None),
    m_handleSize(3),
    m_fixedLength(qMax(10, fixedLength)),
    m_initialRotateAngle(0.0),
    m_rotateStartAngle(0.0),
    m_rotateTotalDelta(0.0),
    m_dragStartCenter(QPointF(0, 0)),
    m_centerTotalOffset(QPointF(0, 0)),
    m_lastMousePos(QPointF(0,0))
{
    setAttribute(Qt::WA_TranslucentBackground); // 透明背景
    setMouseTracking(true);                     // 鼠标跟踪
    m_pen.setColor(Qt::black);                  // 画笔初始颜色
    m_pen.setWidth(2);                          // 画笔初始宽度
    singlelineReset();
}

// 设置线段颜色
void SingletLine::setLineColor(const QColor& color)
{
    m_pen.setColor(color);
    update();
}

// 设置固定长度
void SingletLine::setFixedLength(int length)
{
    if (length > 0 && length != m_fixedLength) {
        m_fixedLength = length;
        QVector2D dir(m_labelEnd - m_labelStart);
        if (dir.lengthSquared() > 1e-6) {
            dir.normalize();
            m_labelStart = m_labelCenter - (dir * (m_fixedLength / 2.0)).toPointF();
            m_labelEnd = m_labelCenter + (dir * (m_fixedLength / 2.0)).toPointF();
        }
        m_labelStart = constrainPointToLabel(m_labelStart);
        m_labelEnd = constrainPointToLabel(m_labelEnd);
        maintainFixedLength();
        update();
    }
}

// 获取固定长度
int SingletLine::getFixedLength() const
{
    return m_fixedLength;
}


void SingletLine::setEditableTrue()
{
    m_editable = true;
    update(); 
}

void SingletLine::setEditableFalse()
{
    m_editable = false;
    update(); 
}

// 获取当前是否可编辑状态
bool SingletLine::isEditable() const
{
    return m_editable;
}

// 新增：获取旋转角度差值（度）
qreal SingletLine::getRotateAngleDelta() const
{
    return m_rotateTotalDelta;
}

// 新增：获取旋转方向
QString SingletLine::getRotateDirection() const
{
    const qreal epsilon = 1e-6; // 浮点误差阈值
    if (qAbs(m_rotateTotalDelta) < epsilon) {
        return "无旋转";
    }
    else if (m_rotateTotalDelta > 0) {
        return "顺时针";
    }
    else {
        return "逆时针";
    }
}

// 新增：获取中心偏移量（Label坐标系，带正负）
QPointF SingletLine::getCenterOffset() const
{
    return m_centerTotalOffset;
}

// 绘制事件
void SingletLine::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing); // 抗锯齿

	// 坐标转换逻辑 转换到窗口坐标系
    QPoint widgetStart, widgetEnd, widgetCenter;
    convertLabelToWidgetCoords(widgetStart, widgetEnd, widgetCenter);

    // 如果不可编辑，可以改变外观表示状态
    //setupPainterPen(painter);
    painter.setPen(m_pen);

    // 绘制线段，绘制控制点
    painter.drawLine(widgetStart, widgetEnd);   
    drawHandles(painter, widgetStart, widgetEnd, widgetCenter);
}

// 鼠标按下事件（记录操作初始状态）
void SingletLine::mousePressEvent(QMouseEvent* event)
{
    // 如果不可编辑，忽略事件，让事件传递给父控件
    if (!m_editable) {
        //event->ignore();  // 添加这一行
        return;
    }

    if (event->button() != Qt::LeftButton || !m_parentLabel) return;

    QPointF labelMousePos = mapToLabel(QPointF(event->pos()));
    m_lastMousePos = QPointF(event->pos());

    // 统一检测「起点/终点」：点击任意端点均进入旋转模式
    QRectF startRect(m_labelStart.x() - m_handleSize, m_labelStart.y() - m_handleSize,
        m_handleSize * 2, m_handleSize * 2);
    QRectF endRect(m_labelEnd.x() - m_handleSize, m_labelEnd.y() - m_handleSize,
        m_handleSize * 2, m_handleSize * 2);

    // 点击起点：初始角度用「起点相对中心角度」
    if (startRect.contains(labelMousePos)) {
        m_editMode = Mode_Rotate;
        m_initialRotateAngle = calculateAngleBetweenPoints(m_labelCenter, m_labelStart);
        m_rotateStartAngle = calculateAngleBetweenPoints(m_labelCenter, m_labelStart); // 差值基准：始终是起点角度
        m_rotateTotalDelta = 0.0; // 重置差值
        return;
    }
    // 点击终点：初始角度用「终点相对中心角度」（但差值基准仍为起点角度）
    else if (endRect.contains(labelMousePos)) {
        m_editMode = Mode_Rotate;
        m_initialRotateAngle = calculateAngleBetweenPoints(m_labelCenter, m_labelEnd);
        m_rotateStartAngle = calculateAngleBetweenPoints(m_labelCenter, m_labelStart); // 差值基准不变
        m_rotateTotalDelta = 0.0; // 重置差值
        return;
    }

    // 检测整体拖动模式
    double distanceToLine = distanceFromPointToLine(labelMousePos, m_labelStart, m_labelEnd);
    if (distanceToLine < 5) {
        m_editMode = Mode_DragWhole;
        m_dragStartCenter = m_labelCenter;         // 记录拖动开始时的中心位置
        m_centerTotalOffset = QPointF(0, 0);       // 重置偏移量
        return;
    }

    // 无操作模式
    m_editMode = Mode_None;
}

// 鼠标释放事件（计算操作最终差值）
void SingletLine::mouseReleaseEvent(QMouseEvent* event)
{
    // 如果不可编辑，直接返回
    if (!m_editable) return;

    Q_UNUSED(event);

    // 根据当前模式计算最终差值
    switch (m_editMode) {
        // 统一旋转模式：计算总角度差
    case Mode_Rotate: {
        // 最终角度：仍以「起点相对中心的角度」为准（确保差值统一）
        qreal rotateEndAngle = calculateAngleBetweenPoints(m_labelCenter, m_labelStart);
        qreal rotateAngle = calculateAngleBetweenPoints(m_labelCenter, m_labelEnd);
        m_rotateTotalDelta = rotateEndAngle - m_rotateStartAngle;
        qDebug() << "起始角度:" << m_rotateStartAngle;
        qDebug() << "结束角度:" << rotateEndAngle;

        //qDebug() << "旋转总角度差值（原始）:" << m_rotateTotalDelta;

        // 优化：将差值调整到 [-180°, 180°]（避免360°循环导致的异常值）
        while (m_rotateTotalDelta > 180.0) m_rotateTotalDelta -= 360.0;
        while (m_rotateTotalDelta < -180.0) m_rotateTotalDelta += 360.0;
        emit convert_m_dragAngle(rotateAngle);
        qDebug() << "旋转总角度差值（调整后）:" << m_rotateTotalDelta;
        break;
    }

                    // 拖动模式：计算总偏移量
    case Mode_DragWhole: {
        m_centerTotalOffset = m_labelCenter - m_dragStartCenter; // 偏移量=结束位置-开始位置
        QPointF centerTotalOffset = m_labelCenter- m_parentLabel->rect().center(); //偏移量 = 结束位置 - 控件中心位置
        m_singletLine_dragPositionDelta_convert(centerTotalOffset);
        emit convert_m_dragPosnDelta(convert_m_dragPositionDelta.x(), convert_m_dragPositionDelta.y());
        qDebug() << "m_centerTotalOffset:" << m_centerTotalOffset;
        qDebug() << "convert_m_dragPositionDelta:" << convert_m_dragPositionDelta.x()<< convert_m_dragPositionDelta.y();
        break;
    }

                       // 无操作：重置差值
    default:
        m_rotateTotalDelta = 0.0;
        m_centerTotalOffset = QPointF(0, 0);
        break;
    }

    m_editMode = Mode_None;
}

// 鼠标移动事件（实时更新线段状态）
void SingletLine::mouseMoveEvent(QMouseEvent* event)
{
    // 如果不可编辑，直接返回
    if (!m_editable) return;

    // 如果不可编辑，忽略事件，让事件传递给父控件
    if (!m_editable) {
        //event->ignore();  // 添加这一行
        return;
    }

    QPointF labelMousePos = mapToLabel(QPointF(event->pos()));
    QPointF labelLastMousePos = mapToLabel(m_lastMousePos);
    m_lastMousePos = QPointF(event->pos());

    switch (m_editMode) {
        // 1. 整体拖动
    case Mode_DragWhole: {
        QPointF delta = labelMousePos - labelLastMousePos;
        // 同步移动起点、终点、中心
        m_labelStart += delta;
        m_labelEnd += delta;
        m_labelCenter += delta;
        // 约束在Label内
        m_labelStart = constrainPointToLabel(m_labelStart);
        m_labelEnd = constrainPointToLabel(m_labelEnd);
        m_labelCenter = constrainPointToLabel(m_labelCenter);
        // 保持长度
        maintainFixedLength();
        break;
    }

        // 2. 统一旋转模式（合并原起点/终点旋转逻辑）
    case Mode_Rotate: {
        // 计算当前鼠标位置相对中心的角度
        qreal currentAngle = calculateAngleBetweenPoints(m_labelCenter, labelMousePos);
        // 计算角度变化量（当前角度 - 初始角度）
        qreal angleDelta = currentAngle - m_initialRotateAngle;

        // 统一旋转起点和终点（顺序不影响，绕同一中心转同一角度）
        m_labelStart = rotatePointAroundCenter(m_labelStart, m_labelCenter, angleDelta);
        m_labelEnd = rotatePointAroundCenter(m_labelEnd, m_labelCenter, angleDelta);

        // 约束位置 + 保持固定长度
        m_labelStart = constrainPointToLabel(m_labelStart);
        m_labelEnd = constrainPointToLabel(m_labelEnd);
        maintainFixedLength();

        // 更新初始角度（下一次移动基于当前角度）
        m_initialRotateAngle = currentAngle;
        break;
    }

    default:
        break;
    }

    update(); // 触发重绘
}

// 窗口大小变化事件
void SingletLine::resizeEvent(QResizeEvent* event)
{
    if (m_parentLabel) {
        resize(m_parentLabel->size());
        // 约束点位置
        m_labelStart = constrainPointToLabel(m_labelStart);
        m_labelEnd = constrainPointToLabel(m_labelEnd);
        m_labelCenter = constrainPointToLabel(m_labelCenter);
        maintainFixedLength();
    }
    QWidget::resizeEvent(event);
}

void SingletLine::mouseDoubleClickEvent(QMouseEvent* event)
{
    // 如果不可编辑，忽略事件，让事件传递给父控件 label_base_enface
    if (!m_editable) {
        event->ignore();  // 关键：忽略事件，让事件传递给父控件
        return;
    }

    // 可编辑时，检查是否点击在线段附近
    if (!m_parentLabel) {
        QWidget::mouseDoubleClickEvent(event);
        return;
    }

    QPointF labelMousePos = mapToLabel(QPointF(event->pos()));

    // 检查是否点击在控制点附近
    QRectF startRect(m_labelStart.x() - m_handleSize, m_labelStart.y() - m_handleSize,
        m_handleSize * 2, m_handleSize * 2);
    QRectF endRect(m_labelEnd.x() - m_handleSize, m_labelEnd.y() - m_handleSize,
        m_handleSize * 2, m_handleSize * 2);
    QRectF centerRect(m_labelCenter.x() - m_handleSize, m_labelCenter.y() - m_handleSize,
        m_handleSize * 2, m_handleSize * 2);

    // 检查是否点击在线段附近（5像素范围内）
    double distanceToLine = distanceFromPointToLine(labelMousePos, m_labelStart, m_labelEnd);

    // 如果点击不在线段附近，忽略事件，让事件传递给父控件
    if (!startRect.contains(labelMousePos) &&
        !endRect.contains(labelMousePos) &&
        !centerRect.contains(labelMousePos) &&
        distanceToLine >= 5) {
        event->ignore();  // 忽略事件，让事件传递给父控件
        return;
    }
}

// 辅助：窗口坐标 → Label坐标
QPointF SingletLine::mapToLabel(const QPointF& widgetPos) const
{
    return m_parentLabel ? m_parentLabel->mapFromGlobal(mapToGlobal(widgetPos.toPoint())) : widgetPos;
}

// 辅助：Label坐标 → 窗口坐标
QPointF SingletLine::mapFromLabel(const QPointF& labelPos) const
{
    return m_parentLabel ? mapFromGlobal(m_parentLabel->mapToGlobal(labelPos.toPoint())) : labelPos;
}

// 辅助：检查点是否在Label内（留1像素边距）
bool SingletLine::isPointInsideLabel(const QPointF& labelPos) const
{
    if (!m_parentLabel) return false;
    QRectF labelRect = m_parentLabel->rect();
    labelRect.adjust(1, 1, -1, -1);
    return labelRect.contains(labelPos);
}

// 辅助：限制点在Label内
QPointF SingletLine::constrainPointToLabel(const QPointF& labelPos) const
{
    if (!m_parentLabel) return labelPos;
    QRectF labelRect = m_parentLabel->rect();
    return QPointF(
        qBound(labelRect.left() + 1.0, labelPos.x(), labelRect.right() - 1.0),
        qBound(labelRect.top() + 1.0, labelPos.y(), labelRect.bottom() - 1.0)
    );
}

// 辅助：计算点到线段的最短距离
double SingletLine::distanceFromPointToLine(const QPointF& point, const QPointF& lineStart, const QPointF& lineEnd) const
{
    QVector2D lineVec(lineEnd - lineStart);
    QVector2D pointVec(point - lineStart);
    float lineLenSquared = lineVec.lengthSquared();

    if (lineLenSquared < 1e-6) { // 线段长度接近0（视为点）
        return pointVec.length();
    }

    // 计算点在直线上的投影比例
    float t = QVector2D::dotProduct(pointVec, lineVec) / lineLenSquared;
    t = qBound(0.0f, t, 1.0f); // 限制在[0,1]（投影在线段内）

    // 投影点坐标
    QVector2D projection = QVector2D(lineStart) + t * lineVec;
    return (QVector2D(point) - projection).length();
}

// 辅助：保持线段固定长度
void SingletLine::maintainFixedLength()
{
    QVector2D dir(m_labelEnd - m_labelStart);
    float currentLen = dir.length();

    if (currentLen < 1e-6) { // 长度接近0（重置为水平方向）
        m_labelStart = QPointF(m_labelCenter.x() - m_fixedLength / 2.0, m_labelCenter.y());
        m_labelEnd = QPointF(m_labelCenter.x() + m_fixedLength / 2.0, m_labelCenter.y());
        return;
    }

    // 缩放至固定长度
    float scale = m_fixedLength / currentLen;
    QPointF newEnd = m_labelStart + (dir * scale).toPointF();

    // 若新终点超出Label，调整起点
    if (isPointInsideLabel(newEnd)) {
        m_labelEnd = newEnd;
    }
    else {
        QVector2D reverseDir(m_labelStart - m_labelEnd);
        float reverseScale = m_fixedLength / reverseDir.length();
        m_labelStart = m_labelEnd + (reverseDir * reverseScale).toPointF();
        m_labelStart = constrainPointToLabel(m_labelStart);
    }

    // 重新计算中心（确保是起点和终点的中点）
    m_labelCenter = QPointF(
        (m_labelStart.x() + m_labelEnd.x()) / 2.0,
        (m_labelStart.y() + m_labelEnd.y()) / 2.0
    );
}

// 辅助：绕中心旋转点（角度单位：度）
QPointF SingletLine::rotatePointAroundCenter(const QPointF& point, const QPointF& center, qreal angleDeg)
{
    qreal angleRad = qDegreesToRadians(angleDeg); // 角度转弧度
    qreal dx = point.x() - center.x();
    qreal dy = point.y() - center.y();

    // 旋转公式：x' = (x-cx)cosθ - (y-cy)sinθ + cx; y' = (x-cx)sinθ + (y-cy)cosθ + cy
    qreal newX = dx * cos(angleRad) - dy * sin(angleRad) + center.x();
    qreal newY = dx * sin(angleRad) + dy * cos(angleRad) + center.y();

    return QPointF(newX, newY);
}

// 辅助：计算目标点相对于中心点的角度（0度沿x轴正方向，顺时针为正）
qreal SingletLine::calculateAngleBetweenPoints(const QPointF& center, const QPointF& target) const
{
    qreal dx = target.x() - center.x();
    qreal dy = target.y() - center.y();

    if (qAbs(dx) < 1e-6 && qAbs(dy) < 1e-6) { // 目标点与中心点重合
        return 0.0;
    }

    // atan2返回[-π, π]，转换为[0, 360)度
    qreal angle = qAtan2(dy, dx) * 180.0 / M_PI;
    return angle < 0 ? angle + 360.0 : angle;
}

void SingletLine::convertLabelToWidgetCoords(QPoint& start, QPoint& end, QPoint& center)
{
    QPointF sf = mapFromLabel(m_labelStart);
    QPointF ef = mapFromLabel(m_labelEnd);
    QPointF cf = mapFromLabel(m_labelCenter);
    start = QPoint(qRound(sf.x()), qRound(sf.y()));
    end = QPoint(qRound(ef.x()), qRound(ef.y()));
    center = QPoint(qRound(cf.x()), qRound(cf.y()));
}

void SingletLine::setupPainterPen(QPainter& painter)
{
    if (!m_editable) {
        QPen tempPen = m_pen;
        tempPen.setColor(Qt::blue);
        painter.setPen(tempPen);
		qDebug() << "不可编辑状态，使用红色画笔";
    }
    else {
        painter.setPen(m_pen);
        qDebug() << "可编辑状态，使用黑色画笔";
    }
}

void SingletLine::drawHandles(QPainter& painter, const QPoint& widgetStart, const QPoint& widgetEnd, const QPoint& widgetCenter)
{
	//绘制端点（红色：起点，蓝色：终点）
    painter.setBrush(Qt::red);
    painter.drawEllipse(widgetStart, m_handleSize, m_handleSize);
    painter.setBrush(Qt::blue);
    painter.drawEllipse(widgetEnd, m_handleSize, m_handleSize);

    //绘制旋转中心（绿色）
    painter.setBrush(Qt::green);
    painter.drawEllipse(widgetCenter, m_handleSize, m_handleSize);
}




void SingletLine::singlelineReset()
{
    // 若父容器为空，无需执行后续初始化
    if (!m_parentLabel) return;

    // 1. 父容器关联与配置（确保控件与父Label的状态同步）
    setParent(m_parentLabel); // 确保父对象正确
    m_parentLabel->setAttribute(Qt::WA_TransparentForMouseEvents, false); // 父容器不透明鼠标事件
    setAttribute(Qt::WA_TransparentForMouseEvents, false); // 自身不透明鼠标事件
    resize(m_parentLabel->size()); // 大小与父Label一致

    // 2. 线段核心位置初始化（Label中心，水平方向）
    QPointF labelCenter = m_parentLabel->rect().center();
    m_labelStart = QPointF(labelCenter.x() - m_fixedLength / 2.0, labelCenter.y());
    m_labelEnd = QPointF(labelCenter.x() + m_fixedLength / 2.0, labelCenter.y());
    m_labelCenter = labelCenter;

    // 3. 位置约束与长度校准
    m_labelStart = constrainPointToLabel(m_labelStart);
    m_labelEnd = constrainPointToLabel(m_labelEnd);
    maintainFixedLength();

    // 4. 重置操作状态变量（清空历史旋转/拖动记录）
    m_editMode = Mode_None;
    m_rotateTotalDelta = 0.0;
    m_centerTotalOffset = QPointF(0, 0);
    m_initialRotateAngle = 0.0;
    m_rotateStartAngle = 0.0;
    m_dragStartCenter = QPointF(0, 0);

    // 触发重绘，更新显示
    update();
}

void SingletLine::m_singletLine_dragPositionDelta_convert(QPointF Pos)
{
    convert_m_dragPositionDelta.setX(Pos.x() / 15.686);
    convert_m_dragPositionDelta.setY(Pos.y() / 16.3);
}

//void SingletLine::setLineLength(int length)
//{
//    m_fixedLength = qMax(50, length);
//}
