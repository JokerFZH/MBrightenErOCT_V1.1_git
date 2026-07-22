#pragma once
#include <QString>
#include <QDateTime>
#include <QObject>
#include <atomic>
#include "../../DBControl/Common.h"
#include "../migration_global.h"

// 迁移任务状态枚举
enum class MigrationTaskState {
    Pending,      // 等待执行
    Running,      // 正在执行
    Paused,       // 已暂停
    Completed,    // 已完成
    Failed,       // 失败
    Cancelled     // 已取消
};

// 迁移任务类 - 封装单个迁移任务
class MIGRATION_EXPORT MigrationTask : public QObject {
    Q_OBJECT

public:
    explicit MigrationTask(const ExamRecord& record, 
                          const QString& targetPath,
                          QObject* parent = nullptr);
    
    ~MigrationTask();

    // 基本信息
    int getTaskId() const { return m_taskId; }
    int getRecordId() const { return m_record.record_id; }
    const ExamRecord& getRecord() const { return m_record; }
    QString getSourcePath() const { return m_record.original_file_path; }
    QString getTargetPath() const { return m_targetPath; }
    
    // 状态管理
    MigrationTaskState getState() const;
    void setState(MigrationTaskState state);
    bool isRunning() const { return getState() == MigrationTaskState::Running; }
    bool isPaused() const { return getState() == MigrationTaskState::Paused; }
    bool isCompleted() const { return getState() == MigrationTaskState::Completed; }
    bool isFailed() const { return getState() == MigrationTaskState::Failed; }
    bool isCancelled() const { return getState() == MigrationTaskState::Cancelled; }
    
    // 进度管理
    int getProgress() const { return m_progress.load(); }
    void setProgress(int progress);
    qint64 getTotalBytes() const { return m_totalBytes; }
    qint64 getTransferredBytes() const { return m_transferredBytes.load(); }
    void setTotalBytes(qint64 bytes);
    void addTransferredBytes(qint64 bytes);
    
    // 时间信息
    QDateTime getCreateTime() const { return m_createTime; }
    QDateTime getStartTime() const { return m_startTime; }
    QDateTime getEndTime() const { return m_endTime; }
    qint64 getElapsedTime() const;
    
    // 错误处理
    QString getErrorMessage() const { return m_errorMessage; }
    void setErrorMessage(const QString& error);
    
    // 重试机制
    int getRetryCount() const { return m_retryCount; }
    void incrementRetryCount() { m_retryCount++; }
    int getMaxRetries() const { return m_maxRetries; }
    void setMaxRetries(int maxRetries) { m_maxRetries = maxRetries; }
    bool canRetry() const { return m_retryCount < m_maxRetries; }
    
    // 优先级
    int getPriority() const { return m_priority; }
    void setPriority(int priority) { m_priority = priority; }
    
    // 取消标志
    bool isCancellationRequested() const { return m_cancellationRequested.load(); }
    void requestCancellation();

signals:
    void stateChanged(MigrationTaskState newState);
    void progressChanged(int progress);
    void errorOccurred(const QString& error);
    void bytesTransferred(qint64 bytes);

private:
    static int s_nextTaskId;
    
    int m_taskId;
    ExamRecord m_record;
    QString m_targetPath;
    
    std::atomic<MigrationTaskState> m_state;
    std::atomic<int> m_progress;
    std::atomic<qint64> m_transferredBytes;
    qint64 m_totalBytes;
    
    QDateTime m_createTime;
    QDateTime m_startTime;
    QDateTime m_endTime;
    
    QString m_errorMessage;
    int m_retryCount;
    int m_maxRetries;
    int m_priority;
    
    std::atomic<bool> m_cancellationRequested;
};
