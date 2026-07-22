/********************************************************************************
** Form generated from reading UI file 'MeasureWidget.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MEASUREWIDGET_H
#define UI_MEASUREWIDGET_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MeasureWidgetClass
{
public:
    QVBoxLayout *verticalLayout;
    QFrame *frameDis;
    QLabel *label;
    QPushButton *btnDelDis;
    QPushButton *btnAddDis;
    QTableWidget *listDistance;
    QFrame *frameAngle;
    QLabel *label_2;
    QPushButton *btnDelAngle;
    QPushButton *btnAddAngle;
    QTableWidget *listAngle;
    QFrame *frameBiDimensional;
    QLabel *label_3;
    QPushButton *btnDelBiDimensional;
    QPushButton *btnAddBiDimensional;
    QTableWidget *listBiDimensional;

    void setupUi(QWidget *MeasureWidgetClass)
    {
        if (MeasureWidgetClass->objectName().isEmpty())
            MeasureWidgetClass->setObjectName("MeasureWidgetClass");
        MeasureWidgetClass->setWindowModality(Qt::NonModal);
        MeasureWidgetClass->setEnabled(true);
        MeasureWidgetClass->resize(94, 578);
        QSizePolicy sizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(MeasureWidgetClass->sizePolicy().hasHeightForWidth());
        MeasureWidgetClass->setSizePolicy(sizePolicy);
        MeasureWidgetClass->setMaximumSize(QSize(16777215, 16777215));
        MeasureWidgetClass->setContextMenuPolicy(Qt::NoContextMenu);
        verticalLayout = new QVBoxLayout(MeasureWidgetClass);
        verticalLayout->setSpacing(0);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        frameDis = new QFrame(MeasureWidgetClass);
        frameDis->setObjectName("frameDis");
        QSizePolicy sizePolicy1(QSizePolicy::Fixed, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(frameDis->sizePolicy().hasHeightForWidth());
        frameDis->setSizePolicy(sizePolicy1);
        frameDis->setMinimumSize(QSize(58, 45));
        frameDis->setMaximumSize(QSize(58, 45));
        frameDis->setAutoFillBackground(false);
        frameDis->setFrameShape(QFrame::StyledPanel);
        frameDis->setFrameShadow(QFrame::Raised);
        label = new QLabel(frameDis);
        label->setObjectName("label");
        label->setGeometry(QRect(10, 0, 31, 16));
        sizePolicy1.setHeightForWidth(label->sizePolicy().hasHeightForWidth());
        label->setSizePolicy(sizePolicy1);
        btnDelDis = new QPushButton(frameDis);
        btnDelDis->setObjectName("btnDelDis");
        btnDelDis->setGeometry(QRect(30, 20, 21, 21));
        QSizePolicy sizePolicy2(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(btnDelDis->sizePolicy().hasHeightForWidth());
        btnDelDis->setSizePolicy(sizePolicy2);
        btnDelDis->setAutoFillBackground(true);
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/adddel/resource/del.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnDelDis->setIcon(icon);
        btnAddDis = new QPushButton(frameDis);
        btnAddDis->setObjectName("btnAddDis");
        btnAddDis->setGeometry(QRect(5, 20, 21, 21));
        sizePolicy2.setHeightForWidth(btnAddDis->sizePolicy().hasHeightForWidth());
        btnAddDis->setSizePolicy(sizePolicy2);
        btnAddDis->setAutoFillBackground(true);
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/adddel/resource/add.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnAddDis->setIcon(icon1);

        verticalLayout->addWidget(frameDis);

        listDistance = new QTableWidget(MeasureWidgetClass);
        if (listDistance->columnCount() < 1)
            listDistance->setColumnCount(1);
        listDistance->setObjectName("listDistance");
        QSizePolicy sizePolicy3(QSizePolicy::Fixed, QSizePolicy::Expanding);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(listDistance->sizePolicy().hasHeightForWidth());
        listDistance->setSizePolicy(sizePolicy3);
        listDistance->setMinimumSize(QSize(0, 10));
        listDistance->setMaximumSize(QSize(58, 16777215));
        listDistance->setRowCount(0);
        listDistance->setColumnCount(1);
        listDistance->horizontalHeader()->setVisible(false);
        listDistance->verticalHeader()->setVisible(false);
        listDistance->verticalHeader()->setDefaultSectionSize(23);

        verticalLayout->addWidget(listDistance);

        frameAngle = new QFrame(MeasureWidgetClass);
        frameAngle->setObjectName("frameAngle");
        sizePolicy1.setHeightForWidth(frameAngle->sizePolicy().hasHeightForWidth());
        frameAngle->setSizePolicy(sizePolicy1);
        frameAngle->setMinimumSize(QSize(58, 45));
        frameAngle->setMaximumSize(QSize(58, 45));
        frameAngle->setAutoFillBackground(false);
        frameAngle->setFrameShape(QFrame::StyledPanel);
        frameAngle->setFrameShadow(QFrame::Raised);
        label_2 = new QLabel(frameAngle);
        label_2->setObjectName("label_2");
        label_2->setGeometry(QRect(10, 0, 31, 16));
        sizePolicy1.setHeightForWidth(label_2->sizePolicy().hasHeightForWidth());
        label_2->setSizePolicy(sizePolicy1);
        btnDelAngle = new QPushButton(frameAngle);
        btnDelAngle->setObjectName("btnDelAngle");
        btnDelAngle->setGeometry(QRect(30, 20, 21, 21));
        sizePolicy2.setHeightForWidth(btnDelAngle->sizePolicy().hasHeightForWidth());
        btnDelAngle->setSizePolicy(sizePolicy2);
        btnDelAngle->setAutoFillBackground(true);
        btnDelAngle->setIcon(icon);
        btnAddAngle = new QPushButton(frameAngle);
        btnAddAngle->setObjectName("btnAddAngle");
        btnAddAngle->setGeometry(QRect(5, 20, 21, 21));
        sizePolicy2.setHeightForWidth(btnAddAngle->sizePolicy().hasHeightForWidth());
        btnAddAngle->setSizePolicy(sizePolicy2);
        btnAddAngle->setAutoFillBackground(true);
        btnAddAngle->setIcon(icon1);

        verticalLayout->addWidget(frameAngle);

        listAngle = new QTableWidget(MeasureWidgetClass);
        if (listAngle->columnCount() < 1)
            listAngle->setColumnCount(1);
        listAngle->setObjectName("listAngle");
        sizePolicy3.setHeightForWidth(listAngle->sizePolicy().hasHeightForWidth());
        listAngle->setSizePolicy(sizePolicy3);
        listAngle->setMinimumSize(QSize(0, 10));
        listAngle->setMaximumSize(QSize(58, 16777215));
        listAngle->setRowCount(0);
        listAngle->setColumnCount(1);
        listAngle->horizontalHeader()->setVisible(false);
        listAngle->verticalHeader()->setVisible(false);
        listAngle->verticalHeader()->setDefaultSectionSize(23);

        verticalLayout->addWidget(listAngle);

        frameBiDimensional = new QFrame(MeasureWidgetClass);
        frameBiDimensional->setObjectName("frameBiDimensional");
        sizePolicy1.setHeightForWidth(frameBiDimensional->sizePolicy().hasHeightForWidth());
        frameBiDimensional->setSizePolicy(sizePolicy1);
        frameBiDimensional->setMinimumSize(QSize(58, 45));
        frameBiDimensional->setMaximumSize(QSize(58, 45));
        frameBiDimensional->setAutoFillBackground(false);
        frameBiDimensional->setFrameShape(QFrame::StyledPanel);
        frameBiDimensional->setFrameShadow(QFrame::Raised);
        label_3 = new QLabel(frameBiDimensional);
        label_3->setObjectName("label_3");
        label_3->setGeometry(QRect(10, 0, 31, 16));
        sizePolicy1.setHeightForWidth(label_3->sizePolicy().hasHeightForWidth());
        label_3->setSizePolicy(sizePolicy1);
        btnDelBiDimensional = new QPushButton(frameBiDimensional);
        btnDelBiDimensional->setObjectName("btnDelBiDimensional");
        btnDelBiDimensional->setGeometry(QRect(30, 20, 21, 21));
        sizePolicy2.setHeightForWidth(btnDelBiDimensional->sizePolicy().hasHeightForWidth());
        btnDelBiDimensional->setSizePolicy(sizePolicy2);
        btnDelBiDimensional->setAutoFillBackground(true);
        btnDelBiDimensional->setIcon(icon);
        btnAddBiDimensional = new QPushButton(frameBiDimensional);
        btnAddBiDimensional->setObjectName("btnAddBiDimensional");
        btnAddBiDimensional->setGeometry(QRect(5, 20, 21, 21));
        sizePolicy2.setHeightForWidth(btnAddBiDimensional->sizePolicy().hasHeightForWidth());
        btnAddBiDimensional->setSizePolicy(sizePolicy2);
        btnAddBiDimensional->setAutoFillBackground(true);
        btnAddBiDimensional->setIcon(icon1);

        verticalLayout->addWidget(frameBiDimensional);

        listBiDimensional = new QTableWidget(MeasureWidgetClass);
        if (listBiDimensional->columnCount() < 1)
            listBiDimensional->setColumnCount(1);
        listBiDimensional->setObjectName("listBiDimensional");
        sizePolicy3.setHeightForWidth(listBiDimensional->sizePolicy().hasHeightForWidth());
        listBiDimensional->setSizePolicy(sizePolicy3);
        listBiDimensional->setMinimumSize(QSize(0, 10));
        listBiDimensional->setMaximumSize(QSize(58, 16777215));
        listBiDimensional->setRowCount(0);
        listBiDimensional->setColumnCount(1);
        listBiDimensional->horizontalHeader()->setVisible(false);
        listBiDimensional->verticalHeader()->setVisible(false);
        listBiDimensional->verticalHeader()->setDefaultSectionSize(23);

        verticalLayout->addWidget(listBiDimensional);


        retranslateUi(MeasureWidgetClass);

        QMetaObject::connectSlotsByName(MeasureWidgetClass);
    } // setupUi

    void retranslateUi(QWidget *MeasureWidgetClass)
    {
        MeasureWidgetClass->setWindowTitle(QCoreApplication::translate("MeasureWidgetClass", "MeasureWidget", nullptr));
        label->setText(QCoreApplication::translate("MeasureWidgetClass", "\350\267\235\347\246\273", nullptr));
        btnDelDis->setText(QString());
        btnAddDis->setText(QString());
        label_2->setText(QCoreApplication::translate("MeasureWidgetClass", "\350\247\222\345\272\246", nullptr));
        btnDelAngle->setText(QString());
        btnAddAngle->setText(QString());
        label_3->setText(QCoreApplication::translate("MeasureWidgetClass", "\344\272\214\347\273\264", nullptr));
        btnDelBiDimensional->setText(QString());
        btnAddBiDimensional->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class MeasureWidgetClass: public Ui_MeasureWidgetClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MEASUREWIDGET_H
