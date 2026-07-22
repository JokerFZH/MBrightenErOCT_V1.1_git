#pragma once

#include <QWidget>
#include "ui_PrintfReport.h"
#include <QPrinter>
class PrintfReport : public QWidget
{
    Q_OBJECT

public:
    PrintfReport(QWidget *parent = nullptr);
    ~PrintfReport();

private:
    Ui::PrintfReportClass ui;
    QPrinter m_printer;
private slots:
    void on_btPrintf_clicked();
    void on_btSelePrinter_clicked();
};
