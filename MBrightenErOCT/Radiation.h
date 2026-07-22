#ifndef RADIATION_H
#define RADIATION_H

#include <QWidget>
#include <QPointF>
#include <QPen>
#include <QLabel>
#include <QTimer>

class Radiation : public QWidget
{
    Q_OBJECT
public:
    // 编辑模式：仅保留圆心拖动功能
    enum EditMode {
        Mode_None,       // 无操作
        Mode_DragCenter  // 拖动圆心
    };

    // 构造函数：参数为目标Label、默认圆半径
    explicit Radiation(QLabel* targetLabel, double radius = 80, QWidget* parent = nullptr);

    // 外部控制接口
    void setLineCount(int count);  // 设置等分线条数
    void setLineColor(const QColor& color);  // 设置线条颜色
    void setRadius(int radius);    // 设置圆半径

    QPointF getDragTotalOffset() const { return m_totalDragOffset; }

    void startLineHighlight(int totalSeconds, bool startImmediately = true);
    // 停止高亮（重置状态，所有线恢复默认样式）
    void stopLineHighlight();

    void NotDrag();//不可拖动
    void CanDrag();//可以拖动

	void centerAtLabelCenter(); // 将圆心移动到Label中心

    void  m_radiation_dragPositionDelta_convert(QPointF Pos);//偏移量转换振镜偏置电压函数
protected:
    // 事件重写
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
private:
    // 坐标转换工具
    QPointF mapToLabel(const QPointF& widgetPos) const;  // 窗口坐标 → Label坐标
    QPointF mapFromLabel(const QPointF& labelPos) const;  // Label坐标 → 窗口坐标

    // 约束圆心在Label内（确保圆不超出边界）
    QPointF constrainToLabel(const QPointF& labelPos) const;

    QLabel* m_targetLabel;  // 绘制目标Label（外部传入）
    QPointF m_center;       // 圆心（Label坐标系）
    int m_radius;           // 圆半径
    int m_lineCount;        // 等分线条数（外部控制）
    QPen m_pen;             // 绘制画笔
    EditMode m_editMode;    // 当前编辑模式
    QPointF m_lastMousePos; // 上一次鼠标位置（窗口坐标）
    bool m_isDragging;      // 拖动状态标记

    // 新增成员
    QPointF m_dragStartCenter;  // 拖动开始时的圆心位置（Label坐标系）
    QPointF m_totalDragOffset;  // 拖动前后的总偏移量（结束后更新）
    QPointF convert_m_dragPositionDelta; //转换成振镜偏置电压
    // 新增：高亮相关变量
    QTimer* m_highlightTimer;    // 控制高亮切换的定时器
    int m_currentHighlightLine;  // 当前高亮的线条索引（-1 表示无高亮）
    int m_highlightTotalSec;     // 外部传入的总高亮时长（秒）
    int m_singleLineMs;          // 单根线的高亮时长（毫秒，总时长均分后的值）
    bool m_dragState = true;              // 控制是否可编辑（拖动/旋转）

signals:
    void  convert_m_dragPosnDelta(double x, double y);
};

#endif // RADIATION_H