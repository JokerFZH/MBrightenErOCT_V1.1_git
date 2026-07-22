#include "MigrationWorker.h"
#include "../../Common/Pubh/CfgPara.h"
#include <QDir>
#include <QFileInfo>
#include <QMutexLocker>
#include <QDebug>

// ==================== MigrationWorker ====================

int MigrationWorker::s_nextWorkerId = 1;

MigrationWorker::MigrationWorker(std::shared_ptr<MigrationTaskQueue> taskQueue,
                                 const QString& targetBasePath,
                                 QObject* parent)
    : QThread(parent)
    , m_workerId(s_nextWorkerId++)
    , m_taskQueue(taskQueue)
    , m_targetBasePath(targetBasePath)
    , m_running(false)
    , m_paused(false)
    , m_stopRequested(false)
{
}

MigrationWorker::~MigrationWorker()
{
    stopWorker();
}

void MigrationWorker::startWorker()
{
    if (!m_running) {
        m_stopRequested = false;
        start();
    }
}

void MigrationWorker::stopWorker()
{
    if (m_running) {
        m_stopRequested = true;
        
        // 取消当前任务
        {
            QMutexLocker locker(&m_currentTaskMutex);
            if (m_currentTask) {
                m_currentTask->requestCancellation();
            }
        }
        
        // 等待线程结束
        if (!wait(5000)) {
            terminate();
            wait();
        }
    }
}

void MigrationWorker::pauseWorker()
{
    if (!m_paused) {
        m_paused = true;
        emit workerPaused(m_workerId);
    }
}

void MigrationWorker::resumeWorker()
{
    if (m_paused) {
        m_paused = false;
        emit workerResumed(m_workerId);
    }
}

std::shared_ptr<MigrationTask> MigrationWorker::getCurrentTask() const
{
    QMutexLocker locker(&m_currentTaskMutex);
    return m_currentTask;
}

void MigrationWorker::run()
{
    m_running = true;
    emit workerStarted(m_workerId);

    while (!m_stopRequested) {
        // 暂停时等待
        while (m_paused && !m_stopRequested) {
            msleep(100);
        }

        if (m_stopRequested) {
            break;
        }

        // 从队列获取任务
        auto task = m_taskQueue->dequeue(1000); // 1秒超时
        
        if (!task) {
            continue; // 超时，继续循环
        }

        if (m_stopRequested) {
            break;
        }

        // 设置当前任务
        {
            QMutexLocker locker(&m_currentTaskMutex);
            m_currentTask = task;
        }

        // 连接任务信号
        connect(task.get(), &MigrationTask::progressChanged,
                this, &MigrationWorker::onTaskProgressChanged);
        connect(task.get(), &MigrationTask::bytesTransferred,
                this, &MigrationWorker::onTaskBytesTransferred);
        connect(task.get(), &MigrationTask::errorOccurred,
                this, &MigrationWorker::onTaskErrorOccurred);

        // 执行任务
        emit taskStarted(task->getTaskId());
        bool success = executeTask(task);

        // 断开信号
        disconnect(task.get(), nullptr, this, nullptr);

        // 清除当前任务
        {
            QMutexLocker locker(&m_currentTaskMutex);
            m_currentTask.reset();
        }

        // 发送完成信号
        if (success) {
            emit taskCompleted(task->getTaskId(), true);
        } else {
            emit taskFailed(task->getTaskId(), task->getErrorMessage());
        }
    }

    m_running = false;
    emit workerStopped(m_workerId);
}

bool MigrationWorker::executeTask(std::shared_ptr<MigrationTask> task)
{
    if (!task) {
        return false;
    }

    // 计算目标路径
    QString targetPath = calculateTargetPath(task->getSourcePath());
    task->setState(MigrationTaskState::Running);

    // 创建并执行命令
    auto command = std::make_shared<MigrateFileCommand>(task);
    bool success = command->execute();

    return success;
}

QString MigrationWorker::calculateTargetPath(const QString& sourcePath)
{
    // 从配置中获取主路径
    auto config = CfgPara::GetInstance();
    QString primaryPath = QString::fromStdString(config->sysForderFolder);
    
    // 计算相对路径
    QDir primaryDir(primaryPath);
    QString relativePath = primaryDir.relativeFilePath(sourcePath);
    
    // 构建目标路径
    QDir backupDir(m_targetBasePath);
    QString targetPath = backupDir.filePath(relativePath);
    
    return targetPath;
}

void MigrationWorker::onTaskProgressChanged(int progress)
{
    QMutexLocker locker(&m_currentTaskMutex);
    if (m_currentTask) {
        emit taskProgress(m_currentTask->getTaskId(), progress);
    }
}

void MigrationWorker::onTaskBytesTransferred(qint64 bytes)
{
    emit bytesTransferred(bytes);
}

void MigrationWorker::onTaskErrorOccurred(const QString& error)
{
    QMutexLocker locker(&m_currentTaskMutex);
    if (m_currentTask) {
        qWarning() << "Task" << m_currentTask->getTaskId() << "error:" << error;
    }
}

// ==================== MigrationThreadPool ====================

MigrationThreadPool::MigrationThreadPool(int threadCount,
                                         std::shared_ptr<MigrationTaskQueue> taskQueue,
                                         const QString& targetBasePath,
                                         QObject* parent)
    : QObject(parent)
    , m_taskQueue(taskQueue)
    , m_targetBasePath(targetBasePath)
    , m_threadCount(threadCount)
    , m_running(false)
    , m_totalBytesTransferred(0)
    , m_completedTasks(0)
    , m_failedTasks(0)
{
    // 创建工作线程
    for (int i = 0; i < threadCount; ++i) {
        auto worker = new MigrationWorker(taskQueue, targetBasePath, this);
        
        // 连接信号
        connect(worker, &MigrationWorker::taskStarted,
                this, &MigrationThreadPool::onWorkerTaskStarted);
        connect(worker, &MigrationWorker::taskProgress,
                this, &MigrationThreadPool::onWorkerTaskProgress);
        connect(worker, &MigrationWorker::taskCompleted,
                this, &MigrationThreadPool::onWorkerTaskCompleted);
        connect(worker, &MigrationWorker::taskFailed,
                this, &MigrationThreadPool::onWorkerTaskFailed);
        connect(worker, &MigrationWorker::bytesTransferred,
                this, &MigrationThreadPool::onWorkerBytesTransferred);
        
        m_workers.append(worker);
    }
}

MigrationThreadPool::~MigrationThreadPool()
{
    stop();
    
    for (auto worker : m_workers) {
        delete worker;
    }
    m_workers.clear();
}

void MigrationThreadPool::start()
{
    if (m_running) {
        return;
    }

    m_running = true;
    
    // 重置统计信息
    {
        QMutexLocker locker(&m_statsMutex);
        m_totalBytesTransferred = 0;
        m_completedTasks = 0;
        m_failedTasks = 0;
    }

    // 启动所有工作线程
    for (auto worker : m_workers) {
        worker->startWorker();
    }

    emit poolStarted();
}

void MigrationThreadPool::stop()
{
    if (!m_running) {
        return;
    }

    // 停止所有工作线程
    for (auto worker : m_workers) {
        worker->stopWorker();
    }

    m_running = false;
    emit poolStopped();
}

void MigrationThreadPool::pauseAll()
{
    for (auto worker : m_workers) {
        worker->pauseWorker();
    }
}

void MigrationThreadPool::resumeAll()
{
    for (auto worker : m_workers) {
        worker->resumeWorker();
    }
}

int MigrationThreadPool::getActiveThreadCount() const
{
    int count = 0;
    for (auto worker : m_workers) {
        if (worker->isRunning() && !worker->isPaused()) {
            count++;
        }
    }
    return count;
}

qint64 MigrationThreadPool::getTotalBytesTransferred() const
{
    QMutexLocker locker(&m_statsMutex);
    return m_totalBytesTransferred;
}

void MigrationThreadPool::onWorkerTaskStarted(int taskId)
{
    emit taskStarted(taskId);
}

void MigrationThreadPool::onWorkerTaskProgress(int taskId, int progress)
{
    emit taskProgress(taskId, progress);
}

void MigrationThreadPool::onWorkerTaskCompleted(int taskId, bool success)
{
    {
        QMutexLocker locker(&m_statsMutex);
        m_completedTasks++;
    }
    
    emit taskCompleted(taskId, success);
    
    // 检查是否所有任务都完成了
    if (m_taskQueue->isEmpty() && getActiveThreadCount() == 0) {
        emit allTasksCompleted();
    }
}

void MigrationThreadPool::onWorkerTaskFailed(int taskId, const QString& error)
{
    {
        QMutexLocker locker(&m_statsMutex);
        m_failedTasks++;
    }
    
    emit taskFailed(taskId, error);
}

void MigrationThreadPool::onWorkerBytesTransferred(qint64 bytes)
{
    {
        QMutexLocker locker(&m_statsMutex);
        m_totalBytesTransferred += bytes;
    }
    
    emit totalBytesTransferred(bytes);
}
