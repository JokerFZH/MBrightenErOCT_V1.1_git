#pragma once

#include <QGraphicsView>

class DisplayTiffShowView  : public QGraphicsView
{
	Q_OBJECT

public:
	DisplayTiffShowView(QWidget *parent);
	~DisplayTiffShowView();

signals:
	void signalTiffShowViewClicked();	
protected:
	void mousePressEvent(QMouseEvent* event) override;
	void wheelEvent(QWheelEvent* event) override;
};
