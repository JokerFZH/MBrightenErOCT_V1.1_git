#pragma once

#include <QDialog>

#include "../DBControl/ExamRecordManager.h"


QT_BEGIN_NAMESPACE
namespace Ui { class ExportFormatDialog; };
QT_END_NAMESPACE

class ExportFormatDialog : public QDialog
{
	Q_OBJECT

public:
	ExportFormatDialog(QWidget *parent = nullptr);
	~ExportFormatDialog();

	static ExportFormatDialog* GetInstance();

public:
	void ShowExportDialog();

	void SetExamRecordId(int recordid);

private: 
	void Init();

	bool ConvertToDcm(const QString& inputPath, const QString& outputPath);

	void ConvertDicomToImage(const QString& inDirPath, const QString& outDirPath, int id);

	int CurrentIsDenois(ExamRecord record);

	QString SelectImagePath(ExamRecord record);

private slots:
	void slotBtnCloseClicked();

	void slotBtnChooseClicked();

	void slotBtnExportClicked();

private:
	Ui::ExportFormatDialog *ui;

	int m_RecordId;
};

#define ExportFormatDialogInstance ExportFormatDialog::GetInstance()
