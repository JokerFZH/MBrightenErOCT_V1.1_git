#ifndef REPORTPREVIEWWIDGET_H
#define REPORTPREVIEWWIDGET_H

#include <QWidget>
#include <QWebEngineView>
#include <QVBoxLayout>
#include "ReportData.h"
#include "ReportHtmlGenerator.h"

class ReportPreviewWidget : public QWidget
{
	Q_OBJECT
public:
	explicit ReportPreviewWidget(const ReportData& data, const PrintMode_Html& mode, QWidget* parent = nullptr);

	// 生成pdf文件
	void printPDf(const QString& PDFpath);
	void forceChromiumRepaint();

signals:
	void pdfGenerated(const QString& filePath); // PDF生成完成信号
	void signalImagesLoaded();   // 所有图片加载并缩放调整完成

protected:
	void showEvent(QShowEvent* event) override;

private:
	// 加载并预览指定模板的报告
	void preview(const ReportData& data, const PrintMode_Html& mode);
	// 提取缩放逻辑为独立函数
	void adjustZoom();

public slots:
	void startImageLoadCheck();
private slots:
	void onPdfPrintingFinished(const QString& filePath, bool success);
	void waitForImagesAndAdjustZoom();   // 轮询等待图片加载完成

private:
	bool m_firstShow = true;   // 标记是否首次显示
	bool m_pendingEmitLoaded = false;   // 标记是否有待发射的 loaded 信号
	QWebEngineView* m_webView;
	ReportHtmlGenerator m_generator;
	const double initialPageWidth = 3508;
	const double initialPageHeight = 2480;
	ReportData  mData;
	PrintMode_Html mPrintMode;
};

#endif // REPORTPREVIEWWIDGET_H