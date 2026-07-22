#pragma once

#include <QLabel.h>
#include <qevent.h>
#include <QPainter.h>
#include <QPair>
#include <QReadWriteLock>
#include "opencv.hpp"

class QImageLable : public QLabel
{
    Q_OBJECT
private:
    QPixmap originalPixmap;                         // 存储原始图片的QPixmap对象
    QPixmap showPixmap;                             // 显示的QPixmap对象
    // QPixmap dialogmap;
    double m_scaleY;                                 //y缩放倍数；
    double m_scaleValue;                            // 图片缩放倍数
    QPoint m_drawPoint;                             // 绘图起点
    QPoint m_mousePoint;                            // 鼠标当前位置点
    QPoint m_lastDrawPoint;                         // 上次绘制起点，用于拖动时计算偏移
    bool m_isMousePress;                            // 鼠标是否按下

    bool m_showTriangle = false;   // 是否显示三角形
    int m_triangle1ImageY; // 第一个三角形在实际图像中的Y坐标
    int m_triangle2ImageY; // 第二个三角形在实际图像中的Y坐标
    enum DragMode { NoDrag, DragLine, DragTriangle1, DragTriangle2 } m_dragMode; // 拖动模式
    QPoint m_mousePressPos;      // 鼠标按下时的位置
    int m_initialTriangle1Y;     // 拖动起点：第一个三角形的Y坐标
    int m_initialTriangle2Y;     // 拖动起点：第二个三角形的Y坐标
    int m_triangleSize;          // 三角形大小（边长）
    int m_arrowLineLength;       // 箭头线段长度
    bool m_isNearShape;          // 新增：是否靠近线段或三角形

    QPoint mapToPixmap(const QPoint& point) const {
        QPixmap pixmap = this->pixmap();
        if (pixmap.isNull()) return QPoint();

        QSize scaledSize = pixmap.size() * m_scaleValue;
        QRect pixmapRect(m_drawPoint, scaledSize);

        return pixmapRect.contains(point) ? point - m_drawPoint : QPoint();
    }



protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;   // 鼠标按下
    void mouseMoveEvent(QMouseEvent* event) override;    // 鼠标移动
    void mouseReleaseEvent(QMouseEvent* event) override; // 鼠标释放

    void resizeEvent(QResizeEvent* event) override {
        if (event->oldSize().width() == event->size().width()
            && event->oldSize().height() == event->size().height())
        {
            return;
        }
        // 获取QLabel的新尺寸
        QSize newSize = event->size();

        // 根据新尺寸重新计算缩放比例，并调整图片大小
        QPixmap scaledPixmap = originalPixmap.scaled(newSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

        // 将调整大小后的图片设置到QLabel上
        setPixmap(scaledPixmap);

        // 调用基类的resizeEvent函数，以确保其他可能的处理也被执行
        QLabel::resizeEvent(event);
    }

public:
    QImageLable(QWidget* parent);
    ~QImageLable();

    void SetBackColor()
    {
        setStyleSheet("background-color: #1f1f1f;");
    }

    void SetData(cv::Mat data);
    void SetDataWithDialog(cv::Mat data);
    void setShowTriangle(bool show);

    static int  g_indexImage;
    bool is_change_reference();
    QPair<double, double> getTriangleImageYValues() const;//获取映射后的像素

    struct  drawTextDef
    {
        QString str;//内容
        QPoint  pos= QPoint(50,50);//位置
        QColor  color = QColor(255, 255, 0);
    };
    void SetDrawText(int key, drawTextDef& info);
    void delDrawText(int key);
private:
    mutable QReadWriteLock m_lockDrawText;  // 关键：读写锁
    QMap<int, drawTextDef> m_drawTextMap;
};