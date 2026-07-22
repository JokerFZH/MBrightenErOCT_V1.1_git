#include "diseasetypeDBCtrl.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

DiseaseTypeDBCtrl::DiseaseTypeDBCtrl()
	: DBCtrl("disease_type")
{
}

bool DiseaseTypeDBCtrl::addType(const DiseaseType& d)
{
	QSqlQuery query(m_db);
	query.prepare(QString("INSERT INTO %1 (disease_id, name) VALUES (?, ?)").arg(m_tableName));
	query.addBindValue(d.disease_id);
	query.addBindValue(d.name);
	if (!query.exec()) {
		qCritical() << "Ìí¼Ó¼²²¡ÀàÐÍÊ§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

QVector<DiseaseType> DiseaseTypeDBCtrl::queryAll()
{
	QVector<DiseaseType> types;
	QString sql = QString("SELECT disease_id, name FROM %1").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		DiseaseType d;
		d.disease_id = query.value(0).toInt();
		d.name = query.value(1).toString();
		types.append(d);
	}
	return types;
}

bool DiseaseTypeDBCtrl::updateType(const DiseaseType& d)
{
	QSqlQuery query(m_db);
	query.prepare(QString("UPDATE %1 SET name = ? WHERE disease_id = ?").arg(m_tableName));
	query.addBindValue(d.name);
	query.addBindValue(d.disease_id);
	if (!query.exec()) {
		qCritical() << "¸üÐÂ¼²²¡ÀàÐÍÊ§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

bool DiseaseTypeDBCtrl::deleteType(int disease_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE disease_id = ?").arg(m_tableName));
	query.addBindValue(disease_id);
	if (!query.exec()) {
		qCritical() << "É¾³ý¼²²¡ÀàÐÍÊ§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

DiseaseType DiseaseTypeDBCtrl::getTypeById(int disease_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("SELECT disease_id, name FROM %1 WHERE disease_id = ?").arg(m_tableName));
	query.addBindValue(disease_id);
	if (query.exec() && query.next()) {
		DiseaseType d;
		d.disease_id = query.value(0).toInt();
		d.name = query.value(1).toString();
		return d;
	}
	throw std::runtime_error("DiseaseType not found");
}