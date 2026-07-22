#include "DoctorManager.h"
#include "DoctorDBCtrl.h"

DoctorManager* DoctorManager::GetInstance()
{
	static DoctorManager instance;
	return &instance;
}

DoctorManager::DoctorManager()
{
	reloadFromDB();
}

const QList<Doctor>& DoctorManager::getDoctorList() const
{
	return m_doctorList;
}

bool DoctorManager::addDoctor(Doctor& doctor)
{
	DoctorDBCtrl dbCtrl;
	int id = dbCtrl.addDoctor(doctor);
	if (id > 0) {
		doctor.doctor_id = id;
		m_doctorList.append(doctor);
		return true;
	}
	return false;
}

bool DoctorManager::updateDoctor(const Doctor& doctor)
{
	DoctorDBCtrl dbCtrl;
	if (dbCtrl.updateDoctor(doctor)) {
		for (auto& d : m_doctorList) {
			if (d.doctor_id == doctor.doctor_id) {
				d = doctor;
				return true;
			}
		}
	}
	return false;
}

bool DoctorManager::deleteDoctor(int doctor_id)
{
	DoctorDBCtrl dbCtrl;
	if (dbCtrl.deleteDoctor(doctor_id)) {
		for (int i = 0; i < m_doctorList.size(); ++i) {
			if (m_doctorList[i].doctor_id == doctor_id) {
				m_doctorList.removeAt(i);
				return true;
			}
		}
	}
	return false;
}

bool DoctorManager::reloadFromDB()
{
	m_doctorList.clear();
	DoctorDBCtrl dbCtrl;
	if (!dbCtrl.isConnect()) return false;
	QVector<Doctor> fromDb = dbCtrl.queryAll();
	for (const auto& doctor : fromDb)
		m_doctorList.append(doctor);
	return true;
}

const Doctor* DoctorManager::getDoctorById(int doctor_id) const
{
	for (const auto& d : m_doctorList)
		if (d.doctor_id == doctor_id)
			return &d;
	return nullptr;
}