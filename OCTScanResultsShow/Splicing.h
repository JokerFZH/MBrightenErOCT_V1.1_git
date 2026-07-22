#ifndef PUZZLE_H
#define PUZZLE_H

#include <QWidget>  // 匹配UI文件的QWidget基类
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QList>
#include <QMenu>
#include "ui_Splicing.h"



class Splicing : public QWidget {  // 继承自QWidget，与UI基类一致
    Q_OBJECT

public:
    explicit Splicing(QWidget* parent = nullptr);
    ~Splicing() override;

private slots:
    void loadImages();             // 加载图片
    void onRotationChanged(int angle); // 滑块角度变化
    void removeSelected();         // 移除选中项
    void onSelectionChanged();     // 选中项变化时更新UI
    void showContextMenu(const QPoint& pos); // 右键菜单
    void bringToFront();           // 置于顶层
    void sendToBack();             // 置于底层
    void moveUpOne();              // 上移一层
    void moveDownOne();            // 下移一层
    void applyZByListOrder();      // 按列表顺序更新Z轴

private:
    Ui::splicingClass* ui;           // 匹配UI文件的类名（splicingClass）
    QGraphicsScene* m_scene;       // 图形场景
    QList<QGraphicsPixmapItem*> m_items; // 存储所有图片项
    QGraphicsPixmapItem* m_selectedItem; // 当前选中项
};

#endif // PUZZLE_H