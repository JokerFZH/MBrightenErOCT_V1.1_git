#include "ReportDetailBase.h"

ReportDetailBase::ReportDetailBase(QWidget *parent)
    : QWidget(parent)
{}

ReportDetailBase::~ReportDetailBase()
{}


QPointF calculateEndPoint(const QPointF& start, qreal angle, qreal length)
{
    // 将角度转换为弧度
    qreal radians = angle * M_PI / 180.0;

    // 计算偏移量
    qreal dx = length * cos(radians);
    qreal dy = length * sin(radians);

    return QPointF(start.x() + dx, start.y() + dy);
}

QPolygonF createArrowHead(const QPointF& start, const QPointF& end, qreal headSize)
{
    QPolygonF headPolygon;

    // 计算箭头方向的角度
    qreal dx = end.x() - start.x();
    qreal dy = end.y() - start.y();
    qreal angle = atan2(dy, dx);

    // 箭头头部角度（30度）
    qreal arrowAngle = 30.0 * M_PI / 180.0;

    // 计算箭头头部的两个点
    qreal x1 = end.x() - headSize * cos(angle - arrowAngle);
    qreal y1 = end.y() - headSize * sin(angle - arrowAngle);

    qreal x2 = end.x() - headSize * cos(angle + arrowAngle);
    qreal y2 = end.y() - headSize * sin(angle + arrowAngle);

    headPolygon << QPointF(x1, y1) << QPointF(x2, y2);
    return headPolygon;
}


// 工具函数
QPointF calculatePointAtAngle(const QPointF& center,
    qreal angle,
    qreal distance)
{
    // 将角度转换为弧度
    qreal radians = angle * M_PI / 180.0;

    // 计算偏移量
    qreal dx = distance * cos(radians);
    qreal dy = distance * sin(radians);

    return QPointF(center.x() + dx, center.y() + dy);
}


// 箭头绘制函数
QGraphicsPathItem* ReportDetailBase::createArrowItem(
    const QPointF& centerPoint,
    qreal angle,
    qreal length,
    qreal headSize,
    const QPen& pen)
{
    // 创建QPainterPath
    QPainterPath path;


    // 计算起点和终点（以中心点为对称点）
    QPointF startPoint = calculatePointAtAngle(centerPoint,
        angle + 180,  // 相反方向
        length);
    QPointF endPoint = calculatePointAtAngle(centerPoint,
        angle,
        length);

    // 绘制直线
    path.moveTo(startPoint);
    path.lineTo(endPoint);

    // 绘制箭头头部
    QPolygonF arrowHead = createArrowHead(startPoint, endPoint, headSize);

    // 创建闭合的箭头头部三角形
    QPainterPath headPath;
    headPath.moveTo(endPoint);
    headPath.lineTo(arrowHead[0]);
    headPath.lineTo(arrowHead[1]);
    headPath.closeSubpath();
    // 合并路径
    path.addPath(headPath);

    // 创建图形项
    QGraphicsPathItem* arrowItem = new QGraphicsPathItem(path);
    arrowItem->setPen(pen);
    arrowItem->setBrush(QBrush(pen.color()));
    arrowItem->setZValue(1);  // 确保箭头在图片上方

    return arrowItem;
}
