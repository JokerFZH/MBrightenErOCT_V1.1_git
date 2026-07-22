#pragma once
#include <QObject>
#include <QString>
#include <memory>
#include "MigrationTask.h"
#include "../migration_global.h"

// Command 模式 - 支持执行、撤销和取消操作
class MIGRATION_EXPORT IMigrationCommand : public QObject {
    Q_OBJECT

public:
    explicit IMigrationCommand(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~IMigrationCommand() = default;

    // 执行命令
    virtual bool execute() = 0;
    
    // 撤销命令（回滚）
    virtual bool undo() = 0;
    
    // 取消命令
    virtual void cancel() = 0;
    
    // 获取命令描述
    virtual QString getDescription() const = 0;
    
    // 命令是否可撤销
    virtual bool isUndoable() const { return true; }

signals:
    void commandStarted();
    void commandProgress(int progress);
    void commandCompleted(bool success);
    void commandCancelled();
    void commandError(const QString& error);
};

// 具体命令：迁移文件命令
class MIGRATION_EXPORT MigrateFileCommand : public IMigrationCommand {
    Q_OBJECT

public:
    explicit MigrateFileCommand(std::shared_ptr<MigrationTask> task, 
                               QObject* parent = nullptr);
    
    ~MigrateFileCommand() override;

    bool execute() override;
    bool undo() override;
    void cancel() override;
    QString getDescription() const override;

    std::shared_ptr<MigrationTask> getTask() const { return m_task; }

private:
    bool copyDirectory(const QString& fromPath, const QString& toPath);
    bool removeDirectory(const QString& dirPath);
    bool copyFile(const QString& fromPath, const QString& toPath);
    qint64 calculateDirectorySize(const QString& dirPath);
    void cleanupEmptyParentDirectories(const QString& startPath, const QString& rootPath);
    
    std::shared_ptr<MigrationTask> m_task;
    bool m_executed;
    bool m_undone;
};

// 命令调用者
class MIGRATION_EXPORT MigrationCommandInvoker : public QObject {
    Q_OBJECT

public:
    explicit MigrationCommandInvoker(QObject* parent = nullptr);
    ~MigrationCommandInvoker();

    // 执行命令
    bool executeCommand(std::shared_ptr<IMigrationCommand> command);
    
    // 撤销最后一个命令
    bool undoLastCommand();
    
    // 清空历史
    void clearHistory();
    
    // 获取历史记录数量
    int getHistorySize() const { return m_commandHistory.size(); }

signals:
    void commandExecuted(bool success);
    void commandUndone(bool success);

private:
    QList<std::shared_ptr<IMigrationCommand>> m_commandHistory;
    int m_maxHistorySize;
};
