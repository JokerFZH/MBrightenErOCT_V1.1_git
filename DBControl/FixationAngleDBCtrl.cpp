#include "FixationAngleDBCtrl.h"  
#include <QSqlQuery>  
#include <QSqlError>  
#include <QDebug>  

FixationAngleDBCtrl::FixationAngleDBCtrl()
	: DBCtrl("fixation_angle")
{
}

int FixationAngleDBCtrl::addFixationAngle(const FixationAngle& fa)
{
	QSqlQuery query(m_db);
	query.prepare(QString("INSERT INTO %1 "
		"(exam_item_id, eye_type, angle_X, angle_Y) "
		"VALUES (?, ?, ?, ?)").arg(m_tableName));
	query.addBindValue(fa.exam_item_id);
	query.addBindValue(fa.eye_type);
	query.addBindValue(fa.angle_X);
	query.addBindValue(fa.angle_Y);

	if (!query.exec()) {
		qCritical() << "Ìí¼Ó×¢ÊÓ½Ç¶ÈÊ§°Ü:" << query.lastError().text();
		return 0;
	}
	QVariant lastId = query.lastInsertId();
	return lastId.isValid() ? lastId.toInt() : 0;
}

QVector<FixationAngle> FixationAngleDBCtrl::queryAll()
{
	QVector<FixationAngle> fixationAngles;
	QString sql = QString("SELECT angle_id, exam_item_id, eye_type, angle_X, angle_Y FROM %1").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);

	while (query.next()) {
		FixationAngle fa;
		fa.angle_id = query.value(0).toInt();
		fa.exam_item_id = query.value(1).toInt();
		fa.eye_type = query.value(2).toInt();
		fa.angle_X = query.value(3).toDouble();
		fa.angle_Y = query.value(4).toDouble();
		fixationAngles.append(fa);
	}
	return fixationAngles;
}

QVector<FixationAngle> FixationAngleDBCtrl::queryByExamItemAndEye(int exam_item_id, int eye_type)
{
	QVector<FixationAngle> fixationAngles;
	QSqlQuery query(m_db);
	query.prepare(QString("SELECT angle_id, exam_item_id, eye_type, angle_X, angle_Y FROM %1 "
		"WHERE exam_item_id = ? AND eye_type = ?").arg(m_tableName));
	query.addBindValue(exam_item_id);
	query.addBindValue(eye_type);

	if (!query.exec()) {
		qCritical() << "²éÑ¯×¢ÊÓ½Ç¶ÈÊ§°Ü:" << query.lastError().text();
		return fixationAngles;
	}

	while (query.next()) {
		FixationAngle fa;
		fa.angle_id = query.value(0).toInt();
		fa.exam_item_id = query.value(1).toInt();
		fa.eye_type = query.value(2).toInt();
		fa.angle_X = query.value(3).toDouble();
		fa.angle_Y = query.value(4).toDouble();
		fixationAngles.append(fa);
	}
	return fixationAngles;
}

QVector<FixationAngle> FixationAngleDBCtrl::queryByExamItem(int exam_item_id)
{
	QVector<FixationAngle> fixationAngles;
	QSqlQuery query(m_db);
	query.prepare(QString("SELECT angle_id, exam_item_id, eye_type, angle_X, angle_Y FROM %1 "
		"WHERE exam_item_id = ?").arg(m_tableName));
	query.addBindValue(exam_item_id);

	if (!query.exec()) {
		qCritical() << "²éÑ¯×¢ÊÓ½Ç¶ÈÊ§°Ü:" << query.lastError().text();
		return fixationAngles;
	}

	while (query.next()) {
		FixationAngle fa;
		fa.angle_id = query.value(0).toInt();
		fa.exam_item_id = query.value(1).toInt();
		fa.eye_type = query.value(2).toInt();
		fa.angle_X = query.value(3).toDouble();
		fa.angle_Y = query.value(4).toDouble();
		fixationAngles.append(fa);
	}
	return fixationAngles;
}

bool FixationAngleDBCtrl::updateFixationAngle(const FixationAngle& fa)
{
	QSqlQuery query(m_db);
	query.prepare(QString("UPDATE %1 SET "
		"exam_item_id = ?, "
		"eye_type = ?, "
		"angle_X = ?, "
		"angle_Y = ? "
		"WHERE angle_id = ?").arg(m_tableName));
	query.addBindValue(fa.exam_item_id);
	query.addBindValue(fa.eye_type);
	query.addBindValue(fa.angle_X);
	query.addBindValue(fa.angle_Y);
	query.addBindValue(fa.angle_id);

	if (!query.exec()) {
		qCritical() << "¸üÐÂ×¢ÊÓ½Ç¶ÈÊ§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

bool FixationAngleDBCtrl::deleteFixationAngle(int angle_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE angle_id = ?").arg(m_tableName));
	query.addBindValue(angle_id);

	if (!query.exec()) {
		qCritical() << "É¾³ý×¢ÊÓ½Ç¶ÈÊ§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

bool FixationAngleDBCtrl::deleteByExamItem(int exam_item_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE exam_item_id = ?").arg(m_tableName));
	query.addBindValue(exam_item_id);

	if (!query.exec()) {
		qCritical() << "¸ù¾Ýexam_item_idÉ¾³ý×¢ÊÓ½Ç¶ÈÊ§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}