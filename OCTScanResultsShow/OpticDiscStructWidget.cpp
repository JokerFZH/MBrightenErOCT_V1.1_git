#include "OpticDiscStructWidget.h"
#include "ui_OpticDiscStructWidget.h"

OpticDiscStructWidget::OpticDiscStructWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::OpticDiscStructWidget())
{
	ui->setupUi(this);
}

OpticDiscStructWidget::~OpticDiscStructWidget()
{
	delete ui;
}
