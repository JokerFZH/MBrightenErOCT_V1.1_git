#pragma once

#ifndef  __DRAGGABLELINEWIDGET_H__
#define __DRAGGABLELINEWIDGET_H__

#include <QWidget>
#include <QTimer>
#include <QEvent>

class DraggableLineWidget : public QWidget
{
    Q_OBJECT

public:
    // 箭头方向枚举
    enum ArrowDirection {
        NoArrow = 0,
        ArrowLeft = 1,
        ArrowRight = 2,
        ArrowBoth = 3
    };

    explicit DraggableLineWidget(QWidget* parent = nullptr);
    ~DraggableLineWidget();

    // 设置横线Y坐标（范围1-775）
    void setLineY(int y);

    void setOffset(int x, int y);

    // 获取当前Y坐标
    int getLineY() const { return m_lineY; }

    // 启用/禁用拖动
    void setDragEnabled(bool enabled);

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

    void setLineStyle(Qt::PenStyle style);
    void setArrowVisible(bool visible);
    void setArrowDirection(ArrowDirection dir);
    bool getVisible() { return m_isVisible; };
	void setHighlightOnHover(bool enabled);
	bool getHighlightOnHover() const;

signals:
    // 横线Y坐标改变时发射（带防抖）
    void lineYChanged(int y);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    // 检查点击是否在热区内
    bool isInHotZone(const QPoint& pos) const;

    // 更新Y坐标（带边界检查）
    void updateLineY(int newY);

    // 绘制横线和箭头
    void drawLine(QPainter& painter);
    void drawArrows(QPainter& painter);

private slots:
    void onDebounceTimeout();

private:
    int m_lineY;                                                // 横线顶边Y坐标（1-775）
    int m_offsetX;
    int m_offsetY;
    bool m_isDragging;                                          // 是否正在拖动
    bool m_isHovered;                                           // 是否悬停
    bool m_dragEnabled;                                         // 是否允许拖动
    bool m_isVisible;                                           // 是否可见

    QTimer* m_debounceTimer;                                    // 防抖定时器
    int m_pendingY;                                             // 待发射的Y值
    bool m_hasPendingSignal;                                    // 是否有待发射的信号

    static constexpr int HOT_ZONE_EXPAND = 5;                   // 热区上下扩展像素

    int m_minY;                                                 // Y坐标最小值
    int m_maxY;                                                 // Y坐标最大值

    int m_minX;                                                 // 横线最小X坐标
    int m_maxX;                                                 // 横线最大X坐标

    QColor m_lineColor;                                         // 线条颜色变量

    Qt::PenStyle m_lineStyle;                                   // 线型，默认实线
    ArrowDirection m_arrowDirection;                            // 箭头方向，默认右箭头
    bool m_highlightOnHover;
};

#endif // __DRAGGABLELINEWIDGET_H__