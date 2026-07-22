#include "ExamItemManager.h"
#include "ExamItemDBCtrl.h"

ExamItemManager* ExamItemManager::GetInstance()
{
	static ExamItemManager instance;
	return &instance;
}

ExamItemManager::ExamItemManager()
{
	reloadFromDB();
}

const QList<ExamItem>& ExamItemManager::getExamItemList() const
{
	return m_itemList;
}

bool ExamItemManager::addItem(ExamItem& item)
{
	ExamItemDBCtrl dbCtrl;
	int id = dbCtrl.addExamItem(item);
	if (id > 0) {
		item.exam_item_id = id;
		m_itemList.append(item);
		return true;
	}
	return false;
}

bool ExamItemManager::updateItem(const ExamItem& item)
{
	ExamItemDBCtrl dbCtrl;
	if (dbCtrl.updateExamItem(item)) {
		for (auto& ex : m_itemList) {
			if (ex.exam_item_id == item.exam_item_id) {
				ex = item;
				return true;
			}
		}
		reloadFromDB(); // 刚更新的项目不在内存列表，刷新一次
		return true;
	}
	return false;
}

bool ExamItemManager::deleteItem(int exam_item_id)
{
	ExamItemDBCtrl dbCtrl;
	if (dbCtrl.deleteExamItem(exam_item_id)) {
		for (int i = 0; i < m_itemList.size(); ++i) {
			if (m_itemList[i].exam_item_id == exam_item_id) {
				m_itemList.removeAt(i);
				return true;
			}
		}
		// 如果没找到，刷新一次
		reloadFromDB();
		return true;
	}
	return false;
}

bool ExamItemManager::reloadFromDB()
{
	m_itemList.clear();
	ExamItemDBCtrl dbCtrl;
	if (!dbCtrl.isConnect()) return false;
	QVector<ExamItem> fromDb = dbCtrl.queryAll();
	for (const auto& item : fromDb)
		m_itemList.append(item);
	return true;
}

const ExamItem* ExamItemManager::getExamItemById(int exam_item_id) const
{
	for (const auto& item : m_itemList)
		if (item.exam_item_id == exam_item_id)
			return &item;
	return nullptr;
}

QString ExamItemManager::getNameById(int exam_item_id) const
{
	const ExamItem* item = getExamItemById(exam_item_id);
	if (item)
		return item->name;
	else
		return QString();
}

double ExamItemManager::getLengthAById(int exam_item_id) const
{
	const ExamItem* item = getExamItemById(exam_item_id);
	if (item)
		return item->length_a;
	else
		return 0.0; // 无效值
}

double ExamItemManager::getWidthBById(int exam_item_id) const
{
	const ExamItem* item = getExamItemById(exam_item_id);
	if (item)
		return item->width_b;
	else
		return 0.0;
}

double ExamItemManager::getImageRatioXById(int exam_item_id) const
{
	const ExamItem* item = getExamItemById(exam_item_id);
	return item ? item->image_ratio_x : 0.0;
}
double ExamItemManager::getImageRatioYById(int exam_item_id) const
{
	const ExamItem* item = getExamItemById(exam_item_id);
	return item ? item->image_ratio_y : 0.0;
}

bool ExamItemManager::isOCTA(const ExamItem& item)
{
	return (item.mode == "3D" && item.bscan_repeat == 3);
}