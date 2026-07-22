#ifndef DBCONNECTIONPOOL_H
#define DBCONNECTIONPOOL_H
////ZZZZZ////
#include <QSqlDatabase>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <QAtomicInteger>
#include <QThread>
#include <QString>
#include <memory>
#include <mutex>
#include <chrono>

class DbConnectionPool : public std::enable_shared_from_this<DbConnectionPool> {
public:
    static std::shared_ptr<DbConnectionPool> instance();

    //首次调用时自动从 CfgPara 读取配置并初始化zzzz
    bool ensureInitialized();

    QSqlDatabase acquire();
    void release(QSqlDatabase db);

    int availableCount() const;
    int totalCount() const;
    int activeCount() const;
    bool isInitialized() const;

    ~DbConnectionPool();

    DbConnectionPool(const DbConnectionPool&) = delete;
    DbConnectionPool& operator=(const DbConnectionPool&) = delete;

private:
    DbConnectionPool();
    void doInitialize();
    void startBackgroundWorker();
    void backgroundLoop();

    QSqlDatabase createConnectionUnsafe();
    bool tryRateLimit();
    bool validateConnection(QSqlDatabase& db);
    QString generateConnectionName();

    mutable QMutex m_mutex;
    QWaitCondition m_available;
    QQueue<QSqlDatabase> m_pool;
    QQueue<QSqlDatabase> m_pendingDestroy;


    QString m_host;
    int m_port = 3306;
    QString m_dbName;
    QString m_user;
    QString m_password;

    const int m_softMax = 20;            // 弹性无等待上限
    const int m_hardMax = 100;           // 绝对硬上限（防雪崩）
    const int m_minConn = 6;             // 预创建最小连接数
    const int m_maxCreatePerSec = 30;    // 创建速率限制
    const int m_acquireTimeoutMs = 3000; // 阻塞等待超时
    const int m_bgCheckIntervalSec = 30; // 后台保活间隔

    QAtomicInteger<int> m_totalCreated{ 0 };
    QAtomicInteger<int> m_activeCount{ 0 };

    QAtomicInteger<int> m_createCountInWindow{ 0 };
    std::chrono::steady_clock::time_point m_windowStart;
    mutable QMutex m_rateMutex;

    std::once_flag m_initFlag;
    bool m_initialized = false;

    QThread* m_bgThread = nullptr;
    QAtomicInteger<bool> m_running{ false };
};

#endif // DBCONNECTIONPOOL_H