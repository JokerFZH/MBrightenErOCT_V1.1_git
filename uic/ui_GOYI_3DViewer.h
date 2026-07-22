/********************************************************************************
** Form generated from reading UI file 'GOYI_3DViewer.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_GOYI_3DVIEWER_H
#define UI_GOYI_3DVIEWER_H

#include <QtCore/QVariant>
#include <QtGui/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include "ViewPanel3D.h"
#include "ViewPanelSlice.h"

QT_BEGIN_NAMESPACE

class Ui_GOYI_3DViewerClass
{
public:
    QAction *actionContrast;
    QAction *actionOpen;
    QAction *actionRefresh;
    QAction *actionSetting;
    QAction *actionHelp;
    QAction *actionScale;
    QVBoxLayout *verticalLayout;
    QHBoxLayout *horizontalLayout;
    QVBoxLayout *verticalLayout_2;
    QToolBar *mainToolBar;
    QSpacerItem *verticalSpacer_2;
    QGridLayout *ViewPanelMainLayout;
    ViewPanelSlice *widgetSliceYZ;
    ViewPanelSlice *widgetSliceXY;
    ViewPanelSlice *widgetSliceXZ;
    ViewPanel3D *widgetVolume;

    void setupUi(QWidget *GOYI_3DViewerClass)
    {
        if (GOYI_3DViewerClass->objectName().isEmpty())
            GOYI_3DViewerClass->setObjectName("GOYI_3DViewerClass");
        GOYI_3DViewerClass->setWindowModality(Qt::ApplicationModal);
        GOYI_3DViewerClass->resize(1133, 793);
        GOYI_3DViewerClass->setMinimumSize(QSize(800, 600));
        actionContrast = new QAction(GOYI_3DViewerClass);
        actionContrast->setObjectName("actionContrast");
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/GOYI_3DViewer/resource/contrast48.png"), QSize(), QIcon::Normal, QIcon::Off);
        icon.addFile(QString::fromUtf8(":/GOYI_3DViewer/resource/contrast48.png"), QSize(), QIcon::Selected, QIcon::Off);
        actionContrast->setIcon(icon);
        actionOpen = new QAction(GOYI_3DViewerClass);
        actionOpen->setObjectName("actionOpen");
        actionOpen->setCheckable(false);
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/new/open/resource/file-open48.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionOpen->setIcon(icon1);
        actionRefresh = new QAction(GOYI_3DViewerClass);
        actionRefresh->setObjectName("actionRefresh");
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/refresh/resource/refresh48.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionRefresh->setIcon(icon2);
        actionSetting = new QAction(GOYI_3DViewerClass);
        actionSetting->setObjectName("actionSetting");
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/set/resource/setting.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionSetting->setIcon(icon3);
        actionHelp = new QAction(GOYI_3DViewerClass);
        actionHelp->setObjectName("actionHelp");
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/help/resource/help.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionHelp->setIcon(icon4);
        actionScale = new QAction(GOYI_3DViewerClass);
        actionScale->setObjectName("actionScale");
        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/scale/resource/scale.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionScale->setIcon(icon5);
        verticalLayout = new QVBoxLayout(GOYI_3DViewerClass);
        verticalLayout->setSpacing(6);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setSizeConstraint(QLayout::SetDefaultConstraint);
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(1);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        verticalLayout_2 = new QVBoxLayout();
        verticalLayout_2->setSpacing(0);
        verticalLayout_2->setObjectName("verticalLayout_2");
        verticalLayout_2->setSizeConstraint(QLayout::SetFixedSize);
        mainToolBar = new QToolBar(GOYI_3DViewerClass);
        mainToolBar->setObjectName("mainToolBar");
        mainToolBar->setEnabled(true);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(mainToolBar->sizePolicy().hasHeightForWidth());
        mainToolBar->setSizePolicy(sizePolicy);
        mainToolBar->setMinimumSize(QSize(48, 48));
        mainToolBar->setMaximumSize(QSize(48, 400));
        mainToolBar->setAutoFillBackground(false);
        mainToolBar->setStyleSheet(QString::fromUtf8("background-color:#272727;"));
        mainToolBar->setMovable(true);
        mainToolBar->setOrientation(Qt::Vertical);

        verticalLayout_2->addWidget(mainToolBar);

        verticalSpacer_2 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_2->addItem(verticalSpacer_2);


        horizontalLayout->addLayout(verticalLayout_2);

        ViewPanelMainLayout = new QGridLayout();
        ViewPanelMainLayout->setSpacing(2);
        ViewPanelMainLayout->setObjectName("ViewPanelMainLayout");
        ViewPanelMainLayout->setSizeConstraint(QLayout::SetDefaultConstraint);
        ViewPanelMainLayout->setContentsMargins(1, 1, 1, 1);
        widgetSliceYZ = new ViewPanelSlice(GOYI_3DViewerClass);
        widgetSliceYZ->setObjectName("widgetSliceYZ");
        widgetSliceYZ->setMinimumSize(QSize(200, 0));
        widgetSliceYZ->setMaximumSize(QSize(400, 16777215));

        ViewPanelMainLayout->addWidget(widgetSliceYZ, 2, 1, 1, 1);

        widgetSliceXY = new ViewPanelSlice(GOYI_3DViewerClass);
        widgetSliceXY->setObjectName("widgetSliceXY");
        widgetSliceXY->setMinimumSize(QSize(200, 0));
        widgetSliceXY->setMaximumSize(QSize(350, 16777215));

        ViewPanelMainLayout->addWidget(widgetSliceXY, 1, 1, 1, 1);

        widgetSliceXZ = new ViewPanelSlice(GOYI_3DViewerClass);
        widgetSliceXZ->setObjectName("widgetSliceXZ");
        widgetSliceXZ->setMinimumSize(QSize(200, 0));
        widgetSliceXZ->setMaximumSize(QSize(400, 16777215));

        ViewPanelMainLayout->addWidget(widgetSliceXZ, 0, 1, 1, 1);

        widgetVolume = new ViewPanel3D(GOYI_3DViewerClass);
        widgetVolume->setObjectName("widgetVolume");
        widgetVolume->setEnabled(true);
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(widgetVolume->sizePolicy().hasHeightForWidth());
        widgetVolume->setSizePolicy(sizePolicy1);
        widgetVolume->setMinimumSize(QSize(350, 250));
        widgetVolume->setMaximumSize(QSize(16777215, 16777215));
        widgetVolume->setSizeIncrement(QSize(0, 0));

        ViewPanelMainLayout->addWidget(widgetVolume, 0, 0, 3, 1);

        ViewPanelMainLayout->setRowStretch(0, 1);
        ViewPanelMainLayout->setRowStretch(1, 1);
        ViewPanelMainLayout->setRowStretch(2, 1);
        ViewPanelMainLayout->setColumnStretch(0, 7);
        ViewPanelMainLayout->setColumnStretch(1, 3);
        ViewPanelMainLayout->setRowMinimumHeight(0, 1);
        ViewPanelMainLayout->setRowMinimumHeight(1, 1);
        ViewPanelMainLayout->setRowMinimumHeight(2, 1);

        horizontalLayout->addLayout(ViewPanelMainLayout);


        verticalLayout->addLayout(horizontalLayout);


        mainToolBar->addAction(actionOpen);
        mainToolBar->addAction(actionContrast);
        mainToolBar->addAction(actionRefresh);
        mainToolBar->addAction(actionScale);
        mainToolBar->addAction(actionSetting);
        mainToolBar->addAction(actionHelp);

        retranslateUi(GOYI_3DViewerClass);

        QMetaObject::connectSlotsByName(GOYI_3DViewerClass);
    } // setupUi

    void retranslateUi(QWidget *GOYI_3DViewerClass)
    {
        GOYI_3DViewerClass->setWindowTitle(QCoreApplication::translate("GOYI_3DViewerClass", "GOYI_3DViewer", nullptr));
        actionContrast->setText(QCoreApplication::translate("GOYI_3DViewerClass", "Contrast", nullptr));
        actionOpen->setText(QCoreApplication::translate("GOYI_3DViewerClass", "Open", nullptr));
#if QT_CONFIG(tooltip)
        actionOpen->setToolTip(QCoreApplication::translate("GOYI_3DViewerClass", "\346\211\223\345\274\200\346\226\207\344\273\266", nullptr));
#endif // QT_CONFIG(tooltip)
        actionRefresh->setText(QCoreApplication::translate("GOYI_3DViewerClass", "Refresh", nullptr));
#if QT_CONFIG(tooltip)
        actionRefresh->setToolTip(QCoreApplication::translate("GOYI_3DViewerClass", "\345\210\267\346\226\260", nullptr));
#endif // QT_CONFIG(tooltip)
        actionSetting->setText(QCoreApplication::translate("GOYI_3DViewerClass", "Setting", nullptr));
#if QT_CONFIG(tooltip)
        actionSetting->setToolTip(QCoreApplication::translate("GOYI_3DViewerClass", "\350\256\276\347\275\256", nullptr));
#endif // QT_CONFIG(tooltip)
        actionHelp->setText(QCoreApplication::translate("GOYI_3DViewerClass", "Help", nullptr));
#if QT_CONFIG(tooltip)
        actionHelp->setToolTip(QCoreApplication::translate("GOYI_3DViewerClass", "\345\270\256\345\212\251", nullptr));
#endif // QT_CONFIG(tooltip)
        actionScale->setText(QCoreApplication::translate("GOYI_3DViewerClass", "Scale", nullptr));
    } // retranslateUi

};

namespace Ui {
    class GOYI_3DViewerClass: public Ui_GOYI_3DViewerClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_GOYI_3DVIEWER_H
