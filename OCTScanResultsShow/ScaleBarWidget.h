#pragma once

#ifndef __SCALEBARWIDGET_H__
#define __SCALEBARWIDGET_H__

#include <QWidget>
#include "../DBControl/ExamItemManager.h"

class ScaleBarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ScaleBarWidget(QWidget* parent = nullptr);
    ~ScaleBarWidget();

    // 更新比例尺（根据垂直方向的缩放比例）
    // verticalScaleRatio: 垂直方向的缩放比例（显示高度 / 原始像素高度）
    void updateScaleBar(double verticalScaleRatio, double horizontalScaleRatio);

    void setImagePositon(int imagebottomLeftX, int imagebottomLeftY);

    // 显示/隐藏比例尺
    void setVisible(bool visible);

    void getRecord(ExamRecord& record);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void drawScaleBar(QPainter& painter);

private:
    double m_verticalScaleRatio;                        // 垂直方向的缩放比例
    double m_horizontalScaleRatio;                      // 水平方向的缩放比例
    bool m_isVisible;                                   // 是否可见
    int m_imagebottomLeftX;                             // 图像左下角x坐标
    int m_imagebottomLeftY;                             // 图像左下角y坐标

    ExamRecord m_Record;

    // 常量定义
    static constexpr double PIXEL_TO_MM = 4.00;         // 1px = 0.00375mm
    static constexpr double SCALE_LENGTH_UM = 200.0;    // 200μm
    static constexpr int LINE_WIDTH = 2;                // 线宽2px
    static constexpr int TEXT_OFFSET = 5;               // 文字距离水平线的距离
    static constexpr int MARGIN = 10;                   // 比例尺距离图像边缘10px
};

#endif // __SCALEBARWIDGET_H__