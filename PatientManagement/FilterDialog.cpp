#include "FilterDialog.h"  
#include "ui_FilterDialog.h"  
#include <QSettings>

FilterDialog::FilterDialog(QWidget* parent) :
	BaseDialog(parent, BaseDialog::Custom),
	ui(nullptr),
	m_contentWidget(nullptr)
{
	// 设置对话框标题和基本属性
	setDialogTitle("列显示设置");
	setDialogSize(QSize(400, 250));
	setDialogPosition(QPoint(650, 370));
	setBackgroundColor(QColor("#2e2f3c"));
	setResizable(false);

	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::FilterDialog();
	ui->setupUi(m_contentWidget);

	// 将内容widget设置到BaseDialog中
	setContentWidget(m_contentWidget);

	// 添加按钮
	addButton("确定", 0);  // role 0 = OK
	addButton("取消", 2);  // role 2 = Cancel
	setDefaultButton(0);

	// 连接BaseDialog的按钮信号
	connect(this, &BaseDialog::buttonClicked,
		this, &FilterDialog::onBaseDialogButtonClicked);

	initUI();
}

FilterDialog::~FilterDialog()
{
	if (ui) {
		delete ui;
	}
}

void FilterDialog::onBaseDialogButtonClicked(int role)
{
	if (role == 0) { 
		onOkClicked();
	}
	else if (role == 2) { 
		onCancelClicked();
	}
}

void FilterDialog::initUI()
{
	setModal(true);

	// 从配置文件中中恢复设置，默认全部显示
	QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
	settings.beginGroup("FilterDialog");

	auto checkBoxes = getCheckBoxes();
	for (int i = 0; i < checkBoxes.size(); ++i) {
		QString key = QString("column_%1_visible").arg(i);
		bool visible = settings.value(key, true).toBool();
		checkBoxes[i]->setChecked(visible);
	}

	settings.endGroup();
}

QVector<QCheckBox*> FilterDialog::getCheckBoxes() const
{
	return 
	{
		ui->checkBoxSerialNumber,	// 列0: 序号
		ui->checkBoxPatientID,		// 列1: 患者ID
		ui->checkBoxIdentityCard,   // 列2: 证件ID
		ui->checkBoxPatientName,    // 列3: 患者姓名
		ui->checkBoxGender,         // 列4: 性别
		ui->checkBoxBirthDate,		// 列5: 出生日期
		ui->checkBoxRequestDoctor,  // 列6: 申请医生
		ui->checkBoxExamineDate,    // 列7: 检测日期
		ui->checkBoxComment			// 列8: 备注
	};
}

void FilterDialog::setColumnVisibility(const QVector<bool>& visibility)
{
	m_originalVisibility = visibility;
	auto checkBoxes = getCheckBoxes();

	for (int i = 0; i < qMin(visibility.size(), checkBoxes.size()); ++i) 
	{
		checkBoxes[i]->setChecked(visibility[i]);
	}
}

QVector<bool> FilterDialog::getColumnVisibility() const
{
	QVector<bool> visibility;
	auto checkBoxes = getCheckBoxes();

	for (QCheckBox* checkBox : checkBoxes) 
	{
		visibility.append(checkBox->isChecked());
	}

	return visibility;
}

void FilterDialog::onOkClicked()
{
	auto visibility = getColumnVisibility();

	// 保存设置到配置文件
	QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
	settings.beginGroup("FilterDialog");

	for (int i = 0; i < visibility.size(); ++i) 
	{
		QString key = QString("column_%1_visible").arg(i);
		settings.setValue(key, visibility[i]);
	}

	settings.endGroup();
	settings.sync(); // 确保立即写入文件

	// 列显示状态改变
	emit columnVisibilityChanged(visibility);

	accept();
}

void FilterDialog::onCancelClicked()
{
	// 恢复原始状态
	if (!m_originalVisibility.isEmpty()) 
	{
		setColumnVisibility(m_originalVisibility);
	}

	reject();
}