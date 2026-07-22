#include "HistoryPrintDialog.h"
#include "ui_HistoryPrintDialog.h"
#include <QDir>
#include <QUrl>
#include <QTimer>
#include <QFileInfo>
#include <QDateTime>
#include <QMessageBox>
#include <QSizeF>
#include <QDebug>
#include <QPrinter>
#include <QPainter>
#include <QImage>
#include <QPrintDialog>
#include <QPdfDocument>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QDesktopServices>

HistoryPrintDialog::HistoryPrintDialog(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::HistoryPrintDialog())
    , m_pdfFilePaths("")
    , m_selectedPDFPath("")
{
	ui->setupUi(this);
	InitUI();
}

HistoryPrintDialog::~HistoryPrintDialog()
{
    if (ui && ui->tableWidget) {
        ui->tableWidget->clearContents();
        ui->tableWidget->setRowCount(0);
    }
	delete ui;
}

void HistoryPrintDialog::InitUI()
{
    // 设置窗口标题
    setWindowTitle("历史打印");

    // 设置为模态对话框
    setModal(true);

    // 设置对话框背景
    this->setStyleSheet("QDialog#HistoryPrintDialog{background-color:#141414;}");

    ui->searchEdit->setStyleSheet(
        "QLineEdit {"
        "    background-color: #2d2d2d;"
        "    color: #f0f0f0;"
        "    border: 2px solid #4c4d54;"
        "    border-radius: 8px;"
        "    padding: 5px 10px;"
        "    font-size: 14px;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid #2d99a1;"
        "}"
        "QLineEdit::placeholder {"
        "    color: #888888;"
        "}"
    );
    ui->searchEdit->setPlaceholderText("搜索PDF文件...");

    ui->tableWidget->setStyleSheet(
        "QTableWidget"
        "{"
        "    background-color:#343434;"
        "    color:#f0f0f0;"
        "    border:2px solid #4c4d54;"
        "    border-radius:8px;"
        "    gridline-color:#4c4d54;"
        "    outline:0;"
        "}"
        "QTableWidget::item"
        "{"
        "    background-color:#343434;"
        "    color:#f0f0f0;"
        "    padding:8px 5px;"
        "    border-bottom:1px solid #4c4d54;"
        "}"
        "QTableWidget::item:selected"
        "{"
        "    background-color:#2d99a1;"
        "    color:#f0f0f0;"
        "}"
        "QHeaderView"
        "{"
        "    background-color:#2d2d2d;"
        "}"
        "QHeaderView::section"
        "{"
        "    background-color:#2d2d2d;"
        "    color:#f0f0f0;"
        "    padding:8px 5px;"
        "    border:1px solid #4c4d54;"
        "    font-weight:bold;"
        "}"
        "QTableCornerButton::section"
        "{"
        "    background-color:#2d2d2d;"
        "    border:1px solid #4c4d54;"
        "    border-top-left-radius:6px;"
        "}"
        "QTableWidget::verticalHeader::section"
        "{"
        "    background-color:#2d2d2d;"
        "    color:#f0f0f0;"
        "    border:1px solid #4c4d54;"
        "    padding:5px;"
        "}"
        "QTableWidget::verticalHeader::section:selected"
        "{"
        "    background-color:#2d99a1;"
        "}"
    );

    QString btnStyle =
        "QPushButton"
        "{"
        "    border-radius: 8px;"
        "    background-color: #2d99a1;"
        "    color: #f0f0f0;"
        "    font-weight: bold;"
        "    min-width: 100px;"
        "    min-height: 36px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover"
        "{"
        "    border-radius: 8px;"
        "    background-color:#37b6bd;"
        "    color: #f0f0f0;"
        "}"
        "QPushButton:pressed"
        "{"
        "    border-radius: 8px;"
        "    background-color: #134447;"
        "    color: #f0f0f0;"
        "    border:2px solid #34b6bd;"
        "}"
        "QPushButton:disabled"
        "{"
        "    border-radius: 8px;"
        "    background-color: #1d2133;"
        "    color: #58514c;"
        "}";

    ui->btnOk->setStyleSheet(btnStyle);
    ui->btnCancel->setStyleSheet(btnStyle);

    // 设置表格列
    ui->tableWidget->setColumnCount(3);
    ui->tableWidget->setHorizontalHeaderLabels(QStringList() << "文件名" << "修改日期" << "文件大小");

    // 设置表格行为
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidget->horizontalHeader()->setStretchLastSection(true);
    ui->tableWidget->setAlternatingRowColors(false); // 禁用交替行颜色

    // 设置水平表头
    ui->tableWidget->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    ui->tableWidget->horizontalHeader()->setHighlightSections(false);

    // 设置垂直表头（行号区域）
    ui->tableWidget->verticalHeader()->setVisible(true);
    ui->tableWidget->verticalHeader()->setDefaultAlignment(Qt::AlignCenter);
    ui->tableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    ui->tableWidget->verticalHeader()->setFixedWidth(40); // 设置行号列宽度
    ui->tableWidget->verticalHeader()->setHighlightSections(false);

    // 获取表格的角落按钮并设置样式
    QAbstractButton* cornerButton = ui->tableWidget->findChild<QAbstractButton*>();
    if (cornerButton) {
        cornerButton->setStyleSheet(
            "QAbstractButton {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #4c4d54;"
            "    border-top-left-radius: 6px;"
            "}"
            "QAbstractButton:hover {"
            "    background-color: #353535;"
            "}"
        );
    }

    // 设置列宽（根据图片中的比例调整）
    ui->tableWidget->setColumnWidth(0, 380);  // 文件名 - 适当加宽
    ui->tableWidget->setColumnWidth(1, 180);  // 修改日期
    ui->tableWidget->setColumnWidth(2, 120);  // 文件大小 - 适当加宽

    // 设置行高
    ui->tableWidget->verticalHeader()->setDefaultSectionSize(35);

    connect(ui->btnOk, &QPushButton::clicked, this, &HistoryPrintDialog::slotBtnOkClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &HistoryPrintDialog::slotBtnCancelClicked);
    connect(ui->tableWidget, &QTableWidget::itemSelectionChanged, this, &HistoryPrintDialog::slotTableSelectionChanged);
    connect(ui->tableWidget, &QTableWidget::doubleClicked, this, &HistoryPrintDialog::slotShowPDFPreview);
    connect(ui->searchEdit, &QLineEdit::textChanged, this, &HistoryPrintDialog::slotSearchTextChanged);

    // 初始禁用确定按钮（未选择文件时）
    ui->btnOk->setEnabled(false);

    QTimer::singleShot(0, this, [this]() {
        ui->tableWidget->update();
        ui->tableWidget->viewport()->update();
        });
}

void HistoryPrintDialog::setPatientRecord(const ExamRecord& record)
{
    m_record = record;
}

void HistoryPrintDialog::loadPDFFiles()
{
    try {
        if (!loadPDFFilesWithExceptionHandling()) {
            QMessageBox::warning(this, "警告", "加载PDF文件时发生错误！");
        }
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, "错误",
            QString("加载PDF文件发生异常: %1").arg(e.what()));
    }
}

void HistoryPrintDialog::ScanPDFFiles(const QString& dirPath)
{
    ui->tableWidget->setUpdatesEnabled(false);

    QDir dir(dirPath);
    QStringList filters;
    filters << "*.pdf" << "*.PDF";

    // 获取所有PDF文件（按修改时间倒序）
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Time);

    // 添加到表格
    for (const QFileInfo& fileInfo : fileList) {
        int row = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(row);

        // 文件名
        QTableWidgetItem* nameItem = new QTableWidgetItem(fileInfo.fileName());
        nameItem->setToolTip(fileInfo.absoluteFilePath());
        ui->tableWidget->setItem(row, 0, nameItem);

        // 修改日期
        QString dateTimeStr = fileInfo.lastModified().toString("yyyy-MM-dd hh:mm:ss");
        QTableWidgetItem* dateItem = new QTableWidgetItem(dateTimeStr);
        ui->tableWidget->setItem(row, 1, dateItem);

        // 文件大小
        QString sizeStr = FormatFileSize(fileInfo.size());
        QTableWidgetItem* sizeItem = new QTableWidgetItem(sizeStr);
        ui->tableWidget->setItem(row, 2, sizeItem);

        // 存储完整路径和缓存文件名
        m_pdfFilePaths.append(fileInfo.absoluteFilePath());
        m_fileNameCache[row] = fileInfo.fileName();  // 缓存文件名用于搜索

        qDebug() << "找到PDF文件:" << fileInfo.fileName() << ", 大小:" << sizeStr;
    }

    ui->tableWidget->setUpdatesEnabled(true);
    ui->tableWidget->resizeColumnsToContents();

    // 确保文件名列有最小宽度
    if (ui->tableWidget->columnWidth(0) < 200) {
        ui->tableWidget->setColumnWidth(0, 200);
    }

    for (int row = 0; row < ui->tableWidget->rowCount(); ++row) {
        // 设置行高，确保显示一致
        ui->tableWidget->setRowHeight(row, 30);

        // 如果需要自定义行号显示，可以这样设置：
        QTableWidgetItem* verticalHeaderItem = new QTableWidgetItem(QString::number(row + 1));
        verticalHeaderItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setVerticalHeaderItem(row, verticalHeaderItem);
    }

    // 刷新表格视图
    ui->tableWidget->update();
}

QString HistoryPrintDialog::FormatFileSize(qint64 size)
{
    if (size < 1024)
        return QString("%1 B").arg(size);
    else if (size < 1024 * 1024)
        return QString("%1 KB").arg(size / 1024.0, 0, 'f', 2);
    else
        return QString("%1 MB").arg(size / (1024.0 * 1024.0), 0, 'f', 2);
}

bool HistoryPrintDialog::PrintPDFFileOptimized(const QString& pdfPath)
{
    qDebug() << "开始打印PDF:" << pdfPath;

    // 检查文件是否存在
    if (!QFile::exists(pdfPath)) {
        qWarning() << "PDF文件不存在:" << pdfPath;
        return false;
    }

    // 创建打印机对象
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::NativeFormat);

    QPrintDialog printDialog(&printer, this);
    printDialog.setWindowTitle("选择打印机");

    if (printDialog.exec() != QDialog::Accepted) {
        qDebug() << "用户取消打印";
        return false;
    }

    // 设置为横向打印
    printer.setPageOrientation(QPageLayout::Landscape);
    printer.setPageSize(QPageSize::A4);

    // 加载PDF文档
    QPdfDocument pdfDocument;
    QPdfDocument::Error loadError = pdfDocument.load(pdfPath);

    if (loadError != QPdfDocument::Error::None) {
        qWarning() << "加载PDF失败:" << pdfPath << ", 错误:" << loadError;
        return false;
    }

    int pageCount = pdfDocument.pageCount();
    qDebug() << "PDF页数:" << pageCount;

    if (pageCount == 0) {
        qWarning() << "PDF文件没有页面内容";
        return false;
    }

    // 开始打印
    QPainter painter;
    if (!painter.begin(&printer)) {
        qWarning() << "无法开始打印";
        return false;
    }

    // 设置高质量渲染
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.setRenderHint(QPainter::Antialiasing, true);

    bool printSuccess = true;
    for (int i = 0; i < pageCount; ++i) {
        if (i > 0) {
            if (!printer.newPage()) {
                qWarning() << "无法创建新页";
                printSuccess = false;
                break;
            }
        }

        QSizeF pdfPageSize = pdfDocument.pagePointSize(i);
        QRectF printerRect = printer.pageRect(QPrinter::DevicePixel);

        // 计算保持宽高比的缩放比例
        double scaleX = printerRect.width() / pdfPageSize.width();
        double scaleY = printerRect.height() / pdfPageSize.height();
        double scale = qMin(scaleX, scaleY);

        // 计算缩放后的尺寸和居中位置
        double scaledWidth = pdfPageSize.width() * scale;
        double scaledHeight = pdfPageSize.height() * scale;
        double x = printerRect.x() + (printerRect.width() - scaledWidth) / 2;
        double y = printerRect.y() + (printerRect.height() - scaledHeight) / 2;

        QRectF targetRect(x, y, scaledWidth, scaledHeight);

        // +++ 优化：提高渲染分辨率 +++
        QSize renderSize = pdfPageSize.toSize() * 2;
        QImage image = pdfDocument.render(i, renderSize);

        if (image.isNull()) {
            qWarning() << "渲染第" << (i + 1) << "页失败";
            continue;
        }

        // 绘制到打印机
        painter.drawImage(targetRect, image);
        qDebug() << "已打印第" << (i + 1) << "页";
    }

    painter.end();
    qDebug() << "PDF打印完成";
    return printSuccess;
}

bool HistoryPrintDialog::loadPDFFilesWithExceptionHandling()
{
    // 清空表格和列表
    ui->tableWidget->setRowCount(0);
    m_pdfFilePaths.clear();
    m_selectedPDFPath.clear();
    m_fileNameCache.clear();  // 清空缓存

    if (m_record.original_file_path.isEmpty()) {
        QMessageBox::warning(this, "警告", "患者数据路径为空，无法加载历史打印文件！");
        return false;
    }

    // 构建printPDF文件夹路径
    QDir currentDir(m_record.original_file_path);
    QString printPDFPath = currentDir.absoluteFilePath("../printPDF");

    qDebug() << "扫描PDF文件路径:" << printPDFPath;

    // 检查printPDF文件夹是否存在
    QDir pdfDir(printPDFPath);
    if (!pdfDir.exists()) {
        QMessageBox::information(this, "提示",
            QString("历史打印文件夹不存在：\n%1\n\n可能还没有生成过打印文件。").arg(printPDFPath));
        return true;  // 不算错误，正常返回
    }

    // 扫描PDF文件
    ScanPDFFiles(printPDFPath);

    if (m_pdfFilePaths.isEmpty()) {
        QMessageBox::information(this, "提示", "未找到历史打印的PDF文件。");
    }

    return true;
}

void HistoryPrintDialog::slotTableSelectionChanged()
{
    QList<QTableWidgetItem*> selectedItems = ui->tableWidget->selectedItems();

    if (!selectedItems.isEmpty())
    {
        int row = selectedItems.first()->row();
        if (row >= 0 && row < m_pdfFilePaths.size())
        {
            m_selectedPDFPath = m_pdfFilePaths[row];
            ui->btnOk->setEnabled(true);

            qDebug() << "选中PDF文件:" << m_selectedPDFPath;
        }
    }
    else
    {
        m_selectedPDFPath.clear();
        ui->btnOk->setEnabled(false);
    }
}

void HistoryPrintDialog::slotShowPDFPreview(const QModelIndex& index)
{
    // 检查选中有效性
    if (!index.isValid() || index.row() >= m_pdfFilePaths.size()) return;

    QString pdfPath = m_pdfFilePaths[index.row()];

    PDFPreviewDialog previewDlg(pdfPath, this);

    connect(&previewDlg, &PDFPreviewDialog::confirmPrint, this, &HistoryPrintDialog::PrintPDFFileOptimized);

    previewDlg.exec();
}

void HistoryPrintDialog::filterFiles(const QString& filter)
{
    if (filter.isEmpty()) {
        // 显示所有行
        for (int row = 0; row < ui->tableWidget->rowCount(); ++row) {
            ui->tableWidget->setRowHidden(row, false);
        }
        return;
    }

    // 批量更新开始
    ui->tableWidget->setUpdatesEnabled(false);

    for (int row = 0; row < ui->tableWidget->rowCount(); ++row) {
        bool match = false;

        // 检查文件名是否匹配
        if (m_fileNameCache.contains(row)) {
            QString fileName = m_fileNameCache[row];
            match = fileName.contains(filter, Qt::CaseInsensitive);
        }

        ui->tableWidget->setRowHidden(row, !match);
    }

    // 批量更新结束
    ui->tableWidget->setUpdatesEnabled(true);
}

void HistoryPrintDialog::slotSearchTextChanged(const QString& text)
{
    filterFiles(text);
}

void HistoryPrintDialog::slotBtnOkClicked()
{
    if (m_selectedPDFPath.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先选择一个PDF文件！");
        return;
    }

    if (PrintPDFFileOptimized(m_selectedPDFPath)) {
        QMessageBox::information(this, "成功", "PDF文件已发送到打印机！");
        accept();
    }
    else {
        QMessageBox::critical(this, "错误", "打印失败，用户取消打印或打印机故障！");
    }
}

void HistoryPrintDialog::slotBtnCancelClicked()
{
    reject();  // 关闭对话框
}

bool HistoryPrintDialog::PrintPDFFile(const QString& pdfPath)
{
    /*
    qDebug() << "开始打印PDF:" << pdfPath;

    // 检查文件是否存在
    if (!QFile::exists(pdfPath))
    {
        qWarning() << "PDF文件不存在:" << pdfPath;
        return false;
    }

    // 创建打印机对象
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::NativeFormat);  // 使用系统打印机

    // 设置为横向打印
    printer.setPageOrientation(QPageLayout::Landscape);

    // 设置纸张大小为A4
    printer.setPageSize(QPageSize::A4);

    // 加载PDF文档
    QPdfDocument pdfDocument;
    QPdfDocument::Error loadError = pdfDocument.load(pdfPath);

    if (loadError != QPdfDocument::Error::None)
    {
        qWarning() << "加载PDF失败:" << pdfPath << ", 错误:" << loadError;
        return false;
    }

    int pageCount = pdfDocument.pageCount();
    qDebug() << "PDF页数:" << pageCount;

    // 开始打印
    QPainter painter;
    if (!painter.begin(&printer))
    {
        qWarning() << "无法开始打印";
        return false;
    }

    // 设置高质量图像渲染
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 逐页打印
    for (int i = 0; i < pageCount; ++i)
    {
        if (i > 0)
        {
            if (!printer.newPage())
            {
                qWarning() << "无法创建新页";
                painter.end();
                return false;
            }
        }

        // 获取PDF页面尺寸和打印机页面区域
        QSizeF pdfPageSize = pdfDocument.pagePointSize(i);
        QRectF printerRect = printer.pageRect(QPrinter::DevicePixel);

        // 计算保持宽高比的缩放比例
        double scaleX = printerRect.width() / pdfPageSize.width();
        double scaleY = printerRect.height() / pdfPageSize.height();
        double scale = qMin(scaleX, scaleY);  // 使用较小的比例保持宽高比

        // 计算缩放后的尺寸
        double scaledWidth = pdfPageSize.width() * scale;
        double scaledHeight = pdfPageSize.height() * scale;

        // 计算居中位置
        double x = printerRect.x() + (printerRect.width() - scaledWidth) / 2;
        double y = printerRect.y() + (printerRect.height() - scaledHeight) / 2;

        QRectF targetRect(x, y, scaledWidth, scaledHeight);

        // 渲染PDF页面为图像（使用原始PDF尺寸保持质量）
        QImage image = pdfDocument.render(i, pdfPageSize.toSize());

        if (image.isNull())
        {
            qWarning() << "渲染第" << (i + 1) << "页失败";
            continue;
        }

        // 绘制到打印机（自动缩放并居中）
        painter.drawImage(targetRect, image);

        qDebug() << "已打印第" << (i + 1) << "页，位置:" << targetRect;
    }

    painter.end();

    qDebug() << "PDF打印完成";
    return true;
    */
    return PrintPDFFileOptimized(pdfPath);
}