// InstrumentDynamicInfoDBCtrl.cpp
#include "InstrumentDynamicInfoDBCtrl.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

InstrumentDynamicInfoDBCtrl::InstrumentDynamicInfoDBCtrl()
	: DBCtrl("instrument_dynamic_info")
{
}

// 添加一条仪器动态信息
int InstrumentDynamicInfoDBCtrl::addInfo(const InstrumentDynamicInfo& info) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"INSERT INTO %1 "
		"(record_id, reference_position, sample_position, Guid_fixation_angleX, Guid_fixation_angleY, Expectation_angleX, Expectation_angleY, voltage_a, voltage_b, Scan_depth) "
		"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
	).arg(m_tableName));
	query.addBindValue(info.record_id);
	query.addBindValue(info.reference_position);
	query.addBindValue(info.sample_position);
	query.addBindValue(info.Guid_fixation_angleX);
	query.addBindValue(info.Guid_fixation_angleY);
	query.addBindValue(info.Expectation_angleX);
	query.addBindValue(info.Expectation_angleY);
	query.addBindValue(info.voltage_a);
	query.addBindValue(info.voltage_b);
	query.addBindValue(info.Scan_depth);
	if (!query.exec()) {
		qCritical() << "添加仪器动态信息失败:" << query.lastError().text();
		return -1;
	}
	return query.lastInsertId().toInt();
}

// 查询所有
QVector<InstrumentDynamicInfo> InstrumentDynamicInfoDBCtrl::queryAll() {
	QVector<InstrumentDynamicInfo> list;
	QString sql = QString("SELECT dy_info_id, record_id, reference_position, sample_position, "
		"Guid_fixation_angleX, Guid_fixation_angleY, Expectation_angleX, Expectation_angleY, voltage_a, voltage_b, Scan_depth "
		"FROM %1").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		InstrumentDynamicInfo info;
		info.dy_info_id = query.value(0).toInt();
		info.record_id = query.value(1).toInt();
		info.reference_position = query.value(2).toString();
		info.sample_position = query.value(3).toString();
		info.Guid_fixation_angleX = query.value(4).toInt();
		info.Guid_fixation_angleY = query.value(5).toInt();
		info.Expectation_angleX = query.value(6).toDouble();
		info.Expectation_angleY = query.value(7).toDouble();
		info.voltage_a = query.value(8).toDouble();
		info.voltage_b = query.value(9).toDouble();
		info.Scan_depth = query.value(10).toString();
		list.append(info);
	}
	return list;
}

// 根据 record_id 查询
QVector<InstrumentDynamicInfo> InstrumentDynamicInfoDBCtrl::queryByRecordId(int record_id) {
	QVector<InstrumentDynamicInfo> list;
	QSqlQuery query(m_db);
	query.prepare(QString(
		"SELECT dy_info_id, record_id, reference_position, sample_position, "
		"Guid_fixation_angleX, Guid_fixation_angleY, Expectation_angleX, Expectation_angleY, voltage_a, voltage_b, Scan_depth "
		"FROM %1 WHERE record_id = ?"
	).arg(m_tableName));
	query.addBindValue(record_id);
	if (query.exec()) {
		while (query.next()) {
			InstrumentDynamicInfo info;
			info.dy_info_id = query.value(0).toInt();
			info.record_id = query.value(1).toInt();
			info.reference_position = query.value(2).toString();
			info.sample_position = query.value(3).toString();
			info.Guid_fixation_angleX = query.value(4).toInt();
			info.Guid_fixation_angleY = query.value(5).toInt();
			info.Expectation_angleX = query.value(6).toDouble();
			info.Expectation_angleY = query.value(7).toDouble();
			info.voltage_a = query.value(8).toDouble();
			info.voltage_b = query.value(9).toDouble();
			info.Scan_depth = query.value(10).toString();
			list.append(info);
		}
	}
	return list;
}

// 更新
bool InstrumentDynamicInfoDBCtrl::updateInfo(const InstrumentDynamicInfo& info) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET record_id=?, reference_position=?, sample_position=?, "
		"Guid_fixation_angleX=?, Guid_fixation_angleY=?, Expectation_angleX=?, Expectation_angleY=?, voltage_a=?, voltage_b=?, Scan_depth=? "
		"WHERE dy_info_id=?"
	).arg(m_tableName));
	query.addBindValue(info.record_id);
	query.addBindValue(info.reference_position);
	query.addBindValue(info.sample_position);
	query.addBindValue(info.Guid_fixation_angleX);
	query.addBindValue(info.Guid_fixation_angleY);
	query.addBindValue(info.Expectation_angleX);
	query.addBindValue(info.Expectation_angleY);
	query.addBindValue(info.voltage_a);
	query.addBindValue(info.voltage_b);
	query.addBindValue(info.Scan_depth);
	query.addBindValue(info.dy_info_id);
	if (!query.exec()) {
		qCritical() << "更新仪器动态信息失败:" << query.lastError().text();
		return false;
	}
	return true;
}

// 删除函数保持不变
bool InstrumentDynamicInfoDBCtrl::deleteInfo(int dy_info_id) {
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE dy_info_id=?").arg(m_tableName));
	query.addBindValue(dy_info_id);
	if (!query.exec()) {
		qCritical() << "删除仪器动态信息失败:" << query.lastError().text();
		return false;
	}
	return true;
}