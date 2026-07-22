#pragma once
#ifndef USERMANAGERDBCTRL_H  
#define USERMANAGERDBCTRL_H  

#include "DBCtrl.h"  
#include <QString>  
#include <QVector>  
#include "Common.h"


class UserManagerDBCtrl : public DBCtrl {
public:
	UserManagerDBCtrl();

	// 添加用户  
	int addUser(const User& u);

	// 查询所有用户  
	QVector<User> queryAll();

	// 更新用户  
	bool updateUser(const User& u);

	// 删除用户  
	bool deleteUser(int user_id);

	// 用户校验
	bool validateUser(int user_id, const QString& password);
};

#endif // USERMANAGERDBCTRL_H  

