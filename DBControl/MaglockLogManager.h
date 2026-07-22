#pragma once
#include "Common.h"
#ifndef MAGLOCKLOGMANAGER_H
#define MAGLOCKLOGMANAGER_H
#include <QList>
#include <QVector>

class DBCONTROL_EXPORT MaglockLogManager
{
private:
	MaglockLogManager();

public:
	static MaglockLogManager* GetInstance();

	// 从数据库获取所有日志
	QVector<MaglockLog> getAllLogs();

	// 添加日志记录
	bool addLog(const MaglockLog& log);

	// 清除所有日志
	bool clearAllLogs();

	// 记录电磁锁操作的便捷方法
	bool recordMaglockOperation(int state, const QString& username);
};
#endif // MAGLOCKLOGMANAGER_H
