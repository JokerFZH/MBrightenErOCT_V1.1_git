#pragma once
#ifndef EXAMREPORTDBCTRL_H  
#define EXAMREPORTDBCTRL_H  

#include "DBCtrl.h" 
#include "ExamReportManager.h" 
#include "Common.h" 

#include <QDate>  
#include <QString>  
#include <QVector>  

class ExamReportDBCtrl : public DBCtrl {
public:
	ExamReportDBCtrl();

	// 添加检查报告
	int addExamReport(const ExamReport& er);

	// 查询所有病人  
	QVector<ExamReport> queryAll();
	bool updateExamReport(const ExamReport& er);
	bool deleteExamReport(int exam_id);
	QString generateNewPatientId();
	QVector<ExamReport> queryByIdentityCard(const QString& identity_card);
};

#endif // EXAMREPORTDBCTRL_H  