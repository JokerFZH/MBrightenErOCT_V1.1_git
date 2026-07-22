#pragma once
#ifndef INSTRUMENTDYNAMICINFOMANAGER_H
#define INSTRUMENTDYNAMICINFOMANAGER_H

#include "Common.h"
#include "dbcontrol_global.h"
#include <QList>

class DBCONTROL_EXPORT InstrumentDynamicInfoManager {
public:
	static InstrumentDynamicInfoManager* GetInstance();

	const QList<InstrumentDynamicInfo>& getList() const;

	bool addInfo(InstrumentDynamicInfo& info);
	bool updateInfo(const InstrumentDynamicInfo& info);
	bool deleteInfo(int dy_info_id);
	bool reloadFromDB();

	// 按 record_id 获取
	QList<InstrumentDynamicInfo> getByRecordId(int record_id) const;

	// 根据record_id更新记录
	bool updateInfoByRecordId(int record_id, const InstrumentDynamicInfo& info);
private:
	InstrumentDynamicInfoManager();
	QList<InstrumentDynamicInfo> m_list;
};

#endif // INSTRUMENTDYNAMICINFOMANAGER_H