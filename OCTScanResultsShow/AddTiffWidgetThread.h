#pragma once

#include <QThread>

class QGridLayout;
class QWidget;
class ScanStructWidget;

class AddTiffWidgetThread  : public QThread
{
	Q_OBJECT

public:
	AddTiffWidgetThread();
	~AddTiffWidgetThread();

signals:
	void signalCreateTiffWidget(int index, QString path);
	void signalClearTiffWidget();
	void signalCreateAxes();
	void singalWorkStart();
	void singalWorkEnd();

public:
	void SetAddTiffPath(const QString& dirPath);

	void SetTiffCount(const int& count);

protected:
	void run() override;

private:
	QString m_dirPath;

	int m_count;
};
