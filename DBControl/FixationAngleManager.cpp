#include "FixationAngleManager.h"
#include "FixationAngleDBCtrl.h"

FixationAngleManager* FixationAngleManager::GetInstance()
{
	static FixationAngleManager instance;
	return &instance;
}

FixationAngleManager::FixationAngleManager()
{
	reloadFromDB();
}

const QList<FixationAngle>& FixationAngleManager::getFixationAngleList() const
{
	return m_fixationAngleList;
}

bool FixationAngleManager::addFixationAngle(FixationAngle& fa)
{
	FixationAngleDBCtrl dbCtrl;
	int id = dbCtrl.addFixationAngle(fa);
	if (id > 0) {
		fa.angle_id = id;
		m_fixationAngleList.append(fa);
		return true;
	}
	return false;
}

bool FixationAngleManager::updateFixationAngle(const FixationAngle& fa)
{
	FixationAngleDBCtrl dbCtrl;
	if (dbCtrl.updateFixationAngle(fa)) {
		for (auto& fixationAngle : m_fixationAngleList) {
			if (fixationAngle.angle_id == fa.angle_id) {
				fixationAngle = fa;
				return true;
			}
		}
		reloadFromDB();
		return true;
	}
	return false;
}

bool FixationAngleManager::deleteFixationAngle(int angle_id)
{
	FixationAngleDBCtrl dbCtrl;
	if (dbCtrl.deleteFixationAngle(angle_id)) {
		for (int i = 0; i < m_fixationAngleList.size(); ++i) {
			if (m_fixationAngleList[i].angle_id == angle_id) {
				m_fixationAngleList.removeAt(i);
				return true;
			}
		}
		reloadFromDB();
		return true;
	}
	return false;
}

bool FixationAngleManager::deleteByExamItem(int exam_item_id)
{
	FixationAngleDBCtrl dbCtrl;
	if (dbCtrl.deleteByExamItem(exam_item_id)) {
		// 从内存中移除相关记录
		for (int i = m_fixationAngleList.size() - 1; i >= 0; --i) {
			if (m_fixationAngleList[i].exam_item_id == exam_item_id) {
				m_fixationAngleList.removeAt(i);
			}
		}
		return true;
	}
	return false;
}

bool FixationAngleManager::reloadFromDB()
{
	m_fixationAngleList.clear();
	FixationAngleDBCtrl dbCtrl;
	QVector<FixationAngle> fixationAngles = dbCtrl.queryAll();
	for (const auto& fa : fixationAngles)
		m_fixationAngleList.append(fa);
	return true;
}

const FixationAngle* FixationAngleManager::getFixationAngleById(int angle_id) const
{
	for (const auto& fixationAngle : m_fixationAngleList) {
		if (fixationAngle.angle_id == angle_id)
			return &fixationAngle;
	}
	return nullptr;
}

QList<FixationAngle> FixationAngleManager::getFixationAnglesByExamItemAndEye(int exam_item_id, int eye_type) const
{
	QList<FixationAngle> result;
	for (const auto& fixationAngle : m_fixationAngleList) {
		if (fixationAngle.exam_item_id == exam_item_id && fixationAngle.eye_type == eye_type) {
			result.append(fixationAngle);
		}
	}
	return result;
}

QList<FixationAngle> FixationAngleManager::getFixationAnglesByExamItem(int exam_item_id) const
{
	QList<FixationAngle> result;
	for (const auto& fixationAngle : m_fixationAngleList) {
		if (fixationAngle.exam_item_id == exam_item_id) {
			result.append(fixationAngle);
		}
	}
	return result;
}