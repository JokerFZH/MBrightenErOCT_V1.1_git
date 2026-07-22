#pragma once
#ifndef PATIENTTREE_H  
#define PATIENTTREE_H  
#include "patientmanager_global.h"  
#include "../DBControl/CurContext.h"
#include <QWidget>
#include <QTreeWidgetItem>

class LabelSelectorDialog;
QT_BEGIN_NAMESPACE
namespace Ui
{
	class PatientTree;
}
QT_END_NAMESPACE

class PATIENTMANAGER_EXPORT PatientTree : public QWidget
{
	Q_OBJECT

public:
	explicit PatientTree(QWidget* parent = nullptr);
	~PatientTree();

private:
	Ui::PatientTree* ui;

private:
	QList<ExamRecord> m_lastRecords;
	int m_currentExamId = -1;  // 保存当前的 exam_id

public slots:
	void showExamRecords(int exam_id);
	void onItemDoubleClicked(QTreeWidgetItem* item, int column);
signals:
	void examRecordActivated(const ExamRecord& rec);
	void requestShowResultWidget();
	void followUpAnalysisRequested(int recordIndex, const ExamRecord& record);

private slots:
	void onTreeWidgetContextMenu(const QPoint& pos);
	void onTreeWidgetCurrentItemChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous);
	void onCommentEditingFinished();
	void onCommentItemChanged(QTreeWidgetItem* item, int column);

private:
	QTreeWidgetItem* m_editingCommentItem = nullptr;  // 当前编辑的备注项
	int m_editingRecordId = -1;  // 当前编辑的记录ID
	LabelSelectorDialog* m_labelDialog = nullptr;  // 标签选择对话框

};

#endif // PATIENTTREE_H  