#include "StorageSettings.h"  
#include "../Common/Pubh/CfgPara.h"
#include<qdatetime>
#include <QCheckBox>
#include <core/types_c.h>
StorageSettings::StorageSettings(QWidget* parent)
	: QWidget(parent) {
	ui.setupUi(this);

    m_config = CfgPara::GetInstance();
    std::map<int, QString> mapFlag;
    mapFlag.insert(std::pair<int, QString>(1, "only acq raw data"));
    mapFlag.insert(std::pair<int, QString>(2, "calc raw data file"));
    mapFlag.insert(std::pair<int, QString>(3, "using background"));
    mapFlag.insert(std::pair<int, QString>(4, "save dac data"));
    mapFlag.insert(std::pair<int, QString>(5, "move cross preview path"));
    mapFlag.insert(std::pair<int, QString>(6, "exchange X-Y path"));
    mapFlag.insert(std::pair<int, QString>(7, "save preview images"));
    mapFlag.insert(std::pair<int, QString>(8, "save raw data"));
    mapFlag.insert(std::pair<int, QString>(9, "Continue Preview"));
    mapFlag.insert(std::pair<int, QString>(10, "Real Time Denoised"));
    mapFlag.insert(std::pair<int, QString>(11, "save checked images"));
    QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    sizePolicy.setHorizontalStretch(0);
    sizePolicy.setVerticalStretch(0);

    for (auto it = mapFlag.begin(); it != mapFlag.end(); it++)
    {
        QCheckBox* ch = new QCheckBox(this);
        ch->setStyleSheet("QCheckBox{color:#f0f0f0;}"
            "QCheckBox::indicator{width: 16px;height: 16px;image: url(:/logo/resource/CheckBoxUnChecked.png);}"
            "QCheckBox::indicator:checked{width: 16px;height: 16px;image: url(:/logo/resource/CheckBoxChecked.png);}"
        );
        ch->setText(it->second);
        ch->setProperty("flag", it->first);
        ch->setChecked(m_config->m_log & (1U << it->first));
        sizePolicy.setHeightForWidth(ch->sizePolicy().hasHeightForWidth());
        ch->setSizePolicy(sizePolicy);
        ui.verticalLayout->addWidget(ch);

        connect(ch, &QCheckBox::clicked, this, &StorageSettings::onFlowCtrlClick);
    }
}

void StorageSettings::updateFromUI()
{
}

void StorageSettings::updateToUI()
{
	ui.lineEdit_ForderPath->setText(QString::fromStdString(m_config->forderFolder));
}
void StorageSettings::onFlowCtrlClick()
{
    int bitPosition = 0;
    QCheckBox* button = qobject_cast<QCheckBox*>(sender());
    if (button)
    {
        bitPosition = button->property("flag").toInt();
    }
    else
    {
        return;
    }
    if (button->isChecked()) {
        m_config->m_log |= (1U << bitPosition);
    }
    else {
        m_config->m_log &= ~(1U << bitPosition);
    }
}

void StorageSettings::showEvent(QShowEvent* event)
{
	updateToUI();
	QWidget::showEvent(event);
}