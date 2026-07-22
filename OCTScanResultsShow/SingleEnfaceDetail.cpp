#include "SingleEnfaceDetail.h"
#include <QimageReader>
#include <QMessageBox>
#include <QGraphicsPixmapItem>





SingleEnfaceDetail::SingleEnfaceDetail(QWidget *parent)
    : ReportDetailBase(parent)
{
    ui.setupUi(this);
    Init();
}

SingleEnfaceDetail::~SingleEnfaceDetail()
{}

void SingleEnfaceDetail::Init()
{
    m_pSceneEnface = new QGraphicsScene(this);
    ui.gviewEnface->setScene(m_pSceneEnface);
    m_pSceneEnface->setBackgroundBrush(QColor(20, 20, 20));
    ui.gviewEnface->viewport()->installEventFilter(this);

    m_pSceneOCTPic = new QGraphicsScene(this);
    ui.gviewOCTPic->setScene(m_pSceneOCTPic);
    m_pSceneOCTPic->setBackgroundBrush(QColor(20, 20, 20));
    ui.gviewOCTPic->viewport()->installEventFilter(this);
}


bool SingleEnfaceDetail::loadTiffAndScale(const QString& path, QGraphicsScene* scene, QGraphicsView* view, QRect rect)
{
	// 一次读取 TIFF 宽高和图像数据（避免重复 IO）
	QImageReader reader(path);
	if (!reader.canRead()) {
		QMessageBox::warning(this, "错误", "无法读取 TIFF 文件：" + path);
		return false;
	}
	// 获取宽高（无需单独调用 TIFFOpen）
	QSize imageSize = reader.size();
	if (imageSize.isEmpty()) {
		QMessageBox::warning(this, "错误", "TIFF 文件尺寸无效：" + path);
		return false;
	}



	// 读取图像
	QImage image = reader.read();

	if(  (image.width() != rect.width() || imageSize.height() != rect.height())
		&& (!rect.isEmpty()))
	{
		image = image.copy(rect);
	}
	int width = image.width();
	int height = image.height();

	if (image.isNull()) {
		QMessageBox::warning(this, "错误", "TIFF 文件损坏：" + path);
		return false;
	}



	// 更新场景
	scene->clear();
	// 创建新的图片项
	QPixmap pixmap = QPixmap::fromImage(image);
	auto item  = new QGraphicsPixmapItem(pixmap);
	scene->addItem(item);
	// 设置场景边界
	scene->setSceneRect(item->boundingRect());
	//view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
	view->fitInView(scene->sceneRect(), Qt::IgnoreAspectRatio);
	qreal scaleFactor = view->transform().m11();
	//view->centerOn(item->boundingRect().center());
	QTransform transform = view->transform();

	// 计算X和Y轴的缩放
	double scaleX = qSqrt(transform.m11() * transform.m11() + transform.m12() * transform.m12());
	double scaleY = qSqrt(transform.m21() * transform.m21() + transform.m22() * transform.m22());
	return true;
}

bool SingleEnfaceDetail::LoadEnface()
{
	loadTiffAndScale(m_listEnfaceFilePath[0] + "/enface_merge.png", m_pSceneEnface, ui.gviewEnface);
	loadTiffAndScale(m_listOCTFilePath[0] , m_pSceneOCTPic, ui.gviewOCTPic, m_octShowRect);
	return true;
}
void SingleEnfaceDetail::DrawArrow()
{

	QPointF center(
		m_pSceneEnface->sceneRect().width() / 2,
		m_pSceneEnface->sceneRect().height() / 2
	);

	if (!m_centerPoint.isNull())
	{
		center = m_centerPoint;
	}
	qreal angle = m_angles[0];
	qreal length = m_pSceneEnface->sceneRect().width() / 2 - 2;
	qreal headSize = 6;

	// 获取颜色和线宽
	QColor color(255, 255, 0);
	int lineWidth = 2;

	// 创建箭头
	QPen pen(color, lineWidth);
	pen.setCapStyle(Qt::RoundCap);
	pen.setJoinStyle(Qt::RoundJoin);

	QGraphicsPathItem* arrowItem = createArrowItem(center, angle, length, headSize, pen);
	// 添加到场景
	m_pSceneEnface->addItem(arrowItem);
}
void  SingleEnfaceDetail::ShowDetail()
{
	//
    //DrawArrow();
  
}


//void  SingleEnfaceDetail::upOCTPicRect(QRect rect)
//{
//	m_octShowRect = rect;
//	//loadTiffAndScale(m_listOCTFilePath[0], m_pSceneOCTPic, ui.gviewOCTPic, m_octShowRect);
//}





void SingleEnfaceDetail::resizeEvent(QResizeEvent* event)
{
    ReportDetailBase::resizeEvent(event);
}

void SingleEnfaceDetail::showEvent(QShowEvent* event)
{
    ReportDetailBase::showEvent(event);
	LoadEnface();
    DrawArrow();
}
