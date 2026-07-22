#include "DiseaseTypeManager.h"
#include "DiseaseTypeDBCtrl.h"

DiseaseTypeManager* DiseaseTypeManager::GetInstance()
{
	static DiseaseTypeManager instance;
	return &instance;
}

DiseaseTypeManager::DiseaseTypeManager() 
{
	reloadFromDB();
}

const QList<DiseaseType>& DiseaseTypeManager::getDiseaseTypeList() const
{
	return m_typeList;
}

bool DiseaseTypeManager::addType(const DiseaseType& d)
{
	DiseaseTypeDBCtrl dbCtrl;
	if (dbCtrl.addType(d)) {
		m_typeList.append(d);
		return true;
	}
	return false;
}

bool DiseaseTypeManager::updateType(const DiseaseType& d)
{
	DiseaseTypeDBCtrl dbCtrl;
	if (dbCtrl.updateType(d)) {
		for (auto& item : m_typeList) {
			if (item.disease_id == d.disease_id) {
				item = d;
				return true;
			}
		}
	}
	return false;
}

bool DiseaseTypeManager::deleteType(int disease_id)
{
	DiseaseTypeDBCtrl dbCtrl;
	if (dbCtrl.deleteType(disease_id)) {
		for (int i = 0; i < m_typeList.size(); ++i) {
			if (m_typeList[i].disease_id == disease_id) {
				m_typeList.removeAt(i);
				return true;
			}
		}
	}
	return false;
}

bool DiseaseTypeManager::reloadFromDB()
{
	m_typeList.clear();
	DiseaseTypeDBCtrl dbCtrl;
	if (!dbCtrl.isConnect()) return false;
	QVector<DiseaseType> fromDb = dbCtrl.queryAll();
	for (const auto& d : fromDb) m_typeList.append(d);
	return true;
}

const DiseaseType* DiseaseTypeManager::getDiseaseTypeById(int disease_id) const
{
	for (const auto& d : m_typeList)
		if (d.disease_id == disease_id)
			return &d;
	return nullptr;
}