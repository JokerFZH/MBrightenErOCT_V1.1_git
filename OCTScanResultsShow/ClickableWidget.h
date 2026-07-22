#pragma once

#ifndef  __CLICKABLEWIDGET__
#define __CLICKABLEWIDGET__

#include <QWidget>
#include <QMouseEvent>

class ClickableWidget : public QWidget
{
	Q_OBJECT

public:
	ClickableWidget(QWidget* parent = nullptr);

signals:
	void clicked();  // µã»÷ÐÅºÅ

protected:
	void mousePressEvent(QMouseEvent* event) override;
};

#endif // __CLICKABLEWIDGET__