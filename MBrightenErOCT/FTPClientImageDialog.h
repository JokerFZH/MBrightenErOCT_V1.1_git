#pragma once

#include <QDialog>

QT_BEGIN_NAMESPACE
namespace Ui { class FTPClientImageDialog; };
QT_END_NAMESPACE

class QNetworkAccessManager;

class FTPClientImageDialog : public QDialog
{
	Q_OBJECT

public:
	FTPClientImageDialog(QWidget *parent = nullptr);
	~FTPClientImageDialog();

private:
	void InitCompl();

private slots:
	void BtnConnectFtpClicked();

	void BtnUnConnectFtpClicked();

	void BtnUnloadFtpFileClicked();

	void BtnDownloadFtpFileClicked();

private:
	Ui::FTPClientImageDialog *ui;

	QNetworkAccessManager* p_NetManager;
};
