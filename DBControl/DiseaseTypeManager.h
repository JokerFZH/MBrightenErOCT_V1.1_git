#pragma once
#include "dbcontrol_global.h"
#ifndef DISEASETYPEMANAGER_H
#define DISEASETYPEMANAGER_H
#include "Common.h"
#include <QList>

class DBCONTROL_EXPORT DiseaseTypeManager
{
public:
	static DiseaseTypeManager* GetInstance();

	const QList<DiseaseType>& getDiseaseTypeList() const;

	bool addType(const DiseaseType& d);
	bool updateType(const DiseaseType& d);
	bool deleteType(int disease_id);
	bool reloadFromDB();

	// 根据id获取
	const DiseaseType* getDiseaseTypeById(int disease_id) const;

private:
	DiseaseTypeManager();
	QList<DiseaseType> m_typeList;
};
#endif // DISEASETYPEMANAGER_H  