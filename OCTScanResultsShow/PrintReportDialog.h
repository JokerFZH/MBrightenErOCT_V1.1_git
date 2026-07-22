#pragma once

#include <QDialog>
#include <QPointer>
#include "../DBControl/Common.h"
#include "../ImageProcess/PicCommonUtil.h"
#include "ReportData.h"

//class ScanStructWidget;
QT_BEGIN_NAMESPACE
namespace Ui { class PrintReportDialog; };
QT_END_NAMESPACE

// 已勾选文件数据
struct Print_CheckedFileData
{
	QString PrintFileName;		// 文件名
	int		FileIndex;			// 图片索引
	int		ImageWidth;			// 图片实际宽
	int		ImageHeight;		// 图片实际高
	double  OffsetDouble;		// 导航线偏移量(0->OffsetDouble)
	int		CropYValue;			// 截图Y偏移值
	int		FirstIndex;			// 第一条分层线索引
	int		SecondIndex;		// 第二条分层线索引
	double  RotationAngle;		// 旋转角度
	int		CurHighlightIndex;  //当前高亮线
	int		ImageCounts;		//图片总数量
};

class QPrinter;
class OCTAPrintWidget;

class PrintReportDialog : public QDialog
{
	Q_OBJECT
signals:
	void signalPreviewContentReady();   // 报告内容已就绪
public:
	PrintReportDialog(QWidget* parent = nullptr);
	~PrintReportDialog();

	static PrintReportDialog* GetInstance();

public:
	//设置父窗口
	void SetParentWidget(QWidget* w);
	//设置选中的checkbox
	void SetCheckBoxIndex(std::vector<int> index, std::vector<int> leftVec, std::vector<int> rightVec, std::vector<int> lastVec, std::vector<int> nowVec);
	//设置Combox索引
	void SetComboxIndex(int Index);
	//显示弹窗
	void ShowPrintReportDialog(bool isShow = true);
	//获取堆叠窗口的总个数
	int GetStackWidgetNum();	
	//获取窗口尺寸
	QSize GetStackWidgetSize();
	QSize GetStackWidget1Size();

	//打印信息换样式表
	void UpdatePrintStyle();
	//预览信息样式表
	void UpdatePreviewStyle();
	//设置堆叠窗口的索引值
	void SetStackWidgetIndex(int index);

	void SetPrint3DViewState(Qt::CheckState state);
	void ResetPrintDialog();
	void ResetPrint1Dialog();
	
	void SetDelaminationStatus(Qt::CheckState state);
	void SetLineStatusStatus(Qt::CheckState state);

	void SetMainWindowLayerLineData(const std::vector<std::vector<std::vector<int>>>& layerData);

	void StrongerRender(QPainter* painter);


	void HideRemarkControl();
	void ShowRemarkControl();

	int GetCurrentStackIndex() const;

	// 设置截图路径并加载图像
	void SetScreenShotPath(const QString& path);

	// 设置多路径截图（用于双眼/随访模式）
	void SetMultiScreenShotPaths(const QStringList& paths, const QStringList& labels);

	// 清理模式切换时的状态和文件
	void CleanupModeSwitch(int oldMode, int newMode);

	// 显示/隐藏图像选择列表
	void ShowImageSelectionPanel(bool show);


	void SetOCTAPrintWidget(OCTAPrintWidget* widget);

	// 设置显示类型 DisplayType_Print
	void getIndexId(int index);
	// 设置当前显示模式 ViewMode_Print
	void SetDiaplayMode(int mode);
	// 设置患者信息
	void SetPatientInfoDialog(const ExamRecord& record, const ExamReport& report);
	// 设置随访
	void SetRanDomRecord(std::vector<ExamRecord> recordVec);
	// 设置双眼
	void SetDoubleRecord(std::vector<ExamRecord> recordVec);

	// 设置已选文件信息 单眼
	void SetCheckBoxIndexFileData(const QString& DataPath);
	// 设置已选文件信息 双眼 随访或对比
	void SetCheckBoxIndexFileDataCompare(const QString& RightDataPath, const QString& LeftDataPath);
	// 阻塞等待指定索引页面完全加载（最多3秒超时）
	void WaitForPageLoaded(int index);

protected:
	// 关闭事件处理
	void closeEvent(QCloseEvent* event) override;

private:

	int CurrentIsDenois(ExamRecord record);
	QString SelectImagePath(ExamRecord record);

	// 根据图像路径判断属于哪个记录
	QString DetermineRecordPathFromImagePath(const QString& imagePath) const;

	// 根据记录路径获取对应的ExamRecord
	ExamRecord GetRecordByPath(const QString& recordPath) const;

	// 获取指定模式下的所有截图路径
	QStringList GetScreenshotPathsForMode(int mode) const;



	// 清理对话框状态
	void ClearDialogState();
	// 获取打印模板类型
	PrintMode_Html getPrintMode(const ScanningRange_Print& mode_id, const ViewMode_Print& m_HeadBtnMode, const PrintContent_Print& m_PrintContent, const ScanningMode_Print& m_ScanningMode_Print);
	// 获取格式化日期时间
	QString formatDateTime(const QDateTime& time);
	// 根据检查项填充扫描参数 (scanLength/scanWidth或spec) true ->长度和宽度， false->规格
	void fillScanParams(const ExamItem* item, QString& scanLength, QString& scanWidth, QString& spec,const bool& mbool);
	// 计算年龄
	QString calculateAgeOrWeeks(const QDate& birth, const QDate& current = QDate::currentDate());
	// 文件打印
	void printPdfFilesToPrinter(const QStringList& pdfPaths, QPrinter& printer);
	// pdf合并
	void mergePdfFiles(const QStringList& pdfPaths, const QString& outputPath);



	// 初始化
	void init();
	
	// 初始化数据
	void initData();

	// 初始化界面
	void initWidget();

	// 初始化样式
	void initStyle();

	// 信号链接
	void initSignalLink();

	// QImage与cv::Mat的转换
	cv::Mat QImageToMat(const QImage& qimg);
	QImage MatToQImage(const cv::Mat& mat);

	// 文件复制
	bool copyFileToPath(const QString& sourceFilePath, const QString& destFilePath);

	// 获取html中 image的size
	QSize getImageSlotSize(const QString& templatePath, const QString& placeholder);

	// 获取配置文件中的3mm,6mm,12mm定义的像素高度 单位像素长度um/px
	void setXMLDepthofFieldToPx();

	// 总页数设置 包含翻页控件禁用控制
	void setAllPage();

	// 当前页设置 包含翻页控件禁用控制
	void setNowPage(const int& page);

	// 打印内容处理
	void PrintContentProcessing(const bool& flag);

	// 打印模板基础信息填充
	ReportData PrintBasicInformationFilling();

	// octa打印
	void OCTAPrint(ReportData& mReportData);

	// 单线-辐射-十字切片-3D视盘
	void SingleSheetPrinting(ReportData& mReportData, const QList<Print_CheckedFileData>&  CheckedList);

	// 双轴对比 十字
	void BiaxialContrastPrinting(ReportData& mReportData, const QList<Print_CheckedFileData>& CheckedList);

	// 单张双眼对比 共2enface(3D小范围再加2张小范围enface)，2b-scan
	void BinocularContrastSingle(ReportData& mReportData, const QList<Print_CheckedFileData>& RightCheckedList, const QList<Print_CheckedFileData>& LeftCheckedList);

	// 双轴对比 十字 双眼
	void DoubleBiaxialContrastPrinting(ReportData& mReportData, const QList<Print_CheckedFileData>& RightCheckedList, const QList<Print_CheckedFileData>& LeftCheckedList);

	// 双眼对比 临时函数
	void TemporaryBinocularContrast();

private slots:
	void slotBtnLastClicked();							// 上一页

	void slotBtnNextClicked();							// 下一页

	void slotBtnPrintClicked();							// 打印

	void slotBtnHistoryPrintClicked();					// 历史打印

	void onImageSelectionChanged(const QString& imagePath, bool isChecked);		// 图像选择槽函数,

private:
	Ui::PrintReportDialog *ui;


	int m_ComboxIndex;

	// 3D视盘3D显示是否打印
	Qt::CheckState m_3DViewState;

	std::vector<std::vector<std::vector<int>>> m_MainWindowLayerData;

	// 图像选择面板
	class ImageSelectionPanel* p_ImageSelectionPanel;

	// 记录当前截图路径，用于模式切换检测
	QString m_currentScreenShotPath;											//当前截图路径
	QStringList m_currentScreenshotPaths;

	QString m_lastSelectionKey;													// 上次选择的图像路径组合，用于缓存判断

	int m_followUpJpgPages;														// 随访模式的JPG页数  
	int m_doubleEyeJpgPages;													// 双眼模式的JPG页数
	int m_averagePages;															// 平均模式下的平均图像页数


	OCTAPrintWidget* p_OCTAPrintWidget = NULL;									// OCTAPrintWidget智能指针
	QList<QImage> nowImages;													// 已选图片处理集合

	std::vector<int> m_checkBoxIndex;											// 单独视窗选择索引List
	std::vector<int> m_LeftcheckBoxIndex;										// 双眼对比 左眼选择索引
	std::vector<int> m_RightcheckBoxIndex;										// 双眼对比 右眼选择索引
	std::vector<int> m_LastcheckBoxIndex;										// 随访 前一次选择索引
	std::vector<int> m_NowcheckBoxIndex;										// 随访 这一次选择索引

	QList<Print_CheckedFileData>  m_CheckedFileDataList;						// 已选文件信息 - 单眼
	QList<Print_CheckedFileData>  m_CheckedDataList;							// 当前显示的图片信息(打印预览左侧图片管理用)

	QList<Print_CheckedFileData>  m_CheckedFileDataList_Right_Last;				// 已选文件信息 - 双眼右 随访 旧
	QList<Print_CheckedFileData>  m_CheckedFileDataList_Left_Now;				// 已选文件信息 - 双眼左 随访 新
	QList<Print_CheckedFileData>  m_CheckedDataListRight;						// 当前显示的图片信息(打印预览左侧图片管理用) - 双眼右 随访 旧
	QList<Print_CheckedFileData>  m_CheckedDataListLeft;						// 当前显示的图片信息(打印预览左侧图片管理用) - 双眼左 随访 新

	DisplayType_Print	m_DisplayType;											// 当前显示类型 切片,双轴
	ViewMode_Print		m_ViewMode;												// 当前显示模式 单眼 随访 双眼
	ScanningMode_Print	m_ScanningMode;											// 扫描模式 单线 十字 辐射...

	int m_AllPage;										// 总页数

	int m_3mmHeight;									// 3mm景深像素高度
	int m_6mmHeight;									// 6mm景深像素高度
	int m_12mmHeight;									// 12mm景深像素高度

	double m_6mmStandardPixelUnit;						// 3，6mm单位像素长度
	double m_12mmStandardPixelUnit;						// 12mm单位像素长度

	bool m_BdrawOffset;									// 是否绘制导航线
	bool m_BdrawLayering;								// 是否绘制分层线

	ExamItem m_ExamItem;								// 数据库 采集模式基础信息
	ExamReport m_Report;								// 数据库 病人基础信息

	ExamRecord m_Record;								// 数据库 单眼 当前采集信息

	ExamRecord m_LastRecord;							// 随访 之前采集数据
	ExamRecord m_NowRecord;								// 随访 当前采集数据

	ExamRecord m_LeftRecord;							// 双眼 左眼采集数据
	ExamRecord m_RightRecord;							// 双眼 右眼采集数据

	std::vector<ExamRecord> m_RanDomRecordVec;			// 数据库 随访对比 采集信息  0->Last 1->Now
	std::vector<ExamRecord> m_DoubleRecordVec;			// 数据库 双眼对比 采集信息  0->Left 1->Right

	QList<ReportData> m_ShowReportDataList;				// 当前显示列表

};

#define PrintReportDialogInstance PrintReportDialog::GetInstance()
