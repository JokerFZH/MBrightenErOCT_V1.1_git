#pragma once

#ifndef  __IMAGECACHE__
#define __IMAGECACHE__

#include <QPixmap>
#include <QString>
#include <QHash>
#include <QList>
#include <QMutex>

// 图片缓存管理器（LRU缓存）
class ImageCache
{
public:
    static ImageCache* GetInstance();

    // 添加缓存
    void addCache(const QString& key, const QPixmap& pixmap);

    // 获取缓存
    QPixmap getCache(const QString& key);

    // 检查是否存在
    bool contains(const QString& key) const;

    // 清空缓存
    void clear();

    // 设置最大缓存数量
    void setMaxCacheSize(int maxSize);

    // 获取当前缓存大小
    int cacheSize() const;

private:
    ImageCache();
    ~ImageCache();

    // LRU淘汰策略
    void evictOldest();

private:
    struct CacheNode
    {
        QString key;
        QPixmap pixmap;
        qint64 timestamp;  // 访问时间戳
    };

    QHash<QString, CacheNode> m_cache;
    QList<QString> m_lruList;  // LRU列表，最新的在前
    int m_maxCacheSize;
    mutable QMutex m_mutex;

    static ImageCache* s_instance;
};

#define ImageCacheInstance ImageCache::GetInstance()
#endif // __IMAGECACHE__