#pragma once

#include <QDialog>
#include <QMovie>

QT_BEGIN_NAMESPACE
namespace Ui { class WaitTimeDialog; };
QT_END_NAMESPACE

class WaitTimeDialog : public QDialog
{
	Q_OBJECT

public:
	WaitTimeDialog(QWidget *parent = nullptr);
	~WaitTimeDialog();

	static WaitTimeDialog* GetInstance();

public:
	void InitGifMovie();

	void SetWaitTimeDialogParent(QWidget* w);

	//void ShowWaitTimeDialog();

	//void CloseWaitTimeDialog();

	void SetDialogText(const QString& text);

public slots:
	void ShowWaitTimeDialog();

	void CloseWaitTimeDialog();

private:
	Ui::WaitTimeDialog *ui;

	QMovie* p_movie;
};

#define WaitTimeDialogInstance WaitTimeDialog::GetInstance()