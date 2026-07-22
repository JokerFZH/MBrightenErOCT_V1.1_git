#include "NewPatientDialog.h"  
#include "ui_NewPatientDialog.h" 
#include "../DBControl/CurContext.h"
#include "../DBControl/DoctorManager.h"
#include "../DBControl/ExamReportManager.h"
#include "../CustomQtWidgets/LabelSelectorDialog.h" 
#include <iostream>
#include <QMouseEvent>

#include <QDate>
NewPatientDialog::NewPatientDialog(QWidget* parent) :BaseDialog(parent), ui(nullptr)

{
	// 设置对话框标题和基本属性 
	setDialogTitle("");
	//setDialogSize(QSize(1500,800));
	setDialogPosition(QPoint(400, 160));
    
	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::NewPatientDialog();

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

	// 国籍
	QStringList nationalityList = {
		"中国", "美国", "加拿大", "英国", "法国", "德国", "俄罗斯", "日本", "韩国", "澳大利亚", "新加坡", "其他"
	};
	ui->nationality_comboBox->addItems(nationalityList);
	ui->nationality_comboBox->setCurrentText("中国"); // 默认

    //默认选择男
    ui->gender1->setChecked(true);

    // 初始化日按钮状态（默认年月为当前年1月）
    updateDayButtonsState();
    ui->comment_lineEdit->setReadOnly(true);
    ui->comment_lineEdit->viewport()->installEventFilter(this);
}

NewPatientDialog::~NewPatientDialog()
{
	if (ui) {
		delete ui;
	}
}

void NewPatientDialog::init_Patient_Interface() {

    const int currentDateYear = QDateTime::currentDateTime().date().year();
    setupButtonGrid();
    connect_all_slots();
    ui->year_Edit->setText(QString::number(currentDateYear));
    ui->year_Edit->setMaxLength(4);
    ui->month->setText("1");
    ui->month->setMaxLength(2);
    ui->day->setText("1");
    ui->day->setMaxLength(2);
    ui->identity_edit->setMaxLength(18);
    ui->Ok_pushButton->setProperty("role", 0);
    ui->Cancel_pushButton->setProperty("role", 2);
    ui->year_stackedWidget_2->setCurrentIndex(1);//默认显示年份第二页
}
//上一页
void NewPatientDialog::onpre_pushButtonClicked() {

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
void NewPatientDialog::onnext_pushButtonClicked() {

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
void NewPatientDialog::updateButtonStates() {
    int index = ui->year_stackedWidget_2->currentIndex();
    ui->pre_pushButton->setEnabled(index > 0);
    ui->next_pushButton->setEnabled(index < ui->year_stackedWidget_2->count() - 1);
}

void NewPatientDialog::setupButtonGrid() {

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
      /*      connect(button, &QPushButton::clicked, [=]() {
                qDebug() << "Clicked button on page" << pageIndex << "with year" << year;
                });*/
        }
        if (this != nullptr)
        {
            ui->year_stackedWidget_2->addWidget(page);
        }
        
    }
}
//年份按钮点击 获取按钮中的值并设置给 year_edit
void NewPatientDialog::handleButtonClick() {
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


void NewPatientDialog::year_btn_connect() {
    // 为所有页面的按钮连接信号
    for (int i = 0; i < ui->year_stackedWidget_2->count(); ++i) {
        QWidget* page = ui->year_stackedWidget_2->widget(i);
        if (!page) continue;

        // 查找页面中的所有按钮
        QList<QPushButton*> buttons = page->findChildren<QPushButton*>();
        for (QPushButton* button : buttons) {
            connect(button, &QPushButton::clicked, this, &NewPatientDialog::handleButtonClick);
        }
    }
}


void NewPatientDialog::month_btn_connect() {
    // 直接获取frame_month中的所有按钮
    QList<QPushButton*> buttons = ui->frame_month->findChildren<QPushButton*>();

    // 遍历并连接信号
    for (QPushButton* button : buttons) {
        button->setStyleSheet(buttonStyle); // 设置样式
        connect(button, &QPushButton::clicked, this, &NewPatientDialog::month_handleButtonClick);

        if (button->text() == "1") {
            m_selectedMonthButton = button;
            QString selectedStyle = buttonStyle + "QPushButton { border: 2px solid #2d99a1; }";
            button->setStyleSheet(selectedStyle);
        }
    }
}

void NewPatientDialog::day_btn_connect() {

    // 直接获取frame_month中的所有按钮
    QList<QPushButton*> buttons = ui->frame_day->findChildren<QPushButton*>();

    // 遍历并连接信号
    for (QPushButton* button : buttons) {
        button->setStyleSheet(buttonStyle); // 设置样式
        connect(button, &QPushButton::clicked, this, &NewPatientDialog::day_handleButtonClick);

        if (button->text() == "1") {
            m_selectedDayButton = button;
            QString selectedStyle = buttonStyle + "QPushButton { border: 2px solid #2d99a1; }";
            button->setStyleSheet(selectedStyle);
        }
    }

}
//给月按钮做处理
void NewPatientDialog::month_handleButtonClick() {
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
    ui->month->setText(dayText);                  // 更新UI中的日期输入框

    // 月份变化后，更新日按钮状态
    updateDayButtonsState();
}

//给日按钮做处理
void NewPatientDialog::day_handleButtonClick() {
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
    ui->day->setText(dayText);                   // 更新UI中的日期输入框
}

//所有槽函数的连接
void NewPatientDialog::connect_all_slots() {

    connect(ui->pre_pushButton, &QPushButton::clicked, this, &NewPatientDialog::onpre_pushButtonClicked);      //连接前一页槽函数
    connect(ui->next_pushButton, &QPushButton::clicked, this, &NewPatientDialog::onnext_pushButtonClicked);    //连接下一页槽函数
    connect(ui->nationality_comboBox, &QComboBox::currentIndexChanged, this, &NewPatientDialog::nationality_comboBox_currentIndexChanged);  //连接第一个下拉框改变 第二个下拉框生成相应的地点
    year_btn_connect();                                                                             //给所有年按钮连接槽函数
    month_btn_connect();                                                                            //给所有月按钮连接槽函数
    day_btn_connect();
    connect(ui->m_closeButton, &QPushButton::clicked, this, &NewPatientDialog::close);
    connect(ui->Ok_pushButton, &QPushButton::clicked, this, &NewPatientDialog::onOk_pushButtononClicked);
    connect(ui->Cancel_pushButton, &QPushButton::clicked, this, &NewPatientDialog::onCancel_pushButtonClicked);
    connect(ui->m_closeButton, &QPushButton::clicked, this, &NewPatientDialog::close);//关闭按钮信号
}

void NewPatientDialog::nationality_comboBox_currentIndexChanged(int index) {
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

void NewPatientDialog::onOk_pushButtononClicked(){//确定按钮被点击
    ExamReport er;
    er.patient_id = ui->patientID_edit->text().trimmed();
    er.patient_name = ui->patientName_edit->text().trimmed();
    er.request_doctor_id = ui->doctor_comboBox->currentData().toInt();
    er.identity_card = ui->identity_edit->text();
    er.native_place = ui->nativePlace_comboBox->currentText();
    er.nationality = ui->nationality_comboBox->currentText();
    er.exam_doctor_id = ui->doctor_comboBox->currentData().toInt();
    er.date = QDate::currentDate();
    er.comment = ui->comment_lineEdit->toPlainText();
    // 获取三个文本框的内容并转换为整数
    int year = ui->year_Edit->text().toInt();
    int month = ui->month->text().toInt();
    int day = ui->day->text().toInt();
    QDate birthDate(year, month, day);  // 使用构造函数创建日期
    er.birth = birthDate;

    if (ui->gender1->isChecked()) {
        Gender = 0;  // 赋值给成员变量
    }
    if (ui->gender2->isChecked()) {
        Gender = 1;  // 赋值给成员变量
    }
    er.gender = Gender;

    if (er.patient_id.isEmpty()) {
        ui->lbInfo->setText("请填写患者ID！");
        return;
    }
    if (er.patient_name.isEmpty()) {
        ui->lbInfo->setText("请填写患者姓名！");
        return;
    }

    emit newPatientAdded(er);
    accept();

}

void NewPatientDialog::onCancel_pushButtonClicked(){//取消按钮被点击
    reject();
}

void NewPatientDialog::updateDayButtonsState() {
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
            if (day == 1 && m_selectedDayButton == nullptr) {
                // 初始化时默认选中“1日”，应用高亮
                m_selectedDayButton = btn; // 绑定选中状态
                QString selectedStyle = buttonStyle +
                    "QPushButton {"
                    "border: 2px solid #2d99a1; " // 高亮边框
                    "}";
                btn->setStyleSheet(selectedStyle);
            }
            else if (m_selectedDayButton == btn) {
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
            }
            btn->setEnabled(true);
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

bool NewPatientDialog::eventFilter(QObject* watched, QEvent* event)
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