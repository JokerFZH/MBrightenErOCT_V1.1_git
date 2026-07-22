#include "SettingDialog.h"
#include <QColorDialog>

SettingDialog::SettingDialog(QWidget *parent)
    : QDialog(parent)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(QString::fromUtf8(":/logo/resource/3D.ico")));
    m_mode = GlobalModel::New();
    connect(ui.btnCancal, SIGNAL(clicked()), this, SLOT(reject()));

    ui.ckAiAddEnd->setChecked(m_mode->GetAiAddEnd());

    connect(ui.btnColor, SIGNAL(clicked()), this, SLOT(ShowColorDlg()));

    ui.ckIsAutoResh->setChecked(m_mode->GetIsAutoResh());

    double rgb[3];
    m_mode->getBackground(rgb);
    m_dbRed = rgb[0];
    m_dbGreen = rgb[1];
    m_dbBlue = rgb[2];
    ui.ckIsOCTSysToReaderOnInit->setChecked(m_mode->GetIsOCTSysToReaderOnInit());
    double* Color = m_mode->getBackground();

    QString rgbStr = QString("%1,%2,%3")
        .arg((int)(Color[0] * 255))
        .arg((int)(Color[1] * 255))
        .arg((int)(Color[2] * 255));
    QString str = QString("background-color:rgb(%1);").arg(rgbStr);
    ui.lbColorShow->setStyleSheet(str);
    ui.lbColorData->setText(rgbStr);

    m_mode->getALgTagColor(m_dbAlgColor);
    rgbStr = QString("%1,%2,%3")
        .arg((int)(m_dbAlgColor[0] * 255))
        .arg((int)(m_dbAlgColor[1] * 255))
        .arg((int)(m_dbAlgColor[2] * 255));
    str = QString("background-color:rgb(%1);").arg(rgbStr);
    ui.lbAlgColorShow->setStyleSheet(str);
    ui.lbAlgColorData->setText(rgbStr);
} 

void SettingDialog::ShowColorDlg()
{
    QColorDialog* colorDlg = new QColorDialog(this);
    QColor color = colorDlg->getColor(Qt::red, this, QString("select color"), QColorDialog::ShowAlphaChannel);
    if (!color.isValid())
    {
        return;
    }
    QString strRed = tr("%1").arg(color.red() & 0xFF, 3, 10, QChar(' '));
    QString strGreen = tr("%1").arg(color.green() & 0xFF, 3, 10, QChar(' '));
    QString strBlue = tr("%1").arg(color.blue() & 0xFF, 3, 10, QChar(' '));
    QString RGB = tr("%1,%2,%3").arg(color.red() & 0xFF, 3, 10, QChar(' ')).arg(color.green() & 0xFF, 3, 10, QChar('0')).arg(color.blue() & 0xFF, 3, 10, QChar('0'));
    m_dbRed = stoi(strRed.toStdString(), 0, 10) / 255.0;
    m_dbGreen = stoi(strGreen.toStdString(), 0, 10) / 255.0;
    m_dbBlue = stoi(strBlue.toStdString(), 0, 10) / 255.0;


    QString str = QString("background-color:rgb(%1);").arg(RGB);
    ui.lbColorShow->setStyleSheet(str);
    ui.lbColorData->setText(RGB);

}
SettingDialog::~SettingDialog()
{}

void SettingDialog::on_btnOK_clicked()
{
    m_mode->SetAiAddEnd(ui.ckAiAddEnd->isChecked());

    m_mode->SetIsAutoResh(ui.ckIsAutoResh->isChecked());

    m_mode->SetIsOCTSysToReaderOnInit(ui.ckIsOCTSysToReaderOnInit->isChecked());

    m_mode->setbackgroud(m_dbRed, m_dbGreen, m_dbBlue);

  
    QStringList clor = ui.lbAlgColorData->text().split(",");
    m_mode->setAlgTagClor(clor[0].toDouble() / 255, 
        clor[1].toDouble() / 255, clor[2].toDouble() / 255);

    close();
}
void SettingDialog::on_btnAlgColor_clicked()
{
    QColorDialog* colorDlg = new QColorDialog(this);
    QColor color = colorDlg->getColor(Qt::red, this, QString("select color"), QColorDialog::ShowAlphaChannel);
    if (!color.isValid())
    {
        return;
    }
    QString RGB = tr("%1,%2,%3").arg(color.red() & 0xFF, 3, 10, QChar(' ')).arg(color.green() & 0xFF, 3, 10, QChar('0')).arg(color.blue() & 0xFF, 3, 10, QChar('0'));
    m_dbAlgColor[0] = color.red() / 255.0;
    m_dbAlgColor[1] = color.green() / 255.0;
    m_dbAlgColor[2] = color.blue() / 255.0;

    QString str = QString("background-color:rgb(%1);").arg(RGB);
    ui.lbAlgColorShow->setStyleSheet(str);
    ui.lbAlgColorData->setText(RGB);
}