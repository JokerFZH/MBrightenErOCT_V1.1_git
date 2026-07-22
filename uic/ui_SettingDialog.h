/********************************************************************************
** Form generated from reading UI file 'SettingDialog.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SETTINGDIALOG_H
#define UI_SETTINGDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>

QT_BEGIN_NAMESPACE

class Ui_SettingDialogClass
{
public:
    QPushButton *btnOK;
    QPushButton *btnCancal;
    QCheckBox *ckIsAutoResh;
    QCheckBox *ckIsOCTSysToReaderOnInit;
    QGroupBox *groupBox;
    QCheckBox *ckAiAddEnd;
    QLabel *lbAlgColorShow;
    QLabel *lbAlgColorData;
    QPushButton *btnAlgColor;
    QFrame *line;
    QFrame *line_2;
    QGroupBox *groupBox_2;
    QLabel *lbColorData;
    QLabel *lbColorShow;
    QPushButton *btnColor;

    void setupUi(QDialog *SettingDialogClass)
    {
        if (SettingDialogClass->objectName().isEmpty())
            SettingDialogClass->setObjectName("SettingDialogClass");
        SettingDialogClass->resize(293, 293);
        btnOK = new QPushButton(SettingDialogClass);
        btnOK->setObjectName("btnOK");
        btnOK->setGeometry(QRect(91, 250, 75, 24));
        btnCancal = new QPushButton(SettingDialogClass);
        btnCancal->setObjectName("btnCancal");
        btnCancal->setGeometry(QRect(201, 250, 75, 24));
        ckIsAutoResh = new QCheckBox(SettingDialogClass);
        ckIsAutoResh->setObjectName("ckIsAutoResh");
        ckIsAutoResh->setGeometry(QRect(21, 90, 181, 20));
        ckIsOCTSysToReaderOnInit = new QCheckBox(SettingDialogClass);
        ckIsOCTSysToReaderOnInit->setObjectName("ckIsOCTSysToReaderOnInit");
        ckIsOCTSysToReaderOnInit->setGeometry(QRect(21, 60, 251, 20));
        ckIsOCTSysToReaderOnInit->setChecked(false);
        groupBox = new QGroupBox(SettingDialogClass);
        groupBox->setObjectName("groupBox");
        groupBox->setGeometry(QRect(21, 120, 251, 101));
        ckAiAddEnd = new QCheckBox(groupBox);
        ckAiAddEnd->setObjectName("ckAiAddEnd");
        ckAiAddEnd->setGeometry(QRect(20, 20, 80, 20));
        lbAlgColorShow = new QLabel(groupBox);
        lbAlgColorShow->setObjectName("lbAlgColorShow");
        lbAlgColorShow->setGeometry(QRect(108, 49, 31, 31));
        lbAlgColorShow->setStyleSheet(QString::fromUtf8("background-color: rgb(255, 255, 127);"));
        lbAlgColorData = new QLabel(groupBox);
        lbAlgColorData->setObjectName("lbAlgColorData");
        lbAlgColorData->setGeometry(QRect(147, 55, 81, 21));
        lbAlgColorData->setFrameShape(QFrame::Box);
        btnAlgColor = new QPushButton(groupBox);
        btnAlgColor->setObjectName("btnAlgColor");
        btnAlgColor->setGeometry(QRect(20, 50, 81, 31));
        line = new QFrame(SettingDialogClass);
        line->setObjectName("line");
        line->setGeometry(QRect(21, 110, 251, 16));
        line->setFrameShape(QFrame::HLine);
        line->setFrameShadow(QFrame::Sunken);
        line_2 = new QFrame(SettingDialogClass);
        line_2->setObjectName("line_2");
        line_2->setGeometry(QRect(21, 50, 251, 16));
        line_2->setFrameShape(QFrame::HLine);
        line_2->setFrameShadow(QFrame::Sunken);
        groupBox_2 = new QGroupBox(SettingDialogClass);
        groupBox_2->setObjectName("groupBox_2");
        groupBox_2->setGeometry(QRect(20, 8, 251, 41));
        lbColorData = new QLabel(groupBox_2);
        lbColorData->setObjectName("lbColorData");
        lbColorData->setGeometry(QRect(149, 10, 81, 21));
        lbColorData->setFrameShape(QFrame::Box);
        lbColorShow = new QLabel(groupBox_2);
        lbColorShow->setObjectName("lbColorShow");
        lbColorShow->setGeometry(QRect(100, 5, 31, 31));
        lbColorShow->setStyleSheet(QString::fromUtf8("background-color: rgb(255, 255, 127);"));
        btnColor = new QPushButton(groupBox_2);
        btnColor->setObjectName("btnColor");
        btnColor->setGeometry(QRect(10, 5, 81, 31));

        retranslateUi(SettingDialogClass);

        QMetaObject::connectSlotsByName(SettingDialogClass);
    } // setupUi

    void retranslateUi(QDialog *SettingDialogClass)
    {
        SettingDialogClass->setWindowTitle(QCoreApplication::translate("SettingDialogClass", "SettingDialog", nullptr));
        btnOK->setText(QCoreApplication::translate("SettingDialogClass", "\347\241\256\350\256\244", nullptr));
        btnCancal->setText(QCoreApplication::translate("SettingDialogClass", "\345\217\226\346\266\210", nullptr));
        ckIsAutoResh->setText(QCoreApplication::translate("SettingDialogClass", "3D\350\207\252\345\212\250\345\210\267\346\226\260OCT\347\263\273\347\273\237\346\225\260\346\215\256", nullptr));
        ckIsOCTSysToReaderOnInit->setText(QCoreApplication::translate("SettingDialogClass", "\345\220\257\345\212\250\346\227\266\346\230\257\345\220\246\345\212\240\350\275\275OCT\347\263\273\347\273\237\346\225\260\346\215\256", nullptr));
        groupBox->setTitle(QCoreApplication::translate("SettingDialogClass", "AI", nullptr));
        ckAiAddEnd->setText(QCoreApplication::translate("SettingDialogClass", "AI\347\273\223\346\236\234\345\220\210\346\210\220", nullptr));
        lbAlgColorShow->setText(QString());
        lbAlgColorData->setText(QCoreApplication::translate("SettingDialogClass", "255 255 255", nullptr));
        btnAlgColor->setText(QCoreApplication::translate("SettingDialogClass", "\345\220\210\346\210\220\346\230\276\347\244\272\351\242\234\350\211\262", nullptr));
        groupBox_2->setTitle(QString());
        lbColorData->setText(QCoreApplication::translate("SettingDialogClass", "255 255 255", nullptr));
        lbColorShow->setText(QString());
        btnColor->setText(QCoreApplication::translate("SettingDialogClass", "\350\203\214\346\231\257\351\242\234\350\211\262", nullptr));
    } // retranslateUi

};

namespace Ui {
    class SettingDialogClass: public Ui_SettingDialogClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SETTINGDIALOG_H
