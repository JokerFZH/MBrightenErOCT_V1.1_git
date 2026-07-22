#pragma once

#include <QDialog>

#include "opencv.hpp"

QT_BEGIN_NAMESPACE
namespace Ui { class OCTImageDialog; };
QT_END_NAMESPACE

class OCTImageDialog : public QDialog
{
	Q_OBJECT

public:
	OCTImageDialog(QWidget *parent = nullptr);
	~OCTImageDialog();

	static OCTImageDialog* GetInstance();

public:
	void ShowDialog();

	void SetCVMat(cv::Mat mat,bool isAllShow = false);

	void SetPixMap(QPixmap pm);

	void initCamera();

private:
	Ui::OCTImageDialog *ui;
};

#define OCTImageDialogInstance OCTImageDialog::GetInstance()
