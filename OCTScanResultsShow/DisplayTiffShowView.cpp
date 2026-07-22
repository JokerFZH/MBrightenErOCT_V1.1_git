#include "DisplayTiffShowView.h"

#include <QWheelEvent>

DisplayTiffShowView::DisplayTiffShowView(QWidget *parent)
	: QGraphicsView(parent)
{}

DisplayTiffShowView::~DisplayTiffShowView()
{}

void DisplayTiffShowView::mousePressEvent(QMouseEvent* event)
{
	emit signalTiffShowViewClicked();
}

void DisplayTiffShowView::wheelEvent(QWheelEvent * event)
{
	event->ignore();
}

