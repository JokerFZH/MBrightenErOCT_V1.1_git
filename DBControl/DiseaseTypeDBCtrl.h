#pragma once
#ifndef DISEASETYPEDBCTRL_H
#define DISEASETYPEDBCTRL_H

#include "DBCtrl.h"
#include <QString>
#include <QVector>
#include "Common.h"

class DiseaseTypeDBCtrl : public DBCtrl {
public:
	DiseaseTypeDBCtrl();

	bool addType(const DiseaseType& d);
	QVector<DiseaseType> queryAll();
	bool updateType(const DiseaseType& d);
	bool deleteType(int disease_id);
	DiseaseType getTypeById(int disease_id);
};

#endif // DISEASETYPEDBCTRL_H