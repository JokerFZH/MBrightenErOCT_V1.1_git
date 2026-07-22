#include "QImageLable.h"
#include "OCTImageDialog.h"
#include "../Common/Pubh/CfgPara.h"

int  QImageLable::g_indexImage = -1;

QImageLable::QImageLable(QWidget* parent)
    : QLabel(parent)
{
    m_scaleValue = 1.0;
    // 设置QLabel的鼠标跟踪，以便在没有按下鼠标时也能获取鼠标位置
    setMouseTracking(true);
    setAlignment(Qt::AlignCenter);

    m_showTriangle = false;
    m_triangle1ImageY = 0;
    m_triangle2ImageY = 0;
    m_dragMode = NoDrag;

    m_triangleSize = 8;      // 三角形默认大小）
    // 箭头线段
    m_arrowLineLength = 40;
    m_isNearShape = false;
}

QImageLable::~QImageLable()
{
}

void QImageLable::SetData(cv::Mat mat)
{
    // 检查Mat对象是否为空或是否只有一个通道（灰度图像）
    if (mat.empty()) return;
    if (mat.channels() == 3) {
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        image.rgbSwapped();
        originalPixmap = QPixmap::fromImage(image);
    }
    else {
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        originalPixmap = QPixmap::fromImage(image);
    }
    showPixmap = originalPixmap.scaled(this->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    this->setPixmap(showPixmap);
}

void QImageLable::SetDataWithDialog(cv::Mat mat)
{
    // 检查Mat对象是否为空或是否只有一个通道（灰度图像）
    if (mat.empty()) return;
    if (mat.channels() == 3) {
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        image.rgbSwapped();
        originalPixmap = QPixmap::fromImage(image);
    }
    else {
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        originalPixmap = QPixmap::fromImage(image);
    }
    showPixmap = originalPixmap.scaled(this->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    this->setPixmap(showPixmap);
}

void QImageLable::setShowTriangle(bool show)
{
    if (m_showTriangle != show)
    {
        m_showTriangle = show;
        // 隐藏时恢复默认鼠标样式
        if (!show) {
            m_isNearShape = false;
            unsetCursor();
        }
        update();
    }
}

bool QImageLable::is_change_reference()
{
    return m_isNearShape;
}


void QImageLable::SetDrawText(int key, drawTextDef& info)
{
    QWriteLocker locker(&m_lockDrawText);
    m_drawTextMap[key] = info;
}
void QImageLable::delDrawText(int key) 
{
    QWriteLocker locker(&m_lockDrawText);
    m_drawTextMap.remove(key); 
};


void QImageLable::paintEvent(QPaintEvent* event) {
    QLabel::paintEvent(event);

    if (m_showTriangle) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QPixmap currentPixmap = this->pixmap();
        if (currentPixmap.isNull()) return;

        CfgPara* cfg = CfgPara::GetInstance();
        if (!cfg) return;

        int startPixel = cfg->startPixel;
        int endPixel = cfg->endPixel;
        int imageActualHeight = endPixel - startPixel + 1;
        if (imageActualHeight <= 0) return;

        // 初始化三角形位置（首次绘制时）
        if (m_triangle1ImageY == 0 && m_triangle2ImageY == 0) {
            m_triangle1ImageY = qBound(0, imageActualHeight - 700, imageActualHeight); // 下
            m_triangle2ImageY = qBound(0, imageActualHeight - 100, imageActualHeight); // 上
        }

        // 检查三角形位置有效性
        if (m_triangle1ImageY < 0 || m_triangle1ImageY > imageActualHeight ||
            m_triangle2ImageY < 0 || m_triangle2ImageY > imageActualHeight) {
            return;
        }

        // 计算图像显示位置和缩放比例
        QSize pixmapSize = currentPixmap.size();
        int imageDisplayX = (width() - pixmapSize.width()) / 2;
        int imageDisplayY = (height() - pixmapSize.height()) / 2;
        m_scaleY = static_cast<double>(pixmapSize.height()) / imageActualHeight;

        // 计算两个横线的显示Y坐标
        int triangle1DisplayY = imageDisplayY + static_cast<int>(m_triangle1ImageY * m_scaleY);
        int triangle2DisplayY = imageDisplayY + static_cast<int>(m_triangle2ImageY * m_scaleY);

        // 颜色/样式（统一改为 #717171）
        QBrush triangleBrush(QColor(0x71, 0x71, 0x71)); // #717171 灰色
        painter.setBrush(triangleBrush);
        painter.setPen(Qt::NoPen);

        // 新样式：每条横线贯穿整个图像宽度，左右两端都带箭头；连接线在中间
        int leftX  = imageDisplayX;
        int rightX = imageDisplayX + pixmapSize.width();
        int midX   = (leftX + rightX) / 2;

        int y1 = triangle1DisplayY;
        int y2 = triangle2DisplayY;

        QPen hLinePen(QColor(0x71, 0x71, 0x71), 2); // #717171 带透明度

        // --------- 第1条横线（下） ---------
        painter.setBrush(triangleBrush);
        painter.setPen(Qt::NoPen);
        QPolygon leftArrow1;
        leftArrow1 << QPoint(leftX + m_triangleSize, y1 + m_triangleSize / 2)
            << QPoint(leftX + m_triangleSize, y1 - m_triangleSize / 2)
            << QPoint(leftX, y1);
        painter.drawPolygon(leftArrow1);

        QPolygon rightArrow1;
        rightArrow1 << QPoint(rightX - m_triangleSize, y1 + m_triangleSize / 2)
            << QPoint(rightX - m_triangleSize, y1 - m_triangleSize / 2)
            << QPoint(rightX, y1);
        painter.drawPolygon(rightArrow1);

        painter.setPen(hLinePen);
        painter.drawLine(QPoint(leftX + m_triangleSize, y1), QPoint(rightX - m_triangleSize, y1));

        // --------- 第2条横线（上） ---------
        painter.setBrush(triangleBrush);
        painter.setPen(Qt::NoPen);
        QPolygon leftArrow2;
        leftArrow2 << QPoint(leftX + m_triangleSize, y2 + m_triangleSize / 2)
            << QPoint(leftX + m_triangleSize, y2 - m_triangleSize / 2)
            << QPoint(leftX, y2);
        painter.drawPolygon(leftArrow2);

        QPolygon rightArrow2;
        rightArrow2 << QPoint(rightX - m_triangleSize, y2 + m_triangleSize / 2)
            << QPoint(rightX - m_triangleSize, y2 - m_triangleSize / 2)
            << QPoint(rightX, y2);
        painter.drawPolygon(rightArrow2);

        painter.setPen(hLinePen);
        painter.drawLine(QPoint(leftX + m_triangleSize, y2), QPoint(rightX - m_triangleSize, y2));

        // --------- 连接线：两条横线之间的中间竖线（虚线）---------
        QPen dashedPen(QColor(0x71, 0x71, 0x71, 180), 2);
        dashedPen.setStyle(Qt::DashLine);
        painter.setPen(dashedPen);
        painter.drawLine(QPoint(midX, y1), QPoint(midX, y2));
    }
    {
        QPainter painter(this);
        QReadLocker locker(&m_lockDrawText);
        for (const auto& text : m_drawTextMap) {
            painter.setPen(text.color);
            painter.drawText(text.pos, text.str);
        }
    }
}

void QImageLable::mousePressEvent(QMouseEvent* event) {
    if (!m_showTriangle) {
        QLabel::mousePressEvent(event);
        return;
    }

    QPixmap currentPixmap = this->pixmap();
    if (currentPixmap.isNull()) {
        QLabel::mousePressEvent(event);
        return;
    }

    CfgPara* cfg = CfgPara::GetInstance();
    if (!cfg) {
        QLabel::mousePressEvent(event);
        return;
    }

    int startPixel = cfg->startPixel;
    int endPixel = cfg->endPixel;
    int imageActualHeight = endPixel - startPixel + 1;
    if (imageActualHeight <= 0) {
        QLabel::mousePressEvent(event);
        return;
    }

    // 计算当前图像显示参数
    QSize pixmapSize = currentPixmap.size();
    int imageDisplayX = (width() - pixmapSize.width()) / 2;
    int imageDisplayY = (height() - pixmapSize.height()) / 2;
    double m_scaleY = static_cast<double>(pixmapSize.height()) / imageActualHeight;

    int leftX  = imageDisplayX;
    int rightX = imageDisplayX + pixmapSize.width();
    int midX   = (leftX + rightX) / 2;

    int triangle1DisplayY = imageDisplayY + static_cast<int>(m_triangle1ImageY * m_scaleY);
    int triangle2DisplayY = imageDisplayY + static_cast<int>(m_triangle2ImageY * m_scaleY);

    QPoint mousePos = event->pos();

    // 命中优先级：箭头（三角形） > 横线 > 连接线

    // 第1条横线 左端箭头
    QPolygon leftArrow1;
    leftArrow1 << QPoint(leftX + m_triangleSize, triangle1DisplayY + m_triangleSize / 2)
        << QPoint(leftX + m_triangleSize, triangle1DisplayY - m_triangleSize / 2)
        << QPoint(leftX, triangle1DisplayY);
    if (leftArrow1.containsPoint(mousePos, Qt::OddEvenFill)) {
        m_dragMode = DragTriangle1;
        m_mousePressPos = mousePos;
        m_initialTriangle1Y = m_triangle1ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    // 第1条横线 右端箭头
    QPolygon rightArrow1;
    rightArrow1 << QPoint(rightX - m_triangleSize, triangle1DisplayY + m_triangleSize / 2)
        << QPoint(rightX - m_triangleSize, triangle1DisplayY - m_triangleSize / 2)
        << QPoint(rightX, triangle1DisplayY);
    if (rightArrow1.containsPoint(mousePos, Qt::OddEvenFill)) {
        m_dragMode = DragTriangle1;
        m_mousePressPos = mousePos;
        m_initialTriangle1Y = m_triangle1ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    // 公共命中参数
    const int kArrowHitHalfThickness = 6;   // 横线 Y 方向命中厚度
    const int kLineHitHalfThicknessX = 4;   // 连接线 X 方向命中范围
    const int kLineHitHalfThicknessY = 6;   // 连接线 Y 方向命中厚度
    const int kEndpointGapPx = 6;          // 端点缓冲区像素

    // 第1条横线主体
    int h1StartX = leftX + m_triangleSize + kEndpointGapPx;
    int h1EndX   = rightX - m_triangleSize - kEndpointGapPx;
    if (mousePos.x() >= h1StartX && mousePos.x() <= h1EndX &&
        mousePos.y() >= triangle1DisplayY - kArrowHitHalfThickness &&
        mousePos.y() <= triangle1DisplayY + kArrowHitHalfThickness) {
        m_dragMode = DragTriangle1;
        m_mousePressPos = mousePos;
        m_initialTriangle1Y = m_triangle1ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    // 第2条横线 左端箭头
    QPolygon leftArrow2;
    leftArrow2 << QPoint(leftX + m_triangleSize, triangle2DisplayY + m_triangleSize / 2)
        << QPoint(leftX + m_triangleSize, triangle2DisplayY - m_triangleSize / 2)
        << QPoint(leftX, triangle2DisplayY);
    if (leftArrow2.containsPoint(mousePos, Qt::OddEvenFill)) {
        m_dragMode = DragTriangle2;
        m_mousePressPos = mousePos;
        m_initialTriangle2Y = m_triangle2ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    // 第2条横线 右端箭头
    QPolygon rightArrow2;
    rightArrow2 << QPoint(rightX - m_triangleSize, triangle2DisplayY + m_triangleSize / 2)
        << QPoint(rightX - m_triangleSize, triangle2DisplayY - m_triangleSize / 2)
        << QPoint(rightX, triangle2DisplayY);
    if (rightArrow2.containsPoint(mousePos, Qt::OddEvenFill)) {
        m_dragMode = DragTriangle2;
        m_mousePressPos = mousePos;
        m_initialTriangle2Y = m_triangle2ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    // 第2条横线主体
    int h2StartX = leftX + m_triangleSize + kEndpointGapPx;
    int h2EndX   = rightX - m_triangleSize - kEndpointGapPx;
    if (mousePos.x() >= h2StartX && mousePos.x() <= h2EndX &&
        mousePos.y() >= triangle2DisplayY - kArrowHitHalfThickness &&
        mousePos.y() <= triangle2DisplayY + kArrowHitHalfThickness) {
        m_dragMode = DragTriangle2;
        m_mousePressPos = mousePos;
        m_initialTriangle2Y = m_triangle2ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    // 连接线（垂直虚线，位于 midX）
    int minY = qMin(triangle1DisplayY, triangle2DisplayY) + kEndpointGapPx;
    int maxY = qMax(triangle1DisplayY, triangle2DisplayY) - kEndpointGapPx;
    if (mousePos.x() >= midX - kLineHitHalfThicknessX &&
        mousePos.x() <= midX + kLineHitHalfThicknessX &&
        mousePos.y() >= minY && mousePos.y() <= maxY) {
        m_dragMode = DragLine;
        m_mousePressPos = mousePos;
        m_initialTriangle1Y = m_triangle1ImageY;
        m_initialTriangle2Y = m_triangle2ImageY;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    QLabel::mousePressEvent(event);
}

void QImageLable::mouseMoveEvent(QMouseEvent* event) {
    if (m_dragMode == NoDrag) {
        bool isNear = false;

        if (m_showTriangle) {
            QPixmap currentPixmap = this->pixmap();
            if (!currentPixmap.isNull()) {
                CfgPara* cfg = CfgPara::GetInstance();
                if (cfg) {
                    int startPixel = cfg->startPixel;
                    int endPixel = cfg->endPixel;
                    int imageActualHeight = endPixel - startPixel + 1;
                    if (imageActualHeight > 0) {
                        QSize pixmapSize = currentPixmap.size();
                        int imageDisplayX = (width() - pixmapSize.width()) / 2;
                        int imageDisplayY = (height() - pixmapSize.height()) / 2;
                        double m_scaleY = static_cast<double>(pixmapSize.height()) / imageActualHeight;

                        int leftX  = imageDisplayX;
                        int rightX = imageDisplayX + pixmapSize.width();
                        int midX   = (leftX + rightX) / 2;

                        int triangle1DisplayY = imageDisplayY + static_cast<int>(m_triangle1ImageY * m_scaleY);
                        int triangle2DisplayY = imageDisplayY + static_cast<int>(m_triangle2ImageY * m_scaleY);

                        QPoint mousePos = event->pos();

                        const int kArrowHitHalfThickness = 6;
                        const int kLineHitHalfThicknessX = 4;
                        const int kLineHitHalfThicknessY = 6;
                        const int kEndpointGapPx = 6;

                        // 1) 第1条横线左右箭头
                        QPolygon leftArrow1;
                        leftArrow1 << QPoint(leftX + m_triangleSize, triangle1DisplayY + m_triangleSize / 2)
                            << QPoint(leftX + m_triangleSize, triangle1DisplayY - m_triangleSize / 2)
                            << QPoint(leftX, triangle1DisplayY);
                        QRect rectLA1 = leftArrow1.boundingRect();
                        rectLA1.adjust(-5, -5, 5, 5);
                        if (rectLA1.contains(mousePos)) isNear = true;

                        if (!isNear) {
                            QPolygon rightArrow1;
                            rightArrow1 << QPoint(rightX - m_triangleSize, triangle1DisplayY + m_triangleSize / 2)
                                << QPoint(rightX - m_triangleSize, triangle1DisplayY - m_triangleSize / 2)
                                << QPoint(rightX, triangle1DisplayY);
                            QRect rectRA1 = rightArrow1.boundingRect();
                            rectRA1.adjust(-5, -5, 5, 5);
                            if (rectRA1.contains(mousePos)) isNear = true;
                        }

                        // 2) 第1条横线主体
                        if (!isNear) {
                            int h1StartX = leftX + m_triangleSize + kEndpointGapPx;
                            int h1EndX   = rightX - m_triangleSize - kEndpointGapPx;
                            if (mousePos.x() >= h1StartX - 2 && mousePos.x() <= h1EndX + 2 &&
                                mousePos.y() >= triangle1DisplayY - (kArrowHitHalfThickness + 2) &&
                                mousePos.y() <= triangle1DisplayY + (kArrowHitHalfThickness + 2)) {
                                isNear = true;
                            }
                        }

                        // 3) 第2条横线左右箭头
                        if (!isNear) {
                            QPolygon leftArrow2;
                            leftArrow2 << QPoint(leftX + m_triangleSize, triangle2DisplayY + m_triangleSize / 2)
                                << QPoint(leftX + m_triangleSize, triangle2DisplayY - m_triangleSize / 2)
                                << QPoint(leftX, triangle2DisplayY);
                            QRect rectLA2 = leftArrow2.boundingRect();
                            rectLA2.adjust(-5, -5, 5, 5);
                            if (rectLA2.contains(mousePos)) isNear = true;
                        }

                        if (!isNear) {
                            QPolygon rightArrow2;
                            rightArrow2 << QPoint(rightX - m_triangleSize, triangle2DisplayY + m_triangleSize / 2)
                                << QPoint(rightX - m_triangleSize, triangle2DisplayY - m_triangleSize / 2)
                                << QPoint(rightX, triangle2DisplayY);
                            QRect rectRA2 = rightArrow2.boundingRect();
                            rectRA2.adjust(-5, -5, 5, 5);
                            if (rectRA2.contains(mousePos)) isNear = true;
                        }

                        // 4) 第2条横线主体
                        if (!isNear) {
                            int h2StartX = leftX + m_triangleSize + kEndpointGapPx;
                            int h2EndX   = rightX - m_triangleSize - kEndpointGapPx;
                            if (mousePos.x() >= h2StartX - 2 && mousePos.x() <= h2EndX + 2 &&
                                mousePos.y() >= triangle2DisplayY - (kArrowHitHalfThickness + 2) &&
                                mousePos.y() <= triangle2DisplayY + (kArrowHitHalfThickness + 2)) {
                                isNear = true;
                            }
                        }

                        // 5) 连接线（位于 midX）
                        if (!isNear) {
                            int minY = qMin(triangle1DisplayY, triangle2DisplayY) + kEndpointGapPx;
                            int maxY = qMax(triangle1DisplayY, triangle2DisplayY) - kEndpointGapPx;
                            if (mousePos.x() >= midX - kLineHitHalfThicknessX &&
                                mousePos.x() <= midX + kLineHitHalfThicknessX &&
                                mousePos.y() >= minY - kLineHitHalfThicknessY &&
                                mousePos.y() <= maxY + kLineHitHalfThicknessY) {
                                isNear = true;
                            }
                        }
                    }
                }
            }
        }

        if (m_isNearShape != isNear) {
            m_isNearShape = isNear;
            if (m_isNearShape) {
                setCursor(Qt::OpenHandCursor);
            }
            else {
                unsetCursor();
            }
        }
        QLabel::mouseMoveEvent(event);
        return;
    }

    // 拖动逻辑
    QPixmap currentPixmap = this->pixmap();
    if (currentPixmap.isNull()) {
        QLabel::mouseMoveEvent(event);
        return;
    }

    CfgPara* cfg = CfgPara::GetInstance();
    if (!cfg) {
        QLabel::mouseMoveEvent(event);
        return;
    }

    int startPixel = cfg->startPixel;
    int endPixel = cfg->endPixel;
    int imageActualHeight = endPixel - startPixel + 1;
    if (imageActualHeight <= 0) {
        QLabel::mouseMoveEvent(event);
        return;
    }

    QSize pixmapSize = currentPixmap.size();
    double m_scaleY = static_cast<double>(pixmapSize.height()) / imageActualHeight;

    QPoint mousePos = event->pos();
    int deltaY = mousePos.y() - m_mousePressPos.y();
    int deltaImageY = static_cast<int>(deltaY / m_scaleY);

    if (m_dragMode == DragLine) {
        m_triangle1ImageY = m_initialTriangle1Y + deltaImageY;
        m_triangle2ImageY = m_initialTriangle2Y + deltaImageY;
    }
    else if (m_dragMode == DragTriangle1) {
        m_triangle1ImageY = m_initialTriangle1Y + deltaImageY;
    }
    else if (m_dragMode == DragTriangle2) {
        m_triangle2ImageY = m_initialTriangle2Y + deltaImageY;
    }

    m_triangle1ImageY = qBound(0, m_triangle1ImageY, imageActualHeight);
    m_triangle2ImageY = qBound(0, m_triangle2ImageY, imageActualHeight);

    if (m_triangle1ImageY > m_triangle2ImageY) {
        if (m_dragMode == DragTriangle1) {
            m_triangle1ImageY = m_triangle2ImageY;
        }
        else if (m_dragMode == DragTriangle2) {
            m_triangle2ImageY = m_triangle1ImageY;
        }
    }

    update();
}

void QImageLable::mouseReleaseEvent(QMouseEvent* event) {
    m_dragMode = NoDrag; // 结束拖动

    if (m_isNearShape) {
        setCursor(Qt::OpenHandCursor); // 如果还在范围内，显示张开的手
    }
    else {
        unsetCursor(); // 否则恢复默认样式
    }

    QLabel::mouseReleaseEvent(event);
}

QPair<double, double> QImageLable::getTriangleImageYValues() const
{
    // 返回绝对像素索引：以当前6mm的startPixel为基准的绝对位置
    CfgPara* cfg = CfgPara::GetInstance();
    int baseStart = (cfg ? cfg->startPixel : 0);
    double abs1 = static_cast<double>(baseStart + m_triangle1ImageY);
    double abs2 = static_cast<double>(baseStart + m_triangle2ImageY);
    return QPair<double, double>(abs1, abs2);
}
