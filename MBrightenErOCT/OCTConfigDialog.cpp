#include "OCTConfigDialog.h"
OCTConfigDialog::OCTConfigDialog(QWidget* parent)
	: QDialog(parent) {
	ui.setupUi(this);

	// 初始化菜单
	QStringList menuItems = {
		"Scan Pattern",
		"Data Process",
		"Storage Settings",
		"Signal Control",
		"Language"
	};
	ui.menuList->addItems(menuItems);

	m_scanPage = new ScanPattern(this);
	m_dataPage = new DataProcess(this);
	m_storagePage = new StorageSettings(this);
	m_signalPage = new SignalControl(this);
	m_langPage = new Language(this);

	// 确保顺序与菜单一致  
	ui.contentStack->insertWidget(0, m_scanPage);      // 索引0 - Scan Pattern  
	ui.contentStack->insertWidget(1, m_dataPage);      // 索引1 - Data Process  
	ui.contentStack->insertWidget(2, m_storagePage);   // 索引2 - Storage Settings  
	ui.contentStack->insertWidget(3, m_signalPage);    // 索引3 - Signal Control  
	ui.contentStack->insertWidget(4, m_langPage);      // 索引4 - Language  

	// 连接菜单与页面切换  
	connect(ui.menuList, &QListWidget::currentRowChanged, ui.contentStack, &QStackedWidget::setCurrentIndex);

	// 连接按钮信号  
	connect(ui.btnApply, &QPushButton::clicked, this, &OCTConfigDialog::onApplyButtonClicked);
	connect(ui.btnOk, &QPushButton::clicked, this, &OCTConfigDialog::onOkButtonClicked);
	connect(ui.btnCancel, &QPushButton::clicked, this, &OCTConfigDialog::onCancelButtonClicked);
	// 初始选中第一项  
	ui.menuList->setCurrentRow(0);

}

void OCTConfigDialog::initializeUI()
{
	m_scanPage->updateToUI();
	m_dataPage->updateToUI();
	m_storagePage->updateToUI();
	m_signalPage->updateToUI();
	m_langPage->updateToUI();

	// 重置菜单的选中状态（默认为第一项）  
	ui.menuList->setCurrentRow(0);
	ui.contentStack->setCurrentIndex(0);
}

void OCTConfigDialog::onApplyButtonClicked()
{
	m_scanPage->updateFromUI();
	m_dataPage->updateFromUI();
	m_storagePage->updateFromUI();
	m_signalPage->updateFromUI();
	m_langPage->updateFromUI();
	std::string path;
	path = "../conf/OCT_params_default.xml";
	CfgPara* config = CfgPara::GetInstance();
	config->SaveOCTConfigToFile(path.c_str());
}

void OCTConfigDialog::updateAllPagesToUI()
{
	m_scanPage->updateToUI();
	m_dataPage->updateToUI();
	m_storagePage->updateToUI();
	m_signalPage->updateToUI();
	m_langPage->updateToUI();
}

void OCTConfigDialog::onOkButtonClicked()
{
	onApplyButtonClicked();
	// 关闭窗口  
	accept(); 
}

void OCTConfigDialog::onCancelButtonClicked()
{
	reject();
}