#include "ReportHtmlGenerator.h"
#include <QFile>
#include <QTextStream>

QString ReportHtmlGenerator::tiffToBase64(const QString& tiffPath)
{
	// 1. 读取TIFF图片（Qt6自带TIFF解码器，无需额外插件）
	QImageReader reader(tiffPath);
	reader.setAutoTransform(true);
	QImage tiffImage = reader.read();

	if (tiffImage.isNull()) {
		qDebug() << "TIFF加载失败：" << reader.errorString();
		return "";
	}

	// 2. 将TIFF转为PNG格式，写入内存缓冲区
	QByteArray imageData;
	QBuffer buffer(&imageData);
	buffer.open(QIODevice::WriteOnly);
	tiffImage.save(&buffer, "PNG"); // 转为PNG（HTML100%兼容）
	buffer.close();

	// 3. 转为Base64，拼接HTML可用的图片字符串
	QString base64 = imageData.toBase64();
	return QString("data:image/png;base64,%1").arg(base64);
}

QString ReportHtmlGenerator::generateReport(const ReportData &data, const PrintMode_Html& mode)
{
    QString HtmlPath = getPrintModeHtmlPath(mode);
    QFile file(HtmlPath);
    if (!file.open(QFile::ReadOnly | QFile::Text))
        return QString();

    QTextStream stream(&file);
    QString html = stream.readAll();
    file.close();

    // 通用头部
    replaceVar(html, "reportType", data.reportType);
    replaceVar(html, "hospitalName", data.hospitalName);
    replaceVar(html, "reportTag", data.reportTag);
    replaceVar(html, "eyeSide", data.eyeSide);

    // 患者信息
    replaceVar(html, "patientName", data.patientName);
    replaceVar(html, "patientId", data.patientId);
    replaceVar(html, "gender", data.gender);
    replaceVar(html, "birthDate", data.birthDate);

    // 通用扫描参数
    replaceVar(html, "scanLength", data.scanLength);
    replaceVar(html, "scanDepth", data.scanDepth);
    replaceVar(html, "scanWidth", data.scanWidth);
	replaceVar(html, "spec", data.spec);

	// OCTA
	replaceVar(html, "OCTAPath", data.OCTAPath);

    // 单图参数
    replaceVar(html, "acquisitionTime", data.acquisitionTime);
    replaceVar(html, "averageValue", data.averageValue);
    replaceVar(html, "indexValue", data.indexValue);
    replaceVar(html, "directionAngle", data.directionAngle);
    replaceVar(html, "scale", data.scale);
	replaceVar(html, "octImagePath", data.octImagePath);
	replaceVar(html, "octEnfacePath", data.octEnfacePath);
	replaceVar(html, "octEnfacePrecisePath", data.octEnfacePrecisePath);
    replaceVar(html, "trendImagePath", data.trendImagePath);

	// 双图
	replaceVar(html, "octEnfacePathSecond", data.octEnfacePathSecond);
	replaceVar(html, "octEnfacePrecisePathSecond", data.octEnfacePrecisePathSecond);
	replaceVar(html, "octImagePathSecond", data.octImagePathSecond);
	replaceVar(html, "trendImagePathSecond", data.trendImagePathSecond);
	replaceVar(html, "acquisitionTimeSecond", data.acquisitionTimeSecond);
	replaceVar(html, "averageValueSecond", data.averageValueSecond);
	replaceVar(html, "indexValueSecond", data.indexValueSecond);
	replaceVar(html, "directionAngleSecond", data.directionAngleSecond);
	// 扫描参数
	replaceVar(html, "scanLengthSecond", data.scanLengthSecond);
	replaceVar(html, "scanDepthSecond", data.scanDepthSecond);
	replaceVar(html, "scanWidthSecond", data.scanWidthSecond);
	replaceVar(html, "specSecond", data.specSecond);

	// 三图
	replaceVar(html, "octEnfacePathThird", data.octEnfacePathThird);
	replaceVar(html, "octEnfacePrecisePathThird", data.octEnfacePrecisePathThird);
	replaceVar(html, "octImagePathThird", data.octImagePathThird);
	replaceVar(html, "trendImagePathThird", data.trendImagePathThird);
	replaceVar(html, "acquisitionTimeThird", data.acquisitionTimeThird);
	replaceVar(html, "averageValueThird", data.averageValueThird);
	replaceVar(html, "indexValueThird", data.indexValueThird);
	replaceVar(html, "directionAngleThird", data.directionAngleThird);
	// 扫描参数
	replaceVar(html, "scanLengthThird", data.scanLengthThird);
	replaceVar(html, "scanDepthThird", data.scanDepthThird);
	replaceVar(html, "scanWidthThird", data.scanWidthThird);
	replaceVar(html, "specThird", data.specThird);

	// 四图
	replaceVar(html, "octEnfacePathFourth", data.octEnfacePathFourth);
	replaceVar(html, "octEnfacePrecisePathFourth", data.octEnfacePrecisePathFourth);
	replaceVar(html, "octImagePathFourth", data.octImagePathFourth);
	replaceVar(html, "trendImagePathFourth", data.trendImagePathFourth);
	replaceVar(html, "acquisitionTimeFourth", data.acquisitionTimeFourth);
	replaceVar(html, "averageValueFourth", data.averageValueFourth);
	replaceVar(html, "indexValueFourth", data.indexValueFourth);
	replaceVar(html, "directionAngleFourth", data.directionAngleFourth);
	// 扫描参数
	replaceVar(html, "scanLengthFourth", data.scanLengthFourth);
	replaceVar(html, "scanDepthFourth", data.scanDepthFourth);
	replaceVar(html, "scanWidthFourth", data.scanWidthFourth);
	replaceVar(html, "specFourth", data.specFourth);

    // 底部
    replaceVar(html, "evaluation", data.evaluation);
    replaceVar(html, "signature", data.signature);
    replaceVar(html, "reportTime", data.reportTime);

    return html;
}

QString ReportHtmlGenerator::getPrintModeHtmlPath(PrintMode_Html myMode)
{
	switch (myMode)
	{
	case PrintMode_Html::PrintMode_Html_SingleLineNoTrend:
		return QString(PrintModePaths::SINGLE_LINE_NO_TREND_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_PreciseNoTrend_3D:
		return QString(PrintModePaths::LINE_PRECISE_NO_TREND_PATH_3D);
		break;
	case PrintMode_Html::PrintMode_Html_SingleLineNoTrendFollowUp:
		return QString(PrintModePaths::SINGLE_LINE_NO_TREND_COMPARE_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_SingleLineWithTrend:
		return QString(PrintModePaths::SINGLE_LINE_WITH_TREND_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_SingleLinePreciseTrend:
		return QString(PrintModePaths::SINGLE_LINE_PRECISE_TREND_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_SingleLineWithTrendFollowUp:
		return QString(PrintModePaths::SINGLE_LINE_WITH_TREND_FOLLOW_UP_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_Cross:
		return QString(PrintModePaths::CROSS_PATH_PATH);
		break;
 	case PrintMode_Html::PrintMode_Html_PreciseCompareNoTrend3D:
		return QString(PrintModePaths::PRECISE_COMPARE_PATH_3D);
		break;
	case PrintMode_Html::PrintMode_Html_CrossPreciseCompare_NoTrend:
	case PrintMode_Html::PrintMode_Html_CrossCompareNoTrend:
		return QString(PrintModePaths::CROSS_PRECISE_COMPARE_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_OCTAPrintMode:
		return QString(PrintModePaths::OCTA_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_SingleLineNoTrendFollowTimeUp:
		return QString(PrintModePaths::SINGLE_LINE_NO_TREND_COMPARE_TIME_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_TimeCrossCompareNoTrend:
		return QString(PrintModePaths::CROSS_PRECISE_COMPARE_TIME_PATH);
		break;
	case PrintMode_Html::PrintMode_Html_ErrorPrintMode:
		return QString();
		break;
	default:
		break;
	}
}

void ReportHtmlGenerator::replaceVar(QString &html, const QString &key, const QString &value)
{
	if (!value.isEmpty() && key.contains("Path"))
	{
		QString ss = QUrl::fromLocalFile(value).toString();
		html.replace("{{" + key + "}}", ss);
	}
	else 
	{
		html.replace("{{" + key + "}}", value.isEmpty() ? "" : value);
	}
}