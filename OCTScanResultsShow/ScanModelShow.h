#pragma once

#include <QPushButton>
#include <QToolButton>

#include <curl/curl.h> 

QT_BEGIN_NAMESPACE
namespace Ui { class ScanModelShow; };
QT_END_NAMESPACE


class QPainter;
class FtpCustomLoader;

class ScanModelShow : public QPushButton
{
	Q_OBJECT

public:
	ScanModelShow(QWidget *parent = nullptr);
	~ScanModelShow();

signals:
	void signalScanModelShow(const QString& , const QString& , const int&, const int& examid, const int& recordid);

public:
	void SetScanModelInfo(const QString& ScanMode, const QString& Date, const QString& EyeInfo, const int& examid, const int& recordid);

	QString GetScanMode();
	QString GetDate();
	int GetEyeInfo();

	int GetScanModelId();
	int GetScanModelRecordId();

	static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
		((std::string*)userp)->append((char*)contents, size * nmemb);
		return size * nmemb;
	}

protected:
	void contextMenuEvent(QContextMenuEvent* event) override;

private:
	bool PriCompareString(const QString& s1, const QString& s2);

	void ConvertTiffToDicom(const QString& tiffpath, const QString& dicomPath);

	void UploadToOrthanc();
	void UploadToOrthanc(const QString& orthancUrl, const QString& dicomFilePath);


private slots:
	void slotBtnClicked();

private:
	Ui::ScanModelShow *ui;

	int m_ExamID;

	int m_RecordID;

	FtpCustomLoader* p_loader;
};
