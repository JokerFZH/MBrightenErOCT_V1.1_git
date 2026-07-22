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
    enum EditMode {
        Mode_None,
        Mode_DragCenter
    };

    explicit Radiation(QLabel* targetLabel, double radius = 80,
        double xOffset = 0.0, double yOffset = 0.0,
        QWidget* parent = nullptr);

    void setLineCount(int count);
    void setLineColor(const QColor& color);
    void setRadius(int radius);
    void setSelectedLine(int index);

    QPointF getDragTotalOffset() const { return m_totalDragOffset; }

    void startLineHighlight(int totalSeconds, bool startImmediately = true);
    void stopLineHighlight();

    void NotDrag();
    void CanDrag();

    void centerAtLabelCenter();
    void m_radiation_dragPositionDelta_convert(QPointF Pos);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QPointF mapToLabel(const QPointF& widgetPos) const;
    QPointF mapFromLabel(const QPointF& labelPos) const;
    QPointF constrainToLabel(const QPointF& labelPos) const;
    double distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b) const;

    // 在 to 点（endPoint1）画一个沿 from->to 方向的填充箭头
    void drawArrow(QPainter& painter, const QPointF& from, const QPointF& to) const;

    QLabel* m_targetLabel;
    QPointF m_center;
    int m_radius;
    int m_lineCount;
    QPen m_pen;
    EditMode m_editMode;
    QPointF m_lastMousePos;
    bool m_isDragging;

    QPointF m_dragStartCenter;
    QPointF m_totalDragOffset;
    QPointF convert_m_dragPositionDelta;

    QTimer* m_highlightTimer;
    int m_currentHighlightLine;
    int m_highlightTotalSec;
    int m_singleLineMs;
    bool m_dragState = true;

    double m_xOffset;
    double m_yOffset;
    int m_hoverLineIndex;
    int m_selectedLineIndex;

signals:
    void convert_m_dragPosnDelta(double x, double y);
    void signalLineSelected(int lineIndex);
};

#endif // RADIATION_H