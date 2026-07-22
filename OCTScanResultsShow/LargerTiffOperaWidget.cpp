#include "LargerTiffOperaWidget.h"
#include "ui_LargerTiffOperaWidget.h"

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPixmap>
#include <QGraphicsPixmapItem>
#include <QImageReader>
#include <QPainterPath>
#include <QDomDocument>
#include <QResizeEvent>
#include <QShortcut>

#include "VTKTiffOperaWidegt.h"
#include "ScaleBarWidget.h"

#include "tiff.h"
#include "tiffio.h"

#include "../DBControl/ExamItemManager.h"
#include "../DBControl/Common.h"
#include "../Common/Pubh/SettingInfo.h"
#include "../QtCommon/XmlCfgRecord.h"

#include "DraggableVerticalLineWidget.h"
#include "../ImageProcess/PicCommonUtil.h"
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>

static log4cplus::Logger g_octLogger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("OCTSystemCtrl"));

LargerTiffOperaWidget::LargerTiffOperaWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::LargerTiffOperaWidget())
	, p_Scene(nullptr)
	, m_type(3)
	, m_tiffPath("")
	, m_LayerFlag(false)
	, p_ScaleBar(nullptr)
	, m_originalImageHight(0)
	, m_isPixmapMode(false)
	, m_LargerTiffOperaWidgetVerticalLine(nullptr)// 初始化
	, m_isCrossMode(false)
	, m_crossRectColor(45, 153, 161)
	, m_crossLineColor(252, 91, 21)
	, m_verticalLineVisible(false)
	, m_hasVerticalLinePosition(false)
	, m_isCrossDualAxisMode(false)
	, m_cropRect(0, 0, 0, 0)
{
	ui->setupUi(this);

	InitWidget();

	// 设置 graphicsView 不接收键盘焦点，让键盘事件传递给父窗口
	ui->graphicsView->setFocusPolicy(Qt::NoFocus);

	// 快捷键触发右键菜单
	QShortcut* shortcutContextMenu = new QShortcut(QKeySequence("Ctrl+S"), this);
	connect(shortcutContextMenu, &QShortcut::activated, this, [this]() {
		QPoint centerPos(ui->graphicsView->viewport()->width() / 2,ui->graphicsView->viewport()->height() / 2);
		slotCustomContextMenuRequested(centerPos);
	});

	p_ScaleBar = new ScaleBarWidget(ui->graphicsView);
	p_ScaleBar->setVisible(false);
	p_ScaleBar->raise();

	ui->graphicsView->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui->graphicsView, &QGraphicsView::customContextMenuRequested,
		this, &LargerTiffOperaWidget::slotCustomContextMenuRequested);

	// 右键菜单
	m_contextMenu = new QMenu(this);
	// 菜单样式表
	m_contextMenu->setStyleSheet(
		"QMenu {"
		"   background-color: #2b2b2b;"
		"   border: 1px solid #3d3d3d;"
		"   border-radius: 4px;"
		"   padding: 4px;"
		"   font-size: 13px;"
		"   color: #e0e0e0;"
		"}"
		"QMenu::item {"
		"   padding: 6px 24px 6px 12px;"
		"   background-color: transparent;"
		"   border-radius: 3px;"
		"}"
		"QMenu::item:selected {"
		"   background-color: #2d99a1;"
		"   color: #ffffff;"
		"}"
		"QMenu::item:hover {"
		"   background-color: #37b6bd;"
		"   color: #ffffff;"
		"}"
		"QMenu::item:disabled {"
		"   color: #666666;"
		"}"
		// 分隔线样式
		"QMenu::separator {"
		"   height: 1px;"
		"   background-color: #4a4a4a;"
		"   margin: 4px 8px;"
		"}"
		// 菜单选择框indicator - 使用自定义图片
		"QMenu::indicator {"
		"   width: 16px;"
		"   height: 16px;"
		"   margin-left: 2px;"
		"   image: url(:/logo/resource/CheckBoxUnChecked.png);"
		"}"
		"QMenu::indicator:checked {"
		"   width: 16px;"
		"   height: 16px;"
		"   image: url(:/logo/resource/CheckBoxChecked.png);"
		"}"
		// 非checkable item的左边距补偿，让文字对齐
		"QMenu::icon {"
		"   width: 16px;"
		"   height: 16px;"
		"   margin-left: 2px;"
		"}"
	);
	m_addPrintAction = new QAction(tr("加入打印"), this);
	m_removePrintAction = new QAction(tr("移除打印"), this);
	m_contextMenu->addAction(m_addPrintAction);
	m_contextMenu->addAction(m_removePrintAction);
	m_clearPrintAction = new QAction(tr("清空当前打印"), this);	
	m_contextMenu->addAction(m_clearPrintAction);
	m_denoisingAction = new QAction(tr("去噪"), this);
	m_contextMenu->addAction(m_denoisingAction);
	m_separatorAction = new QAction(this);
	m_separatorAction->setSeparator(true);
	m_contextMenu->addAction(m_separatorAction);

	m_selectBoxAction = new QAction(tr("原图自适应"), this);
	m_selectBoxAction->setCheckable(true);           // 设置为可勾选
	m_selectBoxAction->setChecked(m_selectBoxChecked); // 初始状态
	m_contextMenu->addAction(m_selectBoxAction);
	connect(m_denoisingAction, &QAction::triggered, this, &LargerTiffOperaWidget::signalDenoising);
	connect(m_clearPrintAction, &QAction::triggered, this, &LargerTiffOperaWidget::signalClearAllPrint);
	connect(m_addPrintAction, &QAction::triggered, this, &LargerTiffOperaWidget::signalAddToPrint);
	connect(m_removePrintAction, &QAction::triggered, this, &LargerTiffOperaWidget::signalRemoveFromPrint);
	connect(m_selectBoxAction, &QAction::toggled, this, [this](bool checked) {
		m_selectBoxChecked = checked;
		emit signalSelectBoxChanged(checked);
		});

	// 创建竖线控件，父控件为graphicsView
	m_LargerTiffOperaWidgetVerticalLine = new DraggableVerticalLineWidget(ui->graphicsView);
	m_LargerTiffOperaWidgetVerticalLine->setLineColor(QColor(252, 91, 21));
	m_LargerTiffOperaWidgetVerticalLine->setLineVisible(false);  // 初始隐藏
	m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(false);
	m_LargerTiffOperaWidgetVerticalLine->setArrowDirection(DraggableVerticalLineWidget::NoArrow);
	m_LargerTiffOperaWidgetVerticalLine->raise();
	ui->label_name->setVisible(false);

	m_LargerTiffOperaWidgetVerticalLine->installEventFilter(this);
}

LargerTiffOperaWidget::~LargerTiffOperaWidget()
{
	if (p_ScaleBar)
	{
		delete p_ScaleBar;
		p_ScaleBar = nullptr;
	}
	delete ui;
}
void LargerTiffOperaWidget::ResetSelectBoxState(bool checked)
{
	m_selectBoxChecked = checked;
	if (m_selectBoxAction) {
		m_selectBoxAction->setChecked(checked);
	}
}
void LargerTiffOperaWidget::LoadTiff(const QString& path)
{
	bool isEnface = false;
	if (path.contains("enface")) {
		isEnface = true;
	}
	TIFF* oneTiff = TIFFOpen(path.toStdString().c_str(), "r");
	if (!oneTiff)
		return;

	int width, height = 0;
	TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);
	TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);
	m_originalImageHight = height;

	QImageReader reader(path);
	if (!reader.canRead())
		return;

	QImage image = reader.read();
	if (image.isNull())
		return;

	m_tiffPath = path;
	m_isPixmapMode = false;
	m_curPixmap = QPixmap();
	p_Scene->clear();
	if (m_mode == "cross") {
		setLabelVisible(true);
	}
	else {
		setLabelVisible(false);
	}
	switch (m_type)
	{
	case 1:
	{
		m_cropRect = cv::Rect(0, 0, 0, 0);
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		m_currentScaledPixmap = scaledPixmap;  // 保存scaledPixmap
		auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		p_Scene->setSceneRect(scaledPixmap.rect());
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		ui->graphicsView->viewport()->update();
	}
	break;
	case 2:
	{
		m_cropRect = cv::Rect(0, 0, 0, 0);
		double imageScaleWidth = 0.0;
		double imageScaleHeight = 0.0;
		auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		if (!examitem)
		{
			ExamItem item;
			imageScaleWidth = item.image_ratio_x;
			imageScaleHeight = item.image_ratio_y;
		}
		else
		{
			imageScaleWidth = examitem->image_ratio_x;
			imageScaleHeight = examitem->image_ratio_y;
		}
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		m_currentScaledPixmap = scaledPixmap;  // 保存scaledPixmap
		auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		p_Scene->setSceneRect(scaledPixmap.rect());
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		ui->graphicsView->viewport()->update();
	}
	break;
	case 3:
	{
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		m_currentScaledPixmap = scaledPixmap;  // 保存scaledPixmap
		if (isEnface) {
			m_cropRect = cv::Rect(0, 0, 0, 0);
			auto item = p_Scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			p_Scene->setSceneRect(scaledPixmap.rect());
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		}
		else {
			if (m_mode == "3D" || m_mode == "grid") {
				QString path3D;
				if (!path.contains("/snap/")) {
					path3D = path.left(path.size() - 10);
					if (path3D.endsWith("/denoising"))
					{
						path3D = path3D.left(path3D.size() - 10) + "/original";
					}
				}
				else {
					path3D = QFileInfo(path).absolutePath();
				}
				QDir dir(path3D);
				if (!dir.exists()) {
					qDebug() << "不存在路径";
				}

				// 设置过滤器：只列举文件（不包含目录），扩展名为 .tiff 或 .tif（不区分大小写）
				QStringList filters;
				filters << "*.tiff" << "*.tif";
				dir.setNameFilters(filters);
				dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);
				QPixmap pmCal;
				if (!path.contains("/snap/")) {
					// 获取文件列表
					QFileInfoList fileList = dir.entryInfoList();
					int tiffTotals = fileList.size();
					QString path3DCal = path3D + "/" + QString::number(tiffTotals / 2).rightJustified(4, '0') + ".tiff";
					QImageReader reader(path3DCal);
					if (!reader.canRead())
						return;

					QImage imageCal = reader.read();
					if (imageCal.isNull())
						return;
					pmCal = QPixmap::fromImage(imageCal);
				}
				else {
					pmCal = QPixmap::fromImage(image);
				}
				QPixmap scaledPixmapCal = pmCal.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
				cv::Mat averagedMatCal = QPixmapToMat(scaledPixmapCal);
				cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
				if (m_3DAveragedRect == cv::Rect(0, 0, 0, 0)) {
					m_3DAveragedRect = PicCommonUtil::getPicCriticalArea(averagedMatCal, 0);
				}
				cv::Rect averagedRect = PicCommonUtil::getPicCriticalArea(averagedMatCal, 0, m_3DAveragedRect);
				if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
					if (averagedRect.x < 0 || averagedRect.y < 0 ||
						averagedRect.x + averagedRect.width > averagedMat.cols ||
						averagedRect.y + averagedRect.height > averagedMat.rows) {
						LOG4CPLUS_ERROR(g_octLogger, "averagedRect.x + averagedRect.width:" << averagedRect.x + averagedRect.width <<"averagedMat.cols:" 
							<< averagedMat.cols << "averagedRect.y + averagedRect.height:" << averagedRect.y + averagedRect.height << "averagedMat.rows:"
						<< averagedMat.rows);
					}
					else {
						cv::Mat croppedMat = averagedMat(averagedRect).clone();
						QPixmap croppedPixmap = MatToQPixmap(croppedMat);
						auto item = p_Scene->addPixmap(croppedPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(croppedPixmap.rect());
					}
					m_cropRect = averagedRect;
				}
				else {
					m_cropRect = cv::Rect(0, 0, 0, 0);
					auto item = p_Scene->addPixmap(scaledPixmap);
					item->setTransformationMode(Qt::SmoothTransformation);
					p_Scene->setSceneRect(scaledPixmap.rect());
				}
			}
			else
			{
				if (m_isCrossDualAxisMode) {
					cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
					cv::Rect averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
					if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
						m_cropRect = averagedRect;
						cv::Mat croppedMat = averagedMat(averagedRect).clone();
						QPixmap croppedPixmap = MatToQPixmap(croppedMat);
						auto item = p_Scene->addPixmap(croppedPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(croppedPixmap.rect());
					}
					else {
						m_cropRect = cv::Rect(0, 0, 0, 0);
						auto item = p_Scene->addPixmap(scaledPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(scaledPixmap.rect());
					}
				}
				else {
					m_cropRect = cv::Rect(0, 0, 0, 0);
					auto item = p_Scene->addPixmap(scaledPixmap);
					item->setTransformationMode(Qt::SmoothTransformation);
					p_Scene->setSceneRect(scaledPixmap.rect());
				}

			}
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::IgnoreAspectRatio);
		}	
		
		ui->graphicsView->viewport()->update();
	}
	break;
	default:
		break;
	}

	ui->graphicsView->setTransformationAnchor(QGraphicsView::NoAnchor);
	ui->graphicsView->setRenderHint(QPainter::Antialiasing, true);
	ui->graphicsView->setRenderHint(QPainter::SmoothPixmapTransform, true);
	ui->graphicsView->setAlignment(Qt::AlignBottom);
	if (m_mode == "cross") {
		// 获取当前显示的 pixmap
		QList<QGraphicsItem*> items = p_Scene->items();
		for (QGraphicsItem* item : items) {
			if (item->type() == QGraphicsPixmapItem::Type) {
				QGraphicsPixmapItem* pixmapItem = static_cast<QGraphicsPixmapItem*>(item);
				QPixmap displayedPixmap = pixmapItem->pixmap();
				if (!displayedPixmap.isNull()) {
					painImageRect(displayedPixmap, QColor());
				}
				break;
			}
		}
		setLabelVisible(true);
	}
	UpdateScaleBar();
	//UpdateVerticalLinePosition();  // 更新竖线位置和范围
	setupVerticalLineRange();
	
}

void LargerTiffOperaWidget::SetMode(const QString mode)
{
	m_mode = mode;
}
void LargerTiffOperaWidget::painImageRect(QPixmap& scaledPixmap, const QColor& rectColor)
{
	QRectF imageRect;
	if (imageRect.isNull())
	{
		imageRect = scaledPixmap.rect();
	}
	QColor finalRectColor;
	if (m_mode == "cross") {
		finalRectColor = m_crossRectColor;
	}
	else {
		finalRectColor = rectColor;
	}
	if (m_mode == "cross") {
		if (finalRectColor == QColor(45, 153, 161)) {
			setLabelName("X");
		}
		else if (m_crossRectColor == QColor(252, 91, 21)) {
			setLabelName("Y");
		}
	}
	return;
	// 创建矩形
	QPen pen(finalRectColor);
	pen.setWidth(3);
	// 删除所有旧的矩形项
	QList<QGraphicsItem*> items = p_Scene->items();
	for (QGraphicsItem* item : items) {
		if (item->type() == QGraphicsRectItem::Type) {
			p_Scene->removeItem(item);
			delete item;
		}
	}

	// 创建新矩形
	QGraphicsRectItem* rectItem = p_Scene->addRect(imageRect, pen, Qt::NoBrush);
	rectItem->setZValue(1000);

	// 显示竖线控件并更新位置
	if (m_LargerTiffOperaWidgetVerticalLine)
	{
		int displayedWidth = scaledPixmap.width();
		int displayedHeight = scaledPixmap.height();
		int viewportWidth = ui->graphicsView->viewport()->width();
		int viewportHeight = ui->graphicsView->viewport()->height();

		if (viewportWidth > 0 && viewportHeight > 0 && displayedWidth > 0 && displayedHeight > 0)
		{
			int offsetX = (viewportWidth - displayedWidth) / 2;
			int offsetY = (viewportHeight - displayedHeight) / 2;

			double currentRatio = 0.5;  // 默认中心
			if (m_hasVerticalLinePosition) {
				int oldMinX = m_LargerTiffOperaWidgetVerticalLine->getMinX();
				int oldMaxX = m_LargerTiffOperaWidgetVerticalLine->getMaxX();
				int currentX = m_LargerTiffOperaWidgetVerticalLine->getLineX();
				if (oldMaxX > oldMinX) {
					currentRatio = static_cast<double>(currentX - oldMinX) / (oldMaxX - oldMinX);
					currentRatio = qBound(0.0, currentRatio, 1.0);
				}
			}

			m_LargerTiffOperaWidgetVerticalLine->setGeometry(0, 0, viewportWidth, viewportHeight);
			if (m_mode == "cross") {
				m_LargerTiffOperaWidgetVerticalLine->setLineColor(m_crossLineColor);
			}
			else {
				m_LargerTiffOperaWidgetVerticalLine->setLineColor(QColor(252, 91, 21));
			}
			m_LargerTiffOperaWidgetVerticalLine->setXRange(offsetX, offsetX + displayedWidth);
			m_LargerTiffOperaWidgetVerticalLine->setYRange(offsetY, offsetY + displayedHeight);

			int newX = offsetX + static_cast<int>(currentRatio * displayedWidth);
			newX = qBound(offsetX, newX, offsetX + displayedWidth);
			m_LargerTiffOperaWidgetVerticalLine->setLineX(newX);
			m_hasVerticalLinePosition = true;

			// 启用拖动和显示
			m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(true);
			m_LargerTiffOperaWidgetVerticalLine->setLineVisible(m_verticalLineVisible);

			// 确保竖线在最上层
			m_LargerTiffOperaWidgetVerticalLine->raise();
		}
	}
}

void LargerTiffOperaWidget::LoadPixmap(const QPixmap& pixmap,bool isCrop)
{
	if (pixmap.isNull())
		return;

	int width = pixmap.width();
	int height = pixmap.height();
	m_originalImageHight = height;
	m_tiffPath = QString("averaged_pixmap");		// 虚拟路径标识
	m_curPixmap = pixmap;
	m_isPixmapMode = true;
	p_Scene->clear();

	//if (m_rectItem)
	//{
	//	//p_Scene->removeItem(m_rectItem);
	//	delete m_rectItem;
	//	m_rectItem = nullptr;
	//}

	switch (m_type)
	{
	case 1:
	{
		m_cropRect = cv::Rect(0, 0, 0, 0);
		QPixmap scaledPixmap;
		scaledPixmap = pixmap.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		m_currentScaledPixmap = scaledPixmap;
		p_Scene->setSceneRect(scaledPixmap.rect());
		if (m_mode == "cross") {
			painImageRect(scaledPixmap, QColor(45, 153, 161));
		}
		auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		ui->graphicsView->viewport()->update();
	}
	break;
	case 2:
	{
		m_cropRect = cv::Rect(0, 0, 0, 0);
		double imageScaleWidth = 0.0;
		double imageScaleHeight = 0.0;
		auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		if (!examitem)
		{
			ExamItem item;
			imageScaleWidth = item.image_ratio_x;
			imageScaleHeight = item.image_ratio_y;
		}
		else
		{
			imageScaleWidth = examitem->image_ratio_x;
			imageScaleHeight = examitem->image_ratio_y;
		}
		QPixmap scaledPixmap = pixmap.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		p_Scene->setSceneRect(scaledPixmap.rect());
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		ui->graphicsView->viewport()->update();
	}
	break;
	case 3:
	{
		QPixmap scaledPixmap = pixmap.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		m_currentScaledPixmap = scaledPixmap;
		cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
		cv::Rect averagedRect;
		if (m_mode == "single"&& isCrop) {
			if (m_singleAveragedRect == cv::Rect(0, 0, 0, 0)) {
				m_singleAveragedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
			}
			averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0, m_singleAveragedRect);
		}
		else{
			averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
		}
		
		if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
			cv::Mat croppedMat = averagedMat(averagedRect).clone();
			QPixmap croppedPixmap = MatToQPixmap(croppedMat);
			auto item = p_Scene->addPixmap(croppedPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			p_Scene->setSceneRect(croppedPixmap.rect());
			if (isCrop) {
				m_cropRect = averagedRect;
			}
			else {
				if (m_LayerFlag)
				{
					SetLayerLine(m_rawLayerLine);
				}
			}
		}
		else {
			m_cropRect = cv::Rect(0, 0, 0, 0);
			auto item = p_Scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			p_Scene->setSceneRect(scaledPixmap.rect());
		}
		/*auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		p_Scene->setSceneRect(scaledPixmap.rect());*/
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::IgnoreAspectRatio);
		ui->graphicsView->viewport()->update();
	}
	break;
	default:
		break;
	}
	if (m_mode == "cross") {
		// 获取当前显示的 pixmap
		QList<QGraphicsItem*> items = p_Scene->items();
		for (QGraphicsItem* item : items) {
			if (item->type() == QGraphicsPixmapItem::Type) {
				QGraphicsPixmapItem* pixmapItem = static_cast<QGraphicsPixmapItem*>(item);
				QPixmap displayedPixmap = pixmapItem->pixmap();
				if (!displayedPixmap.isNull()) {
					painImageRect(displayedPixmap, QColor());
				}
				break;
			}
		}
		setLabelVisible(true);
	}
	ui->graphicsView->setTransformationAnchor(QGraphicsView::NoAnchor);
	ui->graphicsView->setRenderHint(QPainter::Antialiasing, true);
	ui->graphicsView->setRenderHint(QPainter::SmoothPixmapTransform, true);
	ui->graphicsView->setAlignment(Qt::AlignBottom);

	UpdateScaleBar();
	UpdateVerticalLinePosition();
	
}

void LargerTiffOperaWidget::RemoveTiff()
{
	p_Scene->clear();
	m_cropRect = cv::Rect(0, 0, 0, 0);
	if (p_ScaleBar)
	{
		p_ScaleBar->setVisible(false);
	}
	m_originalImageHight = 0;
	m_currentScaledPixmap = QPixmap();  // 清空
	m_3DAveragedRect = cv::Rect(0, 0, 0, 0);
	m_rawLayerLine.clear();             
	//m_LayerLine.clear();                
	if (m_LargerTiffOperaWidgetVerticalLine)
	{
		m_LargerTiffOperaWidgetVerticalLine->setLineVisible(false);
		m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(false);
	}
	setLabelVisible(false);
	ResetSelectBoxState(false);
}

void LargerTiffOperaWidget::SetTiffShowType(int type, ExamRecord record,QString path)
{
	m_type = type;
	m_Record = record;
	bool isEnface = false;
	if (path.contains("enface")) {
		isEnface = true;
	}
	// 如果是Pixmap模式（平均模式），使用保存的pixmap重新应用缩放
	if (m_isPixmapMode && !m_curPixmap.isNull())
	{
		int width = m_curPixmap.width();
		int height = m_curPixmap.height();
		p_Scene->clear();

		switch (type)
		{
		case 1:
		{
			m_cropRect = cv::Rect(0, 0, 0, 0);
			QPixmap scaledPixmap = m_curPixmap.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
			if (m_mode == "cross") {
				painImageRect(scaledPixmap, QColor(45, 153, 161));
			}
			auto item = p_Scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			p_Scene->setSceneRect(scaledPixmap.rect());
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
			ui->graphicsView->viewport()->update();
		}
		break;
		case 2:
		{
			m_cropRect = cv::Rect(0, 0, 0, 0);
			double imageScaleWidth = 0.0;
			double imageScaleHeight = 0.0;
			auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
			if (!examitem)
			{
				ExamItem item;
				imageScaleWidth = item.image_ratio_x;
				imageScaleHeight = item.image_ratio_y;
			}
			else
			{
				imageScaleWidth = examitem->image_ratio_x;
				imageScaleHeight = examitem->image_ratio_y;
			}
			QPixmap scaledPixmap = m_curPixmap.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);			
			auto item = p_Scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			p_Scene->setSceneRect(scaledPixmap.rect());
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
			ui->graphicsView->viewport()->update();
		}
		break;
		case 3:
		{
			QPixmap scaledPixmap = m_curPixmap.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
			if (isEnface)
			{
				m_cropRect = cv::Rect(0, 0, 0, 0);
				auto item = p_Scene->addPixmap(scaledPixmap);
				item->setTransformationMode(Qt::SmoothTransformation);
				p_Scene->setSceneRect(scaledPixmap.rect());
			}
			else {
				cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
				cv::Rect averagedRect;
				if (m_mode == "single") {
					if (m_singleAveragedRect == cv::Rect(0, 0, 0, 0)) {
						m_singleAveragedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
					}
					averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0, m_singleAveragedRect);
					m_cropRect = averagedRect;
				}
				else {
					averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
					m_cropRect = averagedRect;
				}
				if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
					cv::Mat croppedMat = averagedMat(averagedRect).clone();
					QPixmap croppedPixmap = MatToQPixmap(croppedMat);
					auto item = p_Scene->addPixmap(croppedPixmap);
					item->setTransformationMode(Qt::SmoothTransformation);
					p_Scene->setSceneRect(croppedPixmap.rect());
				}
				else {
					m_cropRect = cv::Rect(0, 0, 0, 0);
					auto item = p_Scene->addPixmap(scaledPixmap);
					item->setTransformationMode(Qt::SmoothTransformation);
					p_Scene->setSceneRect(scaledPixmap.rect());
				}
			}
			
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::IgnoreAspectRatio);
			ui->graphicsView->viewport()->update();
		}
		break;
		default:
			break;
		}

		UpdateScaleBar();

		//是否绘制分层线
		if (m_LayerFlag)
		{
			SetLayerLine(m_rawLayerLine);
		}
		if (m_mode == "cross") {
			QList<QGraphicsItem*> items = p_Scene->items();
			for (QGraphicsItem* item : items) {
				if (item->type() == QGraphicsPixmapItem::Type) {
					QGraphicsPixmapItem* pixmapItem = static_cast<QGraphicsPixmapItem*>(item);
					QPixmap displayedPixmap = pixmapItem->pixmap();
					if (!displayedPixmap.isNull()) {
						painImageRect(displayedPixmap, QColor());
					}
					break;
				}
			}
	}
		return;
	}

	TIFF* oneTiff = TIFFOpen(m_tiffPath.toStdString().c_str(), "r");
	if (!oneTiff)
		return;

	//获取图片分辨率的宽高
	int width, height = 0;
	TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);
	TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);
	m_originalImageHight = height;

	QImageReader reader(m_tiffPath);
	if (!reader.canRead())
		return;
	QImage image = reader.read();
	if (image.isNull())
		return;

	p_Scene->clear();

	switch (type)
	{
	case 1:
	{
		//等比缩放
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		p_Scene->setSceneRect(scaledPixmap.rect());
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		ui->graphicsView->viewport()->update();
		//m_LargerTiffOperaWidgetVerticalLine->show();
		//UpdateVerticalLinePosition();  // 添加：更新竖线位置和范围
	}
	break;
	case 2:
	{
		//m_LargerTiffOperaWidgetVerticalLine->hide();
		//物理缩放
		double imageScaleWidth = 0.0;
		double imageScaleHeight = 0.0;
		auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		if (!examitem)
		{
			ExamItem item;
			imageScaleWidth = item.image_ratio_x;
			imageScaleHeight = item.image_ratio_y;
		}
		else
		{
			imageScaleWidth = examitem->image_ratio_x;
			imageScaleHeight = examitem->image_ratio_y;
		}
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto item = p_Scene->addPixmap(scaledPixmap);
		item->setTransformationMode(Qt::SmoothTransformation);
		p_Scene->setSceneRect(scaledPixmap.rect());
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		ui->graphicsView->viewport()->update();
		//UpdateVerticalLinePosition();  // 更新竖线位置和范围

	}
	break;
	case 3:
	{
		//自适应缩放
		//m_LargerTiffOperaWidgetVerticalLine->hide();
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		if (isEnface) {
			auto item = p_Scene->addPixmap(scaledPixmap);
			item->setTransformationMode(Qt::SmoothTransformation);
			p_Scene->setSceneRect(scaledPixmap.rect());
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		}
		else {
			if (m_mode == "3D" || m_mode == "grid") {
				cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
				cv::Rect averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0, m_3DAveragedRect);
				if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
					cv::Mat croppedMat = averagedMat(averagedRect).clone();
					QPixmap croppedPixmap = MatToQPixmap(croppedMat);
					auto item = p_Scene->addPixmap(croppedPixmap);
					item->setTransformationMode(Qt::SmoothTransformation);
					p_Scene->setSceneRect(croppedPixmap.rect());
				}
				else {
					cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
					cv::Rect averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
					if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
						cv::Mat croppedMat = averagedMat(averagedRect).clone();
						QPixmap croppedPixmap = MatToQPixmap(croppedMat);
						auto item = p_Scene->addPixmap(croppedPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(croppedPixmap.rect());
					}
					else {
						auto item = p_Scene->addPixmap(scaledPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(scaledPixmap.rect());
					}
				}
			}
			else
			{
				if (m_isCrossDualAxisMode) {
					cv::Mat averagedMat = QPixmapToMat(scaledPixmap);
					cv::Rect averagedRect = PicCommonUtil::getPicCriticalArea(averagedMat, 0);
					if (averagedRect.width > 0 && averagedRect.height > 0 && !m_selectBoxChecked) {
						cv::Mat croppedMat = averagedMat(averagedRect).clone();
						QPixmap croppedPixmap = MatToQPixmap(croppedMat);
						auto item = p_Scene->addPixmap(croppedPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(croppedPixmap.rect());
					}
					else {
						auto item = p_Scene->addPixmap(scaledPixmap);
						item->setTransformationMode(Qt::SmoothTransformation);
						p_Scene->setSceneRect(scaledPixmap.rect());
					}
				}
				else {
					auto item = p_Scene->addPixmap(scaledPixmap);
					item->setTransformationMode(Qt::SmoothTransformation);
					p_Scene->setSceneRect(scaledPixmap.rect());
				}
			}
			ui->graphicsView->setScene(p_Scene);
			ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::IgnoreAspectRatio);
		}
		ui->graphicsView->viewport()->update();
	}
	break;
	default:
		break;
	}
	if (m_mode == "cross") {
		// 获取当前显示的 pixmap
		QList<QGraphicsItem*> items = p_Scene->items();
		for (QGraphicsItem* item : items) {
			if (item->type() == QGraphicsPixmapItem::Type) {
				QGraphicsPixmapItem* pixmapItem = static_cast<QGraphicsPixmapItem*>(item);
				QPixmap displayedPixmap = pixmapItem->pixmap();
				if (!displayedPixmap.isNull()) {
					painImageRect(displayedPixmap, QColor());
				}
				break;
			}
		}
	}
	UpdateScaleBar();
	UpdateVerticalLinePosition();  // 更新竖线位置

	//是否绘制分层线
	if (m_LayerFlag)
	{
		SetLayerLine(m_rawLayerLine);
	}
}

void LargerTiffOperaWidget::SetRecord(ExamRecord record)
{
	m_Record = record;
}

void LargerTiffOperaWidget::SetLayerLine(std::vector<std::vector<int>> layerLine)
{
#if 0
	QList<QColor> lineColor = {
		Qt::red, Qt::green, Qt::blue,
		Qt::yellow, Qt::cyan, Qt::magenta
	};

	QString s = "D:/base/202505/420/001/original/0000.tif";

	TIFF* LeftOneTiff = TIFFOpen(s.toStdString().c_str(), "r");
	if (!LeftOneTiff)
		return;
	int LeftWidth, LeftHeight = 0;
	TIFFGetField(LeftOneTiff, TIFFTAG_IMAGEWIDTH, &LeftWidth);
	TIFFGetField(LeftOneTiff, TIFFTAG_IMAGELENGTH, &LeftHeight);

	//绘制六条线
	for (int i = 0; i < layerLine.size(); i++)
	{
		QPainterPath path;
		//移动值第一个点
		path.moveTo(0, layerLine[i][0]);
		for (int j = 1;j < layerLine[i].size();j++)
		{
			path.lineTo(j, layerLine[i][j]);
		}

		// 创建路径项并设置颜色
		auto Item = p_Scene->addPath(path);
		QPen pen(lineColor[i]);
		pen.setWidth(2);  // 设置线宽
		Item->setPen(pen);
	}

	// 将场景设置到视图
	ui->graphicsView->setScene(p_Scene);

	// 适应视图大小
	ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
#endif

	m_rawLayerLine = layerLine;
	if (layerLine.empty())
		return;
	// 自适应裁剪模式下，先校正分层线坐标 
	std::vector<std::vector<int>> displayData = layerLine;
	if (m_type == 3 && m_cropRect.width > 0 && m_cropRect.height > 0)
	{
		displayData = AdjustLayerLineForCrop(layerLine);
	}
	//m_LayerLine = displayData;
	//获取颜色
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


	//清除分层线item
	ClearLayerLine();

	//double scaleX = 1.0;
	//double scaleY = 1.0;

	//if (m_type == 2) { // 物理缩放模式
	//	auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	//	if (!examitem) {
	//		ExamItem item;
	//		scaleX = item.image_ratio_x;
	//		scaleY = item.image_ratio_y;
	//	}
	//	else {
	//		scaleX = examitem->image_ratio_x;
	//		scaleY = examitem->image_ratio_y;
	//	}
	//}

	//绘制分层线
	
	for (int i = 0; i < displayData.size(); i++)
	{
		QPainterPath Path;
		Path.moveTo(0, displayData[i][0]);
		for (int j = 1; j< displayData[i].size();j++)
		{
			Path.lineTo(j, displayData[i][j]);
		}
		auto Item = p_Scene->addPath(Path);
		QPen pen(lineColor[i]);
		pen.setWidth(2);
		Item->setPen(pen);
	}
	//for (int i = 0; i < layerLine.size(); i++) {
	//	QPainterPath Path;
	//	if (layerLine[i].empty()) continue;

	//	// 应用缩放到坐标
	//	Path.moveTo(0 * scaleX, layerLine[i][0] * scaleY);
	//	for (int j = 1; j < layerLine[i].size(); j++) {
	//		Path.lineTo(j * scaleX, layerLine[i][j] * scaleY);
	//	}

	//	auto Item = p_Scene->addPath(Path);
	//	QPen pen(lineColor[i]);
	//	pen.setWidth(2);
	//	Item->setPen(pen);
	//}

	m_LayerFlag = true;


	switch (m_type)
	{
	case 1:
	{
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
	}
		break;
	case 2:
	{
		TIFF* oneTiff = TIFFOpen(m_tiffPath.toStdString().c_str(), "r");
		if (!oneTiff)
			return;

		//获取图片分辨率的宽高
		int width, height = 0;
		TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);
		TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);
		TIFFClose(oneTiff);

		QImageReader reader(m_tiffPath);
		if (!reader.canRead())
			return;
		QImage image = reader.read();
		if (image.isNull())
			return;
		double imageScaleWidth = 0.0;
		double imageScaleHeight = 0.0;
		auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		if (!examitem)
		{
			ExamItem item;
			imageScaleWidth = item.image_ratio_x;
			imageScaleHeight = item.image_ratio_y;
		}
		else
		{
			imageScaleWidth = examitem->image_ratio_x;
			imageScaleHeight = examitem->image_ratio_y;
		}
		QPixmap pm = QPixmap::fromImage(image);
		QPixmap scaledPixmap = pm.scaled(width * imageScaleWidth, height * imageScaleHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		//auto item = p_Scene->addPixmap(scaledPixmap);
		//item->setTransformationMode(Qt::SmoothTransformation);
		//===========================================
		p_Scene->clear();
		auto imageItem = p_Scene->addPixmap(scaledPixmap);
		imageItem->setTransformationMode(Qt::SmoothTransformation);
		//===========================================
		p_Scene->setSceneRect(scaledPixmap.rect());
		//-------------------------------------------
		for (int i = 0; i < layerLine.size(); i++) {
			QPainterPath Path;
			if (layerLine[i].empty()) continue;

			Path.moveTo(0 * imageScaleWidth, layerLine[i][0] * imageScaleHeight);
			for (int j = 1; j < layerLine[i].size(); j++) {
				Path.lineTo(j * imageScaleWidth, layerLine[i][j] * imageScaleHeight);
			}

			auto Item = p_Scene->addPath(Path);
			QPen pen(lineColor[i]);
			pen.setCosmetic(true);
			Item->setPen(pen);
		}
		//-------------------------------------------
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
	}
		break;
	case 3:
	{
		ui->graphicsView->setScene(p_Scene);
		ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::IgnoreAspectRatio);
	}
		break;
	default:
		break;
	}

	UpdateScaleBar();

	//ui->graphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
}

void LargerTiffOperaWidget::ClearLayerLine()
{
	m_LayerFlag = false;
	/*m_rawLayerLine.clear();   
	m_LayerLine.clear();      */
	auto items = p_Scene->items();
	for (auto& item : items)
	{
		if (item->type() == QGraphicsPathItem::Type)
		{
			p_Scene->removeItem(item);
			delete item;
			item = nullptr;
		}
	}
}

bool LargerTiffOperaWidget::eventFilter(QObject* obj, QEvent* event)
{
	// ---------- 竖线控件上的右键弹出菜单 ----------
	if (obj == m_LargerTiffOperaWidgetVerticalLine)
	{
		if (event->type() == QEvent::MouseButtonPress)
		{
			QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
			if (mouseEvent->button() == Qt::RightButton)
			{
				if (m_contextMenu)
					m_contextMenu->exec(mouseEvent->globalPosition().toPoint());
				return true;   // 拦截右键，防止竖线控件继续处理
			}
		}
		return false;   // 左键等其他事件不拦截，保证拖动正常
	}

	// 原有逻辑：滚轮事件拦截
	if (event->type() == QEvent::Wheel)
	{
		return true;
	}
	return false;
}

void LargerTiffOperaWidget::InitWidget()
{
	p_Scene = new QGraphicsScene(this);
	p_Scene->setBackgroundBrush(QColor(0, 0, 0));
	ui->graphicsView->setScene(p_Scene);

	ui->graphicsView->viewport()->installEventFilter(this);
}

void LargerTiffOperaWidget::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	if (p_ScaleBar)
	{
		p_ScaleBar->setGeometry(ui->graphicsView->geometry());
		UpdateScaleBar();
	}
	UpdateVerticalLinePosition();  // 窗口大小改变时更新竖线位置
}

void LargerTiffOperaWidget::UpdateScaleBar()
{
	if (!p_ScaleBar || m_originalImageHight <= 0)
	{
		if (p_ScaleBar)
		{
			p_ScaleBar->setVisible(false);
		}
		return;
	}

	int viewportHeight = ui->graphicsView->viewport()->height();
	int viewportWidth = ui->graphicsView->viewport()->width();
	if (viewportHeight <= 0 || viewportWidth <= 0)
	{
		p_ScaleBar->setVisible(false);
		return;
	}
	p_ScaleBar->getRecord(m_Record);
	
	//double verticalScaleRatio = static_cast<double>(viewportHeight) / m_originalImageHight;
	double verticalScaleRatio = 1.0;
	double horizontalScaleRatio = 1.0;

	// 计算图像的实际位置，用mapFromSence将sence坐标转化为viewport的坐标
	if (p_Scene && !p_Scene->sceneRect().isEmpty())
	{
		QRectF sceneRect = p_Scene->sceneRect();

		// 获取sceneRect在viewport中的实际显示尺寸
		QPointF topleft = ui->graphicsView->mapFromScene(sceneRect.topLeft());
		QPointF bottomRight = ui->graphicsView->mapFromScene(sceneRect.bottomRight());

		// 计算sceneRect在viewport中的实际显示高度
		double displayedSenceHight = qAbs(bottomRight.y() - topleft.y());
		double displayedSenceWidth = qAbs(bottomRight.x() - topleft.x());

		switch (m_type)
		{
		case 1: // 等比缩放模式
		{
			verticalScaleRatio = displayedSenceHight / sceneRect.height();
			horizontalScaleRatio = displayedSenceWidth / sceneRect.width();
		}
		break;
		case 2: // 物理缩放模式
		{
			double imageScaleHeight = 1.0;
			double imageScaleWidth = 1.0;
			auto examitem = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
			if (examitem)
			{
				imageScaleHeight = examitem->image_ratio_y;
				imageScaleWidth = examitem->image_ratio_x;
			}
			else
			{
				ExamItem item;
				imageScaleHeight = item.image_ratio_y;
				imageScaleWidth = item.image_ratio_x;
			}
			verticalScaleRatio = displayedSenceHight / sceneRect.height();
			horizontalScaleRatio = displayedSenceWidth / sceneRect.width();
		}
		break;
		case 3: // 自适应缩放模式
		{
			//verticalScaleRatio = static_cast<double>(viewportHeight) / m_originalImageHight;
			// 自适应缩放：图像填满整个 viewport，使用 sceneRect 的实际显示高度
			// 获取 sceneRect 在 viewport 中的实际显示尺寸
			QPointF topLeft = ui->graphicsView->mapFromScene(sceneRect.topLeft());
			QPointF bottomRight = ui->graphicsView->mapFromScene(sceneRect.bottomRight());

			// 计算 sceneRect 在 viewport 中的实际显示高度
			double displayedSceneHeight = qAbs(bottomRight.y() - topLeft.y());
			double displayedSceneWidth = qAbs(bottomRight.x() - topLeft.x());

			// 使用实际显示高度计算缩放比例
			verticalScaleRatio = displayedSceneHeight / sceneRect.height();
			horizontalScaleRatio = displayedSceneWidth / sceneRect.width();

			// 计算图像左下角位置（相对于 viewport）
			QPointF senceBottomleft = QPointF(sceneRect.left(), sceneRect.bottom());
			QPointF viewportBottomleft = ui->graphicsView->mapFromScene(senceBottomleft);
			QPoint viewportPos = ui->graphicsView->viewport()->pos();

			// 修正位置计算：确保在 viewport 范围内
			int imageBottonLeftX = viewportPos.x() + viewportBottomleft.x();
			int imageBottonLeftY = viewportPos.y() + viewportBottomleft.y();

			// 边界检查：确保比例尺起点在 viewport 范围内
			// 为比例尺预留空间（MARGIN + 水平长度）
			int scaleBarMargin = 10; // MARGIN
			int estimatedScaleBarWidth = 100; // 估算的比例尺宽度（可以根据实际计算）

			// 如果左下角位置太靠左，调整到合适位置
			if (imageBottonLeftX < scaleBarMargin + estimatedScaleBarWidth)
			{
				imageBottonLeftX = scaleBarMargin + estimatedScaleBarWidth;
			}
			// 如果左下角位置太靠右，调整到合适位置
			else if (imageBottonLeftX + estimatedScaleBarWidth > viewportWidth)
			{
				imageBottonLeftX = viewportWidth - estimatedScaleBarWidth - scaleBarMargin;
			}

			// 确保 Y 坐标在 viewport 范围内
			imageBottonLeftY = qBound(viewportPos.y(), imageBottonLeftY, viewportPos.y() + viewportHeight);

			p_ScaleBar->setImagePositon(imageBottonLeftX, imageBottonLeftY);
		}
		break;
		default:
			verticalScaleRatio = static_cast<double>(viewportHeight) / m_originalImageHight;
			horizontalScaleRatio = static_cast<double>(viewportWidth) / sceneRect.width();
			break;
		}

		// 获取sence左下角坐标
		QPointF senceBottomleft = QPointF(sceneRect.left(), sceneRect.bottom());

		// 转化为viewport坐标
		QPointF viewportBottomleft = ui->graphicsView->mapFromScene(senceBottomleft);

		// 转化为相对于graphicsView的坐标
		QPoint viewportPos = ui->graphicsView->viewport()->pos();

		int imageBottonLeftX = viewportPos.x() + viewportBottomleft.x() - 40;
		int imageBottonLeftY = viewportPos.y() + viewportBottomleft.y();

		p_ScaleBar->setImagePositon(imageBottonLeftX, imageBottonLeftY);
	}
	else 
	{
		verticalScaleRatio = static_cast<double>(viewportHeight) / m_originalImageHight;
		horizontalScaleRatio = 1.0;
		int viewportWidth = ui->graphicsView->viewport()->width();
		p_ScaleBar->setImagePositon(0, viewportHeight);
	}


	p_ScaleBar->updateScaleBar(verticalScaleRatio, horizontalScaleRatio);
	p_ScaleBar->setVisible(true);
	
	p_ScaleBar->setGeometry(ui->graphicsView->geometry());
	p_ScaleBar->raise();
}

void LargerTiffOperaWidget::setupVerticalLineRange()
{
	if (!m_LargerTiffOperaWidgetVerticalLine || m_currentScaledPixmap.isNull())
		return;

	int viewportWidth = ui->graphicsView->viewport()->width();
	int viewportHeight = ui->graphicsView->viewport()->height();
	if (viewportWidth <= 0 || viewportHeight <= 0)
		return;

	if (!p_Scene || p_Scene->sceneRect().isEmpty())
		return;

	QRectF sceneRect = p_Scene->sceneRect();
	QPointF topLeft = ui->graphicsView->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = ui->graphicsView->mapFromScene(sceneRect.bottomRight());

	int displayedWidth = qAbs(bottomRight.x() - topLeft.x());
	int displayedHeight = qAbs(bottomRight.y() - topLeft.y());
	int offsetX = qMin(topLeft.x(), bottomRight.x());
	int offsetY = qMin(topLeft.y(), bottomRight.y());

	m_LargerTiffOperaWidgetVerticalLine->setGeometry(0, 0, viewportWidth, viewportHeight);
	m_LargerTiffOperaWidgetVerticalLine->setXRange(offsetX, offsetX + displayedWidth);
	m_LargerTiffOperaWidgetVerticalLine->setYRange(offsetY, offsetY + displayedHeight);

	// 如果当前竖线位置超出范围，则居中
	int currentX = m_LargerTiffOperaWidgetVerticalLine->getLineX();
	if (currentX < offsetX || currentX > offsetX + displayedWidth) {
		//m_LargerTiffOperaWidgetVerticalLine->setLineX(offsetX + displayedWidth / 2);
	}

	m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(true);
	m_LargerTiffOperaWidgetVerticalLine->raise();
}

cv::Mat LargerTiffOperaWidget::QPixmapToMat(const QPixmap& pixmap)
{
	if (pixmap.isNull())
		return cv::Mat();

	// 将 QPixmap 转换为 QImage
	QImage image = pixmap.toImage();

	// 确保图像为 8 位灰度格式
	if (image.format() != QImage::Format_Grayscale8)
	{
		image = image.convertToFormat(QImage::Format_Grayscale8);
	}

	// 构造 cv::Mat，共享 QImage 的数据（但随后 clone 深拷贝）
	cv::Mat mat(image.height(), image.width(), CV_8UC1,
		(void*)image.constBits(), image.bytesPerLine());

	// 深拷贝，避免 QImage 释放后数据失效
	return mat.clone();
}
QPixmap LargerTiffOperaWidget::MatToQPixmap(const cv::Mat& mat)
{
	if (mat.empty())
		return QPixmap();

	QImage img;
	if (mat.type() == CV_8UC1)
	{
		img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
		img = img.copy();			// 深拷贝
	}
	else if (mat.type() == CV_8UC3)
	{
		img = QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
		img = img.rgbSwapped();		// BGR转RGB
		img = img.copy();			// 深拷贝
	}
	else
	{
		// 转换其他格式
		cv::Mat converted;
		mat.convertTo(converted, CV_8UC1);
		img = QImage(converted.data, converted.cols, converted.rows, converted.step, QImage::Format_Grayscale8);
		img = img.copy();			// 深拷贝
	}

	return QPixmap::fromImage(img);
}

// 添加新函数：更新竖线位置和范围
void LargerTiffOperaWidget::UpdateVerticalLinePosition()
{
	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	ExamItem examItem;
	if (itemPtr != nullptr) {
		examItem = *itemPtr;
	}
	//if (examItem.mode != "3D")return;
	if (!m_isCrossDualAxisMode)return;

	if (!m_LargerTiffOperaWidgetVerticalLine || m_currentScaledPixmap.isNull())
	{
		if (m_LargerTiffOperaWidgetVerticalLine)
		{
			m_LargerTiffOperaWidgetVerticalLine->setLineVisible(false);
			m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(false);
		}
		return;
	}

	// 获取graphicsView的视口尺寸
	int viewportWidth = ui->graphicsView->viewport()->width();
	int viewportHeight = ui->graphicsView->viewport()->height();

	if (viewportWidth <= 0 || viewportHeight <= 0)
	{
		m_LargerTiffOperaWidgetVerticalLine->setLineVisible(false);
		m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(false);
		return;
	}

	// 获取场景中图片的实际显示尺寸（考虑fitInView的缩放）
	if (!p_Scene || p_Scene->sceneRect().isEmpty())
	{
		m_LargerTiffOperaWidgetVerticalLine->setLineVisible(false);
		m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(false);
		return;
	}

	QRectF sceneRect = p_Scene->sceneRect();

	// 计算sceneRect在viewport中的实际显示位置和尺寸
	QPointF topLeft = ui->graphicsView->mapFromScene(sceneRect.topLeft());
	QPointF bottomRight = ui->graphicsView->mapFromScene(sceneRect.bottomRight());

	// 计算实际显示的图像尺寸（在viewport坐标系中）
	int displayedWidth = qAbs(bottomRight.x() - topLeft.x());
	int displayedHeight = qAbs(bottomRight.y() - topLeft.y());

	// 计算图像在viewport中的偏移量（由于fitInView可能居中显示）
	int offsetX = qMin(topLeft.x(), bottomRight.x());
	int offsetY = qMin(topLeft.y(), bottomRight.y());

	// 设置竖线控件的几何尺寸，覆盖整个viewport
	m_LargerTiffOperaWidgetVerticalLine->setGeometry(0, 0, viewportWidth, viewportHeight);

	// 设置竖线的X范围：严格限制在scaledPixmap的宽度范围内（viewport坐标系）
	m_LargerTiffOperaWidgetVerticalLine->setXRange(offsetX, offsetX + displayedWidth);

	// 设置竖线的Y范围：严格限制在scaledPixmap的高度范围内（viewport坐标系）
	m_LargerTiffOperaWidgetVerticalLine->setYRange(offsetY, offsetY + displayedHeight);

	// 获取当前竖线的位置
	int currentX = m_LargerTiffOperaWidgetVerticalLine->getLineX();
	bool isLineVisible = m_LargerTiffOperaWidgetVerticalLine->isVisible();

	// 如果竖线当前不可见，或者当前位置不在新范围内，则设置为居中位置（首次显示）
	if (!isLineVisible || currentX < offsetX || currentX > offsetX + displayedWidth)
	{
		// 设置竖线的初始位置（图像中心）
		//m_LargerTiffOperaWidgetVerticalLine->setLineX(offsetX + displayedWidth / 2);
	}
	else
	{
		// 保持当前位置，但确保在新范围内
		currentX = qBound(offsetX, currentX, offsetX + displayedWidth);
		m_LargerTiffOperaWidgetVerticalLine->setLineX(currentX);
	}

	// 启用拖动和显示
	m_LargerTiffOperaWidgetVerticalLine->setDragEnabled(true);
	m_LargerTiffOperaWidgetVerticalLine->setLineVisible(m_verticalLineVisible);

	// 确保竖线在最上层
	m_LargerTiffOperaWidgetVerticalLine->raise();
}
void LargerTiffOperaWidget::setVerticalLineVisible(bool visible)
{
	m_verticalLineVisible = visible;
	if (m_LargerTiffOperaWidgetVerticalLine)
	{
		m_LargerTiffOperaWidgetVerticalLine->setLineVisible(visible);
	}
}
void LargerTiffOperaWidget::SetCrossModeColors(const QColor& rectColor, const QColor& lineColor) 
{
	m_isCrossMode = true;
	m_crossRectColor = rectColor;
	m_crossLineColor = lineColor;
	if (m_mode == "cross") {
		if (m_crossRectColor == QColor(45, 153, 161)) {
			setLabelName("X");
		}
		else if (m_crossRectColor == QColor(252, 91, 21)) {
			setLabelName("Y");
		}
	}
	return;
	if (p_Scene) {
		QList<QGraphicsItem*> items = p_Scene->items();
		for (QGraphicsItem* item : items) {
			if (item->type() == QGraphicsRectItem::Type) {
				QGraphicsRectItem* rectItem = static_cast<QGraphicsRectItem*>(item);
				QPen pen(m_crossRectColor);
				pen.setWidth(3);
				rectItem->setPen(pen);
				break;
			}
		}
	}

	if (m_LargerTiffOperaWidgetVerticalLine) {
		m_LargerTiffOperaWidgetVerticalLine->setLineColor(m_crossLineColor);
	}

	// 刷新视图
	if (ui->graphicsView) {
		ui->graphicsView->viewport()->update();
	}
}

void LargerTiffOperaWidget::SetCrossDualAxisMode(bool enabled)
{
	if (m_isCrossDualAxisMode == enabled)
		return;
	m_isCrossDualAxisMode = enabled;
	// 如果启用，刷新当前显示以绘制矩形和竖线
	if (enabled) {
		if (!m_tiffPath.isEmpty()) {
			LoadTiff(m_tiffPath);
		}
		else if (m_isPixmapMode && !m_curPixmap.isNull()) {
			LoadPixmap(m_curPixmap);
		}
	}
}

void LargerTiffOperaWidget::setLabelName(const QString& name)
{
	ui->label_name->setText(name);
}

void LargerTiffOperaWidget::setLabelVisible(bool visible)
{
	ui->label_name->setVisible(visible);
}

void LargerTiffOperaWidget::setTypeLabel(const QString& text)
{
	ui->label_type->setText(text);
}

std::vector<std::vector<int>> LargerTiffOperaWidget::AdjustLayerLineForCrop(
	const std::vector<std::vector<int>>& layerLine) const
{
	// getPicCriticalArea 只裁剪 Y 方向，X 方向始终 x=0, width=data.cols
	if (m_cropRect.height <= 0 || m_cropRect.y <= 0 || layerLine.empty())
		return layerLine;

	int offsetY = m_cropRect.y;   // 被裁掉的顶部行数

	std::vector<std::vector<int>> result;
	result.reserve(layerLine.size());

	for (const auto& layer : layerLine)
	{
		if (layer.empty())
			continue;

		std::vector<int> newLayer = layer;   // X 方向无变化，整列拷贝
		for (int& y : newLayer)
		{
			y -= offsetY;                  // 只把 Y 坐标平移到裁剪后坐标系
		}
		result.push_back(std::move(newLayer));
	}
	return result;
}

void LargerTiffOperaWidget::slotCustomContextMenuRequested(const QPoint& pos)
{
	if (!HasDisplayImage())
		return;
	if (m_contextMenu)
		m_contextMenu->exec(ui->graphicsView->mapToGlobal(pos));
}

void LargerTiffOperaWidget::on_pushButton_optimize_clicked()
{
	qDebug() << "clicked magic";
	emit signalOptimize();
}
bool LargerTiffOperaWidget::HasDisplayImage() const
{
	// 1. 检查场景中有无 pixmap item
	if (!p_Scene || p_Scene->items().isEmpty())
		return false;

	bool hasPixmapItem = false;
	for (QGraphicsItem* item : p_Scene->items()) {
		if (item->type() == QGraphicsPixmapItem::Type) {
			QGraphicsPixmapItem* pixmapItem = static_cast<QGraphicsPixmapItem*>(item);
			if (!pixmapItem->pixmap().isNull()) {
				hasPixmapItem = true;
				break;
			}
		}
	}
	if (!hasPixmapItem)
		return false;

	// 2. 检查是否有有效的图片路径或pixmap数据
	if (m_isPixmapMode) {
		return !m_curPixmap.isNull();
	}
	else {
		return !m_tiffPath.isEmpty() && m_tiffPath != QString("averaged_pixmap");
	}
}

int LargerTiffOperaWidget::GetGraphicsViewWidth()
{
	return ui->graphicsView->width();
}
