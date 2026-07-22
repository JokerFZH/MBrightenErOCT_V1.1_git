#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class OpticDiscStructWidget; };
QT_END_NAMESPACE

class OpticDiscStructWidget : public QWidget
{
	Q_OBJECT

public:
	OpticDiscStructWidget(QWidget *parent = nullptr);
	~OpticDiscStructWidget();

private:
	Ui::OpticDiscStructWidget *ui;
};
