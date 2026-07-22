////ZZZZZ////
#include "dbconnectionpool.h"
#include "../Common/Pubh/CfgPara.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QCoreApplication>
#include <QDir>
#include <QFile>

// ========== 插件路径初始化==========
static std::once_flag s_pluginInitFlag;
static void setupPluginPathsOnce() {
    std::call_once(s_pluginInitFlag, []() {
        QString appDir = QCoreApplication::applicationDirPath();
        QCoreApplication::addLibraryPath(appDir);
        QDir pluginDir(appDir + "/plugins");
        if (pluginDir.exists()) {
            QCoreApplication::addLibraryPath(pluginDir.absolutePath());
        }
        if (QSqlDatabase::drivers().isEmpty()) {
            qCritical() << "[DbPool]  NO SQL DRIVERS FOUND!";
        }
        });
}


std::shared_ptr<DbConnectionPool> DbConnectionPool::instance() {
    static std::shared_ptr<DbConnectionPool> pool(new DbConnectionPool());
    return pool;
}

DbConnectionPool::DbConnectionPool() {
    m_windowStart = std::chrono::steady_clock::now();
}

DbConnectionPool::~DbConnectionPool() {
    m_running.storeRelease(false);
    if (m_bgThread) {
        m_bgThread->quit();
        m_bgThread->wait(3000);
        delete m_bgThread;
        m_bgThread = nullptr;
    }
    QMutexLocker locker(&m_mutex);
    auto cleanup = [](QQueue<QSqlDatabase>& q) {
        while (!q.isEmpty()) {
            QSqlDatabase db = q.dequeue();
            QString name = db.connectionName();
            db.close();
            QSqlDatabase::removeDatabase(name);
        }
    };
    cleanup(m_pool);
    cleanup(m_pendingDestroy);
    qInfo() << "[DbPool] Destroyed safely.";
}


bool DbConnectionPool::ensureInitialized() {
    if (m_initialized) return true;
    std::call_once(m_initFlag, [this]() {
        setupPluginPathsOnce();
        doInitialize();
        });
    return m_initialized;
}

void DbConnectionPool::doInitialize() {

    CfgPara* config = CfgPara::GetInstance();
    if (!config) {
        qCritical() << "[DbPool] CfgPara::GetInstance() returned nullptr!";
        return;
    }

    m_host = QString::fromStdString(config->dbConfig.host);
    m_port = config->dbConfig.port;
    m_dbName = QString::fromStdString(config->dbConfig.dbName);
    m_user = QString::fromStdString(config->dbConfig.user);
    m_password = QString::fromStdString(config->dbConfig.password);


    for (int i = 0; i < m_minConn; ++i) {
        QSqlDatabase db = createConnectionUnsafe();
        if (db.isValid()) m_pool.enqueue(db);
    }

    m_initialized = true;
    startBackgroundWorker();

    qInfo() << QString("[DbPool] Auto-initialized from CfgPara: %1:%2/%3, min=%4, soft=%5, hard=%6")
        .arg(m_host).arg(m_port).arg(m_dbName)
        .arg(m_minConn).arg(m_softMax).arg(m_hardMax);
}

// ========== acquire / release ==========
QSqlDatabase DbConnectionPool::acquire() {
    if (!ensureInitialized()) return QSqlDatabase();

    while (true) {
        QSqlDatabase db;
        bool needCreate = false;
        bool shouldWait = false;

        {
            QMutexLocker locker(&m_mutex);
            if (!m_pool.isEmpty()) {
                db = m_pool.dequeue();
            }
            else {
                int total = m_totalCreated.loadAcquire();
                if (total < m_softMax) {
                    needCreate = true;
                    m_totalCreated.fetchAndAddOrdered(1);
                }
                else if (total < m_hardMax) {
                    shouldWait = true;
                }
                else {
                    qWarning() << "[DbPool] HARD LIMIT REACHED (" << m_hardMax << ")";
                    return QSqlDatabase();
                }
            }
        }

        if (needCreate) {
            if (!tryRateLimit()) {
                m_totalCreated.fetchAndSubOrdered(1);
                QThread::msleep(50);
                continue;
            }
            db = createConnectionUnsafe();
            if (!db.isValid()) {
                m_totalCreated.fetchAndSubOrdered(1);
                m_available.wakeOne();
                return QSqlDatabase();
            }
            m_activeCount.fetchAndAddOrdered(1);
            return db;
        }

        if (shouldWait) {
            QMutexLocker locker(&m_mutex);
            if (!m_available.wait(&m_mutex, static_cast<unsigned long>(m_acquireTimeoutMs))) {
                qWarning() << "[DbPool] Acquire timeout after" << m_acquireTimeoutMs << "ms";
                return QSqlDatabase();
            }
            continue;
        }

        if (db.isValid()) {
            if (db.isOpen()) {
                m_activeCount.fetchAndAddOrdered(1);
                return db;
            }
            QString oldName = db.connectionName();
            db.close();
            QSqlDatabase::removeDatabase(oldName);
            m_totalCreated.fetchAndSubOrdered(1);
            continue;
        }
    }
}

void DbConnectionPool::release(QSqlDatabase db) {
    if (!db.isValid()) return;
    if (db.isOpen()) db.rollback();
    {
        QMutexLocker locker(&m_mutex);
        m_activeCount.fetchAndSubOrdered(1);
        if ((m_pool.size() + m_activeCount.loadAcquire()) >= m_softMax) {
            m_pendingDestroy.enqueue(db);
        }
        else {
            m_pool.enqueue(db);
        }
    }
    m_available.wakeOne();
}


bool DbConnectionPool::tryRateLimit() {
    QMutexLocker locker(&m_rateMutex);
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::seconds>(now - m_windowStart).count() >= 1) {
        m_windowStart = now;
        m_createCountInWindow.storeRelease(0);
    }
    if (m_createCountInWindow.loadAcquire() >= m_maxCreatePerSec) return false;
    m_createCountInWindow.fetchAndAddOrdered(1);
    return true;
}

// ========== 后台线程 ==========
void DbConnectionPool::startBackgroundWorker() {
    m_running.storeRelease(true);
    m_bgThread = QThread::create([this]() { backgroundLoop(); });
    m_bgThread->start();
}

void DbConnectionPool::backgroundLoop() {
    while (m_running.loadAcquire()) {
        QThread::sleep(m_bgCheckIntervalSec);
        {
            QMutexLocker locker(&m_mutex);
            int size = m_pool.size();
            for (int i = 0; i < size; ++i) {
                QSqlDatabase db = m_pool.dequeue();
                locker.unlock();
                if (!validateConnection(db)) {
                    QString name = db.connectionName();
                    db.close();
                    QSqlDatabase::removeDatabase(name);
                    m_totalCreated.fetchAndSubOrdered(1);
                }
                else {
                    locker.relock();
                    m_pool.enqueue(db);
                }
            }
        }
        {
            QMutexLocker locker(&m_mutex);
            while (!m_pendingDestroy.isEmpty()) {
                QSqlDatabase db = m_pendingDestroy.dequeue();
                locker.unlock();
                QString name = db.connectionName();
                db.close();
                QSqlDatabase::removeDatabase(name);
                m_totalCreated.fetchAndSubOrdered(1);
            }
        }
    }
}


QSqlDatabase DbConnectionPool::createConnectionUnsafe() {
    QString name = generateConnectionName();
    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL", name);
    db.setHostName(m_host);
    db.setPort(m_port);
    db.setDatabaseName(m_dbName);
    db.setUserName(m_user);
    db.setPassword(m_password);
    if (!db.open()) {
        qCritical() << "[DbPool] Create FAILED:" << db.lastError().text();
        QSqlDatabase::removeDatabase(name);
        return QSqlDatabase();
    }
    return db;
}

bool DbConnectionPool::validateConnection(QSqlDatabase& db) {
    if (!db.isOpen()) return false;
    QSqlQuery query(db);
    return query.exec("SELECT 1");
}

QString DbConnectionPool::generateConnectionName() {
    static QAtomicInteger<int> counter{ 0 };
    return QString("pool_conn_%1").arg(counter.fetchAndAddOrdered(1));
}

int DbConnectionPool::availableCount() const { QMutexLocker l(&m_mutex); return m_pool.size(); }
int DbConnectionPool::totalCount() const { return m_totalCreated.loadAcquire(); }
int DbConnectionPool::activeCount() const { return m_activeCount.loadAcquire(); }
bool DbConnectionPool::isInitialized() const { return m_initialized; }