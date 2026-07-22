#pragma once
#ifndef INSTRUMENTDYNAMICINFODBCTRL_H
#define INSTRUMENTDYNAMICINFODBCTRL_H

#include "DBCtrl.h"
#include "Common.h"
#include <QVector>

class InstrumentDynamicInfoDBCtrl : public DBCtrl {
public:
	InstrumentDynamicInfoDBCtrl();

	// 增
	int addInfo(const InstrumentDynamicInfo& info);
	// 查所有
	QVector<InstrumentDynamicInfo> queryAll();
	// 查某条记录下的所有动态信息
	QVector<InstrumentDynamicInfo> queryByRecordId(int record_id);
	// 改
	bool updateInfo(const InstrumentDynamicInfo& info);
	// 删
	bool deleteInfo(int dy_info_id);
};

#endif // INSTRUMENTDYNAMICINFODBCTRL_H