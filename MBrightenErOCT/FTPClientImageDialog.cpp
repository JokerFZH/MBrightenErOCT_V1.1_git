#include "FTPClientImageDialog.h"
#include "ui_FTPClientImageDialog.h"

FTPClientImageDialog::FTPClientImageDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::FTPClientImageDialog())
{
	ui->setupUi(this);
}

FTPClientImageDialog::~FTPClientImageDialog()
{
	delete ui;
}

void FTPClientImageDialog::InitCompl()
{
}

void FTPClientImageDialog::BtnConnectFtpClicked()
{
}

void FTPClientImageDialog::BtnUnConnectFtpClicked()
{
}

void FTPClientImageDialog::BtnUnloadFtpFileClicked()
{
}

void FTPClientImageDialog::BtnDownloadFtpFileClicked()
{
}
