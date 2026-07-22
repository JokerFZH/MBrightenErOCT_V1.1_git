#include "MacularStructWidget.h"
#include "ui_MacularStructWidget.h"

MacularStructWidget::MacularStructWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::MacularStructWidget())
{
	ui->setupUi(this);
}

MacularStructWidget::~MacularStructWidget()
{
	delete ui;
}
