/********************************************************************************
** Form generated from reading UI file 'OpenDialog.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_OPENDIALOG_H
#define UI_OPENDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>

QT_BEGIN_NAMESPACE

class Ui_OpenDialogClass
{
public:
    QRadioButton *rbtnAuto;
    QRadioButton *rbtnFile;
    QGroupBox *gpFile;
    QLineEdit *editFileName;
    QPushButton *btnOpen;
    QPushButton *btnOK;
    QPushButton *btnCancel;
    QGroupBox *groupBox;
    QLineEdit *editSpacingZ;
    QLineEdit *editSpacingX;
    QLineEdit *editSpacingY;
    QLabel *label;
    QLabel *label_2;
    QLabel *label_3;
    QLabel *label_4;

    void setupUi(QDialog *OpenDialogClass)
    {
        if (OpenDialogClass->objectName().isEmpty())
            OpenDialogClass->setObjectName("OpenDialogClass");
        OpenDialogClass->resize(324, 295);
        rbtnAuto = new QRadioButton(OpenDialogClass);
        rbtnAuto->setObjectName("rbtnAuto");
        rbtnAuto->setGeometry(QRect(30, 60, 95, 20));
        rbtnAuto->setChecked(true);
        rbtnFile = new QRadioButton(OpenDialogClass);
        rbtnFile->setObjectName("rbtnFile");
        rbtnFile->setGeometry(QRect(30, 90, 95, 20));
        gpFile = new QGroupBox(OpenDialogClass);
        gpFile->setObjectName("gpFile");
        gpFile->setEnabled(false);
        gpFile->setGeometry(QRect(30, 120, 281, 101));
        editFileName = new QLineEdit(gpFile);
        editFileName->setObjectName("editFileName");
        editFileName->setGeometry(QRect(10, 20, 261, 31));
        btnOpen = new QPushButton(gpFile);
        btnOpen->setObjectName("btnOpen");
        btnOpen->setGeometry(QRect(210, 60, 61, 24));
        btnOK = new QPushButton(OpenDialogClass);
        btnOK->setObjectName("btnOK");
        btnOK->setGeometry(QRect(120, 230, 81, 41));
        btnCancel = new QPushButton(OpenDialogClass);
        btnCancel->setObjectName("btnCancel");
        btnCancel->setGeometry(QRect(230, 230, 71, 41));
        groupBox = new QGroupBox(OpenDialogClass);
        groupBox->setObjectName("groupBox");
        groupBox->setGeometry(QRect(30, 10, 281, 41));
        editSpacingZ = new QLineEdit(groupBox);
        editSpacingZ->setObjectName("editSpacingZ");
        editSpacingZ->setGeometry(QRect(236, 10, 31, 21));
        editSpacingX = new QLineEdit(groupBox);
        editSpacingX->setObjectName("editSpacingX");
        editSpacingX->setGeometry(QRect(116, 10, 31, 21));
        editSpacingY = new QLineEdit(groupBox);
        editSpacingY->setObjectName("editSpacingY");
        editSpacingY->setGeometry(QRect(176, 10, 31, 21));
        label = new QLabel(groupBox);
        label->setObjectName("label");
        label->setGeometry(QRect(10, 10, 91, 16));
        label_2 = new QLabel(groupBox);
        label_2->setObjectName("label_2");
        label_2->setGeometry(QRect(99, 12, 16, 16));
        label_3 = new QLabel(groupBox);
        label_3->setObjectName("label_3");
        label_3->setGeometry(QRect(161, 12, 16, 16));
        label_4 = new QLabel(groupBox);
        label_4->setObjectName("label_4");
        label_4->setGeometry(QRect(222, 12, 16, 16));

        retranslateUi(OpenDialogClass);

        QMetaObject::connectSlotsByName(OpenDialogClass);
    } // setupUi

    void retranslateUi(QDialog *OpenDialogClass)
    {
        OpenDialogClass->setWindowTitle(QCoreApplication::translate("OpenDialogClass", "OpenDialog", nullptr));
        rbtnAuto->setText(QCoreApplication::translate("OpenDialogClass", "\350\207\252\345\212\250\345\220\214\346\255\245", nullptr));
        rbtnFile->setText(QCoreApplication::translate("OpenDialogClass", "\351\200\211\346\213\251\346\226\207\344\273\266", nullptr));
        gpFile->setTitle(QString());
        btnOpen->setText(QCoreApplication::translate("OpenDialogClass", "\346\211\223\345\274\200", nullptr));
        btnOK->setText(QCoreApplication::translate("OpenDialogClass", "\347\241\256\345\256\232", nullptr));
        btnCancel->setText(QCoreApplication::translate("OpenDialogClass", "\345\217\226\346\266\210", nullptr));
        groupBox->setTitle(QString());
        editSpacingZ->setText(QCoreApplication::translate("OpenDialogClass", "1", nullptr));
        editSpacingX->setText(QCoreApplication::translate("OpenDialogClass", "1", nullptr));
        editSpacingY->setText(QCoreApplication::translate("OpenDialogClass", "1", nullptr));
        label->setText(QCoreApplication::translate("OpenDialogClass", "Image Scale:", nullptr));
        label_2->setText(QCoreApplication::translate("OpenDialogClass", "X:", nullptr));
        label_3->setText(QCoreApplication::translate("OpenDialogClass", "Y:", nullptr));
        label_4->setText(QCoreApplication::translate("OpenDialogClass", "Z:", nullptr));
    } // retranslateUi

};

namespace Ui {
    class OpenDialogClass: public Ui_OpenDialogClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_OPENDIALOG_H
