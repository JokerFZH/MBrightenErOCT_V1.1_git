#pragma once
#include <QDialog>
#include <QPdfDocument>
#include <QPdfView>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileInfo>

QT_BEGIN_NAMESPACE
class QPdfDocument;
class QPdfView;
QT_END_NAMESPACE

class PDFPreviewDialog : public QDialog
{
    Q_OBJECT

public:
    // 构造函数：传入PDF路径和父窗口
    explicit PDFPreviewDialog(const QString& pdfPath, QWidget* parent = nullptr);
    ~PDFPreviewDialog();

signals:
    // 确认打印信号：传递PDF路径给原对话框
    void confirmPrint(const QString& pdfPath);

private slots:
    //void onPrevPage();     // 上一页
    //void onNextPage();     // 下一页
    void onConfirm();      // 确认打印
    void onCancel();       // 取消
    void updatePageInfo(); // 更新页码信息

private:
    void initUI();         // 初始化UI
    void loadPDF();        // 加载PDF文件

private:
    QString m_pdfPath;             // 当前预览的PDF路径
    QPdfDocument m_pdfDoc;         // PDF文档对象
    QPdfView* m_pdfView = nullptr; // PDF渲染视图
    QPushButton* m_confirmBtn = nullptr; // 确认打印按钮
    QPushButton* m_cancelBtn = nullptr;  // 取消按钮

    int m_currentPage = 0; // 当前页码
    int m_totalPages = 0;  // 总页数
};
