#pragma once

#ifndef  __SCANLINEWIDGET_H__
#define __SCANLINEWIDGET_H__

#include <QWidget>
#include <QEvent>
class ScanLineWidget : public QWidget
{
	Q_OBJECT

public:
    explicit ScanLineWidget(QWidget* parent = nullptr);
    ~ScanLineWidget();

    // 设置横线Y坐标（范围1-775）
    void setLineY(int y);

    void setOffset(int x, int y);
    void setAngle(float angle);

    // 获取当前Y坐标
    int getLineY() const { return m_lineY; }

    // 显示/隐藏横线
    void setLineVisible(bool visible);

    // 设置横线Y坐标范围
    void setYRanage(int minY, int maxY);

    // 获取Y坐标范围
    int getMinY() const { return m_minY; }
    int getMaxY() const { return m_maxY; }

    // 设置横线X坐标范围
    void setXRange(int minX, int maxX);

    // 获取Y坐标范围
    int getMinX() const { return m_minX; }
    int getMaxX() const { return m_maxX; }

    // 设置线条颜色
    void setLineColor(const QColor& color);
    void setLineColor(int r, int g, int b, int alpha = 255);


protected:
    void paintEvent(QPaintEvent* event) override;

private:
    // 检查点击是否在热区内
    bool isInHotZone(const QPoint& pos) const;

    void rotatePoint(float& x, float& y, float deg, float cx, float cy);
    // 绘制横线和箭头
    void drawLine(QPainter& painter);
    void drawArrows(QPainter& painter, float x, float y, float cx, float cy);

private slots:

private:
    int m_lineY;                                                // 横线顶边Y坐标（1-775）
    int m_offsetX;
    int m_offsetY;
    bool m_isVisible;                                           // 是否可见
    float m_cx;
    float m_cy;

    int m_minY;                                                 // Y坐标最小值
    int m_maxY;                                                 // Y坐标最大值

    int m_minX;                                                 // 横线最小X坐标
    int m_maxX;                                                 // 横线最大X坐标
    float m_angle;
    QColor m_lineColor;                                         // 线条颜色变量
};

#endif // __DRAGGABLELINEWIDGET_H__