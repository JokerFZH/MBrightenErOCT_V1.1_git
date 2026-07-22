#include "GlobalModel.h"

#include <algorithm>
#include <iterator>

#include "../QtCommon/XmlCfgRecord.h"
GlobalModel*  GlobalModel::_ins = 0;

GlobalModel*  GlobalModel::New()
{
    if (_ins == 0)
    {
        _ins = new GlobalModel();
        QString  fileName = QCoreApplication::applicationDirPath();
        fileName += "\\config.xml";
        XmlCfgRecord::GetDomDoc("../conf/3DViewerConfig.xml", _ins->doc);

    }
    return _ins;
}

GlobalModel::GlobalModel()
{
    m_dbAxisPoint[0] = 0;
    m_dbAxisPoint[1] = 0;
    m_dbAxisPoint[2] = 0;

    m_spacing[0] = 1;
    m_spacing[1] = 1;
    m_spacing[2] = 1;
    m_IsAutoResh = true;



    std::vector<int> v = { 1, 2, 3, 4, 5 };
    std::vector<int> v_out(v.size());
    int v0 = 2;
    std::transform(v.begin(), v.end(), v_out.begin(), [v0](int n) { return v0 * n; });
  

   // std::fill(std::begin(m_dbBackground), std::end(m_dbBackground), 128/255.0);
    //std::fill(std::begin(m_dbBackground), std::end(m_dbBackground), 100/255.0);
    std::fill(std::begin(m_dbBackground), std::end(m_dbBackground), 0);
    m_AlgTagColor[0] = 255 / 255.;
    m_AlgTagColor[1] = 255 / 255.;
    m_AlgTagColor[2] = 0;
    m_ColorMapList.insert(std::pair<double, RGB_IAI<double>>(0, RGB_IAI<double>(0, 0,0)));
   // m_ColorMapList.insert(std::pair<double, RGB_IAI<double>>(50, RGB_IAI<double>(0, 0, 0)));
    //m_ColorMapList.insert(std::pair<double, RGB_IAI<double>>(140, RGB_IAI<double>(0.1, 0.1, 0.1)));
   // m_ColorMapList.insert(std::pair<double, RGB_IAI<double>>(200, RGB_IAI<double>(1, 1, 1)));
    m_ColorMapList.insert(std::pair<double, RGB_IAI<double>>(255, RGB_IAI<double>(1, 1, 1)));

    m_ContrastList.push_back(XY<double>(0,0));
    m_ContrastList.push_back(XY<double>(80, 0));
    //m_ContrastList.push_back(XY<double>(140, 0.2));
    m_ContrastList.push_back(XY<double>(200, 1));
    m_ContrastList.push_back(XY<double>(255, 1));

    imageRefreshMode = 1;

    IsOCTSysToReaderOnInit = true;
    m_AiAddEnd = false;


    strSavePath = "./";
}   


std::string GlobalModel::GetCfgXmlDataStdString(QString paraName)
{
    return XmlCfgRecord::GetCfgParaFromNodeStdString(doc, paraName);
}