#include "DoctorDBCtrl.h"  
#include <QSqlQuery>  
#include <QSqlError>  
#include <QDebug>  

DoctorDBCtrl::DoctorDBCtrl()
	: DBCtrl("doctor")
{
}

int DoctorDBCtrl::addDoctor(const Doctor& doctor) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"INSERT INTO %1 (name, status) VALUES (?, ?)"
	).arg(m_tableName));
	query.addBindValue(doctor.name);
	query.addBindValue(doctor.status);
	if (!query.exec()) {
		qCritical() << "添加医生失败:" << query.lastError().text();
		return 0;
	}
	QVariant lastId = query.lastInsertId();
	return lastId.isValid() ? lastId.toInt() : 0;
}

QVector<Doctor> DoctorDBCtrl::queryAll() {
	QVector<Doctor> doctors;
	QString sql = QString(
		"SELECT docor_id, name, status FROM %1"
	).arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		Doctor d;
		d.doctor_id = query.value(0).toInt();
		d.name = query.value(1).toString();
		d.status = query.value(2).isNull() ? 1 : query.value(2).toInt();
		doctors.append(d);
	}
	return doctors;
}

bool DoctorDBCtrl::updateDoctor(const Doctor& doctor) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET name=?, status=? WHERE docor_id=?"
	).arg(m_tableName));
	query.addBindValue(doctor.name);
	query.addBindValue(doctor.status);
	query.addBindValue(doctor.doctor_id);
	if (!query.exec()) {
		qCritical() << "更新医生信息失败:" << query.lastError().text();
		return false;
	}
	return true;
}

bool DoctorDBCtrl::deleteDoctor(int doctor_id) {
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE docor_id = ?").arg(m_tableName));
	query.addBindValue(doctor_id);
	if (!query.exec()) {
		qCritical() << "删除医生失败:" << query.lastError().text();
		return false;
	}
	return true;
}