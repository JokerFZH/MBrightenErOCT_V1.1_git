#include "DisplayTiffWidget.h"
#include "ui_DisplayTiffWidget.h"

#include "DisplayTiffShowView.h"
#include "ImageCache.h"

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QCheckBox>
#include <QTimer>

DisplayTiffWidget::DisplayTiffWidget(QWidget *parent)
	: QWidget(parent)
	, ui(new Ui::DisplayTiffWidget())
	, p_Scene(nullptr)
	, m_imagePath("")
{
	ui->setupUi(this);

	ui->TiffGraphicsView->setFocusPolicy(Qt::NoFocus);
	ui->CheckBox_TiffIndex->setFocusPolicy(Qt::NoFocus);

	ui->TiffGraphicsView->setDragMode(QGraphicsView::NoDrag);
	ui->TiffGraphicsView->setInteractive(false);
	ui->TiffGraphicsView->setContextMenuPolicy(Qt::NoContextMenu);

	p_Scene = new QGraphicsScene();
	ui->TiffGraphicsView->setScene(p_Scene);
	p_Scene->setBackgroundBrush(QColor(52, 52, 52));

	connect(ui->TiffGraphicsView, &DisplayTiffShowView::signalTiffShowViewClicked, this, &DisplayTiffWidget::slotTiffShowViewClicked);
}

DisplayTiffWidget::~DisplayTiffWidget()
{
	if (ui && ui->TiffGraphicsView)
	{
		disconnect(ui->TiffGraphicsView, nullptr, this, nullptr);
	}

	if (p_Scene)
	{
		if (ui && ui->TiffGraphicsView)
		{
			QGraphicsView* view = ui->TiffGraphicsView;
			if (view && view->scene() == p_Scene)
			{
				view->setScene(nullptr);
			}
		}
		delete p_Scene;
		p_Scene = nullptr;
	}

	delete ui;
	ui = nullptr;
}

void DisplayTiffWidget::SetCheckBoxIndex(const int& index)
{
	ui->CheckBox_TiffIndex->setText(QString::number(index));
}

void DisplayTiffWidget::ShowTiffPixmap(const QString& path)
{
	/*
	QPixmap pm(path);
	if (pm.isNull())
	{
		return;
	}

	auto Item = p_Scene->addPixmap(pm);
	Item->setTransformationMode(Qt::SmoothTransformation);
	p_Scene->setSceneRect(pm.rect());
	ui->TiffGraphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatioByExpanding);
	//ui->TiffGraphicsView->fitInView(p_Scene->sceneRect());
	//ui->TiffGraphicsView->fitInView(ui->TiffGraphicsView->rect());
	ui->TiffGraphicsView->setTransformationAnchor(QGraphicsView::NoAnchor);
	ui->TiffGraphicsView->setRenderHint(QPainter::Antialiasing);
	ui->TiffGraphicsView->setRenderHint(QPainter::SmoothPixmapTransform);
	*/
	QPixmap pm(path);
	if (pm.isNull())
	{
		return; // 图片加载失败，直接返回
	}

	// 1. 获取原始图片宽高及宽高比
	int origWidth = pm.width();
	int origHeight = pm.height();
	if (origHeight == 0) return; 
	qreal aspectRatio = static_cast<qreal>(origWidth) / origHeight; // 宽/高比例


	// 2. 获取控件（TiffGraphicsView）的可视区域高度（以viewport为准，排除边框）
	int targetHeight = ui->TiffGraphicsView->viewport()->height();
	// 若控件尚未显示（高度为0），用一个默认高度（如132）避免缩放异常
	if (targetHeight <= 0) targetHeight = 132;


	// 3. 计算目标宽度（按比例适配目标高度，保持宽高比）
	int targetWidth = static_cast<int>(aspectRatio * targetHeight);


	// 4. 按目标尺寸缩放图片（保持比例，平滑变换）
	QPixmap scaledPm = pm.scaled(
		targetWidth,    // 图像宽度
		targetHeight,   // 图像高度（与控件高度一致）
		Qt::KeepAspectRatio, // 强制保持宽高比（防止计算误差导致变形）
		Qt::SmoothTransformation // 平滑缩放，减少锯齿
	);


	// 5. 更新场景：清除旧内容，添加缩放后的图片
	p_Scene->clear();
	auto Item = p_Scene->addPixmap(scaledPm);
	Item->setTransformationMode(Qt::SmoothTransformation); // 确保后续变换（如手动缩放）仍平滑


	// 6. 场景范围适配缩放后的图片
	p_Scene->setSceneRect(scaledPm.rect());
	auto doFit = [this]() {
		if (p_Scene && !p_Scene->sceneRect().isEmpty()) {
			ui->TiffGraphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		}
	};

	doFit();

	if (ui->TiffGraphicsView->viewport()->height() < 50) {
		QTimer::singleShot(200, this, doFit);
	}
	ui->TiffGraphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
	ui->TiffGraphicsView->setTransformationAnchor(QGraphicsView::NoAnchor);
	ui->TiffGraphicsView->setRenderHint(QPainter::Antialiasing);
	ui->TiffGraphicsView->setRenderHint(QPainter::SmoothPixmapTransform);
}

int DisplayTiffWidget::GetCheckBoxStatusIndex()
{
	if (ui->CheckBox_TiffIndex->checkState() == Qt::Checked)
	{
		return ui->CheckBox_TiffIndex->text().toInt();
	}
	return -1;
}

void DisplayTiffWidget::clear()
{
	if (p_Scene)
	{
		p_Scene->clear();
	}
	else
	{
		return;
	}
}

void DisplayTiffWidget::SetSelected(bool selected)
{
	/*if (!ui || !ui->TiffGraphicsView)
		return;

	if (selected) {
		ui->TiffGraphicsView->setStyleSheet("QGraphicsView { border: 2px solid #FC5B15; }");
	}
	else {
		ui->TiffGraphicsView->setStyleSheet("QGraphicsView { border: none; }");
	}*/
}

void DisplayTiffWidget::SetCheckBoxChecked(bool checked)
{
	if (!ui || !ui->CheckBox_TiffIndex)
		return;

	// 先阻断信号，防止触发 stateChanged -> 导致再次调用 HandleImageToScreenshotDir 或切换大图
	ui->CheckBox_TiffIndex->blockSignals(true);
	ui->CheckBox_TiffIndex->setChecked(checked);
	ui->CheckBox_TiffIndex->blockSignals(false);
}

void DisplayTiffWidget::slotTiffShowViewClicked()
{
	emit signalTiffPMClicked(ui->CheckBox_TiffIndex->text().toInt());
}

void DisplayTiffWidget::ShowTiffPixmapAsync(const QString& path)
{
	m_imagePath = path;

	// 先检查缓存
	QPixmap cachedPixmap = ImageCacheInstance->getCache(path);
	if (!cachedPixmap.isNull())
	{
		SetScaledPixmap(cachedPixmap);
		return;
	}
}

void DisplayTiffWidget::SetScaledPixmap(const QPixmap& pixmap)
{
	if (pixmap.isNull() || !p_Scene)
	{
		return;
	}

	// 清除旧场景内容
	p_Scene->clear();

	// 添加缩放后的图片
	auto Item = p_Scene->addPixmap(pixmap);
	Item->setTransformationMode(Qt::SmoothTransformation);

	// 设置场景矩形
	p_Scene->setSceneRect(pixmap.rect());

	auto doFit = [this]() {
		if (p_Scene && !p_Scene->sceneRect().isEmpty()) {
			ui->TiffGraphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
		}
	};

	// 先尝试立即 fit（正常情况）
	doFit();

	// 如果 viewport 还没展开（<< 50px），说明布局未生效，延迟再 fit 一次
	if (ui->TiffGraphicsView->viewport()->height() < 50) {
		QTimer::singleShot(200, this, doFit);
	}


	// 调整视图
	ui->TiffGraphicsView->fitInView(p_Scene->sceneRect(), Qt::KeepAspectRatio);
	ui->TiffGraphicsView->setTransformationAnchor(QGraphicsView::NoAnchor);
	ui->TiffGraphicsView->setRenderHint(QPainter::Antialiasing);
	ui->TiffGraphicsView->setRenderHint(QPainter::SmoothPixmapTransform);
}