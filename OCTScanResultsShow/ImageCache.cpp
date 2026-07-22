#include "ImageCache.h"
#include <QDateTime>
#include <QDebug>

ImageCache* ImageCache::s_instance = nullptr;

ImageCache::ImageCache()
    : m_maxCacheSize(200)  // 默认缓存200张缩略图
{
}

ImageCache::~ImageCache()
{
}

ImageCache* ImageCache::GetInstance()
{
    if (!s_instance)
    {
        s_instance = new ImageCache();
    }
    return s_instance;
}

void ImageCache::addCache(const QString& key, const QPixmap& pixmap)
{
    QMutexLocker locker(&m_mutex);

    // 如果已存在，先移除
    if (m_cache.contains(key))
    {
        m_lruList.removeOne(key);
    }
    else
    {
        // 检查是否需要淘汰
        if (m_cache.size() >= m_maxCacheSize)
        {
            evictOldest();
        }
    }

    // 添加新缓存
    CacheNode node;
    node.key = key;
    node.pixmap = pixmap;
    node.timestamp = QDateTime::currentMSecsSinceEpoch();

    m_cache[key] = node;
    m_lruList.prepend(key);  // 添加到列表头部
}

QPixmap ImageCache::getCache(const QString& key)
{
    QMutexLocker locker(&m_mutex);

    if (!m_cache.contains(key))
    {
        return QPixmap();
    }

    // 更新访问时间
    m_cache[key].timestamp = QDateTime::currentMSecsSinceEpoch();

    // 移动到LRU列表头部
    m_lruList.removeOne(key);
    m_lruList.prepend(key);

    return m_cache[key].pixmap;
}

bool ImageCache::contains(const QString& key) const
{
    QMutexLocker locker(&m_mutex);
    return m_cache.contains(key);
}

void ImageCache::clear()
{
    QMutexLocker locker(&m_mutex);
    m_cache.clear();
    m_lruList.clear();
}

void ImageCache::setMaxCacheSize(int maxSize)
{
    QMutexLocker locker(&m_mutex);
    m_maxCacheSize = maxSize;

    // 如果当前缓存超过新限制，进行淘汰
    while (m_cache.size() > m_maxCacheSize)
    {
        evictOldest();
    }
}

int ImageCache::cacheSize() const
{
    QMutexLocker locker(&m_mutex);
    return m_cache.size();
}

void ImageCache::evictOldest()
{
    // 注意：调用此函数前必须已经加锁

    if (m_lruList.isEmpty())
    {
        return;
    }

    // 移除LRU列表尾部
    QString oldestKey = m_lruList.takeLast();
    m_cache.remove(oldestKey);

    //qDebug() << "ImageCache: Evicted" << oldestKey;
}