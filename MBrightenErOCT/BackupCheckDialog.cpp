#include "BackupCheckDialog.h"
#include "../Migration/Service/MigrationService.h"
#include <QMessageBox>

BackupCheckDialog::BackupCheckDialog(BackupReason reason, int recordCount, QWidget* parent)
	: QDialog(parent), m_reason(reason), m_recordCount(recordCount), m_confirmed(false)
{
	setWindowTitle("备份提醒");
	setModal(true);
	resize(400, 200);

	setupUI();

	// 连接迁移服务信号
	auto* migrationService = MigrationService::GetInstance();
	connect(migrationService, &MigrationService::taskProgress,
		this, &BackupCheckDialog::onUpdateProgress);
	connect(migrationService, &MigrationService::allTasksCompleted,
		this, &BackupCheckDialog::onBackupCompleted);
}

void BackupCheckDialog::setupUI()
{
	QVBoxLayout* mainLayout = new QVBoxLayout(this);

	// 消息标签
	m_messageLabel = new QLabel;
	QString reasonText;
	switch (m_reason) {
	case CapacityLimit:
		reasonText = "主存储路径容量已达到设定限制";
		break;
	case ScheduledTime:
		reasonText = "已到达定期备份时间";
		break;
	case BothReasons:
		reasonText = "主存储容量已满且到达定期备份时间";
		break;
	}
	m_messageLabel->setText(reasonText);
	m_messageLabel->setWordWrap(true);

	// 详细信息标签
	m_detailLabel = new QLabel(QString("系统检测到需要备份 %1 条记录到备份路径。").arg(m_recordCount));
	m_detailLabel->setWordWrap(true);

	// 进度条（初始隐藏）
	m_progressBar = new QProgressBar;
	m_progressBar->setVisible(false);

	// 按钮
	QHBoxLayout* buttonLayout = new QHBoxLayout;
	m_backupNowBtn = new QPushButton("立即备份");
	m_backupLaterBtn = new QPushButton("稍后备份");
	m_closeBtn = new QPushButton("关闭");
	m_closeBtn->setVisible(false);

	buttonLayout->addStretch();
	buttonLayout->addWidget(m_backupNowBtn);
	buttonLayout->addWidget(m_backupLaterBtn);
	buttonLayout->addWidget(m_closeBtn);

	mainLayout->addWidget(m_messageLabel);
	mainLayout->addWidget(m_detailLabel);
	mainLayout->addWidget(m_progressBar);
	mainLayout->addLayout(buttonLayout);

	// 连接信号
	connect(m_backupNowBtn, &QPushButton::clicked, this, &BackupCheckDialog::onBackupNow);
	connect(m_backupLaterBtn, &QPushButton::clicked, this, &BackupCheckDialog::onBackupLater);
	connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void BackupCheckDialog::onBackupNow()
{
	m_confirmed = true;
	emit backupConfirmed();
	startBackup();
}

void BackupCheckDialog::onBackupLater()
{
	m_confirmed = false;
	emit backupCanceled();
	accept();
}

void BackupCheckDialog::startBackup()
{
	m_backupNowBtn->setEnabled(false);
	m_backupLaterBtn->setEnabled(false);
	m_progressBar->setVisible(true);

	m_detailLabel->setText("正在执行备份操作，请稍候...");
}

void BackupCheckDialog::onUpdateProgress(int current, int total)
{
	m_progressBar->setMaximum(total);
	m_progressBar->setValue(current);

	m_detailLabel->setText(QString("正在备份 %1/%2 条记录...").arg(current).arg(total));
}

void BackupCheckDialog::onBackupCompleted(int successCount, int failCount)
{
	m_progressBar->setVisible(false);
	m_backupNowBtn->setVisible(false);
	m_backupLaterBtn->setVisible(false);
	m_closeBtn->setVisible(true);

	QString resultText = QString("备份完成！\n成功: %1 条\n失败: %2 条").arg(successCount).arg(failCount);
	m_detailLabel->setText(resultText);

	if (failCount > 0) {
		m_messageLabel->setText("备份过程中出现错误，请检查日志。");
	}
	else {
		m_messageLabel->setText("所有记录已成功备份到指定路径。");
	}
}