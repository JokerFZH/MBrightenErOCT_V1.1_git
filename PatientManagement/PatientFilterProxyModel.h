#pragma once
#include "patientmanager_global.h" 

#include <QSortFilterProxyModel>
#include <QDate>

class PATIENTMANAGER_EXPORT PatientFilterProxyModel : public QSortFilterProxyModel 
{
	Q_OBJECT
public:
	explicit PatientFilterProxyModel(QObject* parent = nullptr)
		: QSortFilterProxyModel(parent)
		, m_gender(-1)
		, m_doctorId(-1) 
	{
	}

	void clearAllFilters() 
	{
		m_name.clear();
		m_id.clear();
		m_idCard.clear();
		m_start = QDate();
		m_end = QDate();
		m_birthday = QDate();
		m_gender = -1;
		m_doctorId = -1;
		invalidateFilter();
	}

	void setFilterParams(const QString& name,
		const QString& id,
		const QString& idCard,
		const QDate& start,
		const QDate& end) 
	{
		// 先清除高级筛选参数
		m_gender = -1;
		m_doctorId = -1;
		m_birthday = QDate();

		m_name = name;
		m_id = id;
		m_idCard = idCard;
		m_start = start;
		m_end = end;
		invalidateFilter();
	}


	void setAdvancedFilterParams(const QString& patientId,
		const QString& identityId,
		const QString& patientName,
		int gender,
		const QDate& birthday,
		int doctorId,
		const QDate& startDate,
		const QDate& endDate) 
	{
		m_id = patientId;
		m_idCard = identityId;
		m_name = patientName;
		m_gender = gender;
		m_birthday = birthday;
		m_doctorId = doctorId;
		m_start = startDate;
		m_end = endDate;
		invalidateFilter();
	}
protected:
	bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override 
	{
		auto m = sourceModel();

		QString id = m->index(sourceRow, 1, sourceParent).data().toString();
		QString idCard = m->index(sourceRow, 2, sourceParent).data().toString();
		QString name = m->index(sourceRow, 3, sourceParent).data().toString();
		QString genderStr = m->index(sourceRow, 4, sourceParent).data().toString();
		QDate birth = QDate::fromString(m->index(sourceRow, 5, sourceParent).data().toString(), "yyyy-MM-dd");
		int doctorId = m->index(sourceRow, 6, sourceParent).data(Qt::UserRole).toInt();
		QDate date = QDate::fromString(m->index(sourceRow, 7, sourceParent).data().toString(), "yyyy-MM-dd");

		if (!m_name.isEmpty() && !name.contains(m_name, Qt::CaseInsensitive))
			return false;

		if (!m_id.isEmpty() && !id.contains(m_id, Qt::CaseInsensitive))
			return false;

		if (!m_idCard.isEmpty() && !idCard.contains(m_idCard, Qt::CaseInsensitive))
			return false;

		int gender = m->index(sourceRow, 4, sourceParent).data(Qt::UserRole).toInt();
		if (m_gender != -1 && gender != m_gender)
			return false;

		if (m_doctorId != -1 && doctorId != m_doctorId)
			return false;

		if (m_birthday.isValid() && birth.isValid() && birth < m_birthday)
			return false;

		if (m_start.isValid() && m_end.isValid() && date.isValid()) 
		{
			if (date < m_start || date > m_end)
				return false;
		}

		return true;
	}
	QVariant data(const QModelIndex& index, int role) const
	{
		if (role == Qt::DisplayRole && index.column() == 0) {
			// 始终是视图排序/过滤之后的“当前显示行”+1
			return index.row() + 1;
		}
		return QSortFilterProxyModel::data(index, role);
	}
private:
	QString m_name, m_id, m_idCard;
	QDate m_start, m_end, m_birthday;
	int m_gender,  m_doctorId;
};