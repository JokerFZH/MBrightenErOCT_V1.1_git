#ifndef DBCTRL_H
#define DBCTRL_H

#include "dbconnectionpool.h"
#include <QSqlQuery>
#include <QString>
#include <QtGlobal>
#include <QSqlError> 
#include <QDir> 
#include <QFile> 
class DBCtrl {
public:
    explicit DBCtrl(const QString& tableName);
    ~DBCtrl();

    DBCtrl(DBCtrl&& other) noexcept;
    DBCtrl& operator=(DBCtrl&& other) noexcept;


    DBCtrl(const DBCtrl&) = delete;
    DBCtrl& operator=(const DBCtrl&) = delete;

    bool isConnect() const;
    QSqlQuery executeQuery(const QString& sql);

protected:

    QSqlDatabase m_db;
    QString m_tableName;

    // 【新增】供子类安全使用预编译+参数绑定（新代码使用）
    QSqlQuery prepareQuery(const QString& sql) {
        if (QThread::currentThreadId() != m_ownerThread) {
            qCritical() << "[DBCtrl] CROSS-THREAD USAGE in prepareQuery()";
            return QSqlQuery();
        }
        if (!m_isConnected) {
            qCritical() << "[DBCtrl] No valid connection in prepareQuery()";
            return QSqlQuery();
        }
        QSqlQuery query(m_db);
        if (!query.prepare(sql)) {
            qCritical() << "[DBCtrl] Prepare failed:" << query.lastError().text()
                << "| SQL:" << sql;
            return QSqlQuery();
        }
        return query;
    }

private:
    std::shared_ptr<DbConnectionPool> m_pool;
    bool m_isConnected = false;
    Qt::HANDLE m_ownerThread = nullptr;
};

#endif // DBCTRL_H