#include "UserManager.h"
#include "UserManagerDBCtrl.h"

UserManager* UserManager::GetInstance()
{
	static UserManager instance;
	return &instance;
}

UserManager::UserManager()
{
	reloadFromDB();
}

const QList<User>& UserManager::getUserList() const
{
	return m_userList;
}

bool UserManager::addUser(User& u)
{
	UserManagerDBCtrl dbCtrl;
	int id = dbCtrl.addUser(u);
	if (id > 0) {
		u.user_id = id;
		m_userList.append(u);
		return true;
	}
	return false;
}

bool UserManager::updateUser(const User& u)
{
	UserManagerDBCtrl dbCtrl;
	if (dbCtrl.updateUser(u)) {
		for (auto& user : m_userList) {
			if (user.user_id == u.user_id) {
				user = u;
				return true;
			}
		}
		reloadFromDB();
		return true;
	}
	return false;
}

bool UserManager::deleteUser(int user_id)
{
	UserManagerDBCtrl dbCtrl;
	if (dbCtrl.deleteUser(user_id)) {
		for (int i = 0; i < m_userList.size(); ++i) {
			if (m_userList[i].user_id == user_id) {
				m_userList.removeAt(i);
				return true;
			}
		}
		reloadFromDB();
		return true;
	}
	return false;
}

bool UserManager::reloadFromDB()
{
	m_userList.clear();
	UserManagerDBCtrl dbCtrl;
	QVector<User> users = dbCtrl.queryAll();
	for (const auto& u : users)
		m_userList.append(u);
	return true;
}

const User* UserManager::getUserById(int user_id) const
{
	for (const auto& user : m_userList) {
		if (user.user_id == user_id)
			return &user;
	}
	return nullptr;
}

// 校验用户名和密码
bool UserManager::validateUser(int user_id, const QString& password) const
{
	UserManagerDBCtrl dbCtrl;
	return dbCtrl.validateUser(user_id, password);
}