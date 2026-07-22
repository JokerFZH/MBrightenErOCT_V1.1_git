#include "PatientTable.h"
#include "PatientTableModel.h"
#include <QSortFilterProxyModel>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QItemSelectionModel>
#include <QSettings>
#include <QMessageBox>
#include <QApplication>
#include <QSet>
#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include "../CustomQtWidgets/BaseDialog.h"
#include "../DBControl/Common.h"
#include "../DBControl/ExamReportManager.h"
#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/CurContext.h"
#include "../Common/Pubh/CfgPara.h"

PatientTable::PatientTable(QWidget* parent)
	: QWidget(parent)
	, m_view(new QTableView(this))
	, m_model(new PatientTableModel(this))
	, m_proxy(new PatientFilterProxyModel(this))
{
	initUi();
}

PatientTable::~PatientTable() {}

int PatientTable::rowCount() const
{
	return m_model ? m_model->rowCount() : 0;
}

void PatientTable::emitCurrentSelectedExamId()
{
	if (!m_view || !m_model || !m_proxy)
		return;
	QModelIndex idx = m_view->currentIndex();
	if (!idx.isValid())   // 没有选中
		return;
	int row = m_proxy->mapToSource(idx).row();
	if (row >= 0 && row < m_model->rowCount()) 
	{
		ExamReport er = m_model->examAt(row);
		emit examIdSelected(er.exam_id);
	}
}

void PatientTable::initUi() 
{
	// 布局
	auto lay = new QVBoxLayout(this);
	lay->addWidget(m_view);
	// 边距
	lay->setContentsMargins(0, 8, 0, 0); // (left, top, right, bottom)
	setLayout(lay);

	m_view->setStyleSheet(
	R"(QTableView {
    background-color: #343434;
    color: #f0f0f0;
    padding: 4px;
    border: 1px solid #4c4d54; 
    selection-background-color: #6c757d;
    selection-color: #f0f0f0;
    gridline-color: #4c4d54;
    }
    QHeaderView::section {
        color: #f0f0f0;
        background-color: #343434;
        font-weight: bold;
        border: 1px solid #4c4d54; 
    }
    QHeaderView {
        background-color: transparent;
    }
    QTableView::item {
        border: 1px solid #4c4d54; 
    }
    QTableView::item:selected {
        color: #f0f0f0;
        text-shadow: 0 0 1px #7f60ff, 
                     0 0 2px #7f60ff,
                     -1px 0 1px #7f60ff,
                     0 -1px 1px #7f60ff,
                     1px 0 1px #7f60ff,
                     0 1px 1px #7f60ff;
    }
    QTableView::item:hover {
        background-color: #6c757d;
    }
    QTableCornerButton::section {
        background-color: #343434;
        border: 1px solid #4c4d54;  
    } )"
	);

	// 数据
	auto list = ExamReportManager::GetInstance()->getExamReportList();
	m_model->setExamList(list);

	// 代理模型设置支持排序/过滤
	m_proxy->setSourceModel(m_model);
	m_proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
	// 设置默认显示当天记录
	QDate today = QDate::currentDate();
	m_proxy->setFilterParams("", "", "", today, today);

	m_view->setModel(m_proxy);
	m_view->setSortingEnabled(true);

	// 选中行整行高亮
	m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_view->setSelectionMode(QAbstractItemView::SingleSelection);
	m_view->verticalHeader()->setVisible(false);
	m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);

	// 启用菜单
	m_view->setContextMenuPolicy(Qt::CustomContextMenu);

	// 列宽
	const int widths[] = { 40, 165, 175, 100, 50, 100, 100, 130, 230 };
	for (int c = 0; c < COLUMN_COUNT; ++c) 
	{
		m_view->setColumnWidth(c, widths[c]);
	}

	// 信号连接
	auto selModel = m_view->selectionModel();
	connect(selModel, &QItemSelectionModel::currentChanged,
		this, &PatientTable::onSelectionChanged);
	connect(m_view, &QTableView::doubleClicked,
		this, &PatientTable::onDoubleClicked);
	connect(selModel, &QItemSelectionModel::selectionChanged,
		this, [this]() {
			bool hasSelection = this->hasSelection();
			emit selectionStateChanged(hasSelection);
		});

	connect(m_view, &QTableView::customContextMenuRequested,
		this, &PatientTable::showContextMenu);

	m_view->sortByColumn(0, Qt::AscendingOrder);

	// 默认选首行
	if (m_model->rowCount()) 
	{
		QModelIndex idx = m_proxy->index(0, 0);
		m_view->setCurrentIndex(idx);
	}

	// 初始化列显示状态并恢复设置
	m_columnVisibility.resize(COLUMN_COUNT);
	m_columnVisibility.fill(true);

	// 恢复上次保存的列显示状态
	restoreColumnVisibility();
}

void PatientTable::refreshData(int selectExamId)
{
	// 刷新数据
	auto list = ExamReportManager::GetInstance()->getExamReportList();
	m_model->setExamList(list);

	// 保存当前选中的 exam_id
	int currentExamId = selectExamId > 0 ? selectExamId : CurContext::GetInstance()->curExamReportID();

	// 恢复选择并同步 CurContext
	if (currentExamId > 0) 
	{
		selectByExamId(currentExamId);
	}
	else if (m_model->rowCount() > 0) 
	{
		// 如果之前没有选择或找不到，默认选择第一行
		QModelIndex firstIndex = m_proxy->index(0, 0);
		m_view->setCurrentIndex(firstIndex);
		onSelectionChanged(firstIndex, QModelIndex());
	}
}

void PatientTable::selectByExamId(int examId) {
	if (examId <= 0 || !m_model || !m_proxy) 
	{
		qDebug() << "Invalid examId or null models";
		return;
	}
	for (int row = 0; row < m_model->rowCount(); ++row) 
	{
		if (m_model->examAt(row).exam_id == examId) 
		{
			QModelIndex sourceIndex = m_model->index(row, 0);
			QModelIndex proxyIndex = m_proxy->mapFromSource(sourceIndex);
			if (proxyIndex.isValid()) 
			{
				m_view->setCurrentIndex(proxyIndex);
				// 同步当前选项
				onSelectionChanged(proxyIndex, QModelIndex());
				return;
			}
		}
	}
}

void PatientTable::applyFilter(const QString& name, const QString& id, const QString& idCard, const QDate& start, const QDate& end)
{
	m_proxy->setFilterParams(name, id, idCard, start, end);

	// 搜索后默认选中第一行（不重新加载数据，只根据过滤结果选中）
	if (m_proxy->rowCount() > 0)
	{
		QModelIndex firstIndex = m_proxy->index(0, 0);
		m_view->setCurrentIndex(firstIndex);
		onSelectionChanged(firstIndex, QModelIndex());
	}
	else
	{
		if (m_view && m_view->selectionModel())
			m_view->selectionModel()->clearSelection();
		emit selectionStateChanged(false);
	}
}

void PatientTable::applyAdvancedFilter(const QString& patientId,
	const QString& identityId,
	const QString& patientName,
	int gender,
	const QDate& birthday,
	int doctorId,
	const QDate& startDate,
	const QDate& endDate)
{
	m_proxy->setAdvancedFilterParams(patientId, identityId, patientName,
		gender, birthday,
		doctorId, startDate, endDate);

	// 高级查询后默认选中第一行（不重新加载数据，只根据过滤结果选中）
	if (m_proxy->rowCount() > 0)
	{
		QModelIndex firstIndex = m_proxy->index(0, 0);
		m_view->setCurrentIndex(firstIndex);
		onSelectionChanged(firstIndex, QModelIndex());
	}
	else
	{
		if (m_view && m_view->selectionModel())
			m_view->selectionModel()->clearSelection();
		emit selectionStateChanged(false);
	}
}

void PatientTable::setColumnVisible(int column, bool visible)
{
	if (column >= 0 && column < m_columnVisibility.size()) 
	{
		m_columnVisibility[column] = visible;
		m_view->setColumnHidden(column, !visible);
	}
}

void PatientTable::setColumnsVisibility(const QVector<bool>& visibility)
{
	for (int i = 0; i < qMin(visibility.size(), m_columnVisibility.size()); ++i) 
	{
		setColumnVisible(i, visibility[i]);
	}

	// 保存设置
	QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
	settings.beginGroup("FilterDialog");
	for (int i = 0; i < m_columnVisibility.size(); ++i) {
		QString key = QString("column_%1_visible").arg(i);
		settings.setValue(key, m_columnVisibility[i]);
	}
	settings.endGroup();
	settings.sync(); // 确保立即写入文件
}

QVector<bool> PatientTable::getColumnsVisibility() const
{
	return m_columnVisibility;
}

void PatientTable::restoreColumnVisibility()
{
	QSettings settings("../conf/ui_config.ini", QSettings::IniFormat);
	settings.beginGroup("FilterDialog");

	for (int i = 0; i < m_columnVisibility.size(); ++i) {
		QString key = QString("column_%1_visible").arg(i);
		bool visible = settings.value(key, true).toBool();
		setColumnVisible(i, visible);
	}

	settings.endGroup();
}


void PatientTable::showContextMenu(const QPoint& pos)
{
	// 检查是否有选中行
	QModelIndex index = m_view->indexAt(pos);
	if (!index.isValid()) {
		return;
	}

	// 确保行被选中
	m_view->selectRow(index.row());

	QMenu menu;
	menu.setWindowFlags(menu.windowFlags() | Qt::FramelessWindowHint);
	menu.setAttribute(Qt::WA_TranslucentBackground);
	menu.setStyleSheet(R"(
        QMenu {
            background-color: #3f3f3f;
            color: #f0f0f0;
            border: 1px solid #2d99a1;
            border-radius: 8px;
            padding: 4px;
            font-size: 14px;
            min-width: 100px;
        }
        QMenu::item {
            background-color: transparent;
            color: #f0f0f0;
            padding: 6px 24px 6px 20px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #2d99a1;
            color: #fff;
        }
        QMenu::item:pressed {
            background-color: #134447;
        }
        QMenu::separator {
            height: 1px;
            background: #4c4d54;
            margin: 4px 8px 4px 8px;
        }
    )");

	// 删除
	QAction* deleteAction = menu.addAction("删除记录");

	QPoint globalPos = m_view->mapToGlobal(pos);
	globalPos += QPoint(5, 30);

	QAction* selectedAction = menu.exec(globalPos);
	if (selectedAction == deleteAction) {
		deleteSelectedRecord();
	}
}

void PatientTable::deleteSelectedRecord()
{
	// 获取当前选中的索引
	QModelIndex currentIndex = m_view->currentIndex();
	if (!currentIndex.isValid()) {
		return;
	}

	// 将代理模型索引映射到源模型索引
	QModelIndex sourceIndex = m_proxy->mapToSource(currentIndex);
	if (!sourceIndex.isValid()) {
		return;
	}

	// 获取要删除的检查报告
	const QList<ExamReport>& examList = m_model->getExamList();
	if (sourceIndex.row() >= examList.size()) {
		return;
	}

	const ExamReport& examReport = examList.at(sourceIndex.row());

	// 创建删除对话框
	BaseDialog* confirmDialog = new BaseDialog(this, BaseDialog::Warning);
	confirmDialog->setDialogTitle("确认删除");
	//confirmDialog->setBackgroundColor(QColor("#ffffff"));

	confirmDialog->setStyleSheet(confirmDialog->styleSheet() +
		R"(
        QFrame#titleFrame {
                 background-color: #ffffff;
                 border-bottom: 2px solid #f0f0f0;
             }
        QFrame#buttonFrame {
                 background-color: #ffffff;
                 border-top: 2px solid #f0f0f0;
             }

		)"
	);

	// 创建内容标签
	QLabel* contentLabel = new QLabel(
		QString("确定要删除患者 %1 (ID: %2) 的检查记录吗？\n此操作将同时删除所有相关的过程数据文件。\n此操作不可撤销。")
		.arg(examReport.patient_name)
		.arg(examReport.patient_id)
	);
	contentLabel->setAlignment(Qt::AlignLeft);
	contentLabel->setWordWrap(true);
	contentLabel->setStyleSheet(
		"QLabel {"
		"    color: #000000;"
		"    font-size: 14px;"
		"    padding: 10px;"
		"}"
	);

	confirmDialog->setContentWidget(contentLabel);

	// 添加按钮
	confirmDialog->addButton("确定", 0);  // 0 表示确定按钮
	confirmDialog->addButton("取消", 2);  // 2 表示取消按钮
	confirmDialog->setDefaultButton(2);   // 默认选中取消按钮

	// 设置对话框大小和位置
	confirmDialog->setDialogSize(QSize(400, 220));
	confirmDialog->setResizable(false);

	// 计算居中位置
	QPoint centerPos = this->mapToGlobal(this->rect().center()) - confirmDialog->rect().center();
	confirmDialog->setDialogPosition(centerPos);

	// 连接按钮点击信号
	connect(confirmDialog, &BaseDialog::buttonClicked, this, [=](int role) {
		if (role == 0) {  // 确定按钮
			// 获取该exam_id对应的所有ExamRecord
			ExamRecordManager* recordManager = ExamRecordManager::GetInstance();
			QList<ExamRecord> records = recordManager->getRecordsByExamId(examReport.exam_id);
			
			// 收集需要删除的文件夹路径
			QSet<QString> foldersToDelete;
			for (const auto& record : records) {
				if (!record.original_file_path.isEmpty()) {
					// original_file_path 的格式：D:/oct_testData/202505/419/001
					// 需要删除的是父目录，即：D:/oct_testData/202505/419
					QFileInfo fileInfo(record.original_file_path);
					QString parentFolder = fileInfo.absolutePath();
					
					// 检查父目录是否存在
					if (QDir(parentFolder).exists()) {
						foldersToDelete.insert(parentFolder);
						qDebug() << "将删除文件夹:" << parentFolder;
					}
				}
			}
			
			// 执行删除数据库记录操作
			ExamReportManager* manager = ExamReportManager::GetInstance();
			if (manager->deleteReport(examReport.exam_id)) {
				// 数据库删除成功后，删除文件系统中的数据文件夹
				int successCount = 0;
				int failCount = 0;
				QStringList failedPaths;
				
				for (const QString& folderPath : foldersToDelete) {
					QDir dir(folderPath);
					if (dir.removeRecursively()) {
						successCount++;
						qDebug() << "成功删除文件夹:" << folderPath;
					} else {
						failCount++;
						failedPaths.append(folderPath);
						qWarning() << "删除文件夹失败:" << folderPath;
					}
				}
				
				// 刷新数据
				refreshData();
				
				// 发射删除信号
				emit examRecordDeleted(examReport.exam_id);
				
				// 如果有文件夹删除失败，显示警告
				if (failCount > 0) {
					QString warningMsg = QString("检查记录已删除，但有 %1 个数据文件夹删除失败：\n%2")
						.arg(failCount)
						.arg(failedPaths.join("\n"));
					showErrorMessage(warningMsg);
				}
			}
			else {
				// 删除失败，显示错误消息
				showErrorMessage("删除检查记录时发生错误，请重试。");
			}
		}
		confirmDialog->accept();
		});

	// 显示对话框
	confirmDialog->exec();
	confirmDialog->deleteLater();
}

void PatientTable::showErrorMessage(const QString& message)
{
	BaseDialog* errorDialog = new BaseDialog(this, BaseDialog::Error);
	errorDialog->setDialogTitle("操作失败");
	errorDialog->setStyleSheet(errorDialog->styleSheet() +
		R"(
        QFrame#titleFrame {
                 background-color: #ffffff;
                 border-bottom: 2px solid #f0f0f0;
             }
        QFrame#buttonFrame {
                 background-color: #ffffff;
                 border-top: 2px solid #f0f0f0;
             }

		)"
	);

	QLabel* contentLabel = new QLabel(message);
	contentLabel->setAlignment(Qt::AlignLeft);
	contentLabel->setWordWrap(true);
	contentLabel->setStyleSheet(
		"QLabel {"
		"    color: #000000;"
		"    font-size: 14px;"
		"    padding: 10px;"
		"}"
	);

	errorDialog->setContentWidget(contentLabel);
	errorDialog->addButton("确定", 0);
	errorDialog->setDefaultButton(0);
	errorDialog->setDialogSize(QSize(350, 150));
	errorDialog->setResizable(false);

	// 居中
	QPoint centerPos = this->mapToGlobal(this->rect().center()) - errorDialog->rect().center();
	errorDialog->setDialogPosition(centerPos);

	connect(errorDialog, &BaseDialog::buttonClicked, errorDialog, &BaseDialog::accept);

	errorDialog->exec();
	errorDialog->deleteLater();
}

void PatientTable::onSelectionChanged(const QModelIndex& cur, const QModelIndex&) 
{
	emit selectionStateChanged(cur.isValid());
	if (!cur.isValid()) return;
	int row = m_proxy->mapToSource(cur).row();
	const auto er = m_model->examAt(row);
	CurContext::GetInstance()->setCurExamReport(er);
	CfgPara::GetInstance()->setFollow(false);
	emit examIdSelected(er.exam_id);
}

void PatientTable::onDoubleClicked(const QModelIndex& idx) 
{
	// 检查是否为左键双击，右键双击不响应
	if (QApplication::mouseButtons() != Qt::LeftButton) {
		return;
	}
	int row = m_proxy->mapToSource(idx).row();
	const auto er = m_model->examAt(row);
	CurContext::GetInstance()->setCurExamReport(er);
	CfgPara::GetInstance()->m_curPatientName = er.patient_name.toStdString();
	CfgPara::GetInstance()->setFollow(false);
	emit examItemDoubleClicked(er.exam_id);
}

bool PatientTable::hasSelection()
{
	if (!m_view || !m_view->selectionModel()) 
	{
		return false;
	}

	// 检查是否有选中项且当前索引有效
	return m_view->selectionModel()->hasSelection() &&
		m_view->selectionModel()->currentIndex().isValid();
}