#pragma once
#include "patientmanager_global.h" 
#include <QTreeWidgetItem>
#include <QTreeWidget>

class PATIENTMANAGER_EXPORT NumberSortItem : public QTreeWidgetItem
{
public:
	using QTreeWidgetItem::QTreeWidgetItem;

	bool operator<(const QTreeWidgetItem& other) const override
	{
		int column = treeWidget()->sortColumn();
		// 只对0列按数字排序
		if (column == 0)
		{
			return text(0).toInt() < other.text(0).toInt();
		}
		return QTreeWidgetItem::operator<(other);
	}
};