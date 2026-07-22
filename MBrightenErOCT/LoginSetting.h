#pragma once
#include "../CustomQtWidgets/BaseDialog.h"
#include "ui_LoginSetting.h"
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
	class LoginSetting;
}
QT_END_NAMESPACE

class LoginSetting :
    public BaseDialog
{
	Q_OBJECT

public:
	explicit LoginSetting(QWidget* parent = nullptr);
	~LoginSetting();

	void updateCurrentUserLabel();
	void updateUserAvatar();

private slots:
	void on_userSetting_button_clicked();
	void on_switchUser_button_clicked();
	void on_logout_button_clicked();
signals:
	void userSettingRequested();
	void switchUserRequested();
	void logoutRequested();
private:
	Ui::LoginSetting* ui;
	QWidget* m_contentWidget;

	QPixmap createAvatarPixmap(const QString& text, int size = 100);
};
