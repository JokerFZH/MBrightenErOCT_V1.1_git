#pragma once

#include <QWidget>
#include "../DBControl/Common.h"

QT_BEGIN_NAMESPACE
namespace Ui { class OCTResultShowHead; };
QT_END_NAMESPACE

class QPrinter;

class OCTResultShowHead : public QWidget
{
	Q_OBJECT

public:
	OCTResultShowHead(QWidget *parent = nullptr);
	~OCTResultShowHead();

signals:
	void signalReportPreView();

	void signalBtnGroupToggled(int id, bool ischecked);

public:
	void SetCheckBoxIndex(std::vector<int> indeVec, std::vector<int> leftVec, std::vector<int> rightVec, std::vector<int> lastVec, std::vector<int> nowVec);

	int GetBtnGroupCheckedId();

	void SetComboxIndex(int index);

	void SetCheckBoxAxesDelamination(Qt::CheckState state);
	void GetCheckBoxLeadingLineStatus(Qt::CheckState state);

	void SetHeadPatientInfo(ExamRecord record, ExamReport report);

	void Set3DViewCheckedState(Qt::CheckState state);

	void SetHeadBtnChecked(int btnID);

	void SetDoubleRecordInfo(std::vector<ExamRecord> v);
	void SetRanDomRecordInfo(std::vector<ExamRecord> v);

	void SetCurrentRecordPath(const QString& path) { m_currentRecordPath = path; }
	void SetCurrentPatient(const QString& name) { m_patient_name = name; }

public:
	std::vector<ExamRecord> m_DoubleRecordVec;
	std::vector<ExamRecord> m_RanDomRecordVec;

private:
	void InitWidget();


private slots:
	void slotBtnResultPreviewClicked();

	void slotBtnFastPrintClicked();

	void slotBtnGroupToggled(int id, bool ischecked);

private:
	Ui::OCTResultShowHead *ui;

	std::vector<int> m_checkBoxIndex;
	std::vector<int> m_LeftcheckBoxIndex;
	std::vector<int> m_RightcheckBoxIndex;
	std::vector<int> m_LastcheckBoxIndex;
	std::vector<int> m_NowcheckBoxIndex;

	int m_ComboxIndex;

	Qt::CheckState m_CheckBoxAxesDelaminationStatus;
	Qt::CheckState m_CheckBoxAxesLeadingLineStatus;

	Qt::CheckState m_3DViewState;

	int m_ModeBtn;

	QString m_currentRecordPath;  // 当前记录的路径
	QString m_patient_name;  // 打印报告的路径
};
 