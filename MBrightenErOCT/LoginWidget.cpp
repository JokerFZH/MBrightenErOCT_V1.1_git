#include "LoginWidget.h"  
#include "ui_loginwidget.h"  
#include <QPainter>  
#include <QMouseEvent>  
#include <QRegion>  
#include <QMessageBox> 
#include <QEvent> 
#include <QSettings>
#include "../Common/Pubh/CfgPara.h"
#include "../DBControl/Common.h"
#include "../DBControl/CurContext.h"
#include "../DBControl/UserManager.h"
LoginWidget::LoginWidget(Mode mode, QWidget* parent)
	: QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowSystemMenuHint)
	, ui(new Ui::LoginWidget)
	, m_background(":/Login/resource/login.png")
	, m_mode(mode)
{
	ui->setupUi(this);
	initUiForMode();
	// 透明背景  
	setAttribute(Qt::WA_TranslucentBackground);
	// 固定为背景图大小  
	resize(m_background.size());
	// 设置遮罩，只对不透明区域响应鼠标  
	setMask(m_background.mask());


	QSize userLabelSize = ui->label_user->size();
	QSize passLabelSize = ui->label_pass->size();
 
	ui->label_user->setPixmap(QPixmap(":/Login/resource/user_unselected.png")
		.scaled(userLabelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	ui->label_pass->setPixmap(QPixmap(":/Login/resource/pass_unselected.png")
		.scaled(passLabelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));

	ui->userEdit->installEventFilter(this);
	ui->passEdit->installEventFilter(this);
	ui->passEdit->setEchoMode(QLineEdit::Password);
  
	std::string userName = CfgPara::GetInstance()->m_lastUserName;
	// 上一次登录的用户名  
	ui->userEdit->setText(QString::fromStdString(CfgPara::GetInstance()->m_lastUserName));

	// 加载版本信息
	loadVersionInfo();

	connect(ui->loginButton, &QPushButton::clicked, this, &LoginWidget::handleLogin);
	connect(ui->userEdit, &QLineEdit::returnPressed, this, &LoginWidget::handleLogin);
	connect(ui->passEdit, &QLineEdit::returnPressed, this, &LoginWidget::handleLogin);

	connect(ui->exitButton, &QPushButton::clicked, this, [=]() {
		emit loginCanceled();
		close();
		});
}

LoginWidget::~LoginWidget()
{
	delete ui;
}

void LoginWidget::setMode(Mode m)
{
	if (m_mode == m) return;
	m_mode = m;
	initUiForMode();
}

void LoginWidget::initUiForMode()
{
	if (!ui) return;
	if (m_mode == Startup)
		ui->exitButton->setText("退出");
	else                       
		ui->exitButton->setText("取消");
}

void LoginWidget::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	p.drawPixmap(rect(), m_background);
}

void LoginWidget::mousePressEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton) {
		QPoint globalPt = event->globalPosition().toPoint();
		m_dragPosition = globalPt - frameGeometry().topLeft();
		event->accept();
	}
}

void LoginWidget::mouseMoveEvent(QMouseEvent* event)
{
	if (event->buttons() & Qt::LeftButton) {
		QPoint globalPt = event->globalPosition().toPoint();
		move(globalPt - m_dragPosition);
		event->accept();
	}
}

bool LoginWidget::eventFilter(QObject* watched, QEvent* event)
{
	if (event->type() == QEvent::FocusIn)
	{
		if (watched == ui->userEdit)
		{
			updateIcons(true);
		}
		else if (watched == ui->passEdit)
		{
			updateIcons(false);
		}
	}
	return QWidget::eventFilter(watched, event);
}

void LoginWidget::updateIcons(bool userFocused)
{
	QPixmap user_selected(":/Login/resource/user.png");
	QPixmap user_unselected(":/Login/resource/user_unselected.png");
	QPixmap pass_selected(":/Login/resource/pass.png");
	QPixmap pass_unselected(":/Login/resource/pass_unselected.png");

	QSize userLabelSize = ui->label_user->size();
	QSize passLabelSize = ui->label_pass->size();

	if (userFocused) {
		ui->label_user->setPixmap(user_selected.scaled(userLabelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
		ui->label_pass->setPixmap(pass_unselected.scaled(passLabelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	}
	else {
		ui->label_user->setPixmap(user_unselected.scaled(userLabelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
		ui->label_pass->setPixmap(pass_selected.scaled(passLabelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	}
}

void LoginWidget::loadVersionInfo()
{
	QSettings settings("../conf/Version.ini", QSettings::IniFormat);
	settings.beginGroup("Version");

	QString majorVersion = settings.value("Major", "1").toString();
	QString fullVersion = settings.value("FullVersion", "1.1.0.1").toString();

	QString versionText = QString("发布版本: V%1\n版本: V%2").arg(majorVersion, fullVersion);

	//if (!releaseDate.isEmpty()) {
	//	versionText += QString(" (%1)").arg(releaseDate);
	//}

	//// 添加描述
	//if (!description.isEmpty()) {
	//	versionText += QString(" - %1").arg(description);
	//}

	// 版本信息
	if (ui->versionInfo_lb) {
		ui->versionInfo_lb->setText(versionText);
	}

	settings.endGroup();
}

void LoginWidget::handleLogin()
{
	QString username = ui->userEdit->text().trimmed();
	QString password = ui->passEdit->text();
	
	if (username.isEmpty() || password.isEmpty()) {
		ui->lbInfo->setText("请输入用户名和密码！");
		return;
	} 
	bool ok = false;
	User foundUser;  // 记录当前匹配到的用户
	const QList<User>& users = UserManager::GetInstance()->getUserList();
	for (const User& u : users) {
		if (u.username == username && u.password == password) {
			ok = true;
			foundUser = u;
			break;
		}
	}

	if (ok) {
		// 保存用户名到配置  
		std::string path = "../conf/System.xml";
		CfgPara::GetInstance()->m_lastUserName = username.toStdString();
		CfgPara::GetInstance()->SaveSystemConfigToFile(path);

		// 记录当前用户
		CurContext::GetInstance()->setCurUser(foundUser);

		emit loginSuccess();
		close();
	}
	else {
		ui->lbInfo->setText("请输入正确的用户名和密码！");
		ui->passEdit->clear();
		ui->passEdit->setFocus();
	}
}
