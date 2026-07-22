#pragma once
#ifndef EXAMRECORDDBCTRL_H  
#define EXAMRECORDDBCTRL_H  

#include "dbcontrol_global.h"
#include "DBCtrl.h"  
#include "Common.h"
#include <QTime>  
#include <QString>  
#include <QVector>  

class DBCONTROL_EXPORT ExamRecordDBCtrl : public DBCtrl {
public:
	ExamRecordDBCtrl();

	// ���Ӽ���¼  
	int addExamRecord(const ExamRecord& er);

	// ��ѯ���м���¼  
	QVector<ExamRecord> queryAll();

	// ����  
	bool updateExamRecord(const ExamRecord& er);

	// ɾ��  
	bool deleteExamRecord(int record_id);

	// ��ȡmode name
	QString getExamItemNameById(int exam_item_id);

	// 更新备注字段
	bool updateComment(int record_id, const QString& comment);

	// 获取备注字段
	QString getComment(int record_id);

	//获取单条记录目录
	QString getOriginalFilePath(int record_id);
	bool updateOffsetX(int record_id, const double& offset_x);
	bool updateOffsetY(int record_id, const double& offset_y);
	bool updateOffsetAngleOfRation(int record_id, const double& angle_of_ration);
	bool updateScanPicOffSetInfo(int record_id, const std::vector<double> v);
};

#endif // EXAMRECORDDBCTRL_H  