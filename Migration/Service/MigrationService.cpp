#include "MigrationService.h"
#include "../../DBControl/ExamRecordManager.h"
#include "../../Common/Pubh/CfgPara.h"
#include <QDir>
#include <QMutexLocker>
#include <QDebug>
#include <QStorageInfo>
#include <QDateTime>

MigrationService* MigrationService::m_instance = nullptr;

MigrationService* MigrationService::GetInstance()
{
    if (!m_instance) {
        m_instance = new MigrationService();
    }
    return m_instance;
}

MigrationService::MigrationService(QObject* parent)
    : QObject(parent)
    , m_state(MigrationServiceState::Idle)
    , m_threadCount(4) // 默认4个线程
    , m_monitorTimer(nullptr)
    , m_isMonitoring(false)
{
    // 创建任务队列
    m_taskQueue = std::make_shared<MigrationTaskQueue>();
    
    // 初始化统计信息
    m_statistics.totalTasks = 0;
    m_statistics.completedTasks = 0;
    m_statistics.failedTasks = 0;
    m_statistics.pendingTasks = 0;
    m_statistics.totalBytes = 0;
    m_statistics.transferredBytes = 0;
    m_statistics.transferSpeed = 0.0;
    m_statistics.estimatedTimeSeconds = 0;
    
    // 创建监控定时器
    m_monitorTimer = new QTimer(this);
    connect(m_monitorTimer, &QTimer::timeout, this, &MigrationService::onMonitorTimerTimeout);
}

MigrationService::~MigrationService()
{
    stopMonitoring();
    stopMigration();
}

void MigrationService::initialize(const QString& primaryPath, const QString& backupPath)
{
    setPaths(primaryPath, backupPath);
    
    // 创建线程池
    if (!m_threadPool) {
        m_threadPool = std::make_shared<MigrationThreadPool>(
            m_threadCount, m_taskQueue, backupPath);
        
        // 连接信号
        connect(m_threadPool.get(), &MigrationThreadPool::taskStarted,
                this, &MigrationService::onTaskStarted);
        connect(m_threadPool.get(), &MigrationThreadPool::taskProgress,
                this, &MigrationService::onTaskProgress);
        connect(m_threadPool.get(), &MigrationThreadPool::taskCompleted,
                this, &MigrationService::onTaskCompleted);
        connect(m_threadPool.get(), &MigrationThreadPool::taskFailed,
                this, &MigrationService::onTaskFailed);
        connect(m_threadPool.get(), &MigrationThreadPool::allTasksCompleted,
                this, &MigrationService::onAllTasksCompleted);
        connect(m_threadPool.get(), &MigrationThreadPool::totalBytesTransferred,
                this, &MigrationService::onTotalBytesTransferred);
    }
}

void MigrationService::setPaths(const QString& primaryPath, const QString& backupPath)
{
    QMutexLocker locker(&m_stateMutex);
    m_primaryPath = primaryPath;
    m_backupPath = backupPath;
}

QString MigrationService::getPrimaryPath() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_primaryPath;
}

QString MigrationService::getBackupPath() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_backupPath;
}

bool MigrationService::startMigration(const QList<int>& recordIds)
{
    if (recordIds.isEmpty()) {
        emit errorOccurred("没有需要迁移的记录");
        return false;
    }

    if (!validatePaths()) {
        emit errorOccurred("路径无效，请检查主路径和备份路径设置");
        return false;
    }

    if (isRunning()) {
        emit errorOccurred("迁移服务已在运行中");
        return false;
    }

    // 创建任务
    createTasksFromRecordIds(recordIds);
    
    // 启动线程池
    if (!m_threadPool) {
        initialize(m_primaryPath, m_backupPath);
    }
    
    setState(MigrationServiceState::Running);
    m_threadPool->start();
    
    emit migrationStarted(recordIds.size());
    emit serviceStarted();
    
    return true;
}

bool MigrationService::startAutomaticMigration()
{
    // 查询所有未迁移的记录 (migration_status = 0)
    QList<int> recordIds = ExamRecordManager::GetInstance()->getUnmigratedRecords();
    
    if (recordIds.isEmpty()) {
        emit errorOccurred("没有需要迁移的记录");
        return false;
    }

    qDebug() << "[MigrationService] Auto migration: found" << recordIds.size() << "unmigrated records";
    
    // 启动迁移
    return startMigration(recordIds);
}

void MigrationService::pauseMigration()
{
    if (!isRunning()) {
        return;
    }

    if (m_threadPool) {
        m_threadPool->pauseAll();
    }
    
    m_taskQueue->pause();
    setState(MigrationServiceState::Paused);
    emit servicePaused();
}

void MigrationService::resumeMigration()
{
    if (!isPaused()) {
        return;
    }

    m_taskQueue->resume();
    
    if (m_threadPool) {
        m_threadPool->resumeAll();
    }
    
    setState(MigrationServiceState::Running);
    emit serviceResumed();
}

void MigrationService::stopMigration()
{
    if (isIdle()) {
        return;
    }

    setState(MigrationServiceState::Stopping);
    
    // 清空队列
    m_taskQueue->clear();
    
    // 停止线程池
    if (m_threadPool) {
        m_threadPool->stop();
    }
    
    // 清空活动任务
    {
        QMutexLocker locker(&m_tasksMutex);
        m_activeTasks.clear();
    }
    
    setState(MigrationServiceState::Idle);
    emit serviceStopped();
}

void MigrationService::cancelAllTasks()
{
    int cancelledPendingCount = 0;
    
    {
        QMutexLocker locker(&m_tasksMutex);
        
        // 取消所有任务，并提前剔除仍在等待执行的任务
        auto it = m_activeTasks.begin();
        while (it != m_activeTasks.end()) {
            auto task = it.value();
            task->requestCancellation();
            
            if (task->getState() == MigrationTaskState::Pending) {
                task->setState(MigrationTaskState::Cancelled);
                it = m_activeTasks.erase(it);
                ++cancelledPendingCount;
            } else {
                ++it;
            }
        }
    }
    
    // 清空队列，使剩余任务只包含正在执行的记录
    m_taskQueue->clear();
    
    if (cancelledPendingCount > 0) {
        QMutexLocker statsLocker(&m_statsMutex);
        m_statistics.failedTasks += cancelledPendingCount;
    }
    
    updateStatistics();
    
    bool hasRunningTasks = false;
    {
        QMutexLocker locker(&m_tasksMutex);
        hasRunningTasks = !m_activeTasks.isEmpty();
    }
    
    // 如果所有任务都已被取消，则立即回到空闲状态
    if (!hasRunningTasks && isRunning()) {
        int successCount = 0;
        int failCount = 0;
        {
            QMutexLocker statsLocker(&m_statsMutex);
            successCount = m_statistics.completedTasks;
            failCount = m_statistics.failedTasks;
        }
        
        setState(MigrationServiceState::Idle);
        emit allTasksCompleted(successCount, failCount);
    }
}

MigrationServiceState MigrationService::getState() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_state;
}

void MigrationService::setState(MigrationServiceState state)
{
    bool shouldEmit = false;
    
    {
        QMutexLocker locker(&m_stateMutex);
        if (m_state != state) {
            m_state = state;
            shouldEmit = true;
        }
    } // 释放锁
    
    // 在锁外发出信号，避免死锁
    if (shouldEmit) {
        emit stateChanged(state);
    }
}

MigrationStatistics MigrationService::getStatistics() const
{
    QMutexLocker locker(&m_statsMutex);
    return m_statistics;
}

QList<std::shared_ptr<MigrationTask>> MigrationService::getActiveTasks() const
{
    QMutexLocker locker(&m_tasksMutex);
    return m_activeTasks.values();
}

QList<std::shared_ptr<MigrationTask>> MigrationService::getPendingTasks() const
{
    return m_taskQueue->getPendingTasks();
}

void MigrationService::setThreadCount(int count)
{
    if (count <= 0) {
        count = 1;
    }
    if (count > 16) {
        count = 16; // 最多16个线程
    }
    
    m_threadCount = count;
    
    // 如果线程池已创建且处于空闲状态，重新创建
    if (m_threadPool && isIdle()) {
        m_threadPool.reset();
    }
}

int MigrationService::getThreadCount() const
{
    return m_threadCount;
}

void MigrationService::onTaskStarted(int taskId)
{
    emit taskProgress(taskId, 0);
    updateStatistics();
}

void MigrationService::onTaskProgress(int taskId, int progress)
{
    emit taskProgress(taskId, progress);
}

void MigrationService::onTaskCompleted(int taskId, bool success)
{
    {
        QMutexLocker locker(&m_tasksMutex);
        m_activeTasks.remove(taskId);
    }
    
    {
        QMutexLocker locker(&m_statsMutex);
        m_statistics.completedTasks++;
    }
    
    emit taskCompleted(taskId, success);
    updateStatistics();
    
    // 检查是否所有任务都完成了
    checkAllTasksCompleted();
}

void MigrationService::onTaskFailed(int taskId, const QString& error)
{
    {
        QMutexLocker locker(&m_tasksMutex);
        m_activeTasks.remove(taskId);
    }
    
    {
        QMutexLocker locker(&m_statsMutex);
        m_statistics.failedTasks++;
    }
    
    emit taskFailed(taskId, error);
    updateStatistics();
    
    // 检查是否所有任务都完成了
    checkAllTasksCompleted();
}

void MigrationService::checkAllTasksCompleted()
{
    // 检查活动任务和队列是否都为空
    bool hasActiveTasks = false;
    bool hasQueuedTasks = false;
    
    {
        QMutexLocker locker(&m_tasksMutex);
        hasActiveTasks = !m_activeTasks.isEmpty();
    }
    
    if (m_taskQueue) {
        hasQueuedTasks = (m_taskQueue->size() > 0);
    }
    
    // 如果没有活动任务且队列为空，且当前处于运行状态，则完成
    if (!hasActiveTasks && !hasQueuedTasks && isRunning()) {
        int successCount, failCount;
        {
            QMutexLocker locker(&m_statsMutex);
            successCount = m_statistics.completedTasks;
            failCount = m_statistics.failedTasks;
        }
        
        setState(MigrationServiceState::Idle);
        emit allTasksCompleted(successCount, failCount);
    }
}

void MigrationService::onAllTasksCompleted()
{
    // 这个槽由 MigrationThreadPool 调用
    // 但我们也在 onTaskCompleted/onTaskFailed 中手动检查
    checkAllTasksCompleted();
}

void MigrationService::onTotalBytesTransferred(qint64 bytes)
{
    {
        QMutexLocker locker(&m_statsMutex);
        m_statistics.transferredBytes += bytes;
    }
    
    updateTransferSpeed();
    updateStatistics();
}

bool MigrationService::validatePaths() const
{
    if (m_primaryPath.isEmpty() || m_backupPath.isEmpty()) {
        return false;
    }

    if (!QDir(m_primaryPath).exists()) {
        return false;
    }

    if (!QDir().mkpath(m_backupPath)) {
        return false;
    }

    return true;
}

void MigrationService::createTasksFromRecordIds(const QList<int>& recordIds)
{
    QList<std::shared_ptr<MigrationTask>> tasks;
    
    for (int recordId : recordIds) {
        const ExamRecord* record = ExamRecordManager::GetInstance()->getRecordById(recordId);
        if (!record) {
            continue;
        }

        // 检查源路径是否已经在备份路径中
        QString sourcePath = record->original_file_path;
        QDir backupDir(m_backupPath);
        QString canonicalBackupPath = backupDir.canonicalPath();
        QFileInfo sourceInfo(sourcePath);
        QString canonicalSourcePath = sourceInfo.canonicalPath();
        
        if (!canonicalBackupPath.isEmpty() && !canonicalSourcePath.isEmpty()) {
            if (canonicalSourcePath.startsWith(canonicalBackupPath, Qt::CaseInsensitive)) {
                qWarning() << "[MigrationService] 跳过已在备份路径中的记录:" 
                           << "recordId=" << recordId 
                           << "path=" << sourcePath
                           << "backup=" << m_backupPath;
                continue;
            }
        }

        QString targetPath = calculateTargetPath(record->original_file_path);
        auto task = std::make_shared<MigrationTask>(*record, targetPath);
        
        tasks.append(task);
        
        {
            QMutexLocker locker(&m_tasksMutex);
            m_activeTasks[task->getTaskId()] = task;
        }
    }
    
    // 加入队列
    m_taskQueue->enqueueBatch(tasks);
    
    // 更新统计信息
    {
        QMutexLocker locker(&m_statsMutex);
        m_statistics.totalTasks = tasks.size();
        m_statistics.completedTasks = 0;
        m_statistics.failedTasks = 0;
        m_statistics.pendingTasks = tasks.size();
        m_statistics.totalBytes = 0;
        m_statistics.transferredBytes = 0;
        
        // 计算总字节数
        for (const auto& task : tasks) {
            m_statistics.totalBytes += task->getTotalBytes();
        }
    }
}

void MigrationService::updateStatistics()
{
    MigrationStatistics stats;
    
    {
        QMutexLocker locker(&m_statsMutex);
        
        m_statistics.pendingTasks = m_taskQueue->size();
        
        // 计算预计剩余时间
        if (m_statistics.transferSpeed > 0 && m_statistics.totalBytes > 0) {
            qint64 remainingBytes = m_statistics.totalBytes - m_statistics.transferredBytes;
            m_statistics.estimatedTimeSeconds = static_cast<int>(remainingBytes / m_statistics.transferSpeed);
        } else {
            m_statistics.estimatedTimeSeconds = 0;
        }
        
        stats = m_statistics;
    } // 释放锁
    
    // 在锁外发出信号，避免死锁
    emit statisticsUpdated(stats);
}

void MigrationService::updateTransferSpeed()
{
    QDateTime now = QDateTime::currentDateTime();
    double speed = 0.0;
    bool shouldEmit = false;
    
    {
        QMutexLocker locker(&m_statsMutex);
        
        if (!m_lastSpeedUpdateTime.isValid()) {
            m_lastSpeedUpdateTime = now;
            m_lastTransferredBytes = m_statistics.transferredBytes;
            return;
        }
        
        qint64 elapsedMs = m_lastSpeedUpdateTime.msecsTo(now);
        if (elapsedMs < 1000) {
            return; // 至少1秒更新一次
        }
        
        qint64 bytesTransferred = m_statistics.transferredBytes - m_lastTransferredBytes;
        speed = (bytesTransferred * 1000.0) / elapsedMs; // bytes/s
        
        m_statistics.transferSpeed = speed;
        m_lastSpeedUpdateTime = now;
        m_lastTransferredBytes = m_statistics.transferredBytes;
        shouldEmit = true;
    } // 释放锁
    
    // 在锁外发出信号，避免死锁
    if (shouldEmit) {
        emit transferSpeedUpdated(speed);
    }
}

QString MigrationService::calculateTargetPath(const QString& sourcePath) const
{
    QDir primaryDir(m_primaryPath);
    QString relativePath = primaryDir.relativeFilePath(sourcePath);
    
    QDir backupDir(m_backupPath);
    QString targetPath = backupDir.filePath(relativePath);
    
    return targetPath;
}

// ==================== 后台监控功能 ====================

void MigrationService::startMonitoring(int checkIntervalMs)
{
    if (m_isMonitoring) {
        qDebug() << "[MigrationService] Monitoring already started";
        return;
    }
    
    auto* config = CfgPara::GetInstance();
    if (!config->enableCapacityMigration && !config->enableAutoMigration) {
        qDebug() << "[MigrationService] Both capacity and auto migration are disabled, monitoring not started";
        return;
    }
    
    m_isMonitoring = true;
    m_monitorTimer->start(checkIntervalMs);
    qDebug() << "[MigrationService] Monitoring started, check interval:" << checkIntervalMs << "ms";
}

void MigrationService::stopMonitoring()
{
    if (!m_isMonitoring) {
        return;
    }
    
    m_isMonitoring = false;
    if (m_monitorTimer) {
        m_monitorTimer->stop();
    }
    qDebug() << "[MigrationService] Monitoring stopped";
}

bool MigrationService::isMonitoring() const
{
    return m_isMonitoring;
}

void MigrationService::onMonitorTimerTimeout()
{
    // 定期检查容量和定时迁移条件
    checkCapacityThreshold();
    checkScheduledMigration();
}

bool MigrationService::checkCapacityThreshold()
{
    auto* config = CfgPara::GetInstance();
    
    // 检查是否启用容量监控
    if (!config->enableCapacityMigration) {
        return false;
    }
    
    // 防止频繁警告（1小时内只警告一次）
    if (m_lastCapacityWarningTime.isValid()) {
        qint64 minutesSinceLastWarning = m_lastCapacityWarningTime.secsTo(QDateTime::currentDateTime()) / 60;
        if (minutesSinceLastWarning < 60) {
            return false;
        }
    }
    
    // 检查主存储路径
    if (m_primaryPath.isEmpty()) {
        return false;
    }
    
    QStorageInfo storage(m_primaryPath);
    if (!storage.isValid() || !storage.isReady()) {
        qDebug() << "[MigrationService] Storage info not valid for path:" << m_primaryPath;
        return false;
    }
    
    // 计算已使用空间（GB）
    qint64 totalBytes = storage.bytesTotal();
    qint64 availableBytes = storage.bytesAvailable();
    qint64 usedBytes = totalBytes - availableBytes;
    qint64 usedSpaceGB = usedBytes / (1024 * 1024 * 1024);
    
    qint64 thresholdGB = config->maxPrimaryCapacityGB;
    
    qDebug() << "[MigrationService] Capacity check - Used:" << usedSpaceGB 
             << "GB, Threshold:" << thresholdGB << "GB";
    
    // 检查是否超过阈值
    if (usedSpaceGB >= thresholdGB) {        
        m_lastCapacityWarningTime = QDateTime::currentDateTime();
        emit capacityThresholdReached(usedSpaceGB, thresholdGB);
        return true;
    } else {
        qDebug() << "[MigrationService] Capacity OK (below threshold)";
    }
    
    return false;
}

bool MigrationService::checkScheduledMigration()
{
    auto* config = CfgPara::GetInstance();
    
    // 检查是否启用定时迁移
    if (!config->enableAutoMigration) {
        return false;
    }
    
    // 防止频繁警告（1天内只警告一次）
    if (m_lastScheduledWarningTime.isValid()) {
        qint64 daysSinceLastWarning = m_lastScheduledWarningTime.daysTo(QDateTime::currentDateTime());
        if (daysSinceLastWarning < 1) {
            return false;
        }
    }
    
    int migrationDays = config->autoMigrationDays;
    if (migrationDays <= 0) {
        return false;
    }
    
    // 从数据库查询最近的未迁移记录
    ExamRecordManager* recordManager = ExamRecordManager::GetInstance();
    QList<ExamRecord> unmigrated = recordManager->getRecordsByMigrationStatus(0); // 未迁移
    
    if (unmigrated.isEmpty()) {
        qDebug() << "[MigrationService] No unmigrated records found";
        return false;
    }
    
    // 获取当前时间
    QDateTime now = QDateTime::currentDateTime();
    
    // 检查是否有超过指定天数的记录
    bool hasDueRecords = false;
    for (const auto& record : unmigrated) {
        // exam_time 已经是 QDateTime 类型，不需要转换
        QDateTime recordTime = record.exam_time;
        
        if (!recordTime.isValid()) {
            continue;
        }
        
        qint64 daysSinceExam = recordTime.daysTo(now);
        if (daysSinceExam >= migrationDays) {
            hasDueRecords = true;
            break;
        }
    }
    
    if (hasDueRecords) {
        m_lastScheduledWarningTime = QDateTime::currentDateTime();
        emit scheduledMigrationDue(now);
        qDebug() << "[MigrationService] Scheduled migration due!";
        return true;
    }
    
    return false;
}

