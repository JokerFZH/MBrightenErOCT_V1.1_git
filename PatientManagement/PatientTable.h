#pragma once
#ifndef PATIENTABLE_H  
#define PATIENTABLE_H  
#include "patientmanager_global.h" 
#include "PatientTableModel.h"
#include "PatientFilterProxyModel.h"

#include <QWidget>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QMenu> 
class PATIENTMANAGER_EXPORT PatientTable :
    public QWidget
{
	Q_OBJECT
public:
	explicit PatientTable(QWidget* parent = nullptr);
	~PatientTable();
	public:
	int rowCount() const;
	void emitCurrentSelectedExamId();
	bool hasSelection();
	QItemSelectionModel* getSelectionModel() const { return m_view->selectionModel(); }

public slots:
	void refreshData(int selectExamId = 0);
	void applyFilter(const QString& name, const QString& id, const QString& idCard, const QDate& start, const QDate& end); // 快速查找
	void applyAdvancedFilter(const QString& patientId, const QString& identityId, const QString& patientName, int gender, 
		const QDate& birthday, int doctorId, const QDate& startDate, const QDate& endDate); // 高级查找
	// 列显示控制
	void setColumnVisible(int column, bool visible);
	void setColumnsVisibility(const QVector<bool>& visibility);
	QVector<bool> getColumnsVisibility() const;

signals:
	void examIdSelected(int);
	void examItemDoubleClicked(int);
	void selectionStateChanged(bool hasSelection);
	void examRecordDeleted(int examId);
private:
	QTableView* m_view;
	PatientTableModel* m_model;
	PatientFilterProxyModel* m_proxy;
	QVector<bool> m_columnVisibility; // 记录列的显示状态

	static constexpr int COLUMN_COUNT = 9;

private:
	void initUi();
	void selectByExamId(int examId);
	void restoreColumnVisibility(); // 恢复列显示状态
	void showContextMenu(const QPoint& pos);  // 右键菜单
	void deleteSelectedRecord();              // 删除记录
	void showErrorMessage(const QString& message);
private slots:
	void onSelectionChanged(const QModelIndex&, const QModelIndex&);
	void onDoubleClicked(const QModelIndex&);
};

#endif // PATIENTABLE_H  