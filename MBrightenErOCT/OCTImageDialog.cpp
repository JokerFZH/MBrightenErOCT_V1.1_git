#include "OCTImageDialog.h"
#include "ui_OCTImageDialog.h"

Q_GLOBAL_STATIC(OCTImageDialog, p_StaticObj)

OCTImageDialog::OCTImageDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::OCTImageDialog())
{
	ui->setupUi(this);
	setWindowFlags(windowFlags() | Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint | Qt::WindowStaysOnTopHint);
}

OCTImageDialog::~OCTImageDialog()
{
	delete ui;
}

OCTImageDialog* OCTImageDialog::GetInstance()
{
	return p_StaticObj;
}

void OCTImageDialog::ShowDialog()
{
	show();
}

void OCTImageDialog::SetCVMat(cv::Mat mat, bool isAllShow)
{
	/*if (isAllShow || !this->isHidden())
	{
		ui->widget->LoadTiffImage(mat);
	}*/
    // 添加输入验证==============================
    if (mat.empty())
    {
        //qWarning() << "OCTImageDialog::SetCVMat - 输入图像数据为空";
        return;
    }

    if (!ui || !ui->widget)
    {
        //qWarning() << "OCTImageDialog::SetCVMat - UI组件未初始化";
        return;
    }

    if (isAllShow || !this->isHidden())
    {
        // 添加异常处理
        try {
            ui->widget->LoadTiffImage(mat);
        }
        catch (const std::exception& e) {
            //qWarning() << "OCTImageDialog::SetCVMat - 加载图像失败:" << e.what();
            return;
        }
    }
    //===========================================
}

void OCTImageDialog::SetPixMap(QPixmap pm)
{
	ui->widget->LoadTiffImage(pm);
}

void OCTImageDialog::initCamera()
{
    ui->widget->InitVTKComplete();
}
