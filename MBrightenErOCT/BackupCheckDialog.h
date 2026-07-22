#pragma once
#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "../Migration/Service/MigrationService.h"

class BackupCheckDialog : public QDialog
{
	Q_OBJECT

public:
	enum BackupReason {
		CapacityLimit,    // 容量达到限制
		ScheduledTime,    // 定期备份时间到了
		BothReasons       // 两种原因都满足
	};

	BackupCheckDialog(BackupReason reason, int recordCount, QWidget* parent = nullptr);

	bool isConfirmed() const { return m_confirmed; }

private slots:
	void onBackupNow();
	void onBackupLater();
	void onUpdateProgress(int current, int total);
	void onBackupCompleted(int successCount, int failCount);

signals:
	void backupConfirmed();
	void backupCanceled();

private:
	void setupUI();
	void startBackup();

	BackupReason m_reason;
	int m_recordCount;
	bool m_confirmed;

	QLabel* m_messageLabel;
	QLabel* m_detailLabel;
	QProgressBar* m_progressBar;
	QPushButton* m_backupNowBtn;
	QPushButton* m_backupLaterBtn;
	QPushButton* m_closeBtn;
};