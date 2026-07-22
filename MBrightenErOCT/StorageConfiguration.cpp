#include "StorageConfiguration.h"
#include "../Common/Pubh/CfgPara.h"
#include "../Migration/Migration.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QStorageInfo>
#include <QDebug>

StorageConfiguration::StorageConfiguration(QWidget* parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	m_config = CfgPara::GetInstance();
	m_migrationService = MigrationService::GetInstance();

	// 设置连接
	setupConnections();
}

StorageConfiguration::~StorageConfiguration()
{
}

QString StorageConfiguration::stdStringToQString(const std::string& str)
{
	return QString::fromStdString(str);
}

std::string StorageConfiguration::qStringToStdString(const QString& str)
{
	return str.toStdString();
}

void StorageConfiguration::setupConnections()
{
	// 路径浏览按钮
	connect(ui.pushButton_browseBackupPath, &QPushButton::clicked,
		this, &StorageConfiguration::onBackupPathBrowse);
	connect(ui.pushButton_browseBackupPath_default, &QPushButton::clicked,
		this, &StorageConfiguration::onBackupPathBrowseDefault);

	// 应用设置按钮
	connect(ui.pushButton_applySettings, &QPushButton::clicked,
		this, &StorageConfiguration::onApplySettings);

	// 容量迁移复选框
	connect(ui.checkBox_enableCapacityMigration, &QCheckBox::toggled,
		this, &StorageConfiguration::onCapacityMigrationToggled);

	// 定期迁移复选框
	connect(ui.checkBox_enableAutoMigration, &QCheckBox::toggled,
		this, &StorageConfiguration::onAutoMigrationToggled);

	// spinBox值变化时立即保存配置
	connect(ui.spinBox_maxCapacity, QOverload<int>::of(&QSpinBox::valueChanged),
		this, &StorageConfiguration::onMaxCapacityChanged);
	connect(ui.spinBox_migrationDays, QOverload<int>::of(&QSpinBox::valueChanged),
		this, &StorageConfiguration::onMigrationDaysChanged);
}

void StorageConfiguration::showEvent(QShowEvent* event)
{
	QWidget::showEvent(event);
	updateToUI();
}

void StorageConfiguration::updateFromUI()
{
	// 只处理路径配置，其他配置项通过实时监听器保存
	m_config->sysForderFolder = qStringToStdString(ui.lineEdit_ForderPath->text());
	m_config->backupPath = qStringToStdString(ui.lineEdit_backupPath->text());
}

void StorageConfiguration::updateToUI()
{
	// 将配置更新到界面
	ui.lineEdit_ForderPath->setText(stdStringToQString(m_config->sysForderFolder));
	ui.lineEdit_backupPath->setText(stdStringToQString(m_config->backupPath));
	ui.spinBox_maxCapacity->setValue(m_config->maxPrimaryCapacityGB);
	ui.spinBox_migrationDays->setValue(m_config->autoMigrationDays);
	ui.checkBox_enableCapacityMigration->setChecked(m_config->enableCapacityMigration);
	ui.checkBox_enableAutoMigration->setChecked(m_config->enableAutoMigration);
}

void StorageConfiguration::onBackupPathBrowse()
{
	QString dir = QFileDialog::getExistingDirectory(this, "选择备份路径",
		ui.lineEdit_backupPath->text());
	if (!dir.isEmpty()) {
		ui.lineEdit_backupPath->setText(dir);
	}
}

void StorageConfiguration::onBackupPathBrowseDefault()
{
	QString dir = QFileDialog::getExistingDirectory(this, "选择主存储路径",
		ui.lineEdit_ForderPath->text());
	if (!dir.isEmpty()) {
		ui.lineEdit_ForderPath->setText(dir);
	}
}

void StorageConfiguration::onApplySettings()
{
	// 验证主存储路径
	QString primaryPath = ui.lineEdit_ForderPath->text();
	QString backupPath = ui.lineEdit_backupPath->text();

	if (primaryPath.isEmpty()) {
		QMessageBox::warning(this, "配置错误", "请设置主存储路径");
		return;
	}

	if (!QDir(primaryPath).exists()) {
		QMessageBox::warning(this, "配置错误", "主存储路径不存在");
		return;
	}

	// 验证备份路径（如果启用了迁移功能）
	if (ui.checkBox_enableCapacityMigration->isChecked() ||
		ui.checkBox_enableAutoMigration->isChecked()) {
		if (backupPath.isEmpty()) {
			QMessageBox::warning(this, "配置错误", "启用迁移功能时必须设置备份路径");
			return;
		}

		if (!QDir().mkpath(backupPath)) {
			QMessageBox::warning(this, "配置错误", "无法创建备份路径");
			return;
		}
	}

	// 保存路径配置
	m_config->sysForderFolder = qStringToStdString(primaryPath);
	m_config->backupPath = qStringToStdString(backupPath);
	m_config->SaveOCTConfigToFile("");

	// 更新迁移服务配置
	updateConfigToService();

	QMessageBox::information(this, "配置成功", "存储配置已成功保存并应用");
}


void StorageConfiguration::onCapacityMigrationToggled(bool enabled)
{
	ui.spinBox_maxCapacity->setEnabled(enabled);
	ui.label_maxCapacity->setEnabled(enabled);
	
	// 立即保存配置更改
	m_config->enableCapacityMigration = enabled;
	m_config->SaveOCTConfigToFile("");
	
	// 更新迁移服务配置
	updateConfigToService();
}

void StorageConfiguration::onAutoMigrationToggled(bool enabled)
{
	ui.spinBox_migrationDays->setEnabled(enabled);
	ui.label_migrationDays->setEnabled(enabled);
	
	// 立即保存配置更改
	m_config->enableAutoMigration = enabled;
	m_config->SaveOCTConfigToFile("");
	
	// 更新迁移服务配置
	updateConfigToService();
}

void StorageConfiguration::onMaxCapacityChanged(int value)
{
	// 立即保存最大容量配置
	m_config->maxPrimaryCapacityGB = value;
	m_config->SaveOCTConfigToFile("");
	
	// 更新迁移服务配置
	updateConfigToService();
}

void StorageConfiguration::onMigrationDaysChanged(int value)
{
	// 立即保存迁移天数配置
	m_config->autoMigrationDays = value;
	m_config->SaveOCTConfigToFile("");
	
	// 更新迁移服务配置
	updateConfigToService();
}

void StorageConfiguration::updateConfigToService()
{
	if (m_migrationService) {
		// 更新路径
		QString primaryPath = QString::fromStdString(m_config->sysForderFolder);
		QString backupPath = QString::fromStdString(m_config->backupPath);
		m_migrationService->setPaths(primaryPath, backupPath);
		
		// 重启监控以应用新配置
		// 监控会从CfgPara读取最新的配置（maxPrimaryCapacityGB, autoMigrationDays等）
		m_migrationService->stopMonitoring();
		m_migrationService->startMonitoring(60000); // 60秒检查一次
		
		qDebug() << "[StorageConfiguration] Migration service config updated and monitoring restarted";
	}
}