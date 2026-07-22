#include "OCTScanResultsShow.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    OCTScanResultsShow w;
    w.show();
    return a.exec();
}
