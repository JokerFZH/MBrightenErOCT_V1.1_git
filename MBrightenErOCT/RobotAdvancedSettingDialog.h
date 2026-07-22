// RobotAdvancedSettingDialog.h
#ifndef ROBOTADVANCEDSETTINGDIALOG_H
#define ROBOTADVANCEDSETTINGDIALOG_H

#include <QDialog>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineHistory>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>
#include <QUrl>
#include <QMessageBox>

class RobotAdvancedSettingDialog : public QDialog
{
	Q_OBJECT

public:
	explicit RobotAdvancedSettingDialog(QWidget* parent = nullptr);
	~RobotAdvancedSettingDialog();

private slots:
	void onLoadStarted();
	void onLoadProgress(int progress);
	void onLoadFinished(bool success);
	void onRefreshClicked();
	void onBackClicked();
	void onForwardClicked();
	void updateNavigationButtons();
private:
	void setupUI();
	void setupWebView();
	void loadWebPage();
	void performAutoSearch(); // 执行自动搜索

	QWebEngineView* m_webView;
	QVBoxLayout* m_mainLayout;
	QHBoxLayout* m_buttonLayout;
	QPushButton* m_backButton;
	QPushButton* m_forwardButton;
	QPushButton* m_refreshButton;
	QLabel* m_statusLabel;
	QProgressBar* m_progressBar;

	QString m_webUrl;
	bool m_isFirstLoad;        // 标记是否是首次加载
	bool m_autoSearchExecuted; // 标记是否已经执行过自动搜索
};

#endif // ROBOTADVANCEDSETTINGDIALOG_H