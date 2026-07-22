#pragma once
#include "DBCtrl.h"
#include <QString>
#include <QVector>
#include "Common.h"

class ExamItemDBCtrl : public DBCtrl {
public:
	ExamItemDBCtrl();

	int addExamItem(const ExamItem& item);
	QVector<ExamItem> queryAll();
	bool updateExamItem(const ExamItem& item);
	bool deleteExamItem(int exam_item_id);
	QString getExamItemNameById(int exam_item_id);
};