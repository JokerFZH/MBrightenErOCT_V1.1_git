#include "Help.h"
#include "QDateTime.h"
Help::Help(QWidget *parent)
    : QDialog(parent)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(QString::fromUtf8(":/logo/resource/3D.ico")));

    setWindowModality(Qt::NonModal);
    setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);		//不显示“最小化”“最大化”“关闭”
    this->setWindowTitle("Help");


    static const QDate buildDate = QLocale(QLocale::English).toDate(QString(__DATE__).replace("  ", " 0"), "MMM dd yyyy");
    static const QTime buildTime = QTime::fromString(__TIME__, "hh:mm:ss");

   QString str = QString("%1 %2 %3").arg(ui.lbVer->text()).
       arg(buildDate.toString("yyyyMMdd")).arg(buildTime.toString());

    ui.lbVer->setText(str);

}

Help::~Help()
{}
