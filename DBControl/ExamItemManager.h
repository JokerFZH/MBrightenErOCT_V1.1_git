#pragma once
#include "dbcontrol_global.h"
#ifndef EXAMITEMMANAGER_H
#define EXAMITEMMANAGER_H
#include "Common.h"
#include <QList>

class DBCONTROL_EXPORT ExamItemManager
{
public:
	static ExamItemManager* GetInstance();

	const QList<ExamItem>& getExamItemList() const;

	// 新增
	bool addItem(ExamItem& item);

	// 更新
	bool updateItem(const ExamItem& item);

	// 删除
	bool deleteItem(int exam_item_id);

	// 刷新数据库
	bool reloadFromDB();

	// 查找
	const ExamItem* getExamItemById(int exam_item_id) const;

	// 查找检查项名称
	QString getNameById(int exam_item_id) const;

	double getLengthAById(int exam_item_id) const;
	double getWidthBById(int exam_item_id) const;

	double getImageRatioXById(int exam_item_id) const;
	double getImageRatioYById(int exam_item_id) const;

	// 判断是否为OCTA类型：mode为"3D"且bscan_repeat > 1
	static bool isOCTA(const ExamItem& item);
private:
	ExamItemManager();
	QList<ExamItem> m_itemList;
};
#endif // EXAMITEMMANAGER_H