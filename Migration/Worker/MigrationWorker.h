#pragma once
#include <QThread>
#include <QMutex>
#include <memory>
#include "MigrationTaskQueue.h"
#include "../Core/MigrationCommand.h"
#include "../migration_global.h"

// 迁移工作线程
class MIGRATION_EXPORT MigrationWorker : public QThread {
    Q_OBJECT

public:
    explicit MigrationWorker(std::shared_ptr<MigrationTaskQueue> taskQueue,
                            const QString& targetBasePath,
                            QObject* parent = nullptr);
    ~MigrationWorker() override;

    // 启动/停止工作线程
    void startWorker();
    void stopWorker();
    
    // 暂停/恢复
    void pauseWorker();
    void resumeWorker();
    
    // 状态查询
    bool isRunning() const { return m_running; }
    bool isPaused() const { return m_paused; }
    
    // 当前任务
    std::shared_ptr<MigrationTask> getCurrentTask() const;
    
    // 工作线程ID
    int getWorkerId() const { return m_workerId; }

signals:
    void workerStarted(int workerId);
    void workerStopped(int workerId);
    void workerPaused(int workerId);
    void workerResumed(int workerId);
    
    void taskStarted(int taskId);
    void taskProgress(int taskId, int progress);
    void taskCompleted(int taskId, bool success);
    void taskFailed(int taskId, const QString& error);
    
    void bytesTransferred(qint64 bytes);

protected:
    void run() override;

private slots:
    void onTaskProgressChanged(int progress);
    void onTaskBytesTransferred(qint64 bytes);
    void onTaskErrorOccurred(const QString& error);

private:
    bool executeTask(std::shared_ptr<MigrationTask> task);
    QString calculateTargetPath(const QString& sourcePath);
    
    static int s_nextWorkerId;
    int m_workerId;
    
    std::shared_ptr<MigrationTaskQueue> m_taskQueue;
    QString m_targetBasePath;
    
    std::shared_ptr<MigrationTask> m_currentTask;
    mutable QMutex m_currentTaskMutex;
    
    std::atomic<bool> m_running;
    std::atomic<bool> m_paused;
    std::atomic<bool> m_stopRequested;
};

// 线程池管理器
class MIGRATION_EXPORT MigrationThreadPool : public QObject {
    Q_OBJECT

public:
    explicit MigrationThreadPool(int threadCount, 
                                std::shared_ptr<MigrationTaskQueue> taskQueue,
                                const QString& targetBasePath,
                                QObject* parent = nullptr);
    ~MigrationThreadPool();

    // 启动/停止线程池
    void start();
    void stop();
    
    // 暂停/恢复所有线程
    void pauseAll();
    void resumeAll();
    
    // 状态查询
    int getThreadCount() const { return m_workers.size(); }
    int getActiveThreadCount() const;
    bool isRunning() const { return m_running; }
    
    // 获取总体统计信息
    qint64 getTotalBytesTransferred() const;

signals:
    void poolStarted();
    void poolStopped();
    void allTasksCompleted();
    
    void taskStarted(int taskId);
    void taskProgress(int taskId, int progress);
    void taskCompleted(int taskId, bool success);
    void taskFailed(int taskId, const QString& error);
    
    void totalBytesTransferred(qint64 bytes);

private slots:
    void onWorkerTaskStarted(int taskId);
    void onWorkerTaskProgress(int taskId, int progress);
    void onWorkerTaskCompleted(int taskId, bool success);
    void onWorkerTaskFailed(int taskId, const QString& error);
    void onWorkerBytesTransferred(qint64 bytes);

private:
    QList<MigrationWorker*> m_workers;
    std::shared_ptr<MigrationTaskQueue> m_taskQueue;
    QString m_targetBasePath;
    int m_threadCount;
    bool m_running;
    
    mutable QMutex m_statsMutex;
    qint64 m_totalBytesTransferred;
    int m_completedTasks;
    int m_failedTasks;
};
