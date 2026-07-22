#include "OpenDialog.h"
#include "QFileDialog.h"
OpenDialog::OpenDialog(QWidget *parent)
    : QDialog(parent)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(QString::fromUtf8(":/logo/resource/3D.ico")));
    //connect(ui.btnOK, SIGNAL(clicked()), this, SLOT(accept()));
   // connect(ui.btnCancel, SIGNAL(clicked()), this, SLOT(reject()));

    //connect(ui.btnOK, &QDialogButtonBox::accepted, this, &QDialog::accept);
}

OpenDialog::~OpenDialog()
{}

QString OpenDialog::GetFileName()
{
    return ui.editFileName->text();
}
bool OpenDialog::IsAuto()
{
    return ui.rbtnAuto->isChecked();
}

void OpenDialog::GetSpacing(double& x, double& y, double& z)
{
    x = ui.editSpacingX->text().toDouble();
    y = ui.editSpacingY->text().toDouble();
    z = ui.editSpacingZ->text().toDouble();
}

void OpenDialog::on_btnOK_clicked()
{

   // this->close();
    accept();
}
void OpenDialog::on_btnCancel_clicked()
{
    reject();
    //this->close();
}

void OpenDialog::on_rbtnAuto_toggled(bool flag)
{
    //if (flag)
    //{
        ui.gpFile->setEnabled(!flag);
   // }
}

void OpenDialog::on_btnOpen_clicked()
{
    //QString fileName = QFileDialog::getOpenFileName(
    //    this,
    //    tr("open a file."),
    //    "D:/",
    //    tr("Images (*.tif *.tiff);;ALL(*.*)"));
     
    QFileDialog dialog(0, QObject::tr("Please select "), "./");
    
    if (ui.rbtnFile->isChecked())
    {
        dialog.setFileMode(QFileDialog::ExistingFile);

        dialog.setNameFilter(tr("Images (*.tif *.tiff)"));
    }


    if (dialog.exec()) {
        ui.editFileName->setText(dialog.selectedFiles().at(0));
    }

}