#include "PDFPreviewDialog.h"
#include <QPdfPageNavigator>
#include <algorithm>
#include <QMessageBox>
#include <QPageSize>
#include <QDebug>
#include <QFile>

PDFPreviewDialog::PDFPreviewDialog(const QString& pdfPath, QWidget* parent)
    : QDialog(parent), m_pdfPath(pdfPath)
{
    initUI();
    loadPDF();
}

PDFPreviewDialog::~PDFPreviewDialog() {}

void PDFPreviewDialog::initUI()
{
    // 窗口基础设置
    setWindowTitle("PDF预览");
    setMinimumSize(1180, 880);
    setStyleSheet(R"(
        QDialog { background-color: #141414; }
        QPdfView { background-color: #343434; border: 2px solid #4c4d54; border-radius: 8px; }
    )");

    // 主布局：垂直排列按钮+PDF视图
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // 1. 页码信息栏（按钮）
    QHBoxLayout* topLayout = new QHBoxLayout();
    topLayout->addStretch();

    // 确认/取消按钮
    m_confirmBtn = new QPushButton("确认打印", this);
    m_cancelBtn = new QPushButton("取消", this);
    m_confirmBtn->setStyleSheet(R"(
        QPushButton { border-radius: 8px; background: #2d99a1; color: #f0f0f0; min-width: 100px; max-width: 150px; min-height: 30px; }
        QPushButton:hover { background: #37b6bd; }
        QPushButton:disabled { background: #1d2133; color: #585; }
    )");
    m_cancelBtn->setStyleSheet(R"(
        QPushButton { border-radius: 8px; background: #dc3545; color: #f0f0f0; min-width: 100px; max-width: 150px; min-height: 30px; }
        QPushButton:hover { background: #e85d6f; }
    )");
    topLayout->addWidget(m_confirmBtn);
    topLayout->addWidget(m_cancelBtn);

    mainLayout->addLayout(topLayout);

    // 2. PDF渲染视图
    m_pdfView = new QPdfView(this);
    mainLayout->addWidget(m_pdfView);

    // 连接信号槽
    connect(m_confirmBtn, &QPushButton::clicked, this, &PDFPreviewDialog::onConfirm);
    connect(m_cancelBtn, &QPushButton::clicked, this, &PDFPreviewDialog::onCancel);
    connect(&m_pdfDoc, &QPdfDocument::statusChanged, this, &PDFPreviewDialog::updatePageInfo);
}

void PDFPreviewDialog::loadPDF()
{
    // 检查文件是否存在
    if (!QFile::exists(m_pdfPath)) {
        QMessageBox::critical(this, "错误", QString("PDF文件丢失：%1").arg(m_pdfPath));
            reject();
        return;
    }

    // 加载PDF
    QPdfDocument::Error err = m_pdfDoc.load(m_pdfPath);

    if (err != QPdfDocument::Error::None) {
        // 枚举 → 错误字符串映射
        QString errStr;
        switch (err) {
        case QPdfDocument::Error::FileNotFound:
            errStr = "文件不存在";
            break;
        case QPdfDocument::Error::InvalidFileFormat:
            errStr = "无效的PDF文件格式";
            break;
        case QPdfDocument::Error::Unknown:
            errStr = "未知类型的错误";
            break;
        case QPdfDocument::Error::IncorrectPassword:
            errStr = "PDF文件已加密，需要密码解锁";
            break;
        case QPdfDocument::Error::UnsupportedSecurityScheme:
            errStr = "无法解锁此类 PDF 文件";
            break;
        default:
            errStr = QString("未知错误（错误码：%1）").arg(static_cast<int>(err));
            break;
        }

        qWarning() << "加载PDF失败:" << m_pdfPath << ", 错误:" << errStr;
        QMessageBox::critical(this, "PDF加载失败", errStr);
        reject();
        return;
    }

    m_totalPages = m_pdfDoc.pageCount();
    if (m_totalPages == 0) {
        QMessageBox::warning(this, "提示", "PDF无内容");
        reject();
        return;
    }

    // 初始化视图
    m_pdfView->setDocument(&m_pdfDoc);
    m_pdfView->setPageMode(QPdfView::PageMode::MultiPage);
}

void PDFPreviewDialog::onConfirm()
{
    emit confirmPrint(m_pdfPath); // 发送确认打印信号
    accept();
}

void PDFPreviewDialog::onCancel()
{
    reject();
}

void PDFPreviewDialog::updatePageInfo()
{
    /*if (m_totalPages == 0) {
        m_confirmBtn->setEnabled(false);
        return;
    }*/

    auto navigator = m_pdfView->pageNavigator();
    if (!navigator) {
        return;
    }
    
    m_confirmBtn->setEnabled(true);
}