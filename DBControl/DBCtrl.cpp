#include "dbctrl.h"
#include <QSqlError>
#include <QDebug>
#include <QThread>

// ⭐ 构造函数签名与原始代码完全一致
// 内部全自动完成：读CfgPara → 懒加载池 → 借连接
DBCtrl::DBCtrl(const QString& tableName)
    : m_pool(DbConnectionPool::instance())
    , m_tableName(tableName)
    , m_ownerThread(QThread::currentThreadId())
{
    m_db = m_pool->acquire();
    m_isConnected = m_db.isValid() && m_db.isOpen();
    if (!m_isConnected) {
        qCritical() << "[DBCtrl] Failed to acquire connection for table:" << m_tableName;
    }
}

DBCtrl::~DBCtrl() {
    if (m_db.isValid() && m_pool) {
        m_pool->release(m_db);
    }
    m_db = QSqlDatabase();
}

DBCtrl::DBCtrl(DBCtrl&& other) noexcept
    : m_pool(std::move(other.m_pool))
    , m_tableName(std::move(other.m_tableName))
    , m_db(std::move(other.m_db))
    , m_isConnected(other.m_isConnected)
    , m_ownerThread(other.m_ownerThread)
{
    other.m_isConnected = false;
    other.m_ownerThread = nullptr;
}

DBCtrl& DBCtrl::operator=(DBCtrl&& other) noexcept {
    if (this != &other) {
        if (m_db.isValid() && m_pool) m_pool->release(m_db);
        m_pool = std::move(other.m_pool);
        m_tableName = std::move(other.m_tableName);
        m_db = std::move(other.m_db);
        m_isConnected = other.m_isConnected;
        m_ownerThread = other.m_ownerThread;
        other.m_isConnected = false;
        other.m_ownerThread = nullptr;
    }
    return *this;
}

bool DBCtrl::isConnect() const { return m_isConnected; }

QSqlQuery DBCtrl::executeQuery(const QString& sql) {
    if (QThread::currentThreadId() != m_ownerThread) {
        qCritical() << "[DBCtrl] CROSS-THREAD USAGE DETECTED on table:" << m_tableName;
        return QSqlQuery();
    }
    if (!m_isConnected) {
        qCritical() << "[DBCtrl] No valid connection for table:" << m_tableName;
        return QSqlQuery();
    }
    QSqlQuery query(m_db);
    if (!query.exec(sql)) {
        qCritical() << "[DBCtrl] SQL failed on" << m_tableName << ":"
            << query.lastError().text();
    }
    return query;
}