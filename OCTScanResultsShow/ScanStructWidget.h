#pragma once

#include <QWidget>
#include <QLabel>
#include <QEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QVBoxLayout>
#include "../DBControl/Common.h"
#include "AverageImageCalculatorThread.h"
#include <qtimer.h>
#include <QThreadPool>
#include <QMutex>
#include <QMap>
#include <QList>
#include <QPixmap>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QPushButton>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QSettings>
#include <QSet>
#include <opencv2/opencv.hpp>
#include "DraggableVerticalLineWidget.h"
#include "DraggableLineWidget.h"
#include "LargerTiffOperaWidget.h"
#include "ScanLineWidget.h"
#include "Radiation.h"
#include "RasterWidget.h"
#include "../ImageProcess/RealTimeDenoised.h"
#include "../ImageProcess/Denoised.h"

class DisplayTiffWidget;
class ImageLoaderThread;
class GenerateEnfaceThread;
QT_BEGIN_NAMESPACE
namespace Ui { class ScanStructWidget; };
QT_END_NAMESPACE

class AddTiffWidgetThread;

class ScanStructWidget : public QWidget
{
	Q_OBJECT

public:
	ScanStructWidget(QWidget* parent = nullptr);
	~ScanStructWidget();

signals:
	void signalSetSliderTiffIndex(const int& index);
	void signalNoDataAvailable();
	void signalUpdateSliderAndLabel(int maxValue, int curIndex);
	void signalPausePlay();
	void signalThumbnailClicked(int index);
	void signalNeedEnfaceSmOverlay();
	void signalWorkFinished();
public:
	//添加tiffWidget
	void AddOriginDisplayTiffWidget();
	void AddSnapDisplayTiffWidget();

	void AddTiffPic(const QString& filepath);

	void painScanLine(QPixmap& scaledPixmap, double length, int offX, int offY, float angle = 0.0, const QColor& lineColor = QColor(0, 255, 0));

	void painHorizontalLine(QPixmap& scaledPixmap, int offX, int offY, float angle = 0.0, const QColor& lineColor = QColor(0, 255, 0));
	void painHorizontalLineX(QPixmap& scaledPixmap, int offX = 0, int offY = 0, const QColor& lineColor = QColor(0, 255, 0));
	void painHorizontalLineY(QPixmap& scaledPixmap, int offX = 0, int offY = 0, const QColor& lineColor = QColor(0, 255, 0));

	std::vector<int> GetCheckBoxIndex();

	void ClearDisplayTiffWidget();

	void AddScanStructAxes();
	void AddCompactScanStructAxes();

	void ClearScanStructAxes();

	void SetPatientInfo(const ExamReport& report, const ExamRecord& record);

	void SetLargerTiffScaleType(int type);

	void SetLargerLayerLine(std::vector<std::vector<std::vector<int>>> layerLine);

	QString GetLargeTiffPath();

	// 获取当前显示的图像路径（平均模式下返回临时文件路径）
	QString GetCurrentImagePathForMeasurement();

	void SetLargeLayerLineFlag(bool isShow);

	void ClearLayerTrendGraph();

	void ClearEnfaceWidget();

	void ResetAllCheckBoxes();

	void GetExamId(int id);

	// 根据索引获取图像文件路径
	QString GetImagePathByIndex(int index) const;

	void ResetShowWidget();
	void SetVerticalLineVisible(bool visible);
	bool IsVerticalLineVisible() const { return m_verticalLineVisible; }
	void UpdateLargerTiffColorsByIndex(int index);
	void UpdateCurrentImageColors();
	void SetCrossDualAxisMode(bool isCross);     // 设置cross双轴对比模式
	void SetCrossDualAxisMode(bool isCross, bool horizontalLayout);
	void UpdateCrossDualAxisImages(int index);   // 同时更新X和Y列大图
	QMap<int, QStringList> getCheckedFileDatas() { return m_checkedFileDatas; };
	int GetCrossDualAxisImageCount() const { return m_isCrossDualAxisMode ? m_maxPic : 0; }
	//
	void SetCompactDualEyeLayout(bool enable);
	int GetMaxPic() const { return m_maxPic; }
	int GetCurrentIndex() const { return m_Index; }
	void ShowImageAt(int index);
	void SetTypeLabel(const QString& text);
	QString GetExamMode() const;
	void ClearAndPrepareForModeSwitch(const QString& targetMode);
	QPoint GetEnfaceSmOverlayOffset() const {
		return QPoint(m_overlayMoveOffsetX, m_overlayMoveOffsetY);
	}
	void SetViewMode(const QString& mode);
	void PlayToIndex(int index);  // 播放/定时器切换专用
	void SaveLastIndexToIni();
	void SaveLinePositionsToIni();

	double GetUnifiedVerticalLineOffX();

private:
	int GetSequentialTiffFiles(const QString& dirPath);

	int CurrentIsDenois(const ExamRecord record) const;

	QString SelectImagePath(const ExamRecord record) const;


	void InitMockData();

	bool eventFilter(QObject* watched, QEvent* event) override;

	// 处理图像添加到/删除从截图目录
	void HandleImageToScreenshotDir(const QString& imagePath, bool add, int index, int i = -100, int totals = 0);

	// 平均图像相关------------------------------------------
	// 获取原始图像路径
	QString GetOriginalImagePath(int index) const;
	// 获取平均图像
	QPixmap GetAverageImageByIndex(int processedIndex);
	// 计算平均图像
	QPixmap CalculateAveragedImage(const QList<int>& originalIndices);
	// 计算原始图像索引列表
	QList<int> CalculateOriginalIndices(int processedIndex);
	// 初始化图像组
	void InitializeImageGroup();
	// 清理平均图像缓存
	void ClearAveragedImageCache();
	// 刷新缩略图列表
	void RefreshThumbnailList();
	// 刷新放大图像
	void RefreshLargeImage();
	// 处理平均窗口大小改变
	void OnAverageWindowSizeChanged(int newWindowSize);
	// 计算需要创建的线程数
	int CalculateOptimalThreadCount() const;
	// 创建平均图像计算线程（延迟创建）
	void CreateAverageCalculatorThreads();
	// 销毁平均图像计算线程
	void DestroyAverageCalculatorThreads();
	// QImage与cv::Mat的转换
	cv::Mat QImageToMat(const QImage& qimg);
	QImage MatToQImage(const cv::Mat& mat);
	cv::Mat QPixmapToMat(const QPixmap& pixmap);
	QPixmap MatToQPixmap(const cv::Mat& mat);
	cv::Mat AverageImages(const std::vector<cv::Mat>& images);
	// ------------------------------------------------------

	// 坐标映射函数
	int mapEnfaceXToLargerTiffX(int xEnface) const;										// m_EnfaceLabel竖线X坐标映射到LargerTiffOperaWidget竖线X坐标
	int mapLargerTiffXToEnfaceX(int xLargerTiff) const;									// LargerTiffOperaWidget竖线X坐标映射到m_EnfaceLabel竖线X坐标
	int mapEnfaceYToImageIndex(int yEnface) const;										// 将横线Y坐标映射到图片索引
	void mapImageIndexToEnfaceY(int imageIndex);									//将图片索引映射到横线Y坐标,并更新位置
	int mapLargerTiffXToAxesX(int xLargerTiff) const;									// 将LargerTiff的X坐标映射到Axes的X坐标
	int mapAxesXToLargerTiffX(int xAxes) const;											// 将Axes的X坐标映射到LargerTiff的X坐标
	int mapEnfaceXToUnifiedX(int xEnface) const;
	int mapUnifiedXToEnfaceX(int xUnified) const;
	int mapUnifiedXToEnfaceY(int xUnified) const;
	int mapEnfaceYToLargerTiffX(int yEnface) const;
	int mapLargerTiffXToEnfaceY(int xLarger) const;
	int mapRange(int x1, int min1, int max1, int min2, int max2) const;
	void updateUnifiedVerticalLinePosition();
	void ensureVerticalLineConnections();
	// 处理 m_EnfaceLabel 区域的事件
	bool handleEnfaceLabelEvents(QObject* obj, QEvent* event);
	int GetColumnByImageIndex(int index);
	// cross双轴对比模式相关方法
	void InitCrossDualAxisModeWidgets();            // 初始化cross双轴对比模式控件
	void SwitchToCrossDualAxisMode(bool isCross);   // 切换cross双轴对比模式
	void RearrangeThumbnailsForCrossDualAxisMode(); // 重新组织缩略图（X列和Y列分开）
	void RestoreOriginalThumbnails();               // 恢复原始缩略图布局
	QString GetXColumnImagePath(int index) const;   // 获取X列图片路径（前一半）
	QString GetYColumnImagePath(int index) const;   // 获取Y列图片路径（后一半）
	int GetXColumnImageCount() const;               // 获取X列图片数量
	int GetYColumnImageCount() const;               // 获取Y列图片数量

	bool convertTiffToPng(const QString& tiffPath, const QString& pngPath, int& w, int& h, int compression = 9);
	QPixmap GetCrossAxisAveragePixmap(bool isYColumn, int rowIndex);
	void RequestCrossAxisAverageAsync(bool isYColumn, int rowIndex);
	void SyncRadiationLineByImageIndex(int imageIndex);
	// 缩略图自动滚动到指定索引
	void ScrollToThumbnail(int index);
	int  LoadLastIndexFromIni();
	QString GetRecordIniPath() const;
	void finishCrossDualAxisInit();

	// 单张去噪相关
	QPixmap GetDenoisedImageByIndex(int index);
	QPixmap GetDenoisedImageByPath(const QString& imagePath);
	void ClearDenoisedImageCache();
	QPixmap PerformSingleImageDenoising(const QPixmap& sourcePixmap, RealTimeDenoised* denoiseEngine);
	QString GetDenoisedCacheKey(int index) const;
	bool SavePixmapAsTiff(const QPixmap& pixmap, const QString& filePath);
	bool EnsureEnfaceGenerated();
	void RefreshEnfaceDisplay();
	void SyncGridRasterByImageIndex(int imageIndex);

public slots:
	void slotTiffPMClicked(const int& index);

	void slotCreateTiffWidget(int index, QString path);

	void slotClearTiffWidget();

	void slotCreateAxes();

	void slotWorkStart();

	void slotWorkEnd();

	void slotShowPic();

	void slotThreadFinished();

	void slotImageCheckBoxStateChanged(int imageIndex, bool isChecked);

	void slotImageLoaded(int index, const QPixmap& pixmap, const QString& filePath);

	void slotImageLoadFailed(int index, const QString& filePath);

	// 平均图像计算完成
	void slotAverageImageCalculated(int processedIndex, const QPixmap& pixmap);

	// 平均图像计算失败
	void slotAverageImageCalculationFailed(int processedIndex);

	// 平均窗口大小改变
	void slotAverageWindowSizeChanged(int windowSize);

	void slotEnfaceVerticalLineXChanged(int x);											// m_EnfaceLabel中竖线X坐标变化
	void slotLargerTiffVerticalLineXChanged(int x);										// LargerTiffOperaWidget中竖线X坐标变化
	void slotEnfaceHorizontalLineYChanged(int y);										// 横线Y坐标变化槽函数
	void slotAxesVerticalLineXChanged(int x);  // Axes竖线位置变化时的槽函数
	void slotUnifiedVerticalLineXChanged(int x);
	
private slots:
	void slotCrossThumbnailClicked(const int& index);  // 统一的缩略图点击槽函数
	void slotCrossEnfaceVerticalLineMoved(int x);
	void slotCrossEnfaceHorizontalLineMovedForYLarge(int y);
	void slotCrossLargerTiffXLineMoved(int x);
	void slotCrossLargerTiffYLineMoved(int x);
	void slotLoadCrossAxisBatch();
	void slotCrossAxisAverageCalculated(bool isYColumn, int rowIndex, const QPixmap& pixmap);
	void slotRadiationLineSelected(int lineIndex);
	void slotLargerTiffAddToPrint();
	void slotLargerTiffRemoveFromPrint();
	void slotLargerTiffClearAllPrint();
	void slotLargerTiffDenoising();
	void slotLargerTiffXDenoising();
	void slotLargerTiffYDenoising();
	void slotLargerTiffOptimize();
	void slotLargerTiffXOptimize();
	void slotLargerTiffYOptimize();
	void slotLargerTiffXAddToPrint();
	void slotLargerTiffXRemoveFromPrint();
	int GetCrossXProcessedCount() const;
	void slotLargerTiffYAddToPrint();
	void slotLargerTiffYRemoveFromPrint();
	void drawEnfaceSmOverlay();
	void slotRasterLineSelected(int lineIndex);
	void doSaveLinePositionsToIni();
private:
	Ui::ScanStructWidget* ui;

	ExamReport m_Report;

	ExamRecord m_Record;

	ExamItem m_ExamItem;

	AddTiffWidgetThread* p_thread;

	QTimer* m_timer;
	QString m_dirPath;
	int m_maxPic = 0;
	int m_curPicIndex = 0;
	DisplayTiffWidget* tiffWidgetArray[2000];

	int m_mode;
	QStringList m_fileNameList;

	QString m_LargeTiffPath;

	QLabel* m_EnfaceLabel;

	//当前图片的索引值
	int m_Index;

	bool m_FlagLargeLayerLine;

	QString m_currentEnfacePath = nullptr;												// 存储当前显示的enface图片路径

	QStringList m_sortedFileList;														// 存储排序后的文件列表

	std::vector<std::vector<std::vector<int>>> m_MockLayerData;

	int m_examId = 0;

	QList<ImageLoaderThread*> m_loaderThreads;
	int m_loaderThreadCount;
	int m_currentLoaderIndex;

	QList<AverageImageCalculatorThread*> m_averageCalculatorThreads;
	int m_averageCalculatorThreadCount;
	int m_currentCalculatorIndex;

	// 平均图像相关------------------------------------------
	bool m_isAveragingMode;																// 是否为平均模式（单线（single）、十字（cross））
	int m_averageWindowSize;															// 当前平均窗口大小（默认为3）
	int m_originalImageCount;															// 原始图像数量
	int m_processedImageCount;															// 处理后图像数量
	QMap<QString, QPixmap> m_averagedImageCache;										// 平均图像缓存
	QMutex m_averagedCacheMutex;														// 缓存互斥锁

	struct ImageGroup
	{
		int originalStartIndex;															// 该组原始图像起始索引
		int originalCount;																// 该组原始图像数量（bscan_repeat）
		int processedCount;																// 该组处理后图像数量
	};

	std::vector< ImageGroup> m_imageGroups;												// 图像组列表
	int m_groupCount;																	// 组数（num_bscan）
	int m_imagesPerGroup;																// 每组图像数量（bscan_repeat）

	// ------------------------------------------------------

	DraggableLineWidget* m_enfaceLabelHorizontalLine;
	DraggableLineWidget* m_enfaceLabelHorizontalLineX;
	DraggableVerticalLineWidget* m_enfaceLabelVerticalLine;
	DraggableVerticalLineWidget* m_enfaceLabelVerticalLineY;
	DraggableVerticalLineWidget* m_LargerTiffOperaWidgetVerticalLine;
	DraggableVerticalLineWidget* m_unifiedVerticalLine;  // 统一的竖线控件
	ScanLineWidget*		m_ScanLine;
	Radiation*			m_radiation;
	RasterWidget*		m_raster;

	bool m_isUpdatingAxesVerticalLine;  // 防止循环更新的标志

	bool m_isUpdatingVerticalLine = false;												// 防止循环触发标志
	// 激活状态跟踪
	bool m_IsDraggingHorizontalLine = false;
	bool m_IsDraggingVerticalLine = false;
	bool m_verticalLineVisible;  // 竖线显示状态
	// cross双轴对比模式相关成员
	bool m_isCrossDualAxisMode;                 // 是否为cross双轴对比模式
	LargerTiffOperaWidget* m_largerTiffWidgetX;
	LargerTiffOperaWidget* m_largerTiffWidgetY; // Y列大图显示控件
	QBoxLayout* m_crossLayout;                 // cross双轴对比模式的布局
	int			m_type; //缩放模式
	QMap<int, QStringList>  m_checkedFileDatas;
	bool m_isDraggingUnifiedLine;
	bool m_isHoveringUnifiedLine;
	QWidget* m_crossBottomPanel;
	QLabel* m_crossAverageLabel;
	QSpinBox* m_crossSwitchSpinBox;
	QPushButton* m_crossSwitchBtn;
	QPushButton* m_cross10SwitchBtn;
	QPushButton* m_cross20SwitchBtn;
	QHash<QString, QPixmap> m_crossAxisImageCache;
	QMutex m_crossAxisCacheMutex;
	QTimer* m_crossAxisBatchTimer = nullptr;
	int m_crossAxisBatchIndex = 0;
	QVector<DisplayTiffWidget*> m_crossXWidgets;
	QVector<DisplayTiffWidget*> m_crossYWidgets;
	bool m_isInternalCall;
	bool m_isCompactDualEyeLayout = false;   // 标记是否为双眼/随访紧凑布局
	QWidget* m_crossDualAxisContainer = nullptr;
	bool m_crossDualAxisHorizontal = false;     // 十字双轴是否使用横向布局（双眼/随访用）
	QString m_typeLabelText;
	bool m_crossDualAxisAutoSwitched = false; // 防止重复自动切回十字双轴
	QString m_currentDisplayMode;
	bool m_unifiedLinePosInitialized;  // 标记 unified 竖线是否已完成过初始位置同步
	int m_lastSelectedThumbnailIndex;  // 记录当前高亮边框的缩略图索引

	QLabel* m_enfaceSmOverlay = nullptr;    // enface_sm.png 可拖动叠加图
	QPoint  m_enfaceSmOverlayInitPos;       // 叠加图初始居中位置
	bool    m_isDraggingOverlay = false;    // 是否正在拖动叠加图
	QPoint  m_dragStartPos;                 // 拖动时鼠标按下位置
	int     m_overlayMoveOffsetX = 0;		// X方向移动距离（像素）
	int     m_overlayMoveOffsetY = 0;		// Y方向移动距离（像素）
	double		m_currOffsetX;					//当前X方向（扫描界面）
	double		m_currOffsetY;					//当前X方向（扫描界面）
	bool m_isUpdatingCrosshair;
	QString m_viewMode;          // "SingleEye" / "DoubleEye" / "FollowUp"
	int m_pendingInitialIndex = -1;   // 延迟到 slotWorkEnd 执行的索引
	QTimer* m_lineSaveDebouncer;   // 线位置保存防抖定时器
	bool m_crossDualAxisInitPending = false;   // 首次进入双轴初始化中

	// 单张去噪相关------------------------------------------
	QMap<QString, QPixmap> m_denoisedImageCache;        // 去噪图像缓存
	QMutex m_denoisedCacheMutex;                        // 去噪缓存互斥锁
	bool m_isDenoisingRunning;                          // 防止重复点击
	// ------------------------------------------------------
	bool is_first = true;					//是否第一次点击魔法棒
	bool is_xfirst = true;
	bool is_yfirst = true;
	static QSet<QString> s_enfaceGenerationRequested;
	bool m_isRebuilding = false;


};
