#include "LoginSetting.h"
#include "../DBControl/CurContext.h"
#include <QPainter>
LoginSetting::LoginSetting(QWidget* parent) :
	BaseDialog(parent, BaseDialog::Custom),
	ui(nullptr),
	m_contentWidget(nullptr)
{
	// 设置对话框标题和基本属性
	setDialogTitle("");
	setDialogSize(QSize(300, 400));  
	setDialogPosition(QPoint(600, 200)); 
	setBackgroundColor(QColor("#2e2f3c"));
	setResizable(false);
	//updateUserAvatar();
	// 创建内容widget并设置UI
	m_contentWidget = new QWidget();
	ui = new Ui::LoginSetting();
	ui->setupUi(m_contentWidget);

	setContentWidget(m_contentWidget);
	connect(ui->userSetting_button, &QPushButton::clicked, this, &LoginSetting::on_userSetting_button_clicked);
	connect(ui->switchUser_button, &QPushButton::clicked, this, &LoginSetting::on_switchUser_button_clicked);
	connect(ui->logout_button, &QPushButton::clicked, this, &LoginSetting::on_logout_button_clicked);
}

LoginSetting::~LoginSetting()
{
	if (ui) {
		delete ui;
	}
}

void LoginSetting::updateCurrentUserLabel()
{
	const User* cur = CurContext::GetInstance()->curUser();
	if (cur && ui->currentUser_label) {
		ui->currentUser_label->setText(cur->name);
	}
}

void LoginSetting::updateUserAvatar()
{
	const User* cur = CurContext::GetInstance()->curUser();
	if (cur && ui->userAvatar_label) {
		// 获取用户姓名的首字符
		QString firstName = cur->name.isEmpty() ? "?" : cur->name.left(1);

		// 创建头像图片
		QPixmap avatarPixmap = createAvatarPixmap(firstName, 100);

		// 设置到 label
		ui->userAvatar_label->setPixmap(avatarPixmap);
		ui->userAvatar_label->setScaledContents(true);
		ui->userAvatar_label->setAlignment(Qt::AlignCenter);
	}
}

void LoginSetting::on_userSetting_button_clicked()
{
	emit userSettingRequested();
}

void LoginSetting::on_switchUser_button_clicked()
{
	emit switchUserRequested();   // 热切换
}

void LoginSetting::on_logout_button_clicked()
{
	emit logoutRequested();       // 热切换
}

QPixmap LoginSetting::createAvatarPixmap(const QString& text, int size)
{
	QPixmap pixmap(size, size);
	pixmap.fill(Qt::transparent);

	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);

	// 绘制圆形背景
	QColor backgroundColor = QColor("#fc5b15");  // 主题色
	painter.setBrush(backgroundColor);
	painter.setPen(Qt::NoPen);
	painter.drawEllipse(0, 0, size, size);

	// 绘制文字
	painter.setPen(QColor("#ffffff"));
	QFont font;
	font.setPixelSize(size * 0.5);  // 字体大小为圆形的50%
	font.setBold(true);
	painter.setFont(font);

	// 计算文字位置使其居中
	QFontMetrics fontMetrics(font);
	QRect textRect = fontMetrics.boundingRect(text);
	int x = (size - textRect.width()) / 2;
	int y = (size - textRect.height()) / 2 + fontMetrics.ascent();

	painter.drawText(x, y, text);

	return pixmap;
}