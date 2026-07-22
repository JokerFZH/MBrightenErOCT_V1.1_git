#pragma once
#include "ui_StorageConfiguration.h"
#include <QDialog>
#include <QShowEvent>
#include "../Common/Pubh/CfgPara.h"
#include "../Migration/Service/MigrationService.h"

class StorageConfiguration : public QDialog
{
	Q_OBJECT

public:
	StorageConfiguration(QWidget* parent = nullptr);
	~StorageConfiguration();

	// 从界面控件读取值到成员变量
	void updateFromUI();
	// 从成员变量赋值更新到界面控件
	void updateToUI();

protected:
	void showEvent(QShowEvent* event) override;

private slots:
	void onBackupPathBrowse();
	void onBackupPathBrowseDefault();
	void onApplySettings();
	void onCapacityMigrationToggled(bool enabled);
	void onAutoMigrationToggled(bool enabled);
	void onMaxCapacityChanged(int value);
	void onMigrationDaysChanged(int value);

private:
	void setupConnections();
	void updateConfigToService();
	
	QString stdStringToQString(const std::string& str);
	std::string qStringToStdString(const QString& str);

	Ui::StorageConfiguration ui;
	CfgPara* m_config;
	MigrationService* m_migrationService;
};