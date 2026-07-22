#include "ImageSelectionPanel.h"
#include "DisplayTiffWidget.h"
#include <QVBoxLayout>
#include <QScrollArea>
#include <QGridLayout>
#include <QDir>
#include <QTimer>
#include <QFileInfo>
#include <QCheckBox>
#include <QLabel>
#include <QFrame>
#include <QDebug>
#include <QImageReader>

ImageSelectionPanel::ImageSelectionPanel(QWidget* parent)
    : QWidget(parent)
    , m_mainLayout(nullptr)
    , m_titleLabel(nullptr)
    , m_scrollArea(nullptr)
    , m_scrollContent(nullptr)
    , m_gridLayout(nullptr)
    , m_topContainer(nullptr)
    , m_topScrollArea(nullptr)
    , m_topScrollContent(nullptr)
    , m_topGridLayout(nullptr)
    , m_separatorLine(nullptr)
    , m_bottomContainer(nullptr)
    , m_bottomScrollArea(nullptr)
    , m_bottomScrollContent(nullptr)
    , m_bottomGridLayout(nullptr)
    , m_isDualMode(false)
{
    setupUI();
}

ImageSelectionPanel::~ImageSelectionPanel()
{
    ClearImages();
}

void ImageSelectionPanel::setupUI()
{
    // 设置固定宽度
    this->setMinimumWidth(220);
    this->setMaximumWidth(220);
    this->setStyleSheet("QWidget { background-color: #141414; border: none; }");

    // 创建主布局
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // 创建标题标签
    m_titleLabel = new QLabel(QString::fromLocal8Bit("图像选择"), this);
    m_titleLabel->setStyleSheet(
        "QLabel { "
        "color: #f0f0f0; "
        "font-size: 14px; "
        "font-weight: bold; "
        "background-color: #343434; "
        "padding: 8px; "
        "border: none; "
        "border-radius: 0px; "
        "}"
    );
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_mainLayout->addWidget(m_titleLabel);

    // 默认为单眼模式
    setupSingleModeUI();

    this->setLayout(m_mainLayout);
}

void ImageSelectionPanel::setupSingleModeUI()
{
    m_isDualMode = false;
    clearLayout();

    // 创建滚动区域
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setStyleSheet(
        "QScrollArea { "
        "background-color: #343434; "
        "border: none; "
        "} "
        ""
        "QScrollBar:vertical { "
        "border: none; "
        "background: #423e42; "
        "width: 10px; "
        "margin: 0px 0px 0px 0px; "
        "} "
        ""
        "QScrollBar::handle:vertical { "
        "background: #686868; "
        "min-height: 20px; "
        "border-radius: 0px; "
        "} "
        ""
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { "
        "height: 0px; "
        "} "
        ""
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { "
        "background: none; "
        "}"
    );

    // 创建滚动内容容器
    m_scrollContent = new QWidget();
    m_scrollContent->setStyleSheet("QWidget { background-color: #343434; border: none; }");  // 【修改8：移除边框】

    // 网格布局（2列）
    m_gridLayout = new QGridLayout(m_scrollContent);
    m_gridLayout->setSpacing(4);
    m_gridLayout->setContentsMargins(4, 4, 4, 4);
    m_gridLayout->setAlignment(Qt::AlignTop);

    m_scrollArea->setWidget(m_scrollContent);
    m_mainLayout->addWidget(m_scrollArea);
}

void ImageSelectionPanel::setupDualModeUI()
{
    m_isDualMode = true;
    clearLayout();

    // 创建双眼模式容器，分为上下两部分
    QWidget* dualContainer = new QWidget(this);
    QVBoxLayout* dualLayout = new QVBoxLayout(dualContainer);
    dualLayout->setSpacing(0);
    dualLayout->setContentsMargins(0, 0, 0, 0);

    // ========== 上半部分 ==========
    m_topContainer = new QWidget();
    QVBoxLayout* topLayout = new QVBoxLayout(m_topContainer);
    topLayout->setSpacing(0);
    topLayout->setContentsMargins(0, 0, 0, 0);

    m_topScrollArea = new QScrollArea();
    m_topScrollArea->setWidgetResizable(true);
    m_topScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_topScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_topScrollArea->setStyleSheet(
        "QScrollArea { "
        "background-color: #343434; "
        "border: none; "
        "} "
        ""
        "QScrollBar:vertical { "
        "border: none; "
        "background: #423e42; "
        "width: 10px; "
        "margin: 0px 0px 0px 0px; "
        "} "
        ""
        "QScrollBar::handle:vertical { "
        "background: #686868; "
        "min-height: 20px; "
        "border-radius: 0px; "
        "} "
        ""
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { "
        "height: 0px; "
        "} "
        ""
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { "
        "background: none; "
        "}"
    );

    m_topScrollContent = new QWidget();
    m_topScrollContent->setStyleSheet("QWidget { background-color: #343434; border: none; }");

    m_topGridLayout = new QGridLayout(m_topScrollContent);
    m_topGridLayout->setSpacing(4);
    m_topGridLayout->setContentsMargins(4, 4, 4, 4);
    m_topGridLayout->setAlignment(Qt::AlignTop);

    m_topScrollArea->setWidget(m_topScrollContent);
    topLayout->addWidget(m_topScrollArea);

    dualLayout->addWidget(m_topContainer, 1);  // 占比例1

    // ========== 分隔线 ==========
    m_separatorLine = new QFrame();
    m_separatorLine->setFixedHeight(2);
    m_separatorLine->setStyleSheet("QFrame { background-color: #4c4d54; border: none; }");
    m_separatorLine->setFrameShape(QFrame::NoFrame);
    dualLayout->addWidget(m_separatorLine);

    // ========== 下半部分 ==========
    m_bottomContainer = new QWidget();
    QVBoxLayout* bottomLayout = new QVBoxLayout(m_bottomContainer);
    bottomLayout->setSpacing(0);
    bottomLayout->setContentsMargins(0, 0, 0, 0);

    m_bottomScrollArea = new QScrollArea();
    m_bottomScrollArea->setWidgetResizable(true);
    m_bottomScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_bottomScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_bottomScrollArea->setStyleSheet(
        "QScrollArea { "
        "background-color: #343434; "
        "border: none; "
        "} "
        ""
        "QScrollBar:vertical { "
        "border: none; "
        "background: #423e42; "
        "width: 10px; "
        "margin: 0px 0px 0px 0px; "
        "} "
        ""
        "QScrollBar::handle:vertical { "
        "background: #686868; "
        "min-height: 20px; "
        "border-radius: 0px; "
        "} "
        ""
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { "
        "height: 0px; "
        "} "
        ""
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { "
        "background: none; "
        "}"
    );

    m_bottomScrollContent = new QWidget();
    m_bottomScrollContent->setStyleSheet("QWidget { background-color: #343434; border: none; }");

    m_bottomGridLayout = new QGridLayout(m_bottomScrollContent);
    m_bottomGridLayout->setSpacing(4);
    m_bottomGridLayout->setContentsMargins(4, 4, 4, 4);
    m_bottomGridLayout->setAlignment(Qt::AlignTop);

    m_bottomScrollArea->setWidget(m_bottomScrollContent);
    bottomLayout->addWidget(m_bottomScrollArea);

    dualLayout->addWidget(m_bottomContainer, 1);  // 占比例1

    m_mainLayout->addWidget(dualContainer);
}

void ImageSelectionPanel::clearLayout()
{
    // 清空所有子widget（除了标题）
    while (m_mainLayout->count() > 1) {
        QLayoutItem* item = m_mainLayout->takeAt(1);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    // 重置指针
    m_scrollArea = nullptr;
    m_scrollContent = nullptr;
    m_gridLayout = nullptr;
    m_topContainer = nullptr;
    m_topScrollArea = nullptr;
    m_topScrollContent = nullptr;
    m_topGridLayout = nullptr;
    m_separatorLine = nullptr;
    m_bottomContainer = nullptr;
    m_bottomScrollArea = nullptr;
    m_bottomScrollContent = nullptr;
    m_bottomGridLayout = nullptr;
}

void ImageSelectionPanel::LoadImages(const QString& screenshotPath)
{
    ClearImages();
    m_screenshotPath = screenshotPath;

    // 设置为单区域模式
    if (m_isDualMode) {
        setupSingleModeUI();
    }

    QDir dir(screenshotPath);
    if (!dir.exists()) {
        qWarning() << "Screenshot path does not exist:" << screenshotPath;
        return;
    }

    // 获取所有图像文件
    QStringList filters;
    filters << "*.tiff" << "*.jpg" << "*.jpeg";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Name);

    // 分类：普通图像(.tiff)在前，3D截图(.jpg)在后
    QList<QFileInfo> normalImages;
    QList<QFileInfo> screenshot3DImages;

    for (const QFileInfo& fileInfo : fileList) {
        QString suffix = fileInfo.suffix().toLower();
        if (suffix == "tiff") {
            normalImages.append(fileInfo);
        }
        else if (suffix == "jpg" || suffix == "jpeg") {
            screenshot3DImages.append(fileInfo);
        }
    }

    // 合并列表：普通图像在前，3D截图在后
    QFileInfoList sortedList = normalImages + screenshot3DImages;

    if (sortedList.isEmpty()) {
        qDebug() << "No images found in:" << screenshotPath;
        return;
    }

    int row = 0;
    int col = 0;

    for (const QFileInfo& fileInfo : sortedList) {
        DisplayTiffWidget* tiffWidget = new DisplayTiffWidget(m_scrollContent);

        // 存储图片路径以便显示
        tiffWidget->setProperty("imagePath", fileInfo.absoluteFilePath());

        // 设置编号（从1开始）
        int index = m_imageItems.size() + 1;
        tiffWidget->SetCheckBoxIndex(index);

        // 判断是否为普通图像
        bool isNormal = (fileInfo.suffix().toLower() == "tiff");

        // 存储图像项信息
        ImageItem item;
        item.widget = tiffWidget;
        item.filePath = fileInfo.absoluteFilePath();
        item.isNormalImage = isNormal;
        item.initiallyChecked = isNormal; // 普通图像默认选中，3D截图默认不选中
        item.pathIndex = 0;
        m_imageItems.append(item);

        // 添加到网格布局（2列）
        m_gridLayout->addWidget(tiffWidget, row, col);

        // 连接复选框状态改变信号
        QCheckBox* checkBox = tiffWidget->findChild<QCheckBox*>("CheckBox_TiffIndex");
        if (checkBox) {
            // 设置初始选中状态
            checkBox->setChecked(item.initiallyChecked);

            // 连接信号
            connect(checkBox, &QCheckBox::stateChanged,
                this, &ImageSelectionPanel::onCheckBoxStateChanged);
        }

        col++;
        if (col >= 2) {
            col = 0;
            row++;
        }
    }

    // 延迟显示图片，等待布局完成
    QTimer::singleShot(0, this, [this]() {
        for (const ImageItem& item : m_imageItems) {
            QString imagePath = item.widget->property("imagePath").toString();
            if (!imagePath.isEmpty()) {
                item.widget->ShowTiffPixmap(imagePath);
            }
        }
        });

    qDebug() << "Loaded" << m_imageItems.size() << "images from:" << screenshotPath;
}

void ImageSelectionPanel::LoadMultiPathImages(const QStringList& screenshotPaths, const QStringList& pathLabels)
{
    // 检查是否需要重新加载（缓存机制）
    QString currentPathsKey = screenshotPaths.join("|");
    if (currentPathsKey == m_lastPathsKey && m_isDualMode && m_imageItems.size() > 0) {
        qDebug() << "Using cached image selection panel, no reload needed";
        return;
    }

    ClearImages();
    m_screenshotPaths = screenshotPaths;
    m_pathLabels = pathLabels;

    if (screenshotPaths.size() != pathLabels.size()) {
        qWarning() << "Screenshot paths and labels count mismatch";
        return;
    }

    if (screenshotPaths.size() != 2) {
        qWarning() << "LoadMultiPathImages requires exactly 2 paths";
        return;
    }

    // 设置为双眼模式
    if (!m_isDualMode) {
        setupDualModeUI();
    }

    // 加载第一个路径的图像到上半部分
    LoadImagesIntoGrid(screenshotPaths[1], m_topGridLayout, m_topScrollArea);

    // 加载第二个路径的图像到下半部分
    LoadImagesIntoGrid(screenshotPaths[0], m_bottomGridLayout, m_bottomScrollArea);

    // 更新缓存键
    m_lastPathsKey = currentPathsKey;

    qDebug() << "Loaded images from" << screenshotPaths.size() << "paths in dual mode";
}

void ImageSelectionPanel::LoadImagesIntoGrid(const QString& screenshotPath,
    QGridLayout* gridLayout,
    QScrollArea* scrollArea)
{
    QDir dir(screenshotPath);
    if (!dir.exists()) {
        qWarning() << "Screenshot path does not exist:" << screenshotPath;
        return;
    }

    // 获取所有图像文件
    QStringList filters;
    filters << "*.tiff" << "*.jpg" << "*.jpeg";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Name);

    // 分类：普通图像(.tiff)在前，3D截图(.jpg)在后
    QList<QFileInfo> normalImages;
    QList<QFileInfo> screenshot3DImages;

    for (const QFileInfo& fileInfo : fileList) {
        QString suffix = fileInfo.suffix().toLower();
        if (suffix == "tiff") {
            normalImages.append(fileInfo);
        }
        else if (suffix == "jpg" || suffix == "jpeg") {
            screenshot3DImages.append(fileInfo);
        }
    }

    // 合并列表：普通图像在前，3D截图在后
    QFileInfoList sortedList = normalImages + screenshot3DImages;

    if (sortedList.isEmpty()) {
        qDebug() << "No images found in:" << screenshotPath;
        return;
    }

    // 确定路径索引
    int pathIndex = -1;
    for (int i = 0; i < m_screenshotPaths.size(); ++i) {
        if (screenshotPath == m_screenshotPaths[i]) {
            pathIndex = i;
            break;
        }
    }

    QWidget* parentWidget = gridLayout->parentWidget();
    int row = 0;
    int col = 0;

    for (const QFileInfo& fileInfo : sortedList) {
        DisplayTiffWidget* tiffWidget = new DisplayTiffWidget(parentWidget);

        // 存储图片路径
        tiffWidget->setProperty("imagePath", fileInfo.absoluteFilePath());

        // 设置编号
        int index = m_imageItems.size() + 1;
        tiffWidget->SetCheckBoxIndex(index);

        // 判断是否为普通图像
        bool isNormal = (fileInfo.suffix().toLower() == "tiff");

        // 存储图像项信息
        ImageItem item;
        item.widget = tiffWidget;
        item.filePath = fileInfo.absoluteFilePath();
        item.isNormalImage = isNormal;
        item.initiallyChecked = isNormal;
        item.recordPath = screenshotPath;
        item.pathLabel = (pathIndex >= 0 && pathIndex < m_pathLabels.size()) ? m_pathLabels[pathIndex] : "";
        item.pathIndex = pathIndex;
        m_imageItems.append(item);

        // 添加到网格布局
        gridLayout->addWidget(tiffWidget, row, col);

        // 连接复选框
        QCheckBox* checkBox = tiffWidget->findChild<QCheckBox*>("CheckBox_TiffIndex");
        if (checkBox) {
            checkBox->setChecked(item.initiallyChecked);
            connect(checkBox, &QCheckBox::stateChanged,
                this, &ImageSelectionPanel::onCheckBoxStateChanged);
        }

        col++;
        if (col >= 2) {
            col = 0;
            row++;
        }
    }

    // 延迟显示图片
    QTimer::singleShot(0, this, [this, pathIndex]() {
        for (const ImageItem& item : m_imageItems) {
            if (item.pathIndex == pathIndex) {
                QString imagePath = item.widget->property("imagePath").toString();
                if (!imagePath.isEmpty()) {
                    item.widget->ShowTiffPixmap(imagePath);
                }
            }
        }
        });
}

void ImageSelectionPanel::CleanupAndReset(const QStringList& pathsToClean)
{
    // 1. 清空图像选择面板
    ClearImages();

    // 2. 只删除指定路径下的.tiff图像文件（保留.jpg文件）
    DeleteTiffImagesInPaths(pathsToClean);

    qDebug() << "Cleaned up and reset for paths:" << pathsToClean;
}

QString ImageSelectionPanel::ExtractRecordPathFromImagePath(const QString& imagePath) const
{
    // 从图像路径中提取记录路径
    for (const QString& screenshotPath : m_screenshotPaths) {
        if (imagePath.startsWith(screenshotPath)) {
            return screenshotPath;
        }
    }

    // 单路径模式
    if (!m_screenshotPath.isEmpty() && imagePath.startsWith(m_screenshotPath)) {
        return m_screenshotPath;
    }

    return QString();
}

void ImageSelectionPanel::DeleteTiffImagesInPaths(const QStringList& paths)
{
    for (const QString& path : paths) {
        QDir dir(path);
        if (!dir.exists()) {
            continue;
        }

        // 只删除.tiff图像文件（保留.jpg和.jpeg文件）
        QStringList filters;
        filters << "*.tiff";  // 只删除.tiff文件
        QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files);

        for (const QFileInfo& fileInfo : fileList) {
            QFile file(fileInfo.absoluteFilePath());
            if (file.remove()) {
                qDebug() << "Deleted tiff image file:" << fileInfo.absoluteFilePath();
            }
            else {
                qWarning() << "Failed to delete tiff image file:" << fileInfo.absoluteFilePath();
            }
        }
    }
}

void ImageSelectionPanel::ClearImages()
{
    // 清除所有widget
    for (const ImageItem& item : m_imageItems) {
        if (item.widget) {
            if (m_gridLayout) {
                m_gridLayout->removeWidget(item.widget);
            }
            if (m_topGridLayout) {
                m_topGridLayout->removeWidget(item.widget);
            }
            if (m_bottomGridLayout) {
                m_bottomGridLayout->removeWidget(item.widget);
            }
            delete item.widget;
        }
    }
    m_imageItems.clear();
}

QStringList ImageSelectionPanel::GetSelectedImagePaths() const
{
    QStringList selectedPaths;

    for (const ImageItem& item : m_imageItems) {
        QCheckBox* checkBox = item.widget->findChild<QCheckBox*>("CheckBox_TiffIndex");
        if (checkBox && checkBox->isChecked()) {
            selectedPaths.append(item.filePath);
        }
    }

    return selectedPaths;
}

QStringList ImageSelectionPanel::GetDeselectedNormalImages() const
{
    QStringList deselectedPaths;

    for (const ImageItem& item : m_imageItems) {
        // 只处理普通图像(.tiff)
        if (item.isNormalImage) {
            QCheckBox* checkBox = item.widget->findChild<QCheckBox*>("CheckBox_TiffIndex");
            if (checkBox) {
                // 初始选中但现在未选中的
                if (item.initiallyChecked && !checkBox->isChecked()) {
                    deselectedPaths.append(item.filePath);
                }
            }
        }
    }

    return deselectedPaths;
}

bool ImageSelectionPanel::is3DScreenshot(const QString& filePath) const
{
    QString suffix = filePath.toLower();
    return suffix.endsWith(".jpg") || suffix.endsWith(".jpeg");
}

void ImageSelectionPanel::onCheckBoxStateChanged()
{
    QCheckBox* checkBox = qobject_cast<QCheckBox*>(sender());
    if (!checkBox) return;

    // 查找对应的图像路径
    for (const ImageItem& item : m_imageItems) {
        QCheckBox* itemCheckBox = item.widget->findChild<QCheckBox*>("CheckBox_TiffIndex");
        if (itemCheckBox == checkBox) {
            emit imageSelectionChanged(item.filePath, checkBox->isChecked());
            break;
        }
    }
}

QRect ImageSelectionPanel::GetImageSelectionPanelRect() const
{
    return QRect();
    if (m_imageItems.isEmpty())
        return QRect();
    QImageReader reader(m_imageItems[0].filePath);
    if (!reader.canRead())
        return QRect();

    static QRect rect = reader.read().rect();

    rect.setTop(rect.top() + 100);
    rect.setHeight(rect.height() - 100);

    if (!rect.isValid())
    {
        rect = reader.read().rect();
    }

    return rect;
}