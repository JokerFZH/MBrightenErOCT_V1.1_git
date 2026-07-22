#pragma once
#ifndef PATIENTBUTTONS_H  
#define PATIENTBUTTONS_H  
#include "patientmanager_global.h" 
#include "../DBControl/Common.h"
#include "FilterDialog.h"
#include <QWidget>
#include <QCalendarWidget>
#include <QEvent>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui
{
	class PatientButtons;
}
QT_END_NAMESPACE

class PATIENTMANAGER_EXPORT PatientButtons :
    public QWidget
{
	Q_OBJECT
public:
	explicit PatientButtons(QWidget* parent = nullptr);
	~PatientButtons();

private:
	Ui::PatientButtons* ui;
	bool m_hasSelection = false;

	void initUI();
	QStringList generateBackRangeDates(int start, int end);
public slots:
	void onSelectionCheckResult(bool hasSelection);

private slots:
	void onNewButtonClicked();
	void onChangeButtonClicked();
	void onAdvancedButtonClicked();
	void onSearchClicked();
	void updateDateRange();
	void onTodayButtonClicked();
	void onFilterButtonClicked();

	bool eventFilter(QObject* watched, QEvent* event)  override;
	// 日历控件相关函数
	QCalendarWidget* findCalendarWidget();
	void customizeCalendar(QCalendarWidget* calendar);
signals:
	void newPatientCreated(ExamReport& er);
	void patientInfoChanged(const ExamReport& er);
	void searchRequested(const QString& name, const QString& id, const QString& idCard, const QDate& start, const QDate& end);
	void requestShowTodayPatients(const QDate& day);
	void requestSelectionCheck();

	void requestColumnVisibility(FilterDialog* dialog);
	void columnVisibilityChanged(const QVector<bool>& visibility);
	void advancedSearchRequested(const QString& patientId,
		const QString& identityId,
		const QString& patientName,
		int gender,
		const QDate& birthday,
		int doctorId,
		const QDate& startDate,
		const QDate& endDate);
};
#endif // PATIENTBUTTONS_H  