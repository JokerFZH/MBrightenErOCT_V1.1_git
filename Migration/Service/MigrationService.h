#pragma once
#include <QObject>
#include <QTimer>
#include <QMutex>
#include <memory>
#include "../Core/MigrationTask.h"
#include "../Worker/MigrationTaskQueue.h"
#include "../Worker/MigrationWorker.h"
#include "../migration_global.h"

// 迁移服务状态
enum class MigrationServiceState {
    Idle,           // 空闲
    Running,        // 运行中
    Paused,         // 已暂停
    Stopping        // 正在停止
};

// 迁移统计信息
struct MIGRATION_EXPORT MigrationStatistics {
    int totalTasks;          // 总任务数
    int completedTasks;      // 已完成任务数
    int failedTasks;         // 失败任务数
    int pendingTasks;        // 待处理任务数
    qint64 totalBytes;       // 总字节数
    qint64 transferredBytes; // 已传输字节数
    double transferSpeed;    // 传输速度 (bytes/s)
    int estimatedTimeSeconds; // 预计剩余时间(秒)
};

// 迁移服务 - 外观模式，统一管理所有迁移功能
class MIGRATION_EXPORT MigrationService : public QObject {
    Q_OBJECT

public:
    static MigrationService* GetInstance();

    // 初始化和配置
    void initialize(const QString& primaryPath, const QString& backupPath);
    void setPaths(const QString& primaryPath, const QString& backupPath);
    QString getPrimaryPath() const;
    QString getBackupPath() const;
    
    // 迁移操作
    bool startMigration(const QList<int>& recordIds);  // 手动迁移指定记录
    bool startAutomaticMigration();  // 自动迁移所有未迁移记录 (migration_status=0)
    
    // 控制操作
    void pauseMigration();
    void resumeMigration();
    void stopMigration();
    void cancelAllTasks();
    
    // 状态查询
    MigrationServiceState getState() const;
    bool isRunning() const { return getState() == MigrationServiceState::Running; }
    bool isPaused() const { return getState() == MigrationServiceState::Paused; }
    bool isIdle() const { return getState() == MigrationServiceState::Idle; }
    
    // 统计信息
    MigrationStatistics getStatistics() const;
    QList<std::shared_ptr<MigrationTask>> getActiveTasks() const;
    QList<std::shared_ptr<MigrationTask>> getPendingTasks() const;
    
    // 线程池设置
    void setThreadCount(int count);
    int getThreadCount() const;
    
    // 后台监控功能
    void startMonitoring(int checkIntervalMs = 60000);  // 默认每分钟检查一次
    void stopMonitoring();
    bool isMonitoring() const;
    
    // 检查是否需要迁移（手动触发检查）
    bool checkCapacityThreshold();  // 检查容量是否超限
    bool checkScheduledMigration(); // 检查是否到达定时迁移时间

signals:
    // 服务状态信号
    void serviceStarted();
    void servicePaused();
    void serviceResumed();
    void serviceStopped();
    void stateChanged(MigrationServiceState newState);
    
    // 任务信号
    void migrationStarted(int totalTasks);
    void taskProgress(int taskId, int progress);
    void taskCompleted(int taskId, bool success);
    void taskFailed(int taskId, const QString& error);
    void allTasksCompleted(int successCount, int failCount);
    
    // 统计信号
    void statisticsUpdated(const MigrationStatistics& stats);
    void transferSpeedUpdated(double bytesPerSecond);
    
    // 错误信号
    void errorOccurred(const QString& error);
    
    // 监控信号
    void capacityThresholdReached(qint64 usedSpaceGB, qint64 thresholdGB);
    void scheduledMigrationDue(const QDateTime& lastMigrationTime);

private slots:
    void onTaskStarted(int taskId);
    void onTaskProgress(int taskId, int progress);
    void onTaskCompleted(int taskId, bool success);
    void onTaskFailed(int taskId, const QString& error);
    void onAllTasksCompleted();
    void onTotalBytesTransferred(qint64 bytes);
    
    // 监控定时器槽
    void onMonitorTimerTimeout();

private:
    MigrationService(QObject* parent = nullptr);
    ~MigrationService();
    
    static MigrationService* m_instance;
    
    void setState(MigrationServiceState state);
    bool validatePaths() const;
    void createTasksFromRecordIds(const QList<int>& recordIds);
    void updateStatistics();
    void updateTransferSpeed();
    QString calculateTargetPath(const QString& sourcePath) const;
    void checkAllTasksCompleted(); // 检查所有任务是否完成
    
    // 配置
    QString m_primaryPath;
    QString m_backupPath;
    
    // 工作组件
    std::shared_ptr<MigrationTaskQueue> m_taskQueue;
    std::shared_ptr<MigrationThreadPool> m_threadPool;
    
    // 状态管理
    mutable QMutex m_stateMutex;
    MigrationServiceState m_state;
    
    // 任务管理
    mutable QMutex m_tasksMutex;
    QMap<int, std::shared_ptr<MigrationTask>> m_activeTasks;
    
    // 统计信息
    mutable QMutex m_statsMutex;
    MigrationStatistics m_statistics;
    QDateTime m_lastSpeedUpdateTime;
    qint64 m_lastTransferredBytes;
    
    // 线程数
    int m_threadCount;
    
    // 后台监控
    QTimer* m_monitorTimer;
    bool m_isMonitoring;
    QDateTime m_lastCapacityWarningTime;   // 上次容量警告时间
    QDateTime m_lastScheduledWarningTime;  // 上次定时警告时间
};
