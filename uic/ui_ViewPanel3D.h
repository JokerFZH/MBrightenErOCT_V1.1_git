/********************************************************************************
** Form generated from reading UI file 'ViewPanel3D.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_VIEWPANEL3D_H
#define UI_VIEWPANEL3D_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QWidget>
#include <qvtkopenglnativewidget.h>

QT_BEGIN_NAMESPACE

class Ui_ViewPanel3DClass
{
public:
    QGridLayout *verticalLayout;
    QWidget *sidebar;
    QHBoxLayout *horizontalLayout;
    QToolButton *btnAlgorithm;
    QToolButton *btnScreenshot;
    QToolButton *btnSave;
    QToolButton *btnRefresh;
    QToolButton *btnSameCamera;
    QToolButton *btnBoxWidget;
    QToolButton *btnCutline;
    QWidget *widget_2;
    QHBoxLayout *horizontalLayout_2;
    QComboBox *cboxLine;
    QToolButton *btnLineAdd;
    QToolButton *btnLineDel;
    QSpacerItem *horizontalSpacer;
    QVTKOpenGLNativeWidget *widget;

    void setupUi(QWidget *ViewPanel3DClass)
    {
        if (ViewPanel3DClass->objectName().isEmpty())
            ViewPanel3DClass->setObjectName("ViewPanel3DClass");
        ViewPanel3DClass->resize(540, 365);
        ViewPanel3DClass->setAutoFillBackground(true);
        verticalLayout = new QGridLayout(ViewPanel3DClass);
        verticalLayout->setSpacing(0);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        sidebar = new QWidget(ViewPanel3DClass);
        sidebar->setObjectName("sidebar");
        sidebar->setMinimumSize(QSize(0, 32));
        sidebar->setMaximumSize(QSize(16777215, 32));
        sidebar->setAutoFillBackground(true);
        sidebar->setProperty("spacing", QVariant(0));
        sidebar->setContentsMargins(0, 0, 0, 0);
        horizontalLayout = new QHBoxLayout(sidebar);
        horizontalLayout->setSpacing(2);
        horizontalLayout->setContentsMargins(11, 11, 11, 11);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(3, 0, 0, 0);
        btnAlgorithm = new QToolButton(sidebar);
        btnAlgorithm->setObjectName("btnAlgorithm");
        btnAlgorithm->setMinimumSize(QSize(32, 32));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/3d/resource/algorithm.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnAlgorithm->setIcon(icon);
        btnAlgorithm->setAutoRaise(true);

        horizontalLayout->addWidget(btnAlgorithm);

        btnScreenshot = new QToolButton(sidebar);
        btnScreenshot->setObjectName("btnScreenshot");
        btnScreenshot->setMinimumSize(QSize(32, 32));
        btnScreenshot->setMaximumSize(QSize(16777215, 16777215));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/new/screencapture/resource/screen.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnScreenshot->setIcon(icon1);
        btnScreenshot->setIconSize(QSize(16, 16));
        btnScreenshot->setToolButtonStyle(Qt::ToolButtonIconOnly);
        btnScreenshot->setAutoRaise(true);

        horizontalLayout->addWidget(btnScreenshot);

        btnSave = new QToolButton(sidebar);
        btnSave->setObjectName("btnSave");
        btnSave->setMinimumSize(QSize(32, 32));
        btnSave->setMaximumSize(QSize(16777215, 16777215));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/save/resource/save.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnSave->setIcon(icon2);
        btnSave->setIconSize(QSize(16, 16));
        btnSave->setToolButtonStyle(Qt::ToolButtonIconOnly);
        btnSave->setAutoRaise(true);

        horizontalLayout->addWidget(btnSave);

        btnRefresh = new QToolButton(sidebar);
        btnRefresh->setObjectName("btnRefresh");
        btnRefresh->setMinimumSize(QSize(32, 32));
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/3d/resource/reset.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnRefresh->setIcon(icon3);
        btnRefresh->setAutoRaise(true);

        horizontalLayout->addWidget(btnRefresh);

        btnSameCamera = new QToolButton(sidebar);
        btnSameCamera->setObjectName("btnSameCamera");
        btnSameCamera->setMinimumSize(QSize(32, 32));
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/SameCamera/resource/samecam32.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnSameCamera->setIcon(icon4);
        btnSameCamera->setIconSize(QSize(24, 24));
        btnSameCamera->setCheckable(true);
        btnSameCamera->setChecked(false);
        btnSameCamera->setPopupMode(QToolButton::DelayedPopup);

        horizontalLayout->addWidget(btnSameCamera);

        btnBoxWidget = new QToolButton(sidebar);
        btnBoxWidget->setObjectName("btnBoxWidget");
        btnBoxWidget->setMinimumSize(QSize(32, 32));
        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/3d/resource/cut.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnBoxWidget->setIcon(icon5);
        btnBoxWidget->setCheckable(true);
        btnBoxWidget->setChecked(false);
        btnBoxWidget->setPopupMode(QToolButton::DelayedPopup);

        horizontalLayout->addWidget(btnBoxWidget);

        btnCutline = new QToolButton(sidebar);
        btnCutline->setObjectName("btnCutline");
        btnCutline->setMinimumSize(QSize(32, 32));
        QIcon icon6;
        icon6.addFile(QString::fromUtf8(":/3d/resource/cut-line.png"), QSize(), QIcon::Normal, QIcon::Off);
        btnCutline->setIcon(icon6);
        btnCutline->setCheckable(true);

        horizontalLayout->addWidget(btnCutline);

        widget_2 = new QWidget(sidebar);
        widget_2->setObjectName("widget_2");
        widget_2->setAutoFillBackground(false);
        widget_2->setStyleSheet(QString::fromUtf8("background-color:#646464"));
        horizontalLayout_2 = new QHBoxLayout(widget_2);
        horizontalLayout_2->setSpacing(0);
        horizontalLayout_2->setContentsMargins(11, 11, 11, 11);
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        horizontalLayout_2->setContentsMargins(0, 0, 0, 0);
        cboxLine = new QComboBox(widget_2);
        cboxLine->setObjectName("cboxLine");
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(cboxLine->sizePolicy().hasHeightForWidth());
        cboxLine->setSizePolicy(sizePolicy);
        cboxLine->setMinimumSize(QSize(0, 28));
        cboxLine->setAutoFillBackground(false);

        horizontalLayout_2->addWidget(cboxLine);

        btnLineAdd = new QToolButton(widget_2);
        btnLineAdd->setObjectName("btnLineAdd");
        QSizePolicy sizePolicy1(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(btnLineAdd->sizePolicy().hasHeightForWidth());
        btnLineAdd->setSizePolicy(sizePolicy1);
        btnLineAdd->setMaximumSize(QSize(20, 16777215));
        btnLineAdd->setAutoFillBackground(false);

        horizontalLayout_2->addWidget(btnLineAdd);

        btnLineDel = new QToolButton(widget_2);
        btnLineDel->setObjectName("btnLineDel");
        sizePolicy1.setHeightForWidth(btnLineDel->sizePolicy().hasHeightForWidth());
        btnLineDel->setSizePolicy(sizePolicy1);
        btnLineDel->setMaximumSize(QSize(20, 16777215));
        btnLineDel->setAutoFillBackground(false);

        horizontalLayout_2->addWidget(btnLineDel);


        horizontalLayout->addWidget(widget_2);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        verticalLayout->addWidget(sidebar, 1, 0, 1, 1);

        widget = new QVTKOpenGLNativeWidget(ViewPanel3DClass);
        widget->setObjectName("widget");

        verticalLayout->addWidget(widget, 0, 0, 1, 1);


        retranslateUi(ViewPanel3DClass);

        QMetaObject::connectSlotsByName(ViewPanel3DClass);
    } // setupUi

    void retranslateUi(QWidget *ViewPanel3DClass)
    {
        ViewPanel3DClass->setWindowTitle(QCoreApplication::translate("ViewPanel3DClass", "ViewPanel3D", nullptr));
#if QT_CONFIG(tooltip)
        btnAlgorithm->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\347\256\227\346\263\225", nullptr));
#endif // QT_CONFIG(tooltip)
        btnAlgorithm->setText(QCoreApplication::translate("ViewPanel3DClass", "\345\210\206\345\211\262", nullptr));
#if QT_CONFIG(tooltip)
        btnScreenshot->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\346\210\252\345\233\276", nullptr));
#endif // QT_CONFIG(tooltip)
        btnScreenshot->setText(QCoreApplication::translate("ViewPanel3DClass", "\346\210\252\345\233\276", nullptr));
#if QT_CONFIG(tooltip)
        btnSave->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\344\277\235\345\255\230", nullptr));
#endif // QT_CONFIG(tooltip)
        btnSave->setText(QCoreApplication::translate("ViewPanel3DClass", "\344\277\235\345\255\230", nullptr));
#if QT_CONFIG(tooltip)
        btnRefresh->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\345\210\235\345\247\213\345\212\240\350\275\275", nullptr));
#endif // QT_CONFIG(tooltip)
        btnRefresh->setText(QCoreApplication::translate("ViewPanel3DClass", "\345\210\267\346\226\260", nullptr));
#if QT_CONFIG(tooltip)
        btnSameCamera->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\350\243\201\345\211\252", nullptr));
#endif // QT_CONFIG(tooltip)
        btnSameCamera->setText(QCoreApplication::translate("ViewPanel3DClass", "\350\243\201\345\211\252", nullptr));
#if QT_CONFIG(tooltip)
        btnBoxWidget->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\350\243\201\345\211\252", nullptr));
#endif // QT_CONFIG(tooltip)
        btnBoxWidget->setText(QCoreApplication::translate("ViewPanel3DClass", "\350\243\201\345\211\252", nullptr));
#if QT_CONFIG(tooltip)
        btnCutline->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "\345\210\207\345\211\262\347\272\277", nullptr));
#endif // QT_CONFIG(tooltip)
        btnCutline->setText(QCoreApplication::translate("ViewPanel3DClass", "\345\210\207\347\211\207\347\272\277", nullptr));
#if QT_CONFIG(tooltip)
        cboxLine->setToolTip(QCoreApplication::translate("ViewPanel3DClass", "<html><head/><body><p>\346\265\213\351\207\217</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        btnLineAdd->setText(QCoreApplication::translate("ViewPanel3DClass", "+", nullptr));
        btnLineDel->setText(QCoreApplication::translate("ViewPanel3DClass", "-", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ViewPanel3DClass: public Ui_ViewPanel3DClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_VIEWPANEL3D_H
