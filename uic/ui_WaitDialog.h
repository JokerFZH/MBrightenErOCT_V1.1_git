/********************************************************************************
** Form generated from reading UI file 'WaitDialog.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WAITDIALOG_H
#define UI_WAITDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>

QT_BEGIN_NAMESPACE

class Ui_WaitDialogClass
{
public:
    QHBoxLayout *horizontalLayout;
    QLabel *label;

    void setupUi(QDialog *WaitDialogClass)
    {
        if (WaitDialogClass->objectName().isEmpty())
            WaitDialogClass->setObjectName("WaitDialogClass");
        WaitDialogClass->resize(300, 220);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(WaitDialogClass->sizePolicy().hasHeightForWidth());
        WaitDialogClass->setSizePolicy(sizePolicy);
        WaitDialogClass->setMaximumSize(QSize(300, 220));
        WaitDialogClass->setModal(false);
        horizontalLayout = new QHBoxLayout(WaitDialogClass);
        horizontalLayout->setSpacing(0);
        horizontalLayout->setContentsMargins(11, 11, 11, 11);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        label = new QLabel(WaitDialogClass);
        label->setObjectName("label");
        label->setMinimumSize(QSize(300, 220));
        label->setMaximumSize(QSize(300, 220));

        horizontalLayout->addWidget(label);


        retranslateUi(WaitDialogClass);

        QMetaObject::connectSlotsByName(WaitDialogClass);
    } // setupUi

    void retranslateUi(QDialog *WaitDialogClass)
    {
        WaitDialogClass->setWindowTitle(QCoreApplication::translate("WaitDialogClass", "WaitDialog", nullptr));
        label->setText(QCoreApplication::translate("WaitDialogClass", "TextLabel", nullptr));
    } // retranslateUi

};

namespace Ui {
    class WaitDialogClass: public Ui_WaitDialogClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WAITDIALOG_H
