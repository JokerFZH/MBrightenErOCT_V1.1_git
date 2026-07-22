#include "ImageLoaderThread.h"
#include <QImage>
#include <QDebug>

ImageLoaderThread::ImageLoaderThread(QObject* parent)
    : QThread(parent)
    , m_stopped(false)
{
}

ImageLoaderThread::~ImageLoaderThread()
{
    stopThread();
    wait();
}

void ImageLoaderThread::addTask(const QString& filePath, int index, int targetHeight)
{
    QMutexLocker locker(&m_mutex);

    ImageLoadTask task;
    task.filePath = filePath;
    task.index = index;
    task.targetHeight = targetHeight;
    task.canceled = false;

    m_taskQueue.enqueue(task);
    m_condition.wakeOne();
}

void ImageLoaderThread::clearTasks()
{
    QMutexLocker locker(&m_mutex);

    // 标记所有任务为已取消
    for (int i = 0; i < m_taskQueue.size(); ++i)
    {
        m_taskQueue[i].canceled = true;
    }

    // 清空队列
    m_taskQueue.clear();
}

void ImageLoaderThread::stopThread()
{
    m_mutex.lock();
    m_stopped = true;
    m_condition.wakeOne();
    m_mutex.unlock();
}

void ImageLoaderThread::run()
{
    while (!m_stopped)
    {
        m_mutex.lock();

        // 等待任务
        while (m_taskQueue.isEmpty() && !m_stopped)
        {
            m_condition.wait(&m_mutex);
        }

        if (m_stopped)
        {
            m_mutex.unlock();
            break;
        }

        // 取出任务
        ImageLoadTask task = m_taskQueue.dequeue();
        m_mutex.unlock();

        // 检查是否已取消
        if (task.canceled)
        {
            continue;
        }

        // 加载并缩放图片
        QPixmap pixmap = loadAndScaleImage(task.filePath, task.targetHeight);

        if (!pixmap.isNull())
        {
            emit imageLoaded(task.index, pixmap, task.filePath);
        }
        else
        {
            emit loadFailed(task.index, task.filePath);
        }
    }
}

QPixmap ImageLoaderThread::loadAndScaleImage(const QString& filePath, int targetHeight)
{
    // 使用QImage先加载
    QImage image(filePath);

    if (image.isNull())
    {
        qWarning() << "Failed to load image:" << filePath;
        return QPixmap();
    }

    // 计算宽高比
    int origWidth = image.width();
    int origHeight = image.height();

    if (origHeight == 0)
    {
        return QPixmap();
    }

    qreal aspectRatio = static_cast<qreal>(origWidth) / origHeight;
    int targetWidth = static_cast<int>(aspectRatio * targetHeight);

    // 缩放图片（使用快速变换以提升性能）
    QImage scaledImage = image.scaled(
        targetWidth,
        targetHeight,
        Qt::KeepAspectRatio,
        Qt::FastTransformation  // 使用快速变换
    );

    return QPixmap::fromImage(scaledImage);
}