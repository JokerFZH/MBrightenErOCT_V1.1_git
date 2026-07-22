#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class OCT3DShowWidget; };
QT_END_NAMESPACE

class OCT3DShowWidget : public QWidget
{
	Q_OBJECT

public:
	OCT3DShowWidget(QWidget *parent = nullptr);
	~OCT3DShowWidget();

private:
	Ui::OCT3DShowWidget *ui;
};
