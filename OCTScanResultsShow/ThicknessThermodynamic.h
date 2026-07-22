#pragma once

#include <QWidget>
#include "ui_ThicknessThermodynamic.h"
#include "../DBControl/Common.h"
#include "../QtCommon/Thermodynamic.h"

class ThicknessThermodynamic : public QWidget
{
	Q_OBJECT

public:
	ThicknessThermodynamic(QWidget *parent = nullptr);
	~ThicknessThermodynamic();
	void SetPatientInfoTT(const ExamReport& report, const ExamRecord& record);
	void LoadBigEnface(const ExamRecord& record);
	void drawSquareOnLabel(QLabel* label);
	void LoadEnface(const ExamRecord& record);
	void LoadThickness();
	void LoadColorBar();
	void LoadOriginal();
	cv::Mat QPixmapToMat(const QPixmap& pixmap);
	QPixmap MatToQPixmap(const cv::Mat& mat);
	void onOpacityChanged(int value);
	void CreateRetinalThickness();
	void setQlabelBackgroundImage(QLabel* label, QPixmap pixmap);
	void setQlabelBackgroundImage(QLabel* label, const QString& path);
	void slotPaintFirstLine(int index);
	void slotPaintSecondLine(int index);
	void SetThickMap(bool set);
	void SetEtdrs(bool set);
	void SetGrid(bool set);
	void SetData(bool set);
	void SetAutoCalCenter(bool set);
private:
	void updateOCTAStyle(QLabel* lineEdit, QString& outText);
	void recoverOCTAStyle(QLabel* lineEdit, QString& outText);
	QLabel m_overlayLabel;
	QString m_imgPath;
	QString m_barPath;
	bool m_etMode = false;
	bool m_gridMode = false;
	bool m_thickMap = false;
	bool m_setData = false;
	bool m_autoCalCenter = true;
	ExamReport m_Report;
	ExamRecord m_Record;
	int m_FirstLayerIndex;
	int m_SecondLayerIndex;
	ETDRSRegions m_etdrs;
	Ui::ThicknessThermodynamicClass ui;
};

