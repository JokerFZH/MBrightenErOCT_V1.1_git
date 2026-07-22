#include "MigrationTaskQueue.h"
#include <QMutexLocker>
#include <algorithm>

MigrationTaskQueue::MigrationTaskQueue(QObject* parent)
    : QObject(parent)
    , m_paused(false)
{
}

MigrationTaskQueue::~MigrationTaskQueue()
{
    clear();
}

void MigrationTaskQueue::enqueue(std::shared_ptr<MigrationTask> task)
{
    if (!task) {
        return;
    }

    QMutexLocker locker(&m_mutex);
    m_queue.enqueue(task);
    m_condition.wakeOne();
    
    emit taskEnqueued(task->getTaskId());
}

void MigrationTaskQueue::enqueueBatch(const QList<std::shared_ptr<MigrationTask>>& tasks)
{
    if (tasks.isEmpty()) {
        return;
    }

    QMutexLocker locker(&m_mutex);
    for (const auto& task : tasks) {
        if (task) {
            m_queue.enqueue(task);
            emit taskEnqueued(task->getTaskId());
        }
    }
    m_condition.wakeAll();
}

std::shared_ptr<MigrationTask> MigrationTaskQueue::dequeue(int timeoutMs)
{
    QMutexLocker locker(&m_mutex);
    
    while (m_queue.isEmpty() || m_paused) {
        if (timeoutMs < 0) {
            m_condition.wait(&m_mutex);
        } else {
            if (!m_condition.wait(&m_mutex, timeoutMs)) {
                return nullptr; // 超时
            }
        }
    }
    
    if (m_queue.isEmpty()) {
        return nullptr;
    }
    
    auto task = m_queue.dequeue();
    if (task) {
        emit taskDequeued(task->getTaskId());
    }
    
    return task;
}

std::shared_ptr<MigrationTask> MigrationTaskQueue::tryDequeue()
{
    QMutexLocker locker(&m_mutex);
    
    if (m_queue.isEmpty() || m_paused) {
        return nullptr;
    }
    
    auto task = m_queue.dequeue();
    if (task) {
        emit taskDequeued(task->getTaskId());
    }
    
    return task;
}

int MigrationTaskQueue::size() const
{
    QMutexLocker locker(&m_mutex);
    return m_queue.size();
}

bool MigrationTaskQueue::isEmpty() const
{
    QMutexLocker locker(&m_mutex);
    return m_queue.isEmpty();
}

void MigrationTaskQueue::clear()
{
    QMutexLocker locker(&m_mutex);
    m_queue.clear();
    emit queueCleared();
}

void MigrationTaskQueue::pause()
{
    QMutexLocker locker(&m_mutex);
    if (!m_paused) {
        m_paused = true;
        emit queuePaused();
    }
}

void MigrationTaskQueue::resume()
{
    QMutexLocker locker(&m_mutex);
    if (m_paused) {
        m_paused = false;
        m_condition.wakeAll();
        emit queueResumed();
    }
}

bool MigrationTaskQueue::isPaused() const
{
    QMutexLocker locker(&m_mutex);
    return m_paused;
}

QList<std::shared_ptr<MigrationTask>> MigrationTaskQueue::getPendingTasks() const
{
    QMutexLocker locker(&m_mutex);
    
    QList<std::shared_ptr<MigrationTask>> tasks;
    // 注意：QQueue没有直接的迭代器，需要复制
    auto queueCopy = m_queue;
    while (!queueCopy.isEmpty()) {
        tasks.append(queueCopy.dequeue());
    }
    
    return tasks;
}

void MigrationTaskQueue::sortByPriority()
{
    QMutexLocker locker(&m_mutex);
    
    if (m_queue.isEmpty()) {
        return;
    }
    
    // 将队列转换为列表进行排序
    QList<std::shared_ptr<MigrationTask>> taskList;
    while (!m_queue.isEmpty()) {
        taskList.append(m_queue.dequeue());
    }
    
    // 按优先级排序（高优先级在前）
    std::sort(taskList.begin(), taskList.end(), 
        [](const std::shared_ptr<MigrationTask>& a, const std::shared_ptr<MigrationTask>& b) {
            return a->getPriority() > b->getPriority();
        });
    
    // 重新加入队列
    for (const auto& task : taskList) {
        m_queue.enqueue(task);
    }
}

bool MigrationTaskQueue::removeTask(int taskId)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_queue.isEmpty()) {
        return false;
    }
    
    // 将队列转换为列表进行查找和删除
    QList<std::shared_ptr<MigrationTask>> taskList;
    bool found = false;
    
    while (!m_queue.isEmpty()) {
        auto task = m_queue.dequeue();
        if (task->getTaskId() == taskId) {
            found = true;
            // 不加入列表，即删除
        } else {
            taskList.append(task);
        }
    }
    
    // 重新加入队列
    for (const auto& task : taskList) {
        m_queue.enqueue(task);
    }
    
    return found;
}
