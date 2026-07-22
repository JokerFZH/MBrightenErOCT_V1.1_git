#include "ImageProcessor.h"
#include <QPainter>
#include <QFontMetrics>
#include <QImageReader>
#include <QtMath>
#include <QPainterPath>
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <QDomDocument>
#include "../QtCommon/XmlCfgRecord.h"
#include "../Common/Pubh/CfgPara.h"

const QColor ImageProcessor::COLOR = Qt::white;
const QColor ImageProcessor::ARROW_COLOR = Qt::green;   // 方向角固定绿色
const QColor ImageProcessor::LINESTATUS_COLOR = QColor(252, 91, 21);   // 方向角固定主题色

// ===================== 水平像素当量计算 =====================
double ImageProcessor::horizontalPixelSpacingUm(const ExamItem* item)
{
	if (item) {
		if (item->num_ascan == 0) {
			qWarning() << "ImageProcessor: num_ascan 为 0，无法计算水平像素当量";
			return -1.0;
		}
		return (item->length_a / item->num_ascan) * 1000.0;
	}
	return -1.0;
	
}

bool ImageProcessor::saveFileToPath(const QImage& mImage, const QString& saveFilePath)
{
	//确保目标目录存在（自动创建多层目录）
	QFileInfo destInfo(saveFilePath);
	QDir dir = destInfo.absoluteDir();
	if (!dir.exists())
	{
		if (!dir.mkpath("."))
		{
			qWarning() << "无法创建目标目录：" << dir.absolutePath();
			return false;
		}
	}

	// 3. 如果目标文件已存在，先删除（QFile::copy 要求目标不存在）
	if (QFile::exists(saveFilePath))
	{
		if (!QFile::remove(saveFilePath))
		{
			qWarning() << "无法删除已存在的目标文件：" << saveFilePath;
			return false;
		}
	}
	return mImage.save(saveFilePath, "PNG");
}

// ===================== 绘制方向角指示器（新布局） =====================
void ImageProcessor::drawDirectionIndicator(QPainter& painter,
	double angleDeg,
	int imgWidth,
	int imgHeight,
	int indicatorHeight)
{
	if (indicatorHeight <= 0) return;

	const int rightEdge = imgWidth - TEXT_OFFSET;     // XMax - 20
	const int baseY = imgHeight - TEXT_OFFSET;    // YMax - 20 （底部基线）
	const int topY = baseY - indicatorHeight;    // 指示器垂直范围顶端

	// ---------- 正方形尺寸 ----------
	const int squareSize = indicatorHeight / 2;       // 高度的一半
	const double half = squareSize / 2.0;

	// ---------- 字体与字号 ----------
	const int fontSize = qMax(10, squareSize);
	QFont font = painter.font();
	font.setPixelSize(fontSize);
	painter.setFont(font);
	QFontMetrics fm(font);

	// ---------- 文字内容 ----------
	QString textLeft, textRight;
	if (angleDeg < 180.0) {
		textLeft = QString::fromUtf8("方向角:N");
		textRight = QString("T(%1°)").arg(angleDeg, 0, 'f', 2);
	}
	else {
		textLeft = QString::fromUtf8("方向角:T");
		textRight = QString("N(%1°)").arg(angleDeg - 180, 0, 'f', 2);
	}
	const int textNW = fm.horizontalAdvance(textLeft);
	const int textTW = fm.horizontalAdvance(textRight);

	// ---------- 布局间距 ----------
	const int gap = 4;
	const int totalWidth = textTW + gap + squareSize + gap + textNW;
	const int leftEdge = rightEdge - totalWidth;

	// ---------- 计算各元素水平位置 ----------
	int x = rightEdge;
	int tX = x - textTW;
	x = tX - gap;
	int squareX = x - squareSize;
	x = squareX - gap;
	int nX = x - textNW;

	// ---------- 垂直布局区域 ----------
	QRectF stripRectN(nX, topY, textNW, indicatorHeight);
	QRectF stripRectT(tX, topY, textTW, indicatorHeight);
	QRectF squareRect(squareX, topY + (indicatorHeight - squareSize) / 2, squareSize, squareSize);

	// ---------- 绘制文字和正方形边框 ----------
	painter.save();
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setPen(COLOR);
	painter.drawText(stripRectN, Qt::AlignVCenter, textLeft);
	painter.drawText(stripRectT, Qt::AlignVCenter, textRight);

	painter.setPen(QPen(ARROW_COLOR, LINE_WIDTH));
	painter.setBrush(Qt::NoBrush);
	painter.drawRect(squareRect);

	// ---------- 正方形内绘制箭头（中心旋转法）----------
	const double rad = qDegreesToRadians(angleDeg);
	const QPointF center = squareRect.center();
	const double halfLen = squareSize / 2.0;   // 半边长，箭头杆总长 = squareSize

	// 平移至正方形中心，顺时针旋转角度
	painter.save();
	painter.translate(center);
	painter.rotate(angleDeg);                  // Qt 顺时针旋转（0°→右，90°→下）

	// 绘制箭头杆（从 -halfLen 到 +halfLen，水平穿过中心）
	QPen arrowPen(ARROW_COLOR, LINE_WIDTH);
	painter.setPen(arrowPen);
	painter.setBrush(ARROW_COLOR);
	painter.drawLine(QPointF(-halfLen, 0), QPointF(halfLen, 0));

	// 箭头头部（固定在 +halfLen 端，指向 +X）
	const double headSize = halfLen * 0.4;
	const QPointF tip(halfLen, 0);
	const QPointF p1(tip.x() - headSize, tip.y() - headSize * 0.5);
	const QPointF p2(tip.x() - headSize, tip.y() + headSize * 0.5);

	QPainterPath arrowHead;
	arrowHead.moveTo(tip);
	arrowHead.lineTo(p1);
	arrowHead.lineTo(p2);
	arrowHead.closeSubpath();
	painter.drawPath(arrowHead);

	painter.restore();  // 恢复旋转和平移
}

// ===================== 核心比例尺绘制（保持原有逻辑） =====================
void ImageProcessor::drawScaleOnImage(QImage& image,
	double hScale, double vScale,
	const ExamItem* item,
	ScaleBarPosition position,
	double UnitLength,
	double directionAngle)
{
	if (image.isNull()) return;

	if (image.format() != QImage::Format_ARGB32_Premultiplied &&
		image.format() != QImage::Format_RGBA8888) {
		image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}

	const int imgW = image.width();
	const int imgH = image.height();

	double horizSpacingUm = horizontalPixelSpacingUm(item);
	if (horizSpacingUm <= 0) return;

	double verticalBasePx = SCALE_LENGTH_UM / UnitLength;
	double horizontalBasePx = SCALE_LENGTH_UM / horizSpacingUm;

	double verticalLengthPx = verticalBasePx * vScale;
	double horizontalLengthPx = horizontalBasePx * hScale;

	int startX, startY;
	switch (position) {
	case ScaleBarPosition::BottomLeft:  startX = MARGIN; startY = imgH - MARGIN; break;
	case ScaleBarPosition::BottomRight: startX = imgW - MARGIN; startY = imgH - MARGIN; break;
	case ScaleBarPosition::TopLeft:     startX = MARGIN; startY = MARGIN; break;
	case ScaleBarPosition::TopRight:    startX = imgW - MARGIN; startY = MARGIN; break;
	}

	int actualH, actualV, horEndX, vertEndY;
	if (position == ScaleBarPosition::BottomLeft || position == ScaleBarPosition::TopLeft) {
		actualH = qMin((int)horizontalLengthPx, imgW - startX - MARGIN);
		horEndX = startX + actualH;
	}
	else {
		actualH = qMin((int)horizontalLengthPx, startX - MARGIN);
		horEndX = startX - actualH;
	}

	if (position == ScaleBarPosition::BottomLeft || position == ScaleBarPosition::BottomRight) {
		actualV = qMin((int)verticalLengthPx, startY - MARGIN);
		vertEndY = startY - actualV;
	}
	else {
		actualV = qMin((int)verticalLengthPx, imgH - startY - MARGIN);
		vertEndY = startY + actualV;
	}

	if (actualH <= 0) { actualH = 1; horEndX = (position == ScaleBarPosition::BottomLeft || position == ScaleBarPosition::TopLeft) ? startX + 1 : startX - 1; }
	if (actualV <= 0) { actualV = 1; vertEndY = (position == ScaleBarPosition::BottomLeft || position == ScaleBarPosition::BottomRight) ? startY - 1 : startY + 1; }

	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, true);
	QPen pen(COLOR, LINE_WIDTH);
	painter.setPen(pen);

	painter.drawLine(startX, startY, startX, vertEndY);
	painter.drawLine(startX, startY, horEndX, startY);

	QFont font = painter.font();
	font.setPixelSize(FONT_SIZE);
	painter.setFont(font);
	painter.setPen(COLOR);

	QFontMetrics fm(font);
	QString text = QString::number(SCALE_LENGTH_UM, 'f', 0) + "μm";
	int midX = (startX + horEndX) / 2;
	int textX = midX;
	int textY;
	if (position == ScaleBarPosition::BottomLeft || position == ScaleBarPosition::BottomRight) {
		textY = startY - TEXT_OFFSET;
	}
	else {
		textY = startY + TEXT_OFFSET;
	}
	painter.drawText(textX, textY, text);

	// 绘制方向角（如果角度有效）
	if (directionAngle >= 0.0) {
		drawDirectionIndicator(painter, directionAngle, imgW, imgH, actualV);
	}

	painter.end();
}

// ===================== 主处理函数 =====================
bool ImageProcessor::drawScaleBarAndReplace(const QString& imagePath,
	const ExamItem* item,
	const QString& path,
	double UnitLength,
	double verticalScaleRatio,
	double horizontalScaleRatio,
	double directionAngle,
	ScaleBarPosition position)
{
	QImageReader reader(imagePath);
	reader.setAutoTransform(true);
	QImage image = reader.read();
	if (image.isNull()) {
		qWarning() << "ImageProcessor: 无法加载图像" << imagePath;
		return false;
	}

	drawScaleOnImage(image, horizontalScaleRatio, verticalScaleRatio,
		item, position, UnitLength, directionAngle);
	return saveFileToPath(image, path);
}

bool ImageProcessor::drawScaleBarAndReplaceScaled(const QString& imagePath,
	const ExamItem* item,
	double UnitLength,
	int targetWidth,
	int targetHeight,
	double directionAngle,
	ScaleBarPosition position)
{
	QImageReader reader(imagePath);
	reader.setAutoTransform(true);
	QImage sourceImage = reader.read();
	if (sourceImage.isNull()) {
		qWarning() << "ImageProcessor: 无法加载图像" << imagePath;
		return false;
	}

	int origW = sourceImage.width();
	int origH = sourceImage.height();

	double hScale = 1.0, vScale = 1.0;
	QImage image;

	if (targetWidth > 0 && targetHeight > 0) {
		//// ========== 判断：高分辨率纵向长图（origH >= 1536）保持比例 ==========
		//if (origH >= 1536)
		//{
		//	// 保持原始比例，居中绘制到固定尺寸画布
		//	QImage canvas(targetWidth, targetHeight, QImage::Format_ARGB32_Premultiplied);
		//	canvas.fill(Qt::black);

		//	// 计算保持比例的缩放尺寸
		//	double scaleW = static_cast<double>(targetWidth) / origW;
		//	double scaleH = static_cast<double>(targetHeight) / origH;
		//	double uniformScale = qMin(scaleW, scaleH);

		//	int scaledW = qRound(origW * uniformScale);
		//	int scaledH = qRound(origH * uniformScale);
		//	scaledW = qMax(1, scaledW);
		//	scaledH = qMax(1, scaledH);

		//	// 缩放原图（保持比例）
		//	QImage scaledImage = sourceImage.scaled(scaledW, scaledH,
		//		Qt::KeepAspectRatio,
		//		Qt::SmoothTransformation);

		//	if (scaledImage.isNull()) {
		//		qWarning() << "ImageProcessor: 缩放图像失败";
		//		return false;
		//	}

		//	// 居中偏移
		//	int offsetX = (targetWidth - scaledW) / 2;
		//	int offsetY = (targetHeight - scaledH) / 2;

		//	// 绘制到画布
		//	QPainter canvasPainter(&canvas);
		//	canvasPainter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		//	canvasPainter.drawImage(offsetX, offsetY, scaledImage);
		//	canvasPainter.end();

		//	image = canvas;

		//	// 实际缩放比例
		//	hScale = static_cast<double>(scaledW) / origW;
		//	vScale = static_cast<double>(scaledH) / origH;

		//	qDebug() << "[drawScaleBar] High-res image (H>=1536): Original" << origW << "x" << origH
		//		<< "-> Scaled" << scaledW << "x" << scaledH
		//		<< "-> Canvas" << targetWidth << "x" << targetHeight
		//		<< "-> Offset" << offsetX << "," << offsetY;
		//}
		//else
		//{
		//	// ========== 使用原有逻辑（强制缩放） ==========
		//	hScale = static_cast<double>(targetWidth) / origW;
		//	vScale = static_cast<double>(targetHeight) / origH;
		//	image = sourceImage.scaled(targetWidth, targetHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

		//	if (image.isNull()) {
		//		qWarning() << "ImageProcessor: 缩放图像失败";
		//		return false;
		//	}

		//	qDebug() << "[drawScaleBar] Normal image: Original" << origW << "x" << origH
		//		<< "-> Force scaled" << targetWidth << "x" << targetHeight;
		//}

		hScale = static_cast<double>(targetWidth) / origW;
		vScale = static_cast<double>(targetHeight) / origH;
		image = sourceImage.scaled(targetWidth, targetHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

		if (image.isNull()) {
			qWarning() << "ImageProcessor: 缩放图像失败";
			return false;
		}

		qDebug() << "[drawScaleBar] Normal image: Original" << origW << "x" << origH
			<< "-> Force scaled" << targetWidth << "x" << targetHeight;

	}
	else {
		qWarning() << "ImageProcessor: 目标尺寸无效，将按原图尺寸处理（不缩放）";
		image = sourceImage;
	}

	drawScaleOnImage(image, hScale, vScale, item, position, UnitLength, directionAngle);

	if (!image.save(imagePath, "PNG")) {
		qWarning() << "ImageProcessor: 保存失败" << imagePath;
		return false;
	}
	return true;
}

// ===================== Enface 方向角绘制（修复保存路径） =====================
bool ImageProcessor::drawEnfaceDirectionIndicator(const QString& enfaceImagePath,
	const QString& saveDirPath,
	double angleDeg,
	double offsetX /*= 0*/,
	double offsetY /*= 0*/,
	bool drawLine /*= true*/,
	bool useImageWidth /*= true*/,
	double fixedLength /*= 0.0*/)
{
	// 1. 加载图像
	QImage image(enfaceImagePath);
	if (image.isNull()) {
		qWarning() << "drawEnfaceDirectionIndicator: 无法加载图像" << enfaceImagePath;
		return false;
	}

	// 2. 统一为带透明通道的格式
	if (image.format() != QImage::Format_ARGB32_Premultiplied &&
		image.format() != QImage::Format_RGBA8888) {
		image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}

	// 如果不需要画线，直接保存原图
	if (!drawLine)
	{
		// 确保目录存在
		QFileInfo fi(saveDirPath);
		QDir dir = fi.absoluteDir();
		if (!dir.exists())
		{
			if (!dir.mkpath("."))
			{
				qWarning() << "Cannot create directory:" << dir.absolutePath();
				return false;
			}
		}

		// 保存为 PNG
		if (!image.save(saveDirPath, "PNG")) {
			qWarning() << "drawEnfaceDirectionIndicator: 保存失败" << saveDirPath;
			return false;
		}
		return true;
	}

	const int imgW = image.width();
	const int imgH = image.height();

	// 3. 箭头中心点 = 图像中心 + 偏移量
	const double  centerX = imgW / 2.0 + offsetX;
	const double  centerY = imgH / 2.0 + offsetY;

	// 4. 计算 safeHalfLen
	const double rad = qDegreesToRadians(angleDeg);
	const double cosA = cos(rad);
	const double sinA = sin(rad);

	double safeHalfLen = 0.0;

	if (useImageWidth)
	{
		// 默认：利用图像宽度减去两侧 MARGIN 计算最大半长
		double maxHalfLen = std::numeric_limits<double>::max();

		if (cosA > 1e-9) {                    // 向右
			double toRight = (imgW - MARGIN - centerX) / cosA;
			if (toRight > 0) maxHalfLen = qMin(maxHalfLen, toRight);
		}
		if (cosA < -1e-9) {                   // 向左
			double toLeft = (MARGIN - centerX) / cosA;
			if (toLeft > 0) maxHalfLen = qMin(maxHalfLen, toLeft);
		}
		if (sinA > 1e-9) {                    // 向下（Y增加）
			double toBottom = (imgH - MARGIN - centerY) / sinA;
			if (toBottom > 0) maxHalfLen = qMin(maxHalfLen, toBottom);
		}
		if (sinA < -1e-9) {                   // 向上（Y减小）
			double toTop = (MARGIN - centerY) / sinA;
			if (toTop > 0) maxHalfLen = qMin(maxHalfLen, toTop);
		}

		// 略微内缩，避免贴边
		safeHalfLen = maxHalfLen * 0.95;
	}
	else
	{
		// 使用固定长度，中心在图片中心，不限制范围
		safeHalfLen = fixedLength / 2.0 * static_cast<qreal>(CfgPara::GetInstance()->qlabel_Length) / CfgPara::GetInstance()->basemap_Lenth * imgH / 261;
	}

	// 起点和终点（从中心向两端各延伸 safeHalfLen）
	double  startX = centerX - static_cast<double>(safeHalfLen * cosA);
	double  startY = centerY - static_cast<double>(safeHalfLen * sinA);
	double  endX = centerX + static_cast<double>(safeHalfLen * cosA);
	double  endY = centerY + static_cast<double>(safeHalfLen * sinA);

	// 5. 绘制箭头
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, true);

	// 绿色线条（复用 ARROW_COLOR）
	QPen pen(ARROW_COLOR, 2);
	painter.setPen(pen);
	painter.drawLine(QPointF(startX, startY), QPointF(endX, endY));

	// 使用 drawArrowOnImage 绘制箭头头部
	drawArrowOnImage(painter, QPointF(startX, startY), QPointF(endX, endY));

	painter.end();

	// 确保目录存在
	QFileInfo fi(saveDirPath);
	QDir dir = fi.absoluteDir();
	if (!dir.exists())
	{
		if (!dir.mkpath("."))
		{
			qWarning() << "Cannot create directory:" << dir.absolutePath();
			return false;
		}
	}

	// 7. 保存为 PNG
	if (!image.save(saveDirPath, "PNG")) {
		qWarning() << "drawEnfaceDirectionIndicator: 保存失败" << saveDirPath;
		return false;
	}
	return true;
}


bool ImageProcessor::drawLayerLinesOnOriginalImage(const QString& pngPath, const QString& savePath, int imageIndex, int firstLayerIdx, int secondLayerIdx, int offsetY)
{
	//QString layerSegPath = QFileInfo(pngPath + "../LayerSeg/layerseg.bin").fileName();
	QFileInfo fi(pngPath);
	QFileInfo parentFi(fi.absolutePath());
	QString layerSegPath = parentFi.absolutePath() + "/LayerSeg/layerseg.bin";
	if (!QFile::exists(layerSegPath)) {
		qWarning() << "LayerSeg file not found:" << layerSegPath;
		return false;
	}
	std::vector<std::vector<std::vector<int>>> layerData = LayerHandle::GetLayerSegData(layerSegPath.toStdString());
	// 1. 加载 TIFF 图像
	QImage image(pngPath);
	if (image.isNull())
		return false;

	// 3. 检查分层数据有效性
	if (imageIndex < 0 || imageIndex >= static_cast<int>(layerData.size()))
	{
		qWarning() << "分层数据索引越界:" << imageIndex;
		return false;
	}
	const auto& imageLayers = layerData[imageIndex];
	if (imageLayers.size() < 6)
	{
		qWarning() << "分层数据不足6层";
		return false;
	}

	QDomDocument doc;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
	auto color1 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet1");
	auto color2 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet2");
	auto color3 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet3");
	auto color4 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet4");
	auto color5 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet5");
	auto color6 = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, "LayerSet6");
	//从配置文件获取颜色
	QList<QColor> lineColor;
	auto list1 = QString::fromStdString(color1).split(".");
	QColor layercolor1(list1[0].toInt(), list1[1].toInt(), list1[2].toInt());
	lineColor.push_back(layercolor1);

	auto list2 = QString::fromStdString(color2).split(".");
	QColor layercolor2(list2[0].toInt(), list2[1].toInt(), list2[2].toInt());
	lineColor.push_back(layercolor2);

	auto list3 = QString::fromStdString(color3).split(".");
	QColor layercolor3(list3[0].toInt(), list3[1].toInt(), list3[2].toInt());
	lineColor.push_back(layercolor3);

	auto list4 = QString::fromStdString(color4).split(".");
	QColor layercolor4(list4[0].toInt(), list4[1].toInt(), list4[2].toInt());
	lineColor.push_back(layercolor4);

	auto list5 = QString::fromStdString(color5).split(".");
	QColor layercolor5(list5[0].toInt(), list5[1].toInt(), list5[2].toInt());
	lineColor.push_back(layercolor5);

	auto list6 = QString::fromStdString(color6).split(".");
	QColor layercolor6(list6[0].toInt(), list6[1].toInt(), list6[2].toInt());
	lineColor.push_back(layercolor6);

	// 5. 绘制分层线
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, true);

	// 确定要绘制的层索引列表（去重）
	QList<int> layersToDraw;
	layersToDraw << firstLayerIdx;
	if (secondLayerIdx != firstLayerIdx)
		layersToDraw << secondLayerIdx;

	for (int layerIdx : layersToDraw)
	{
		if (layerIdx < 0 || layerIdx >= static_cast<int>(imageLayers.size()))
			continue;

		const auto& line = imageLayers[layerIdx];
		if (line.empty())
			continue;

		QPainterPath path;
		path.moveTo(0, line[0]);
		for (size_t j = 1; j < line.size(); ++j) {
			path.lineTo(static_cast<qreal>(j), line[j] - offsetY);
		}
		QPen pen(lineColor[layerIdx]);
		pen.setWidth(2);
		pen.setCosmetic(true);   // 保证线宽不随视图缩放
		painter.setPen(pen);
		painter.drawPath(path);
	}

	painter.end();

	return saveFileToPath(image, savePath);
}

bool ImageProcessor::drawNavigationLine(const QString& pngPath, const QString& savePath, double xOffset,
	const QString& enfacePath /*= QString()*/, const QString& enfaceSavePath /*= QString()*/,
	bool isY /*= false*/)
{
	// ========== 1. 在 B-Scan 上绘制导航线 ==========
	QImage image(pngPath);
	if (image.isNull())
	{
		qWarning() << "无法加载 B-Scan 图像:" << pngPath;
		return false;
	}

	if (image.format() != QImage::Format_ARGB32 &&
		image.format() != QImage::Format_RGB32)
	{
		image = image.convertToFormat(QImage::Format_ARGB32);
	}

	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, false);
	QPen pen(LINESTATUS_COLOR, 2);
	painter.setPen(pen);
	painter.drawLine(QPointF(xOffset, 0), QPointF(xOffset, image.height() - 1));
	painter.end();

	if (!saveFileToPath(image, savePath))
	{
		qWarning() << "保存 B-Scan 导航线图像失败:" << savePath;
		return false;
	}

	// ========== 2. 在 Enface 上绘制导航线（如果提供了路径） ==========
	if (!enfacePath.isEmpty() && !enfaceSavePath.isEmpty())
	{
		QImage enfaceImage(enfacePath);
		if (enfaceImage.isNull())
		{
			qWarning() << "无法加载 Enface 图像:" << enfacePath;
			return false;
		}

		if (enfaceImage.format() != QImage::Format_ARGB32 &&
			enfaceImage.format() != QImage::Format_RGB32)
		{
			enfaceImage = enfaceImage.convertToFormat(QImage::Format_ARGB32);
		}

		QPainter enfacePainter(&enfaceImage);
		enfacePainter.setRenderHint(QPainter::Antialiasing, false);
		QPen enfacePen(LINESTATUS_COLOR, 2);
		enfacePainter.setPen(enfacePen);

		if (isY)
		{
			// Y方向：横线，使用高度比例计算
			qreal scaleRatio = static_cast<qreal>(enfaceImage.height()) / 1024.0;
			qreal enfaceYOffset = xOffset * scaleRatio;
			enfaceYOffset = qBound<qreal>(0.0, enfaceYOffset, enfaceImage.height() - 1);
			enfacePainter.drawLine(QPointF(0, enfaceYOffset),
				QPointF(enfaceImage.width() - 1, enfaceYOffset));
		}
		else
		{
			// X方向：竖线，使用宽度比例计算
			qreal scaleRatio = static_cast<qreal>(enfaceImage.width()) / 1024.0;
			qreal enfaceXOffset = xOffset * scaleRatio;
			enfaceXOffset = qBound<qreal>(0.0, enfaceXOffset, enfaceImage.width() - 1);
			enfacePainter.drawLine(QPointF(enfaceXOffset, 0),
				QPointF(enfaceXOffset, enfaceImage.height() - 1));
		}

		enfacePainter.end();

		if (!saveFileToPath(enfaceImage, enfaceSavePath))
		{
			qWarning() << "保存 Enface 导航线图像失败:" << enfaceSavePath;
			return false;
		}
	}

	return true;
}

bool ImageProcessor::drawRasterLinesOnImage(const QString& srcPath,
	const QString& dstPath,
	int frameWidth,
	int frameHeight,
	int lineCount,
	bool horizontalMode,
	bool verticalMode,
	int highlightIndex,
	int xOffset,
	int yOffset)
{
	// 1. 加载源图片
	QImage image(srcPath);
	if (image.isNull()) {
		qWarning() << "drawRasterLinesOnImage: 无法加载图像" << srcPath;
		return false;
	}

	// 统一为 ARGB32 格式
	if (image.format() != QImage::Format_ARGB32 &&
		image.format() != QImage::Format_ARGB32_Premultiplied) {
		image = image.convertToFormat(QImage::Format_ARGB32);
	}

	int imgW = image.width();
	int imgH = image.height();
	if (imgW <= 0 || imgH <= 0) {
		qWarning() << "drawRasterLinesOnImage: 图片尺寸无效";
		return false;
	}

	// 使用 qreal 计算，避免中间截断
	qreal scaleW = static_cast<qreal>(CfgPara::GetInstance()->qlabel_Width)
		/ CfgPara::GetInstance()->basemap_Width
		* imgW / 261.0;
	qreal scaleH = static_cast<qreal>(CfgPara::GetInstance()->qlabel_Length)
		/ CfgPara::GetInstance()->basemap_Lenth
		* imgH / 261.0;

	qreal fW = frameWidth * scaleW;
	qreal fH = frameHeight * scaleH;

	// 参数校验
	if (lineCount < 1) {
		qWarning() << "drawRasterLinesOnImage: lineCount 必须 >= 1";
		return false;
	}
	if (!horizontalMode && !verticalMode) {
		qWarning() << "drawRasterLinesOnImage: horizontalMode 和 verticalMode 不能同时为 false";
		return false;
	}

	// 2. 计算总线数
	int totalLines = lineCount * (verticalMode ? 2 : 1);
	if (highlightIndex >= totalLines) {
		qWarning() << "drawRasterLinesOnImage: highlightIndex 越界，已重置为-1";
		highlightIndex = -1;
	}

	// 3. 创建 QPainter
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, true);

	// 线宽缩放因子：保证在 400 图上画的线，缩放到 218 后视觉和 RasterWidget 一致
	qreal scaleFactor = static_cast<qreal>(imgW) / 218.0;
	qreal lineWidth = qMax(1.0, 2.0 * scaleFactor);

	// 高亮画笔：黄色
	QPen highlightPen(QColor(255, 200, 0, 255), lineWidth);
	painter.setPen(highlightPen);

	// 如果 <=0，使用图片尺寸
	qreal distW = (fW > 0) ? fW : imgW;
	qreal distH = (fH > 0) ? fH : imgH;

	// 4. 绘制横线（只画高亮的那条）
	if (horizontalMode) {
		// 使用 qreal 计算偏移，最后 qRound
		qreal xOffsetLocal = (imgW - distW) / 2.0 + xOffset;
		qreal yOffsetLocal = (imgH - distH) / 2.0 + yOffset;

		qreal drawH = qMax<qreal>(0, distH);

		for (int i = 0; i < lineCount; ++i) {
			if (i != highlightIndex) {
				continue;
			}

			painter.setPen(highlightPen);

			qreal y;
			if (lineCount >= 2 && drawH > 0) {
				qreal step = drawH / (lineCount - 1);
				y = yOffsetLocal + step * i;  
			}
			else {
				y = imgH / 2.0 + yOffset;
			}

			// 限制范围，但保持 qreal 精度
			y = qBound<qreal>(0, y, imgH - 1);
			qreal x1 = xOffsetLocal;
			qreal x2 = xOffsetLocal + distW;  
			x1 = qBound<qreal>(0, x1, imgW - 1);
			x2 = qBound<qreal>(0, x2, imgW - 1);

			// 用 QPointF 绘制，保持精度
			painter.drawLine(QPointF(x1, y), QPointF(x2, y));

			// 绘制向右箭头（按比例放大）
			if (x2 > x1) {
				QBrush oldBrush = painter.brush();
				painter.setBrush(painter.pen().color());
				drawArrowOnImage(painter, QPointF(x1, y), QPointF(x2, y), scaleFactor);
				painter.setBrush(oldBrush);
			}
		}
	}

	// 5. 绘制竖线（只画高亮的那条）
	if (verticalMode) {
		qreal xOffsetLocal = (imgW - distH) / 2.0 + xOffset;
		qreal yOffsetLocal = (imgH - distW) / 2.0 + yOffset;

		qreal drawH = qMax<qreal>(0, distH);

		for (int i = 0; i < lineCount; ++i) {
			int vIndex = i + lineCount;
			if (vIndex != highlightIndex) {
				continue;
			}

			painter.setPen(highlightPen);

			qreal x;
			if (lineCount >= 2 && drawH > 0) {
				qreal step = drawH / (lineCount - 1);
				x = xOffsetLocal + step * i;
			}
			else {
				x = imgW / 2.0 + xOffset;
			}

			x = qBound<qreal>(0, x, imgW - 1);
			qreal y1 = yOffsetLocal;
			qreal y2 = yOffsetLocal + distW; 
			y1 = qBound<qreal>(0, y1, imgH - 1);
			y2 = qBound<qreal>(0, y2, imgH - 1);

			painter.drawLine(QPointF(x, y1), QPointF(x, y2));

			// 绘制向下箭头（按比例放大）
			if (y2 > y1) {
				QBrush oldBrush = painter.brush();
				painter.setBrush(painter.pen().color());
				drawArrowOnImage(painter, QPointF(x, y1), QPointF(x, y2), scaleFactor);
				painter.setBrush(oldBrush);
			}
		}
	}

	painter.end();

	// 6. 保存
	return saveFileToPath(image, dstPath);
}

bool ImageProcessor::drawRadiationLinesOnImage(const QString& srcPath,
	const QString& dstPath,
	double radius,
	int lineCount,
	int highlightIndex,
	int xOffset,
	int yOffset)
{
	// 1. 加载源图片
	QImage image(srcPath);
	if (image.isNull()) {
		qWarning() << "drawRadiationLinesOnImage: 无法加载图像" << srcPath;
		return false;
	}

	// 统一为 ARGB32 格式
	if (image.format() != QImage::Format_ARGB32 &&
		image.format() != QImage::Format_ARGB32_Premultiplied) {
		image = image.convertToFormat(QImage::Format_ARGB32);
	}

	int imgW = image.width();
	int imgH = image.height();
	if (imgW <= 0 || imgH <= 0) {
		qWarning() << "drawRadiationLinesOnImage: 图片尺寸无效";
		return false;
	}

	// 参数校验
	if (lineCount < 1) {
		qWarning() << "drawRadiationLinesOnImage: lineCount 必须 >= 1";
		return false;
	}
	if (radius <= 0) {
		qWarning() << "drawRadiationLinesOnImage: radius 必须 > 0";
		return false;
	}
	// 使用 qreal 计算，避免中间截断
	qreal scaleH = static_cast<qreal>(CfgPara::GetInstance()->qlabel_Length)
		/ CfgPara::GetInstance()->basemap_Lenth * imgH / 261;

	radius = radius * scaleH;
	if (highlightIndex >= lineCount) {
		qWarning() << "drawRadiationLinesOnImage: highlightIndex 越界，已重置为-1";
		highlightIndex = -1;
	}

	// 2. 创建 QPainter
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing, true);

	// 线宽缩放因子
	qreal scaleFactor = static_cast<qreal>(imgW) / 218.0;
	qreal lineWidth = qMax(1.0, 2.0 * scaleFactor);

	// 3. 计算圆心位置（图片中心 + 偏移）
	qreal centerX = imgW / 2.0 + xOffset;
	qreal centerY = imgH / 2.0 + yOffset;

	// 4. 只绘制高亮的那一条线
	if (highlightIndex >= 0 && highlightIndex < lineCount) {
		double totalAngle = M_PI;
		double startAngle = 0.0;
		double angleStep = -totalAngle / lineCount;
		double currentAngle = startAngle + highlightIndex * angleStep;

		QPointF endPoint1(
			centerX + radius * cos(currentAngle),
			centerY - radius * sin(currentAngle)
		);
		QPointF endPoint2(
			centerX - radius * cos(currentAngle),
			centerY + radius * sin(currentAngle)
		);

		// 高亮线用黄色
		QPen highlightPen(QColor(255, 200, 0, 255), lineWidth);
		painter.setPen(highlightPen);
		painter.drawLine(endPoint1, endPoint2);

		// 判断 endPoint1 是否超出图片范围，超出则计算边界交点作为箭头位置
		QPointF arrowPos = endPoint1;
		if (endPoint1.x() < 0 || endPoint1.x() >= imgW ||
			endPoint1.y() < 0 || endPoint1.y() >= imgH)
		{
			qreal dx = endPoint1.x() - centerX;
			qreal dy = endPoint1.y() - centerY;
			qreal t = 1.0;

			if (qAbs(dx) > 1e-9) {
				qreal tBound = (dx > 0) ? (imgW - 1 - centerX) / dx : (0 - centerX) / dx;
				t = qMin(t, tBound);
			}
			if (qAbs(dy) > 1e-9) {
				qreal tBound = (dy > 0) ? (imgH - 1 - centerY) / dy : (0 - centerY) / dy;
				t = qMin(t, tBound);
			}
			arrowPos = QPointF(centerX + t * dx, centerY + t * dy);
		}

		QBrush oldBrush = painter.brush();
		painter.setBrush(painter.pen().color());
		drawArrowOnImage(painter, QPointF(centerX, centerY), arrowPos, scaleFactor);
		painter.setBrush(oldBrush);
	}

	painter.end();

	// 5. 保存
	return saveFileToPath(image, dstPath);
}

// ===================== 辅助：在图片线段上绘制箭头 =====================
void ImageProcessor::drawArrowOnImage(QPainter& painter, const QPointF& from, const QPointF& to, qreal scaleFactor /*= 1.0*/)
{
	QPointF dir = to - from;
	double len = hypot(dir.x(), dir.y());
	if (len < 1e-6) return;
	dir /= len;

	double arrowLen = 8.0 * scaleFactor;  // 按比例放大
	constexpr double arrowAngle = M_PI / 6.0;

	QPointF wingDir1(
		dir.x() * cos(arrowAngle) - dir.y() * sin(arrowAngle),
		dir.x() * sin(arrowAngle) + dir.y() * cos(arrowAngle)
	);
	QPointF wingDir2(
		dir.x() * cos(-arrowAngle) - dir.y() * sin(-arrowAngle),
		dir.x() * sin(-arrowAngle) + dir.y() * cos(-arrowAngle)
	);

	QPointF wing1 = to - arrowLen * wingDir1;
	QPointF wing2 = to - arrowLen * wingDir2;

	QPolygonF arrow;
	arrow << to << wing1 << wing2;

	painter.drawPolygon(arrow);
}