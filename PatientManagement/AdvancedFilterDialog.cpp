#include "AdvancedFilterDialog.h"  
#include "ui_AdvancedFilterDialog.h"  
#include "../DBControl/DoctorManager.h"
#include <QDate>

AdvancedFilterDialog::AdvancedFilterDialog(QWidget* parent) :
	BaseDialog(parent, BaseDialog::Custom),
	ui(nullptr),
	m_contentWidget(nullptr)
{
	// 设置对话框标题和基本属性  
	setDialogTitle("高级查询");
	setDialogSize(QSize(500, 500));
	setDialogPosition(QPoint(600, 150));
	setBackgroundColor(QColor("#2e2f3c"));
	setResizable(false);
	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::AdvancedFilterDialog();
	ui->setupUi(m_contentWidget);

	// 将内容widget设置到BaseDialog中
	setContentWidget(m_contentWidget);

	addButton("确定", 0);  // role 0 = OK
	addButton("取消", 2);  // role 2 = Cancel
	setDefaultButton(0);

	// 连接BaseDialog的按钮信号
	connect(this, &BaseDialog::buttonClicked,
		this, &AdvancedFilterDialog::onBaseDialogButtonClicked);

	initUI();
	connectSignals();
}

AdvancedFilterDialog::~AdvancedFilterDialog()
{
	if (ui) {
		delete ui;
	}
}

void AdvancedFilterDialog::onBaseDialogButtonClicked(int role)
{
	if (role == 0) {    
		onOkClicked();
	}
	else if (role == 2) { 
		onCancelClicked();
	}
}

void AdvancedFilterDialog::initUI()
{
	ui->comboBoxGender->clear();
	ui->comboBoxGender->addItem("全部", -1);
	ui->comboBoxGender->addItem("男", 0);
	ui->comboBoxGender->addItem("女", 1);
	ui->comboBoxGender->setCurrentIndex(0);

	// 最小日期设为“1900-01-01”，初始显示为“不限”
	auto minDate = QDate(1900, 1, 1);

	ui->dateEditBirthday->setCalendarPopup(true);
	ui->dateEditBirthday->setMinimumDate(minDate);
	ui->dateEditBirthday->setSpecialValueText("不限");
	ui->dateEditBirthday->setMaximumDate(QDate::currentDate());
	ui->dateEditBirthday->setDate(minDate);

	ui->dateEditStart->setCalendarPopup(true);
	ui->dateEditStart->setMinimumDate(minDate);
	ui->dateEditStart->setSpecialValueText("不限");
	ui->dateEditStart->setMaximumDate(QDate::currentDate());
	ui->dateEditStart->setDate(minDate);

	ui->dateEditEnd->setCalendarPopup(true);
	ui->dateEditEnd->setMinimumDate(minDate);
	ui->dateEditEnd->setSpecialValueText("不限");
	ui->dateEditEnd->setMaximumDate(QDate::currentDate());
	ui->dateEditEnd->setDate(QDate::currentDate());

	loadDoctors();
}

void AdvancedFilterDialog::loadDoctors()
{
	ui->comboBoxDoctor->clear();
	ui->comboBoxDoctor->addItem("全部", -1);
	auto doctors = DoctorManager::GetInstance()->getDoctorList();
	for (const auto& doctor : doctors) 
	{
		if (doctor.status == 1) 
		{ // 只显示有效的医生
			ui->comboBoxDoctor->addItem(doctor.name, doctor.doctor_id);
		}
	}
	ui->comboBoxDoctor->setCurrentIndex(0);
}

void AdvancedFilterDialog::connectSignals()
{
	connect(ui->pushButtonQuery, &QPushButton::clicked, this, &AdvancedFilterDialog::onQueryClicked);
}

void AdvancedFilterDialog::onQueryClicked()
{
	if (!validateDates()) 
	{
		return;
	}

	// 获取所有查询条件
	QString patientId = ui->lineEditPatientID->text().trimmed();
	QString identityId = ui->lineEditIdentityID->text().trimmed();
	QString patientName = ui->lineEditPatientName->text().trimmed();
	int gender = ui->comboBoxGender->currentData().toInt();
	QDate birthday = ui->dateEditBirthday->date();
	int doctorId = ui->comboBoxDoctor->currentData().toInt();         // 如果选中“全部”，就是-1
	QDate startDate = ui->dateEditStart->date();
	QDate endDate = ui->dateEditEnd->date();

	// 发送查询信号
	emit advancedSearchRequested(patientId, identityId, patientName,
		gender, birthday,
		doctorId, startDate, endDate);
}

void AdvancedFilterDialog::onOkClicked()
{
	onQueryClicked();
	accept();
}

void AdvancedFilterDialog::onCancelClicked()
{
	reject();
}

void AdvancedFilterDialog::resetFields()
{
	// 清空所有输入字段
	ui->lineEditPatientID->clear();
	ui->lineEditIdentityID->clear();
	ui->lineEditPatientName->clear();

	// 重置下拉框
	ui->comboBoxGender->setCurrentIndex(0);
	ui->comboBoxDoctor->setCurrentIndex(0);

	// 重置日期
	ui->dateEditBirthday->setDate(QDate());
	ui->dateEditStart->setDate(QDate::currentDate().addMonths(-1));
	ui->dateEditEnd->setDate(QDate::currentDate());
}

bool AdvancedFilterDialog::validateDates()
{
	QDate startDate = ui->dateEditStart->date();
	QDate endDate = ui->dateEditEnd->date();

	if (startDate.isValid() && endDate.isValid() && startDate > endDate) 
	{
		ui->lbInfo->setText("结束日期不能早于开始日期！");
		return false;
	}

	return true;
}