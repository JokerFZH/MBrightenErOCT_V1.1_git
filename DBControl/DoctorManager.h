#pragma once
#include "dbcontrol_global.h"
#ifndef DOCTORMANAGER_H
#define DOCTORMANAGER_H
#include "Common.h"
#include <QList>

class DBCONTROL_EXPORT DoctorManager
{
public:
	static DoctorManager* GetInstance();

	const QList<Doctor>& getDoctorList() const;

	bool addDoctor(Doctor& doctor);
	bool updateDoctor(const Doctor& doctor);
	bool deleteDoctor(int doctor_id);
	bool reloadFromDB();

	const Doctor* getDoctorById(int doctor_id) const;

private:
	DoctorManager();
	QList<Doctor> m_doctorList;
};

#endif // DOCTORMANAGER_H