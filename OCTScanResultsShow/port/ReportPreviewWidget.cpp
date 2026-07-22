#include "ReportPreviewWidget.h"
#include <QScrollArea>
#include <QWebEnginePage>
#include <QUrl>
#include <QPageLayout>
#include <QMarginsF>
#include <QtPrintSupport/QPrinter>
#include <QTimer>
#include <QWebEngineSettings>
#include <QFileInfo>


ReportPreviewWidget::ReportPreviewWidget(const ReportData& data, const PrintMode_Html& mode, QWidget* parent /*= nullptr*/)
	: QWidget(parent)
{
	// 设置自己的布局，让 m_webView 填满自身
	QVBoxLayout* selfLayout = new QVBoxLayout(this);
	// 创建网页视图，将父对象设为 this
	m_webView = new QWebEngineView(this);
	selfLayout->addWidget(m_webView);
	selfLayout->setContentsMargins(0, 0, 0, 0);
	preview(data, mode);
	mData = data;
	mPrintMode = mode;
	// 连接 pdfPrintingFinished 信号到本类槽函数
	connect(m_webView->page(), &QWebEnginePage::pdfPrintingFinished,
		this, &ReportPreviewWidget::onPdfPrintingFinished, Qt::UniqueConnection);
}

void ReportPreviewWidget::preview(const ReportData& data, const PrintMode_Html& mode)
{
	QString baseDir;
	if (!data.octEnfacePath.isEmpty())
		baseDir = QFileInfo(QFileInfo(QFileInfo(QFileInfo(data.octEnfacePath).absolutePath()).absolutePath()).absolutePath()).absolutePath();
	else if (!data.octEnfacePathSecond.isEmpty())
		baseDir = QFileInfo(QFileInfo(QFileInfo(QFileInfo(data.octEnfacePathSecond).absolutePath()).absolutePath()).absolutePath()).absolutePath();
	else if (!data.octEnfacePathThird.isEmpty())
		baseDir = QFileInfo(QFileInfo(QFileInfo(QFileInfo(data.octEnfacePathThird).absolutePath()).absolutePath()).absolutePath()).absolutePath();
	else if (!data.octEnfacePathFourth.isEmpty())
		baseDir = QFileInfo(QFileInfo(QFileInfo(QFileInfo(data.octEnfacePathFourth).absolutePath()).absolutePath()).absolutePath()).absolutePath();
	else if (!data.OCTAPath.isEmpty())
		baseDir = QFileInfo(QFileInfo(data.OCTAPath).absolutePath()).absolutePath();

	QUrl baseUrl = QUrl::fromLocalFile(baseDir);
	QString html = m_generator.generateReport(data, mode);
	m_webView->setHtml(html, baseUrl);

	// loadFinished 只表示 HTML 结构加载完，不代表图片加载完
	connect(m_webView->page(), &QWebEnginePage::loadFinished, this,
		[this](bool ok) {
			if (!ok) return;
			// 给 WebEngine 100ms 启动图片加载，然后开始轮询检查
			QTimer::singleShot(100, this, &ReportPreviewWidget::waitForImagesAndAdjustZoom);
		}
	);
}

void ReportPreviewWidget::adjustZoom()
{
	if (!m_webView || m_webView->width() <= 0 || m_webView->height() <= 0) {
		if (m_pendingEmitLoaded) {
			m_pendingEmitLoaded = false;
			emit signalImagesLoaded();
		}
		return;
	}

	m_webView->page()->runJavaScript(
		"[document.body.scrollWidth, document.body.scrollHeight]",
		[this](const QVariant& result) {
			QVariantList sizes = result.toList();
			if (sizes.size() != 2) {
				if (m_pendingEmitLoaded) { m_pendingEmitLoaded = false; emit signalImagesLoaded(); }
				return;
			}

			int contentWidth = sizes[0].toInt();
			int contentHeight = sizes[1].toInt();
			if (contentWidth <= 0 || contentHeight <= 0) {
				if (m_pendingEmitLoaded) { m_pendingEmitLoaded = false; emit signalImagesLoaded(); }
				return;
			}

			int viewWidth = m_webView->width();
			int viewHeight = m_webView->height();

			double scaleX = static_cast<double>(viewWidth) / contentWidth;
			double scaleY = static_cast<double>(viewHeight) / contentHeight;
			double zoom = qMin(scaleX, scaleY);
			m_webView->setZoomFactor(zoom);

			// 强制 Chromium 重绘，解决图片初始空白
			forceChromiumRepaint();

			// 等 100ms 确保重绘完成后，再通知外部关闭遮罩
			QTimer::singleShot(100, this, [this]() {
				if (m_pendingEmitLoaded) {
					m_pendingEmitLoaded = false;
					emit signalImagesLoaded();
				}
				});
		}
	);
}

void ReportPreviewWidget::onPdfPrintingFinished(const QString& filePath, bool success)
{
	// 断开连接，避免重复触发
	disconnect(m_webView->page(), &QWebEnginePage::pdfPrintingFinished,
		this, &ReportPreviewWidget::onPdfPrintingFinished);

	if (success) 
	{
		emit pdfGenerated(filePath);
	}
	else 
	{
		// 可记录错误或发送空路径表示失败
		qWarning() << "PDF generation failed for:" << filePath;
		emit pdfGenerated(QString()); // 发送空字符串表示失败
	}
}

void ReportPreviewWidget::waitForImagesAndAdjustZoom()
{
	static const QString checkJs = R"(
        (function() {
            var imgs = document.getElementsByTagName('img');
            for (var i = 0; i < imgs.length; i++) {
                if (!imgs[i].complete || imgs[i].naturalWidth === 0)
                    return false;
            }
            return true;
        })()
    )";

	m_webView->page()->runJavaScript(checkJs, [this](const QVariant& result) {
		bool allLoaded = result.toBool();
		if (allLoaded) {
			// 图片已就绪，标记待发射，进入 adjustZoom -> forceRepaint -> emit
			m_pendingEmitLoaded = true;
			QTimer::singleShot(50, this, &ReportPreviewWidget::adjustZoom);
		}
		else {
			QTimer::singleShot(100, this, &ReportPreviewWidget::waitForImagesAndAdjustZoom);
		}
		});
}

void ReportPreviewWidget::forceChromiumRepaint()
{
	if (!m_webView) return;

	// JS 强制重排（reflow），触发浏览器重新合成图层
	m_webView->page()->runJavaScript(
		"(function(){"
		"  var b = document.body, d = b.style.display;"
		"  b.style.display = 'none';"
		"  void b.offsetHeight;"          // 强制同步布局
		"  b.style.display = d;"
		"})();"
	);

	// Qt 侧微调尺寸，强制 Chromium 视口刷新
	QTimer::singleShot(50, this, [this]() {
		if (!m_webView) return;
		QSize s = m_webView->size();
		m_webView->resize(s.width() + 1, s.height());
		m_webView->resize(s.width(), s.height());
		});
}

void ReportPreviewWidget::printPDf(const QString& PDFpath)
{
	QPageLayout layout(QPageSize(QPageSize::A1),
		QPageLayout::Landscape,
		QMarginsF(0, 0, 0, 0)); // 边距单位：毫米
	m_webView->page()->printToPdf(PDFpath, layout);

	disconnect(m_webView->page(), &QWebEnginePage::loadFinished, this, nullptr);
}

void ReportPreviewWidget::startImageLoadCheck()
{
	waitForImagesAndAdjustZoom();
}
void ReportPreviewWidget::showEvent(QShowEvent* event)
{

	QWidget::showEvent(event);
	QTimer::singleShot(50, this, &ReportPreviewWidget::forceChromiumRepaint);
	if (m_firstShow) {
		m_firstShow = false;
		waitForImagesAndAdjustZoom();
	}

}
