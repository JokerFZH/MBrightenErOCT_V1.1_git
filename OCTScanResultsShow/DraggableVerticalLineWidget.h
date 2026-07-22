#pragma once

#include <QWidget>
#include <QTimer>
#include <QPainter>
#include <QtGlobal>  // 为了 Q_DECL_EXPORT / Q_DECL_IMPORT
#include <QList>
#include <QHash>

#if defined(OCTSCANRESULTSHOW_LIB)
#  define VerticalLineAPI Q_DECL_EXPORT
#else
#  define VerticalLineAPI Q_DECL_IMPORT
#endif

QT_BEGIN_NAMESPACE
class QPaintEvent;
class QMouseEvent;
class QEnterEvent;
QT_END_NAMESPACE

class VerticalLineAPI DraggableVerticalLineWidget : public QWidget
{
    Q_OBJECT

public:
    enum ArrowDirection {
        NoArrow,
        ArrowUp,
        ArrowDown,
        ArrowBoth
    };

    explicit DraggableVerticalLineWidget(QWidget* parent = nullptr);
    ~DraggableVerticalLineWidget();

    void setLineX(int x);
    int getLineX();

    void setDragEnabled(bool enabled);
    bool getDragEnabled() const;

    void setLineVisible(bool visible);
    bool getVisible() const;

    void setXRange(int minX, int maxX);
    void setYRange(int minY, int maxY);
    int getMinX() const;
    int getMaxX() const;
    int getMinY() const;
    int getMaxY() const;

    void setLineColor(const QColor& color);
    void setLineColor(int r, int g, int b, int alpha = 255);
    void setLineStyle(Qt::PenStyle style);
    void setArrowVisible(bool visible);
    void setArrowDirection(ArrowDirection dir);
    void setOffset(int x, int y);

    // 热区设置
    void setHotZoneExpand(int expand);
    int getHotZoneExpand() const;

    // ========== 多目标穿透接口 ==========
    void addPassThroughTarget(QWidget* targetWidget);
    void removePassThroughTarget(QWidget* targetWidget);
    void clearPassThroughTargets();
    QList<QWidget*> getPassThroughTargets() const;
    void setPassThroughTarget(QWidget* targetWidget);
    QWidget* getPassThroughTarget() const;

    void setHighlightOnHover(bool enabled);
    bool getHighlightOnHover() const;

signals:
    void lineXChanged(int x);

protected:
    // 重写 event，非热区穿透
    bool event(QEvent* event) override;

    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void drawLine(QPainter& painter);
    void drawArrows(QPainter& painter);
    bool isInHotZone(const QPoint& pos) const;
    void updateLineX(int newX);

    // 转发事件给所有下层目标
    bool forwardMouseEventToAllTargets(QMouseEvent* event);
    bool forwardMouseMoveToAllTargets(QMouseEvent* event);

    // 管理下层控件 hover 状态（多目标版本）
    void updateHoverTargetForWidget(QWidget* targetWidget, const QPoint& globalPos);
    void clearHoverTargetForWidget(QWidget* targetWidget);
    void clearAllHoverTargets();

private slots:
    void onDebounceTimeout();

private:
    int m_lineX;
    bool m_isDragging;
    bool m_isHovered;
    bool m_dragEnabled;
    bool m_isVisible;
    int m_pendingX;
    bool m_hasPendingSignal;
    bool m_highlightOnHover;
    int m_minX;
    int m_maxX;
    int m_minY;
    int m_maxY;
    QColor m_lineColor;
    Qt::PenStyle m_lineStyle;
    ArrowDirection m_arrowDirection;
    QTimer* m_debounceTimer;
    int m_hotZoneExpand;

    // ========== 多目标穿透 ==========
    QList<QWidget*> m_passThroughTargets;
    // 记录每个顶层目标最后 hover 的子控件
    QHash<QWidget*, QWidget*> m_lastHoverTargets;

    int m_offsetX;
    int m_offsetY;

    static constexpr int DEFAULT_HOT_ZONE_EXPAND = 5;
};