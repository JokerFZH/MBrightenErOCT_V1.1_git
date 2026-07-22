/********************************************************************************
** Form generated from reading UI file 'ViewPanelSlice.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_VIEWPANELSLICE_H
#define UI_VIEWPANELSLICE_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSlider>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include <qvtkopenglnativewidget.h>
#include "measurewidget.h"

QT_BEGIN_NAMESPACE

class Ui_ViewPanelSliceClass
{
public:
    QVBoxLayout *verticalLayout;
    QHBoxLayout *layoutInfo;
    QVTKOpenGLNativeWidget *widget;
    MeasureWidget *widgetMeasure;
    QWidget *sidebar;
    QHBoxLayout *horizontalLayout;
    QToolButton *btnScreenshot;
    QToolButton *btnRotate;
    QToolButton *btnMeasure;
    QSlider *inSlicePosition;
    QLabel *SliceInfoLabel;

    void setupUi(QWidget *ViewPanelSliceClass)
    {
        if (ViewPanelSliceClass->objectName().isEmpty())
            ViewPanelSliceClass->setObjectName("ViewPanelSliceClass");
        ViewPanelSliceClass->resize(619, 468);
        verticalLayout = new QVBoxLayout(ViewPanelSliceClass);
        verticalLayout->setSpacing(0);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        layoutInfo = new QHBoxLayout();
        layoutInfo->setSpacing(0);
        layoutInfo->setObjectName("layoutInfo");
        widget = new QVTKOpenGLNativeWidget(ViewPanelSliceClass);
        widget->setObjectName("widget");
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(widget->sizePolicy().hasHeightForWidth());
        widget->setSizePolicy(sizePolicy);
        widget->setMinimumSize(QSize(0, 0));
        widget->setMaximumSize(QSize(16777215, 16777215));

        layoutInfo->addWidget(widget);

        widgetMeasure = new MeasureWidget(ViewPanelSliceClass);
        widgetMeasure->setObjectName("widgetMeasure");
        widgetMeasure->setMinimumSize(QSize(0, 0));
        widgetMeasure->setMaximumSize(QSize(100, 16777215));

        layoutInfo->addWidget(widgetMeasure);


        verticalLayout->addLayout(layoutInfo);

        sidebar = new QWidget(ViewPanelSliceClass);
        sidebar->setObjectName("sidebar");
        sidebar->setMaximumSize(QSize(16777215, 32));
        sidebar->setAutoFillBackground(true);
        sidebar->setProperty("spacing", QVariant(0));
        sidebar->setContentsMargins(0, 0, 0, 0);
        horizontalLayout = new QHBoxLayout(sidebar);
        horizontalLayout->setSpacing(2);
        horizontalLayout->setContentsMargins(11, 11, 11, 11);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(3, 0, 0, 0);
        btnScreenshot = new QToolButton(sidebar);
        btnScreenshot->setObjectName("btnScreenshot");
        btnScreenshot->setMinimumSize(QSize(32, 32));
        btnScreenshot->setMaximumSize(QSize(32, 32));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/new/screencapture/resource/screen32.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnScreenshot->setIcon(icon);
        btnScreenshot->setIconSize(QSize(16, 16));
        btnScreenshot->setAutoRaise(true);

        horizontalLayout->addWidget(btnScreenshot);

        btnRotate = new QToolButton(sidebar);
        btnRotate->setObjectName("btnRotate");
        btnRotate->setMinimumSize(QSize(32, 32));
        btnRotate->setMaximumSize(QSize(32, 32));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/rotate/resource/rotate.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnRotate->setIcon(icon1);
        btnRotate->setIconSize(QSize(16, 16));
        btnRotate->setAutoRaise(true);

        horizontalLayout->addWidget(btnRotate);

        btnMeasure = new QToolButton(sidebar);
        btnMeasure->setObjectName("btnMeasure");
        btnMeasure->setMinimumSize(QSize(32, 32));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/Measure/resource/Measure.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnMeasure->setIcon(icon2);
        btnMeasure->setCheckable(true);
        btnMeasure->setChecked(false);

        horizontalLayout->addWidget(btnMeasure);

        inSlicePosition = new QSlider(sidebar);
        inSlicePosition->setObjectName("inSlicePosition");
        inSlicePosition->setAutoFillBackground(false);
        inSlicePosition->setPageStep(1);
        inSlicePosition->setOrientation(Qt::Horizontal);

        horizontalLayout->addWidget(inSlicePosition);

        SliceInfoLabel = new QLabel(sidebar);
        SliceInfoLabel->setObjectName("SliceInfoLabel");
        QSizePolicy sizePolicy1(QSizePolicy::Fixed, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(SliceInfoLabel->sizePolicy().hasHeightForWidth());
        SliceInfoLabel->setSizePolicy(sizePolicy1);
        SliceInfoLabel->setMinimumSize(QSize(65, 0));
        SliceInfoLabel->setMaximumSize(QSize(65, 16777215));
        SliceInfoLabel->setStyleSheet(QString::fromUtf8("color:#FEFEFE;"));

        horizontalLayout->addWidget(SliceInfoLabel);


        verticalLayout->addWidget(sidebar);


        retranslateUi(ViewPanelSliceClass);

        QMetaObject::connectSlotsByName(ViewPanelSliceClass);
    } // setupUi

    void retranslateUi(QWidget *ViewPanelSliceClass)
    {
        ViewPanelSliceClass->setWindowTitle(QCoreApplication::translate("ViewPanelSliceClass", "ViewPanelSlice", nullptr));
#if QT_CONFIG(tooltip)
        btnScreenshot->setToolTip(QCoreApplication::translate("ViewPanelSliceClass", "<html><head/><body><p>\344\277\235\345\255\230\346\210\252\345\233\276</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        btnScreenshot->setText(QCoreApplication::translate("ViewPanelSliceClass", "...", nullptr));
#if QT_CONFIG(tooltip)
        btnRotate->setToolTip(QCoreApplication::translate("ViewPanelSliceClass", "<html><head/><body><p>\346\227\213\350\275\254</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        btnRotate->setText(QCoreApplication::translate("ViewPanelSliceClass", "...", nullptr));
#if QT_CONFIG(tooltip)
        btnMeasure->setToolTip(QCoreApplication::translate("ViewPanelSliceClass", "<html><head/><body><p>\346\265\213\351\207\217</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        btnMeasure->setText(QCoreApplication::translate("ViewPanelSliceClass", "...", nullptr));
        SliceInfoLabel->setText(QCoreApplication::translate("ViewPanelSliceClass", "1000/1000", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ViewPanelSliceClass: public Ui_ViewPanelSliceClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_VIEWPANELSLICE_H
