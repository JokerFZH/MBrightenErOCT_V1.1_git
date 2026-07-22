#pragma once
#ifndef FIXATIONANGLEDBCTRL_H  
#define FIXATIONANGLEDBCTRL_H  

#include "DBCtrl.h"  
#include <QString>  
#include <QVector>  
#include "Common.h"

class FixationAngleDBCtrl : public DBCtrl {
public:
	FixationAngleDBCtrl();

	// 添加注视角度  
	int addFixationAngle(const FixationAngle& fa);

	// 查询所有注视角度  
	QVector<FixationAngle> queryAll();

	// 根据exam_item_id和eye_type查询
	QVector<FixationAngle> queryByExamItemAndEye(int exam_item_id, int eye_type);

	// 根据exam_item_id查询
	QVector<FixationAngle> queryByExamItem(int exam_item_id);

	// 更新注视角度  
	bool updateFixationAngle(const FixationAngle& fa);

	// 删除注视角度  
	bool deleteFixationAngle(int angle_id);

	// 根据exam_item_id删除所有相关记录
	bool deleteByExamItem(int exam_item_id);
};

#endif // FIXATIONANGLEDBCTRL_H  