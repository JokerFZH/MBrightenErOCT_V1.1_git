#pragma once

#ifndef  __IMAGELOADERTHREAD__
#define __IMAGELOADERTHREAD__

#include <QThread>
#include <QPixmap>
#include <QString>
#include <QMutex>
#include <QWaitCondition>
#include <QQueue>

// 图片加载任务结构
struct ImageLoadTask
{
    QString filePath;        // 图片路径
    int targetHeight;        // 目标高度
    int index;              // 索引（用于识别控件）
    bool canceled;          // 是否已取消

    ImageLoadTask() : targetHeight(132), index(-1), canceled(false) {}
};

// 异步图片加载线程
class ImageLoaderThread : public QThread
{
    Q_OBJECT

public:
    ImageLoaderThread(QObject* parent = nullptr);
    ~ImageLoaderThread();

    // 添加加载任务
    void addTask(const QString& filePath, int index, int targetHeight = 132);

    // 清空任务队列
    void clearTasks();

    // 停止线程
    void stopThread();

signals:
    // 图片加载完成信号
    void imageLoaded(int index, const QPixmap& pixmap, const QString& filePath);

    // 加载失败信号
    void loadFailed(int index, const QString& filePath);

protected:
    void run() override;

private:
    QQueue<ImageLoadTask> m_taskQueue;
    QMutex m_mutex;
    QWaitCondition m_condition;
    bool m_stopped;

    // 加载并缩放图片
    QPixmap loadAndScaleImage(const QString& filePath, int targetHeight);
};

#endif // __IMAGELOADERTHREAD__