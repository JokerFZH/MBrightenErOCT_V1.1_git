#include "ScaleBarWidget.h"
#include <QPainter>
#include <QFont>
#include <QFontMetrics>

#include "../DBControl/ExamItemManager.h"

ScaleBarWidget::ScaleBarWidget(QWidget* parent)
    : QWidget(parent)
    , m_verticalScaleRatio(1.0)
    , m_horizontalScaleRatio(1.0)
    , m_isVisible(false)
    , m_imagebottomLeftX(0)
    , m_imagebottomLeftY(0)
{
    // 设置控件属性
    setAttribute(Qt::WA_TranslucentBackground);  // 透明背景
    setAttribute(Qt::WA_NoSystemBackground);    // 无系统背景

    // 设置鼠标事件穿透
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

ScaleBarWidget::~ScaleBarWidget()
{
}

void ScaleBarWidget::updateScaleBar(double verticalScaleRatio, double horizontalScaleRatio)
{
    if (m_verticalScaleRatio != verticalScaleRatio || m_horizontalScaleRatio != horizontalScaleRatio)
    {
        m_verticalScaleRatio = verticalScaleRatio;
        m_horizontalScaleRatio = horizontalScaleRatio;
        update();
    }
}

void ScaleBarWidget::setImagePositon(int imagebottomLeftX, int imagebottomLeftY)
{
    if (m_imagebottomLeftX != imagebottomLeftX || m_imagebottomLeftY != imagebottomLeftY)
    {
        m_imagebottomLeftX = imagebottomLeftX;
        m_imagebottomLeftY = imagebottomLeftY;
        update();
    }
}

void ScaleBarWidget::setVisible(bool visible)
{
    m_isVisible = visible;
    QWidget::setVisible(visible);
}

void ScaleBarWidget::getRecord(ExamRecord& record)
{
    m_Record = record;
}

void ScaleBarWidget::paintEvent(QPaintEvent* event)
{
    if (!m_isVisible || m_verticalScaleRatio <= 0)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    drawScaleBar(painter);
}

void ScaleBarWidget::drawScaleBar(QPainter& painter)
{
    // 计算200μm对应的显示像素长度（垂直方向）
    // 200μm = 0.2mm
    // 原始像素数 = 0.2mm / 0.00375mm/px = 53.33px
    const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
    if (!itemPtr) {
        qWarning() << "无效的mode_id，无法获取ExamItem：" << m_Record.mode_id;
        return;
    }
    ExamItem itemImage = *itemPtr;
    //竖直方向
    //double originalVerticalPixels = SCALE_LENGTH_UM / 1000.0 / PIXEL_TO_MM;  // 53.33px
    double originalVerticalPixels = SCALE_LENGTH_UM / 1000.0 / (PIXEL_TO_MM / 1000);  // 53.33px
    double verticalLength = originalVerticalPixels * m_verticalScaleRatio;  // 缩放后的垂直长度

    //水平方向
    //double originalHorizontalPixels = SCALE_LENGTH_UM / 1000.0 / (itemImage.image_ratio_x / 1000 * 10);
    double originalHorizontalPixels = SCALE_LENGTH_UM / 1000.0 / (itemImage.length_a / itemImage.num_ascan);
    double horizontalLength = originalHorizontalPixels * m_horizontalScaleRatio;  // 缩放后的水平长度
    //double horizontalLength = verticalLength * HORIZONTAL_RATIO;

    int startX = m_imagebottomLeftX + MARGIN;
    int startY = m_imagebottomLeftY - MARGIN;

    int widgetWidth = width();
    int widgetHeight = height();

    startX = qBound(MARGIN, startX, widgetWidth - MARGIN);
    startY = qBound(MARGIN, startY, widgetHeight - MARGIN);
    // 计算比例尺长度
    int maxHorizontalLength = widgetWidth - startX - MARGIN;
    int actualHorizontalLength = qMin(static_cast<int>(horizontalLength), maxHorizontalLength);

    int maxVerticalLength = startY - MARGIN;
    int actualVerticalLength = qMin(static_cast<int>(verticalLength), maxVerticalLength);

    // 设置画笔（白色，线宽2px）
    QPen pen(Qt::white);
    pen.setWidth(LINE_WIDTH);
    painter.setPen(pen);

    // 绘制垂直线（从下往上）
    int verticalEndY = startY - actualVerticalLength;
    painter.drawLine(startX, startY, startX, verticalEndY);

    // 绘制水平线（从左往右）
    int horizontalEndX = startX + actualHorizontalLength;
    painter.drawLine(startX, startY, horizontalEndX, startY);

    // 绘制文字"200μm"（在水平线上方，距离5px）
    QFont font = painter.font();
    font.setPointSize(10);  // 固定字体大小
    painter.setFont(font);
    painter.setPen(Qt::white);

    QFontMetrics fm(font);
    QString text = QString::fromLocal8Bit("200μm");
    int textWidth = fm.horizontalAdvance(text);
    int textHeight = fm.height();

    // 文字位置：水平线中点上方5px
    int textX = startX + static_cast<int>(horizontalLength / 2.0)/* - textWidth / 2*/;
    int textY = startY + TEXT_OFFSET - textHeight;

    painter.drawText(textX, textY, text);
}