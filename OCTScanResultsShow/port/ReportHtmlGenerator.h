#ifndef REPORTHTMLGENERATOR_H
#define REPORTHTMLGENERATOR_H

#include <QString>
#include "ReportData.h"
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QImage>
#include <QImageReader>
#include <QBuffer>
#include <QByteArray>
#include <QFile>
#include <QDebug>

class ReportHtmlGenerator
{
public:
    ReportHtmlGenerator() = default;
	// 核心：TIFF文件转 Base64 图片字符串
	QString tiffToBase64(const QString& tiffPath);
    // 从指定HTML模板生成最终报告
    QString generateReport(const ReportData &data, const PrintMode_Html& mode);

    // 获取模板地址
    QString getPrintModeHtmlPath(PrintMode_Html myMode);
	
private:
    // 统一变量替换：{{key}} -> value（空值显示"无"）
    void replaceVar(QString &html, const QString &key, const QString &value);
};

#endif // REPORTHTMLGENERATOR_H