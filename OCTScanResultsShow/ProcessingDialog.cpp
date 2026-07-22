#include "ProcessingDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCloseEvent>

ProcessingDialog::ProcessingDialog(QWidget* parent)
    : QDialog(parent)
    , m_pLabelTitle(nullptr)
    , m_pLabelProgress(nullptr)
    , m_pBtnCancel(nullptr)
    , m_pDotTimer(nullptr)
    , m_pDotCount(0)
    , m_ProcessType("处理")
{
    setupUI();

    //将此窗口设为模态窗口
    setModal(true);

    //移除问号按钮，只留下关闭按钮
    setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::CustomizeWindowHint | Qt::WindowCloseButtonHint);

    //启动动画定时器（每500ms更新一次）
    m_pDotTimer = new QTimer(this);
    connect(m_pDotTimer, &QTimer::timeout, this, &ProcessingDialog::on_slotUpdateAnimation);
    m_pDotTimer->start(500);
}

ProcessingDialog::~ProcessingDialog()
{
    if (m_pDotTimer)
    {
        m_pDotTimer->stop();
        delete m_pDotTimer;
        m_pDotTimer = nullptr;
    }
}

void ProcessingDialog::setProgress(double precent)
{
    if(precent < 0.0) precent = 0.0;
    if(precent > 100.0) precent = 100.0;
    if (m_pLabelProgress)
    {
        m_pLabelProgress->setText(QString::fromLocal8Bit("%1%").arg(precent, 0, 'f', 2));
    }
}

void ProcessingDialog::setProcessType(const QString& type)
{
    m_ProcessType = type;
    m_pDotCount = 0;
    on_slotUpdateAnimation();
    
    if (m_pDotTimer && !m_pDotTimer->isActive())
    {
        m_pDotTimer->start(500);
    }
}

void ProcessingDialog::on_slotCancelClicked()
{
    emit signalCancelRequested();
    QTimer::singleShot(100, this, [this]() {
        reject();
    });
}

void ProcessingDialog::closeEvent(QCloseEvent* event)
{
    //点击×关闭窗口，取消正在进行的任务，并关闭窗口
    emit signalCancelRequested();
    QTimer::singleShot(100, this, [this]() {
        close();
    });
    event->ignore();
}

void ProcessingDialog::on_slotUpdateAnimation()
{
    m_pDotCount = (m_pDotCount + 1) % 4;
    //更新动画
    QString dots;
    for (int i = 0; i < m_pDotCount; i++)
    {
        dots += ".";
    }
    m_pLabelTitle->setText(m_ProcessType + QString::fromLocal8Bit("中") + dots);
}

void ProcessingDialog::setupUI()
{
    /*
    if (m_LayDenMode == 0)
    {
        setWindowTitle(QString::fromLocal8Bit("去噪中"));
    }
    else if (m_LayDenMode == 1)
    {
        setWindowTitle(QString::fromLocal8Bit("分层中"));
    }
    */
    setWindowTitle(QString::fromLocal8Bit("数据处理中"));
    setFixedSize(400, 200);

    //创建布局
    QVBoxLayout* pMainLayout = new QVBoxLayout(this);
    pMainLayout->setSpacing(20);
    pMainLayout->setContentsMargins(30, 30, 30, 20);

    //动画标签
    m_pLabelTitle = new QLabel(QString::fromLocal8Bit("处理中."), this);
    m_pLabelTitle->setStyleSheet("QLable {color: #f0f0f0; font-size: 16px; font-weight: bold;}");
    m_pLabelTitle->setAlignment(Qt::AlignCenter);
    //QFont fontAnimation = m_pLabelTitle->font();
    //fontAnimation.setPointSize(14);
    //m_pLabelTitle->setFont(fontAnimation);

    //进度标签
    m_pLabelProgress = new QLabel("0.00%", this);
    m_pLabelProgress->setStyleSheet("QLable {color: #2d99a1; font-size: 24px; font-weight: bold;}");
    m_pLabelProgress->setAlignment(Qt::AlignCenter);
    //QFont fontProgress = m_pLabelProgress->font();
    //fontProgress.setPointSize(18);
    //fontProgress.setBold(true);
    //m_pLabelProgress->setFont(fontProgress);

    //取消按钮
    QHBoxLayout* pBtnLayout = new QHBoxLayout();
    pBtnLayout->addStretch();

    m_pBtnCancel = new QPushButton(QString::fromLocal8Bit("取消"), this);
    m_pBtnCancel->setFixedSize(80, 30);
    m_pBtnCancel->setStyleSheet(R"(
            QPushButton {
                border-radius: 4px;
                background-color: #d9534f;
                color: #ffffff;
                font-size: 14px;
                }
            QPushButton:hover {
                background-color: #c9302c;
                }
            QPushButton:pressed{
                background-color: #ac2925;
                }

            )");
    
    pBtnLayout->addWidget(m_pBtnCancel);

    pMainLayout->addWidget(m_pLabelTitle);
    pMainLayout->addWidget(m_pLabelProgress);
    pMainLayout->addStretch();
    pMainLayout->addLayout(pBtnLayout);

    setLayout(pMainLayout);
    connect(m_pBtnCancel, &QPushButton::clicked, this, &ProcessingDialog::on_slotCancelClicked);
    //窗口样式
    this->setStyleSheet(R"(
            QDialog {
                background-color: #2d2d30;
                border: 2px solid #34b6bd;
                border-radius: 2px;
                }
            QLabel {
                color: #f0f0f0;
                }
                )");
}

