#include "MaglockLogManager.h"
#include "MaglockLogDBCtrl.h"

MaglockLogManager* MaglockLogManager::GetInstance()
{
	static MaglockLogManager instance;
	return &instance;
}

MaglockLogManager::MaglockLogManager()
{
}

QVector<MaglockLog> MaglockLogManager::getAllLogs()
{
	MaglockLogDBCtrl dbCtrl;
	return dbCtrl.queryAll();
}

bool MaglockLogManager::addLog(const MaglockLog& log)
{
	MaglockLogDBCtrl dbCtrl;
	return dbCtrl.addLog(log);
}

bool MaglockLogManager::clearAllLogs()
{
	MaglockLogDBCtrl dbCtrl;
	return dbCtrl.deleteAll();
}

bool MaglockLogManager::recordMaglockOperation(int state, const QString& username)
{
	MaglockLog log(state, username);
	return addLog(log);
}
