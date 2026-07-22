#ifndef OCTACHUNKING_H
#define OCTACHUNKING_H

#include <QWidget>
#include <QLabel>
#include <QRect>
#include <QColor>
#include <QVector>
#include <QObject>
#include <QMouseEvent>
#include <QSettings>
#include <QFile>
#include <opencv2/opencv.hpp>
#include "../Common/Pubh/CfgPara.h"
//#include "Logger.h"

// 分块状态枚举
enum class ChunkState {
    Initial = 3,  // 初始
    Success = 0,  // 采集成功
    Failed = 1,   // 采集失败/数据处理失败
    Processed = 2 // 数据处理成功
};

class OCTAChunking : public QWidget
{
    Q_OBJECT
public:
    explicit OCTAChunking(QLabel* targetLabel, int blockCount, QObject* parent = nullptr); // 构造函数：初始化分块框与目标Label关联
    ~OCTAChunking(); // 析构函数：清理事件过滤器

    // 核心功能接口
    QString getImagePath() const; // 获取当前关联的图片路径
    void setImagePath(const QString& path); // 设置关联的图片路径

    void performChunking(); // 执行分块绘制：触发重绘并确保位置正确
    void setBlockCount(int count); // 设置分块数量（必须大于0）
    void setQlabelBackgroundImage(QLabel* label,const QString& path);

    void setQlabelBackgroundImage(QLabel* label, QPixmap path);
    QPixmap cvMatToQPixmap(cv::Mat& mat);
    void setQlabelBackgroundImageWithMat(QLabel* label, cv::Mat& p);

    int getBlockCount() const; // 获取当前分块数量
    void initBlockStates(int blockCount); // 初始化分块状态集合（全部设为初始状态）
    int getCurrentBlock() const; // 获取当前操作的分块索引
    void setCurrentBlock(int currentBlock); // 设置当前操作的分块索引（带边界检查）
    void resetCurrentBlock(); // 重置当前分块索引为初始值（0）
    void updateBlockState(int status); // 更新当前分块状态，并自动切换到下一块（仅成功状态切换）
    void onlyupdateBlockState(int status); // 仅更新当前分块状态，不切换到下一块

    // 外部控制分块框（位置+大小）
    void setChunkFramePosition(const QPoint& pos); // 设置分块框位置（相对于Label的局部坐标）------------------分块框 初始化 接受外部偏移量接口   初始块框不再直接设置到label中心会有一定偏移
    void setChunkFrameSize(const QSize& size); // 设置分块框大小（通过QSize参数）
	void setChunkFrameSize(int width, int height); // 设置分块框大小（通过单独的宽高参数）  --------------------设置分块框大小比例接口  接受参数后 函数内部设置比例

    // 选中分块操作接口
    int getSelectedBlock() const;      // 获取当前选中的分块索引（-1表示无选中）
    void setSelectedBlock(int block);  // 设置选中的分块（带边界检查）
    void clearSelectedBlock();         // 取消所有分块的选中状态

    // 分块框相对Label的偏移量（Label左上角为基准的绝对偏移）
    QPoint getFrameTopLeftOffset() const;

    // 拖动位置变化量（拖动后左上角 - 拖动前左上角）
    QPoint getDragPositionDelta() const; // 获取本次拖动的位置变化量
    void resetDragPositionDelta();       // 重置变化量（用于下次拖动前清零）

    void setQlabelSizeFromConfig(QLabel* QLabel);

    void NotDrag();//不可拖动
    void CanDrag();//可以拖动

    // 新增：清除所有分块和分块框的函数
    void clearAllChunks();

    //重置选中块
	void resetSelectedBlock();

    // 新增：设置备份分块的样式（灰色虚线边框）
    void setBackupFrameStyle();

	//获取当前分块框的偏移量 转换固视灯单位  度单位（每五个像素为固视灯一度）
    QPointF gettheOffsetDegree();

    //获取转换后的偏移量
    void  m_dragPositionDelta_convert(QPointF Pos);

    // 设置线模式：lineCount为线数量（默认2）
    // horizontalMode=true时，不再分块，只画横线（隐藏左右竖线，上下边框算在lineCount内）
    // verticalMode=true时，同时画相同数量的竖线（左右边框算在lineCount内）；false时不画竖线
    void setLineMode(int lineCount = 2, bool horizontalMode = false, bool verticalMode = false);

protected:
     //事件重写
    void paintEvent(QPaintEvent* event) override; // 重绘事件：绘制分块框、分隔线和填充色
    void mousePressEvent(QMouseEvent* event) override; // 鼠标按下事件：判断是否开始拖动分块框
    void mouseMoveEvent(QMouseEvent* event) override; // 鼠标移动事件：处理分块框拖动逻辑
    void mouseReleaseEvent(QMouseEvent* event) override; // 鼠标释放事件：结束分块框拖动状态
    bool eventFilter(QObject* watched, QEvent* event) override; // 事件过滤器：监听Label大小变化
    void mouseDoubleClickEvent(QMouseEvent* event) override; // 双击事件（触发分块选中）

private:
    // 辅助函数
    void constraintToLabel(QRect& chunkFrame); // 限制分块框在Label内部，且不小于最小尺寸
    QRect getLabelGlobalRect() const; // 获取Label在父控件中的绝对区域（坐标和尺寸）
    void alignCenterToLabel(); // 将分块框中心与Label中心对齐                       ------------------分块框 初始化 接受外部偏移量接口   初始块框不再直接设置到label中心会有一定偏移  这个也可以
    ChunkState statusToChunkState(int status); //将状态值转换为ChunkState

private:
    CfgPara* m_cfgXml;
    QLabel* m_targetLabel = nullptr;             // 目标显示Label，分块框绘制在其上方
    int m_blockCount = 0;                        // 分块总数，决定垂直方向的分块数量
    QString m_imagePath;                         // 图片路径，存储关联图像的文件路径
    int m_currentBlock = 0;                      // 当前操作分块索引，标识正在处理的分块
    QVector<ChunkState> m_blockStates;           // 分块状态集合，记录每个分块的状态
    QRect m_chunkFrame;                          // 分块框矩形（坐标基于Label的父控件）
    bool m_isDragging = false;                   // 拖动状态标识：true表示正在拖动
	bool m_dragState = true;                     // 是否可以拖动
    QPoint m_mouseInFrameOffset;                 // 鼠标在分块框内的相对偏移
    const int MIN_FRAME_SIZE = 60;               // 分块框最小尺寸（宽高均不小于此值）
    const int MAX_FRAME_SIZE = 261;

    // 选中分块相关
    int m_selectedBlock = -1;          // 当前选中的分块索引（-1表示无选中）
    const QColor SELECTED_BORDER_COLOR = QColor(255, 215, 0); // 选中分块边框色（金色）
    const int SELECTED_BORDER_WIDTH = 2; // 选中分块边框宽度

    // 分块框相对Label的绝对偏移（Label左上角为基准）
    QPoint m_frameTopLeftOffset;//像素转振镜偏置变量
    QPointF  m_convert_centerDragPositionDelta;//转换后

    
    //拖动位置变化量相关
    QPoint m_dragStartFramePos;  // 拖动开始时，分块框的左上角坐标（父控件坐标系）
    QPoint m_dragPositionDelta;  // 拖动后 - 拖动前 的位置变化量  =================================
    QPoint m_centerDragPositionDelta;   //拖动后中心-控件中心

    // 备份分块样式标记（默认false，true表示备份框）
    bool m_isBackupFrame = false;
    // 备份分块的边框样式
    const QColor BACKUP_BORDER_COLOR = QColor(255, 0, 0);
    const int BACKUP_BORDER_WIDTH = 2;
    const Qt::PenStyle BACKUP_BORDER_STYLE = Qt::SolidLine;

    int m_lineCount = 2;           // 线数量
    bool m_horizontalMode = false; // 横线模式：true时不分块，只画横线
    bool m_verticalMode = false;   // 竖线模式：true时同时画相同数量的竖线
    int m_distributionWidth = 0;   // 线模式：原始宽度（横线长度/竖线长度）
    int m_distributionHeight = 0; // 线模式：原始高度（横线/竖线分布范围）
signals:
    void frameOffsetUpdated(const QPoint& offset);
    void  convert_m_dragPosnDelta(double x ,double y );


};

#endif // OCTACHUNKING_H