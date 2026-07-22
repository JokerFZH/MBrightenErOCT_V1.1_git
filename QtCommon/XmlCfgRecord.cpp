#include "XmlCfgRecord.h"


bool XmlCfgRecord::GetDomDoc(QString filepath, QDomDocument& doc)
{
    QFile file(filepath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    if (!doc.setContent(&file)) {
        return false;
    }
    file.close();

    return true;
}

void   XmlCfgRecord::SaveDomDoc(QString filepath, QDomDocument& doc)
{
    // 保存文件
    QFile file(filepath);
    if (file.open(QIODevice::WriteOnly)) {
        QTextStream out(&file);
        //doc.code("UTF-8");  // 设置编码    
        doc.save(out, 4);
        file.close();
    }
}

QString  XmlCfgRecord::GetCfgParaFromNode(QDomDocument& doc, QString paraName,QString defData)
{
    QDomElement ele = doc.documentElement();
    QString d211d = ele.nodeName();
    QStringList  elementList = paraName.split('/');
    QDomElement dddd = ele.firstChildElement();
    QString d2d = dddd.nodeName();
    QDomElement dd = ele.firstChildElement(elementList[0]);

    for (QString var : elementList)
    {
        ele = ele.firstChildElement(var);
        if (ele.isNull())
        {
            return defData;
        }
    }
 
    return ele.text();
}
bool  XmlCfgRecord::SetCfgParaFromNode(QDomDocument &doc, QString paraName, QString data)
{
    QDomElement ele = doc.documentElement();
    QString d211d = ele.nodeName();
    QStringList  elementList =  paraName.split('/');
    QDomElement dddd = ele.firstChildElement();
    QString d2d =dddd.nodeName();
    QDomElement dd = ele.firstChildElement(elementList[0]);
    for (QString var : elementList)
    {
        ele = ele.firstChildElement(var);
        if (ele.isNull())
        {
            return false;
        }
    }
    ele.firstChild().setNodeValue(data);
    return true;
 }