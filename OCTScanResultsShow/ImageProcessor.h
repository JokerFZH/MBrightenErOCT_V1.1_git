#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QImage>
#include <QString>
#include "../DBControl/ExamItemManager.h"
#include "../ImageProcess/LayerSegInference.h"
#include "../ImageProcess/LayerHandle.h"

/**
 * @brief 比例尺放置位置
 */
enum class ScaleBarPosition {
    BottomLeft,   // 左下角
    BottomRight,  // 右下角
    TopLeft,      // 左上角
    TopRight      // 右上角
};

class ImageProcessor
{
public:
    ImageProcessor() = delete; // 只提供静态方法

    /**
     * @brief 在原图上绘制比例尺并覆盖保存
     * @param imagePath           图像文件绝对路径（png）
     * @param item                检查项信息，用于计算水平像素当量
     * @param verticalScaleRatio  垂直缩放比，默认1.0
     * @param horizontalScaleRatio 水平缩放比，默认1.0
     * @param directionAngle      方向角（度），-1表示不绘制方向指示器
     * @param position            比例尺放置位置，默认左下角
     * @return 成功返回 true，失败返回 false
     */
    static bool drawScaleBarAndReplace(const QString& imagePath,
        const ExamItem* item,
		const QString& path,
		double UnitLength,
        double verticalScaleRatio = 1.0,
        double horizontalScaleRatio = 1.0,
        double directionAngle = -1.0,
        ScaleBarPosition position = ScaleBarPosition::BottomLeft);

    /**
     * @brief 先缩放至目标尺寸，再绘制比例尺（文字清晰不糊）
     * @param imagePath       图像文件绝对路径
     * @param item            检查项信息
     * @param targetWidth     目标宽
     * @param targetHeight    目标高
     * @param directionAngle  方向角（度），-1表示不绘制
     * @param position        比例尺放置位置
     * @return 成功返回 true
     */
    static bool drawScaleBarAndReplaceScaled(const QString& imagePath,
		const ExamItem* item,
        double UnitLength,
        int targetWidth,
        int targetHeight,
        double directionAngle = -1.0,
        ScaleBarPosition position = ScaleBarPosition::BottomLeft);

    /**
     * @brief 在 enface 图像上绘制方向角箭头（不添加文字）
     * @param enfaceImagePath enface 图像绝对路径
     * @param saveDirPath     保存目录绝对路径（该目录下生成与原图同名的png文件）
     * @param angleDeg        方向角（度），0°→右，顺时针
     * @param offsetX         起点相对图像中心的水平偏移（像素）
     * @param offsetY         起点相对图像中心的垂直偏移（像素）
     * @param drawLine        是否画线
     * @param useImageWidth   是否使用宽度       
     * @param fixedLength     实际长度
     * @return 成功返回 true
     */
    static bool drawEnfaceDirectionIndicator(const QString& enfaceImagePath,
        const QString& saveDirPath,
        double angleDeg,
        double offsetX = 0,
        double offsetY = 0,
        bool drawLine = true,
        bool useImageWidth = true,
        double fixedLength = 0.0);

	// 绘制分层线
	static bool drawLayerLinesOnOriginalImage(const QString& pngPath,
		const QString& savePath,
		int imageIndex,
		int firstLayerIdx,
		int secondLayerIdx,
        int offsetY);

    // 绘制导航线
    static bool drawNavigationLine(const QString& pngPath, const QString& savePath, double xOffset,
        const QString& enfacePath = QString(), const QString& enfaceSavePath = QString(),
        bool isY = false);

	// 保存文件
	static bool saveFileToPath(const QImage& mImage, const QString& saveFilePath);
    /**
     * @brief 在图片上绘制栅格线（横线/竖线）
     * @param srcPath         源图片路径
     * @param dstPath         保存路径
     * @param frameWidth      横线长度（同时也是竖线长度
     * @param frameHeight     线分布范围（横线竖直分布范围 = 竖线水平分布范围）
     * @param lineCount       单方向线数量
     * @param horizontalMode  是否画横线
     * @param verticalMode    是否画竖线
     * @param highlightIndex  高亮线索引（-1表示不高亮），横线0~lineCount-1，竖线lineCount~2*lineCount-1
     * @param xOffset         X方向整体偏移
     * @param yOffset         Y方向整体偏移
     * @return                是否保存成功
     */
    static bool drawRasterLinesOnImage(const QString& srcPath,
        const QString& dstPath,
        int frameWidth,
        int frameHeight,
        int lineCount,
        bool horizontalMode,
        bool verticalMode,
        int highlightIndex,
        int xOffset,
        int yOffset);
    /**
     * @brief 在图片上绘制辐射线（类似 Radiation 控件效果）
     * @param srcPath         源图片路径
     * @param dstPath         保存路径
     * @param radius          辐射圆半径（像素）
     * @param lineCount       辐射线数量
     * @param highlightIndex  高亮线索引（-1表示不高亮），0~lineCount-1
     * @param xOffset         圆心相对图片中心的水平偏移
     * @param yOffset         圆心相对图片中心的垂直偏移
     * @return                是否保存成功
     */
    static bool drawRadiationLinesOnImage(const QString& srcPath,
        const QString& dstPath,
        double radius,
        int lineCount,
        int highlightIndex,
        int xOffset,
        int yOffset);
private:
    // ---------- 固定常量 ----------
    static constexpr double SCALE_LENGTH_UM = 200.0;         // 比例尺物理长度 (μm)
    static constexpr int    LINE_WIDTH = 2;                  // 线宽
    static constexpr int    TEXT_OFFSET = 20;                // 比例尺文字距水平线的垂直距离
    static constexpr int    MARGIN = 10;                     // 距图像边缘的最小距离
    static constexpr int    FONT_SIZE = 40;                  // 比例尺文字字号（像素）
    static const QColor     COLOR;                           // 比例尺线条与文字颜色（白色）
	static const QColor     ARROW_COLOR;                     // 方向角箭头颜色（绿色）
	static const QColor     LINESTATUS_COLOR;                     // 方向角箭头颜色（绿色）

    // 核心绘制（图像已就绪，缩放比用于计算比例尺长度）
    static void drawScaleOnImage(QImage& image,
        double hScale, double vScale,
        const ExamItem* item,
		ScaleBarPosition position,
        double UnitLength,
        double directionAngle = - 1.0);

    /**
     * @brief 绘制方向角指示器（固定在右下角，高度为比例尺垂直段长度）
     * @param painter         已初始化的 QPainter（指向图像）
     * @param angleDeg        方向角（度）
     * @param imgWidth        图像宽度
     * @param imgHeight       图像高度
     * @param indicatorHeight 方向指示器所占高度（像素，与比例尺垂直长度一致）
     *
     * 布局策略：
     * - 右边界留 MARGIN，先确定 "T(angle°)" 文字的右边界位置
     * - 箭头终点紧贴文字左侧，起点按角度反向延伸，形成从 "N" 侧指向 "T" 侧的箭头
     * - "N" 文字放置于箭头起点左侧
     * - 对 0° 角，起点与终点的 y 坐标相同，实现 N、箭头、T 在同一水平线
     * - 文字颜色使用白色（COLOR），箭头使用绿色（ARROW_COLOR）
     */
    static void drawDirectionIndicator(QPainter& painter,
        double angleDeg,
        int imgWidth,
        int imgHeight,
        int indicatorHeight);

    // 计算水平方向像素当量（μm/px）
    static double horizontalPixelSpacingUm(const ExamItem* item);
    /**
     * @brief 在线段终点绘制箭头（沿线段方向）
     * @param painter  QPainter
     * @param from     线段起点
     * @param to       线段终点（箭头指向此端）
     */
    static void drawArrowOnImage(QPainter& painter, const QPointF& from, const QPointF& to, qreal scaleFactor = 1.0);

};

#endif // IMAGEPROCESSOR_H