/********************************************************************************
** Form generated from reading UI file 'ContrastInspector.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CONTRASTINSPECTOR_H
#define UI_CONTRASTINSPECTOR_H

#include <QVTKOpenGLNativeWidget.h>
#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ContrastInspectorClass
{
public:
    QGroupBox *grpWindow;
    QVBoxLayout *verticalLayout_4;
    QWidget *widget_8;
    QGridLayout *gridLayout_2;
    QLabel *label_10;
    QSpacerItem *horizontalSpacer_2;
    QDoubleSpinBox *inMax;
    QDoubleSpinBox *inMin;
    QToolButton *btnShowCoupling;
    QSpacerItem *horizontalSpacer;
    QLabel *label_8;
    QToolButton *btnReset;
    QGroupBox *grpCurve;
    QVBoxLayout *verticalLayout_2;
    QFrame *frame;
    QVBoxLayout *verticalLayout_3;
    QVTKOpenGLNativeWidget *plotWidget;
    QWidget *widget;
    QGridLayout *gridLayout;
    QWidget *widget_4;
    QHBoxLayout *horizontalLayout_5;
    QLabel *label_5;
    QWidget *widget_2;
    QHBoxLayout *horizontalLayout_3;
    QLabel *label_6;
    QDoubleSpinBox *inControlX;
    QSlider *sligerX;
    QWidget *widget_3;
    QHBoxLayout *horizontalLayout_4;
    QLabel *label_7;
    QDoubleSpinBox *inControlY;
    QSlider *sligerY;
    QWidget *widget_6;
    QHBoxLayout *horizontalLayout_8;
    QLabel *label_9;
    QSpinBox *inControlId;
    QSlider *sliderID;
    QWidget *widget_7;
    QHBoxLayout *horizontalLayout_9;
    QToolButton *btnAddControl;
    QToolButton *btnRemoveControl;

    void setupUi(QWidget *ContrastInspectorClass)
    {
        if (ContrastInspectorClass->objectName().isEmpty())
            ContrastInspectorClass->setObjectName("ContrastInspectorClass");
        ContrastInspectorClass->resize(493, 484);
        grpWindow = new QGroupBox(ContrastInspectorClass);
        grpWindow->setObjectName("grpWindow");
        grpWindow->setGeometry(QRect(30, 14, 442, 71));
        grpWindow->setStyleSheet(QString::fromUtf8(""));
        verticalLayout_4 = new QVBoxLayout(grpWindow);
        verticalLayout_4->setSpacing(6);
        verticalLayout_4->setContentsMargins(0, 0, 0, 0);
        verticalLayout_4->setObjectName("verticalLayout_4");
        widget_8 = new QWidget(grpWindow);
        widget_8->setObjectName("widget_8");
        gridLayout_2 = new QGridLayout(widget_8);
        gridLayout_2->setSpacing(6);
        gridLayout_2->setContentsMargins(11, 11, 11, 11);
        gridLayout_2->setObjectName("gridLayout_2");
        gridLayout_2->setHorizontalSpacing(12);
        gridLayout_2->setVerticalSpacing(6);
        label_10 = new QLabel(widget_8);
        label_10->setObjectName("label_10");
        label_10->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_2->addWidget(label_10, 0, 3, 1, 1);

        horizontalSpacer_2 = new QSpacerItem(5, 20, QSizePolicy::Fixed, QSizePolicy::Minimum);

        gridLayout_2->addItem(horizontalSpacer_2, 0, 2, 1, 1);

        inMax = new QDoubleSpinBox(widget_8);
        inMax->setObjectName("inMax");
        QSizePolicy sizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(inMax->sizePolicy().hasHeightForWidth());
        inMax->setSizePolicy(sizePolicy);
        inMax->setMinimumSize(QSize(64, 0));
        inMax->setMaximumSize(QSize(80, 16777215));
        inMax->setFocusPolicy(Qt::WheelFocus);
        inMax->setButtonSymbols(QAbstractSpinBox::NoButtons);
        inMax->setKeyboardTracking(false);
        inMax->setDecimals(0);
        inMax->setMaximum(255.000000000000000);

        gridLayout_2->addWidget(inMax, 0, 4, 1, 1);

        inMin = new QDoubleSpinBox(widget_8);
        inMin->setObjectName("inMin");
        sizePolicy.setHeightForWidth(inMin->sizePolicy().hasHeightForWidth());
        inMin->setSizePolicy(sizePolicy);
        inMin->setMinimumSize(QSize(64, 0));
        inMin->setMaximumSize(QSize(80, 16777215));
        inMin->setFocusPolicy(Qt::WheelFocus);
        inMin->setButtonSymbols(QAbstractSpinBox::NoButtons);
        inMin->setKeyboardTracking(false);
        inMin->setDecimals(0);
        inMin->setMaximum(255.000000000000000);

        gridLayout_2->addWidget(inMin, 0, 1, 1, 1);

        btnShowCoupling = new QToolButton(widget_8);
        btnShowCoupling->setObjectName("btnShowCoupling");
        btnShowCoupling->setMinimumSize(QSize(60, 0));

        gridLayout_2->addWidget(btnShowCoupling, 0, 7, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_2->addItem(horizontalSpacer, 0, 5, 1, 1);

        label_8 = new QLabel(widget_8);
        label_8->setObjectName("label_8");
        label_8->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_2->addWidget(label_8, 0, 0, 1, 1);

        btnReset = new QToolButton(widget_8);
        btnReset->setObjectName("btnReset");
        btnReset->setMinimumSize(QSize(60, 0));

        gridLayout_2->addWidget(btnReset, 0, 6, 1, 1);


        verticalLayout_4->addWidget(widget_8);

        grpCurve = new QGroupBox(ContrastInspectorClass);
        grpCurve->setObjectName("grpCurve");
        grpCurve->setGeometry(QRect(30, 95, 451, 391));
        verticalLayout_2 = new QVBoxLayout(grpCurve);
        verticalLayout_2->setSpacing(10);
        verticalLayout_2->setContentsMargins(11, 11, 11, 11);
        verticalLayout_2->setObjectName("verticalLayout_2");
        frame = new QFrame(grpCurve);
        frame->setObjectName("frame");
        frame->setMinimumSize(QSize(0, 202));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);
        verticalLayout_3 = new QVBoxLayout(frame);
        verticalLayout_3->setSpacing(6);
        verticalLayout_3->setContentsMargins(0, 0, 0, 0);
        verticalLayout_3->setObjectName("verticalLayout_3");
        plotWidget = new QVTKOpenGLNativeWidget(frame);
        plotWidget->setObjectName("plotWidget");
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Minimum);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(plotWidget->sizePolicy().hasHeightForWidth());
        plotWidget->setSizePolicy(sizePolicy1);
        plotWidget->setStyleSheet(QString::fromUtf8("background-color:white;"));

        verticalLayout_3->addWidget(plotWidget);


        verticalLayout_2->addWidget(frame);

        widget = new QWidget(grpCurve);
        widget->setObjectName("widget");
        gridLayout = new QGridLayout(widget);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName("gridLayout");
        gridLayout->setHorizontalSpacing(10);
        gridLayout->setVerticalSpacing(4);
        widget_4 = new QWidget(widget);
        widget_4->setObjectName("widget_4");
        widget_4->setMinimumSize(QSize(20, 0));
        horizontalLayout_5 = new QHBoxLayout(widget_4);
        horizontalLayout_5->setSpacing(2);
        horizontalLayout_5->setContentsMargins(0, 0, 0, 0);
        horizontalLayout_5->setObjectName("horizontalLayout_5");
        label_5 = new QLabel(widget_4);
        label_5->setObjectName("label_5");
        label_5->setMaximumSize(QSize(16777215, 60));

        horizontalLayout_5->addWidget(label_5);


        gridLayout->addWidget(widget_4, 0, 0, 1, 2);

        widget_2 = new QWidget(widget);
        widget_2->setObjectName("widget_2");
        horizontalLayout_3 = new QHBoxLayout(widget_2);
        horizontalLayout_3->setSpacing(2);
        horizontalLayout_3->setContentsMargins(0, 0, 0, 0);
        horizontalLayout_3->setObjectName("horizontalLayout_3");
        label_6 = new QLabel(widget_2);
        label_6->setObjectName("label_6");

        horizontalLayout_3->addWidget(label_6);

        inControlX = new QDoubleSpinBox(widget_2);
        inControlX->setObjectName("inControlX");
        QSizePolicy sizePolicy2(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(inControlX->sizePolicy().hasHeightForWidth());
        inControlX->setSizePolicy(sizePolicy2);
        inControlX->setMinimumSize(QSize(80, 0));
        inControlX->setMaximumSize(QSize(80, 16777215));
        QFont font;
        font.setPointSize(12);
        inControlX->setFont(font);
        inControlX->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        inControlX->setKeyboardTracking(false);
        inControlX->setDecimals(0);
        inControlX->setMaximum(255.000000000000000);

        horizontalLayout_3->addWidget(inControlX);

        sligerX = new QSlider(widget_2);
        sligerX->setObjectName("sligerX");
        sligerX->setMaximum(255);
        sligerX->setValue(100);
        sligerX->setOrientation(Qt::Horizontal);

        horizontalLayout_3->addWidget(sligerX);


        gridLayout->addWidget(widget_2, 1, 0, 1, 3);

        widget_3 = new QWidget(widget);
        widget_3->setObjectName("widget_3");
        horizontalLayout_4 = new QHBoxLayout(widget_3);
        horizontalLayout_4->setSpacing(2);
        horizontalLayout_4->setContentsMargins(0, 0, 0, 0);
        horizontalLayout_4->setObjectName("horizontalLayout_4");
        label_7 = new QLabel(widget_3);
        label_7->setObjectName("label_7");

        horizontalLayout_4->addWidget(label_7);

        inControlY = new QDoubleSpinBox(widget_3);
        inControlY->setObjectName("inControlY");
        sizePolicy2.setHeightForWidth(inControlY->sizePolicy().hasHeightForWidth());
        inControlY->setSizePolicy(sizePolicy2);
        inControlY->setMinimumSize(QSize(80, 0));
        inControlY->setMaximumSize(QSize(80, 16777215));
        inControlY->setFont(font);
        inControlY->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        inControlY->setKeyboardTracking(false);
        inControlY->setDecimals(2);
        inControlY->setMaximum(1.000000000000000);
        inControlY->setSingleStep(0.010000000000000);

        horizontalLayout_4->addWidget(inControlY);

        sligerY = new QSlider(widget_3);
        sligerY->setObjectName("sligerY");
        sligerY->setMaximum(100);
        sligerY->setValue(1);
        sligerY->setOrientation(Qt::Horizontal);

        horizontalLayout_4->addWidget(sligerY);


        gridLayout->addWidget(widget_3, 2, 0, 1, 3);

        widget_6 = new QWidget(widget);
        widget_6->setObjectName("widget_6");
        widget_6->setMaximumSize(QSize(16777215, 40));
        horizontalLayout_8 = new QHBoxLayout(widget_6);
        horizontalLayout_8->setSpacing(2);
        horizontalLayout_8->setContentsMargins(0, 0, 0, 0);
        horizontalLayout_8->setObjectName("horizontalLayout_8");
        label_9 = new QLabel(widget_6);
        label_9->setObjectName("label_9");
        label_9->setMaximumSize(QSize(20, 40));

        horizontalLayout_8->addWidget(label_9);

        inControlId = new QSpinBox(widget_6);
        inControlId->setObjectName("inControlId");
        sizePolicy2.setHeightForWidth(inControlId->sizePolicy().hasHeightForWidth());
        inControlId->setSizePolicy(sizePolicy2);
        inControlId->setMinimumSize(QSize(40, 0));
        inControlId->setMaximumSize(QSize(80, 40));
        inControlId->setFont(font);
        inControlId->setKeyboardTracking(false);

        horizontalLayout_8->addWidget(inControlId);

        sliderID = new QSlider(widget_6);
        sliderID->setObjectName("sliderID");
        sliderID->setMinimum(1);
        sliderID->setOrientation(Qt::Horizontal);

        horizontalLayout_8->addWidget(sliderID);

        widget_7 = new QWidget(widget_6);
        widget_7->setObjectName("widget_7");
        widget_7->setMaximumSize(QSize(60, 40));
        horizontalLayout_9 = new QHBoxLayout(widget_7);
        horizontalLayout_9->setSpacing(4);
        horizontalLayout_9->setContentsMargins(0, 0, 0, 0);
        horizontalLayout_9->setObjectName("horizontalLayout_9");
        btnAddControl = new QToolButton(widget_7);
        btnAddControl->setObjectName("btnAddControl");

        horizontalLayout_9->addWidget(btnAddControl);

        btnRemoveControl = new QToolButton(widget_7);
        btnRemoveControl->setObjectName("btnRemoveControl");

        horizontalLayout_9->addWidget(btnRemoveControl);


        horizontalLayout_8->addWidget(widget_7);


        gridLayout->addWidget(widget_6, 0, 2, 1, 1);

        gridLayout->setRowStretch(0, 1);

        verticalLayout_2->addWidget(widget);


        retranslateUi(ContrastInspectorClass);

        QMetaObject::connectSlotsByName(ContrastInspectorClass);
    } // setupUi

    void retranslateUi(QWidget *ContrastInspectorClass)
    {
        ContrastInspectorClass->setWindowTitle(QCoreApplication::translate("ContrastInspectorClass", "ContrastInspector", nullptr));
        grpWindow->setTitle(QCoreApplication::translate("ContrastInspectorClass", "Linear Image Contrast Adjustment:", nullptr));
        label_10->setText(QCoreApplication::translate("ContrastInspectorClass", "Maximum:", nullptr));
#if QT_CONFIG(tooltip)
        inMin->setToolTip(QString());
#endif // QT_CONFIG(tooltip)
        btnShowCoupling->setText(QCoreApplication::translate("ContrastInspectorClass", "Coupling", nullptr));
        label_8->setText(QCoreApplication::translate("ContrastInspectorClass", "Minimum:", nullptr));
        btnReset->setText(QCoreApplication::translate("ContrastInspectorClass", "Reset", nullptr));
        grpCurve->setTitle(QCoreApplication::translate("ContrastInspectorClass", "Curve-Based Image Contrast Adjustment:", nullptr));
        label_5->setText(QCoreApplication::translate("ContrastInspectorClass", "Selected control point:", nullptr));
        label_6->setText(QCoreApplication::translate("ContrastInspectorClass", "x:", nullptr));
#if QT_CONFIG(tooltip)
        inControlX->setToolTip(QCoreApplication::translate("ContrastInspectorClass", "The x-coordinate of the selected control point. The x-coordinate represents input image intensity.", nullptr));
#endif // QT_CONFIG(tooltip)
        label_7->setText(QCoreApplication::translate("ContrastInspectorClass", "y:", nullptr));
#if QT_CONFIG(tooltip)
        inControlY->setToolTip(QCoreApplication::translate("ContrastInspectorClass", "The y-coordinate of the selected control point. The y-coordinate represents the index into the color map used to display the image. Its values are in the range [0 1].", nullptr));
#endif // QT_CONFIG(tooltip)
        label_9->setText(QCoreApplication::translate("ContrastInspectorClass", "Id:", nullptr));
#if QT_CONFIG(tooltip)
        inControlId->setToolTip(QCoreApplication::translate("ContrastInspectorClass", "Index of the selected control point", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        btnAddControl->setToolTip(QCoreApplication::translate("ContrastInspectorClass", "Increase the number of control points on the curve", nullptr));
#endif // QT_CONFIG(tooltip)
        btnAddControl->setText(QCoreApplication::translate("ContrastInspectorClass", "+", nullptr));
#if QT_CONFIG(tooltip)
        btnRemoveControl->setToolTip(QCoreApplication::translate("ContrastInspectorClass", "Decrease the number of control points on the curve", nullptr));
#endif // QT_CONFIG(tooltip)
        btnRemoveControl->setText(QCoreApplication::translate("ContrastInspectorClass", "-", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ContrastInspectorClass: public Ui_ContrastInspectorClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CONTRASTINSPECTOR_H
