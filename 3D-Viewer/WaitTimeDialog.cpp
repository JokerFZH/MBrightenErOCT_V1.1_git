#include "WaitTimeDialog.h"
#include "ui_WaitTimeDialog.h"

#include <QMovie>
#include <QTimer>
#include <QDir>

Q_GLOBAL_STATIC(WaitTimeDialog, p_StaticDialog);

WaitTimeDialog::WaitTimeDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::WaitTimeDialog())
{
	ui->setupUi(this);
	// 移除标题栏
	setWindowFlags(Qt::FramelessWindowHint);

	// 设置背景透明
	setAttribute(Qt::WA_TranslucentBackground);

}

WaitTimeDialog::~WaitTimeDialog()
{	
	delete ui;
}

WaitTimeDialog* WaitTimeDialog::GetInstance()
{
	return p_StaticDialog;
}

void WaitTimeDialog::InitGifMovie()
{
	if (!p_movie)
	{
		p_movie = new QMovie(this);
	}

	auto gifpath = QApplication::applicationDirPath();
	QDir dir(gifpath);
	dir.cdUp();
	dir.cdUp();
	//dir.cd("3D-Viewer");
	dir.cd("resources");
	//gifpath = dir.absolutePath() + "/run.gif";
	gifpath = "../resources/run.gif";
	//p_movie->setFileName(":/GOYI_3DViewer/resource/run111.gif");
	p_movie->setFileName(gifpath);
	p_movie->setScaledSize(QSize(150, 150));
	p_movie->setSpeed(200);
	//p_movie->setCacheMode(QMovie::CacheAll);
	ui->label_GIf->setMovie(p_movie);
	ui->label_GIf->setScaledContents(true);
	p_movie->start();
}

void WaitTimeDialog::SetWaitTimeDialogParent(QWidget* w)
{
	setParent(w);
	setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
}

void WaitTimeDialog::ShowWaitTimeDialog()
{
	ui->label_Text->setText(QString::fromLocal8Bit("加载中..."));
	InitGifMovie();
	show();
}

void WaitTimeDialog::CloseWaitTimeDialog()
{
	if (p_movie) {
		p_movie->stop();
		close();
	}

	/*
	this->close();
	this->deleteLater();
	WaitTimeDialogInstance = nullptr;
	*/
}

void WaitTimeDialog::SetDialogText(const QString& text)
{
	ui->label_Text->setText(text);
}
