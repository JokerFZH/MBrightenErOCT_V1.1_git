#pragma once

#include <QDialog>
#include <QString>
#include <QMap>
#include <QTableWidget>
#include "../DBControl/common.h"
#include "PDFPreviewDialog.h"

QT_BEGIN_NAMESPACE
namespace Ui { class HistoryPrintDialog; };
QT_END_NAMESPACE

class HistoryPrintDialog : public QDialog
{
	Q_OBJECT

public:
	HistoryPrintDialog(QWidget *parent = nullptr);
	~HistoryPrintDialog();

	void setPatientRecord(const ExamRecord& record);

	void loadPDFFiles();

private slots:
	void slotBtnOkClicked();

	void slotBtnCancelClicked();

	void slotTableSelectionChanged();

	void slotShowPDFPreview(const QModelIndex& index);

	void slotSearchTextChanged(const QString& text);

private:
	void InitUI();

	void ScanPDFFiles(const QString& dirPath);

	bool PrintPDFFile(const QString& pdfPath);

	QString FormatFileSize(qint64 size);

	bool PrintPDFFileOptimized(const QString& pdfPath);

	void filterFiles(const QString& filter);

	// 异常安全的数据加载
	bool loadPDFFilesWithExceptionHandling();

private:
	Ui::HistoryPrintDialog *ui;

	ExamRecord m_record;
	QStringList m_pdfFilePaths;
	QString m_selectedPDFPath;
	QMap<int, QString> m_fileNameCache;
};
