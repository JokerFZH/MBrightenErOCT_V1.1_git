#pragma once
#include <vcruntime_string.h>
#include<vector>
#include<map>
#include<list>
#include<string>

#include "qxmlstream.h"
#include <QtXml/qdom.h>

template <class T>
class XY
{
    T m_x;
    T m_y;

public:
    XY():m_x(0), m_y(0) {}
    XY(T x, T y) :m_x(x), m_y(y)
    {
    };
    T X() { return m_x; };
    T Y() { return m_y; };
    void X(T data) { m_x = data; };
    void Y(T data) { m_y = data; };
    bool operator<(const XY& data) const
    {
        if (m_x < data.m_x) return true;
    }
};


template <class T>
class RGB_IAI
{
    T m_r;
    T m_g;
    T m_b;
public:
    RGB_IAI() :m_r(0), m_g(0), m_b(0) {}
    RGB_IAI(T r, T g, T b) :m_r(r), m_g(g), m_b(b)
    {
    };
    T r() { return m_r; };
    T g() { return m_g; };
    T b() { return m_b; };
};

#define SetMacro(name, type)                                            \
  virtual void Set##name(type _arg)                                      \
  {                                                                     \
      this->name = _arg;                                                 \
  }

#define GetMacro(name, type)                                                 \
  virtual type Get##name()                                                  \
  {                                                                         \
    return this->name;                                                      \
  }

class GlobalModel
{

public:
    static GlobalModel* New();
    ~GlobalModel() {};
    static GlobalModel* _ins;
    QDomDocument doc;
private:
    GlobalModel();
    
    //三个切割面的交点
    float m_dbAxisPoint[3];
    
    //3D切割的6个边点   X0 X1 Y0 Y1 Z0 Z1
    double m_dbClippingPos[6];

    //背景颜色
    double m_dbBackground[3];

    //算法标注颜色
    double m_AlgTagColor[3];

    double m_spacing[3];
    std::vector<XY<double>> m_ContrastList;
    //map<double ,double> m_ContrastList;

    std::map<double, RGB_IAI<double>> m_ColorMapList;
    
    //1 自动刷新
    //2 手动刷新
    //3 文件加载
    int imageRefreshMode;

    bool m_AiAddEnd;
    bool m_IsAutoResh;

    //在程序启动时是否加载OCT 系统的数据
    bool IsOCTSysToReaderOnInit;

    std::string  strSavePath = ".\\";
public:
    SetMacro(IsOCTSysToReaderOnInit, bool);
    GetMacro(IsOCTSysToReaderOnInit, bool);

    SetMacro(strSavePath, std::string);
    GetMacro(strSavePath, std::string);

    void setSpacing(double x, double y, double z)
    {
        m_spacing[0] = x;
        m_spacing[1] = y;
        m_spacing[2] = z;
    }
    const double* GetSpacing()
    {
        return m_spacing;
    }
    bool GetIsAutoResh() {
        return m_IsAutoResh;
    }
    void SetIsAutoResh(bool value) {
         m_IsAutoResh = value;
    }

    bool GetAiAddEnd()
    {
        return m_AiAddEnd;
    }

    void SetAiAddEnd(bool data)
    {
        m_AiAddEnd = data;
    }
    int getImageRefreshMode()
    {
        return imageRefreshMode;
    }

    std::vector<XY<double>>  &GetContrastList()
    {
        return m_ContrastList;
    }

    void getColorWindowAndLevel(double &win, double& level)
    {
        double Min = 0, Max = 0;
        for (int i = 0; i < m_ContrastList.size(); ++i)
        {
            if (m_ContrastList[i].Y() != 0)
            {
                int index = (i - 1) >= 0 ? i - 1 : 0;
                Min = m_ContrastList[index].X();
                break;
            }
        }
        for (int i = 0; i < m_ContrastList.size(); ++i)
        {
            if (m_ContrastList[i].Y() == 1)
            {
                Max = m_ContrastList[i].X();
                break;
            }
        }
        win = (Max - Min);
        level = (Max - Min)/ 2;

        win = 255;
        level = 127.5;
    }
    std::map<double, RGB_IAI<double>> &GetColorMapList()
    {
        return m_ColorMapList;
    }
    void setbackgroud(double A0, double A1, double A2)
    {
        m_dbBackground[0] = A0;
        m_dbBackground[1] = A1;
        m_dbBackground[2] = A2;
    }

    void getBackground(double background[3])
    {
        memcpy(background, m_dbBackground, 3 * sizeof(double));
    }
    double * getBackground()
    {
        return m_dbBackground;
    }

    void setAlgTagClor(double R, double G, double B)
    {
        m_AlgTagColor[0] = R;
        m_AlgTagColor[1] = G;
        m_AlgTagColor[2] = B;
    }

    void getALgTagColor(double rgb[])
    {
        memcpy(rgb, m_AlgTagColor, 3 * sizeof(double));
    }
    double* getAlgTagColor()
    {
        return m_AlgTagColor;
    }

    void SetAxisPoint(int Index, float point)
    {
        m_dbAxisPoint[Index] = point;
    }

    void GetAxisPoint(float point[3])
    {
        for (int i = 0; i < 3; i++)
        {
            point[i] = m_dbAxisPoint[i];
        }
    }
    void SetClippingPos(int ClippingPos[6])
    {
        for (int i = 0; i < 6; i++)
        {
            m_dbClippingPos[i] = ClippingPos[i];
        }
    }
    void SetClippingPos(double ClippingPos[6])
    {
        for (int i = 0; i < 6; i++)
        {
            m_dbClippingPos[i] = ClippingPos[i];
        }
    }
    void GetClippingPos(double ClippingPos[6])
    {
        for (int i = 0; i < 6; i++)
        {
            ClippingPos[i] = m_dbClippingPos[i];
        }
    }
    double * GetClippingPos()
    {
        return m_dbClippingPos;
    }

    std::string GetCfgXmlDataStdString(QString paraName);
};

