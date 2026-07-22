#include "UserSettingDialog.h"  
#include "../DBControl/UserManager.h"
#include "../DBControl/CurContext.h"
#include <QWidget>


UserSettingDialog::UserSettingDialog(QWidget* parent) :
	BaseDialog(parent, BaseDialog::Custom),
	ui(nullptr),
	m_contentWidget(nullptr)
{
	// 设置对话框标题和基本属性
	setDialogTitle("用户设置");
	setDialogSize(QSize(700, 650));
	setDialogPosition(QPoint(745, 220));
	setBackgroundColor(QColor("#2e2f3c"));
	setResizable(true); // 允许调整大小，需要动态调整

	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::UserSettingDialog();
	ui->setupUi(m_contentWidget);

	// 将内容widget设置到BaseDialog中
	setContentWidget(m_contentWidget);

	// 表格
	ui->user_table->setColumnCount(4);
	QStringList headers;
	headers << "真实姓名" << "用户名" << "权限" << "备注";
	ui->user_table->setHorizontalHeaderLabels(headers);
	ui->user_table->verticalHeader()->setVisible(false);
	ui->user_table->setEditTriggers(QAbstractItemView::NoEditTriggers); // 不可编辑  
	ui->user_table->setSelectionBehavior(QAbstractItemView::SelectRows); // 选中整行  
	ui->user_table->setSelectionMode(QAbstractItemView::SingleSelection); // 只允许选一行  
	ui->user_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	/*ui->user_table->setShowGrid(true);*/

	connect(ui->addButton, &QPushButton::clicked, this, &UserSettingDialog::on_addButton_clicked);
	connect(ui->changeButton, &QPushButton::clicked, this, &UserSettingDialog::on_changeButton_clicked);
	connect(ui->deleteButton, &QPushButton::clicked, this, &UserSettingDialog::on_deleteButton_clicked);
	connect(ui->OkButton, &QPushButton::clicked, this, &UserSettingDialog::on_OkButton_clicked);
	connect(ui->cancelButton, &QPushButton::clicked, this, &UserSettingDialog::on_cancelButton_clicked);

	// 表格选择变化信号连接
	connect(ui->user_table, &QTableWidget::itemSelectionChanged,
		this, &UserSettingDialog::on_user_table_selectionChanged);

	// 初始状态隐藏编辑区域
	ui->frame->setVisible(false);
	adjustDialogSize(false); // 调整为窄宽度

}

UserSettingDialog::~UserSettingDialog()
{
	if (ui) {
		delete ui;
	}
}

void UserSettingDialog::adjustDialogSize(bool showFrame)
{
	// 根据 frame 的显示状态调整窗口宽度
	// 只显示左侧用户列表时的宽度，显示编辑区域时的完整宽度
	if (showFrame) {
		// 显示编辑区域，恢复最大宽度限制
		m_contentWidget->setMaximumWidth(QWIDGETSIZE_MAX);
		setDialogSize(QSize(700, 650)); // 完整宽度
	}
	else {
		// 隐藏编辑区域，限制内容widget最大宽度，允许窗口缩小
		m_contentWidget->setMaximumWidth(425);
		setDialogSize(QSize(425, 650)); // 只显示左侧列表的窄宽度
	}
}

QString levelToString(int level) {
	switch (level) {
	case 1: return "超级管理员";
	case 2: return "管理员";
	case 3: return "普通用户";
	default: return "未知";
	}
}

void UserSettingDialog::updateCurrentUserLabel()
{
	const User* cur = CurContext::GetInstance()->curUser();
	QString txt = QString("当前用户: %1   用户权限: %2")
		.arg(cur->username)
		.arg(levelToString(cur->level));
	ui->CurrentUser_label->setText(txt);
}

void UserSettingDialog::updateControlVisibility()
{
	int lvl = CurContext::GetInstance()->curUser()->level;
	bool isSuper = (lvl == 1), isAdmin = (lvl == 2), isNormal = (lvl == 3);

	// 普通用户只看 Label
	ui->addButton->setVisible(!isNormal);
	ui->changeButton->setVisible(!isNormal);
	ui->deleteButton->setVisible(!isNormal);
	//ui->user_table->setVisible(!isNormal);
	ui->user_table->setVisible(true); // 普通用户可见表格
	ui->frame->setVisible(false); // 初始状态隐藏修改区
	ui->CurrentUser_label->setVisible(true);
}

void UserSettingDialog::loadUserTableFromDB()
{
	ui->user_table->setRowCount(0);
	QList<User> all = UserManager::GetInstance()->getUserList();
	m_displayList.clear();
	int lvl = CurContext::GetInstance()->curUser()->level;

	for (auto& u : all) {
		if (lvl == 1
			|| (lvl == 2 && u.level == 3)
			|| (lvl == 3 && u.user_id == CurContext::GetInstance()->curUser()->user_id))
		{
			m_displayList.append(u);
		}
	}
	ui->user_table->setRowCount(m_displayList.size());
	for (int i = 0; i < m_displayList.size(); ++i) {
		const auto& u = m_displayList[i];
		ui->user_table->setItem(i, 0, new QTableWidgetItem(u.name));
		ui->user_table->setItem(i, 1, new QTableWidgetItem(u.username));
		ui->user_table->setItem(i, 2, new QTableWidgetItem(levelToString(u.level)));
		ui->user_table->setItem(i, 3, new QTableWidgetItem(u.status == 0 ? "已禁用" : ""));
	}
}

void UserSettingDialog::populatePowerCombo()
{
	ui->power_comboBox->clear();
	int lvl = CurContext::GetInstance()->curUser()->level;
	if (lvl == 1) {
		ui->power_comboBox->addItems({ "超级管理员","管理员","普通用户" });
	}
	else if (lvl == 2) {
		ui->power_comboBox->addItem("普通用户");
	}
}

void UserSettingDialog::on_addButton_clicked()
{
	m_mode = Add;
	m_editUserId = -1;
	ui->user_lineEdit->clear();
	ui->password_lineEdit->clear();
	ui->realname_lineEdit->clear();
	ui->tip_label->clear();
	populatePowerCombo();
	ui->frame->setVisible(true); // 显示编辑区域
	adjustDialogSize(true); // 调整为完整宽度
}

void UserSettingDialog::on_changeButton_clicked()
{
	auto sel = ui->user_table->currentRow();
	if (sel < 0) return;
	const auto& u = m_displayList[sel];
	m_mode = Edit;
	m_editUserId = u.user_id;
	ui->user_lineEdit->setText(u.username);
	ui->realname_lineEdit->setText(u.name);
	ui->password_lineEdit->setText(u.password);
	ui->tip_label->clear();
	populatePowerCombo();
	ui->power_comboBox->setCurrentText(levelToString(u.level));
	ui->frame->setVisible(true); // 显示编辑区域
	adjustDialogSize(true); // 调整为完整宽度

	connect(ui->user_table->selectionModel(), &QItemSelectionModel::currentRowChanged,
		this, &UserSettingDialog::on_user_table_selectionChanged);
}

void UserSettingDialog::on_deleteButton_clicked()
{
	int sel = ui->user_table->currentRow(); if (sel < 0) return;
	int uid = m_displayList[sel].user_id;
	if (UserManager::GetInstance()->deleteUser(uid)) {
		loadUserTableFromDB();
	}
}

void UserSettingDialog::on_OkButton_clicked()
{
	QString username = ui->user_lineEdit->text().trimmed();
	if (username.isEmpty()) {
		ui->tip_label->setText("用户名不能为空！");
		return;
	}
	QString realname = ui->realname_lineEdit->text().trimmed();
	if (realname.isEmpty()) {
		ui->tip_label->setText("真实姓名不能为空！");
		return;
	}
	QString pwd = ui->password_lineEdit->text();
	//int newLevel = ui->power_comboBox->currentIndex() + 1;  // 1,2,3

	//修改管理员能创建超级管理员的问题
	int newLevel = 0;
	if (ui->power_comboBox->currentText() == "超级管理员")
	{
		newLevel = 1;
	}
	else if (ui->power_comboBox->currentText() == "管理员")
	{
		newLevel = 2;
	}
	else if (ui->power_comboBox->currentText() == "普通用户")
	{
		newLevel = 3;
	}
	else
		return;

	if (m_mode == Add) {
		User u;
		u.username = username;
		u.name = realname;
		u.password = pwd;
		u.level = newLevel;
		u.status = 1;
		if (UserManager::GetInstance()->addUser(u)) {
			loadUserTableFromDB();
			ui->tip_label->clear(); 
			ui->frame->setVisible(false); // 隐藏编辑区域
			adjustDialogSize(false); // 调整为窄宽度
		}
	}
	else if (m_mode == Edit && m_editUserId > 0) {
		User u;
		u.user_id = m_editUserId;
		u.name = realname;
		u.username = username;
		u.password = pwd;
		u.level = newLevel;
		u.status = 1;
		if (UserManager::GetInstance()->updateUser(u)) {
			loadUserTableFromDB();
			ui->tip_label->clear();
			ui->frame->setVisible(false); // 隐藏编辑区域
			adjustDialogSize(false); // 调整为窄宽度
		}
	}
	m_mode = None;
}

void UserSettingDialog::on_cancelButton_clicked()
{
	m_mode = None;
	ui->tip_label->clear();
	ui->frame->setVisible(false); // 隐藏编辑区域
	adjustDialogSize(false); // 调整为窄宽度

	disconnect(
		ui->user_table->selectionModel(),
		&QItemSelectionModel::currentRowChanged,
		this,
		&UserSettingDialog::on_user_table_selectionChanged
	);
}

void UserSettingDialog::on_user_table_selectionChanged()
{
	populatePowerCombo();
	if (!ui->frame->isVisible()) return; 

	int sel = ui->user_table->currentRow();
	if (sel < 0 || sel >= m_displayList.size()) return;

	const User& u = m_displayList[sel];
	ui->user_lineEdit->setText(u.username);
	ui->realname_lineEdit->setText(u.name);
	ui->password_lineEdit->setText(u.password);
	ui->tip_label->clear();
	ui->power_comboBox->setCurrentText(levelToString(u.level));
}

void UserSettingDialog::showEvent(QShowEvent* event)
{
	BaseDialog::showEvent(event);
	
	// 每次显示时，如果 frame 是隐藏的，确保窗口是窄宽度
	// 如果 frame 是显示的，使用完整宽度
	// 这样可以在实现弹窗效果
	if (!ui->frame->isVisible()) {
		// frame 隐藏时，使用窄宽度
		adjustDialogSize(false);
	}
}