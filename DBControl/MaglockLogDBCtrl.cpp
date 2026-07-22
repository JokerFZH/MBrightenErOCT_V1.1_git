#include "MaglockLogDBCtrl.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

MaglockLogDBCtrl::MaglockLogDBCtrl()
	: DBCtrl("maglock_log")
{
}

bool MaglockLogDBCtrl::addLog(const MaglockLog& log)
{
	QSqlQuery query(m_db);
	query.prepare(QString("INSERT INTO %1 "
		"(time, state, username) "
		"VALUES (?, ?, ?)").arg(m_tableName));

	query.addBindValue(log.time);
	query.addBindValue(log.state);
	query.addBindValue(log.username);

	if (!query.exec()) {
		qCritical() << "添加日志记录失败:" << query.lastError().text();
		return false;
	}
	return true;
}

QVector<MaglockLog> MaglockLogDBCtrl::queryAll()
{
	QVector<MaglockLog> logs;
	QString sql = QString("SELECT log_id, time, state, username FROM %1 ORDER BY time DESC").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);

	while (query.next()) {
		MaglockLog log;
		log.log_id = query.value(0).toInt();
		log.time = query.value(1).toDateTime();
		log.state = query.value(2).toInt();
		log.username = query.value(3).toString();
		logs.append(log);
	}
	return logs;
}

bool MaglockLogDBCtrl::deleteAll()
{
	QString sql = QString("DELETE FROM %1").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);

	if (query.lastError().isValid()) {
		qCritical() << "删除所有日志记录失败:" << query.lastError().text();
		return false;
	}
	return true;
}