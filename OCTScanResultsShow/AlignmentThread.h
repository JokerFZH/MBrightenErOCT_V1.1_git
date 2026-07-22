#pragma once

#include <QThread>
#include <QAtomicInt>
#include <memory>
#include <vector>
#include <exception>
#include "../DBControl/Common.h"
#include <opencv2/opencv.hpp>

class Registrator;

class AlignmentThread : public QThread
{
    Q_OBJECT

public:
    AlignmentThread();
    ~AlignmentThread();

    AlignmentThread(const AlignmentThread&) = delete;
    AlignmentThread& operator=(const AlignmentThread&) = delete;

signals:
    void signalAlignmentFinished();
    void signalProcessLog(const QString& log);
    void signalAlignmentProgress(double progress);
    void signalAlignmentError(const QString& error);

public:
    void SetOriginPath(const QString& path);
    void SetExamRecord(const ExamRecord& record);

    // 中断控制方法
    void RequestStop();
    bool IsStopped() const;

    void SafeStop(int timeoutMs = 5000);

protected:
    void run() override;

private:
    class FileCleaner {
    public:
        FileCleaner(const QString& path, AlignmentThread* parent);
        ~FileCleaner();
        void disableCleanup() { m_needCleanup = false; }
        void setPartialCleanup(bool partial) { m_partialCleanup = partial; }

    private:
        QString m_path;
        AlignmentThread* m_parent;
        bool m_needCleanup = true;
        bool m_partialCleanup = false;
    };
    
    class AlignmentException : public std::exception {
    public:
        AlignmentException(const QString& message) : m_message(message.toStdString()) {}
        const char* what() const noexcept override { return m_message.c_str(); }

    private:
        std::string m_message;
    };

private:
    // 添加清理未完成数据的方法
    void cleanupIncompleteData(bool partialCleanup = false);
    void safeCleanup();
    bool checkPathsAndDirectories();
    std::pair<int, int> countImages();
    std::pair<bool, QString> decideImageSource(int originalCount, int denoisedCount);
    std::pair<std::vector<cv::Mat>, std::vector<QString>> loadImages(const QString& path, int totalCount);
    void processAlignment(const std::vector<cv::Mat>& inputImages,
        const std::vector<QString>& outputPaths,
        const QString& outputDir);
    void saveAlignedImages(const std::vector<cv::Mat>& images,
        const std::vector<QString>& paths);

private:
    QString m_oriPath;
    ExamRecord m_Record;
    std::unique_ptr <Registrator> p_Registrator;
    QAtomicInt m_StopRequested;
    QAtomicInt m_IsRunning;
};