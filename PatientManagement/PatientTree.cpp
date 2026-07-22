#include "PatientTree.h"
#include <QTime>  
#include <QRandomGenerator>  
#include "NumberSortItem.h"
#include "QMenu"
#include "ui_PatientTree.h" 
#include <QHeaderView> 
#include <QAbstractItemView> 
#include <QAbstractScrollArea> 
#include <QScrollBar> 
#include "../DBControl/CurContext.h"
#include "../DBControl/ExamRecordManager.h"
#include "../DBControl/ExamItemManager.h"
#include "../Common/Pubh/CfgPara.h"
#include "../DBControl/InstrumentDynamicInfoManager.h"
#include "../CustomQtWidgets/BaseDialog.h" 
#include "../CustomQtWidgets/LabelSelectorDialog.h"
PatientTree::PatientTree(QWidget* parent)
	: QWidget(parent)
	, ui(new Ui::PatientTree)
{
	ui->setupUi(this);
	// 设置列数和表头文字
	// 暂时隐藏：评星/评分列（第4列）
	ui->treeWidget->setColumnCount(7);
	ui->treeWidget->setHeaderLabels(QStringList() << QStringLiteral("序号")
		<< QStringLiteral("眼别")
		<< QStringLiteral("扫描方式")
		<< QStringLiteral("参数(mm)")
		<< QStringLiteral("评星")
		<< QStringLiteral("检查时间")
		<< QStringLiteral("备注"));
	ui->treeWidget->setColumnHidden(4, true);

	ui->treeWidget->setSortingEnabled(true);
	ui->treeWidget->setColumnWidth(0, 50);
	ui->treeWidget->setColumnWidth(1, 50);
	ui->treeWidget->setColumnWidth(2, 100);
	ui->treeWidget->setColumnWidth(3, 100);
	// 第4列（评星）暂时隐藏，不需要设置宽度
	// ui->treeWidget->setColumnWidth(4, 100);
	ui->treeWidget->setColumnWidth(5, 130);
	ui->treeWidget->setColumnWidth(6, 200);
	ui->treeWidget->header()->setStretchLastSection(false);
	ui->treeWidget->header()->setSectionResizeMode(QHeaderView::Fixed);
	ui->treeWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
	ui->treeWidget->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
	ui->treeWidget->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
	// 预留底部空间，确保水平滚动条不会被样式挤压
	ui->treeWidget->setIconSize(QSize(64, 64));

	ui->treeWidget->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui->treeWidget, &QTreeWidget::customContextMenuRequested,
		this, &PatientTree::onTreeWidgetContextMenu);

	connect(ui->treeWidget, &QTreeWidget::itemDoubleClicked,
		this, &PatientTree::onItemDoubleClicked);

	connect(ui->treeWidget, &QTreeWidget::currentItemChanged,
		this, &PatientTree::onTreeWidgetCurrentItemChanged);

	// 连接备注编辑相关信号
	connect(ui->treeWidget, &QTreeWidget::itemChanged,
		this, &PatientTree::onCommentItemChanged);
}

PatientTree::~PatientTree()
{
	delete ui;
}

void PatientTree::showExamRecords(int exam_id)
{
	m_currentExamId = exam_id;  //保存当前的 exam_id
	ui->treeWidget->clear();
	QList<ExamRecord> records = ExamRecordManager::GetInstance()->getRecordsByExamId(exam_id);
	m_lastRecords = records;
	// 用于模拟参数(mm)和评星2列  
	static const QStringList paramExamples = {
		"24×20mm", "6×6mm", "20mm", "26mm", "10×10mm"
	};

	for (int i = 0; i < records.size(); ++i) {
		const ExamRecord& rec = records[i];
		QTreeWidgetItem* it = new NumberSortItem(ui->treeWidget);

		// 序号  
		it->setText(0, QString::number(rec.record_index));
		it->setData(0, Qt::UserRole, rec.record_index);
		// 眼别  
		QString eyeStr = "未知";
		if (rec.eye_type == 0) eyeStr = "左眼";
		else if (rec.eye_type == 1) eyeStr = "右眼";
		it->setText(1, eyeStr);
		// 扫描方式  
		it->setText(2, ExamItemManager::GetInstance()->getNameById(rec.mode_id));
		// 参数(mm) 真实数据
		double length_a = ExamItemManager::GetInstance()->getLengthAById(rec.mode_id);
		double width_b = ExamItemManager::GetInstance()->getWidthBById(rec.mode_id);
		QString param;
		/*if (rec.mode_id == 3) {
			// 辐射扫描，长×Rmm
			param = QString("%1×R").arg(length_a, 0, 'f', 0);
		}
		else */if (width_b > 0.0) {
			// 长×宽
			param = QString("%1×%2mm").arg(length_a, 0, 'f', 0).arg(width_b, 0, 'f', 0);
		}
		else {
			// 只有长
			param = QString("%1mm").arg(length_a, 0, 'f', 0);
		}
		it->setText(3, param);
		// 评星/星星列（第4列）暂时隐藏：不再填充内容/图标
		// int starScore = QRandomGenerator::global()->bounded(1, 11);
		// it->setText(4, QString::number(starScore));
		// it->setIcon(4, QIcon(QString(":/icons/resource/star_%1.png").arg(starScore)));
		// 检查时间  
		it->setText(5, rec.exam_time.toString("yyyy-MM-dd HH:mm:ss"));
		// 备注  
		it->setText(6, rec.comment);
		// 设置备注列可编辑
		it->setFlags(it->flags() | Qt::ItemIsEditable);
		// 存储记录ID到备注列，方便后续获取
		it->setData(6, Qt::UserRole, rec.record_id);
// 		QString timeDisplay;
// 		if (rec.exam_time.date() == QDate::currentDate()) {
// 			// 如果是今天，只显示时间
// 			timeDisplay = rec.exam_time.toString("HH:mm:ss");
// 		}
// 		else {
// 			// 如果不是今天，显示完整日期时间
// 			timeDisplay = rec.exam_time.toString("yyyy-MM-dd HH:mm:ss");
// 		}
	}
	ui->treeWidget->setSortingEnabled(true);
	ui->treeWidget->sortByColumn(0, Qt::AscendingOrder);

	// 确保水平滚动条始终显示
	ui->treeWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
	if (ui->treeWidget->horizontalScrollBar()) {
		ui->treeWidget->horizontalScrollBar()->setVisible(true);
	}
}


void PatientTree::onItemDoubleClicked(QTreeWidgetItem* item, int column)
{
	if (!item) return;
	
	// 如果双击的是备注列（第6列），则进入编辑模式，不触发查看结果
	if (column == 6) {
		int row = ui->treeWidget->indexOfTopLevelItem(item);
		if (row < 0 || row >= m_lastRecords.size()) {
			return;
		}

		// 懒加载对话框
		if (!m_labelDialog) {
			m_labelDialog = new LabelSelectorDialog(this);
		}

		// 设置当前选中的标签
		QString currentComment = item->text(6);
		m_labelDialog->loadLabelsFromFile();
		m_labelDialog->setSelectedLabels(currentComment);

		// 显示对话框，等待用户确认
		if (m_labelDialog->exec() == QDialog::Accepted) {
			QString newComment = m_labelDialog->getSelectedLabels();

			// 只有内容变化时才更新
			if (newComment != currentComment) {
				item->setText(6, newComment);
			}
		}

		return;
	}


	int row = ui->treeWidget->indexOfTopLevelItem(item);
	if (row >= 0 && row < m_lastRecords.size()) {
		CurContext::GetInstance()->setCurExamRecord(m_lastRecords[row]);
		CfgPara::GetInstance()->setFollow(false);
		emit requestShowResultWidget();
		emit examRecordActivated(m_lastRecords[row]);
	}
}

void PatientTree::onTreeWidgetContextMenu(const QPoint& pos)
{
	QTreeWidgetItem* item = ui->treeWidget->itemAt(pos);
	if (!item) return;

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
	QAction* followUpAction = menu.addAction(tr("随访分析"));
	QAction* De_current_record = menu.addAction(tr("删除当前记录"));
	QAction* selectedAction = menu.exec(ui->treeWidget->viewport()->mapToGlobal(pos));
	if (selectedAction == followUpAction) {
		int row = ui->treeWidget->indexOfTopLevelItem(item);
		if (row >= 0 && row < m_lastRecords.size()) {
			// 设置当前检查记录
			CurContext::GetInstance()->setCurExamRecord(m_lastRecords[row]);

			// 设置当前检查项目
			const ExamRecord& record = m_lastRecords[row];
			const ExamItem* examItem = ExamItemManager::GetInstance()->getExamItemById(record.mode_id);
			if (examItem) {
				CurContext::GetInstance()->setCurExamItem(*examItem);
			}

			// 设置随访相关的动态信息
			auto dynamicInfoList = InstrumentDynamicInfoManager::GetInstance()->getByRecordId(record.record_id);
			if (!dynamicInfoList.isEmpty()) {
				CurContext::GetInstance()->setCurInstrumentDynamicInfo(dynamicInfoList.first());
				qDebug() << "Follow mode: Set dynamic info for record" << record.record_id;
			}
			else {
				qWarning() << "Follow mode: No dynamic info found for record" << record.record_id;
			}

			// 设置随访标志
			CfgPara::GetInstance()->setFollow(true);

			// 随访信号，传递记录信息
			emit followUpAnalysisRequested(row, record);
		}
	}
	else if (selectedAction == De_current_record) {
		// 处理删除当前记录
		int row = ui->treeWidget->indexOfTopLevelItem(item);
		if (row >= 0 && row < m_lastRecords.size()) {
			const ExamRecord& record = m_lastRecords[row];
			int recordId = record.record_id;

			// 创建删除确认对话框
			BaseDialog* confirmDialog = new BaseDialog(this, BaseDialog::Warning);
			confirmDialog->setDialogTitle("确认删除");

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

			QString recordInfo = QString("记录ID: %1").arg(recordId);

			// 创建内容标签
			QLabel* contentLabel = new QLabel(
				QString("确定要删除此检查记录吗？\n此操作将同时删除所有相关的过程数据文件!!!\n此操作不可撤销!!!")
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

			confirmDialog->addButton("确定", 0);  
			confirmDialog->addButton("取消", 2); 
			confirmDialog->setDefaultButton(2);  

			confirmDialog->setDialogSize(QSize(400, 220));
			confirmDialog->setResizable(false);

			// 居中
			QPoint centerPos = this->mapToGlobal(this->rect().center()) - confirmDialog->rect().center();
			confirmDialog->setDialogPosition(centerPos);

			// 连接按钮点击信号
			connect(confirmDialog, &BaseDialog::buttonClicked, this, [=](int role) {
				if (role == 0) {  
					// 调用删除接口，同时删除数据库和内存中的记录
					ExamRecordManager* recordManager = ExamRecordManager::GetInstance();
					if (recordManager->deleteRecord(recordId)) {
						// 删除成功，重新加载列表以刷新UI
						if (m_currentExamId >= 0) {
							showExamRecords(m_currentExamId);
						}
						qDebug() << "Record deleted successfully，record_id:" << recordId;
					}
					else {
						qWarning() << "Failed to delete record，record_id:" << recordId;
					}
				}
				confirmDialog->accept();
				});

			// 显示对话框
			confirmDialog->exec();
			confirmDialog->deleteLater();
		}
	}
}

void PatientTree::onTreeWidgetCurrentItemChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous)
{
	if (!current) return;
	int row = ui->treeWidget->indexOfTopLevelItem(current);
	if (row >= 0 && row < m_lastRecords.size()) {
		CurContext::GetInstance()->setCurExamRecord(m_lastRecords[row]);
	}
}

void PatientTree::onCommentItemChanged(QTreeWidgetItem* item, int column)
{
	// 只处理备注列（第6列）的修改
	if (column != 6 || !item) return;

	// 获取记录ID
	int recordId = item->data(6, Qt::UserRole).toInt();
	if (recordId <= 0) return;

	// 获取新的备注内容
	QString newComment = item->text(6);

	// 更新数据库
	ExamRecordManager* manager = ExamRecordManager::GetInstance();
	if (manager->updateComment(recordId, newComment)) {
		qDebug() << "Comment updated successfully for record:" << recordId << "Comment:" << newComment;
	}
	else {
		qWarning() << "Failed to update comment for record:" << recordId;
	}
}

void PatientTree::onCommentEditingFinished()
{
	// 这个槽函数可以用于处理编辑完成后的逻辑
	// 目前在 onCommentItemChanged 中已经处理了数据库保存
}