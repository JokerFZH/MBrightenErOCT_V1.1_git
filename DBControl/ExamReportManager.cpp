#include "ExamReportManager.h"

ExamReportManager* ExamReportManager::GetInstance()
{
	static ExamReportManager instance;
	return &instance;
}

ExamReportManager::ExamReportManager() 
{
	reloadFromDB();
}

const QList<ExamReport>& ExamReportManager::getExamReportList() const
{
	return m_reportList;
}

bool ExamReportManager::addReport(ExamReport& er)
{
	ExamReportDBCtrl dbCtrl;
	int id = dbCtrl.addExamReport(er);
	if (id > 0) {
		er.exam_id = id;
		m_reportList.append(er);
		return true;
	}
	return false;
}

bool ExamReportManager::updateReport(const ExamReport& er)
{
	ExamReportDBCtrl dbCtrl;
	if (dbCtrl.updateExamReport(er)) {
		for (auto& rep : m_reportList) {
			if (rep.exam_id == er.exam_id) {
				rep = er;
				return true;
			}
		}
	}
	return false;
}

bool ExamReportManager::deleteReport(int examId)
{
	ExamReportDBCtrl dbCtrl;
	if (dbCtrl.deleteExamReport(examId)) {
		for (int i = 0; i < m_reportList.size(); ++i) {
			if (m_reportList[i].exam_id == examId) {
				m_reportList.removeAt(i);
				return true;
			}
		}
	}
	return false;
}

bool ExamReportManager::reloadFromDB()
{
	m_reportList.clear();
	ExamReportDBCtrl dbCtrl;
	if (!dbCtrl.isConnect()) return false;
	QVector<ExamReport> fromDb = dbCtrl.queryAll();
	for (const auto& er : fromDb) m_reportList.append(er);
	return true;
}

const ExamReport* ExamReportManager::getReportById(int examId) const
{
	for (const auto& er : m_reportList)
		if (er.exam_id == examId)
			return &er;
	return nullptr;
}

QString ExamReportManager::generateNewPatientId()
{
	ExamReportDBCtrl dbCtrl;
	return dbCtrl.generateNewPatientId();
}

QList<ExamReport> ExamReportManager::getReportsByPatientId(const QString& patientId) const
{
	QList<ExamReport> result;
	for (const auto& er : m_reportList) {
		if (er.patient_id == patientId) {
			result.append(er);
		}
	}
	return result;
}

QList<ExamReport> ExamReportManager::getReportsByIdentityCard(const QString& identity_card) const
{
	QList<ExamReport> result;
	for (const auto& er : m_reportList) {
		if (er.identity_card == identity_card)
			result.append(er);
	}
	return result;
}