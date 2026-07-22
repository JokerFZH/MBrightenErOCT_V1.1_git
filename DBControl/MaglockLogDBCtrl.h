#pragma once
#include "dbctrl.h"
#include "Common.h"
#include <QVector>

class MaglockLogDBCtrl : public DBCtrl
{
public:
	MaglockLogDBCtrl();

	// 添加一条日志记录
	bool addLog(const MaglockLog& log);

	// 查询所有日志记录
	QVector<MaglockLog> queryAll();

	// 删除所有日志记录
	bool deleteAll();
};