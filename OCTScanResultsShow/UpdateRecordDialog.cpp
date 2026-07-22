#pragma execution_character_set("utf-8")

#include "UpdateRecordDialog.h"
#include <QFrame>
#include <QGroupBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include "../CustomQtWidgets/LabelSelectorDialog.h"

UpdateRecordDialog::UpdateRecordDialog(QWidget* parent)
    : QDialog(parent)
    , m_labelRecordId(nullptr)
    , m_labelExamId(nullptr)
    , m_labelMode(nullptr)
    , m_labelExamTime(nullptr)
    , m_labelFilePath(nullptr)
    , m_labelRecordIndex(nullptr)
    , m_comboEyeType(nullptr)
    , m_textComment(nullptr)
    , m_btnConfirm(nullptr)
    , m_btnCancel(nullptr)
    , m_labelDialog(nullptr)
    , m_selectedLabels()
{
    this->setAttribute(Qt::WA_OpaquePaintEvent, true);
    this->setAttribute(Qt::WA_NoSystemBackground, false);
    this->setAttribute(Qt::WA_TranslucentBackground, false);
    this->setAttribute(Qt::WA_StyledBackground, true);

    setupUI();
    setupStyle();
}

UpdateRecordDialog::~UpdateRecordDialog()
{
}

void UpdateRecordDialog::setupUI()
{
    this->setWindowTitle(tr("修改记录信息"));
    this->setFixedSize(520, 450);
    this->setWindowFlags(this->windowFlags() | Qt::MSWindowsFixedSizeDialogHint);
    this->setSizeGripEnabled(false);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(20, 16, 20, 16);

    // ========== 标题 ==========
    QLabel* titleLabel = new QLabel(tr("修改当前记录信息"), this);
    titleLabel->setStyleSheet(
        "QLabel {"
        "    color: #2d99a1;"
        "    font-size: 18px;"
        "    font-weight: bold;"
        "    padding-bottom: 4px;"
        "}"
    );
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setFixedHeight(32);
    mainLayout->addWidget(titleLabel);

    // 分隔线
    QFrame* line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("QFrame { color: #4c4d54; }");
    line->setFixedHeight(2);
    mainLayout->addWidget(line);

    // ========== 只读信息组 ==========
    QGroupBox* readOnlyGroup = new QGroupBox(tr("记录信息（只读）"), this);
    readOnlyGroup->setFixedHeight(168);
    readOnlyGroup->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    readOnlyGroup->setStyleSheet(
        "QGroupBox {"
        "    color: #a0a0a0;"
        "    font-size: 13px;"
        "    border: 1px solid #4c4d54;"
        "    border-radius: 6px;"
        "    margin-top: 12px;"
        "    padding-top: 6px;"
        "}"
        "QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    left: 10px;"
        "    padding: 0 5px;"
        "}"
    );

    QGridLayout* readOnlyLayout = new QGridLayout(readOnlyGroup);
    readOnlyLayout->setSpacing(6);
    readOnlyLayout->setContentsMargins(10, 10, 10, 10);
    readOnlyLayout->setColumnStretch(0, 0);
    readOnlyLayout->setColumnStretch(1, 0);
    readOnlyLayout->setColumnStretch(2, 0);
    readOnlyLayout->setColumnStretch(3, 0);
    readOnlyLayout->setColumnMinimumWidth(0, 70);
    readOnlyLayout->setColumnMinimumWidth(1, 170);
    readOnlyLayout->setColumnMinimumWidth(2, 70);
    readOnlyLayout->setColumnMinimumWidth(3, 170);

    auto createReadOnlyRow = [&](const QString& labelText, QLabel*& valueLabel, int row, int col) {
        QLabel* nameLabel = new QLabel(labelText, readOnlyGroup);
        nameLabel->setStyleSheet("QLabel { color: #a0a0a0; font-size: 13px; }");
        nameLabel->setFixedSize(70, 26);

        valueLabel = new QLabel("-", readOnlyGroup);
        valueLabel->setStyleSheet(
            "QLabel {"
            "    color: #f0f0f0;"
            "    font-size: 13px;"
            "    background-color: #2a2a2a;"
            "    border-radius: 4px;"
            "    padding: 4px 8px;"
            "}"
        );
        valueLabel->setFixedSize(155, 26);
        valueLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        readOnlyLayout->addWidget(nameLabel, row, col * 2);
        readOnlyLayout->addWidget(valueLabel, row, col * 2 + 1);
    };

    createReadOnlyRow(tr("记录ID:"), m_labelRecordId, 0, 0);
    createReadOnlyRow(tr("检查ID:"), m_labelExamId, 0, 1);
    createReadOnlyRow(tr("扫描模式:"), m_labelMode, 1, 0);
    createReadOnlyRow(tr("检查时间:"), m_labelExamTime, 1, 1);
    createReadOnlyRow(tr("记录序号:"), m_labelRecordIndex, 2, 0);

    // 文件路径单独占一行
    QLabel* pathNameLabel = new QLabel(tr("文件路径:"), readOnlyGroup);
    pathNameLabel->setStyleSheet("QLabel { color: #a0a0a0; font-size: 13px; }");
    pathNameLabel->setFixedSize(70, 26);

    m_labelFilePath = new QLabel("-", readOnlyGroup);
    m_labelFilePath->setStyleSheet(
        "QLabel {"
        "    color: #f0f0f0;"
        "    font-size: 12px;"
        "    background-color: #2a2a2a;"
        "    border-radius: 4px;"
        "    padding: 4px 8px;"
        "}"
    );
    m_labelFilePath->setFixedSize(380, 26);
    m_labelFilePath->setWordWrap(false);
    m_labelFilePath->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    readOnlyLayout->addWidget(pathNameLabel, 3, 0);
    readOnlyLayout->addWidget(m_labelFilePath, 3, 1, 1, 3);

    mainLayout->addWidget(readOnlyGroup);

    // ========== 可编辑信息组 ==========
    QGroupBox* editableGroup = new QGroupBox(tr("可修改信息"), this);
    editableGroup->setFixedHeight(150);
    editableGroup->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    editableGroup->setStyleSheet(
        "QGroupBox {"
        "    color: #2d99a1;"
        "    font-size: 13px;"
        "    border: 1px solid #2d99a1;"
        "    border-radius: 6px;"
        "    margin-top: 16px;"
        "    padding-top: 4px;"
        "}"
        "QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    left: 10px;"
        "    padding: 0 5px;"
        "}"
    );

    QGridLayout* editableLayout = new QGridLayout(editableGroup);
    editableLayout->setSpacing(0);
    editableLayout->setHorizontalSpacing(8);
    editableLayout->setVerticalSpacing(8);
    editableLayout->setContentsMargins(12, 8, 12, 8);

    // 眼别选择
    QLabel* eyeLabel = new QLabel(tr("眼别:"), editableGroup);
    eyeLabel->setStyleSheet("QLabel { color: #f0f0f0; font-size: 14px; }");
    eyeLabel->setFixedSize(60, 28);
    eyeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_comboEyeType = new QComboBox(editableGroup);
    m_comboEyeType->addItem(tr("左眼"), 0);
    m_comboEyeType->addItem(tr("右眼"), 1);
    m_comboEyeType->setFixedSize(120, 28);
    m_comboEyeType->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_comboEyeType->setStyleSheet(
        "QComboBox {"
        "    color: #f0f0f0;"
        "    background-color: #3f3f3f;"
        "    border: 1px solid #4c4d54;"
        "    border-radius: 4px;"
        "    padding: 4px 8px;"
        "    font-size: 14px;"
        "    min-width: 120px;"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    width: 24px;"
        "}"
        "QComboBox::down-arrow {"
        "    image: url(:/OCTScanResultsShow/Resource/ComboxDown.png);"
        "    width: 12px;"
        "    height: 8px;"
        "}"
        "QComboBox QAbstractItemView {"
        "    background-color: #3f3f3f;"
        "    color: #f0f0f0;"
        "    selection-background-color: #2d99a1;"
        "    border: 1px solid #4c4d54;"
        "}"
    );
    editableLayout->addWidget(eyeLabel, 0, 0);
    editableLayout->addWidget(m_comboEyeType, 0, 1, 1, 3);

    // 备注输入 - 改为只读
    QLabel* commentLabel = new QLabel(tr("备注:"), editableGroup);
    commentLabel->setStyleSheet("QLabel { color: #f0f0f0; font-size: 14px; }");
    commentLabel->setFixedSize(60, 28);
    commentLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_textComment = new QLineEdit(editableGroup);
    m_textComment->setReadOnly(true);
    m_textComment->setPlaceholderText(tr("双击选择标签..."));
    m_textComment->setFixedSize(388, 28);
    m_textComment->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_textComment->setStyleSheet(
        "QLineEdit {"
        "    color: #f0f0f0;"
        "    background-color: #3f3f3f;"
        "    border: 1px solid #4c4d54;"
        "    border-radius: 4px;"
        "    padding: 6px;"
        "    font-size: 13px;"
        "}"
        "QLineEdit:focus {"
        "    border: 1px solid #2d99a1;"
        "}"
    );
    // 安装事件过滤器捕获双击
    m_textComment->installEventFilter(this);

    editableLayout->addWidget(commentLabel, 1, 0);
    editableLayout->addWidget(m_textComment, 1, 1, 1, 3);

    mainLayout->addWidget(editableGroup);

    // ========== 按钮 ==========
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(16);
    btnLayout->addStretch();

    m_btnConfirm = new QPushButton(tr("确定"), this);
    m_btnConfirm->setFixedSize(90, 34);
    m_btnConfirm->setStyleSheet(
        "QPushButton {"
        "    background-color: #2d99a1;"
        "    color: #ffffff;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #35b5be;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #237a80;"
        "}"
    );

    m_btnCancel = new QPushButton(tr("取消"), this);
    m_btnCancel->setFixedSize(90, 34);
    m_btnCancel->setStyleSheet(
        "QPushButton {"
        "    background-color: #4c4d54;"
        "    color: #f0f0f0;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #5a5b63;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #3a3b42;"
        "}"
    );

    btnLayout->addWidget(m_btnConfirm);
    btnLayout->addWidget(m_btnCancel);
    btnLayout->addStretch();

    mainLayout->addLayout(btnLayout);
    mainLayout->addStretch();

    connect(m_btnConfirm, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

void UpdateRecordDialog::setupStyle()
{
    this->setStyleSheet(
        "QDialog {"
        "    background-color: #2b2b2b;"
        "}"
    );
}

bool UpdateRecordDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_textComment&& event->type() == QEvent::MouseButtonRelease) {

        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        // 只处理左键单击
        if (mouseEvent->button() != Qt::LeftButton) {
            return QDialog::eventFilter(watched, event);
        }
        // 懒加载标签对话框
        if (!m_labelDialog) {
            m_labelDialog = new LabelSelectorDialog(this);
        }
        m_labelDialog->loadLabelsFromFile();
        // 设置当前选中的标签
        m_labelDialog->setSelectedLabels(m_textComment->text());

        // 弹出对话框
        if (m_labelDialog->exec() == QDialog::Accepted) {
            QString newLabels = m_labelDialog->getSelectedLabels();
            m_textComment->setText(newLabels);
            m_selectedLabels = newLabels;
        }
        return true;
    }
    return QDialog::eventFilter(watched, event);
}

void UpdateRecordDialog::setRecordData(const ExamRecord& record, const QString& modeName)
{
    m_labelRecordId->setText(QString::number(record.record_id));
    m_labelExamId->setText(QString::number(record.exam_id));
    m_labelMode->setText(modeName);
    m_labelExamTime->setText(record.exam_time.toString("yyyy-MM-dd HH:mm:ss"));
    m_labelRecordIndex->setText(QString::number(record.record_index));

    QString path = record.original_file_path;
    QFontMetrics fm(m_labelFilePath->font());
    QString elidedPath = fm.elidedText(path, Qt::ElideMiddle, 380);
    m_labelFilePath->setText(elidedPath);
    m_labelFilePath->setToolTip(record.original_file_path);

    m_comboEyeType->setCurrentIndex(record.eye_type);

    // 备注从逗号分隔字符串初始化
    m_selectedLabels = record.comment;
    m_textComment->setText(record.comment);
}

int UpdateRecordDialog::getEyeType() const
{
    int index = m_comboEyeType->currentIndex();
    return index;
}

QString UpdateRecordDialog::getComment() const
{
    return m_selectedLabels;
}