#include "OCT3DShowWidget.h"
#include "ui_OCT3DShowWidget.h"

OCT3DShowWidget::OCT3DShowWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::OCT3DShowWidget())
{
	ui->setupUi(this);
}

OCT3DShowWidget::~OCT3DShowWidget()
{
	delete ui;
}
