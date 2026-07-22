#pragma once
#include "dbcontrol_global.h"
#ifndef FIXATIONANGLEMANAGER_H
#define FIXATIONANGLEMANAGER_H
#include "Common.h"
#include <QList>

class DBCONTROL_EXPORT FixationAngleManager
{
public:
	static FixationAngleManager* GetInstance();

	const QList<FixationAngle>& getFixationAngleList() const;

	// 新增注视角度
	bool addFixationAngle(FixationAngle& fa);

	// 更新注视角度
	bool updateFixationAngle(const FixationAngle& fa);

	// 删除注视角度
	bool deleteFixationAngle(int angle_id);

	// 根据exam_item_id删除所有相关记录
	bool deleteByExamItem(int exam_item_id);

	// 重新拉取数据库
	bool reloadFromDB();

	// 按ID查询
	const FixationAngle* getFixationAngleById(int angle_id) const;

	// 根据exam_item_id和eye_type查询
	QList<FixationAngle> getFixationAnglesByExamItemAndEye(int exam_item_id, int eye_type) const;

	// 根据exam_item_id查询
	QList<FixationAngle> getFixationAnglesByExamItem(int exam_item_id) const;

private:
	FixationAngleManager();
	QList<FixationAngle> m_fixationAngleList;
};
#endif // FIXATIONANGLEMANAGER_H