#pragma once

#ifndef __DRAWRECTWIDGET_H__
#define __DRAWRECTWIDGET_H__

#include <QWidget>
#include <QColor>

class DrawRectWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DrawRectWidget(QWidget* parent = nullptr);
    ~DrawRectWidget();

    // 设置矩形区域（基于父控件的坐标）
    void setRect(int x, int y, int width, int height);
    void setRect(const QRect& rect);

    // 设置矩形颜色
    void setRectColor(const QColor& color);
    void setRectColor(int r, int g, int b, int alpha = 255);

    // 设置边框宽度
    void setBorderWidth(int width);

    // 显示/隐藏矩形
    void setRectVisible(bool visible);

    // 清除矩形
    void clearRect();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QRect m_rect;           // 矩形区域
    QColor m_rectColor;     // 矩形颜色
    int m_borderWidth;      // 边框宽度
    bool m_isVisible;       // 是否可见
};

#endif // __DRAWRECTWIDGET_H__