/********************************************************************************
** Form generated from reading UI file 'Help.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_HELP_H
#define UI_HELP_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QLabel>

QT_BEGIN_NAMESPACE

class Ui_HelpClass
{
public:
    QLabel *label;
    QLabel *label_3;
    QLabel *lbVer;
    QLabel *label_6;
    QLabel *label_2;

    void setupUi(QDialog *HelpClass)
    {
        if (HelpClass->objectName().isEmpty())
            HelpClass->setObjectName("HelpClass");
        HelpClass->resize(346, 220);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(HelpClass->sizePolicy().hasHeightForWidth());
        HelpClass->setSizePolicy(sizePolicy);
        HelpClass->setMinimumSize(QSize(346, 220));
        HelpClass->setMaximumSize(QSize(346, 220));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/log/resource/3D.png"), QSize(), QIcon::Normal, QIcon::Off);
        HelpClass->setWindowIcon(icon);
        label = new QLabel(HelpClass);
        label->setObjectName("label");
        label->setGeometry(QRect(140, 40, 101, 41));
        QFont font;
        font.setPointSize(14);
        label->setFont(font);
        label_3 = new QLabel(HelpClass);
        label_3->setObjectName("label_3");
        label_3->setGeometry(QRect(20, 90, 231, 31));
        QFont font1;
        font1.setPointSize(12);
        label_3->setFont(font1);
        lbVer = new QLabel(HelpClass);
        lbVer->setObjectName("lbVer");
        lbVer->setGeometry(QRect(20, 130, 271, 31));
        lbVer->setFont(font1);
        label_6 = new QLabel(HelpClass);
        label_6->setObjectName("label_6");
        label_6->setGeometry(QRect(20, 170, 311, 31));
        label_6->setFont(font1);
        label_2 = new QLabel(HelpClass);
        label_2->setObjectName("label_2");
        label_2->setGeometry(QRect(20, 30, 81, 51));
        label_2->setPixmap(QPixmap(QString::fromUtf8(":/logo/resource/logo.png")));
        lbVer->raise();
        label->raise();
        label_3->raise();
        label_6->raise();
        label_2->raise();

        retranslateUi(HelpClass);

        QMetaObject::connectSlotsByName(HelpClass);
    } // setupUi

    void retranslateUi(QDialog *HelpClass)
    {
        HelpClass->setWindowTitle(QCoreApplication::translate("HelpClass", "Help", nullptr));
        label->setText(QCoreApplication::translate("HelpClass", "3D-Viewer", nullptr));
        label_3->setText(QCoreApplication::translate("HelpClass", "\347\211\210\346\235\203\357\274\232\346\210\220\351\203\275\347\211\247\345\205\211\344\272\272\347\247\221\346\212\200\346\234\211\351\231\220\345\205\254\345\217\270 ", nullptr));
        lbVer->setText(QCoreApplication::translate("HelpClass", "\347\211\210\346\234\254\357\274\232V.0.1.1", nullptr));
        label_6->setText(QCoreApplication::translate("HelpClass", "\346\212\200\346\234\257\346\224\257\346\214\201\345\217\212\345\220\210\344\275\234\357\274\232kinynee@gmail.com", nullptr));
        label_2->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class HelpClass: public Ui_HelpClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_HELP_H
