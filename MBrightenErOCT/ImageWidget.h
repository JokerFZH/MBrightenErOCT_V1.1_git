#pragma once

#include <QWidget>
#include <QPixmap.h>
#include <qevent.h>
#include "opencv.hpp"
#include "ui_ImageWidget.h"

class ImageWidget : public QWidget
{
    Q_OBJECT

     QPixmap     originalPixmap;
	double zoomFactor = 1.0;
	int m_oldW;
	int m_oldH;
protected:
  //  void wheelEvent(QWheelEvent* event) override {
		//float zoomChange = event->angleDelta().y() > 0 ? 1.1 : 0.9;
		//zoomFactor *= zoomChange;

		//// 计算缩放后图片的大小 
		//int newWidth = (int)(m_oldW * zoomFactor);
		//int newHeight = (int)(m_oldH * zoomFactor);
		//int newX, newY;
		//if (event->angleDelta().y() > 0) {
		//	newX = (int)(ui.m_image->pos().x() - event->position().x());
		//	newY = (int)(ui.m_image->pos().y() - event->position().y());
		//}
		//else {
		//	newX = (int)(ui.m_image->pos().x() + event->position().x());
		//	newY = (int)(ui.m_image->pos().y() + event->position().y());
		//}
		//newX = ui.m_image->pos().x() - (newWidth - ui.m_image->size().width()) / 2;
		//newY = ui.m_image->pos().y() - (newHeight - ui.m_image->size().height()) / 2;
		//ui.m_image->setGeometry(newX, newY, newWidth, newHeight);
  //  }
  //  void resizeEvent(QResizeEvent* event) override {
  //      if (event->oldSize().width() == event->size().width()
  //          && event->oldSize().height() == event->size().height())
  //      {
  //          return;
  //      }
		//resizeEvent(event);
  //    //  ui.m_image->setGeometry(0,0,event->size().width(), event->size().height());
  // 

  //      // 调用基类的resizeEvent函数，以确保其他可能的处理也被执行
  //      //resizeEvent(event);
  //  }

public:
    ImageWidget(QWidget *parent = nullptr);
    ~ImageWidget();
    void SetData(cv::Mat data);
private:
    Ui::ImageWidgetClass ui;
};
