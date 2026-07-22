#include "OCTAPrintWidget.h"
#include "ClickableWidget.h"
#include "DraggableLineWidget.h"
#include "DraggableVerticalLineWidget.h"
#include "ScaleBarWidget.h"
#include <QResizeEvent>
#include <QDirIterator>
#include <QImageReader>
#include <QFileInfo>
#include <QDomDocument>
#include <QPainterPath>
#include <QPainter>
#include <QPen>
#include <QRect>
#include <vector>
#include <fstream>
#include <cassert>
#include <sys/stat.h>
#include <QDir>
#include <cmath>
#include <QDebug>
#include "../ImageProcess/LayerSegInference.h"
#include "../ImageProcess/LayerHandle.h"
#include "../Common/Pubh/SettingInfo.h"
#include "../QtCommon/XmlCfgRecord.h"

const int DRAG_HOT_AREA = 5;

OCTAPrintWidget::OCTAPrintWidget(QWidget* parent)
	: QWidget(parent)
	, m_CurrentSelectedIndex(0)
	, m_CurrentTIFFIndex(0)
	, m_PNGPaths()
	, m_OctPicPaths()
	, m_FirstLayerIndex(0)
	, m_SecondLayerIndex(5)
	, m_GlobalMinY(0)
	, m_GlobalMaxY(0)
	, m_GlobalScaleY(1.0)
	, m_GlobalOffsetY(0.0)
	, m_ScaleX(1.0)
	, m_DraggableLine(nullptr)
	, m_isUpdatingFromExternal(false)
	, p_ScaleBar(nullptr)
	, m_croppedImageHight(0)
	, m_StandardCropHeight(0)
	, m_StandardImageIndex(-1)
	, m_CurrentCropTop(0)
	, m_CurrentCropBottom(0)
	, m_CropScaleX(1.0)
	, m_CropScaleY(1.0)
	, m_currentImagePath("")
	, m_EnlargeImageDisplayTopY(0)
	, m_EnlargeImageDisplayBottomY(775)
	, m_EnlargeImageDisplayLeftX(0)
	, m_EnlargeImageDisplayRightX(776)
	, m_IsDraggingHorizontalLine(false)
	, m_IsDraggingVerticalLineEnlarge(false)
	, m_DraggableVerticalLine(nullptr)
	, m_DraggableVerticalLineEnlarge(nullptr)
{
	ui.setupUi(this);
	InitWidget();
	p_ScaleBar = new ScaleBarWidget(ui.label_eyePic);
	p_ScaleBar->setVisible(false);
	p_ScaleBar->raise();
}

OCTAPrintWidget::~OCTAPrintWidget()
{
	if (p_ScaleBar)
	{
		delete p_ScaleBar;
		p_ScaleBar = nullptr;
	}

	if (m_DraggableLine)
	{
		disconnect(m_DraggableLine, nullptr, this, nullptr);
	}

	if (m_DraggableVerticalLine)
	{
		disconnect(m_DraggableVerticalLine, nullptr, this, nullptr);
	}

	if (m_DraggableVerticalLineEnlarge)
	{
		disconnect(m_DraggableVerticalLineEnlarge, nullptr, this, nullptr);
	}
}

void OCTAPrintWidget::InitWidget()
{
	m_Widgets << ui.widget_1 << ui.widget_2 << ui.widget_3
		<< ui.widget_4 << ui.widget_5 << ui.widget_6;

	m_PicLabels << ui.label_pic1 << ui.label_pic2 << ui.label_pic3
		<< ui.label_pic4 << ui.label_pic5 << ui.label_pic6;

	for (int i = 0; i < m_Widgets.size(); ++i)
	{
		m_Widgets[i]->installEventFilter(this);
		m_Widgets[i]->setProperty("widgetIndex", i);
	}

	UpdateSelectedWidget(0);

	ui.label_pic1->setStyleSheet("background-color: #343434;");
	ui.label_pic2->setStyleSheet("background-color: #343434;");
	ui.label_pic3->setStyleSheet("background-color: #343434;");
	ui.label_pic4->setStyleSheet("background-color: #343434;");
	ui.label_pic5->setStyleSheet("background-color: #343434;");
	ui.label_pic6->setStyleSheet("background-color: #343434;");
	ui.label_octpic1->setStyleSheet("background-color: #343434;");
	ui.label_enlarge->setStyleSheet("background-color: #343434;");
	ui.label_eyePic->setStyleSheet("background-color: #343434;");

	m_DraggableVerticalLineEnlarge = new DraggableVerticalLineWidget(ui.widget_enlarge);
	m_DraggableLine = new DraggableLineWidget(ui.widget_enlarge);
	m_DraggableVerticalLine = new DraggableVerticalLineWidget(ui.label_eyePic);

	// 初始化label_eyePic图片显示范围
	m_EyePicImageDisplayTopY = 0;
	m_EyePicImageDisplayBottomY = ui.label_eyePic->height();
	m_EyePicImageDisplayLeftX = 0;
	m_EyePicImageDisplayRightX = ui.label_eyePic->width();

	m_DraggableLine->setGeometry(0, 0, 776, 776);  // 与widget_enlarge重叠
	m_DraggableVerticalLine->setGeometry(0, 0, 487, 228);  // label_eyePic尺寸
	m_DraggableVerticalLineEnlarge->setGeometry(0, 0, 776, 776);  // label_enlarge尺寸

	m_DraggableVerticalLine->raise();  // 提升label_eyePic中的竖线
	//m_DraggableVerticalLineEnlarge->raise();  // 提升label_enlarge中的竖线
	//m_DraggableLine->raise();  // 最后提升横线，确保在最上层，可以拖动

	m_DraggableVerticalLine->setLineVisible(false);  // 初始隐藏
	m_DraggableVerticalLineEnlarge->setLineVisible(false);  // 初始隐藏
	m_DraggableLine->setLineVisible(false);  // 初始隐藏

	// 连接横线Y坐标变化信号
	connect(m_DraggableLine, &DraggableLineWidget::lineYChanged,
		this, &OCTAPrintWidget::slotDraggableLineYChanged);

	// 连接label_eyePic中竖线X坐标变化信号
	connect(m_DraggableVerticalLine, &DraggableVerticalLineWidget::lineXChanged,
		this, &OCTAPrintWidget::slotDraggableLineXChanged);

	// 连接label_enlarge中竖线X坐标变化信号
	connect(m_DraggableVerticalLineEnlarge, &DraggableVerticalLineWidget::lineXChanged,
		this, &OCTAPrintWidget::slotDraggableLineXChangedEnlarge);
	updateDraggableVerticalLinePosition();

	ui.widget_enlarge->installEventFilter(this);//横线和竖线的拖动
}

void OCTAPrintWidget::SetPatientInfoOCTA(const ExamReport & report, const ExamRecord & record)
{
	m_Report = report;
	m_Record = record;

	m_LayerData.clear();  // 清空之前的分层数据
	m_OriginalTIFFPixmap = QPixmap();  // 清空原始图像
	UpdateSelectedWidget(0);
	ClearAllImages();
}

bool OCTAPrintWidget::eventFilter(QObject* obj, QEvent* event)
{
	// 1. 先处理6个widget的点击事件（原有逻辑）
	for (int i = 0; i < m_Widgets.size(); ++i)
	{
		if (obj == m_Widgets[i] && event->type() == QEvent::MouseButtonPress)
		{
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (mouseEvent->button() == Qt::LeftButton)
			{
				UpdateSelectedWidget(i);
				UpdateEnlargeImage(i);
				UpdateOctPicImage(i);
				return true;
			}
		}
	}

	// 2. 新增：处理widget_enlarge区域的事件（针对横线和竖线拖动）
	if (obj == ui.widget_enlarge && m_DraggableLine && m_DraggableVerticalLineEnlarge)
	{
		return handleWidgetEnlargeEvents(obj, event);
	}
	return QWidget::eventFilter(obj, event);
}

void OCTAPrintWidget::slotPaintFirstLine(int index)
{
	qDebug() << "slotPaintFirstLine" << index;
	//auto layerData = ReadOCTALayerSegDataFormFile(m_Record.original_file_path + "/LayerSeg/layerseg.bin");
	m_FirstLayerIndex = index;

	DrawLayerLines();
}

void OCTAPrintWidget::slotPaintSecondLine(int index)
{
	qDebug() << "slotPaintSecondLine" << index;
	//auto layerData = ReadOCTALayerSegDataFormFile(m_Record.original_file_path + "/LayerSeg/layerseg.bin");
	
	m_SecondLayerIndex = index;

	DrawLayerLines();
}

QWidget* OCTAPrintWidget::getOCTAPrintMainWidget() const
{
	
	return ui.OCTAPrintMainWidget;
	
}

void OCTAPrintWidget::LoadPNGImages()
{
	// 检查基础路径是否为空
	if (m_Record.original_file_path.isEmpty()) {
		qWarning() << "Original file path is empty";
		return;
	}

	// 验证基础路径是否为有效目录
	QDir baseDir(m_Record.original_file_path);
	if (!baseDir.exists()) {
		qWarning() << "Base path does not exist:" << m_Record.original_file_path;
		return;
	}

	m_PNGPaths.clear();
	m_OctPicPaths.clear();

	/*
	// 存储所有PNG文件的后缀（仅变化部分）
	const QStringList pngSuffixes = {
		//"01", "12", "25", "5b", "t0", "02"
		"01", "12", "25", "5b", "t0", "02"
	};

	// 循环生成图片路径
	for (const QString& suffix : pngSuffixes) {
		QString relativePath = QString("octa/enhanced_octa_%1.png").arg(suffix);
		QString pngPath = baseDir.filePath(relativePath); 
		m_PNGPaths << pngPath;
	}
	*/

	// 存储所有PNG文件的后缀（仅变化部分）
	const QStringList pngSuffixes = {
	"enhanced_octa_01.png",
	"enhanced_octa_12.png",
	"enhanced_octa_25.png",
	"enhanced_octa_5b.png",
	"stitched_octa_t0.png",
	"enhanced_octa_02.png",
	};

	// 循环生成图片路径
	for (const QString& suffix : pngSuffixes) {
		QString relativePath = QString("octa/%1").arg(suffix);
		QString pngPath = baseDir.filePath(relativePath); 
		m_PNGPaths << pngPath;
	}

	
	const QStringList fileNames = {
		
	//"projection_oct_01.png",
	//"projection_oct_12.png",
	//"projection_oct_25.png",
	//"projection_oct_5b.png",
	//"projection_oct_t0.png",
	//"projection_oct_02.png",
	"stitched_oct_01.png",
	"stitched_oct_12.png",
	"stitched_oct_25.png",
	"stitched_oct_5b.png",
	"stitched_oct_t0.png",
	"stitched_oct_02.png",
	
	};

	// 循环生成路径并添加到列表
	for (const QString& fileName : fileNames) {
		QString relativePath = QString("octa/%1").arg(fileName); 
		QString octPicPath = baseDir.filePath(relativePath); 
		m_OctPicPaths << octPicPath;
	}

	// 加载图片到对应label
	Q_ASSERT(m_PicLabels.size() >= m_PNGPaths.size()
		&& "m_PicLabels has fewer elements than expected");

	for (int i = 0; i < m_PicLabels.size() && i < m_PNGPaths.size(); ++i) {
		const QString& pngPath = m_PNGPaths[i];

		// 如果文件不存在，清空对应的Label
		if (!QFile::exists(pngPath)) {
			qWarning() << "PNG file not found:" << pngPath;
			m_PicLabels[i]->clear();  // 清空Label
			m_PicLabels[i]->setText("");
			continue;
		}

		// 缩放图片并检查是否加载成功
		int squareSize = m_PicLabels[i]->width();
		QPixmap scaledPixmap = ScaleImageToSquare(pngPath, squareSize);

		// 如果加载失败，也清空对应的Label
		if (scaledPixmap.isNull()) {
			qWarning() << "Failed to load or scale PNG file:" << pngPath;
			m_PicLabels[i]->clear();  // 清空Label
			m_PicLabels[i]->setText("");
			continue;
		}

		// 设置图片到标签
		m_PicLabels[i]->setPixmap(scaledPixmap);
		m_PicLabels[i]->setScaledContents(false);
		m_PicLabels[i]->setAlignment(Qt::AlignCenter);
	}
}

void OCTAPrintWidget::LoadTIFFImage()
{
	if (m_Record.original_file_path.isEmpty())
	return;

	auto basepath = CurrentIsOCTADenois(m_Record) ? "/denoising" : "/original";
	QString originalPath = m_Record.original_file_path + basepath;
	QDir dir(originalPath);

	if (!dir.exists())
	{
		qWarning() << "Calibrat3D directory not found:" << originalPath;
		return;
	}

	// 获取所有tiff文件并排序
	m_TIFFFileList.clear();
	QDirIterator it(originalPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
	while (it.hasNext())
	{
		it.next();
		QString fileName = it.fileName();
		if (!fileName.contains("10086.tiff"))
		{
			m_TIFFFileList << it.filePath();
		}
	}

	// 按文件名排序
	std::sort(m_TIFFFileList.begin(), m_TIFFFileList.end());

	// 加载分层数据
	if (m_LayerData.empty())
	{
		QString layerSegPath = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
		m_LayerData = LayerHandle::GetLayerSegData(layerSegPath.toStdString());
	}

	// 计算全局Y范围（遍历所有TIFF的分层线）
	if (!m_TIFFFileList.isEmpty() && !m_LayerData.empty())
	{
		// 获取第一张图像的原始高度（用于边界情况处理）
		int firstImageHeight = 0;
		if (!m_TIFFFileList.isEmpty())
		{
			QImageReader tempReader(m_TIFFFileList[0]);
			QSize originalSize = tempReader.size();
			if (originalSize.isValid())
			{
				firstImageHeight = originalSize.height();
			}
		}

		// 直接从所有图像中找到第一条线和第六条线距离最远的图像（标准图像）
		int maxDistance = 0;
		int standardMinY1 = 0;
		int standardMaxY6 = 0;
		m_StandardImageIndex = -1;
		int validImageCount = 0;

		for (size_t i = 0; i < m_LayerData.size() && i < m_TIFFFileList.size(); ++i)
		{
			const auto& imageLayers = m_LayerData[i];
			if (imageLayers.size() >= 6)
			{
				const auto& layer1 = imageLayers[0];
				const auto& layer6 = imageLayers[5];

				if (!layer1.empty() && !layer6.empty())
				{
					validImageCount++;

					int minY1 = *std::min_element(layer1.begin(), layer1.end());
					int maxY6 = *std::max_element(layer6.begin(), layer6.end());
					int distance = maxY6 - minY1;

					if (distance > maxDistance)
					{
						maxDistance = distance;
						standardMinY1 = minY1;
						standardMaxY6 = maxY6;
						m_StandardImageIndex = static_cast<int>(i);
					}
				}
			}
		}

		// 如果所有图像都没有有效的分层数据
		if (validImageCount == 0 || m_StandardImageIndex < 0)
		{
			m_StandardCropHeight = 0;
			m_StandardImageIndex = -1;
			m_GlobalScaleY = 1.0;
			m_ScaleX = 1.0;
			m_GlobalOffsetY = 0.0;
			m_croppedImageHight = 0;
			m_CropScaleX = 1.0;
			m_CropScaleY = 1.0;
			qDebug() << "没有有效的分层数据，使用默认处理";
		}
		else
		{

			if (m_StandardImageIndex >= 0)
			{
				// 计算标准裁剪高度（原始图像坐标系）
				int standardDistance = standardMaxY6 - standardMinY1;
				int topMargin = 30;   // 第一条线上移30像素
				int bottomMargin = 100; // 第六条线下移100像素

				// 计算标准裁剪区域（标准图像）
				int standardCropTop = standardMinY1 - topMargin;      // 第一条线最高点 - 30
				int standardCropBottom = standardMaxY6 + bottomMargin; // 第六条线最低点 + 100

				// 边界处理：如果超出图像边界，以边界为限，向另一个方向补充
				QImageReader tempReaderForSize(m_TIFFFileList[m_StandardImageIndex]);
				QSize standardImageSize = tempReaderForSize.size();
				int standardImageHeight = standardImageSize.isValid() ? standardImageSize.height() : 0;

				if (standardCropTop < 0)
				{
					// 上边界超出，下边界下移补充
					int offset = -standardCropTop;
					standardCropTop = 0;
					standardCropBottom = qMin(standardCropBottom + offset, standardImageHeight);
				}

				if (standardCropBottom > standardImageHeight && standardImageHeight > 0)
				{
					// 下边界超出，上边界上移补充
					int offset = standardCropBottom - standardImageHeight;
					standardCropBottom = standardImageHeight;
					standardCropTop = qMax(standardCropTop - offset, 0);
				}

				// 计算标准裁剪高度（不固定，取决于标准图像的分层线位置和边界）
				m_StandardCropHeight = standardCropBottom - standardCropTop;

				qDebug() << "标准图像索引:" << m_StandardImageIndex;
				qDebug() << "标准图像分层线距离:" << standardDistance;
				qDebug() << "标准裁剪区域: [" << standardCropTop << ", " << standardCropBottom << "]";
				qDebug() << "标准裁剪高度:" << m_StandardCropHeight;

				qDebug() << "标准图像索引:" << m_StandardImageIndex;
				qDebug() << "标准图像分层线距离:" << standardDistance;
				qDebug() << "标准裁剪高度:" << m_StandardCropHeight;

				// 计算缩放比例（基于标准裁剪区域，保持宽高比）
				int labelWidth = ui.label_eyePic->width();   // 487
				int labelHeight = ui.label_eyePic->height(); // 228

				// 读取标准图像获取原始宽度
				if (m_StandardImageIndex < m_TIFFFileList.size())
				{
					QImageReader tempReader(m_TIFFFileList[m_StandardImageIndex]);
					QSize originalSize = tempReader.size();
					if (originalSize.isValid() && originalSize.width() > 0)
					{
						// X方向缩放比例（基于控件宽度）
						double scaleX = static_cast<double>(labelWidth) / originalSize.width();

						// Y方向缩放比例（基于标准裁剪高度，确保能完全显示在控件中）
						double scaleY_byCrop = static_cast<double>(labelHeight) / m_StandardCropHeight;

						// 双重约束：取X方向和Y方向的最小缩放比例
						m_CropScaleY = qMin(scaleX, scaleY_byCrop);
						m_CropScaleX = m_CropScaleY;

						// 保留原有的全局缩放变量（用于兼容）
						m_GlobalScaleY = m_CropScaleY;
						m_ScaleX = m_CropScaleX;

						qDebug() << "双重约束 - X方向缩放比例:" << scaleX;
						qDebug() << "双重约束 - Y方向缩放比例（基于裁剪高度）:" << scaleY_byCrop;
						qDebug() << "最终缩放比例（取最小值）:" << m_CropScaleY;
						qDebug() << "缩放后裁剪高度:" << (m_StandardCropHeight * m_CropScaleY);
						qDebug() << "控件高度:" << labelHeight;
					}
					else
					{
						m_CropScaleX = 1.0;
						m_CropScaleY = 1.0;
						m_GlobalScaleY = 1.0;
						m_ScaleX = 1.0;
					}
				}
				else
				{
					m_CropScaleX = 1.0;
					m_CropScaleY = 1.0;
					m_GlobalScaleY = 1.0;
					m_ScaleX = 1.0;
				}

				m_GlobalOffsetY = 0.0;  // 将在DrawLayerLines中根据裁剪位置计算
				m_croppedImageHight = standardDistance;
			}
			else
			{
				// 未找到标准图像，使用默认值
				m_StandardCropHeight = 0;
				m_CropScaleX = 1.0;
				m_CropScaleY = 1.0;
				m_GlobalScaleY = 1.0;
				m_ScaleX = 1.0;
				m_GlobalOffsetY = 0.0;
				m_croppedImageHight = 0;
			}
		}
		UpdateScaleBar();
	}

	// 加载第一张图片
	if (!m_TIFFFileList.isEmpty())
	{
		//LoadTIFFByIndex(0);
		int middleIndex = m_TIFFFileList.size() / 2;
		LoadTIFFByIndex(middleIndex);

		setFilePosition(middleIndex + 1, m_TIFFFileList.size());

		emit signalTiffIndexChanged(middleIndex);
	}
	ui.label_page->raise();

	updateDraggableLinePosition();
	updateVerticalLineXRange();  // 自动计算图像区域范围
	// 更新竖线映射关系并同步位置
	//updateVerticalLineMapping();
}

void OCTAPrintWidget::LoadTIFFByIndex(int index)
{
	if (index < 0 || index >= m_TIFFFileList.size())
		return;

	m_CurrentTIFFIndex = index;
	QString tiffPath = m_TIFFFileList[index];

	QImageReader reader(tiffPath);
	if (!reader.canRead())
	{
		qWarning() << "Cannot read TIFF file:" << tiffPath;
		return;
	}

	QImage image = reader.read();
	if (image.isNull())
	{
		qWarning() << "Failed to load TIFF image:" << tiffPath;
		return;
	}

	// 直接保存原始图像，在DrawLayerLines中进行缩放和裁剪
	m_OriginalTIFFPixmap = QPixmap::fromImage(image);

	// 保存原始图片的像素宽度（动态获取）
	m_EyePicOriginalImageWidth = m_OriginalTIFFPixmap.width();
	qDebug() << "label_eyePic原始图片宽度：" << m_EyePicOriginalImageWidth;

	// 如果分层数据未加载，现在加载
	if (m_LayerData.empty())
	{
		QString layerSegPath = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
		m_LayerData = LayerHandle::GetLayerSegData(layerSegPath.toStdString());
	}

	// 绘制分层线
	DrawLayerLines();
	//updateDraggableVerticalLinePosition();
	updateDraggableLinePosition();  // 确保也更新横线位置

	// 更新竖线映射关系并同步位置
	//updateVerticalLineMapping();
}

void OCTAPrintWidget::setFilePosition(int value, int total)
{
	ui.label_page->setText(QString("%1/%2").arg(value).arg(total));
}

QPixmap OCTAPrintWidget::ScaleImageToLabelHeight(const QString& imagePath, int labelHeight)
{
	QPixmap pixmap(imagePath);
	if (pixmap.isNull())
	{
		qWarning() << "Failed to load image:" << imagePath;
		return QPixmap();
	}

	// 按高度缩放，保持宽高比
	return pixmap.scaledToHeight(labelHeight, Qt::SmoothTransformation);
}

QPixmap OCTAPrintWidget::ScaleImageToSquare(const QString& imagePath, int squareSize)
{
	QPixmap pixmap(imagePath);
	if (pixmap.isNull())
	{
		qWarning() << "Failed to load image:" << imagePath;
		return QPixmap();
	}

	QSize originalSize = pixmap.size();
	int imageWidth = originalSize.width();
	int imageHeight = originalSize.height();

	// 以长边为基准进行缩放
	if (imageWidth >= imageHeight)
	{
		// 宽度 >= 高度，以宽度为基准
		return pixmap.scaledToWidth(squareSize, Qt::SmoothTransformation);
	}
	else
	{
		// 高度 > 宽度，以高度为基准
		return pixmap.scaledToHeight(squareSize, Qt::SmoothTransformation);
	}
}


void OCTAPrintWidget::UpdateSelectedWidget(int index)
{
	if (index < 0 || index >= m_Widgets.size())
		return;

	// 清除所有widget的边框
	for (int i = 0; i < m_Widgets.size(); ++i)
	{
		m_Widgets[i]->setStyleSheet("");
	}

	// 为选中的widget设置紫色边框
	m_Widgets[index]->setStyleSheet("border: 3px solid #9932CC;");  // 紫色边框
	m_CurrentSelectedIndex = index;
}

bool OCTAPrintWidget::CurrentIsOCTADenois(ExamRecord record) const
{
	// 获取基础路径
	QString basePath = record.original_file_path;

	// 优先检查新版本目录："/calibratDenoised3D" 和 "/original"
	QDir originalDir(basePath + "/original");
	QDir denoisedDir(basePath + "/denoising");

	if (originalDir.exists() && denoisedDir.exists())
	{
		// 获取两个目录下的TIFF文件数量
		int originalCount = originalDir.entryList(QStringList() << "*.tiff", QDir::Files).count();
		int denoisedCount = denoisedDir.entryList(QStringList() << "*.tiff", QDir::Files).count();

		// 比较文件数量差是否小于4
		if (qAbs(originalCount - denoisedCount) < 4)
		{
			return true;
		}
	}
	return false;
}

void OCTAPrintWidget::UpdateEnlargeImage(int index)
{

	if (index < 0 || index >= m_PNGPaths.size())
		return;
	updateDraggableVerticalLinePosition();

	QString pngPath = m_PNGPaths[index];
	if (!QFile::exists(pngPath))
	{
		qWarning() << "PNG file not found for enlarge:" << pngPath;
		ui.label_enlarge->clear();  // 清空Label
		ui.label_enlarge->setText("");

		m_EnlargeImageDisplayTopY = 0;
		m_EnlargeImageDisplayBottomY = ui.label_enlarge->height();
		m_EnlargeImageDisplayLeftX = 0;
		m_EnlargeImageDisplayRightX = ui.label_enlarge->width();
		return;
	}
	QPixmap pixmap(pngPath);
	if (pixmap.isNull())
	{
		qWarning() << "Failed to load image for enlarge:" << pngPath;
		ui.label_enlarge->clear();  // 清空Label
		ui.label_enlarge->setText("");

		m_EnlargeImageDisplayTopY = 0;
		m_EnlargeImageDisplayBottomY = ui.label_enlarge->height();
		m_EnlargeImageDisplayLeftX = 0;
		m_EnlargeImageDisplayRightX = ui.label_enlarge->width();
		return;
	}
	// 保存原始图片的像素宽度（动态获取）
	m_EnlargeOriginalImageWidth = pixmap.width();
	qDebug() << "label_enlarge原始图片宽度：" << m_EnlargeOriginalImageWidth;
	getImagePath(pngPath);
	// 按label_enlarge的高度缩放
	int squareSize = ui.label_enlarge->width();
	QPixmap scaledPixmap = ScaleImageToSquare(pngPath, squareSize);

	ui.label_enlarge->setPixmap(scaledPixmap);
	ui.label_enlarge->setScaledContents(false);
	ui.label_enlarge->setAlignment(Qt::AlignCenter);

	// 计算图像在label_enlarge中的实际显示范围（居中显示）
	int labelWidth = ui.label_enlarge->width();
	int labelHeight = ui.label_enlarge->height();
	QSize scaledSize = scaledPixmap.size();
	int scaledWidth = scaledSize.width();
	int scaledHeight = scaledSize.height();

	// 计算居中显示时的偏移量
	int horizontalOffset = (labelWidth - scaledWidth) / 2;
	int verticalOffset = (labelHeight - scaledHeight) / 2;

	// 计算图像实际显示范围（考虑边界）
	m_EnlargeImageDisplayLeftX = qMax(0, horizontalOffset);
	m_EnlargeImageDisplayRightX = qMin(labelWidth, horizontalOffset + scaledWidth);
	m_EnlargeImageDisplayTopY = qMax(0, verticalOffset);
	m_EnlargeImageDisplayBottomY = qMin(labelHeight, verticalOffset + scaledHeight);

	// 确保范围有效
	if (m_EnlargeImageDisplayRightX <= m_EnlargeImageDisplayLeftX)
	{
		m_EnlargeImageDisplayLeftX = 0;
		m_EnlargeImageDisplayRightX = labelWidth;
	}
	if (m_EnlargeImageDisplayBottomY <= m_EnlargeImageDisplayTopY)
	{
		m_EnlargeImageDisplayTopY = 0;
		m_EnlargeImageDisplayBottomY = labelHeight;
	}

	qDebug() << "label_enlarge图像显示范围 - Y: [" << m_EnlargeImageDisplayTopY << ", " << m_EnlargeImageDisplayBottomY << "]";
	qDebug() << "label_enlarge图像显示范围 - X: [" << m_EnlargeImageDisplayLeftX << ", " << m_EnlargeImageDisplayRightX << "]";

	// 更新横线位置和范围
	updateDraggableLinePosition();
	// 更新label_eyePic中竖线的范围(基于label_enlarge的图像范围),但不改变位置
	if (m_DraggableVerticalLine && m_DraggableVerticalLine->isVisible())
	{
		updateVerticalLineXRange();
	}
	// 更新竖线映射关系并同步位置
	updateVerticalLineMapping();
}

void OCTAPrintWidget::getImagePath(QString& path)
{
	m_currentImagePath = path;
}

bool OCTAPrintWidget::handleWidgetEnlargeEvents(QObject* obj, QEvent* event)
{
	QWidget* widget = qobject_cast<QWidget*>(obj);
	if (!widget) return false;

	// 统一封装：判断鼠标是否在横线热区内
	auto isMouseOnHorizontalLine = [&](const QPoint& pos) -> bool {
		return m_DraggableLine
			&& m_DraggableLine->isVisible()
			&& (abs(pos.y() - m_DraggableLine->getLineY()) <= DRAG_HOT_AREA);
		};

	// 统一封装：判断鼠标是否在竖线热区内
	auto isMouseOnVerticalLine = [&](const QPoint& pos) -> bool {
		return m_DraggableVerticalLineEnlarge
			&& m_DraggableVerticalLineEnlarge->isVisible()
			&& (abs(pos.x() - m_DraggableVerticalLineEnlarge->getLineX()) <= DRAG_HOT_AREA);
		};

	switch (event->type())
	{
	case QEvent::MouseButtonPress:
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		if (mouseEvent->button() != Qt::LeftButton) break;

		QPoint pos = mouseEvent->pos();
		bool eventHandled = false;

		if (isMouseOnHorizontalLine(pos))
		{
			// 点击在横线热区 → 只拖动横线
			m_IsDraggingHorizontalLine = true;
			m_IsDraggingVerticalLineEnlarge = false;
			widget->setCursor(Qt::SizeVerCursor);
			eventHandled = true;
		}
		else if (isMouseOnVerticalLine(pos))
		{
			// 点击在竖线热区 → 只拖动竖线
			m_IsDraggingHorizontalLine = false;
			m_IsDraggingVerticalLineEnlarge = true;
			widget->setCursor(Qt::SizeHorCursor);
			eventHandled = true;
		}
		else
		{
			// 点击在 横线/竖线热区 之外 → 移动两条线的交点到当前点击位置
			if (m_DraggableLine && m_DraggableLine->isVisible()) {
				m_DraggableLine->setLineY(pos.y());
				slotDraggableLineYChanged(pos.y());
			}
			if (m_DraggableVerticalLineEnlarge && m_DraggableVerticalLineEnlarge->isVisible()) {
				m_DraggableVerticalLineEnlarge->setLineX(pos.x());
				slotDraggableLineXChangedEnlarge(pos.x());
			}

			// 重置拖拽状态
			m_IsDraggingHorizontalLine = false;
			m_IsDraggingVerticalLineEnlarge = false;
			widget->setCursor(Qt::ArrowCursor);
			eventHandled = true;
		}

		return eventHandled;
	}

	case QEvent::MouseMove:
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		QPoint pos = mouseEvent->pos();

		// 正在拖拽
		if (mouseEvent->buttons() & Qt::LeftButton)
		{
			bool eventHandled = false;
			if (m_IsDraggingHorizontalLine && m_DraggableLine)
			{
				m_DraggableLine->setLineY(pos.y());
				slotDraggableLineYChanged(pos.y());
				eventHandled = true;
			}
			else if (m_IsDraggingVerticalLineEnlarge && m_DraggableVerticalLineEnlarge)
			{
				m_DraggableVerticalLineEnlarge->setLineX(pos.x());
				slotDraggableLineXChangedEnlarge(pos.x());
				eventHandled = true;
			}
			return eventHandled;
		}

		// 仅悬停，更新光标
		if (isMouseOnHorizontalLine(pos)) {
			widget->setCursor(Qt::SizeVerCursor);
			return true;
		}
		if (isMouseOnVerticalLine(pos)) {
			widget->setCursor(Qt::SizeHorCursor);
			return true;
		}

		// 恢复默认
		widget->setCursor(Qt::ArrowCursor);
		return false;
	}

	case QEvent::MouseButtonRelease:
	{
		QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
		if (mouseEvent->button() == Qt::LeftButton)
		{
			m_IsDraggingHorizontalLine = false;
			m_IsDraggingVerticalLineEnlarge = false;
			widget->setCursor(Qt::ArrowCursor);
		}
		break;
	}

	default:
		break;
	}

	return false;
}

void OCTAPrintWidget::slotWidget1Clicked()
{
	UpdateSelectedWidget(0);
	UpdateEnlargeImage(0);
	UpdateOctPicImage(0);
}

void OCTAPrintWidget::slotWidget2Clicked()
{
	UpdateSelectedWidget(1);
	UpdateEnlargeImage(1);
	UpdateOctPicImage(1);
}

void OCTAPrintWidget::slotWidget3Clicked()
{
	UpdateSelectedWidget(2);
	UpdateEnlargeImage(2);
	UpdateOctPicImage(2);
}

void OCTAPrintWidget::slotWidget4Clicked()
{
	UpdateSelectedWidget(3);
	UpdateEnlargeImage(3);
	UpdateOctPicImage(3);
}

void OCTAPrintWidget::slotWidget5Clicked()
{
	UpdateSelectedWidget(4);
	UpdateEnlargeImage(4);
	UpdateOctPicImage(4);
}

void OCTAPrintWidget::slotWidget6Clicked()
{
	UpdateSelectedWidget(5);
	UpdateEnlargeImage(5);
	UpdateOctPicImage(5);
}

void OCTAPrintWidget::UpdateOctPicImage(int index)
{
	if (index < 0 || index >= m_OctPicPaths.size())
		return;

	QString octPicPath = m_OctPicPaths[index];
	if (!QFile::exists(octPicPath))
	{
		qWarning() << "OctPic file not found:" << octPicPath;
		ui.label_octpic1->clear();  // 清空Label
		ui.label_octpic1->setText("");
		return;
	}

	// 按label_octpic1的高度缩放
	int squareSize = ui.label_octpic1->width();
	QPixmap scaledPixmap = ScaleImageToSquare(octPicPath, squareSize);

	if (scaledPixmap.isNull())
	{
		qWarning() << "Failed to load or scale OctPic file:" << octPicPath;
		ui.label_octpic1->clear();  // 清空Label
		ui.label_octpic1->setText("");
		return;
	}

	ui.label_octpic1->setPixmap(scaledPixmap);
	ui.label_octpic1->setScaledContents(false);
	ui.label_octpic1->setAlignment(Qt::AlignCenter);
}

QColor OCTAPrintWidget::GetLayerColorFromConfig(int layerIndex)
{
	// 从配置文件读取颜色
	QDomDocument doc;
	if (!XmlCfgRecord::GetDomDoc("../conf/System.xml", doc))
	{
		qWarning() << "Failed to load System.xml, using default color";
		return QColor(255, 255, 255); // 默认白色
	}

	// 根据索引获取对应的LayerSet配置项
	QString layerSetKey = QString("LayerSet%1").arg(layerIndex + 1);
	std::string colorStr = XmlCfgRecord::GetCfgParaFromNodeStdString(doc, layerSetKey);

	// 解析颜色字符串（格式："R.G.B"）
	QStringList colorParts = QString::fromStdString(colorStr).split(".");
	if (colorParts.size() >= 3)
	{
		int r = colorParts[0].toInt();
		int g = colorParts[1].toInt();
		int b = colorParts[2].toInt();
		return QColor(r, g, b);
	}

	qWarning() << "Invalid color format for" << layerSetKey << ", using default color";
	return QColor(255, 255, 255); // 默认白色
}

void OCTAPrintWidget::DrawLayerLines()
{
	// 检查原始图像是否有效
	if (m_OriginalTIFFPixmap.isNull())
	{
		qWarning() << "calibrat3D TIFF pixmap is null, cannot draw layer lines";
		return;
	}

	// 检查分层数据是否有效
	if (m_LayerData.empty() || m_CurrentTIFFIndex < 0 || m_CurrentTIFFIndex >= m_LayerData.size())
	{
		qWarning() << "Invalid layer data or TIFF index";
		return;
	}

	// 检查标准裁剪高度是否有效
	if (m_StandardCropHeight <= 0)
	{
		qWarning() << "Standard crop height is invalid";
		return;
	}

	// 获取当前图像的分层数据（6层）
	const auto& currentImageLayers = m_LayerData[m_CurrentTIFFIndex];
	if (currentImageLayers.size() < 6)
	{
		qWarning() << "Layer data has less than 6 layers";
		return;
	}

	int labelWidth = ui.label_eyePic->width();   // 487
	int labelHeight = ui.label_eyePic->height(); // 228

	// 获取当前图像的第一条线和第六条线
	const auto& layer1 = currentImageLayers[0];
	const auto& layer6 = currentImageLayers[5];
	
	if (layer1.empty() || layer6.empty())
	{
		qWarning() << "Layer data is empty";
		return;
	}

	// 计算当前图像的第一条线最高点和第六条线最低点
	int currentMinY1 = *std::min_element(layer1.begin(), layer1.end());
	int currentMaxY6 = *std::max_element(layer6.begin(), layer6.end());
	int currentDistance = currentMaxY6 - currentMinY1;

	// 计算当前图像的裁剪位置（使用标准裁剪高度，但位置基于当前图像的分层线）
	int topMargin = 30;   // 第一条线上移30像素
	int bottomMargin = 100; // 第六条线下移100像素

	// 计算裁剪位置（原始图像坐标系）
	int cropTop = currentMinY1 - topMargin;      // 第一条线最高点 - 30
	int cropBottom = currentMaxY6 + bottomMargin; // 第六条线最低点 + 100

	// 边界处理：如果超出图像边界，以边界为限，向另一个方向补充
	QSize originalSize = m_OriginalTIFFPixmap.size();
	int imageHeight = originalSize.height();

	if (cropTop < 0)
	{
		// 上边界超出，下边界下移补充
		int offset = -cropTop;
		cropTop = 0;
		cropBottom = qMin(cropBottom + offset, imageHeight);
		qDebug() << "裁剪区域上边界超出，下移补充，offset:" << offset;
	}

	if (cropBottom > imageHeight)
	{
		// 下边界超出，上边界上移补充
		int offset = cropBottom - imageHeight;
		cropBottom = imageHeight;
		cropTop = qMax(cropTop - offset, 0);
		qDebug() << "裁剪区域下边界超出，上移补充，offset:" << offset;
	}

	// 计算实际裁剪高度
	int actualCropHeight = cropBottom - cropTop;

	qDebug() << "当前图像分层线距离:" << currentDistance;
	qDebug() << "裁剪区域: [" << cropTop << ", " << cropBottom << "]";
	qDebug() << "实际裁剪高度:" << actualCropHeight;
	qDebug() << "标准裁剪高度:" << m_StandardCropHeight;

	// 检查是否需要重新裁剪（切换图像时）
	bool needRecrop = false;
	if (m_CurrentCropTop == 0 && m_CurrentCropBottom == 0)
	{
		// 首次显示，需要裁剪
		needRecrop = true;
	}
	else
	{
		// 检查第一条线最高点或第六条线最低点是否超出当前裁剪范围
		if (currentMinY1 < m_CurrentCropTop || currentMaxY6 > m_CurrentCropBottom)
		{
			needRecrop = true;
		}
	}

	// 如果不需要重新裁剪，使用当前裁剪位置
	if (!needRecrop)
	{
		cropTop = m_CurrentCropTop;
		cropBottom = m_CurrentCropBottom;
	}
	else
	{
		// 更新当前裁剪位置
		m_CurrentCropTop = cropTop;
		m_CurrentCropBottom = cropBottom;
	}

	qDebug() << "当前图像索引:" << m_CurrentTIFFIndex;
	qDebug() << "当前图像分层线距离:" << currentDistance;
	qDebug() << "裁剪区域: [" << cropTop << ", " << cropBottom << "]";
	qDebug() << "裁剪高度:" << (cropBottom - cropTop);
	
	// 1、缩放整个原始图像（使用裁剪区域的缩放比例，保持宽高比）
	int scaledWidth = static_cast<int>(originalSize.width() * m_CropScaleX);
	int scaledHeight = static_cast<int>(originalSize.height() * m_CropScaleY);

	QPixmap scaledPixmap = m_OriginalTIFFPixmap.scaled(
		scaledWidth,
		scaledHeight,
		Qt::KeepAspectRatio,  // 保持宽高比
		Qt::SmoothTransformation
	);
// 2、计算裁剪区域在缩放后图像中的位置
	int scaledCropTop = static_cast<int>(cropTop * m_CropScaleY);
	int scaledCropBottom = static_cast<int>(cropBottom * m_CropScaleY);
	int scaledCropHeight = scaledCropBottom - scaledCropTop;

	// 3、如果缩放后的裁剪区域高度小于控件高度，扩展裁剪区域以填充满控件
	if (scaledCropHeight < labelHeight)
	{
		// 计算需要扩展的高度（在缩放后的坐标系中）
		int needExpandHeight = labelHeight - scaledCropHeight;
		
		// 计算在原始图像坐标系中需要扩展的高度
		int needExpandInOriginal = static_cast<int>(needExpandHeight / m_CropScaleY);
		
		// 向上下各扩展一半
		int expandTop = needExpandInOriginal / 2;
		int expandBottom = needExpandInOriginal - expandTop;  // 确保总和正确
		
		// 计算扩展后的裁剪区域（原始图像坐标系）
		int expandedCropTop = cropTop - expandTop;
		int expandedCropBottom = cropBottom + expandBottom;
		
		// 边界检查：不允许超出图像边界
		QSize originalSize = m_OriginalTIFFPixmap.size();
		int imageHeight = originalSize.height();
		
		if (expandedCropTop < 0)
		{
			// 上边界超出，向下扩展补充
			int offset = -expandedCropTop;
			expandedCropTop = 0;
			expandedCropBottom = qMin(expandedCropBottom + offset, imageHeight);
		}
		
		if (expandedCropBottom > imageHeight)
		{
			// 下边界超出，向上扩展补充
			int offset = expandedCropBottom - imageHeight;
			expandedCropBottom = imageHeight;
			expandedCropTop = qMax(expandedCropTop - offset, 0);
		}
		
		// 更新裁剪区域
		cropTop = expandedCropTop;
		cropBottom = expandedCropBottom;
		
		// 重新计算缩放后的裁剪区域位置
		scaledCropTop = static_cast<int>(cropTop * m_CropScaleY);
		scaledCropBottom = static_cast<int>(cropBottom * m_CropScaleY);
		scaledCropHeight = scaledCropBottom - scaledCropTop;
		
		qDebug() << "裁剪区域高度小于控件高度，扩展裁剪区域";
		qDebug() << "原始裁剪区域: [" << (cropTop + expandTop) << ", " << (cropBottom - expandBottom) << "]";
		qDebug() << "扩展后裁剪区域: [" << cropTop << ", " << cropBottom << "]";
		qDebug() << "扩展后缩放高度:" << scaledCropHeight << ", 控件高度:" << labelHeight;
	}

	// 4、验证裁剪区域是否在缩放后图像范围内
	if (scaledCropTop < 0 || scaledCropBottom > scaledHeight)
	{
		qWarning() << "警告：裁剪区域超出缩放后图像范围！";
		qWarning() << "缩放后图像高度:" << scaledHeight;
		qWarning() << "裁剪区域: [" << scaledCropTop << ", " << scaledCropBottom << "]";
		// 调整裁剪区域到图像范围内
		scaledCropTop = qMax(0, scaledCropTop);
		scaledCropBottom = qMin(scaledCropBottom, scaledHeight);
		scaledCropHeight = scaledCropBottom - scaledCropTop;
		qWarning() << "调整后裁剪区域: [" << scaledCropTop << ", " << scaledCropBottom << "]";
	}

	// 5、计算水平偏移量（居中显示）
	int horizontalOffset = (labelWidth - scaledPixmap.width()) / 2;
	horizontalOffset = qMax(0, horizontalOffset);

	// 6、计算drawY，使裁剪区域顶部对齐控件顶部（从0开始）
	int drawY = -scaledCropTop;
	
	qDebug() << "最终绘制位置 Y:" << drawY;
	qDebug() << "裁剪区域在控件中的位置: [" << (drawY + scaledCropTop) << ", " << (drawY + scaledCropBottom) << "]";
	qDebug() << "裁剪区域高度:" << scaledCropHeight << ", 控件高度:" << labelHeight;

	// 计算裁剪区域在控件中的实际显示位置
	int cropDisplayTop = drawY + scaledCropTop;
	int cropDisplayBottom = drawY + scaledCropBottom;

	// 调整drawY，确保裁剪区域完全在控件内
	if (cropDisplayTop < 0)
	{
		// 裁剪区域顶部超出控件上边界，调整drawY使裁剪区域顶部对齐控件顶部
		drawY = -scaledCropTop;
		qDebug() << "裁剪区域顶部超出控件上边界，调整drawY到:" << drawY;
	}

	if (cropDisplayBottom > labelHeight)
	{
		// 裁剪区域底部超出控件下边界，调整drawY使裁剪区域底部对齐控件底部
		drawY = labelHeight - scaledCropBottom;
		qDebug() << "裁剪区域底部超出控件下边界，调整drawY到:" << drawY;
	}

	// 如果裁剪区域高度大于控件高度，至少从顶部开始显示
	if (scaledCropHeight > labelHeight)
	{
		drawY = -scaledCropTop;  // 裁剪区域顶部对齐控件顶部
		qDebug() << "裁剪区域高度大于控件高度，顶部对齐，drawY:" << drawY;
	}

	// 最终验证：确保裁剪区域在控件中可见
	cropDisplayTop = drawY + scaledCropTop;
	cropDisplayBottom = drawY + scaledCropBottom;

	// 如果drawY太小（负值太大），说明图像顶部大部分被裁剪，可能需要调整缩放比例
	if (drawY < -scaledHeight + labelHeight)
	{
		qWarning() << "警告：drawY过小，图像顶部过度超出！";
		qWarning() << "drawY:" << drawY << ", 图像高度:" << scaledHeight << ", 控件高度:" << labelHeight;
		// 至少保证图像底部在控件中可见
		drawY = labelHeight - scaledHeight;
		drawY = qMax(drawY, -scaledCropTop);  // 但不能小于使裁剪区域顶部对齐的值
		qWarning() << "调整后drawY:" << drawY;
	}

	qDebug() << "最终绘制位置 Y:" << drawY;
	qDebug() << "裁剪区域在控件中的位置: [" << (drawY + scaledCropTop) << ", " << (drawY + scaledCropBottom) << "]";
	qDebug() << "图像在控件中的显示范围: [" << drawY << ", " << (drawY + scaledHeight) << "]";
	qDebug() << "控件范围: [0, " << labelHeight << "]";

	// 6、创建黑色背景的目标图像
	QPixmap targetPixmap(labelWidth, labelHeight);
	targetPixmap.fill(Qt::black);

	// 7、将缩放后的图像绘制到目标图像（通过setClipRect实现显示裁剪）
	QPainter bgPainter(&targetPixmap);
	bgPainter.setClipRect(0, 0, labelWidth, labelHeight);  // 设置裁剪区域，确保不超出控件
	bgPainter.drawPixmap(horizontalOffset, drawY, scaledPixmap);
	bgPainter.end();

	// 8、在目标图像上绘制分层线
	QPainter painter(&targetPixmap);
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setClipRect(0, 0, labelWidth, labelHeight);

	// 计算分层线在控件中的位置
	// 分层线的Y坐标 = (原始Y坐标 * 缩放比例) + 绘制偏移量
	for (int layerIdx = 0; layerIdx < 2; ++layerIdx)
	{
		int layerIndex = (layerIdx == 0) ? m_FirstLayerIndex : m_SecondLayerIndex;
		
		if (layerIndex >= 0 && layerIndex < currentImageLayers.size())
		{
			const auto& layerLine = currentImageLayers[layerIndex];
			if (!layerLine.empty())
			{
				QColor color = GetLayerColorFromConfig(layerIndex);
				QPen pen(color);
				pen.setWidth(2);
				painter.setPen(pen);

				QPainterPath path;
				double firstX = 0 * m_CropScaleX + horizontalOffset;
				double firstY = layerLine[0] * m_CropScaleY + drawY;
				path.moveTo(firstX, firstY);

				for (size_t j = 1; j < layerLine.size(); ++j)
				{
					double x = j * m_CropScaleX + horizontalOffset;
					double y = layerLine[j] * m_CropScaleY + drawY;
					path.lineTo(x, y);
				}
				painter.drawPath(path);
			}
		}
	}

	painter.end();

	// 9、显示最终图像
	ui.label_eyePic->setPixmap(targetPixmap);
	ui.label_eyePic->setScaledContents(false);
	ui.label_eyePic->setAlignment(Qt::AlignCenter);

	// 计算图片在label_eyePic中的实际显示范围
	// 由于targetPixmap的尺寸就是labelWidth x labelHeight，并且setScaledContents(false)
	// 图片会居中显示，所以需要计算实际显示范围
	int eyePicLabel_Width = ui.label_eyePic->width();
	int eyePicLabel_Height = ui.label_eyePic->height();

	// scaledPixmap在targetPixmap中的位置是(horizontalOffset, drawY)
	// 但targetPixmap本身就是labelWidth x labelHeight，所以：
	// 图片的实际显示范围需要考虑drawY和horizontalOffset
	int imageDisplayTop = qMax(0, drawY);
	int imageDisplayBottom = qMin(eyePicLabel_Height, drawY + scaledHeight);
	int imageDisplayLeft = qMax(0, horizontalOffset);
	int imageDisplayRight = qMin(eyePicLabel_Width, horizontalOffset + scaledWidth);

	// 保存图片的实际显示范围
	m_EyePicImageDisplayTopY = imageDisplayTop;
	m_EyePicImageDisplayBottomY = imageDisplayBottom;
	m_EyePicImageDisplayLeftX = imageDisplayLeft;
	m_EyePicImageDisplayRightX = imageDisplayRight;

	qDebug() << "label_eyePic图片显示范围 - Y: [" << m_EyePicImageDisplayTopY << ", " << m_EyePicImageDisplayBottomY << "]";
	qDebug() << "label_eyePic图片显示范围 - X: [" << m_EyePicImageDisplayLeftX << ", " << m_EyePicImageDisplayRightX << "]";


	UpdateScaleBar();
	// 先更新竖线范围（使用正确的图片范围）
	updateVerticalLineXRange();
	// 更新竖线映射关系并同步位置
	//updateVerticalLineMapping();
}

// Y坐标映射到TIFF索引
int OCTAPrintWidget::mapYToTiffIndex(int y) const
{
	if (m_TIFFFileList.isEmpty())
		return 0;

	// Y范围[m_EnlargeImageDisplayTopY, m_EnlargeImageDisplayBottomY] → 索引范围[0, size-1]
	int displayHeight = m_EnlargeImageDisplayBottomY - m_EnlargeImageDisplayTopY;
	if (displayHeight <= 0)
		return 0;

	int relativeY = y - m_EnlargeImageDisplayTopY;
	int index = qRound(relativeY * static_cast<double>(m_TIFFFileList.size() - 1) / displayHeight);
	return qBound(0, index, m_TIFFFileList.size() - 1);
}

// TIFF索引映射到Y坐标
int OCTAPrintWidget::mapTiffIndexToY(int index) const
{
	if (m_TIFFFileList.isEmpty())
		return m_EnlargeImageDisplayTopY;

	int displayHeight = m_EnlargeImageDisplayBottomY - m_EnlargeImageDisplayTopY;
	if (displayHeight <= 0)
		return m_EnlargeImageDisplayTopY;

	int y = qRound(index * static_cast<double>(displayHeight) / (m_TIFFFileList.size() - 1)) + m_EnlargeImageDisplayTopY;
	return qBound(m_EnlargeImageDisplayTopY, y, m_EnlargeImageDisplayBottomY);
}

// 更新横线位置和状态
void OCTAPrintWidget::updateDraggableLinePosition()
{
	if (!m_DraggableLine)
		return;

	if (m_TIFFFileList.isEmpty())
	{
		// 无TIFF图像，隐藏横线
		m_DraggableLine->setLineVisible(false);
	}
	else if (m_TIFFFileList.size() == 1)
	{
		// 只有1张图像，显示但禁用拖动
		m_DraggableLine->setLineVisible(true);
		m_DraggableLine->setDragEnabled(false);
		// 设置Y和X范围为label_enlarge中图像的实际显示范围
		m_DraggableLine->setYRanage(m_EnlargeImageDisplayTopY, m_EnlargeImageDisplayBottomY);
		m_DraggableLine->setXRange(m_EnlargeImageDisplayLeftX, m_EnlargeImageDisplayRightX);
		m_DraggableLine->setLineY(m_EnlargeImageDisplayTopY);
	}
	else
	{
		// 多张图像，正常显示和拖动
		m_DraggableLine->setLineVisible(true);
		m_DraggableLine->setDragEnabled(true);

		// 设置Y和X范围为label_enlarge中图像的实际显示范围
		m_DraggableLine->setYRanage(m_EnlargeImageDisplayTopY, m_EnlargeImageDisplayBottomY);
		m_DraggableLine->setXRange(m_EnlargeImageDisplayLeftX, m_EnlargeImageDisplayRightX);

		// 根据当前索引更新横线位置
		int y = mapTiffIndexToY(m_CurrentTIFFIndex);
		m_DraggableLine->setLineY(y);
	}
}

void OCTAPrintWidget::updateDraggableVerticalLinePosition()
{
	if (!m_DraggableVerticalLine || !m_DraggableVerticalLineEnlarge)
		return;

	if (m_TIFFFileList.isEmpty())
	{
		// 无TIFF图像，隐藏竖线
		m_DraggableVerticalLine->setLineVisible(false);
		m_DraggableVerticalLineEnlarge->setLineVisible(false);
	}
	else if (m_TIFFFileList.size() == 1)
	{
		// 只有1张图像，显示但禁用拖动
		// 先获取当前状态，在设置可见性之前
		int currentX = m_DraggableVerticalLine->getLineX();
		bool isLineVisible = m_DraggableVerticalLine->isVisible();

		m_DraggableVerticalLine->setLineVisible(true);
		m_DraggableVerticalLine->setDragEnabled(false);
		// 直接使用图片实际显示范围
		m_DraggableVerticalLine->setXRange(m_EyePicImageDisplayLeftX, m_EyePicImageDisplayRightX);
		m_DraggableVerticalLine->setYRange(m_EyePicImageDisplayTopY, m_EyePicImageDisplayBottomY);

		// 如果竖线当前不可见，或者当前位置不在新范围内，则设置为居中位置（首次显示）
		if (!isLineVisible || currentX < m_EyePicImageDisplayLeftX || currentX > m_EyePicImageDisplayRightX)
		{
			m_DraggableVerticalLine->setLineX((m_EyePicImageDisplayLeftX + m_EyePicImageDisplayRightX) / 2);
		}
		else
		{
			// 保持当前位置，但确保在新范围内
			currentX = qBound(m_EyePicImageDisplayLeftX, currentX, m_EyePicImageDisplayRightX);
			m_DraggableVerticalLine->setLineX(currentX);
		}

		// 先获取当前状态，在设置可见性之前
		int currentXEnlarge = m_DraggableVerticalLineEnlarge->getLineX();
		bool isLineVisibleEnlarge = m_DraggableVerticalLineEnlarge->isVisible();

		m_DraggableVerticalLineEnlarge->setLineVisible(true);
		m_DraggableVerticalLineEnlarge->setDragEnabled(false);
		m_DraggableVerticalLineEnlarge->setXRange(m_EnlargeImageDisplayLeftX, m_EnlargeImageDisplayRightX);
		m_DraggableVerticalLineEnlarge->setYRange(m_EnlargeImageDisplayTopY, m_EnlargeImageDisplayBottomY);

		// 如果竖线当前不可见，或者当前位置不在新范围内，则设置为居中位置（首次显示）
		if (!isLineVisibleEnlarge || currentXEnlarge < m_EnlargeImageDisplayLeftX || currentXEnlarge > m_EnlargeImageDisplayRightX)
		{
			m_DraggableVerticalLineEnlarge->setLineX((m_EnlargeImageDisplayLeftX + m_EnlargeImageDisplayRightX) / 2);
		}
		else
		{
			// 保持当前位置，但确保在新范围内
			currentXEnlarge = qBound(m_EnlargeImageDisplayLeftX, currentXEnlarge, m_EnlargeImageDisplayRightX);
			m_DraggableVerticalLineEnlarge->setLineX(currentXEnlarge);
		}
	}
	else
	{
		// 多张图像，正常显示和拖动
		// 先获取当前状态，在设置可见性之前
		int currentEyePicX = m_DraggableVerticalLine->getLineX();
		bool isEyePicLineVisible = m_DraggableVerticalLine->isVisible();

		m_DraggableVerticalLine->setLineVisible(true);
		m_DraggableVerticalLine->setDragEnabled(true);
		// 直接使用图片实际显示范围
		m_DraggableVerticalLine->setXRange(m_EyePicImageDisplayLeftX, m_EyePicImageDisplayRightX);
		m_DraggableVerticalLine->setYRange(m_EyePicImageDisplayTopY, m_EyePicImageDisplayBottomY);

		// 先获取当前状态，在设置可见性之前
		int currentXEnlarge = m_DraggableVerticalLineEnlarge->getLineX();
		bool isEnlargeLineVisible = m_DraggableVerticalLineEnlarge->isVisible();

		m_DraggableVerticalLineEnlarge->setLineVisible(true);
		m_DraggableVerticalLineEnlarge->setDragEnabled(true);
		m_DraggableVerticalLineEnlarge->setXRange(m_EnlargeImageDisplayLeftX, m_EnlargeImageDisplayRightX);
		m_DraggableVerticalLineEnlarge->setYRange(m_EnlargeImageDisplayTopY, m_EnlargeImageDisplayBottomY);

		// 如果竖线当前不可见，或者当前位置不在新范围内，则设置为居中位置（首次显示）
		if (!isEyePicLineVisible || currentEyePicX < m_EyePicImageDisplayLeftX || currentEyePicX > m_EyePicImageDisplayRightX)
		{
			int initialX = (m_EyePicImageDisplayLeftX + m_EyePicImageDisplayRightX) / 2;
			m_DraggableVerticalLine->setLineX(initialX);
			int xEnlarge = mapXEyePicToXEnlarge(initialX);
			m_DraggableVerticalLineEnlarge->setLineX(xEnlarge);
		}
		else
		{
			// 保持当前位置，但确保在新范围内
			currentEyePicX = qBound(m_EyePicImageDisplayLeftX, currentEyePicX, m_EyePicImageDisplayRightX);
			m_DraggableVerticalLine->setLineX(currentEyePicX);

			// 同步到 enlarge 竖线
			if (!isEnlargeLineVisible || currentXEnlarge < m_EnlargeImageDisplayLeftX || currentXEnlarge > m_EnlargeImageDisplayRightX)
			{
				int xEnlarge = mapXEyePicToXEnlarge(currentEyePicX);
				m_DraggableVerticalLineEnlarge->setLineX(xEnlarge);
			}
			else
			{
				// 保持当前位置，但确保在新范围内
				currentXEnlarge = qBound(m_EnlargeImageDisplayLeftX, currentXEnlarge, m_EnlargeImageDisplayRightX);
				m_DraggableVerticalLineEnlarge->setLineX(currentXEnlarge);
			}
		}
	}
}

// OCTAPrintWidget.cpp 中实现
void OCTAPrintWidget::updateVerticalLineXRange(int minX, int maxX)
{
	if (!m_DraggableVerticalLine || !m_DraggableVerticalLine->isVisible())
		return;

	// 确保范围有效
	int validMinX = qMax(0, minX);
	int validMaxX = qMin(ui.label_eyePic->width(), maxX);
	validMinX = qMin(validMinX, validMaxX);  // 防止min > max

	// 设置竖线的X范围
	m_DraggableVerticalLine->setXRange(validMinX, validMaxX);

	// 确保当前竖线位置在新范围内
	int currentX = m_DraggableVerticalLine->getLineX();
	currentX = qBound(validMinX, currentX, validMaxX);
	m_DraggableVerticalLine->setLineX(currentX);

	qDebug() << "更新label_eyePic竖线范围：[" << validMinX << ", " << validMaxX << "]";
}

// 重载：根据图像实际显示区域自动计算可拖动范围
void OCTAPrintWidget::updateVerticalLineXRange()
{
	if (m_OriginalTIFFPixmap.isNull() || !m_DraggableVerticalLine)
		return;

	// 获取 label_eyePic 中图片的实际显示范围
	int eyePicImageWidth = m_EyePicImageDisplayRightX - m_EyePicImageDisplayLeftX;

	// 如果原始宽度未设置或显示范围无效，使用整个图片显示范围
	if (eyePicImageWidth <= 0 || m_EnlargeOriginalImageWidth <= 0 || m_EyePicOriginalImageWidth <= 0)
	{
		updateVerticalLineXRange(m_EyePicImageDisplayLeftX, m_EyePicImageDisplayRightX);
		return;
	}

	// 计算 label_eyePic 中对应 label_enlarge 原始图片宽度的映射范围
	// 基于原始图片宽度的比例来计算映射宽度
	// 如果 label_eyePic 的原始宽度是 900，label_enlarge 的原始宽度是 800
	// 那么在 label_eyePic 的显示范围内，需要映射 800/900 的比例

	// 计算显示宽度与原始宽度的比例
	double eyePicDisplayRatio = static_cast<double>(eyePicImageWidth) / m_EyePicOriginalImageWidth;

	// 计算 label_enlarge 原始宽度在 label_eyePic 显示范围内的对应宽度
	int mappedDisplayWidth = qRound(m_EnlargeOriginalImageWidth * eyePicDisplayRatio);

	// 限制映射宽度不超过实际显示宽度
	mappedDisplayWidth = qMin(mappedDisplayWidth, eyePicImageWidth);

	// 计算居中偏移（相对于图片显示范围的偏移）
	int centerOffset = (eyePicImageWidth - mappedDisplayWidth) / 2;

	// 计算映射范围的起始和结束位置（相对于 label_eyePic 的坐标系）
	int mappedMinX = m_EyePicImageDisplayLeftX + centerOffset;
	int mappedMaxX = mappedMinX + mappedDisplayWidth;

	// 边界保护：确保映射范围在图片显示范围内
	mappedMinX = qBound(m_EyePicImageDisplayLeftX, mappedMinX, m_EyePicImageDisplayRightX);
	mappedMaxX = qBound(m_EyePicImageDisplayLeftX, mappedMaxX, m_EyePicImageDisplayRightX);

	// 确保范围有效
	if (mappedMaxX <= mappedMinX)
	{
		// 如果计算失败，使用整个图片显示范围
		mappedMinX = m_EyePicImageDisplayLeftX;
		mappedMaxX = m_EyePicImageDisplayRightX;
	}

	// 设置竖线的X范围（限制在映射范围内）
	updateVerticalLineXRange(mappedMinX, mappedMaxX);

	qDebug() << "label_eyePic映射范围（基于原始宽度" << m_EnlargeOriginalImageWidth << "）：["
		<< mappedMinX << ", " << mappedMaxX << "]";
	qDebug() << "label_eyePic实际图片范围：[" << m_EyePicImageDisplayLeftX << ", " << m_EyePicImageDisplayRightX << "]";
	qDebug() << "label_eyePic原始宽度：" << m_EyePicOriginalImageWidth
		<< "，label_enlarge原始宽度：" << m_EnlargeOriginalImageWidth;
}

void OCTAPrintWidget::updateVerticalLineMapping()
{
	if (!m_DraggableVerticalLine || !m_DraggableVerticalLineEnlarge)
		return;

	// 1. 更新竖线的范围
	updateVerticalLineXRange();
	updateDraggableVerticalLinePosition();

	// 2. 同步两个竖线的位置（基于当前 label_eyePic 中竖线的位置）
	if (m_DraggableVerticalLine->isVisible() && m_DraggableVerticalLineEnlarge->isVisible())
	{
		// 获取 label_eyePic 中竖线的当前位置
		int currentEyePicX = m_DraggableVerticalLine->getLineX();

		// 映射到 label_enlarge 的坐标
		int mappedEnlargeX = mapXEyePicToXEnlarge(currentEyePicX);

		// 更新 label_enlarge 中的竖线位置（不触发信号，避免循环）
		m_isUpdatingFromExternal = true;
		m_DraggableVerticalLineEnlarge->setLineX(mappedEnlargeX);
		m_isUpdatingFromExternal = false;

		qDebug() << "更新映射关系 - label_eyePic X:" << currentEyePicX
			<< " -> label_enlarge X:" << mappedEnlargeX;
	}
}

// 横线Y坐标变化
void OCTAPrintWidget::slotDraggableLineYChanged(int y)
{
	if (m_isUpdatingFromExternal)
		return;  // 防止循环触发

	int newIndex = mapYToTiffIndex(y);
	if (newIndex == m_CurrentTIFFIndex)
		return;

	// 设置标志
	m_isUpdatingFromExternal = true;

	// 加载新的TIFF图像
	LoadTIFFByIndex(newIndex);

	// 更新页码显示
	setFilePosition(newIndex + 1, m_TIFFFileList.size());

	// 清除标志（在发射信号之前）
	m_isUpdatingFromExternal = false;

	// 发射信号通知外部
	emit signalTiffIndexChanged(newIndex);

	// 注意：不再更新竖线位置，取消与竖线的交互
}

// 接收外部TIFF索引变化
void OCTAPrintWidget::slotExternalTiffIndexChanged(int index)
{
	if (m_TIFFFileList.isEmpty() || index < 0 || index >= m_TIFFFileList.size())
		return;

	//if (index == m_CurrentTIFFIndex)
	//	return;  // 索引未变化
	if(m_isUpdatingFromExternal)
		return;

	// 设置标志，防止循环触发
	m_isUpdatingFromExternal = true;

	if (index != m_CurrentTIFFIndex)
	{
		// 加载TIFF图像
		LoadTIFFByIndex(index);

		// 更新页码显示
		setFilePosition(index + 1, m_TIFFFileList.size());
	}
	
	// 更新横线位置
	if (m_DraggableLine && m_DraggableLine->isVisible())
	{
		int y = mapTiffIndexToY(index);
		m_DraggableLine->setLineY(y);
	}

	// 清除标志
	m_isUpdatingFromExternal = false;
}

void OCTAPrintWidget::ClearAllImages()
{
	// 清空6张PNG投影图
	for (int i = 0; i < m_PicLabels.size(); ++i) {
		if (m_PicLabels[i]) {
			m_PicLabels[i]->clear();
			m_PicLabels[i]->setText("");  // 清空文本
		}
	}

	// 清空放大显示区域
	if (ui.label_enlarge) {
		ui.label_enlarge->clear();
		ui.label_enlarge->setText("");
	}

	// 清空OCT截面图
	if (ui.label_octpic1) {
		ui.label_octpic1->clear();
		ui.label_octpic1->setText("");
	}

	// 清空TIFF眼底图
	if (ui.label_eyePic) {
		ui.label_eyePic->clear();
		ui.label_eyePic->setText("");
	}

	// 清空页码显示
	ui.label_page->setText("0/0");

	// 隐藏可拖动横线
	if (m_DraggableLine) {
		m_DraggableLine->setLineVisible(false);
	}

	// 清空路径列表
	m_PNGPaths.clear();
	m_OctPicPaths.clear();
	m_TIFFFileList.clear();

	// 重置索引
	m_CurrentTIFFIndex = 0;
	m_CurrentSelectedIndex = 0;

	if (p_ScaleBar) 
	{
		/*delete p_ScaleBar;
		p_ScaleBar = nullptr;*/
		p_ScaleBar->setVisible(false);
	}
	m_croppedImageHight = 0;

	// 重置裁剪相关变量
	m_StandardCropHeight = 0;
	m_StandardImageIndex = -1;
	m_CurrentCropTop = 0;
	m_CurrentCropBottom = 0;
	m_CropScaleX = 1.0;
	m_CropScaleY = 1.0;

	// 重置label_enlarge图像显示范围
	m_EnlargeImageDisplayTopY = 0;
	m_EnlargeImageDisplayBottomY = 776;			// widget_enlarge的默认高度
	m_EnlargeImageDisplayLeftX = 0;
	m_EnlargeImageDisplayRightX = 776;			// widget_enlarge的默认宽度
	// 隐藏可拖动横线
	if (m_DraggableLine) {
		m_DraggableLine->setLineVisible(false);
	}

	// 隐藏可拖动竖线
	if (m_DraggableVerticalLine) {
		m_DraggableVerticalLine->setLineVisible(false);
	}

	if (m_DraggableVerticalLineEnlarge) {
		m_DraggableVerticalLineEnlarge->setLineVisible(false);
	}

	qDebug() << "All OCTA images cleared";
}

QString OCTAPrintWidget::GetSelectedImagePath()
{
	return m_currentImagePath;
}

std::vector<bool> OCTAPrintWidget::filterImageByAveragePosition()
{
	// 初始化过滤结果，默认都不过滤
	std::vector<bool> filtered(m_LayerData.size(), false);

	if (m_LayerData.empty()) {
		return filtered;
	}

	// 第一步：收集所有图像的位置数据
	std::vector<int> allMinY1;  // 所有第1条线的最高点（最小Y值）
	std::vector<int> allMaxY6;  // 所有第6条线的最低点（最大Y值）

	for (size_t i = 0; i < m_LayerData.size(); ++i) {
		const auto& imageLayers = m_LayerData[i];

		// 检查是否有足够的层数据
		if (imageLayers.size() < 6) {
			filtered[i] = true;  // 层数不足，标记为过滤
			continue;
		}

		const auto& layer1 = imageLayers[0];  // 第1条线
		const auto& layer6 = imageLayers[5];  // 第6条线

		// 检查数据是否为空
		if (layer1.empty() || layer6.empty()) {
			filtered[i] = true;  // 数据为空，标记为过滤
			continue;
		}

		// 获取第1条线的最高点（最小Y值）
		int minY1 = *std::min_element(layer1.begin(), layer1.end());
		allMinY1.push_back(minY1);

		// 获取第6条线的最低点（最大Y值）
		int maxY6 = *std::max_element(layer6.begin(), layer6.end());
		allMaxY6.push_back(maxY6);
	}

	// 如果没有有效数据，直接返回
	if (allMinY1.empty() || allMaxY6.empty()) {
		qDebug() << "没有有效的分层数据，无法进行过滤";
		return filtered;
	}

	// 第二步：计算全局平均值 
	double sumMinY1 = std::accumulate(allMinY1.begin(), allMinY1.end(), 0.0);
	double avgMinY1 = sumMinY1 / allMinY1.size();

	double sumMaxY6 = std::accumulate(allMaxY6.begin(), allMaxY6.end(), 0.0);
	double avgMaxY6 = sumMaxY6 / allMaxY6.size();

	qDebug() << "全局平均值 - 第1条线最高点：" << avgMinY1
		<< "，第6条线最低点：" << avgMaxY6;

	// 第三步：根据偏离程度过滤图像
	const double threshold = 150.0;  // 阈值：150像素
	int filteredCount = 0;
	int validIdx = 0;  // 用于索引allMinY1和allMaxY6

	for (size_t i = 0; i < m_LayerData.size(); ++i) {
		// 如果已经被前面的检查过滤掉，跳过
		if (filtered[i]) {
			continue;
		}

		// 获取当前图像的数据
		int minY1 = allMinY1[validIdx];
		int maxY6 = allMaxY6[validIdx];
		validIdx++;

		// 计算偏离程度
		double deviation1 = std::abs(minY1 - avgMinY1);
		double deviation6 = std::abs(maxY6 - avgMaxY6);

		// 判断是否需要过滤
		if (deviation1 > threshold) {
			filtered[i] = true;
			filteredCount++;
			qDebug() << "图像" << i << "被过滤：第1条线最高点偏离=" << deviation1
				<< "px (值=" << minY1 << "，平均=" << avgMinY1 << ")";
		}
		else if (deviation6 > threshold) {
			filtered[i] = true;
			filteredCount++;
			qDebug() << "图像" << i << "被过滤：第6条线最低点偏离=" << deviation6
				<< "px (值=" << maxY6 << "，平均=" << avgMaxY6 << ")";
		}
	}

	qDebug() << "过滤完成：总图像数=" << m_LayerData.size()
		<< "，过滤图像数=" << filteredCount
		<< "，有效图像数=" << (m_LayerData.size() - filteredCount);

	return filtered;
}

void OCTAPrintWidget::UpdateScaleBar()
{
	if (!p_ScaleBar || m_GlobalScaleY <= 0)
	{
		if (p_ScaleBar)
			p_ScaleBar->setVisible(false);
		return;
	}

	// 计算图像在 label_eyePic 中的实际显示位置
	int labelWidth = ui.label_eyePic->width();
	int labelHeight = ui.label_eyePic->height();

	QSize originalSize = m_OriginalTIFFPixmap.size();
	if (originalSize.isEmpty())
	{
		if (p_ScaleBar)
			p_ScaleBar->setVisible(false);
		return;
	}
	p_ScaleBar->getRecord(m_Record);

	int scaledWidth = static_cast<int>(originalSize.width() * m_ScaleX);
	int scaledHeight = static_cast<int>(originalSize.height() * m_GlobalScaleY);

	// 计算水平偏移（居中显示）
	int horizontalOffset = (labelWidth - scaledWidth) / 2;
	horizontalOffset = qMax(0, horizontalOffset);

	// 计算垂直偏移
	double adjustedOffsetY = m_GlobalOffsetY;

	// 如果所有图像都被过滤（m_croppedImageHight == 0），图像上下居中显示
	if (m_croppedImageHight == 0)
	{
		adjustedOffsetY = (labelHeight - scaledHeight) / 2.0;  // 上下居中

		// 边界检查：如果图像超出控件，调整偏移量
		if (adjustedOffsetY < 0)
		{
			// 图像高度大于控件高度，顶部对齐
			adjustedOffsetY = 0;
		}
		else if (adjustedOffsetY + scaledHeight > labelHeight)
		{
			// 图像底部超出控件，底部对齐
			adjustedOffsetY = labelHeight - scaledHeight;
		}
	}
	else
	{
		bool hasTopBlackArea = (adjustedOffsetY > 0);
		bool hasBottomBlackArea = (adjustedOffsetY + scaledHeight < labelHeight);

		if (hasTopBlackArea && hasBottomBlackArea)
		{
			adjustedOffsetY = labelHeight - scaledHeight;
		}
		else if (hasBottomBlackArea)
		{
			adjustedOffsetY = labelHeight - scaledHeight;
		}
		else if (hasTopBlackArea)
		{
			adjustedOffsetY = 0;
		}
		// 如果图像超出控件，进行裁剪处理
		if (adjustedOffsetY < 0)
		{
			adjustedOffsetY = 0;
		}
		if (adjustedOffsetY + scaledHeight > labelHeight)
		{
			adjustedOffsetY = labelHeight - scaledHeight;
		}
	}

	// 图像左下角的坐标（相对于 label_eyePic）
	int imageBottomLeftX = horizontalOffset;
	int imageBottomLeftY = static_cast<int>(adjustedOffsetY + scaledHeight);

	// 边界检查：确保比例尺位置在控件范围内
	imageBottomLeftY = qBound(0, imageBottomLeftY, labelHeight);

	// 设置比例尺位置
	p_ScaleBar->setImagePositon(imageBottomLeftX, imageBottomLeftY);

	p_ScaleBar->updateScaleBar(m_GlobalScaleY, m_ScaleX);
	p_ScaleBar->setVisible(true);

	p_ScaleBar->setGeometry(0, 0, labelWidth, labelHeight);
	p_ScaleBar->raise();
}

void OCTAPrintWidget::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	if (p_ScaleBar)
	{
		int labelWidth = ui.label_eyePic->width();
		int labelHeight = ui.label_eyePic->height();

		p_ScaleBar->setGeometry(0, 0, labelWidth, labelHeight);
		UpdateScaleBar();
	}
}

// 竖线X坐标变化
void OCTAPrintWidget::slotDraggableLineXChanged(int x)
{
	if (m_isUpdatingFromExternal)
		return;  // 防止循环触发

	// 将label_eyePic竖线X坐标映射到label_enlarge竖线X坐标
	int xEnlarge = mapXEyePicToXEnlarge(x);

	// 更新label_enlarge中的竖线位置（不触发信号，避免循环）
	if (m_DraggableVerticalLineEnlarge && m_DraggableVerticalLineEnlarge->isVisible())
	{
		m_isUpdatingFromExternal = true;
		m_DraggableVerticalLineEnlarge->setLineX(xEnlarge);
		m_isUpdatingFromExternal = false;
	}
}

void OCTAPrintWidget::slotDraggableLineXChangedEnlarge(int x)
{
	if (m_isUpdatingFromExternal)
		return;  // 防止循环触发

	// 将label_enlarge竖线X坐标映射到label_eyePic竖线X坐标
	int xEyePic = mapXEnlargeToXEyePic(x);

	// 更新label_eyePic中的竖线位置（不触发信号，避免循环）
	if (m_DraggableVerticalLine && m_DraggableVerticalLine->isVisible())
	{
		m_isUpdatingFromExternal = true;
		m_DraggableVerticalLine->setLineX(xEyePic);
		m_isUpdatingFromExternal = false;
	}
}


//// label_enlarge竖线X坐标映射到label_eyePic竖线X坐标
//int OCTAPrintWidget::mapXEnlargeToXEyePic(int xEnlarge) const
//{
//	int enlargeWidth = ui.label_enlarge->width();   // label_enlarge宽度
//	int eyePicWidth = ui.label_eyePic->width();     // label_eyePic宽度 (487)
//
//	// 如果范围无效，返回中间位置
//	if (enlargeWidth <= 0)
//		return eyePicWidth / 2;
//
//	// 将label_enlarge的X坐标范围映射到label_eyePic的X坐标范围
//	double ratio = static_cast<double>(xEnlarge) / enlargeWidth;
//	int xEyePic = qRound(ratio * eyePicWidth);
//	return qBound(0, xEyePic, eyePicWidth);
//}
//
//// label_eyePic竖线X坐标映射到label_enlarge竖线X坐标
//int OCTAPrintWidget::mapXEyePicToXEnlarge(int xEyePic) const
//{
//	int enlargeWidth = ui.label_enlarge->width();   // label_enlarge宽度
//	int eyePicWidth = ui.label_eyePic->width();     // label_eyePic宽度 (487)
//
//	// 如果范围无效，返回中间位置
//	if (eyePicWidth <= 0)
//		return enlargeWidth / 2;
//
//	// 将label_eyePic的X坐标范围映射到label_enlarge的X坐标范围
//	double ratio = static_cast<double>(xEyePic) / eyePicWidth;
//	int xEnlarge = qRound(ratio * enlargeWidth);
//	return qBound(0, xEnlarge, enlargeWidth);
//}

// label_eyePic竖线X坐标映射到label_enlarge竖线X坐标
// label_eyePic竖线X坐标映射到label_enlarge竖线X坐标
int OCTAPrintWidget::mapXEyePicToXEnlarge(int xEyePic) const
{
	if (m_EnlargeOriginalImageWidth <= 0 || m_EyePicOriginalImageWidth <= 0)
	{
		// 如果原始宽度未设置，使用简单的比例映射
		int enlargeWidth = ui.label_enlarge->width();
		int eyePicWidth = ui.label_eyePic->width();
		if (enlargeWidth <= 0 || eyePicWidth <= 0)
			return 0;
		double ratio = static_cast<double>(xEyePic) / eyePicWidth;
		return qRound(ratio * enlargeWidth);
	}

	// 获取 label_eyePic 中图片的实际显示范围
	int eyePicImageWidth = m_EyePicImageDisplayRightX - m_EyePicImageDisplayLeftX;
	if (eyePicImageWidth <= 0)
		return 0;

	// 计算 label_eyePic 中对应 label_enlarge 原始图片宽度的映射范围
	double eyePicDisplayRatio = static_cast<double>(eyePicImageWidth) / m_EyePicOriginalImageWidth;
	int mappedDisplayWidth = qRound(m_EnlargeOriginalImageWidth * eyePicDisplayRatio);
	mappedDisplayWidth = qMin(mappedDisplayWidth, eyePicImageWidth);

	int centerOffset = (eyePicImageWidth - mappedDisplayWidth) / 2;
	int mappedMinX = m_EyePicImageDisplayLeftX + centerOffset;
	int mappedMaxX = mappedMinX + mappedDisplayWidth;

	// 将 xEyePic 转换为相对于映射范围的坐标
	int xInMappedRange = xEyePic - mappedMinX;

	// 边界保护：限制在映射范围内
	xInMappedRange = qBound(0, xInMappedRange, mappedDisplayWidth);

	// 获取 label_enlarge 中图像的实际显示范围
	int enlargeImageWidth = m_EnlargeImageDisplayRightX - m_EnlargeImageDisplayLeftX;
	if (enlargeImageWidth <= 0)
		return 0;

	// 计算比例：映射范围 -> label_enlarge 图像范围
	double ratio = static_cast<double>(xInMappedRange) / mappedDisplayWidth;

	// 映射到 label_enlarge 的图像显示范围内
	int xInEnlargeImage = qRound(ratio * enlargeImageWidth);
	int xEnlarge = m_EnlargeImageDisplayLeftX + xInEnlargeImage;

	// 边界保护
	return qBound(m_EnlargeImageDisplayLeftX, xEnlarge, m_EnlargeImageDisplayRightX);
}

// label_enlarge竖线X坐标映射到label_eyePic竖线X坐标
int OCTAPrintWidget::mapXEnlargeToXEyePic(int xEnlarge) const
{
	if (m_EnlargeOriginalImageWidth <= 0 || m_EyePicOriginalImageWidth <= 0)
	{
		// 如果原始宽度未设置，使用简单的比例映射
		int enlargeWidth = ui.label_enlarge->width();
		int eyePicWidth = ui.label_eyePic->width();
		if (enlargeWidth <= 0 || eyePicWidth <= 0)
			return 0;
		double ratio = static_cast<double>(xEnlarge) / enlargeWidth;
		return qRound(ratio * eyePicWidth);
	}

	// 获取 label_enlarge 中图像的实际显示范围
	int enlargeImageWidth = m_EnlargeImageDisplayRightX - m_EnlargeImageDisplayLeftX;
	if (enlargeImageWidth <= 0)
		return 0;

	// 将 xEnlarge 转换为相对于图像内部的坐标
	int xInEnlargeImage = xEnlarge - m_EnlargeImageDisplayLeftX;
	xInEnlargeImage = qBound(0, xInEnlargeImage, enlargeImageWidth);

	// 计算比例
	double ratio = static_cast<double>(xInEnlargeImage) / enlargeImageWidth;

	// 获取 label_eyePic 中图片的实际显示范围
	int eyePicImageWidth = m_EyePicImageDisplayRightX - m_EyePicImageDisplayLeftX;
	if (eyePicImageWidth <= 0)
		return 0;

	// 计算 label_eyePic 中对应 label_enlarge 原始图片宽度的映射范围
	double eyePicDisplayRatio = static_cast<double>(eyePicImageWidth) / m_EyePicOriginalImageWidth;
	int mappedDisplayWidth = qRound(m_EnlargeOriginalImageWidth * eyePicDisplayRatio);
	mappedDisplayWidth = qMin(mappedDisplayWidth, eyePicImageWidth);

	int centerOffset = (eyePicImageWidth - mappedDisplayWidth) / 2;
	int mappedMinX = m_EyePicImageDisplayLeftX + centerOffset;

	// 映射到 label_eyePic 的映射范围内
	int xInEyePicMappedRange = qRound(ratio * mappedDisplayWidth);
	int xEyePic = mappedMinX + xInEyePicMappedRange;

	// 边界保护：限制在映射范围内
	return qBound(mappedMinX, xEyePic, mappedMinX + mappedDisplayWidth);
}