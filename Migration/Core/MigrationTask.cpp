#include "MigrationTask.h"
#include <QFileInfo>

int MigrationTask::s_nextTaskId = 1;

MigrationTask::MigrationTask(const ExamRecord& record, 
                             const QString& targetPath,
                             QObject* parent)
    : QObject(parent)
    , m_taskId(s_nextTaskId++)
    , m_record(record)
    , m_targetPath(targetPath)
    , m_state(MigrationTaskState::Pending)
    , m_progress(0)
    , m_transferredBytes(0)
    , m_totalBytes(0)
    , m_createTime(QDateTime::currentDateTime())
    , m_retryCount(0)
    , m_maxRetries(3)
    , m_priority(0)
    , m_cancellationRequested(false)
{
}

MigrationTask::~MigrationTask()
{
}

MigrationTaskState MigrationTask::getState() const
{
    return m_state.load();
}

void MigrationTask::setState(MigrationTaskState state)
{
    MigrationTaskState oldState = m_state.exchange(state);
    
    if (oldState != state) {
        // 更新时间戳
        if (state == MigrationTaskState::Running && oldState == MigrationTaskState::Pending) {
            m_startTime = QDateTime::currentDateTime();
        }
        else if (state == MigrationTaskState::Completed || 
                 state == MigrationTaskState::Failed || 
                 state == MigrationTaskState::Cancelled) {
            m_endTime = QDateTime::currentDateTime();
        }
        
        emit stateChanged(state);
    }
}

void MigrationTask::setProgress(int progress)
{
    if (progress < 0) progress = 0;
    if (progress > 100) progress = 100;
    
    int oldProgress = m_progress.exchange(progress);
    if (oldProgress != progress) {
        emit progressChanged(progress);
    }
}

void MigrationTask::setTotalBytes(qint64 bytes)
{
    m_totalBytes = bytes;
}

void MigrationTask::addTransferredBytes(qint64 bytes)
{
    m_transferredBytes.fetch_add(bytes);
    
    // 更新进度百分比
    if (m_totalBytes > 0) {
        int progress = static_cast<int>((m_transferredBytes.load() * 100) / m_totalBytes);
        setProgress(progress);
    }
    
    emit bytesTransferred(bytes);
}

qint64 MigrationTask::getElapsedTime() const
{
    if (!m_startTime.isValid()) {
        return 0;
    }
    
    QDateTime endTime = m_endTime.isValid() ? m_endTime : QDateTime::currentDateTime();
    return m_startTime.msecsTo(endTime);
}

void MigrationTask::setErrorMessage(const QString& error)
{
    m_errorMessage = error;
    emit errorOccurred(error);
}

void MigrationTask::requestCancellation()
{
    m_cancellationRequested.store(true);
}
