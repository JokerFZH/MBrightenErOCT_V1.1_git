#ifndef SINGLETLINE_H
#define SINGLETLINE_H

#include <QWidget>
#include <QPointF>
#include <QPen>
#include <QLabel>
#include <QMouseEvent>

class SingletLine : public QWidget
{
    Q_OBJECT

public:
    // 编辑模式枚举：合并旋转模式，不再区分起点/终点
    enum EditMode {
        Mode_None,          // 无操作
        Mode_DragWhole,     // 整体拖动线段
        Mode_Rotate         // 拖动任意端点绕中心旋转（统一模式）
    };
    Q_ENUM(EditMode)

        // 构造函数
        explicit SingletLine(QLabel* parentLabel, int fixedLength = 200, QWidget* parent = nullptr);

    // 原有功能接口
    void setLineColor(const QColor& color);
    void setFixedLength(int length); //动态配置线长
    int getFixedLength() const;

    // 新增：可编辑性控制
    void setEditableTrue();  //可
    void setEditableFalse();  //不可
    bool isEditable() const;          // 获取当前是否可编辑状态

    // 新增：数据获取接口
    qreal getRotateAngleDelta() const;       // 获取旋转角度差值（度，正=顺时针，负=逆时针）
    QString getRotateDirection() const;      // 获取旋转方向（"顺时针"/"逆时针"/"无旋转"）
    QPointF getCenterOffset() const;         // 获取拖动中心偏移量（Label坐标系，x/y带正负）

    void singlelineReset();
	//void setLineLength(int length);//动态配置线长

    void  m_singletLine_dragPositionDelta_convert(QPointF Pos);//偏移量转换振镜偏置电压函数

protected:
    // 事件重写
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    // 辅助方法
    QPointF mapToLabel(const QPointF& widgetPos) const;       // 窗口坐标 → Label坐标
    QPointF mapFromLabel(const QPointF& labelPos) const;     // Label坐标 → 窗口坐标
    bool isPointInsideLabel(const QPointF& labelPos) const;  // 检查点是否在Label内
    QPointF constrainPointToLabel(const QPointF& labelPos) const; // 限制点在Label内
    double distanceFromPointToLine(const QPointF& point, const QPointF& lineStart, const QPointF& lineEnd) const; // 点到线段距离
    void maintainFixedLength();                               // 保持线段固定长度
    QPointF rotatePointAroundCenter(const QPointF& point, const QPointF& center, qreal angleDeg); // 绕中心旋转点
    qreal calculateAngleBetweenPoints(const QPointF& center, const QPointF& target) const; // 计算两点间角度（度）
    void convertLabelToWidgetCoords(QPoint& start, QPoint& end, QPoint& center);// Label坐标转窗口坐标
	void setupPainterPen(QPainter& painter); // 设置画笔属性
    void drawHandles(QPainter& painter, const QPoint& widgetStart, const QPoint& widgetEnd, const QPoint& widgetCenter);

    QLabel* m_parentLabel;        // 父容器Label
    QPointF m_labelStart;         // 线段起点（Label坐标系）
    QPointF m_labelEnd;           // 线段终点
    QPointF m_labelCenter;        // 线段中心点
    QPointF m_lastMousePos;       // 上一次鼠标位置（窗口坐标系）
    EditMode m_editMode;          // 当前编辑模式
    int m_handleSize;             // 端点控制点大小
    QPen m_pen;                   // 绘制画笔
    int m_fixedLength;            // 线段固定长度
    qreal m_initialRotateAngle;   // 旋转模式启动时的初始角度（用于实时计算）

    // 新增：状态记录变量（用于计算差值）
    qreal m_rotateStartAngle;     // 旋转操作开始时的线段初始角度（度）
    qreal m_rotateTotalDelta;     // 旋转操作结束后的总角度差值（度）
    QPointF m_dragStartCenter;    // 拖动操作开始时的中心位置（Label坐标系）
    QPointF m_centerTotalOffset;  // 拖动操作结束后的总中心偏移量（Label坐标系）
    QPointF convert_m_dragPositionDelta; //转换成振镜偏置电压

    // 新增：可编辑性控制变量
    bool m_editable=true;              // 控制是否可编辑（拖动/旋转）
signals:
    void  convert_m_dragPosnDelta(double x, double y);//转换成振镜偏置电压信号
    void  convert_m_dragAngle(double angle);
};

#endif // SINGLETLINE_H
