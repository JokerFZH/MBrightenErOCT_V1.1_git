#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class MacularStructWidget; };
QT_END_NAMESPACE

class MacularStructWidget : public QWidget
{
	Q_OBJECT

public:
	MacularStructWidget(QWidget *parent = nullptr);
	~MacularStructWidget();

private:
	Ui::MacularStructWidget *ui;
};
