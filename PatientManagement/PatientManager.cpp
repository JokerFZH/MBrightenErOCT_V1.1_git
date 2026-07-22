#include "PatientManager.h"  
#include "../DBControl/ExamReportManager.h"
#include "ui_PatientManager.h" 

PatientManager::PatientManager(QWidget* parent)
	: QWidget(parent)
	, ui(new Ui::PatientManager)
{
	ui->setupUi(this);
	// 设置背景透明
	setAttribute(Qt::WA_TranslucentBackground);

	setWindowFlags(Qt::FramelessWindowHint);

	initConnect();

	QMetaObject::invokeMethod(ui->patientTable, [this] {
		if (ui->patientTable->rowCount() > 0)
			ui->patientTable->emitCurrentSelectedExamId();
		}, Qt::QueuedConnection);
}

PatientManager::~PatientManager()
{
}

void PatientManager::initConnect()
{
	connect(ui->patientTable, &PatientTable::selectionStateChanged,
		this, &PatientManager::patientSelectionStateChanged);
	connect(ui->patientTable, &PatientTable::examItemDoubleClicked,
		this, &PatientManager::examItemDoubleClicked);
	connect(ui->patientTable, &PatientTable::examIdSelected,
		this, &PatientManager::examIdSelected);
	connect(ui->patientTable, &PatientTable::examIdSelected,
		ui->patientTree, &PatientTree::showExamRecords);

	connect(ui->patientButtons, &PatientButtons::newPatientCreated,
		this, &PatientManager::onNewPatientCreated);
	connect(ui->patientButtons, &PatientButtons::searchRequested,
		ui->patientTable, QOverload<const QString&, const QString&,
		const QString&, const QDate&, const QDate&>::of(&PatientTable::applyFilter));

	connect(ui->patientTree, &PatientTree::followUpAnalysisRequested,
		this, [this](int recordIndex, const ExamRecord& record) {
			emit followUpAnalysisRequested(recordIndex, record);
		});
	connect(ui->patientTree, &PatientTree::requestShowResultWidget,
		this, &PatientManager::requestShowResultWidget);
	connect(ui->patientTree, &PatientTree::examRecordActivated,
		this, &PatientManager::examRecordActivated);
	connect(ui->patientButtons, &PatientButtons::requestShowTodayPatients,
		this, &PatientManager::onShowTodayPatients);

	connect(ui->patientButtons, &PatientButtons::patientInfoChanged,
		this, &PatientManager::onPatientInfoChanged);
	connect(ui->patientButtons, &PatientButtons::requestSelectionCheck,
		this, [this]() {
			bool hasSelection = ui->patientTable->hasSelection();
			ui->patientButtons->onSelectionCheckResult(hasSelection);
		});

	// 列过滤相关连接
	connect(ui->patientButtons, &PatientButtons::requestColumnVisibility,
		this, &PatientManager::onRequestColumnVisibility);
	connect(ui->patientButtons, &PatientButtons::columnVisibilityChanged,
		ui->patientTable, &PatientTable::setColumnsVisibility);

	connect(ui->patientButtons, &PatientButtons::advancedSearchRequested,
		ui->patientTable, &PatientTable::applyAdvancedFilter);
}

void PatientManager::updateTreeUI(int curExamId)
{
	ui->patientTree->showExamRecords(curExamId);
}

void PatientManager::onNewPatientCreated(ExamReport& er)
{
	ExamReportManager::GetInstance()->addReport(er);
	m_selectExamIdAfterRefresh = er.exam_id;
	ui->patientTable->refreshData(m_selectExamIdAfterRefresh);
	// 用完即清
	m_selectExamIdAfterRefresh = 0;
}

void PatientManager::onShowTodayPatients(const QDate& day)
{
	ui->patientTable->applyFilter("", "", "", day, day);
}

void PatientManager::onRequestColumnVisibility(FilterDialog* dialog)
{
	if (dialog && ui->patientTable) 
	{
		// 获取当前表格的列显示状态并设置到对话框
		dialog->setColumnVisibility(ui->patientTable->getColumnsVisibility());
	}
}

void PatientManager::onPatientInfoChanged(const ExamReport& er)
{
	if (ExamReportManager::GetInstance()->updateReport(er)) {
		// 同步更新当前上下文中的患者信息
		CurContext::GetInstance()->setCurExamReport(er);
		ui->patientTable->refreshData();
	}
	else {
		qCritical() << QString::fromLocal8Bit("患者信息修改失败！");
	}
}

PatientTable* PatientManager::getPatientTable()
{
	return ui->patientTable;
}

bool PatientManager::hasPatientSelection() const
{
	return ui->patientTable->hasSelection();
}
