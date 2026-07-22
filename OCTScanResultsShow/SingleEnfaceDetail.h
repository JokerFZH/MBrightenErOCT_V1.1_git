#pragma once

#include <QWidget>
#include "ui_SingleEnfaceDetail.h"
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <ReportDetailBase.h>




class SingleEnfaceDetail : public ReportDetailBase
{
    Q_OBJECT

public:
    SingleEnfaceDetail(QWidget *parent = nullptr);
    ~SingleEnfaceDetail();

    void ShowDetail() override;
    //void upOCTPicRect(QRect rect) override;
private:
    void Init();
    void resizeEvent(QResizeEvent* event);
    void showEvent(QShowEvent* event);
    Ui::SingleEnfaceDetailClass ui;
    QGraphicsScene* m_pSceneEnface;
    QGraphicsScene* m_pSceneOCTPic;
    bool loadTiffAndScale(const QString& path, QGraphicsScene* scene, QGraphicsView* view, QRect rect=QRect(0,0,0,0));

    bool LoadEnface();
    void DrawArrow();



};
