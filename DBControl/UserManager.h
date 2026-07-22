#pragma once
#include "dbcontrol_global.h"
#ifndef USERMANAGER_H
#define USERMANAGER_H
#include "Common.h"
#include <QList>

class DBCONTROL_EXPORT UserManager
{
public:
	static UserManager* GetInstance();

	const QList<User>& getUserList() const;

	// 新增用户
	bool addUser(User& u);

	// 更新用户
	bool updateUser(const User& u);

	// 删除用户
	bool deleteUser(int user_id);

	// 重新拉取数据库
	bool reloadFromDB();

	// 按ID查询
	const User* getUserById(int user_id) const;

	// 用户校验
	bool validateUser(int user_id, const QString& password) const;

private:
	UserManager();
	QList<User> m_userList;
};
#endif // USERMANAGER_H