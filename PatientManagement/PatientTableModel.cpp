#include "PatientTableModel.h"
#include "../Common/Pubh/CfgPara.h"
#include "../DBControl/CurContext.h"
#include "../DBControl/DoctorManager.h"
#include "../DBControl/DiseaseTypeManager.h"
#include <QBrush>

PatientTableModel::PatientTableModel(QObject* p)
	: QAbstractTableModel(p) {
}

void PatientTableModel::setExamList(const QList<ExamReport>& list) 
{
	beginResetModel();
	m_list = list;
	endResetModel();
}

int PatientTableModel::rowCount(const QModelIndex&) const 
{
	return m_list.size();
}

QVariant PatientTableModel::data(const QModelIndex& idx, int role) const
{
	if (!idx.isValid()) return {};

	const auto& er = m_list.at(idx.row());

	// 返回原始数据用于过滤
	if (role == Qt::UserRole) 
	{
		switch (idx.column()) 
		{
		case 4: return er.gender;           // 性别原始值
		case 6: return er.request_doctor_id; // 医生ID
		default: return {};
		}
	}
	if (role == Qt::DisplayRole) 
	{
		switch (idx.column()) 
		{
		case 0: return idx.row() + 1;
		case 1: return er.patient_id;
		case 2: return er.identity_card;
		case 3: return er.patient_name;
		case 4: return er.gender == 0 ? "男" : "女";
		case 5: return er.birth.toString("yyyy-MM-dd");
		case 6: {
			auto doc = DoctorManager::GetInstance()->getDoctorById(er.request_doctor_id);
			return doc ? doc->name : "";
		}
		case 7: return er.date.toString("yyyy-MM-dd");
		case 8: return er.comment;
		}
	}

	return {};
}

QVariant PatientTableModel::headerData(int section, Qt::Orientation ori, int role) const 
{
	if (ori == Qt::Horizontal && role == Qt::DisplayRole) 
	{
		static QStringList headers = 
		{
			"序号","患者ID","证件ID","患者姓名","性别","出生日期",
			"申请医生","检查日期","备注"
		};
		return headers.at(section);
	}
	return QAbstractTableModel::headerData(section, ori, role);
}