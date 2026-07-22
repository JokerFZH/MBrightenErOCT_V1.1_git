/********************************************************************************
** Form generated from reading UI file 'AlgorithmDialog.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_ALGORITHMDIALOG_H
#define UI_ALGORITHMDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTreeWidget>

QT_BEGIN_NAMESPACE

class Ui_AlgorithmDialogClass
{
public:
    QLabel *label;
    QLineEdit *edtPara;
    QPushButton *btnOK;
    QPushButton *btnCancel;
    QTreeWidget *tree;

    void setupUi(QDialog *AlgorithmDialogClass)
    {
        if (AlgorithmDialogClass->objectName().isEmpty())
            AlgorithmDialogClass->setObjectName("AlgorithmDialogClass");
        AlgorithmDialogClass->resize(299, 342);
        label = new QLabel(AlgorithmDialogClass);
        label->setObjectName("label");
        label->setGeometry(QRect(10, 250, 53, 16));
        edtPara = new QLineEdit(AlgorithmDialogClass);
        edtPara->setObjectName("edtPara");
        edtPara->setGeometry(QRect(70, 250, 191, 21));
        btnOK = new QPushButton(AlgorithmDialogClass);
        btnOK->setObjectName("btnOK");
        btnOK->setGeometry(QRect(100, 290, 75, 24));
        btnCancel = new QPushButton(AlgorithmDialogClass);
        btnCancel->setObjectName("btnCancel");
        btnCancel->setGeometry(QRect(200, 290, 75, 24));
        tree = new QTreeWidget(AlgorithmDialogClass);
        QTreeWidgetItem *__qtreewidgetitem = new QTreeWidgetItem();
        __qtreewidgetitem->setText(0, QString::fromUtf8("1"));
        tree->setHeaderItem(__qtreewidgetitem);
        tree->setObjectName("tree");
        tree->setGeometry(QRect(0, 10, 271, 231));

        retranslateUi(AlgorithmDialogClass);

        QMetaObject::connectSlotsByName(AlgorithmDialogClass);
    } // setupUi

    void retranslateUi(QDialog *AlgorithmDialogClass)
    {
        AlgorithmDialogClass->setWindowTitle(QCoreApplication::translate("AlgorithmDialogClass", "AlgorithmDialog", nullptr));
        label->setText(QCoreApplication::translate("AlgorithmDialogClass", "\350\276\223\345\205\245\345\217\202\346\225\260\357\274\232", nullptr));
        btnOK->setText(QCoreApplication::translate("AlgorithmDialogClass", "\347\241\256\350\256\244", nullptr));
        btnCancel->setText(QCoreApplication::translate("AlgorithmDialogClass", "\345\217\226\346\266\210", nullptr));
    } // retranslateUi

};

namespace Ui {
    class AlgorithmDialogClass: public Ui_AlgorithmDialogClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_ALGORITHMDIALOG_H
