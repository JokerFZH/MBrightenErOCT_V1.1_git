#include "MainTitleBar.h"

MainTitleBar::MainTitleBar(QWidget *parent)
    : BaseTitleBar(parent)
{
    ui.setupUi(this);
}


void MainTitleBar::InitCtrl()
{
	m_pButtonMedical = new QPushButton;
	m_pButtonOCT = new QPushButton;
	m_pButtonAnalysis = new QPushButton;


	m_pButtonMedical->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pButtonOCT->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));
	m_pButtonAnalysis->setFixedSize(QSize(BUTTON_WIDTH, BUTTON_HEIGHT));

	m_pButtonMedical->setObjectName("m_pButtonMedical");
	m_pButtonOCT->setObjectName("m_pButtonOCT");
	m_pButtonAnalysis->setObjectName("m_pButtonAnalysis");
}

void MainTitleBar::AddCtrToLayOut()
{

	mylayout->addWidget(m_pIcon);
	mylayout->addWidget(m_pTitleContent);
	mylayout->addWidget(m_pButtonMedical);
	mylayout->addWidget(m_pButtonOCT);
	mylayout->addWidget(m_pButtonAnalysis);

	mylayout->addWidget(m_pButtonTop);
	mylayout->addWidget(m_pButtonMin);
	mylayout->addWidget(m_pButtonRestore);
	mylayout->addWidget(m_pButtonMax);
	mylayout->addWidget(m_pButtonClose);
}

MainTitleBar::~MainTitleBar()
{}
