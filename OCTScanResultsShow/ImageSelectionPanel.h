#pragma once

#ifndef _IMAGESELECTIONPANEL_H_
#define _IMAGESELECTIONPANEL_H_

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QVector>
#include <QString>
#include <QLabel>
#include <QVBoxLayout>

class DisplayTiffWidget;
class QCheckBox;
class QFrame;

// 图像选择面板 - 用于报告预览时选择要打印的图像
class ImageSelectionPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ImageSelectionPanel(QWidget* parent = nullptr);
    ~ImageSelectionPanel();

    // 加载指定路径下的所有图像(.tiff 和 .jpg) - 单眼模式
    void LoadImages(const QString& screenshotPath);

    // 加载多个路径下的图像（双眼/随访模式）
    void LoadMultiPathImages(const QStringList& screenshotPaths, const QStringList& pathLabels);

    // 清空所有图像
    void ClearImages();

    // 清理指定路径的截图文件并重置状态
    void CleanupAndReset(const QStringList& pathsToClean);

    // 获取当前选中的图像路径列表（按索引从小到大排序）
    QStringList GetSelectedImagePaths() const;

    // 获取未选中的普通图像路径列表(.tiff)（退出时删除）
    QStringList GetDeselectedNormalImages() const;

    QRect GetImageSelectionPanelRect() const;

signals:
    // 图像选择状态改变时发送信号
    void imageSelectionChanged(const QString& imagePath, bool isChecked);

private slots:
    void onCheckBoxStateChanged();

private:
    void setupUI();
    void setupSingleModeUI();      // 设置单区域模式UI
    void setupDualModeUI();        // 设置双区域模式UI
    void clearLayout();            // 清空当前布局

    // 判断是否为3D截图（通过.jpg后缀）
    bool is3DScreenshot(const QString& filePath) const;

    // 从图像路径中提取记录路径信息
    QString ExtractRecordPathFromImagePath(const QString& imagePath) const;

    // 删除指定路径下的所有图像文件
    void DeleteTiffImagesInPaths(const QStringList& paths);

    // 加载单个路径的图像到指定布局
    void LoadImagesIntoGrid(const QString& screenshotPath,
        QGridLayout* gridLayout,
        QScrollArea* scrollArea);

private:
    // 主布局组件
    QVBoxLayout* m_mainLayout;
    QLabel* m_titleLabel;

    // 单区域模式组件
    QScrollArea* m_scrollArea;
    QWidget* m_scrollContent;
    QGridLayout* m_gridLayout;

    // 双区域模式组件
    QWidget* m_topContainer;           // 上半部分容器
    QScrollArea* m_topScrollArea;
    QWidget* m_topScrollContent;
    QGridLayout* m_topGridLayout;

    QFrame* m_separatorLine;           // 分隔线

    QWidget* m_bottomContainer;        // 下半部分容器
    QScrollArea* m_bottomScrollArea;
    QWidget* m_bottomScrollContent;
    QGridLayout* m_bottomGridLayout;

    // 当前模式
    bool m_isDualMode;

    // 存储所有图像信息
    struct ImageItem {
        DisplayTiffWidget* widget;
        QString filePath;
        bool isNormalImage;      // true: .tiff普通图像, false: .jpg 3D截图
        bool initiallyChecked;   // 初始是否选中
        QString recordPath;      // 所属记录路径
        QString pathLabel;       // 路径标签（如"随访"、"现在"、"左眼"、"右眼"）
        int pathIndex;           // 所属路径索引（0或1）
    };
    QVector<ImageItem> m_imageItems;

    QString m_screenshotPath;           // 单路径模式使用
    QStringList m_screenshotPaths;      // 多路径模式使用
    QStringList m_pathLabels;           // 路径标签
    QString m_lastPathsKey;  // 上次的路径组合，用于缓存判断
};
#endif // _IMAGESELECTIONPANEL_H_