#include "PrintfReport.h"
#include "QPixmap.h"
#include <QPrinter>
#include <QPainter>
#include <QPrintDialog>

PrintfReport::PrintfReport(QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);

    QString styleSheet =
        "QLabel { color: black;border-radius: 4px; }"
        "QLineEdit { color: black;}"
        "QPushButton { color: black; }";

    setStyleSheet(styleSheet);
}

PrintfReport::~PrintfReport()
{}


void PrintfReport::on_btPrintf_clicked()
{
    
    //if (dialog.exec() == QDialog::Accepted) {
      //  QPainter painter(&m_printer);
        ui.widgetPrint->render(&m_printer);
}

void PrintfReport::on_btSelePrinter_clicked()
{
    QPrintDialog dialog(&m_printer, ui.widgetPrint);
    if (dialog.exec() == QDialog::Accepted) {
        QString str = m_printer.printerName();
        ui.lbPrinter->setText(str);
    }
}