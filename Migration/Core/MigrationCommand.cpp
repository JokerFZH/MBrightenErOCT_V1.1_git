#include "MigrationCommand.h"
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include "../../DBControl/ExamRecordManager.h"

// ==================== MigrateFileCommand ====================

MigrateFileCommand::MigrateFileCommand(std::shared_ptr<MigrationTask> task, 
                                       QObject* parent)
    : IMigrationCommand(parent)
    , m_task(task)
    , m_executed(false)
    , m_undone(false)
{
}

MigrateFileCommand::~MigrateFileCommand()
{
}

bool MigrateFileCommand::execute()
{
    if (!m_task) {
        emit commandError("任务对象为空");
        return false;
    }

    if (m_task->isCancellationRequested()) {
        emit commandCancelled();
        return false;
    }

    emit commandStarted();
    m_task->setState(MigrationTaskState::Running);

    QString sourcePath = m_task->getSourcePath();
    QString targetPath = m_task->getTargetPath();

    QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists()) {
        QString error = QString("源路径不存在: %1").arg(sourcePath);
        m_task->setErrorMessage(error);
        m_task->setState(MigrationTaskState::Failed);
        emit commandError(error);
        return false;
    }

    // 检查源路径和目标路径是否相同（防止二次迁移时删除备份文件）
    QFileInfo targetInfo(targetPath);
    QString canonicalSourcePath = sourceInfo.canonicalFilePath();
    QString canonicalTargetPath = targetInfo.canonicalFilePath();
    
    if (!canonicalSourcePath.isEmpty() && !canonicalTargetPath.isEmpty()) {
        if (canonicalSourcePath.compare(canonicalTargetPath, Qt::CaseInsensitive) == 0) {
            qWarning() << "[MigrationCommand] 源路径和目标路径相同，跳过迁移:"
                       << "source=" << sourcePath
                       << "target=" << targetPath;
            
            // 不报错，直接标记为完成
            m_executed = true;
            m_task->setState(MigrationTaskState::Completed);
            m_task->setProgress(100);
            emit commandCompleted(true);
            return true;
        }
    }

    // 计算总大小
    qint64 totalSize = calculateDirectorySize(sourcePath);
    m_task->setTotalBytes(totalSize);

    // 创建目标目录
    QDir().mkpath(targetInfo.absolutePath());

    bool success = false;
    if (sourceInfo.isDir()) {
        success = copyDirectory(sourcePath, targetPath);
    } else {
        success = copyFile(sourcePath, targetPath);
    }

    if (!success) {
        m_task->setState(MigrationTaskState::Failed);
        emit commandError(m_task->getErrorMessage());
        emit commandCompleted(false);
        return false;
    }

    // 更新数据库记录
    ExamRecord updatedRecord = m_task->getRecord();
    updatedRecord.original_file_path = targetPath;
    updatedRecord.migration_status = 1;  // 标记为已迁移
    
    if (!ExamRecordManager::GetInstance()->updateRecord(updatedRecord)) {
        QString error = "数据库更新失败";
        m_task->setErrorMessage(error);
        
        // 回滚文件操作
        if (sourceInfo.isDir()) {
            removeDirectory(targetPath);
        } else {
            QFile::remove(targetPath);
        }
        
        m_task->setState(MigrationTaskState::Failed);
        emit commandError(error);
        emit commandCompleted(false);
        return false;
    }

    // 删除源文件/目录
    QString startCleanupPath;
    if (sourceInfo.isDir()) {
        if (!removeDirectory(sourcePath)) {
            qWarning() << "删除源目录失败，但迁移已完成:" << sourcePath;
        } else {
            // 获取父目录路径，用于清理空目录
            startCleanupPath = sourceInfo.absolutePath();
        }
    } else {
        if (!QFile::remove(sourcePath)) {
            qWarning() << "删除源文件失败，但迁移已完成:" << sourcePath;
        } else {
            // 获取父目录路径，用于清理空目录
            startCleanupPath = sourceInfo.absolutePath();
        }
    }
    
    // 清理空的父级目录
    // 从文件/目录的父目录开始，向上清理空目录，直到遇到非空目录或根目录
    if (!startCleanupPath.isEmpty()) {
        // 找到主数据目录作为根路径（不删除根目录本身）
        // 通过源路径向上查找，直到找到包含 "oct" 或 "data" 的目录
        QString rootPath;
        QDir checkDir(sourcePath);
        while (checkDir.cdUp()) {
            QString dirName = checkDir.dirName().toLower();
            QString absolutePath = checkDir.absolutePath();
            
            // 如果是盘符根目录，停止
            if (absolutePath.length() <= 3) {
                rootPath = absolutePath;
                break;
            }
            
            // 如果目录名包含 oct 或 data，这可能是主数据目录
            if (dirName.contains("oct") || dirName.contains("data") || dirName.contains("test")) {
                rootPath = absolutePath;
                break;
            }
        }
        
        // 如果没找到合理的根目录，使用源路径的上上级目录作为保护
        if (rootPath.isEmpty()) {
            QDir sourceDir(sourcePath);
            sourceDir.cdUp(); // 上一级
            sourceDir.cdUp(); // 上上级
            rootPath = sourceDir.absolutePath();
        }
        
        qDebug() << "清理空目录: 起始路径=" << startCleanupPath << ", 根路径=" << rootPath;
        cleanupEmptyParentDirectories(startCleanupPath, rootPath);
    }

    m_executed = true;
    m_task->setState(MigrationTaskState::Completed);
    m_task->setProgress(100);
    emit commandCompleted(true);
    return true;
}

bool MigrateFileCommand::undo()
{
    if (!m_executed || m_undone) {
        return false;
    }

    // 撤销操作：将文件从目标路径移回源路径
    QString sourcePath = m_task->getSourcePath();
    QString targetPath = m_task->getTargetPath();

    QFileInfo targetInfo(targetPath);
    if (!targetInfo.exists()) {
        qWarning() << "目标路径不存在，无法撤销:" << targetPath;
        return false;
    }

    bool success = false;
    if (targetInfo.isDir()) {
        success = copyDirectory(targetPath, sourcePath);
        if (success) {
            removeDirectory(targetPath);
        }
    } else {
        QFile file(targetPath);
        success = file.rename(sourcePath);
    }

    if (success) {
        // 更新数据库记录
        ExamRecord updatedRecord = m_task->getRecord();
        updatedRecord.original_file_path = sourcePath;
        updatedRecord.migration_status = 0;  // 恢复为未迁移状态
        ExamRecordManager::GetInstance()->updateRecord(updatedRecord);
        
        m_undone = true;
    }

    return success;
}

void MigrateFileCommand::cancel()
{
    if (m_task) {
        m_task->requestCancellation();
        m_task->setState(MigrationTaskState::Cancelled);
    }
    emit commandCancelled();
}

QString MigrateFileCommand::getDescription() const
{
    if (m_task) {
        return QString("迁移记录 #%1: %2 -> %3")
            .arg(m_task->getRecordId())
            .arg(m_task->getSourcePath())
            .arg(m_task->getTargetPath());
    }
    return "迁移任务";
}

bool MigrateFileCommand::copyDirectory(const QString& fromPath, const QString& toPath)
{
    QDir fromDir(fromPath);
    if (!fromDir.exists()) {
        m_task->setErrorMessage(QString("源目录不存在: %1").arg(fromPath));
        return false;
    }

    QDir toDir(toPath);
    if (!toDir.exists()) {
        if (!QDir().mkpath(toPath)) {
            m_task->setErrorMessage(QString("无法创建目标目录: %1").arg(toPath));
            return false;
        }
    }

    // 复制文件
    QFileInfoList files = fromDir.entryInfoList(QDir::Files);
    for (const QFileInfo& fileInfo : files) {
        if (m_task->isCancellationRequested()) {
            return false;
        }

        QString fromFilePath = fileInfo.absoluteFilePath();
        QString toFilePath = toPath + "/" + fileInfo.fileName();

        if (!copyFile(fromFilePath, toFilePath)) {
            return false;
        }
    }

    // 递归复制子目录
    QFileInfoList dirs = fromDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo& dirInfo : dirs) {
        if (m_task->isCancellationRequested()) {
            return false;
        }

        QString fromDirPath = dirInfo.absoluteFilePath();
        QString toDirPath = toPath + "/" + dirInfo.fileName();

        if (!copyDirectory(fromDirPath, toDirPath)) {
            return false;
        }
    }

    return true;
}

bool MigrateFileCommand::copyFile(const QString& fromPath, const QString& toPath)
{
    QFile sourceFile(fromPath);
    if (!sourceFile.open(QIODevice::ReadOnly)) {
        m_task->setErrorMessage(QString("无法打开源文件: %1").arg(fromPath));
        return false;
    }

    QFile targetFile(toPath);
    if (!targetFile.open(QIODevice::WriteOnly)) {
        m_task->setErrorMessage(QString("无法创建目标文件: %1").arg(toPath));
        sourceFile.close();
        return false;
    }

    // 分块复制，提供进度更新
    const qint64 bufferSize = 1024 * 1024; // 1MB
    QByteArray buffer;
    qint64 totalRead = 0;
    qint64 fileSize = sourceFile.size();

    while (!sourceFile.atEnd()) {
        if (m_task->isCancellationRequested()) {
            sourceFile.close();
            targetFile.close();
            QFile::remove(toPath);
            return false;
        }

        buffer = sourceFile.read(bufferSize);
        qint64 written = targetFile.write(buffer);
        
        if (written != buffer.size()) {
            m_task->setErrorMessage(QString("写入文件失败: %1").arg(toPath));
            sourceFile.close();
            targetFile.close();
            QFile::remove(toPath);
            return false;
        }

        totalRead += written;
        m_task->addTransferredBytes(written);
    }

    sourceFile.close();
    targetFile.close();

    return true;
}

bool MigrateFileCommand::removeDirectory(const QString& dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return true;
    }

    // 删除所有文件
    QFileInfoList files = dir.entryInfoList(QDir::Files);
    for (const QFileInfo& fileInfo : files) {
        QFile file(fileInfo.absoluteFilePath());
        if (!file.remove()) {
            qWarning() << "删除文件失败:" << fileInfo.absoluteFilePath();
            return false;
        }
    }

    // 递归删除子目录
    QFileInfoList dirs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo& dirInfo : dirs) {
        if (!removeDirectory(dirInfo.absoluteFilePath())) {
            return false;
        }
    }

    // 删除当前目录
    if (!dir.rmdir(dirPath)) {
        qWarning() << "删除目录失败:" << dirPath;
        return false;
    }

    return true;
}

qint64 MigrateFileCommand::calculateDirectorySize(const QString& dirPath)
{
    qint64 size = 0;
    QFileInfo info(dirPath);

    if (info.isFile()) {
        return info.size();
    }

    if (!info.isDir()) {
        return 0;
    }

    QDir dir(dirPath);
    QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QFileInfo& entry : entries) {
        if (entry.isDir()) {
            size += calculateDirectorySize(entry.absoluteFilePath());
        } else {
            size += entry.size();
        }
    }

    return size;
}

void MigrateFileCommand::cleanupEmptyParentDirectories(const QString& startPath, const QString& rootPath)
{
    // 从起始路径向上清理空目录，直到根目录或遇到非空目录
    QDir currentDir(startPath);
    QString currentPath = currentDir.absolutePath();
    QString normalizedRootPath = QDir(rootPath).absolutePath();
    
    qDebug() << "开始清理空目录...";
    qDebug() << "  起始路径:" << currentPath;
    qDebug() << "  根路径:" << normalizedRootPath;
    
    while (true) {
        // 规范化当前路径
        currentPath = currentDir.absolutePath();
        
        // 如果已经到达或超过根目录，停止
        if (currentPath == normalizedRootPath || 
            currentPath.length() <= normalizedRootPath.length()) {
            qDebug() << "  到达根目录，停止清理:" << currentPath;
            break;
        }
        
        // 如果是盘符根目录，停止
        if (currentPath.length() <= 3) {
            qDebug() << "  到达盘符根目录，停止清理:" << currentPath;
            break;
        }
        
        // 检查目录是否为空
        QFileInfoList entries = currentDir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot);
        
        if (entries.isEmpty()) {
            // 目录为空，删除它
            QString dirPath = currentDir.absolutePath();
            QString dirName = currentDir.dirName();
            
            // 先向上移动到父目录
            if (!currentDir.cdUp()) {
                qDebug() << "  无法进入父目录，停止清理";
                break;
            }
            
            // 删除空目录
            if (QDir().rmdir(dirPath)) {
                qDebug() << "  ✓ 删除空目录:" << dirPath;
            } else {
                qWarning() << "  ✗ 删除空目录失败:" << dirPath;
                break;
            }
        } else {
            // 目录不为空，停止清理
            qDebug() << "  目录不为空，停止清理:" << currentPath 
                     << "(包含" << entries.size() << "个项目)";
            break;
        }
    }
    
    qDebug() << "空目录清理完成";
}

// ==================== MigrationCommandInvoker ====================

MigrationCommandInvoker::MigrationCommandInvoker(QObject* parent)
    : QObject(parent)
    , m_maxHistorySize(100)
{
}

MigrationCommandInvoker::~MigrationCommandInvoker()
{
}

bool MigrationCommandInvoker::executeCommand(std::shared_ptr<IMigrationCommand> command)
{
    if (!command) {
        return false;
    }

    bool success = command->execute();
    
    if (success && command->isUndoable()) {
        m_commandHistory.append(command);
        
        // 限制历史记录大小
        while (m_commandHistory.size() > m_maxHistorySize) {
            m_commandHistory.removeFirst();
        }
    }

    emit commandExecuted(success);
    return success;
}

bool MigrationCommandInvoker::undoLastCommand()
{
    if (m_commandHistory.isEmpty()) {
        return false;
    }

    auto lastCommand = m_commandHistory.takeLast();
    bool success = lastCommand->undo();
    
    emit commandUndone(success);
    return success;
}

void MigrationCommandInvoker::clearHistory()
{
    m_commandHistory.clear();
}
