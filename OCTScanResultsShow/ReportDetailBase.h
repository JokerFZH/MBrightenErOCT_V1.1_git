#pragma once

#include <QWidget>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include "../DBControl/Common.h"
class ReportDetailBase  : public QWidget
{
    Q_OBJECT

public:
    ReportDetailBase(QWidget* parent = nullptr);
    virtual ~ReportDetailBase();

    virtual void ShowDetail() {};

    void setOCTFilePath(const QStringList& path) { m_listOCTFilePath = path; };
    void setEnfaceFilePath(const QStringList & path) { m_listEnfaceFilePath = path; };
    virtual void SetEnfaceAngle(const std::vector<double>& angles) { m_angles = angles; };
    virtual void SetCenterPoint(const QPoint& point) { m_centerPoint = point; };
    virtual void upOCTPicRect(QRect rect) { m_octShowRect = rect;};







    /* 临时*/
    virtual void AddTiffShow(const QStringList& pathList) {};
    virtual void SetBackColor(QColor color) {};
    virtual void SetScaleType(int type) {};
    virtual void SetLabelText(const QString& text1, const QString& text2) {};
    virtual void SetReportModeType(int index) {};
    virtual void SetPatientInfoDialog(const ExamRecord& record, const ExamReport& report) {};


    virtual void DrawPrintAxes(const QStringList& strList) {};
    virtual void HideViewShow(const int& size) {};
    virtual void HideViewShow(const int& size1, const int& size2) {};

    virtual void SetDelaminationStatus(Qt::CheckState state) {};
    // 设置主界面的分层线数据
    virtual void SetMainWindowLayerLineData(const std::vector<std::vector<std::vector<int>>>& layerData) {};

    virtual void AddDoubleOrRanDomTiffShow(const QStringList& pathlist1, const QStringList& pathlist2) {};
    virtual void StrongerRender(QPainter* painter) {};

    virtual void SetDoubleInfoDialog(std::vector<ExamRecord> recordVec) {};
    virtual void SetRanDomInfoDialog(std::vector<ExamRecord> recordVec) {};
    virtual void DrawDoublePrintAxes(const QStringList& strList1, const QStringList& strList2) {};
    virtual void DrawRanDomPrintAxes(const QStringList& strList1, const QStringList& strList2) {};

    virtual void SetPrintLayerLine(std::vector<std::vector<int>> indexVec, QGraphicsScene* scene, QGraphicsView* view) {};
private:
protected:
    QStringList m_listEnfaceFilePath;
    QStringList m_listOCTFilePath;
    std::vector<double> m_angles;
    QPoint m_centerPoint;
    // 箭头绘制函数
    QGraphicsPathItem* createArrowItem(
        const QPointF& centerPoint,
        qreal angle,        // 角度（度）
        qreal length,       // 箭头长度
        qreal headSize,     // 箭头头部大小
        const QPen& pen = QPen(Qt::red, 2)
    );

    QRect   m_octShowRect;
};
