#pragma once
#ifndef USERSETTINGDIALOG_H  
#define USERSETTINGDIALOG_H  
#include "ui_UserSettingDialog.h" 
#include "../DBControl/Common.h"
#include "../CustomQtWidgets/BaseDialog.h"
#include <QDialog>  

namespace Ui {
	class UserSettingDialog;
}

class UserSettingDialog : public BaseDialog
{
	Q_OBJECT

public:
	explicit UserSettingDialog(QWidget* parent = nullptr);
	~UserSettingDialog();

public:
	void updateCurrentUserLabel();
	void loadUserTableFromDB();
	void updateControlVisibility();   // 按当前用户权限 显/隐控件

private:
	void populatePowerCombo();        // 根据权限填充下拉列表
	void adjustDialogSize(bool showFrame);        // 根据权限填充下拉列表
private:
	Ui::UserSettingDialog* ui;
	QWidget* m_contentWidget;
	enum Mode { None, Add, Edit };
	Mode m_mode = None;
	int  m_editUserId = -1;

	QList<User>           m_displayList;  // 用户列表

protected:
	void showEvent(QShowEvent* event) override;
private slots:
	void on_addButton_clicked();
	void on_changeButton_clicked();
	void on_deleteButton_clicked();
	void on_OkButton_clicked();
	void on_cancelButton_clicked();
	void on_user_table_selectionChanged();
};

#endif // USERSETTINGDIALOG_H  