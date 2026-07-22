#include "ExamReportDBCtrl.h" 
#include <QSqlQuery>  
#include <QSqlError>  
#include <QDebug>  

ExamReportDBCtrl::ExamReportDBCtrl()
	: DBCtrl("exam_report")
{
}

int ExamReportDBCtrl::addExamReport(const ExamReport& er) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"INSERT INTO %1 "
		"(patient_id, patient_name, request_doctor_id, "
		"exam_doctor_id, gender, birth, identity_card, native_place, "
		"nationality, date, comment) "
		"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
	).arg(m_tableName));
	query.addBindValue(er.patient_id);
	query.addBindValue(er.patient_name);
	query.addBindValue(er.request_doctor_id);
	query.addBindValue(er.exam_doctor_id);
	query.addBindValue(er.gender);
	query.addBindValue(er.birth.toString("yyyy-MM-dd"));
	query.addBindValue(er.identity_card);
	query.addBindValue(er.native_place);
	query.addBindValue(er.nationality);
	query.addBindValue(er.date.toString("yyyy-MM-dd"));
	query.addBindValue(er.comment);
	if (!query.exec()) {
		qCritical() << QString::fromLocal8Bit("添加报告失败:") << query.lastError().text();
		return 0;
	}
	QVariant lastId = query.lastInsertId();
	return lastId.isValid() ? lastId.toInt() : 0;
}

QVector<ExamReport> ExamReportDBCtrl::queryAll() {
	QVector<ExamReport> reports;
	QString sql = QString(
		"SELECT exam_id, patient_id, patient_name, "
		"request_doctor_id, exam_doctor_id, gender, birth, "
		"identity_card, native_place, nationality, date, comment "
		"FROM %1 ORDER BY exam_id ASC"
	).arg(m_tableName);
	QSqlQuery query = executeQuery(sql);
	while (query.next()) {
		ExamReport er;
		er.exam_id = query.value(0).toInt();
		er.patient_id = query.value(1).toString();
		er.patient_name = query.value(2).toString();
		er.request_doctor_id = query.value(3).toInt();
		er.exam_doctor_id = query.value(4).toInt();
		er.gender = query.value(5).toInt();
		er.birth = query.value(6).toDate();
		er.identity_card = query.value(7).toString();
		er.native_place = query.value(8).toString();
		er.nationality = query.value(9).toString();
		er.date = query.value(10).toDate();
		er.comment = query.value(11).toString();
		reports.append(er);
	}
	return reports;
}

bool ExamReportDBCtrl::updateExamReport(const ExamReport& er) {
	QSqlQuery query(m_db);
	query.prepare(QString(
		"UPDATE %1 SET "
		"patient_id=?, patient_name=?, "
		"request_doctor_id=?, exam_doctor_id=?, gender=?, "
		"birth=?, identity_card=?, native_place=?, "
		"nationality=?, date=?, comment=?"
		"WHERE exam_id=?"
	).arg(m_tableName));
	query.addBindValue(er.patient_id);
	query.addBindValue(er.patient_name);
	query.addBindValue(er.request_doctor_id);
	query.addBindValue(er.exam_doctor_id);
	query.addBindValue(er.gender);
	query.addBindValue(er.birth.toString("yyyy-MM-dd"));
	query.addBindValue(er.identity_card);
	query.addBindValue(er.native_place);
	query.addBindValue(er.nationality);
	query.addBindValue(er.date.toString("yyyy-MM-dd"));
	query.addBindValue(er.comment);
	query.addBindValue(er.exam_id);

	if (!query.exec()) {
		qCritical() << "更新检查报告失败:" << query.lastError().text();
		return false;
	}
	return true;
}

bool ExamReportDBCtrl::deleteExamReport(int exam_id) {
	QSqlQuery query(m_db);
	query.prepare(QString("DELETE FROM %1 WHERE exam_id = ?").arg(m_tableName));
	query.addBindValue(exam_id);
	if (!query.exec()) {
		qCritical() << "删除检查报告失败:" << query.lastError().text();
		return false;
	}
	return true;
}

QString ExamReportDBCtrl::generateNewPatientId() {
	QString datePrefix = QDate::currentDate().toString("yyyyMMdd");
	QString prefix = "PAT" + datePrefix;
	// 查询以PAT+date为前缀的最大patient_id
	QSqlQuery query(m_db);
	query.prepare(QString("SELECT patient_id FROM %1 WHERE patient_id LIKE ? ORDER BY patient_id DESC LIMIT 1").arg(m_tableName));
	query.addBindValue(prefix + "%");
	query.exec();
	int newNumber = 1;
	if (query.next()) {
		QString lastId = query.value(0).toString();
		QString numStr = lastId.right(4); // 取后四位编号
		newNumber = numStr.toInt() + 1;
	}
	return prefix + QString("%1").arg(newNumber, 4, 10, QChar('0'));
}

QVector<ExamReport> ExamReportDBCtrl::queryByIdentityCard(const QString& identity_card)
{
	QVector<ExamReport> reports;
	QSqlQuery query(m_db);
	query.prepare(QString(
		"SELECT exam_id, patient_id, patient_name, "
		"request_doctor_id, exam_doctor_id, gender, birth, "
		"identity_card, native_place, nationality, date, comment "
		"FROM %1 WHERE identity_card = ? ORDER BY exam_id ASC"
	).arg(m_tableName));
	query.addBindValue(identity_card);
	if (!query.exec()) {
		qCritical() << "按身份证查询报告失败:" << query.lastError().text();
		return reports;
	}
	while (query.next()) {
		ExamReport er;
		er.exam_id = query.value(0).toInt();
		er.patient_id = query.value(1).toString();
		er.patient_name = query.value(2).toString();
		er.request_doctor_id = query.value(3).toInt();
		er.exam_doctor_id = query.value(4).toInt();
		er.gender = query.value(5).toInt();
		er.birth = query.value(6).toDate();
		er.identity_card = query.value(7).toString();
		er.native_place = query.value(8).toString();
		er.nationality = query.value(9).toString();
		er.date = query.value(10).toDate();
		er.comment = query.value(11).toString();
		reports.append(er);
	}
	return reports;
}