#ifndef RASTERWIDGET_H
#define RASTERWIDGET_H

#include <QWidget>
#include <QPointF>
#include <QPen>
#include <QLabel>
#include <QTimer>

class RasterWidget : public QWidget
{
    Q_OBJECT
public:
    explicit RasterWidget(QLabel* targetLabel,
        double xOffset = 0.0, double yOffset = 0.0,
        QWidget* parent = nullptr);

    // 设置线模式：lineCount为单方向线数（默认2）
    // horizontalMode=true时，画横线
    // verticalMode=true时，同时画相同数量的竖线，序号接续在横线之后
    void setLineMode(int lineCount = 2, bool horizontalMode = false, bool verticalMode = false);

    // 设置控件宽高（显式设置后控件居中在父对象中心+偏移）
    void setFrameSize(int width, int height);
    void setFrameSize(const QSize& size);

    void setLineColor(const QColor& color);
    void setSelectedLine(int index);

    void startLineHighlight(int totalSeconds, bool startImmediately = true);
    void stopLineHighlight();

    // 重新计算中心位置（父对象中心 + 偏移）
    void centerAtLabelCenter();

    int selectedLine() const { return m_selectedLineIndex; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    double distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b) const;
    void drawArrow(QPainter& painter, const QPointF& from, const QPointF& to) const;
    void getLineEndpoints(int index, QPointF& a, QPointF& b) const;
    void updateGeometryByCenter(); // 根据中心点更新控件位置和大小

    QLabel* m_targetLabel = nullptr;
    QPointF m_center;              // 控件中心在父对象坐标系中的位置
    double m_xOffset = 0.0;
    double m_yOffset = 0.0;
    bool m_frameSizeExplicit = false; // 是否显式设置了frameSize

    QPen m_pen;
    QTimer* m_highlightTimer;

    int m_lineCount = 2;
    bool m_horizontalMode = false;
    bool m_verticalMode = false;
    qreal  m_distributionWidth = 0;   // 原始宽度（横线长度/竖线长度）
    qreal  m_distributionHeight = 0;  // 原始高度（横线/竖线分布范围）

    int m_hoverLineIndex = -1;
    int m_selectedLineIndex = 0;
    int m_currentHighlightLine = -1;
    int m_highlightTotalSec = 0;
    int m_singleLineMs = 0;

    int totalLineCount() const {
        return m_lineCount * (m_verticalMode ? 2 : 1);
    }

signals:
    void signalLineSelected(int lineIndex);
};

#endif // RASTERWIDGET_H