#pragma once
#ifndef PATIENTTABLEMODEL_H  
#define PATIENTTABLEMODEL_H  
#include <QAbstractTableModel>
#include "patientmanager_global.h" 
#include "../DBControl/CurContext.h"

class PATIENTMANAGER_EXPORT PatientTableModel : public QAbstractTableModel {
	Q_OBJECT
public:
	explicit PatientTableModel(QObject* parent = nullptr);
	void setExamList(const QList<ExamReport>& list);

	int rowCount(const QModelIndex & = {}) const override;
	int columnCount(const QModelIndex & = {}) const override { return 9; }
	QVariant data(const QModelIndex& idx, int role = Qt::DisplayRole) const override;
	QVariant headerData(int section, Qt::Orientation ori, int role) const override;

	ExamReport examAt(int row) const { return m_list.at(row); }
	const QList<ExamReport>& getExamList() const { return m_list; }
private:
	QList<ExamReport> m_list;
};

#endif // PATIENTTABLEMODEL_H  