#include "ChangeInfoDialog.h"  
#include "ui_ChangeInfoDialog.h"  
#include "../DBControl/CurContext.h"
#include "../DBControl/DoctorManager.h"
#include "../DBControl/ExamReportManager.h"
#include "../CustomQtWidgets/LabelSelectorDialog.h" 
#include <QMouseEvent>

ChangeInfoDialog::ChangeInfoDialog(QWidget* parent) :BaseDialog(parent),ui(nullptr)
{
	// 设置对话框标题和基本属性
	setDialogTitle("");
	setDialogPosition(QPoint(400, 160));
	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::ChangeInfoDialog();

	// 直接初始化 UI 到当前对话框，
	ui->setupUi(this);  // 
	QPushButton* closeBtn = findChild<QPushButton*>("closeButton");
	if (closeBtn) {
		//closeBtn->hide(); // 隐藏按钮
		delete closeBtn;
	}
	init_Patient_Interface();//页面内容以及信号初始化

	// 初始化数据（原有逻辑保持不变）
	QString newPatientId = ExamReportManager::GetInstance()->generateNewPatientId();
	ui->patientID_edit->setText(newPatientId);

	ui->doctor_comboBox->clear();
	const auto& doctors = DoctorManager::GetInstance()->getDoctorList();
	for (const Doctor& d : doctors) {
		if (d.status == 1)
			ui->doctor_comboBox->addItem(d.name, d.doctor_id); // 显示名, id
	}

	ui->nativePlace_comboBox->addItems(m_nativePlaceList);

	QStringList nationalityList = {
		"中国", "美国", "加拿大", "英国", "法国", "德国", "俄罗斯", "日本", "韩国", "澳大利亚", "新加坡", "其他"
	};
	ui->nationality_comboBox->addItems(nationalityList);
	ui->nationality_comboBox->setCurrentText("中国"); // 默认

	// 初始化日按钮状态（默认年月为当前年1月）
	updateDayButtonsState();
    ui->comment_lineEdit->setReadOnly(true);
    ui->comment_lineEdit->viewport()->installEventFilter(this);
}

ChangeInfoDialog::~ChangeInfoDialog()
{
	if (ui) {
		delete ui;
	}
}

//初始化修改信息
void ChangeInfoDialog::setExamReport(const ExamReport& examReport)
{
    m_originalExamReport = examReport;

    ui->patientID_edit->setText(examReport.patient_id);
    ui->patientID_edit->setReadOnly(true); // 患者ID不允许修改
    ui->patientName_edit->setText(examReport.patient_name);
    ui->identity_edit->setText(examReport.identity_card);
    ui->comment_lineEdit->setText(examReport.comment);

    if (examReport.gender == 0) {
        ui->gender1->setChecked(true); // 假设0代表男
    }
    else {
        ui->gender2->setChecked(true); // 假设1代表女
    }

    QDate birthDate = examReport.birth;
    int birthYear = birthDate.year();
    int birthMonth = birthDate.month();
    int birthDay = birthDate.day();

    // 1. 更新输入框
    ui->year_Edit->setText(QString::number(birthYear));
    ui->month->setText(QString::number(birthMonth));
    ui->day->setText(QString::number(birthDay));

    // 2. 同步年份按钮选中状态
    // 遍历所有年份按钮，找到与生日年份匹配的按钮并高亮
    for (int pageIdx = 0; pageIdx < ui->year_stackedWidget_2->count(); ++pageIdx) {
        QWidget* page = ui->year_stackedWidget_2->widget(pageIdx);
        if (!page) continue;
        QList<QPushButton*> yearButtons = page->findChildren<QPushButton*>();
        for (QPushButton* btn : yearButtons) {
            if (btn->text().toInt() == birthYear) {
                // 切换到对应页面
                ui->year_stackedWidget_2->setCurrentIndex(pageIdx);
                // 取消上一个选中按钮的样式
                if (m_selectedYearButton) {
                    m_selectedYearButton->setStyleSheet(buttonStyle);
                }
                // 高亮当前按钮
                m_selectedYearButton = btn;
                btn->setStyleSheet(buttonStyle + "QPushButton { border: 2px solid #2d99a1; }");
                break;
            }
        }
    }

    // 3. 同步月份按钮选中状态
    QList<QPushButton*> monthButtons = ui->frame_month->findChildren<QPushButton*>();
    for (QPushButton* btn : monthButtons) {
        if (btn->text().toInt() == birthMonth) {
            if (m_selectedMonthButton) {
                m_selectedMonthButton->setStyleSheet(buttonStyle);
            }
            m_selectedMonthButton = btn;
            btn->setStyleSheet(buttonStyle + "QPushButton { border: 2px solid #2d99a1; }");
            break;
        }
    }

    // 4. 先更新日期按钮状态（根据年月过滤有效日期），再同步选中状态
    updateDayButtonsState();
    QList<QPushButton*> dayButtons = ui->frame_day->findChildren<QPushButton*>();
    for (QPushButton* btn : dayButtons) {
        if (btn->text().toInt() == birthDay && btn->isEnabled()) { // 确保按钮有效
            if (m_selectedDayButton) {
                m_selectedDayButton->setStyleSheet(buttonStyle);
            }
            m_selectedDayButton = btn;
            btn->setStyleSheet(buttonStyle + "QPushButton { border: 2px solid #2d99a1; }");
            break;
        }
    }
    // ---------- 医生选择回显 ----------
    int doctorIndex = ui->doctor_comboBox->findData(examReport.request_doctor_id);
    if (doctorIndex != -1) {
        ui->doctor_comboBox->setCurrentIndex(doctorIndex);
    }
    // ---------- 国籍和籍贯回显 ----------
    // 1. 先选中国籍，触发籍贯列表更新
    int nationalityIndex = ui->nationality_comboBox->findText(examReport.nationality);
    if (nationalityIndex != -1) {
        ui->nationality_comboBox->setCurrentIndex(nationalityIndex);
    }
    // 2. 在更新后的籍贯列表中选中病人原籍贯
    QTimer::singleShot(0, this, [=]() { // 延迟执行，确保籍贯列表已更新
        int nativeIndex = ui->nativePlace_comboBox->findText(examReport.native_place);
        if (nativeIndex != -1) {
            ui->nativePlace_comboBox->setCurrentIndex(nativeIndex);
        }
        });
}

void ChangeInfoDialog::init_Patient_Interface() {

    // 初始化年份按钮网格
    setupButtonGrid();   
    // 连接所有信号槽
    connect_all_slots();     

    ui->year_Edit->setMaxLength(4);
    ui->month->setMaxLength(2);
    ui->day->setMaxLength(2);
    ui->identity_edit->setMaxLength(18);

    // 按钮样式标记
    ui->Ok_pushButton->setProperty("role", 0);
    ui->Cancel_pushButton->setProperty("role", 2);

    // 年份页面默认显示第二页
    ui->year_stackedWidget_2->setCurrentIndex(1);
}
//上一页
void ChangeInfoDialog::onpre_pushButtonClicked() {

    int index = ui->year_stackedWidget_2->currentIndex();
    if (index == 0) {
        ui->year_stackedWidget_2->setEnabled(false);
        return;
    }
    else {
        index--;
        ui->year_stackedWidget_2->setCurrentIndex(index);
    }
    updateButtonStates();
}
//下一页
void ChangeInfoDialog::onnext_pushButtonClicked() {

    int index = ui->year_stackedWidget_2->currentIndex();
    if (index == ui->year_stackedWidget_2->count() - 1) {
        ui->year_stackedWidget_2->setEnabled(false);
    }
    else {
        index++;
        ui->year_stackedWidget_2->setCurrentIndex(index);
    }
    updateButtonStates();
}

//页面年 页面更新
void ChangeInfoDialog::updateButtonStates() {
    int index = ui->year_stackedWidget_2->currentIndex();
    ui->pre_pushButton->setEnabled(index > 0);
    ui->next_pushButton->setEnabled(index < ui->year_stackedWidget_2->count() - 1);
}

void ChangeInfoDialog::setupButtonGrid() {

    const int buttonWidth = 41;
    const int buttonHeight = 21;
    const int xStart = 12;
    const int yStart = 20;
    const int horizontalSpacing = 9;
    const int verticalSpacing = 9;
    const int buttonsPerPage = 36;

    // 创建4个页面
    for (int pageIndex = 0; pageIndex < 4; ++pageIndex) {
        QWidget* page = new QWidget();
        page->setObjectName(QString("page%1").arg(pageIndex));

        // 为每个页面创建36个按钮
        for (int i = 0; i < buttonsPerPage; ++i) {
            int row = i / 6;
            int col = i % 6;
            int x = xStart + col * (buttonWidth + horizontalSpacing);
            int y = yStart + row * (buttonHeight + verticalSpacing);

            // 计算按钮对应的年份 (2025倒叙143年，共144个值)
            int totalYears = 144;
            int yearIndex = pageIndex * buttonsPerPage + i;

            int year = currentDateYear - (yearIndex % totalYears);

            QPushButton* button = new QPushButton(QString::number(year), page);
            button->setGeometry(x, y, buttonWidth, buttonHeight);
            button->setObjectName(QString("button_%1_%2").arg(pageIndex).arg(i));

            // 设置按钮样式
            button->setStyleSheet(buttonStyle);

            // 若为当前默认年份（如初始化时的currentDateYear），则设为选中状态
            if (year == currentDateYear) {
                m_selectedYearButton = button;
                QString selectedStyle = buttonStyle + "QPushButton { border: 2px solid #2d99a1; }";
                button->setStyleSheet(selectedStyle);
            }

            // 为按钮添加点击事件
            connect(button, &QPushButton::clicked, [=]() {
                qDebug() << "Clicked button on page" << pageIndex << "with year" << year;
                });
        }
        if (this != nullptr)
        {
            ui->year_stackedWidget_2->addWidget(page);
        }

    }
}
//年份按钮点击 获取按钮中的值并设置给 year_edit
void ChangeInfoDialog::handleButtonClick() {
    QPushButton* senderButton = qobject_cast<QPushButton*>(sender());
    if (!senderButton) return;

    // 获取当前页面索引
    int currentIndex = ui->year_stackedWidget_2->currentIndex();
    // 获取按钮文本
    QString buttonText = senderButton->text();

    // 获取按钮对象名（用于区分不同按钮）
    QString objectName = senderButton->objectName();


    // 1. 清除上一个选中按钮的高亮样式
    if (m_selectedYearButton) {
        m_selectedYearButton->setStyleSheet(buttonStyle); // 恢复默认样式
    }

    // 2. 设置当前按钮为选中状态，添加高亮样式
    m_selectedYearButton = senderButton;
    QString selectedStyle = buttonStyle +
        "QPushButton {"
        "border: 2px solid #2d99a1; /* 选中时的高亮边框 */"
        "}";
    senderButton->setStyleSheet(selectedStyle);



    ui->year_Edit->setText(buttonText);

    // 年份变化后，更新日按钮状态
    updateDayButtonsState();
}

void ChangeInfoDialog::year_btn_connect() {
    // 为所有页面的按钮连接信号
    for (int i = 0; i < ui->year_stackedWidget_2->count(); ++i) {
        QWidget* page = ui->year_stackedWidget_2->widget(i);
        if (!page) continue;

        // 查找页面中的所有按钮
        QList<QPushButton*> buttons = page->findChildren<QPushButton*>();
        for (QPushButton* button : buttons) {
            connect(button, &QPushButton::clicked, this, &ChangeInfoDialog::handleButtonClick);
        }
    }
}

void ChangeInfoDialog::month_btn_connect() {
    // 直接获取frame_month中的所有按钮
    QList<QPushButton*> buttons = ui->frame_month->findChildren<QPushButton*>();

    // 遍历并连接信号
    for (QPushButton* button : buttons) {
        button->setStyleSheet(buttonStyle); // 设置样式
        connect(button, &QPushButton::clicked, this, &ChangeInfoDialog::month_handleButtonClick);

        if (button->text() == "1") {
            m_selectedMonthButton = button;
            QString selectedStyle = buttonStyle + "QPushButton { border: 2px solid #2d99a1; }";
            button->setStyleSheet(selectedStyle);
        }
    }
}

void ChangeInfoDialog::day_btn_connect() {

    // 直接获取frame_month中的所有按钮
    QList<QPushButton*> buttons = ui->frame_day->findChildren<QPushButton*>();

    // 遍历并连接信号
    for (QPushButton* button : buttons) {
        button->setStyleSheet(buttonStyle); // 设置样式
        connect(button, &QPushButton::clicked, this, &ChangeInfoDialog::day_handleButtonClick);

        if (button->text() == "1") {
            m_selectedDayButton = button;
            QString selectedStyle = buttonStyle + "QPushButton { border: 2px solid #2d99a1; }";
            button->setStyleSheet(selectedStyle);
        }
    }

}
//给月按钮做处理
void ChangeInfoDialog::month_handleButtonClick() {
    QPushButton* senderButton = qobject_cast<QPushButton*>(sender());
    if (!senderButton) return;

    // 1. 清除上一个选中月按钮的高亮
    if (m_selectedMonthButton) {
        m_selectedMonthButton->setStyleSheet(buttonStyle);
    }

    // 2. 设置当前月按钮为选中状态（高亮）
    m_selectedMonthButton = senderButton;
    QString selectedStyle = buttonStyle +
        "QPushButton {"
        "border: 2px solid #2d99a1; /* 选中高亮边框 */"
        "}";
    senderButton->setStyleSheet(selectedStyle);

    QString dayText = senderButton->text();       // 获取按钮文本（日期值）
    qDebug() << "选中日期:" << dayText;          // 输出调试信息
    ui->month->setText(dayText);                  // 更新UI中的日期输入框

    // 月份变化后，更新日按钮状态
    updateDayButtonsState();
}

//给日按钮做处理
void ChangeInfoDialog::day_handleButtonClick() {
    QPushButton* senderButton = qobject_cast<QPushButton*>(sender());   //查找所有按钮
    if (!senderButton) return;

    // 1. 清除上一个选中日按钮的高亮
    if (m_selectedDayButton) {
        m_selectedDayButton->setStyleSheet(buttonStyle);
    }

    // 2. 设置当前日按钮为选中状态（高亮）
    m_selectedDayButton = senderButton;
    QString selectedStyle = buttonStyle +
        "QPushButton {"
        "border: 2px solid #2d99a1; /* 选中高亮边框 */"
        "}";
    senderButton->setStyleSheet(selectedStyle);

    QString dayText = senderButton->text();     // 获取按钮文本（日期值）                                 
    qDebug() << "选中日期:" << dayText;         // 输出调试信息
    ui->day->setText(dayText);                   // 更新UI中的日期输入框
}

//所有槽函数的连接
void ChangeInfoDialog::connect_all_slots() {

    connect(ui->pre_pushButton, &QPushButton::clicked, this, &ChangeInfoDialog::onpre_pushButtonClicked);      //连接前一页槽函数
    connect(ui->next_pushButton, &QPushButton::clicked, this, &ChangeInfoDialog::onnext_pushButtonClicked);    //连接下一页槽函数
    connect(ui->nationality_comboBox, &QComboBox::currentIndexChanged, this, &ChangeInfoDialog::nationality_comboBox_currentIndexChanged);  //连接第一个下拉框改变 第二个下拉框生成相应的地点
    year_btn_connect();                                                                             //给所有年按钮连接槽函数
    month_btn_connect();                                                                            //给所有月按钮连接槽函数
    day_btn_connect();
    connect(ui->m_closeButton, &QPushButton::clicked, this, &ChangeInfoDialog::close);
    connect(ui->Ok_pushButton, &QPushButton::clicked, this, &ChangeInfoDialog::onOk_pushButtononClicked);
    connect(ui->Cancel_pushButton, &QPushButton::clicked, this, &ChangeInfoDialog::onCancel_pushButtonClicked);

    connect(ui->m_closeButton, &QPushButton::clicked, this, &ChangeInfoDialog::close);//关闭按钮信号
}

void ChangeInfoDialog::nationality_comboBox_currentIndexChanged(int index) {
    // 清空第二个下拉框的现有选项
    ui->nativePlace_comboBox->clear();

    // 根据第一个下拉框的选择（索引）添加对应省份/地区选项
    switch (index) {
    case 0: { // 中国
        QStringList chinaProvinces = {
            "北京市", "上海市", "天津市", "重庆市",
            "河北省", "山西省", "辽宁省", "吉林省", "黑龙江省",
            "江苏省", "浙江省", "安徽省", "福建省", "江西省", "山东省",
            "河南省", "湖北省", "湖南省", "广东省", "海南省",
            "四川省", "贵州省", "云南省", "陕西省", "甘肃省", "青海省",
            "台湾省", "内蒙古自治区", "广西壮族自治区", "西藏自治区",
            "宁夏回族自治区", "新疆维吾尔自治区", "香港特别行政区", "澳门特别行政区"
        };
        ui->nativePlace_comboBox->addItems(chinaProvinces);
        break;
    }
    case 1: { // 美国
        QStringList usaStates = {
            "加利福尼亚州", "得克萨斯州", "佛罗里达州", "纽约州",
            "宾夕法尼亚州", "伊利诺伊州", "俄亥俄州", "佐治亚州",
            "北卡罗来纳州", "密歇根州"
        };
        ui->nativePlace_comboBox->addItems(usaStates);
        break;
    }
    case 2: { // 加拿大
        QStringList canadaProvinces = {
            "不列颠哥伦比亚省", "安大略省", "魁北克省",
            "阿尔伯塔省", "曼尼托巴省"
        };
        ui->nativePlace_comboBox->addItems(canadaProvinces);
        break;
    }
    case 3: { // 英国
        QStringList ukRegions = {
            "英格兰", "苏格兰", "威尔士", "北爱尔兰"
        };
        ui->nativePlace_comboBox->addItems(ukRegions);
        break;
    }
    case 4: { // 法国
        QStringList franceRegions = {
            "法兰西岛", "奥弗涅-罗讷-阿尔卑斯", "普罗旺斯-阿尔卑斯-蓝色海岸",
            "新阿基坦", "奥克西塔尼"
        };
        ui->nativePlace_comboBox->addItems(franceRegions);
        break;
    }
    case 5: { // 德国
        QStringList germanyStates = {
            "巴伐利亚州", "北莱茵-威斯特法伦州", "巴登-符腾堡州",
            "黑森州", "下萨克森州"
        };
        ui->nativePlace_comboBox->addItems(germanyStates);
        break;
    }
    case 6: { // 俄罗斯
        QStringList russiaRegions = {
            "莫斯科", "圣彼得堡", "新西伯利亚", "叶卡捷琳堡", "喀山"
        };
        ui->nativePlace_comboBox->addItems(russiaRegions);
        break;
    }
    case 7: { // 日本
        QStringList japanPrefectures = {
            "东京都", "大阪府", "神奈川县", "埼玉县", "千叶县"
        };
        ui->nativePlace_comboBox->addItems(japanPrefectures);
        break;
    }
    case 8: { // 韩国
        QStringList koreaProvinces = {
            "首尔特别市", "釜山广域市", "大邱广域市",
            "仁川广域市", "京畿道"
        };
        ui->nativePlace_comboBox->addItems(koreaProvinces);
        break;
    }
    case 9: { // 澳大利亚
        QStringList australiaStates = {
            "新南威尔士州", "维多利亚州", "昆士兰州",
            "西澳大利亚州", "南澳大利亚州"
        };
        ui->nativePlace_comboBox->addItems(australiaStates);
        break;
    }
    case 10: { // 新加坡
        QStringList singaporeRegions = {
            "中区", "东北区", "西北区", "南区", "东区"
        };
        ui->nativePlace_comboBox->addItems(singaporeRegions);
        break;
    }
    case 11: { // 其他
        QStringList otherRegions = {
            "其他国家/地区", "海外地区"
        };
        ui->nativePlace_comboBox->addItems(otherRegions);
        break;
    }
    default:
        break;
    }
}

void ChangeInfoDialog::onOk_pushButtononClicked() {//确定按钮被点击
    ExamReport er = m_originalExamReport; // 保持原有的ID不变

    er.patient_id = ui->patientID_edit->text().trimmed();  
    er.patient_name = ui->patientName_edit->text().trimmed();
    er.request_doctor_id = ui->doctor_comboBox->currentData().toInt();
    er.identity_card = ui->identity_edit->text();
    er.native_place = ui->nativePlace_comboBox->currentText();
    er.nationality = ui->nationality_comboBox->currentText();
    er.exam_doctor_id = ui->doctor_comboBox->currentData().toInt();
    //er.date = QDate::currentDate();//修改患者信息后，检查日期更改为当前日期
    qDebug() << "examReport.date 赋值后：" << er.date;
    //er.comment = ui->comment_lineEdit->text();
    er.comment = ui->comment_lineEdit->toPlainText();
    // 获取三个文本框的内容并转换为整数
    int year = ui->year_Edit->text().toInt();
    int month = ui->month->text().toInt();
    int day = ui->day->text().toInt();
    QDate birthDate(year, month, day);  // 使用构造函数创建日期
    er.birth = birthDate;

    qDebug() << "er.birth 赋值后：" << er.birth;

    if (ui->gender1->isChecked()) {
        Gender = 0;  // 赋值给成员变量
    }
    if (ui->gender2->isChecked()) {
        Gender = 1;  // 赋值给成员变量
    }
    er.gender = Gender;
    qDebug() << "er.gender 赋值后：" << er.gender;
    if (er.patient_id.isEmpty()) {
        ui->lbInfo->setText("请填写患者ID！");
        return;
    }
    if (er.patient_name.isEmpty()) {
        ui->lbInfo->setText("请填写患者姓名！");
        return;
    }

    emit patientInfoChanged(er);
    accept();

}

void ChangeInfoDialog::onCancel_pushButtonClicked() {//取消按钮被点击
    reject();
}

void ChangeInfoDialog::updateDayButtonsState() {
    // 1. 获取当前选中的年、月（从输入框获取，确保为有效数值）
    int year = ui->year_Edit->text().toInt();
    int month = ui->month->text().toInt();

    // 容错处理：若年或月无效，不做处理
    if (year <= 0 || month < 1 || month > 12) {
        return;
    }

    // 2. 计算当月最大天数（QDate自动处理闰年和平年）
    QDate tempDate(year, month, 1); // 构造当月1日
    int maxDay = tempDate.daysInMonth(); // 获取当月总天数
    qDebug() << "选中日期:" << maxDay;

    // 3. 遍历日按钮更新状态（核心修改）
    QList<QPushButton*> dayButtons = ui->frame_day->findChildren<QPushButton*>();
    foreach(QPushButton * btn, dayButtons) {
        int day = btn->text().toInt();
        if (day > maxDay || day < 1) {
            // 无效日期：灰色样式（保持不变）
            QString disabledStyle = buttonStyle +
                "QPushButton {"
                "background-color: #555555; "
                "color: #999999; "
                "}";
            btn->setStyleSheet(disabledStyle);
            btn->setEnabled(false);
        }
        else {
            // 有效日期：判断是否为默认选中的“1日”
            if (m_selectedDayButton == btn) {
                // 已选中的按钮，保留高亮
                QString selectedStyle = buttonStyle +
                    "QPushButton {"
                    "border: 2px solid #2d99a1; "
                    "}";
                btn->setStyleSheet(selectedStyle);
            }
            else {
                // 未选中的有效日期，默认样式
                btn->setStyleSheet(buttonStyle);
                btn->setEnabled(true);
            }
        }
    }
    // 若当前选中的日按钮已无效（超出当月最大天数），则清除选中状态
    if (m_selectedDayButton) {
        int selectedDay = m_selectedDayButton->text().toInt();
        if (selectedDay > maxDay || selectedDay < 1) {
            m_selectedDayButton->setStyleSheet(buttonStyle); // 清除高亮
            m_selectedDayButton = nullptr; // 重置选中状态
            ui->day->setText(""); // 清空输入框（可选）
        }
    }
}

bool ChangeInfoDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == ui->comment_lineEdit->viewport()
        && event->type() == QEvent::MouseButtonRelease) {

        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        // 只处理左键单击
        if (mouseEvent->button() != Qt::LeftButton) {
            return BaseDialog::eventFilter(watched, event);
        }

        if (!m_labelDialog) {
            m_labelDialog = new LabelSelectorDialog(this);
        }

        QString currentComment = ui->comment_lineEdit->toPlainText();
        m_labelDialog->loadLabelsFromFile();
        m_labelDialog->setSelectedLabels(currentComment);

        if (m_labelDialog->exec() == QDialog::Accepted) {
            QString newComment = m_labelDialog->getSelectedLabels();
            if (newComment != currentComment) {
                ui->comment_lineEdit->setPlainText(newComment);
            }
        }
        return true;
    }
    return BaseDialog::eventFilter(watched, event);
}