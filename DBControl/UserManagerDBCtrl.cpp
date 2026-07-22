#include "usermanagerDBCtrl.h"  
#include <QSqlQuery>  
#include <QSqlError>  
#include <QDebug>  



UserManagerDBCtrl::UserManagerDBCtrl()
	: DBCtrl("user_3level")
{
}
int UserManagerDBCtrl::addUser(const User& u)
{
	QSqlQuery query(m_db);
	query.prepare(QString("INSERT INTO %1 "
		"(name, username, password, level, status) "
		"VALUES (?, ?, ?, ?, ?)").arg(m_tableName));
	query.addBindValue(u.name);
	query.addBindValue(u.username);
	query.addBindValue(u.password);
	query.addBindValue(u.level);
	query.addBindValue(u.status);
	if (!query.exec()) {
		qCritical() << "添加用户失败:" << query.lastError().text();
		return 0;
	}
	QVariant lastId = query.lastInsertId();
	return lastId.isValid() ? lastId.toInt() : 0;
}

QVector<User> UserManagerDBCtrl::queryAll() 
{
	QVector<User> users;
	QString sql = QString("SELECT user_id, name, username, password, level, status FROM %1").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		User u;
		u.user_id = query.value(0).toInt();
		u.name = query.value(1).toString();
		u.username = query.value(2).toString();
		u.password = query.value(3).toString();
		u.level = query.value(4).toInt();
		u.status = query.value(5).toInt();
		users.append(u);
	}
	return users;
}

bool UserManagerDBCtrl::updateUser(const User& u) 
{
	QSqlQuery query(m_db);
	query.prepare(QString("UPDATE %1 SET "
		"name = ?, "
		"username = ?, "
		"password = ?, "
		"level = ?, "
		"status = ? "
		"WHERE user_id = ?").arg(m_tableName));
	query.addBindValue(u.name);
	query.addBindValue(u.username);
	query.addBindValue(u.password);
	query.addBindValue(u.level);
	query.addBindValue(u.status);
	query.addBindValue(u.user_id);  // 注意要用 int  
	if (!query.exec()) {
		qCritical() << "更新用户失败:" << query.lastError().text();
		return false;
	}
	return true;
}

bool UserManagerDBCtrl::deleteUser(int user_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE user_id = ?").arg(m_tableName));
	query.addBindValue(user_id);    
	if (!query.exec()) {
		qCritical() << "删除用户失败:" << query.lastError().text();
		return false;
	}
	return true;
}

bool UserManagerDBCtrl::validateUser(int user_id, const QString& password)
{
	QSqlQuery query(m_db);
	query.prepare(QString("SELECT COUNT(*) FROM %1 WHERE user_id = ? AND password = ? AND status = 1").arg(m_tableName));
	query.addBindValue(user_id);
	query.addBindValue(password);
	if (!query.exec()) {
		qCritical() << "用户校验失败:" << query.lastError().text();
		return false;
	}
	if (query.next() && query.value(0).toInt() > 0) {
		return true;
	}
	return false;
}