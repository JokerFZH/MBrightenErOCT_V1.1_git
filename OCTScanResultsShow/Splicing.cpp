#include "Splicing.h"
#include "ui_splicing.h"
#include <QFileDialog>
#include <QPixmap>
#include <QPainter>
#include <algorithm>

Splicing::Splicing(QWidget* parent) : QWidget(parent), ui(new Ui::splicingClass) {
    ui->setupUi(this);  // 初始化UI（匹配QWidget基类）

    // 初始化图形场景与视图（使用UI中的graphicsView_2）
    m_scene = new QGraphicsScene(this);
    ui->graphicsView_2->setScene(m_scene);
    ui->graphicsView_2->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);


    // 右键菜单策略（绑定到graphicsView_2）
    ui->graphicsView_2->setContextMenuPolicy(Qt::CustomContextMenu);

    // 初始化选中项指针
    m_selectedItem = nullptr;

    // 信号槽连接（使用UI中实际的控件名称）
    connect(ui->horizontalSlider_2, &QSlider::valueChanged, this, &Splicing::onRotationChanged);
    connect(ui->pushButton_3, &QPushButton::clicked, this, &Splicing::loadImages);  // 加载图片按钮：pushButton_3
    connect(ui->pushButton_4, &QPushButton::clicked, this, &Splicing::removeSelected);  // 移除选中按钮：pushButton_4
    connect(m_scene, &QGraphicsScene::selectionChanged, this, &Splicing::onSelectionChanged);
    connect(ui->graphicsView_2, &QWidget::customContextMenuRequested, this, &Splicing::showContextMenu);

    // 初始化滑块范围（-180~180°，与UI默认文本匹配）
    ui->horizontalSlider_2->setRange(-180, 180);
    ui->horizontalSlider_2->setValue(0);  // 初始值设为0，避免与标签冲突
    ui->horizontalSlider_2->setEnabled(false);  // 初始禁用滑块
}

Splicing::~Splicing() {
    qDeleteAll(m_items);  // 释放所有图片项
    delete m_scene;       // 释放图形场景
    delete ui;            // 释放UI对象
}

void Splicing::loadImages() {
    QStringList filePaths = QFileDialog::getOpenFileNames(
        this, "选择图片", "", "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)"
    );
    if (filePaths.isEmpty()) return;

    bool hadItems = !m_items.isEmpty();

    for (const QString& filePath : filePaths) {
        QPixmap pixmap(filePath);
        if (pixmap.isNull()) continue;

        QGraphicsPixmapItem* item = new QGraphicsPixmapItem(pixmap);
        item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable);  // 可移动+可选中
        item->setTransformOriginPoint(item->boundingRect().center());  // 旋转中心为图片中心

        // 设置Z轴（列表顺序越靠后，Z值越大，显示越上层）
        item->setZValue(m_items.size());

        // 定位到场景中心附近，避免重叠
        QRectF sceneRect = m_scene->itemsBoundingRect();
        QPointF basePos = sceneRect.isValid() ? sceneRect.center() : QPointF(0, 0);
        item->setPos(basePos + QPointF(m_items.size() * 10.0, m_items.size() * 10.0));

        m_scene->addItem(item);
        m_items.append(item);
    }

    // 更新场景范围（留出边缘空间）
    m_scene->setSceneRect(m_scene->itemsBoundingRect().adjusted(-50, -50, 50, 50));
    if (!hadItems) {
        ui->graphicsView_2->fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);  // 首次加载时适配视图
    }
    applyZByListOrder();
}

void Splicing::showContextMenu(const QPoint& pos) {
    // 将视图坐标转换为场景坐标（使用graphicsView_2）
    QPointF scenePos = ui->graphicsView_2->mapToScene(pos);
    QGraphicsItem* hitItem = m_scene->itemAt(scenePos, ui->graphicsView_2->transform());
    QGraphicsPixmapItem* hitPixmap = qgraphicsitem_cast<QGraphicsPixmapItem*>(hitItem);
    if (!hitPixmap) return;  // 未点击图片项则不显示菜单

    // 选中点击的图片项
    for (QGraphicsItem* item : m_scene->selectedItems()) item->setSelected(false);
    hitPixmap->setSelected(true);
    m_selectedItem = hitPixmap;

    int itemIndex = m_items.indexOf(m_selectedItem);
    bool hasMultipleItems = m_items.size() > 1;

    // 构建右键菜单
    QMenu menu(this);
    // 样式表：白色底色 + 可选/不可选文字亮暗区分 + 仅选中时加底色
    menu.setStyleSheet(R"(
    QMenu {
        background-color: white;        /* 菜单整体底色为白色 */
        color: black;                   /* 默认文字颜色 */
        border: 1px solid #cccccc;      /* 菜单边框 */
        border-radius: 4px;
    }
    QMenu::item {
        padding: 5px 20px;             /* 菜单项内边距 */
        background-color: transparent; /* 正常状态无底色（继承菜单白色） */
        color: black;                  /* 可选项文字（亮） */
    }
    QMenu::item:disabled {
        color: #999999;                /* 不可选项文字（暗灰，仅文字变亮暗） */
        /* 不设置 background-color，保持透明（继承菜单白色） */
    }
    QMenu::item:selected:enabled {     /* 仅对可选项生效的选中样式 */
        background-color: #eeeeee;     /* 悬浮/选中时添加浅灰底色 */
    }
    QMenu::separator {
        background-color: #cccccc;     /* 分隔线颜色 */
        height: 1px;
        margin: 2px 0;
    }
)");


    QAction* actBringToFront = menu.addAction("置于顶层");
    QAction* actMoveUp = menu.addAction("上移一层");
    QAction* actMoveDown = menu.addAction("下移一层");
    QAction* actSendToBack = menu.addAction("置于底层");
    menu.addSeparator();
    QAction* actDelete = menu.addAction("删除");

    // 根据项的位置启用/禁用菜单（末尾为顶层，开头为底层）
    actBringToFront->setEnabled(hasMultipleItems && itemIndex != m_items.size() - 1);
    actMoveUp->setEnabled(hasMultipleItems && itemIndex != m_items.size() - 1);
    actMoveDown->setEnabled(hasMultipleItems && itemIndex > 0);
    actSendToBack->setEnabled(hasMultipleItems && itemIndex > 0);

    // 处理菜单选择
    QAction* chosenAction = menu.exec(ui->graphicsView_2->viewport()->mapToGlobal(pos));
    if (!chosenAction) return;

    if (chosenAction == actBringToFront) bringToFront();
    else if (chosenAction == actMoveUp) moveUpOne();
    else if (chosenAction == actMoveDown) moveDownOne();
    else if (chosenAction == actSendToBack) sendToBack();
    else if (chosenAction == actDelete) removeSelected();
}

void Splicing::bringToFront() {
    if (!m_selectedItem) return;
    int idx = m_items.indexOf(m_selectedItem);
    if (idx >= 0 && idx != m_items.size() - 1) {
        m_items.removeAt(idx);
        m_items.append(m_selectedItem);  // 移到列表末尾（顶层）
        applyZByListOrder();
        m_scene->update();
    }
}

void Splicing::sendToBack() {
    if (!m_selectedItem) return;
    int idx = m_items.indexOf(m_selectedItem);
    if (idx > 0) {
        m_items.removeAt(idx);
        m_items.prepend(m_selectedItem);  // 移到列表开头（底层）
        applyZByListOrder();
        m_scene->update();
    }
}

void Splicing::moveUpOne() {
    if (!m_selectedItem) return;
    int idx = m_items.indexOf(m_selectedItem);
    if (idx >= 0 && idx < m_items.size() - 1) {
        m_items.swapItemsAt(idx, idx + 1);  // 与后一项交换（上移一层）
        applyZByListOrder();
        m_scene->update();
    }
}

void Splicing::moveDownOne() {
    if (!m_selectedItem) return;
    int idx = m_items.indexOf(m_selectedItem);
    if (idx > 0) {
        m_items.swapItemsAt(idx, idx - 1);  // 与前一项交换（下移一层）
        applyZByListOrder();
        m_scene->update();
    }
}

void Splicing::applyZByListOrder() {
    // 按列表顺序更新Z轴：索引越小，Z值越小（越底层）
    for (int i = 0; i < m_items.size(); ++i) {
        m_items[i]->setZValue(i);
    }
}

void Splicing::onRotationChanged(int angle) {
    if (m_selectedItem) {
        m_selectedItem->setRotation(angle);  // 旋转选中项
        ui->label_4->setText(QString("当前角度：%1°").arg(angle));  // 更新角度标签（label_4）
    }
}

void Splicing::onSelectionChanged() {
    QList<QGraphicsItem*> selectedItems = m_scene->selectedItems();
    QGraphicsPixmapItem* newSelected = nullptr;
    if (!selectedItems.isEmpty()) {
        newSelected = qgraphicsitem_cast<QGraphicsPixmapItem*>(selectedItems.first());
    }
    m_selectedItem = newSelected;

    if (m_selectedItem) {
        // 选中项存在时，同步滑块值
        ui->horizontalSlider_2->blockSignals(true);  // 避免触发额外信号
        ui->horizontalSlider_2->setEnabled(true);
        ui->horizontalSlider_2->setValue(static_cast<int>(m_selectedItem->rotation()));
        ui->horizontalSlider_2->blockSignals(false);
        ui->label_4->setText(QString("当前角度：%1°").arg(static_cast<int>(m_selectedItem->rotation())));
    }
    else {
        // 无选中项时，禁用滑块并重置标签
        ui->horizontalSlider_2->setEnabled(false);
        ui->label_4->setText("当前角度：—");
    }
}

void Splicing::removeSelected() {
    if (!m_selectedItem) return;

    // 从列表和场景中移除选中项
    int idx = m_items.indexOf(m_selectedItem);
    if (idx >= 0) m_items.removeAt(idx);
    m_scene->removeItem(m_selectedItem);
    delete m_selectedItem;  // 释放内存
    m_selectedItem = nullptr;

    // 重置UI状态
    ui->horizontalSlider_2->setEnabled(false);
    ui->horizontalSlider_2->setValue(0);
    ui->label_4->setText("当前角度：—");

    // 更新场景范围
    m_scene->setSceneRect(m_scene->itemsBoundingRect().adjusted(-50, -50, 50, 50));

    // 重新应用Z轴顺序
    applyZByListOrder();
}