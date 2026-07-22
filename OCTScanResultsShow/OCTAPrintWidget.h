#pragma once

#ifndef  __OCTAPRINTWIDGET_H__
#define __OCTAPRINTWIDGET_H__

#include <iostream>
#include <QWidget>
#include <QVector>
#include <QStringList>
#include <QPixmap>
#include "ui_OCTAPrintWidget.h"
#include "../DBControl/Common.h"

class ClickableWidget;
class DraggableLineWidget;
class DraggableVerticalLineWidget;
class ScaleBarWidget;

class OCTAPrintWidget : public QWidget
{
	Q_OBJECT

public:
	OCTAPrintWidget(QWidget *parent = nullptr);
	~OCTAPrintWidget();

	void SetPatientInfoOCTA(const ExamReport& report, const ExamRecord& record);
	void LoadPNGImages();																// 加载PNG图片到6个label
	void LoadTIFFImage();																// 加载TIFF图片到label_eyePic
	void UpdateEnlargeImage(int index);													// 更新放大图片到label_enlarge
	void UpdateOctPicImage(int index);													// 更新label_octpic1显示的图片
	void LoadTIFFByIndex(int index);													// 根据索引加载TIFF图片
	void setFilePosition(int value, int total);											// 设置文件位置
	QWidget* getOCTAPrintMainWidget() const;

	void ClearAllImages();
	QString GetSelectedImagePath();														// 获取当前选中的图像路径

signals:
	void signalTiffIndexChanged(int index);

protected:
	bool eventFilter(QObject* obj, QEvent* event) override;
	void resizeEvent(QResizeEvent* event) override;


public slots:
	void slotPaintFirstLine(int index);													// 绘制第一条线
	void slotPaintSecondLine(int index);												// 绘制第二条线
	void slotExternalTiffIndexChanged(int index);										// 索引值发生变化
	void slotDraggableLineYChanged(int y);												// 横线Y坐标变化
	void slotDraggableLineXChanged(int x);												// label_eyePic中竖线X坐标变化
	void slotDraggableLineXChangedEnlarge(int x);										// label_enlarge中竖线X坐标变化
private slots:
	int mapXEnlargeToXEyePic(int xEnlarge) const;										// label_enlarge竖线X坐标映射到label_eyePic竖线X坐标
	int mapXEyePicToXEnlarge(int xEyePic) const;										// label_eyePic竖线X坐标映射到label_enlarge竖线X坐标
	void slotWidget1Clicked();
	void slotWidget2Clicked();
	void slotWidget3Clicked();
	void slotWidget4Clicked();
	void slotWidget5Clicked();
	void slotWidget6Clicked();

private:
	void InitWidget();																	// 初始化界面
	void UpdateSelectedWidget(int index);												// 更新选中的widget（显示紫色边框）

	bool CurrentIsOCTADenois(ExamRecord record) const;

	QPixmap ScaleImageToLabelHeight(const QString& imagePath, int labelHeight);			// 按高度缩放图片

	QPixmap ScaleImageToSquare(const QString& imagePath, int squareSize);


	QColor GetLayerColorFromConfig(int layerIndex);						// 从配置文件读取对应层的颜色
	void DrawLayerLines();												// 在当前TIFF图像上绘制分层线	
	void UpdateScaleBar();

	int mapYToTiffIndex(int y) const;									// Y坐标 → TIFF索引
	int mapTiffIndexToY(int index) const;								// TIFF索引 → Y坐标
	void updateDraggableLinePosition();									// 更新横线位置
	void updateDraggableVerticalLinePosition();							// 更新竖线位置
	// 动态更新label_eyePic中竖线的可拖动X范围
	void updateVerticalLineXRange(int minX, int maxX);
	// 重载：根据图像实际显示区域自动计算范围
	void updateVerticalLineXRange();

	void updateVerticalLineMapping();  // 更新竖线映射关系并同步位置

	std::vector<bool> filterImageByAveragePosition();					// 基于平均值过滤图像

	void getImagePath(QString& path);

	bool handleWidgetEnlargeEvents(QObject* obj, QEvent* event);

public:
	QStringList m_PNGPaths;												// 存储6张PNG图片的路径
	QStringList m_OctPicPaths;											// 存储xxxxx01.png到xxxxx06.png的路径
	QStringList m_TIFFFileList;											// 存储original文件夹中的tiff文件列表

private:
	Ui::OCTAPrintWidgetClass ui;

	ExamReport m_Report;

	ExamRecord m_Record;

	int m_CurrentSelectedIndex;											// 当前选中的widget索引（0-5）
	QVector<QWidget*> m_Widgets;										// 存储6个widget的指针
	QVector<QLabel*> m_PicLabels;										// 存储6个label_pic的指针
	int m_CurrentTIFFIndex;												// 当前显示的tiff图片索引

	QPixmap m_OriginalTIFFPixmap;										// 原始TIFF图像（无分层线）
	std::vector<std::vector<std::vector<int>>> m_LayerData;				// 所有分层数据
	int m_FirstLayerIndex;												// 第一条线的层索引（0-5）
	int m_SecondLayerIndex;												// 第二条线的层索引（0-5）

	int m_GlobalMinY;													// 所有图像第1条分层线的最小Y值
	int m_GlobalMaxY;													// 所有图像第6条分层线的最大Y值
	double m_GlobalScaleY;												// Y方向的缩放比例
	double m_GlobalOffsetY;												// Y方向的偏移量
	double m_ScaleX;													// X方向的缩放比例

	DraggableLineWidget* m_DraggableLine;								// 可拖动横线控件
	DraggableVerticalLineWidget* m_DraggableVerticalLine;				// 可拖动竖线控件
	DraggableVerticalLineWidget* m_DraggableVerticalLineEnlarge;
	bool m_isUpdatingFromExternal;										// 防止循环触发标志

	ScaleBarWidget* p_ScaleBar;
	int m_croppedImageHight;

	int m_StandardCropHeight;											// 标准裁剪高度（原始图像坐标系，基于标准图像）
	int m_StandardImageIndex;											// 标准图像的索引
	int m_CurrentCropTop;												// 当前裁剪区域的上边界（原始图像坐标系）
	int m_CurrentCropBottom;											// 当前裁剪区域的下边界（原始图像坐标系）
	double m_CropScaleX;												// 裁剪区域的X方向缩放比例（保持宽高比）
	double m_CropScaleY;												// 裁剪区域的Y方向缩放比例（保持宽高比）

	QString m_currentImagePath;											// 当前显示图像路径

	//label_enlarge中图片的实际显示范围
	int m_EnlargeImageDisplayTopY;										// PNG图像顶部Y坐标（相对于label_enlarge）
	int m_EnlargeImageDisplayBottomY;									// PNG图像底部Y坐标（相对于label_enlarge）
	int m_EnlargeImageDisplayLeftX;										// PNG图像左侧X坐标（相对于label_enlarge）
	int m_EnlargeImageDisplayRightX;									// PNG图像右侧X坐标（相对于label_enlarge）

	// 添加：label_eyePic中图片的实际显示范围
	int m_EyePicImageDisplayTopY;										// label_eyePic中图片顶部Y坐标
	int m_EyePicImageDisplayBottomY;									// label_eyePic中图片底部Y坐标
	int m_EyePicImageDisplayLeftX;										// label_eyePic中图片左侧X坐标
	int m_EyePicImageDisplayRightX;										// label_eyePic中图片右侧X坐标

	// 添加：原始图片的像素宽度（用于映射）
	int m_EnlargeOriginalImageWidth=0;									// label_enlarge中原始图片的像素宽度（动态获取）
	int m_EyePicOriginalImageWidth=0;									// label_eyePic中原始图片的像素宽度（动态获取）

	// 新增：激活状态跟踪
	bool m_IsDraggingHorizontalLine;
	bool m_IsDraggingVerticalLineEnlarge;
};

#endif // !__OCTAPRINTWIDGET_H__