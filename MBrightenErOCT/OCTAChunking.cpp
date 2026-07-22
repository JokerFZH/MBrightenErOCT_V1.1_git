#include "OCTAChunking.h"
#include <QDebug>
#include <QPainter>
#include <QResizeEvent>
#include <QFile>
#include <QSettings>

// 构造函数：初始化分块框与Label关联
OCTAChunking::OCTAChunking(QLabel* targetLabel, int blockCount, QObject* parent)
    : QWidget(dynamic_cast<QWidget*>(parent)), m_targetLabel(targetLabel), m_blockCount(blockCount),
    m_cfgXml(CfgPara::GetInstance())

{
    if (!m_targetLabel) {
        qWarning() << "[OCTAChunking] 错误：目标Label为空！";
        return;
    }
    // 分块框显示在Label上层，背景透明（不遮挡图片）
    setAttribute(Qt::WA_TranslucentBackground);
    setParent(m_targetLabel->parentWidget()); // 与Label同属一个父控件（坐标基准一致）

    // 监听Label大小变化，同步调整分块框
    m_targetLabel->installEventFilter(this);

    // 初始化分块状态
    initBlockStates(blockCount);

    alignCenterToLabel();
    setGeometry(m_chunkFrame); // 分块框初始位置生效

    // 初始化拖动相关变量
    m_dragStartFramePos = m_chunkFrame.topLeft();
    m_dragPositionDelta = QPoint(0, 0);
}

// 析构函数：移除事件过滤器
OCTAChunking::~OCTAChunking()
{
    if (m_targetLabel) {
        m_targetLabel->removeEventFilter(this);
    }
}

// 核心功能：执行分块绘制（对外接口）
void OCTAChunking::performChunking()
{
    if (!m_targetLabel) {
        qWarning() << "[OCTAChunking] 绘制失败：目标Label为空！";
        return;
    }
    setGeometry(m_chunkFrame);
    update(); // 触发重绘
}

// 设置分块数量（带有效性检查）
void OCTAChunking::setBlockCount(int count)
{
    if (count < 0) {
        qWarning() << "[OCTAChunking] 无效分块数量：" << count;
        return;
    }
    m_blockCount = count;
    initBlockStates(count);
    update();
}

// 设置图片路径
void OCTAChunking::setImagePath(const QString& path)
{
    m_imagePath = path;
}

// 为QLabel设置背景图片（支持自适应缩放）
void OCTAChunking::setQlabelBackgroundImage(QLabel* label, const QString& path)
{
    if (!label) {
        qWarning() << "[setQlabelBackgroundImage] 错误：QLabel指针为空！";
        return;
    }

    if (!QFile::exists(path)) {
        qWarning() << "[setQlabelBackgroundImage] 错误：图片文件不存在 -" << path;
        return;
    }

    QPixmap pixmap(path);
    if (pixmap.isNull()) {
        qWarning() << "[setQlabelBackgroundImage] 错误：无法加载图片 -" << path;
        return;
    }
    setQlabelBackgroundImage(label, pixmap);

}
void OCTAChunking::setQlabelBackgroundImage(QLabel* label, QPixmap pixmap)
{
    // 保持比例缩放（不变形）
    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    label->setAlignment(Qt::AlignCenter);
    label->setScaledContents(true); // 适应Label大小
}
QPixmap OCTAChunking::cvMatToQPixmap(cv::Mat& mat) {
    if (mat.empty()) {
        return QPixmap();
    }

    cv::Mat matContinuous;
    if (!mat.isContinuous()) {
        matContinuous = mat.clone();
    }
    else {
        matContinuous = mat;
    }

    int width = matContinuous.cols;
    int height = matContinuous.rows;
    int channels = matContinuous.channels();

    QImage::Format format;

    if (channels == 1) {
        format = QImage::Format_Grayscale8;
    }
    else if (channels == 3) {
        format = QImage::Format_RGB888;
        cv::cvtColor(matContinuous, matContinuous, cv::COLOR_BGR2RGB);
    }
    else if (channels == 4) {
        format = QImage::Format_RGBA8888;
        cv::cvtColor(matContinuous, matContinuous, cv::COLOR_BGRA2RGBA);
    }
    else {
        return QPixmap();
    }

    QImage qimg(matContinuous.data, width, height, matContinuous.step, format);
    QPixmap pixmap = QPixmap::fromImage(qimg.copy());
    return pixmap;
}

void OCTAChunking::setQlabelBackgroundImageWithMat(QLabel* label, cv::Mat &p)
{
    if (!label) {
        qWarning() << "[setQlabelBackgroundImageWithMat] 错误：QLabel指针为空！";
        return;
    }

    QPixmap pixmap= OCTAChunking::cvMatToQPixmap(p);
    if (pixmap.isNull()) {
        qWarning() << "[setQlabelBackgroundImageWithMat] 错误：无法加载图片 -";
        return;
    }
    // 保持比例缩放（不变形）
    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    label->setAlignment(Qt::AlignCenter);
    label->setScaledContents(true); // 适应Label大小
}

// 获取分块数量
int OCTAChunking::getBlockCount() const
{
    return m_blockCount;
}

// 获取图片路径
QString OCTAChunking::getImagePath() const
{
    return m_imagePath;
}

// 初始化分块状态（全部设为初始状态）
void OCTAChunking::initBlockStates(int blockCount)
{
    m_blockStates.clear();
    for (int i = 0; i < blockCount; ++i) {
        m_blockStates.append(ChunkState::Initial);
    }
    m_currentBlock = 0;
    update();
}

// 获取当前分块索引
int OCTAChunking::getCurrentBlock() const
{
    return m_currentBlock;
}

// 设置当前分块索引（带边界检查）
void OCTAChunking::setCurrentBlock(int currentBlock)
{
    if (currentBlock >= 0 && currentBlock < m_blockStates.size()) {
        m_currentBlock = currentBlock;
        qDebug() << "[OCTAChunking] 当前分块更新为：" << m_currentBlock;
    }
    else {
        qWarning() << "[OCTAChunking] 无效分块索引：" << currentBlock
            << "（有效范围：0~" << m_blockStates.size() - 1 << "）";
    }
}

// 重置当前分块为第1块（索引0）
void OCTAChunking::resetCurrentBlock()
{
    m_currentBlock = 0;
    qDebug() << "[OCTAChunking] 当前分块已重置为：0";
}

// 更新分块状态（并自动切换到下一块）
void OCTAChunking::updateBlockState(int status)
{
   ChunkState newState = statusToChunkState(status);

    // 更新状态并切换分块
    if (m_currentBlock < m_blockStates.size()) {
        m_blockStates[m_currentBlock] = newState;
        if (status == 0) { // 成功时自动切换到下一块
            m_currentBlock = qMin(m_currentBlock + 1, m_blockStates.size() - 1);
        }
        update();
    }
}

// 仅更新分块状态（不切换分块）
void OCTAChunking::onlyupdateBlockState(int status)
{
    ChunkState newState = statusToChunkState(status);

    if (m_currentBlock < m_blockStates.size()) {
        m_blockStates[m_currentBlock] = newState;
        update();
    }
}

// 外部设置分块框位置（参数：相对于Label的局部坐标）
void OCTAChunking::setChunkFramePosition(const QPoint& pos)
{
    if (!m_targetLabel) return;

    // 转换为父控件坐标（与分块框基准一致）
    QRect labelRect = getLabelGlobalRect();
    QPoint globalPos(labelRect.left() + pos.x(),
        labelRect.top() + pos.y());
    m_chunkFrame.moveTo(globalPos);

    // 限制在Label内并生效
    constraintToLabel(m_chunkFrame);
    setGeometry(m_chunkFrame);
    update();

    // 同步更新：分块框相对Label的绝对偏移
    m_frameTopLeftOffset = QPoint(m_chunkFrame.left() - labelRect.left(),
        m_chunkFrame.top() - labelRect.top());
}

// 外部设置分块框大小（带最小尺寸限制）
void OCTAChunking::setChunkFrameSize(const QSize& size)
{
    if (!m_targetLabel || size.isEmpty()) return;

    QSize validSize(
        qMax(size.width(), MIN_FRAME_SIZE),
        qMax(size.height(), MIN_FRAME_SIZE)
    );

    // 保存原始分布尺寸
    m_distributionWidth = validSize.width();
    m_distributionHeight = validSize.height();

    // 只画横线：高度保持原始高度
    // 画竖线：高度扩展为 max(原始高度, 原始宽度)，确保竖线满高能显示
    int actualHeight = validSize.height();
    if (m_verticalMode && m_horizontalMode) {
        actualHeight = qMax(validSize.height(), validSize.width());
    }

    m_chunkFrame.setSize(QSize(validSize.width(), actualHeight));

    alignCenterToLabel();
    constraintToLabel(m_chunkFrame);
    setGeometry(m_chunkFrame);
    update();

    QRect labelRect = getLabelGlobalRect();
    m_frameTopLeftOffset = QPoint(
        m_chunkFrame.left() - labelRect.left(),
        m_chunkFrame.top() - labelRect.top()
    );
}

void OCTAChunking::setChunkFrameSize(int width, int height)
{
    if (!m_targetLabel || width <= 0 || height <= 0) return;
    m_cfgXml = CfgPara::GetInstance();

    int enlargeWidth = width * m_cfgXml->qlabel_Width / m_cfgXml->basemap_Width;
    int enlargeHeight = height * m_cfgXml->qlabel_Length / m_cfgXml->basemap_Lenth;

    int validWidth = qBound(MIN_FRAME_SIZE, enlargeWidth, MAX_FRAME_SIZE);
    int validHeight = qBound(MIN_FRAME_SIZE, enlargeHeight, MAX_FRAME_SIZE);

    // 保存原始分布尺寸
    m_distributionWidth = validWidth;
    m_distributionHeight = validHeight;

    // 只画横线：高度保持原始高度
    // 画竖线：高度扩展为 max(原始高度, 原始宽度)
    int actualHeight = validHeight;
    if (m_verticalMode && m_horizontalMode) {
        actualHeight = qMax(validHeight, validWidth);
    }

    m_chunkFrame.setWidth(validWidth);
    m_chunkFrame.setHeight(actualHeight);

    alignCenterToLabel();
    constraintToLabel(m_chunkFrame);
    setGeometry(m_chunkFrame);
    resize(m_chunkFrame.size());
    update();

    QRect labelRect = getLabelGlobalRect();
    m_frameTopLeftOffset = QPoint(
        m_chunkFrame.left() - labelRect.left(),
        m_chunkFrame.top() - labelRect.top()
    );
}

// 重绘事件：绘制分块框、状态色、分隔线、选中边框
void OCTAChunking::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    int w = width();
    int h = height();
    if (w <= 0 || h <= 0) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // ---------------------- 备份分块 ----------------------
    if (m_isBackupFrame) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(200, 200, 200, 100));
        QRect backupFillRect = QRect(0, 0, w, h);
        painter.drawRect(backupFillRect);
        return;
    }

    // ====================== 横线模式：不再分块，只是划线 ======================
    if (m_horizontalMode) {
        QPen linePen(QColor(55, 182, 189), 2, Qt::SolidLine);
        linePen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(linePen);
        painter.setBrush(Qt::NoBrush);

        int penOffset = linePen.width() / 2;

        // 使用保存的原始分布尺寸
        int distH = (m_distributionHeight > 0) ? m_distributionHeight : h;
        int distW = (m_distributionWidth > 0) ? m_distributionWidth : w;

        // ========== 只画横线：保持原有逻辑，按控件高度满范围分布 ==========
        if (!m_verticalMode) {
            int drawH = qMax(0, h - linePen.width());
            if (m_lineCount >= 2 && drawH > 0) {
                qreal step = static_cast<qreal>(drawH) / (m_lineCount - 1);
                for (int i = 0; i < m_lineCount; ++i) {
                    int y = penOffset + static_cast<int>(step * i);
                    painter.drawLine(penOffset, y, w - penOffset, y);
                }
            }
            else if (m_lineCount == 1) {
                int y = h / 2;
                painter.drawLine(penOffset, y, w - penOffset, y);
            }
            return;
        }

        // ========== 同时画竖线：横线居中分布，竖线满高贯穿 ==========
        int drawH = qMax(0, distH - linePen.width());
        int yOffset = (h - distH) / 2; // 横线在扩展后的高度内居中

        // 横线Y坐标（按原始高度分布，居中）
        QVector<int> horizontalY;
        if (m_lineCount >= 2 && drawH > 0) {
            qreal step = static_cast<qreal>(drawH) / (m_lineCount - 1);
            for (int i = 0; i < m_lineCount; ++i) {
                horizontalY.append(yOffset + penOffset + static_cast<int>(step * i));
            }
        }
        else if (m_lineCount == 1) {
            horizontalY.append(h / 2);
        }

        // 1. 画横线：X满宽（从左到右贯穿）
        for (int y : horizontalY) {
            painter.drawLine(penOffset, y, w - penOffset, y);
        }

        // 2. 画竖线：Y满高（从上到下贯穿），X按原始高度分布居中
        if (m_lineCount >= 2 && drawH > 0) {
            qreal step = static_cast<qreal>(drawH) / (m_lineCount - 1);
            int xOffset = (w - distH) / 2 + penOffset; // X居中，分布范围=distH
            for (int i = 0; i < m_lineCount; ++i) {
                int x = xOffset + static_cast<int>(step * i);
                // 竖线从上到下贯穿整个控件高度（满高）
                painter.drawLine(x, penOffset, x, h - penOffset);
            }
        }
        else if (m_lineCount == 1) {
            int x = w / 2;
            painter.drawLine(x, penOffset, x, h - penOffset);
        }

        return; // 线模式直接返回，不走分块逻辑
    }

    if (m_blockCount <= 0) return;

    QPen linePen(QColor(55, 182, 189), 2, Qt::SolidLine);
    linePen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(linePen);
    painter.setBrush(Qt::NoBrush);
    QRect borderRect = QRect(0, 0, w, h).adjusted(
        linePen.width() / 2, linePen.width() / 2,
        -linePen.width() / 2, -linePen.width() / 2
    );
    painter.drawRect(borderRect);

    qreal blockHeight = static_cast<qreal>(h) / m_blockCount;
    for (int i = 0; i < m_blockCount; ++i) {
        int yStart = static_cast<int>(blockHeight * i);
        int yEnd = (i == m_blockCount - 1) ? h : static_cast<int>(blockHeight * (i + 1));
        QRect blockRect(0, yStart, w, yEnd - yStart);

        QColor stateColor;
        switch (m_blockStates[i]) {
        case ChunkState::Success:    stateColor = QColor(0, 255, 0, 50); break;
        case ChunkState::Failed:     stateColor = QColor(255, 0, 0, 50); break;
        case ChunkState::Processed:  stateColor = QColor(0, 0, 255, 50); break;
        default:                     stateColor = QColor(0, 0, 0, 0);   break;
        }
        painter.setBrush(stateColor);
        painter.setPen(Qt::NoPen);
        painter.drawRect(blockRect);

        if (i < m_blockCount - 1) {
            painter.setPen(linePen);
            int lineY = yEnd - linePen.width() / 2;
            painter.drawLine(borderRect.left(), lineY, borderRect.right(), lineY);
        }
    }

    if (m_selectedBlock != -1) {
        int selectedYStart = static_cast<int>(blockHeight * m_selectedBlock);
        int selectedYEnd = (m_selectedBlock == m_blockCount - 1)
            ? h : static_cast<int>(blockHeight * (m_selectedBlock + 1));
        QRect selectedRect(0, selectedYStart, w, selectedYEnd - selectedYStart);

        QPen selectedPen(SELECTED_BORDER_COLOR, SELECTED_BORDER_WIDTH, Qt::SolidLine);
        selectedPen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(selectedPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(selectedRect);
    }
}

// 鼠标按下：记录拖动起点和鼠标在框内的偏移
void OCTAChunking::mousePressEvent(QMouseEvent* event)
{
    if (!m_targetLabel || event->button() != Qt::LeftButton || !m_dragState) return;

    QPoint mousePos = event->pos();
    if (QRect(0, 0, width(), height()).contains(mousePos)) {
        m_isDragging = true;
        m_mouseInFrameOffset = mousePos; // 记录鼠标在分块框内的相对位置

        // 记录拖动开始时分块框的左上角坐标（父控件坐标系）
        m_dragStartFramePos = m_chunkFrame.topLeft();
        resetDragPositionDelta();
    }
}

// 鼠标移动：处理分块框拖动逻辑
void OCTAChunking::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_targetLabel || !m_isDragging) return;

    // 计算分块框的新位置（基于父控件坐标）
    QPoint mouseGlobalPos = mapToParent(event->pos());
    QPoint newFrameTopLeft = mouseGlobalPos - m_mouseInFrameOffset;
    QRect newFrame(newFrameTopLeft, m_chunkFrame.size());

    // 限制分块框在Label内
    constraintToLabel(newFrame);

    // 更新分块框位置并生效
    if (newFrame != m_chunkFrame) {
        m_chunkFrame = newFrame;
        setGeometry(m_chunkFrame);
        if (m_targetLabel) {
            QRect labelRect = getLabelGlobalRect();
            QPoint currentOffset(
                m_chunkFrame.left() - labelRect.left(),
                m_chunkFrame.top() - labelRect.top()
            );
            // 实时发送偏移量信号，触发备份分块同步移动
            emit frameOffsetUpdated(currentOffset);
        }
    }
}

// 鼠标释放：计算并记录拖动位置变化量
void OCTAChunking::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_isDragging) {
        m_isDragging = false;

        
        m_dragPositionDelta = m_chunkFrame.topLeft() - m_dragStartFramePos;// 计算本次拖动的位置变化量（拖动后 - 拖动前）
        m_centerDragPositionDelta = m_chunkFrame.center() - getLabelGlobalRect().center(); //中心偏移量= 拖动后-控件中心

        qDebug() << "[拖动结束] 位置变化量：X=" << m_dragPositionDelta.x()
            << "px，Y=" << m_dragPositionDelta.y() << "px";
 /*       qDebug() << "m_chunkFrame.centerX:" << m_chunkFrame.center().x() << "Y:" << m_chunkFrame.center().y();
        qDebug() << "m_targetLabel->rect().centerX:" << m_targetLabel->rect().center().x() << "Y:" << m_targetLabel->rect().center().y();*/
        qDebug() << "m_centerDragPositionDeltaX:" << m_centerDragPositionDelta.x() << "Y:" << m_centerDragPositionDelta.y();
        // 同步更新：分块框相对Label的绝对偏移
        if (m_targetLabel) {
            QRect labelRect = getLabelGlobalRect();
            m_frameTopLeftOffset = QPoint(
                m_chunkFrame.left() - labelRect.left(),
                m_chunkFrame.top() - labelRect.top()
            );
            m_dragPositionDelta_convert(m_centerDragPositionDelta);
            emit convert_m_dragPosnDelta(m_convert_centerDragPositionDelta.x(), m_convert_centerDragPositionDelta.y());
        }
    }
}

// 事件过滤器：监听Label大小变化，同步调整分块框
bool OCTAChunking::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_targetLabel && event->type() == QEvent::Resize) {
        // Label大小变化后，确保分块框仍在Label内
        constraintToLabel(m_chunkFrame);
        setGeometry(m_chunkFrame);
        update();

        // 同步更新：分块框相对Label的绝对偏移
        if (m_targetLabel) {
            QRect labelRect = getLabelGlobalRect();
            m_frameTopLeftOffset = QPoint(
                m_chunkFrame.left() - labelRect.left(),
                m_chunkFrame.top() - labelRect.top()
            );
        }
    }
    return QWidget::eventFilter(watched, event);
}

// 双击事件：处理分块选中逻辑
void OCTAChunking::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (!m_targetLabel || event->button() != Qt::LeftButton) return;

    // 横线模式下不是分块，禁用分块选中
    if (m_horizontalMode) return;

    // 双击时强制结束拖动状态
    if (m_isDragging) {
        m_isDragging = false;
    }

    QPoint mousePos = event->pos();
    QRect frameRect(0, 0, width(), height());
    if (!frameRect.contains(mousePos)) return;

    double blockHeight = static_cast<double>(height()) / m_blockCount;
    int doubleClickedBlock = qBound(0, static_cast<int>(mousePos.y() / blockHeight), m_blockCount - 1);

    // 切换选中状态（点击已选中的分块则取消选中）
    if (doubleClickedBlock != m_selectedBlock) {
        m_selectedBlock = doubleClickedBlock;
        qDebug() << "选中的块为：第" << m_selectedBlock;
    }
    else {
        m_selectedBlock = -1;
    }

    update();
}

// 限制分块框严格在Label内部，且不小于最小尺寸
void OCTAChunking::constraintToLabel(QRect& chunkFrame)
{
    if (!m_targetLabel) return;

    // 获取Label在父控件中的绝对区域
    QRect labelGlobalRect = getLabelGlobalRect();

    // 确保分块框不小于最小尺寸
    QSize minFrameSize(MIN_FRAME_SIZE, MIN_FRAME_SIZE);
    if (chunkFrame.width() < minFrameSize.width()) {
        int newWidth = minFrameSize.width();
        int newLeft = chunkFrame.left();
        if (newLeft + newWidth > labelGlobalRect.right()) {
            newLeft = labelGlobalRect.right() - newWidth;
        }
        chunkFrame.setRect(newLeft, chunkFrame.top(), newWidth, chunkFrame.height());
    }
    if (chunkFrame.height() < minFrameSize.height()) {
        int newHeight = minFrameSize.height();
        int newTop = chunkFrame.top();
        if (newTop + newHeight > labelGlobalRect.bottom()) {
            newTop = labelGlobalRect.bottom() - newHeight;
        }
        chunkFrame.setRect(chunkFrame.left(), newTop, chunkFrame.width(), newHeight);
    }

    // 限制分块框完全在Label内部
    if (chunkFrame.left() < labelGlobalRect.left()) {
        chunkFrame.moveLeft(labelGlobalRect.left());
    }
    if (chunkFrame.right() > labelGlobalRect.right()) {
        chunkFrame.moveRight(labelGlobalRect.right());
    }
    if (chunkFrame.top() < labelGlobalRect.top()) {
        chunkFrame.moveTop(labelGlobalRect.top());
    }
    if (chunkFrame.bottom() > labelGlobalRect.bottom()) {
        chunkFrame.moveBottom(labelGlobalRect.bottom());
    }

    // 处理Label本身小于分块框最小尺寸的极端情况
    if (labelGlobalRect.width() < minFrameSize.width() || labelGlobalRect.height() < minFrameSize.height()) {
        chunkFrame = labelGlobalRect.adjusted(2, 2, -2, -2);
    }
}

// 获取Label在父控件中的绝对区域（坐标和尺寸）
QRect OCTAChunking::getLabelGlobalRect() const
{
    if (!m_targetLabel) return QRect();

    QPoint labelTopLeft = m_targetLabel->mapToParent(QPoint(0, 0));
    QSize labelSize = m_targetLabel->size();
    return QRect(labelTopLeft, labelSize);
}

// 工具函数：将分块框中心与Label中心对齐
void OCTAChunking::alignCenterToLabel()
{
    if (!m_targetLabel) 
    { 
        qWarning() << "[alignCenterToLabel] 目标Label为空，无法对齐";
        return;
    }

    QRect labelRect = getLabelGlobalRect();
    QPoint labelCenter = labelRect.center();
    QPoint frameTopLeft(
		labelCenter.x() - m_chunkFrame.width() / 2,//偏移量加在这里就可以让框初始化不在label中心
        labelCenter.y() - m_chunkFrame.height() / 2
    );
    m_chunkFrame.moveTopLeft(frameTopLeft);
    constraintToLabel(m_chunkFrame); // 确保仍在Label内
}

ChunkState OCTAChunking::statusToChunkState(int status)
{
    if (status == 0) return ChunkState::Success;
    else if (status == 1) return ChunkState::Failed;
    else if (status == 2) return ChunkState::Processed;
    else {
        qWarning() << "[OCTAChunking] 无效状态值：" << status;
        return ChunkState::Initial;
    }
}

// 禁用拖动功能
void OCTAChunking::NotDrag()
{
    m_dragState = false;
}

// 启用拖动功能
void OCTAChunking::CanDrag()
{
    m_dragState = true;
}

// 清除所有分块数据和显示
void OCTAChunking::clearAllChunks()
{
    // 清除分块数据
    m_blockCount = 0;
    m_blockStates.clear();
    m_currentBlock = 0;
    m_selectedBlock = -1;

    // 清除分块框显示
    if (m_targetLabel) {
        m_chunkFrame.setSize(QSize(0, 0));
        setGeometry(m_chunkFrame);

        // 重置相对偏移量
        QRect labelRect = getLabelGlobalRect();
        m_frameTopLeftOffset = QPoint(
            m_chunkFrame.left() - labelRect.left(),
            m_chunkFrame.top() - labelRect.top()
        );
    }

    // 重置拖动相关变量
    m_isDragging = false;
    m_dragPositionDelta = QPoint(0, 0);
    m_dragStartFramePos = QPoint(0, 0);

    // 隐藏控件并强制重绘
    hide();
    update();
}

// 重置选中的分块
void OCTAChunking::resetSelectedBlock()
{
    m_selectedBlock = -1;
    update();
}

void OCTAChunking::setBackupFrameStyle()
{
    m_isBackupFrame = true; // 标记为备份框
    m_blockCount = 0; // 强制分块数量为0（无内部分隔线）
    initBlockStates(0); // 清空状态（无底色）
}

QPointF OCTAChunking::gettheOffsetDegree()
{   
    QPointF convert;
    convert.setX(m_dragPositionDelta.x() / 5.0);
    convert.setY(m_dragPositionDelta.y() / 5.0);

    return convert;
}

void  OCTAChunking::m_dragPositionDelta_convert(QPointF Pos)
{
    m_convert_centerDragPositionDelta.setX(Pos.x() / 15.686);
    m_convert_centerDragPositionDelta.setY(Pos.y() / 16.3);
}

void OCTAChunking::setLineMode(int lineCount, bool horizontalMode, bool verticalMode)
{
    if (lineCount < 1) {
        qWarning() << "[OCTAChunking] 无效线数量：" << lineCount << "，必须>=1";
        return;
    }
    m_lineCount = lineCount;
    m_horizontalMode = horizontalMode;
    m_verticalMode = verticalMode;

    if (m_horizontalMode) {
        m_selectedBlock = -1;
    }

    // 如果已设置过原始尺寸，根据当前模式重新调整控件高度
    if (m_distributionWidth > 0 && m_distributionHeight > 0) {
        int actualHeight = m_distributionHeight;
        if (m_verticalMode && m_horizontalMode) {
            actualHeight = qMax(m_distributionHeight, m_distributionWidth);
        }
        if (m_chunkFrame.height() != actualHeight) {
            m_chunkFrame.setHeight(actualHeight);
            alignCenterToLabel();
            constraintToLabel(m_chunkFrame);
            setGeometry(m_chunkFrame);
            resize(m_chunkFrame.size());
        }
    }

    update();
}

// 从配置文件设置QLabel大小
void OCTAChunking::setQlabelSizeFromConfig(QLabel* label)
{
    if (!label) {
        qWarning() << "QLabel控件不存在!";
        return;
    }

    // 打开配置文件
    QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);

    // 读取配置（假设配置在[MainOCTAcquire]分组下）
    settings.beginGroup("MainOCTAcquire");
    int width = settings.value("qlabel_width", 261).toInt();
    int length = settings.value("qlabel_length", 261).toInt();
    settings.endGroup();

    // 验证尺寸有效性
    width = qMax(width, 60);
    length = qMax(length, 60);

    // 设置QLabel的固定大小
    label->setFixedSize(width, length);

    qDebug() << "已设置标签大小：" << width << "x" << length;
}

// 获取当前选中的分块索引
int OCTAChunking::getSelectedBlock() const
{
    return m_selectedBlock;
}

// 设置选中的分块（带边界检查）
void OCTAChunking::setSelectedBlock(int block)
{
    if (block >= 0 && block < m_blockCount) {
        m_selectedBlock = block;
        update();
    }
    else if (block == -1) {
        clearSelectedBlock();
    }
    else {
        qWarning() << "[OCTAChunking] 无效的选中分块索引：" << block
            << "（有效范围：0~" << m_blockCount - 1 << "）";
    }
}

// 取消所有分块的选中状态
void OCTAChunking::clearSelectedBlock()
{
    m_selectedBlock = -1;
    update();
}

// 获取分块框相对Label左上角的绝对偏移量
QPoint OCTAChunking::getFrameTopLeftOffset() const
{
    return m_frameTopLeftOffset;
}

// 获取本次拖动的位置变化量（拖动后 - 拖动前）
QPoint OCTAChunking::getDragPositionDelta() const
{
    return m_dragPositionDelta;
}

// 重置拖动位置变化量
void OCTAChunking::resetDragPositionDelta()
{
    m_dragPositionDelta = QPoint(0, 0);
}
