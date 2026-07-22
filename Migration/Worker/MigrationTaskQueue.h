#pragma once
#include <QObject>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <memory>
#include "../Core/MigrationTask.h"
#include "../migration_global.h"

// 线程安全的任务队列
class MIGRATION_EXPORT MigrationTaskQueue : public QObject {
    Q_OBJECT

public:
    explicit MigrationTaskQueue(QObject* parent = nullptr);
    ~MigrationTaskQueue();

    // 添加任务
    void enqueue(std::shared_ptr<MigrationTask> task);
    
    // 批量添加任务
    void enqueueBatch(const QList<std::shared_ptr<MigrationTask>>& tasks);
    
    // 获取下一个任务（阻塞）
    std::shared_ptr<MigrationTask> dequeue(int timeoutMs = -1);
    
    // 尝试获取下一个任务（非阻塞）
    std::shared_ptr<MigrationTask> tryDequeue();
    
    // 队列大小
    int size() const;
    
    // 队列是否为空
    bool isEmpty() const;
    
    // 清空队列
    void clear();
    
    // 暂停队列
    void pause();
    
    // 恢复队列
    void resume();
    
    // 队列是否暂停
    bool isPaused() const;
    
    // 获取所有待处理任务
    QList<std::shared_ptr<MigrationTask>> getPendingTasks() const;
    
    // 根据优先级排序
    void sortByPriority();
    
    // 移除特定任务
    bool removeTask(int taskId);

signals:
    void taskEnqueued(int taskId);
    void taskDequeued(int taskId);
    void queueCleared();
    void queuePaused();
    void queueResumed();

private:
    mutable QMutex m_mutex;
    QWaitCondition m_condition;
    QQueue<std::shared_ptr<MigrationTask>> m_queue;
    bool m_paused;
};
