#pragma once




#include <QtCore/QFile>   
#include <QtXml\QtXml>
#include <QtXml\QDomDocument> 

#include "qtcommon_global.h"


/*
    QXmlStreamReader xmlReader(&file);
    XmlCfgRecord::GetCfgParaFromNode(doc, "ScanProcess/fXRangeV/Data");
    XmlCfgRecord::SetCfgParaFromNode(doc, "ScanProcess/fXRangeV/Data", "dddd");
    QFile file1("../conf/OCT_params_default111.xml");
    if (!file1.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        return;
    }
    QTextStream out(&file1);
    out << doc.toString();
    file1.close();
*/
QTCOMMON_EXPORT class XmlCfgRecord
{
public:
    static bool GetDomDoc(QString filepath, QDomDocument& doc);

    static int   GetCfgParaFromNodeInt(QDomDocument& doc, QString paraName,int detaultData = 0)
    {
        QString str = GetCfgParaFromNode(doc, paraName);
        if (str == "")
        {
            return detaultData;
        }
        else 
        {
            return  str.toInt();
        }
    }
    static double   GetCfgParaFromNodeDouble(QDomDocument& doc, QString paraName)
    {
        return GetCfgParaFromNode(doc, paraName).toDouble();
    }
    static std::string   GetCfgParaFromNodeStdString(QDomDocument& doc, QString paraName)
    {
        return GetCfgParaFromNode(doc, paraName).toStdString();
    }
        
    static QString  GetCfgParaFromNode(QDomDocument& doc, QString paraName, QString defData = "");
    static bool  SetCfgParaFromNode(QDomDocument &doc, QString paraName, QString data);

    static void  SaveDomDoc(QString filepath, QDomDocument& doc);
};

