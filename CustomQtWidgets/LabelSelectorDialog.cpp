#pragma execution_character_set("utf-8")

#include "LabelSelectorDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QPushButton>
#include <QTextEdit>
#include <QButtonGroup>
#include <QLabel>
#include <QMessageBox>
#include <QFile>
#include <QDir>
#include <QRegularExpression>
#include <QFileInfo>
#include <QLineEdit>
#include <QAbstractButton>

static const int TAG_BUTTON_WIDTH = 155;
static const int TAG_MAX_LENGTH = 10;

// 支持中英文逗号、句号、分号作为分隔符
static QStringList splitBySeparators(const QString& text)
{
    QString temp = text;
    // 把中文分隔符统一替换为英文逗号
    temp.replace(QString("，"), QString(","));
    temp.replace(QString("。"), QString(","));
    temp.replace(QString("；"), QString(","));
    temp.replace(QString("."), QString(","));
    temp.replace(QString(";"), QString(","));

    QStringList result = temp.split(QString(","), Qt::SkipEmptyParts);
    for (int i = 0; i < result.size(); ++i) {
        result[i] = result[i].trimmed();
    }
    result.removeAll(QString(""));
    return result;
}

LabelSelectorDialog::LabelSelectorDialog(QWidget* parent)
    : QDialog(parent)
    , m_tagButtonGroup(new QButtonGroup(this))
    , m_tagsGridLayout(nullptr)
    , m_tagsContainer(nullptr)
    , m_scrollArea(nullptr)
    , m_resultEdit(nullptr)
    , m_addTagBtn(nullptr)
    , m_deleteTagBtn(nullptr)
    , m_confirmBtn(nullptr)
    , m_nextButtonId(0)
    , m_isUpdating(false)
{
    setWindowTitle(tr("选择备注标签"));
    setFixedSize(688, 400);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setupUI();
    //loadLabelsFromFile();
}

LabelSelectorDialog::~LabelSelectorDialog()
{
}

void LabelSelectorDialog::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(16, 16, 16, 16);

    QLabel* titleLabel = new QLabel(tr("请选择备注标签（可多选）"));
    titleLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #f0f0f0;");
    mainLayout->addWidget(titleLabel);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setStyleSheet("QScrollArea { background-color: transparent; border: none; }");

    m_tagsContainer = new QWidget();
    m_tagsContainer->setStyleSheet("background-color: transparent;");
    m_tagsGridLayout = new QGridLayout(m_tagsContainer);
    m_tagsGridLayout->setSpacing(10);
    m_tagsGridLayout->setContentsMargins(4, 4, 4, 4);
    m_tagsGridLayout->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    m_scrollArea->setWidget(m_tagsContainer);
    mainLayout->addWidget(m_scrollArea, 1);

    QLabel* resultLabel = new QLabel(tr("备注内容:"));
    resultLabel->setStyleSheet("QLabel { color: #a0a0a0; font-size: 13px; }");

    m_resultEdit = new QTextEdit(this);
    m_resultEdit->setPlaceholderText(tr("选中的标签将显示在这里，也可输入自定义内容..."));
    m_resultEdit->setFixedHeight(80);
    m_resultEdit->setStyleSheet(
        "QTextEdit {"
        "   color: #f0f0f0;"
        "   background-color: #3f3f3f;"
        "   border: 1px solid #4c4d54;"
        "   border-radius: 6px;"
        "   padding: 8px 12px;"
        "   font-size: 13px;"
        "}"
        "QTextEdit:focus {"
        "   border: 1px solid #2d99a1;"
        "   background-color: #454545;"
        "}"
    );
    connect(m_resultEdit, &QTextEdit::textChanged, this, &LabelSelectorDialog::onResultEditChanged);

    QVBoxLayout* resultLayout = new QVBoxLayout();
    resultLayout->setSpacing(4);
    resultLayout->setContentsMargins(0, 4, 0, 0);
    resultLayout->addWidget(resultLabel);
    resultLayout->addWidget(m_resultEdit);
    mainLayout->addLayout(resultLayout);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);
    btnLayout->addStretch();

    m_deleteTagBtn = new QPushButton(tr("删除标签"), this);
    m_deleteTagBtn->setCursor(Qt::PointingHandCursor);
    m_deleteTagBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #ff6b6b;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 6px;"
        "   padding: 8px 18px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #e05555; }"
        "QPushButton:pressed { background-color: #c94444; }"
    );
    connect(m_deleteTagBtn, &QPushButton::clicked, this, &LabelSelectorDialog::onDeleteTagClicked);

    m_confirmBtn = new QPushButton(tr("确定"), this);
    m_confirmBtn->setCursor(Qt::PointingHandCursor);
    m_confirmBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #2d99a1;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 6px;"
        "   padding: 8px 24px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #248a91; }"
        "QPushButton:pressed { background-color: #1e757c; }"
    );
    connect(m_confirmBtn, &QPushButton::clicked, this, &LabelSelectorDialog::onConfirmClicked);

    btnLayout->addWidget(m_deleteTagBtn);
    btnLayout->addWidget(m_confirmBtn);
    mainLayout->addLayout(btnLayout);

    setStyleSheet("QDialog { background-color: #2b2b2b; border-radius: 8px; }");
}

void LabelSelectorDialog::syncResultEditFromTags()
{
    if (m_isUpdating) return;
    m_isUpdating = true;

    QStringList tags;
    for (int id : m_selectedMap.keys()) {
        if (m_selectedMap[id]) {
            tags.append(m_tagMap[id]);
        }
    }

    m_resultEdit->blockSignals(true);
    m_resultEdit->setPlainText(tags.join(","));
    m_resultEdit->blockSignals(false);

    m_isUpdating = false;
}

void LabelSelectorDialog::onResultEditChanged()
{
    if (m_isUpdating) return;
    m_isUpdating = true;

    QString text = m_resultEdit->toPlainText();
    // 使用支持多分隔符的函数
    QStringList parts = splitBySeparators(text);
    QSet<QString> textTags;
    for (const QString& part : parts) {
        if (!part.isEmpty()) {
            textTags.insert(part);
        }
    }

    for (int id : m_tagMap.keys()) {
        QString tagText = m_tagMap[id];
        bool shouldBeChecked = textTags.contains(tagText);
        if (m_selectedMap[id] != shouldBeChecked) {
            m_selectedMap[id] = shouldBeChecked;
            QAbstractButton* btn = m_tagButtonGroup->button(id);
            if (btn) {
                btn->blockSignals(true);
                btn->setChecked(shouldBeChecked);
                applyTagButtonStyle(btn, shouldBeChecked);
                btn->blockSignals(false);
            }
        }
    }

    m_isUpdating = false;
}

void LabelSelectorDialog::loadLabelsFromFile()
{
    m_allLabels.clear();

    QFile file("../conf/labels.xml");
    if (!file.exists()) {
        return;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QString content = QString::fromUtf8(data);
    QRegularExpression re(QString("<label>([^<]+)</label>"));
    QRegularExpressionMatchIterator it = re.globalMatch(content);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        QString label = match.captured(1).trimmed();
        if (!label.isEmpty() && !m_allLabels.contains(label)) {
            m_allLabels.append(label);
        }
    }
}

void LabelSelectorDialog::saveLabelsToFile()
{
    QDir dir;
    dir.mkpath(QFileInfo("../conf/labels.xml").absolutePath());

    QFile file("../conf/labels.xml");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QString xmlContent = QString("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    xmlContent += QString("<labels>\n");
    for (const QString& label : m_allLabels) {
        QString escaped = label;
        escaped.replace(QString("&"), QString("&amp;"));
        escaped.replace(QString("<"), QString("&lt;"));
        escaped.replace(QString(">"), QString("&gt;"));
        xmlContent += QString("    <label>%1</label>\n").arg(escaped);
    }
    xmlContent += QString("</labels>\n");

    file.write(xmlContent.toUtf8());
    file.close();
}

void LabelSelectorDialog::setSelectedLabels(const QString& commaSeparatedLabels)
{
    for (int id : m_selectedMap.keys()) {
        m_selectedMap[id] = false;
    }

    // 使用支持多分隔符的函数解析
    QStringList parts = splitBySeparators(commaSeparatedLabels);

    refreshTagDisplay();

    for (int id : m_tagMap.keys()) {
        if (parts.contains(m_tagMap[id])) {
            m_selectedMap[id] = true;
            QAbstractButton* btn = m_tagButtonGroup->button(id);
            if (btn) {
                btn->setChecked(true);
            }
        }
    }

    m_resultEdit->setPlainText(commaSeparatedLabels);
}

QString LabelSelectorDialog::getSelectedLabels() const
{
    return m_resultEdit->toPlainText().trimmed();
}

void LabelSelectorDialog::clearTagButtons()
{
    delete m_tagButtonGroup;
    m_tagButtonGroup = nullptr;

    QLayoutItem* item;
    while ((item = m_tagsGridLayout->takeAt(0)) != nullptr) {
        QWidget* w = item->widget();
        if (w) {
            delete w;
        }
        delete item;
    }

    m_tagMap.clear();
    m_selectedMap.clear();
    m_nextButtonId = 0;

    m_tagButtonGroup = new QButtonGroup(this);
    m_tagButtonGroup->setExclusive(false);
}

void LabelSelectorDialog::refreshTagDisplay()
{
    clearTagButtons();

    int colCount = 4;
    int row = 0, col = 0;

    for (const QString& label : m_allLabels) {
        if (label.isEmpty()) continue;
        createTagButton(label, false);
    }

    for (int id : m_tagMap.keys()) {
        QAbstractButton* btn = m_tagButtonGroup->button(id);
        if (btn) {
            m_tagsGridLayout->addWidget(btn, row, col);
            col++;
            if (col >= colCount) {
                col = 0;
                row++;
            }
        }
    }

    QPushButton* addBtn = new QPushButton(tr("+"), m_tagsContainer);
    addBtn->setToolTip(tr("添加新标签"));
    addBtn->setCursor(Qt::PointingHandCursor);
    addBtn->setFixedSize(TAG_BUTTON_WIDTH, 34);
    addBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: transparent;"
        "   color: #2d99a1;"
        "   border: 1px dashed #2d99a1;"
        "   border-radius: 17px;"
        "   padding: 4px 12px;"
        "   font-size: 18px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #2d99a1;"
        "   color: white;"
        "   border: 1px solid #2d99a1;"
        "}"
    );
    connect(addBtn, &QPushButton::clicked, this, &LabelSelectorDialog::onAddTagClicked);
    m_tagsGridLayout->addWidget(addBtn, row, col);
}

void LabelSelectorDialog::createTagButton(const QString& text, bool checked)
{
    QPushButton* btn = new QPushButton(text, m_tagsContainer);
    btn->setCheckable(true);
    btn->setChecked(checked);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedSize(TAG_BUTTON_WIDTH, 34);

    int id = m_nextButtonId++;
    m_tagButtonGroup->addButton(btn, id);
    m_tagMap[id] = text;
    m_selectedMap[id] = checked;

    applyTagButtonStyle(btn, checked);

    connect(btn, &QPushButton::toggled, this, [=](bool isChecked) {
        m_selectedMap[id] = isChecked;
        applyTagButtonStyle(btn, isChecked);
        syncResultEditFromTags();
        });
}

void LabelSelectorDialog::applyTagButtonStyle(QAbstractButton* btn, bool checked)
{
    if (checked) {
        btn->setStyleSheet(
            "QPushButton {"
            "   background-color: #2d99a1;"
            "   color: white;"
            "   border: 1px solid #2d99a1;"
            "   border-radius: 17px;"
            "   padding: 4px 12px;"
            "   font-size: 13px;"
            "}"
            "QPushButton:hover {"
            "   background-color: #35b5be;"
            "   color: white;"
            "   border: 1px solid #35b5be;"
            "   border-radius: 17px;"
            "   padding: 4px 12px;"
            "   font-size: 13px;"
            "}"
        );
    }
    else {
        btn->setStyleSheet(
            "QPushButton {"
            "   background-color: #3f3f3f;"
            "   color: #a0a0a0;"
            "   border: 1px solid #4c4d54;"
            "   border-radius: 17px;"
            "   padding: 4px 12px;"
            "   font-size: 13px;"
            "}"
            "QPushButton:hover {"
            "   background-color: #4a4a4a;"
            "   color: #2d99a1;"
            "   border: 1px solid #2d99a1;"
            "   border-radius: 17px;"
            "   padding: 4px 12px;"
            "   font-size: 13px;"
            "}"
        );
    }
}

void LabelSelectorDialog::onAddTagClicked()
{
    QDialog inputDlg(this);
    inputDlg.setWindowTitle(tr("添加新标签"));
    inputDlg.setFixedSize(360, 150);
    inputDlg.setWindowFlags(inputDlg.windowFlags() & ~Qt::WindowContextHelpButtonHint);

    QVBoxLayout* layout = new QVBoxLayout(&inputDlg);
    layout->setSpacing(12);
    layout->setContentsMargins(16, 16, 16, 16);

    QLabel* lbl = new QLabel(tr("请输入标签名称（最多%1个字符）:").arg(TAG_MAX_LENGTH), &inputDlg);
    lbl->setStyleSheet("QLabel { color: #f0f0f0; font-size: 13px; }");

    QLineEdit* edit = new QLineEdit(&inputDlg);
    edit->setMaxLength(TAG_MAX_LENGTH);
    edit->setPlaceholderText(tr("例如：黄斑水肿"));
    edit->setStyleSheet(
        "QLineEdit {"
        "   color: #f0f0f0;"
        "   background-color: #3f3f3f;"
        "   border: 1px solid #4c4d54;"
        "   border-radius: 6px;"
        "   padding: 8px 12px;"
        "   font-size: 13px;"
        "}"
        "QLineEdit:focus {"
        "   border: 1px solid #2d99a1;"
        "   background-color: #454545;"
        "}"
    );

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    QPushButton* okBtn = new QPushButton(tr("确定"), &inputDlg);
    okBtn->setCursor(Qt::PointingHandCursor);
    okBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #2d99a1;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 6px;"
        "   padding: 8px 24px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #248a91; }"
        "QPushButton:pressed { background-color: #1e757c; }"
    );

    QPushButton* cancelBtn = new QPushButton(tr("取消"), &inputDlg);
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #4c4d54;"
        "   color: #f0f0f0;"
        "   border: none;"
        "   border-radius: 6px;"
        "   padding: 8px 24px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #5a5b63; }"
        "QPushButton:pressed { background-color: #3a3b42; }"
    );

    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);

    layout->addWidget(lbl);
    layout->addWidget(edit);
    layout->addLayout(btnLayout);

    inputDlg.setStyleSheet("QDialog { background-color: #2b2b2b; }");

    connect(okBtn, &QPushButton::clicked, &inputDlg, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, &inputDlg, &QDialog::reject);

    if (inputDlg.exec() != QDialog::Accepted) {
        return;
    }

    QString newTag = edit->text().trimmed();
    if (newTag.isEmpty()) {
        return;
    }

    if (newTag.length() > TAG_MAX_LENGTH) {
        QMessageBox::warning(this, tr("提示"),
            tr("标签名称不能超过%1个字符").arg(TAG_MAX_LENGTH));
        return;
    }

    if (m_allLabels.contains(newTag)) {
        QMessageBox::information(this, tr("提示"), tr("该标签已存在"));
        for (int id : m_tagMap.keys()) {
            if (m_tagMap[id] == newTag) {
                QAbstractButton* btn = m_tagButtonGroup->button(id);
                if (btn) {
                    btn->setChecked(true);
                    m_selectedMap[id] = true;
                }
                break;
            }
        }
        syncResultEditFromTags();
        return;
    }

    m_allLabels.append(newTag);
    saveLabelsToFile();

    refreshTagDisplay();
    for (int id : m_tagMap.keys()) {
        if (m_tagMap[id] == newTag) {
            QAbstractButton* btn = m_tagButtonGroup->button(id);
            if (btn) {
                btn->setChecked(true);
                m_selectedMap[id] = true;
            }
            break;
        }
    }
    syncResultEditFromTags();
}

void LabelSelectorDialog::onDeleteTagClicked()
{
    QStringList selectedTags;
    for (int id : m_selectedMap.keys()) {
        if (m_selectedMap[id]) {
            selectedTags.append(m_tagMap[id]);
        }
    }

    if (selectedTags.isEmpty()) {
        QMessageBox::warning(this, tr("提示"), tr("请先选中要删除的标签"));
        return;
    }

    QDialog confirmDlg(this);
    confirmDlg.setWindowTitle(tr("确认删除"));
    confirmDlg.setFixedSize(360, 150);
    confirmDlg.setWindowFlags(confirmDlg.windowFlags() & ~Qt::WindowContextHelpButtonHint);

    QVBoxLayout* layout = new QVBoxLayout(&confirmDlg);
    layout->setSpacing(16);
    layout->setContentsMargins(20, 20, 20, 20);

    QLabel* lbl = new QLabel(tr("确定要删除选中的 %1 个标签吗？此操作不可撤销。").arg(selectedTags.size()), &confirmDlg);
    lbl->setStyleSheet("QLabel { color: #f0f0f0; font-size: 13px; }");
    lbl->setWordWrap(true);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    QPushButton* yesBtn = new QPushButton(tr("确定"), &confirmDlg);
    yesBtn->setCursor(Qt::PointingHandCursor);
    yesBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #ff6b6b;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 6px;"
        "   padding: 8px 24px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #e05555; }"
        "QPushButton:pressed { background-color: #c94444; }"
    );

    QPushButton* noBtn = new QPushButton(tr("取消"), &confirmDlg);
    noBtn->setCursor(Qt::PointingHandCursor);
    noBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #4c4d54;"
        "   color: #f0f0f0;"
        "   border: none;"
        "   border-radius: 6px;"
        "   padding: 8px 24px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover { background-color: #5a5b63; }"
        "QPushButton:pressed { background-color: #3a3b42; }"
    );

    btnLayout->addWidget(yesBtn);
    btnLayout->addWidget(noBtn);

    layout->addWidget(lbl);
    layout->addLayout(btnLayout);

    confirmDlg.setStyleSheet("QDialog { background-color: #2b2b2b; }");

    connect(yesBtn, &QPushButton::clicked, &confirmDlg, &QDialog::accept);
    connect(noBtn, &QPushButton::clicked, &confirmDlg, &QDialog::reject);

    if (confirmDlg.exec() != QDialog::Accepted) {
        return;
    }

    for (const QString& tag : selectedTags) {
        m_allLabels.removeAll(tag);
    }

    saveLabelsToFile();
    refreshTagDisplay();

    // 使用支持多分隔符的函数解析备注内容
    QString currentText = m_resultEdit->toPlainText().trimmed();
    QStringList parts = splitBySeparators(currentText);
    QStringList remaining;
    for (const QString& part : parts) {
        if (!selectedTags.contains(part)) {
            remaining.append(part);
        }
    }

    m_resultEdit->blockSignals(true);
    m_resultEdit->setPlainText(remaining.join(","));
    m_resultEdit->blockSignals(false);
}

void LabelSelectorDialog::onConfirmClicked()
{
    QString selected = m_resultEdit->toPlainText().trimmed();
    emit labelsConfirmed(selected);
    accept();
}