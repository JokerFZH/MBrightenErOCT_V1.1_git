#ifndef REPORTDATA_H
#define REPORTDATA_H

#include <QString>

// 模板地址
namespace PrintModePaths {

	// 具体文件路径
	constexpr auto SINGLE_LINE_NO_TREND_PATH				= "../conf/PrintTemplate/单张不带趋势图.html";
	constexpr auto CROSS_PATH_PATH							= "../conf/PrintTemplate/十字.html";

	constexpr auto SINGLE_LINE_NO_TREND_COMPARE_PATH		= "../conf/PrintTemplate/单张不带趋势图对比.html";
	constexpr auto SINGLE_LINE_NO_TREND_COMPARE_TIME_PATH = "../conf/PrintTemplate/单张不带趋势图随访对比.html";

	constexpr auto SINGLE_LINE_WITH_TREND_PATH				= "../conf/PrintTemplate/单线带趋势图.html";

	constexpr auto LINE_PRECISE_NO_TREND_PATH_3D			= "../conf/PrintTemplate/精准不带趋势图3D.html";
	constexpr auto PRECISE_COMPARE_PATH_3D					= "../conf/PrintTemplate/精准对比3D.html";
	constexpr auto CROSS_PRECISE_COMPARE_PATH				= "../conf/PrintTemplate/十字对比.html";
	constexpr auto CROSS_PRECISE_COMPARE_TIME_PATH			= "../conf/PrintTemplate/随访十字对比.html";

	constexpr auto SINGLE_LINE_PRECISE_TREND_PATH			= "../conf/PrintTemplate/单线精准趋势图.html";
	constexpr auto SINGLE_LINE_WITH_TREND_FOLLOW_UP_PATH	= "../conf/PrintTemplate/单线带趋势图随访.html";

	constexpr auto OCTA_PATH								= "../conf/PrintTemplate/OCTA.html";
}

// 通用OCT报告数据结构
// 覆盖：单线/单线精准/十字/十字精准 所有单图/双图/四图/带趋势图/随访对比模板
struct ReportData
{
	// ==============================
	// 通用头部
	// ==============================
	QString reportType;      // 报告类型：单线/单线(精准)/十字/十字(6*6)
	QString hospitalName;    // 医院名称
	QString reportTag;       // 左右眼眼别是否显示
	QString eyeSide;         // 眼别：左眼(OS)/右眼(OD)/双眼(OU)

	// ==============================
	// 患者基础信息
	// ==============================
	QString patientName;     // 姓名
	QString patientId;       // 患者ID
	QString gender;          // 性别
	QString birthDate;       // 出生日期(含年龄)

	// ==============================
	// 通用扫描参数
	// ==============================
	QString scanLength;      // 长度
	QString scanDepth;       // 景深
	QString scanWidth;       // 宽度
	QString spec;            // 规格（如6.00mm*6.00mm）

	QString OCTAPath;		// OCTA图片路径
	// ==============================
	// 单图报告参数
	// ==============================
	QString octEnfacePath;					// enface图路径
	QString octEnfacePrecisePath;			// enface精准图路径
	QString octImagePath;					// OCT主图路径
	QString trendImagePath;					// 趋势图路径（空则不显示）
	QString acquisitionTime;				// 采集时间
	QString averageValue;					// 平均
	QString indexValue;						// 索引
	QString directionAngle;					// 方向角
	double	Angle;							// 方向角(double)
	QString scale;							// 标尺：200um

	// ==============================
	// 双图报告参数
	// ==============================
	QString octEnfacePathSecond;			// enface图路径
	QString octEnfacePrecisePathSecond;		// enface精准图路径
	QString octImagePathSecond;				// OCT主图路径
	QString trendImagePathSecond;			// 趋势图路径（空则不显示）
	QString acquisitionTimeSecond;			// 采集时间
	QString averageValueSecond;				// 平均
	QString indexValueSecond;				// 索引
	QString directionAngleSecond;			// 方向角
	double	AngleSecond;					// 方向角(double)
	QString scaleSecond;					// 标尺：200um
	// 扫描参数
	QString scanLengthSecond;				// 长度
	QString scanDepthSecond;				// 景深
	QString scanWidthSecond;				// 宽度
	QString specSecond;						// 规格（如6.00mm*6.00mm）

	// ==============================
	// 三图报告参数
	// ==============================
	QString octEnfacePathThird;				// enface图路径
	QString octEnfacePrecisePathThird;		// enface精准图路径
	QString octImagePathThird;				// OCT主图路径
	QString trendImagePathThird;			// 趋势图路径（空则不显示）
	QString acquisitionTimeThird;			// 采集时间
	QString averageValueThird;				// 平均
	QString indexValueThird;				// 索引
	QString directionAngleThird;			// 方向角
	double		AngleThird;					// 方向角(double)
	QString scaleThird;						// 标尺：200um
	// 扫描参数
	QString scanLengthThird;				// 长度
	QString scanDepthThird;					// 景深
	QString scanWidthThird;					// 宽度
	QString specThird;						// 规格（如6.00mm*6.00mm）

	// ==============================
	// 四图报告参数
	// ==============================
	QString octEnfacePathFourth;			// enface图路径
	QString octEnfacePrecisePathFourth;		// enface精准图路径
	QString octImagePathFourth;				// OCT主图路径
	QString trendImagePathFourth;			// 趋势图路径（空则不显示）
	QString acquisitionTimeFourth;			// 采集时间
	QString averageValueFourth;				// 平均
	QString indexValueFourth;				// 索引
	QString directionAngleFourth;			// 方向角
	double	AngleFourth;					// 方向角(double)
	QString scaleFourth;					// 标尺：200um
	// 扫描参数
	QString scanLengthFourth;				// 长度
	QString scanDepthFourth;				// 景深
	QString scanWidthFourth;				// 宽度
	QString specFourth;						// 规格（如6.00mm*6.00mm）

	// ==============================
	// 底部诊断与签字
	// ==============================
	QString evaluation;      // 评价
	QString signature;       // 医师签字
	QString reportTime;      // 报告时间

	// 使用构造函数进行初始化
	void clear()
	{
		reportType = "";
		hospitalName = "";
		reportTag = "";
		eyeSide = "";
		patientName = "";
		patientId = "";
		gender = "";
		birthDate = "";
		scanLength = "";
		scanDepth = "";
		scanWidth = "";
		spec = "";
		OCTAPath = "";
		octEnfacePath = "";
		octEnfacePrecisePath = "";
		octImagePath = "";
		trendImagePath = "";
		acquisitionTime = "";
		averageValue = "";
		indexValue = "";
		directionAngle = "";
		Angle = -1;
		scale = "";
		octEnfacePathSecond = "";
		octEnfacePrecisePathSecond = "";
		octImagePathSecond = "";
		trendImagePathSecond = "";
		acquisitionTimeSecond = "";
		averageValueSecond = "";
		indexValueSecond = "";
		directionAngleSecond = "";
		AngleSecond = -1;
		scaleSecond = "";
		scanLengthSecond = "";
		scanDepthSecond = "";
		scanWidthSecond = "";
		specSecond = "";
		octEnfacePathThird = "";
		octEnfacePrecisePathThird = "";
		octImagePathThird = "";
		trendImagePathThird = "";
		acquisitionTimeThird = "";
		averageValueThird = "";
		indexValueThird = "";
		directionAngleThird = "";
		AngleThird = -1;
		scaleThird = "";
		scanLengthThird = "";
		scanDepthThird = "";
		scanWidthThird = "";
		specThird = "";
		octEnfacePathFourth = "";
		octEnfacePrecisePathFourth = "";
		octImagePathFourth = "";
		trendImagePathFourth = "";
		acquisitionTimeFourth = "";
		averageValueFourth = "";
		indexValueFourth = "";
		directionAngleFourth = "";
		AngleFourth = -1;
		scaleFourth = "";
		scanLengthFourth = "";
		scanDepthFourth = "";
		scanWidthFourth = "";
		specFourth = "";
		evaluation = "";
		signature = "";
		reportTime = "";
	}
	ReportData()
	{
		clear();
	}
};


// 打印模板
enum class PrintMode_Html {
	PrintMode_Html_SingleLineNoTrend = 0,			// 单张			不带趋势图
	PrintMode_Html_Cross,							// 十字			不带

	PrintMode_Html_SingleLineNoTrendFollowUp,		// 单张对比		不带趋势图
	PrintMode_Html_CrossCompareNoTrend,				// 十字对比		不带趋势图

	PrintMode_Html_SingleLineWithTrend,				// 单张带趋势图

	PrintMode_Html_PreciseNoTrend_3D,				// 精准3D		不带趋势图
	PrintMode_Html_PreciseCompareNoTrend3D,			// 精准对比3D	不带趋势图
	PrintMode_Html_CrossPreciseCompare_NoTrend,		// 十字对比		不带趋势图

	PrintMode_Html_SingleLinePreciseTrend,			// 单线精准		带趋势图
	PrintMode_Html_SingleLineWithTrendFollowUp,		// 单线随访		带趋势图(大范围和精准同模板)

	PrintMode_Html_OCTAPrintMode,					// OCTA打印模板
	PrintMode_Html_SingleLineNoTrendFollowTimeUp,		// 单张随访对比		不带趋势图
	PrintMode_Html_TimeCrossCompareNoTrend,				// 随访十字对比		不带趋势图

	PrintMode_Html_ErrorPrintMode = 999,			// 	空
};

// 扫描范围
enum class ScanningRange_Print
{
	ScanningRange_Print_LargeScale = 0,				// 大范围
	ScanningRange_Print_PreciseScanning = 1,		// 精准扫描
	ScanningRange_Print_OCTAItems = 2,				// OCTA
};

// 查看模式
enum class ViewMode_Print
{
	ViewMode_Print_MonocularAnalysis	= 0,		// 单眼分析
	ViewMode_Print_FollowUpComparison	= 1,		// 随访对比
	ViewMode_Print_BinocularComparison	= 2,		// 双眼对比
};

enum class PrintContent_Print
{
	PrintContent_Print_NoTrendChart			= 0,			// 无趋势图
	PrintContent_Print_IncludesTrendChart	= 1,			// 包含趋势图
};

// 扫描模式 表exam_item->mode字段 bscan_repeat字段
enum class ScanningMode_Print
{
	ScanningMode_Print_Single = 0,			// 单线
	ScanningMode_Print_Cross,				// 十字
	ScanningMode_Print_scatter,				// 辐射
	ScanningMode_Print_grid,				// 网格_栅格
	ScanningMode_Print_3D_OCT,				// 3D OCT
	ScanningMode_Print_3D_OCTA,				// OCTA



	ScanningMode_Print_ERROR = 999

};

// 显示类型 根据 OCTInfoWidget.h 按钮转换
enum class DisplayType_Print
{
	DisplayType_Print_Struct = 0,		// 结构显示按钮ID
	DisplayType_Print_3D,				// 3D显示按钮ID
	DisplayType_Print_Capture,			// 抓拍显示按钮ID
	DisplayType_Print_OCTA,				// OCTA显示按钮ID
	DisplayType_Print_Section,			// 切片显示
	DisplayType_Print_BiaxialContrast	// 双轴对比

};

#endif // REPORTDATA_H