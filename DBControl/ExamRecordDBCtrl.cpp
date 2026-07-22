#include "ExamRecordDBCtrl.h"  
#include <QSqlQuery>  
#include <QSqlError>  
#include <QDebug>  

ExamRecordDBCtrl::ExamRecordDBCtrl()
	: DBCtrl("exam_record")
{
}

int ExamRecordDBCtrl::addExamRecord(const ExamRecord& er) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"INSERT INTO %1 "
		"(mode_id, exam_id, exam_time, eye_type, original_file_path, quality_score, record_index, migration_status, is_fixed, comment,offset_x,offset_y,angle_of_rotation) "
		"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
	).arg(m_tableName));
	query.addBindValue(er.mode_id);
	query.addBindValue(er.exam_id);
	query.addBindValue(er.exam_time.toString("yyyy-MM-dd HH:mm:ss"));
	query.addBindValue(er.eye_type);
	query.addBindValue(er.original_file_path);
	query.addBindValue(er.quality_score);
	query.addBindValue(er.record_index);
	query.addBindValue(er.migration_status);
	query.addBindValue(er.is_fixed);
	query.addBindValue(er.comment);
	query.addBindValue(er.offset_x);
	query.addBindValue(er.offset_y);
	query.addBindValue(er.angle_of_rotation);
	if (!query.exec()) {
		qCritical() << "添加检测记录失败:" << query.lastError().text();
		return -1;
	}
	// 获取自增ID
	QVariant lastId = query.lastInsertId();
	return lastId.isValid() ? lastId.toInt() : -1;
}


QVector<ExamRecord> ExamRecordDBCtrl::queryAll() {
	QVector<ExamRecord> records;
	QString sql = QString(
		"SELECT record_id, mode_id, exam_id, exam_time, eye_type, original_file_path, quality_score, record_index, migration_status, is_fixed, comment,offset_x,offset_y,angle_of_rotation "
		"FROM %1"
	).arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		ExamRecord er;
		er.record_id = query.value(0).toInt();
		er.mode_id = query.value(1).toInt();
		er.exam_id = query.value(2).toInt();
		er.exam_time = query.value(3).toDateTime();
		er.eye_type = query.value(4).toInt();
		er.original_file_path = query.value(5).toString();
		er.quality_score = query.value(6).toInt();
		er.record_index = query.value(7).toInt();
		er.migration_status = query.value(8).toInt();
		er.is_fixed = query.value(9).toInt();
		er.comment = query.value(10).toString();
		er.offset_x = query.value(11).toDouble();
		er.offset_y = query.value(12).toDouble();
		er.angle_of_rotation=query.value(13).toDouble();
		records.append(er);
	}
	return records;
}

bool ExamRecordDBCtrl::updateExamRecord(const ExamRecord& er) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET "
		"mode_id=?, exam_id=?, exam_time=?, eye_type=?, original_file_path=?, quality_score=?, record_index=?, migration_status=?, is_fixed=?, comment=?,offset_x=?,offset_y=?,angle_of_rotation=? "
		"WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(er.mode_id);
	query.addBindValue(er.exam_id);
	query.addBindValue(er.exam_time.toString("yyyy-MM-dd HH:mm:ss"));
	query.addBindValue(er.eye_type);
	query.addBindValue(er.original_file_path);
	query.addBindValue(er.quality_score);
	query.addBindValue(er.record_index);
	query.addBindValue(er.migration_status);
	query.addBindValue(er.is_fixed);
	query.addBindValue(er.comment);
	query.addBindValue(er.offset_x);
	query.addBindValue(er.offset_y);
	query.addBindValue(er.angle_of_rotation);
	query.addBindValue(er.record_id);
	if (!query.exec()) {
		qCritical() << "更新检测记录失败:" << query.lastError().text();
		return false;
	}
	return true;
}

bool ExamRecordDBCtrl::deleteExamRecord(int record_id) {
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE record_id = ?").arg(m_tableName));
	query.addBindValue(record_id);
	if (!query.exec()) {
		qCritical() << "删除检测记录失败:" << query.lastError().text();
		return false;
	}
	return true;
}

QString ExamRecordDBCtrl::getExamItemNameById(int exam_item_id) {
	QSqlQuery query(m_db);
	query.prepare("SELECT name FROM exam_item WHERE exam_item_id = ?");
	query.addBindValue(exam_item_id);
	if (query.exec() && query.next()) {
		return query.value(0).toString();
	}
	return QString();
}

bool ExamRecordDBCtrl::updateComment(int record_id, const QString& comment) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET comment=? WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(comment);
	query.addBindValue(record_id);

	if (!query.exec()) {
		qCritical() << "更新备注失败:" << query.lastError().text();
		return false;
	}
	return true;
}


bool ExamRecordDBCtrl::updateOffsetX(int record_id, const double& offset_x) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET offset_x=? WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(offset_x);
	query.addBindValue(record_id);

	if (!query.exec()) {
		qCritical() << "更新备注失败:" << query.lastError().text();
		return false;
	}
	return true;
}


bool ExamRecordDBCtrl::updateOffsetY(int record_id, const double& offset_y) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET offset_y=? WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(offset_y);
	query.addBindValue(record_id);

	if (!query.exec()) {
		qCritical() << "更新备注失败:" << query.lastError().text();
		return false;
	}
	return true;
}


bool ExamRecordDBCtrl::updateOffsetAngleOfRation(int record_id, const double& angle_of_rotation) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET angle_of_rotation=? WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(angle_of_rotation);
	query.addBindValue(record_id);

	if (!query.exec()) {
		qCritical() << "更新备注失败:" << query.lastError().text();
		return false;
	}
	return true;
}


bool ExamRecordDBCtrl::updateScanPicOffSetInfo(int record_id, const std::vector<double> v)  {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET offset_x=?,offset_y=?,angle_of_rotation=? WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(v[0]);
	query.addBindValue(v[1]);
	query.addBindValue(v[2]);
	query.addBindValue(record_id);

	if (!query.exec()) {
		qCritical() << "更新扫描偏移信息失败:" << query.lastError().text();
		return false;
	}
	return true;
}

QString ExamRecordDBCtrl::getComment(int record_id) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"SELECT comment FROM %1 WHERE record_id=?"
	).arg(m_tableName));
	query.addBindValue(record_id);
	if (query.exec() && query.next()) {
		return query.value(0).toString();
	}
	return QString();
}

QString ExamRecordDBCtrl::getOriginalFilePath(int record_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("SELECT original_file_path FROM %1 WHERE record_id = ?").arg(m_tableName));
	query.addBindValue(record_id);
	if (query.exec() && query.next()) {
		return query.value(0).toString();
	}
	return QString(); // 未找到或查询失败返回空字符串
}
