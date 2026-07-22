#include "AddTiffWidgetThread.h"

#include <QGridLayout>
#include <QMetaObject>

#include "DisplayTiffWidget.h"
#include "ScanStructWidget.h"

#include "../3D-Viewer/WaitTimeDialog.h"

AddTiffWidgetThread::AddTiffWidgetThread()
	:m_count(0)
{}

AddTiffWidgetThread::~AddTiffWidgetThread()
{}

void AddTiffWidgetThread::SetAddTiffPath(const QString & dirPath)
{
	m_dirPath = dirPath;
}

void AddTiffWidgetThread::SetTiffCount(const int& count)
{
	m_count = count;
}

void AddTiffWidgetThread::run()
{
	//Ìí¼Ótiff´°¿Ú
	emit signalClearTiffWidget();


	emit singalWorkStart();

	emit signalCreateTiffWidget(m_count, m_dirPath);
	
	emit signalCreateAxes();

	QThread::msleep(1000);
	emit singalWorkEnd();

	/*if (m_count != 0)
		WaitTimeDialogInstance->CloseWaitTimeDialog();*/
	if (m_count != 0)
	{
		QMetaObject::invokeMethod(WaitTimeDialogInstance, &WaitTimeDialog::CloseWaitTimeDialog, Qt::QueuedConnection);
	}
}
