#include "ImageWidget.h"

ImageWidget::ImageWidget(QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);
}

ImageWidget::~ImageWidget()
{}

void ImageWidget::SetData(cv::Mat mat)
{
    ui.m_image->SetData(mat);
    m_oldW = size().width();
    m_oldH = size().height();
        return;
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
    //ui.m_image->setPixmap(originalPixmap.scaled(this->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

    //scaleFactor = this->pixmap().size().width()/originalPixmap.size().width();
}