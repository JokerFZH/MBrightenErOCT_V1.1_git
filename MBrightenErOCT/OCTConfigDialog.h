#pragma once
#include <QDialog> 
#include "ui_OCTConfigDialog.h"
#include "DataProcess.h" 
#include "Language.h" 
#include "ScanPattern.h" 
#include "SignalControl.h" 
#include "StorageSettings.h" 
#include <QXmlStreamReader>  
#include <QXmlStreamWriter>  
#include <QFile>  
#include <QMessageBox>  
#include "../Common/Pubh/CfgPara.h"

class OCTConfigDialog : public QDialog {
	Q_OBJECT

public:
	explicit OCTConfigDialog(QWidget* parent = nullptr);

private:
	Ui::OCTConfigDialog ui;  
	QVector<QWidget*> pages;

public:
	void initializeUI();
private:
	ScanPattern* m_scanPage;
	DataProcess* m_dataPage;
	StorageSettings* m_storagePage;
	SignalControl* m_signalPage;
	Language* m_langPage;

public slots:
	void updateAllPagesToUI();

private slots:
	void onApplyButtonClicked();
	void onOkButtonClicked();
	void onCancelButtonClicked();
//protected:
//	void closeEvent(QCloseEvent* event);
};