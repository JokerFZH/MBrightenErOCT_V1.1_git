#include "ExamItemDBCtrl.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

ExamItemDBCtrl::ExamItemDBCtrl()
	: DBCtrl("exam_item")
{
}

int ExamItemDBCtrl::addExamItem(const ExamItem& item)
{
	QSqlQuery query(m_db);
	query.prepare(QString("INSERT INTO %1 (name, mode, length_a, width_b, num_ascan, num_bscan, bscan_repeat, x_range_v, y_range_v, image_ratio_x, image_ratio_y) "
		"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)").arg(m_tableName));
	query.addBindValue(item.name);
	query.addBindValue(item.mode);
	query.addBindValue(item.length_a);
	query.addBindValue(item.width_b);
	query.addBindValue(item.num_ascan);
	query.addBindValue(item.num_bscan);
	query.addBindValue(item.bscan_repeat);
	query.addBindValue(item.x_range_v);
	query.addBindValue(item.y_range_v);
	query.addBindValue(item.image_ratio_x);
	query.addBindValue(item.image_ratio_y);
	if (!query.exec()) {
		qCritical() << "Ìí¼Ó ExamItem Ê§°Ü:" << query.lastError().text();
		return 0;
	}
	QVariant lastId = query.lastInsertId();
	return lastId.isValid() ? lastId.toInt() : 0;
}

QVector<ExamItem> ExamItemDBCtrl::queryAll()
{
	QVector<ExamItem> list;
	QString sql = QString("SELECT exam_item_id, name, mode, length_a, width_b, num_ascan, num_bscan, bscan_repeat, x_range_v, y_range_v, image_ratio_x, image_ratio_y ,bscan_step FROM %1").arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		ExamItem item;
		item.exam_item_id = query.value(0).toInt();
		item.name = query.value(1).toString();
		item.mode = query.value(2).toString();
		item.length_a = query.value(3).toDouble();
		item.width_b = query.value(4).toDouble();
		item.num_ascan = query.value(5).toUInt();
		item.num_bscan = query.value(6).toUInt();
		item.bscan_repeat = query.value(7).toUInt();
		item.x_range_v = query.value(8).toDouble();
		item.y_range_v = query.value(9).toDouble();
		item.image_ratio_x = query.value(10).toDouble();
		item.image_ratio_y = query.value(11).toDouble();
		item.bsacn_step = query.value(12).toDouble();
		list.append(item);
	}
	return list;
}

bool ExamItemDBCtrl::updateExamItem(const ExamItem& item)
{
	QSqlQuery query(m_db);
	query.prepare(QString("UPDATE %1 SET name=?, mode=?, length_a=?, width_b=?, num_ascan=?, num_bscan=?, bscan_repeat=?, x_range_v=?, y_range_v=?, image_ratio_x=?, image_ratio_y=? WHERE exam_item_id=?").arg(m_tableName));
	query.addBindValue(item.name);
	query.addBindValue(item.mode);
	query.addBindValue(item.length_a);
	query.addBindValue(item.width_b);
	query.addBindValue(item.num_ascan);
	query.addBindValue(item.num_bscan);
	query.addBindValue(item.bscan_repeat);
	query.addBindValue(item.x_range_v);
	query.addBindValue(item.y_range_v);
	query.addBindValue(item.image_ratio_x);
	query.addBindValue(item.image_ratio_y);
	query.addBindValue(item.exam_item_id);

	if (!query.exec()) {
		qCritical() << "¸üÐÂ ExamItem Ê§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

bool ExamItemDBCtrl::deleteExamItem(int exam_item_id)
{
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE exam_item_id=?").arg(m_tableName));
	query.addBindValue(exam_item_id);
	if (!query.exec()) {
		qCritical() << "É¾³ý ExamItem Ê§°Ü:" << query.lastError().text();
		return false;
	}
	return true;
}

QString ExamItemDBCtrl::getExamItemNameById(int exam_item_id)
{
	QSqlQuery query(m_db);
	query.prepare("SELECT name FROM exam_item WHERE exam_item_id = ?");
	query.addBindValue(exam_item_id);
	if (query.exec() && query.next()) {
		return query.value(0).toString();
	}
	return QString();
}