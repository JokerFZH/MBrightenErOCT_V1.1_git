#pragma once
#include "dbcontrol_global.h"
#ifndef EXAMREPORTMANAGER_H
#define EXAMREPORTMANAGER_H
#include <QList>
#include "ExamReportDBCtrl.h"
#include "Common.h"

class DBCONTROL_EXPORT ExamReportManager
{
public:
	static ExamReportManager* GetInstance();

	// 获取全部检查报告
	const QList<ExamReport>& getExamReportList() const;

	// 添加、修改、删除、同步等
	bool addReport(ExamReport& er);
	bool updateReport(const ExamReport& er);
	bool deleteReport(int examId);
	bool reloadFromDB();

	// 按Id检索
	const ExamReport* getReportById(int examId) const;

	// 生成新的患者ID
	QString generateNewPatientId();

	// 按患者ID检索同一个患者的 ExamReport 列表
	QList<ExamReport> getReportsByPatientId(const QString& patientId) const;

	// 按证件ID检索同一个患者的 ExamReport 列表
	QList<ExamReport> getReportsByIdentityCard(const QString& identity_card) const;

private:
	ExamReportManager();
	QList<ExamReport> m_reportList;
};
#endif // EXAMREPORTMANAGER_H