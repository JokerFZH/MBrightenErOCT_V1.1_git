#pragma once

#include <QWidget>
#include <QModelIndex>
#include "../DBControl/Common.h"

QT_BEGIN_NAMESPACE
namespace Ui { class OCTInfoWidget; };
QT_END_NAMESPACE

class QPushButton;
class QStandardItemModel;
class FtpCustomLoader;

/**
 * @brief OCT信息显示控件类
 * @details 用于显示OCT扫描结果信息，包括扫描日期列表、扫描模式列表等
 *          支持日期排序、记录选择、FTP上传、Orthanc上传等功能
 */
class OCTInfoWidget : public QWidget
{
	Q_OBJECT

public:
	OCTInfoWidget(QWidget* parent = nullptr);

	~OCTInfoWidget();

signals:
	// 显示按钮切换信号
	void signalDisplayBtnToggled(int id, bool isChecked, const QString& oripath);

	// 双击扫描模式信号
	void signalDoubleScanModelClicked(const QString& ScanMode, const QString& Date, const int& EyeInfo);

	// 重置扫描模型信息信号
	void signalResetScanModelInfo(int exam_id, int record_id);

	void signalFollowUpRecordSelected(bool isLastRecord, const ExamRecord& record);

	void signalRequestShowLoadingOverlay();

public:
	// 隐藏显示按钮组
	void HideBtnGroupDisplay();

	void updateExamUI(int curExamId);

	void updateCalcPicUI(int state);

	// 设置病人信息
	void SetPatientInfo(const ExamReport& report, const ExamRecord& record);

	// 设置头部按钮组选中ID
	void SetHeadBtnGroupCheckedId(int id);

	// 初始化扫描日期列表
	void InitScanDate(QList<ExamReport> listExamReport);

	// CURL写入回调函数（用于HTTP响应数据接收）
	static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
		((std::string*)userp)->append((char*)contents, size * nmemb);
		return size * nmemb;
	}

	// 切换顶部按钮时，隐藏抓拍和3D按钮（用于随访和双眼模式）
	void HideBtnRandom3D(int id);

	// 根据日期选择tableview1中的行并加载数据
	bool SelectDateRowAndLoadData(const QDate& targetDate, int examId);

	// 根据ExamRecord在tableview2中查找并选中对应行
	bool SelectTableView2RowForRecord(const ExamRecord& record);

	void SetCaseMode(int recordBase);

	void ResetFollowUpState();     // 重置随访“以前/现在”选择状态
	void LockFollowUpSelection();     // 锁定随访选择

private:
	// 初始化控件
	void Init();

	// ========== 辅助方法 ==========

	// 设置表格视图1（扫描日期列表）
	void setupTableView();

	// 设置表格视图2（扫描模式列表）
	void setupTableView2();

	// 重置显示按钮状态（取消所有选中）
	void resetDisplayButtons();

	// 设置按钮组互斥状态
	void setDisplayButtonsExclusive(bool exclusive);

	// 从眼别文本获取眼别类型
	int getEyeTypeFromText(const QString& eyeText);

	// 从眼别类型获取眼别文本
	QString getEyeTextFromType(int eyeType);

	// 验证模型索引是否有效
	bool isValidModelIndex(int row, int col, QStandardItemModel* model);

	// 根据examId和recordId查找记录
	ExamRecord* findRecordById(int examId, int recordId);

	// 检查记录是否有抓拍图片
	bool hasSnapImages(const ExamRecord& record);

	// 更新按钮可见性（根据扫描模式和是否有抓拍图片）
	void updateButtonVisibility(const QString& mode, int bscanRepeat, bool hasSnap, const QString& ScanMode);

	// 确定默认按钮ID
	int determineDefaultButton(const QString& mode, int bscanRepeat, bool hasSnap);

	// 选中默认按钮
	void selectDefaultButton(int buttonId, ExamRecord* record);

	// 填充模式表格数据
	void fillModeTable(const QList<ExamRecord>& records);

	// 查找并选中匹配的记录
	bool findAndSelectRecord(const ExamRecord& record);

	// 处理表格视图2的点击事件
	void handleTableView2Clicked(const QModelIndex& index);

	// 处理FTP上传
	void handleFtpUpload(const QModelIndex& index);

	// 处理Orthanc上传
	void handleOrthancUpload();

	// ========== 业务逻辑方法 ==========

	// 比较两个字符串（支持Unicode规范化）
	bool PriCompareString(const QString& s1, const QString& s2);

	// 判断当前记录是否去噪
	int CurrentIsDenois(ExamRecord record);

	// 选择图片路径（根据去噪状态）
	QString SelectImagePath(ExamRecord record);

	// 将TIFF图片转换为DICOM格式
	void ConvertTiffToDicom(const QString& tiffpath, const QString& dicomPath);

	//上传DICOM文件到Orthanc服务器
	void UploadToOrthanc(const QString& orthancUrl, const QString& dicomFilePath);
	//写操作日志
	void writeOperationLog(const QString& filePath, const QString& operation,
		int recordId, const QString& details = QString());

private slots:
	// 显示按钮组切换槽函数
	void slotBtnGroupToggled(int id, bool isChecked);

	//日期按钮点击槽函数
	void slotBtnDateTextClicked(int id, bool isChecked);

	// 扫描模式显示点击槽函数
	void slotScanModelShowClicked(const QString&, const QString&, const int&, const int&, const int&, const QString& mode, const int& bscan_repeat);

	// 刷新按钮点击槽函数
	void slotBtnRefreshClicked();
	void slotBtnRetinalThicknessClicked();

	// 显示上下文菜单槽函数
	void slotShowContextMenu(const QPoint& pos);

	// 表头点击槽函数（用于排序）
	void slotHeaderClicked(int logicalIndex);
	void processPendingTableView2Click();
private:
	// ========== 成员变量 ==========
	Ui::OCTInfoWidget *ui;

	// 当前检查报告
	ExamReport m_ExamReport;
	// 当前检查记录
	ExamRecord m_ExamRecord;
	// 当前检查项目
	ExamItem m_ExamItem;

	// 头部按钮组选中ID
	int m_HeadCheckedID;

	// 检查报告列表
	QList<ExamReport> m_ListReport;

	// 当前检查ID
	int m_ExamId;
	// 当前记录ID
	int m_InfoId;
	// 当前选中的行索引
	QModelIndex m_RowIndex;

	// 扫描日期模型
	QStandardItemModel* p_model;
	// 日期列表表头
	QStringList m_DateStrlist;
	// 是否正序排序
	bool m_IsAscending;

	// 扫描模式模型
	QStandardItemModel* p_modelMode;
	// 模式列表表头
	QStringList m_ModeStrlist;

	// FTP加载器指针
	FtpCustomLoader* p_loader;

	// 记录列表
	QList<ExamRecord> m_RecordList;

	// 病例检索模式:0=按照patient_id进行检索，1=按照identity_card进行检索
	int m_RecordBase;

	// tableView的行索引到ExamReport的映射
	QMap<int, ExamReport> m_RowToReportMap;

	bool m_FollowUpFirstClick = true;   // true=等待选择"以前"记录
	bool m_FollowUpLocked = false;		// 随访是否已锁死
	int     m_pendingClickRow = -1;
	// ========== 常量定义 ==========
	int m_curDateTextId = 0;
	/* 注意！！！
	// 关联ReportData.h 中的 DisplayType_Print, ViewMode_Print,修改下列参数时，
	*/

	// 结构显示按钮ID
	static constexpr int BUTTON_STRUCT = 0;
	// 3D显示按钮ID
	static constexpr int BUTTON_3D = 1;
	// 抓拍显示按钮ID
	static constexpr int BUTTON_CAPTURE = 2;
	// OCTA显示按钮ID
	static constexpr int BUTTON_OCTA = 3;
	//切片显示
	static constexpr int BUTTON_SECTION = 4;
	//双轴对比
	static constexpr int BUTTON_2AXIS = 5;
	//视网膜厚度
	static constexpr int BUTTON_RetinalT = 6;

	// 正常模式
	static constexpr int HEAD_MODE_NORMAL = 0;
	// 随访模式
	static constexpr int HEAD_MODE_FOLLOWUP = 1;
	// 双眼模式
	static constexpr int HEAD_MODE_BOTH_EYES = 2;
};