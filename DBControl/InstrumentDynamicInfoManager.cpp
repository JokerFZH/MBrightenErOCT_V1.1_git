#include "InstrumentDynamicInfoManager.h"
#include "InstrumentDynamicInfoDBCtrl.h"

InstrumentDynamicInfoManager* InstrumentDynamicInfoManager::GetInstance() {
	static InstrumentDynamicInfoManager instance;
	return &instance;
}

InstrumentDynamicInfoManager::InstrumentDynamicInfoManager() {
	reloadFromDB();
}

const QList<InstrumentDynamicInfo>& InstrumentDynamicInfoManager::getList() const {
	return m_list;
}

bool InstrumentDynamicInfoManager::reloadFromDB() {
	m_list.clear();
	InstrumentDynamicInfoDBCtrl db;
	if (!db.isConnect()) return false;
	auto vec = db.queryAll();
	for (auto& info : vec) m_list.append(info);
	return true;
}

bool InstrumentDynamicInfoManager::addInfo(InstrumentDynamicInfo& info) {
	InstrumentDynamicInfoDBCtrl db;
	int id = db.addInfo(info);
	if (id > 0) {
		info.dy_info_id = id;
		m_list.append(info);
		return true;
	}
	return false;
}

bool InstrumentDynamicInfoManager::updateInfo(const InstrumentDynamicInfo& info) {
	InstrumentDynamicInfoDBCtrl db;
	if (!db.updateInfo(info)) return false;
	for (int i = 0; i < m_list.size(); ++i) {
		if (m_list[i].dy_info_id == info.dy_info_id) {
			m_list[i] = info;
			return true;
		}
	}
	return false;
}

bool InstrumentDynamicInfoManager::deleteInfo(int dy_info_id) {
	InstrumentDynamicInfoDBCtrl db;
	if (!db.deleteInfo(dy_info_id)) return false;
	for (int i = 0; i < m_list.size(); ++i) {
		if (m_list[i].dy_info_id == dy_info_id) {
			m_list.removeAt(i);
			return true;
		}
	}
	return false;
}

QList<InstrumentDynamicInfo> InstrumentDynamicInfoManager::getByRecordId(int record_id) const {
	QList<InstrumentDynamicInfo> res;
	for (auto& info : m_list) {
		if (info.record_id == record_id) res.append(info);
	}
	return res;
}

bool InstrumentDynamicInfoManager::updateInfoByRecordId(int record_id, const InstrumentDynamicInfo& info) {
	// 先找到对应record_id的记录
	InstrumentDynamicInfo* targetInfo = nullptr;
	int targetIndex = -1;

	for (int i = 0; i < m_list.size(); ++i) {
		if (m_list[i].record_id == record_id) {
			targetInfo = &m_list[i];
			targetIndex = i;
			break;
		}
	}

	if (!targetInfo) {
		qCritical() << "未找到record_id为" << record_id << "的InstrumentDynamicInfo记录";
		return false;
	}

	// 创建更新的记录，保持原有的dy_info_id和record_id
	InstrumentDynamicInfo updatedInfo = info;
	updatedInfo.dy_info_id = targetInfo->dy_info_id;  // 保持原有的主键ID
	updatedInfo.record_id = record_id;                // 确保record_id正确

	// 更新数据库
	InstrumentDynamicInfoDBCtrl db;
	if (!db.updateInfo(updatedInfo)) {
		qCritical() << "更新数据库中record_id为" << record_id << "的InstrumentDynamicInfo失败";
		return false;
	}

	// 更新内存中的记录
	m_list[targetIndex] = updatedInfo;

	return true;
}