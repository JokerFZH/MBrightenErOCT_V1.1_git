#include "ExamRecordManager.h"
#include "ExamRecordDBCtrl.h"
#include <QMutex>
#include <QMutexLocker>

// 单例实现相关静态变量
ExamRecordManager* ExamRecordManager::GetInstance()
{
	static ExamRecordManager instance; // 局部静态变量，线程安全
	return &instance;
}

ExamRecordManager::ExamRecordManager()
{
	reloadFromDB();
}

const QList<ExamRecord>& ExamRecordManager::getExamRecordList() const
{
	return m_recordList;
}

bool ExamRecordManager::addRecord(ExamRecord& er)
{
	ExamRecordDBCtrl dbCtrl;
	int id = dbCtrl.addExamRecord(er);   
	if (id > 0) {
		er.record_id = id;               
		m_recordList.append(er);
		return true;
	}
	return false;
}

bool ExamRecordManager::updateRecord(const ExamRecord& er)
{
	ExamRecordDBCtrl dbCtrl;
	if (dbCtrl.updateExamRecord(er)) {
		for (int i = 0; i < m_recordList.size(); ++i) {
			if (m_recordList[i].record_id == er.record_id) {
				m_recordList[i] = er;
				return true;
			}
		}
	}
	return false;
}

bool ExamRecordManager::deleteRecord(int recordId)
{
	ExamRecordDBCtrl dbCtrl;
	QString dirPath = dbCtrl.getOriginalFilePath(recordId);
	if (dirPath.isEmpty()) {
		qWarning() << "No original_file_path found for record" << recordId;
		//如果记录本身不存在，下面 deleteExamRecord 会失败
	}
	else {
		// 先删除目录
		QDir dir(dirPath);
		if (dir.exists()) {
			if (!QFile::moveToTrash(dirPath)) {
				qCritical() << "Failed to remove directory:" << dirPath;
				return false; // 目录删除失败，不继续删除数据库记录
			}
		}
	}
	//删除数据库
	if (dbCtrl.deleteExamRecord(recordId)) {
		for (int i = 0; i < m_recordList.size(); ++i) {
			if (m_recordList[i].record_id == recordId) {
				m_recordList.removeAt(i);
				return true;
			}
		}
	}
	return false;
}

bool ExamRecordManager::reloadFromDB()
{
	m_recordList.clear();
	ExamRecordDBCtrl dbCtrl;
	if (!dbCtrl.isConnect()) {
		// qDebug() << "数据库未连接!";
		return false;
	}
	QVector<ExamRecord> tempList = dbCtrl.queryAll();
	for (const auto& rec : tempList) {
		m_recordList.append(rec);
	}
	return true;
}

const ExamRecord* ExamRecordManager::getRecordById(int recordId) const
{
	for (const auto& rec : m_recordList) {
		if (rec.record_id == recordId)
			return &rec;
	}
	return nullptr;
}

// 查询exam_id相同的检查记录
QList<ExamRecord> ExamRecordManager::getRecordsByExamId(int exam_id) const
{
	QList<ExamRecord> result;
	for (const auto& rec : m_recordList) {
		if (rec.exam_id == exam_id) {
			result.append(rec);
		}
	}
	return result;
}

const ExamRecord* ExamRecordManager::getRecordByIndex(int record_index) const
{
	for (const auto& rec : m_recordList) {
		if (rec.record_index == record_index)
			return &rec;
	}
	return nullptr;
}

const ExamRecord* ExamRecordManager::getRecordByExamIdAndIndex(int exam_id, int record_index) const
{
	for (const auto& rec : m_recordList) {
		if (rec.exam_id == exam_id && rec.record_index == record_index)
			return &rec;
	}
	return nullptr;
}

bool ExamRecordManager::hasRecordByExamIdAndIndex(int exam_id, int record_index) const
{
	for (const auto& rec : m_recordList) {
		if (rec.exam_id == exam_id && rec.record_index == record_index) {
			return true;
		}
	}
	return false;
}

QList<ExamRecord> ExamRecordManager::getAllRecords() const
{
	return m_recordList; // 直接返回副本
}

QList<ExamRecord> ExamRecordManager::getOldestRecords(int count) const
{
	QList<ExamRecord> sortedRecords = m_recordList;

	// 按exam_time升序排序（最旧的在前面）
	std::sort(sortedRecords.begin(), sortedRecords.end(),
		[](const ExamRecord& a, const ExamRecord& b) {
			return a.exam_time < b.exam_time;
		});

	// 返回前count条记录
	QList<ExamRecord> result;
	int actualCount = qMin(count, sortedRecords.size());
	for (int i = 0; i < actualCount; ++i) {
		result.append(sortedRecords[i]);
	}

	return result;
}

QList<ExamRecord> ExamRecordManager::getDayRecords(const QDate& date) const
{
	QList<ExamRecord> result;

	for (const auto& rec : m_recordList)
	{
		if (rec.exam_time.date() == date)
		{
			result.append(rec);
		}
	}
	return result;
}

QList<ExamRecord> ExamRecordManager::getRecordsByDateRange(const QDateTime& startTime, const QDateTime& endTime) const
{
	QList<ExamRecord> result;

	for (const auto& rec : m_recordList) {
		// 如果startTime为无效时间，则只检查结束时间
		bool afterStart = startTime.isValid() ? rec.exam_time >= startTime : true;
		// 如果endTime为无效时间，则只检查开始时间  
		bool beforeEnd = endTime.isValid() ? rec.exam_time <= endTime : true;

		if (afterStart && beforeEnd) {
			result.append(rec);
		}
	}

	// 按时间排序返回
	std::sort(result.begin(), result.end(),
		[](const ExamRecord& a, const ExamRecord& b) {
			return a.exam_time < b.exam_time;
		});

	return result;
}

QList<ExamRecord> ExamRecordManager::getRecordsByPathPrefix(const QString& pathPrefix) const
{
	QList<ExamRecord> result;

	QString normalizedPrefix = QDir::toNativeSeparators(pathPrefix);
	if (!normalizedPrefix.endsWith(QDir::separator())) {
		normalizedPrefix += QDir::separator();
	}

	for (const auto& rec : m_recordList) {
		QString normalizedPath = QDir::toNativeSeparators(rec.original_file_path);
		if (normalizedPath.startsWith(normalizedPrefix, Qt::CaseInsensitive)) {
			result.append(rec);
		}
	}

	return result;
}

int ExamRecordManager::getRecordCountByPathPrefix(const QString& pathPrefix) const
{
	return getRecordsByPathPrefix(pathPrefix).size();
}

qint64 ExamRecordManager::getTotalFileSizeByPathPrefix(const QString& pathPrefix) const
{
	QList<ExamRecord> records = getRecordsByPathPrefix(pathPrefix);
	qint64 totalSize = 0;

	for (const auto& rec : records) {
		totalSize += calculateDirectorySize(rec.original_file_path);
	}

	return totalSize;
}

// 计算目录大小
qint64 ExamRecordManager::calculateDirectorySize(const QString& dirPath) const
{
	qint64 size = 0;
	QDir dir(dirPath);

	if (!dir.exists()) {
		qWarning() << "目录不存在:" << dirPath;
		return 0;
	}

	// 计算目录大小
	QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::DirsFirst);

	for (const QFileInfo& entry : entries) {
		if (entry.isDir()) {
			size += calculateDirectorySize(entry.absoluteFilePath());
		}
		else {
			size += entry.size();
		}
	}

	return size;
}

int ExamRecordManager::getMaxRecordIndexByExamId(int exam_id) const
{
	int maxIndex = 0;
	for (const auto& rec : m_recordList) {
		if (rec.exam_id == exam_id && rec.record_index > maxIndex) {
			maxIndex = rec.record_index;
		}
	}
	return maxIndex;
}

// ========== 迁移相关方法实现 ==========

QList<ExamRecord> ExamRecordManager::getNotMigratedRecords() const
{
	QList<ExamRecord> result;
	for (const auto& rec : m_recordList) {
		if (rec.migration_status == 0) { // 0 = 未迁移
			result.append(rec);
		}
	}
	return result;
}

QList<int> ExamRecordManager::getUnmigratedRecords() const
{
	QList<int> result;
	for (const auto& rec : m_recordList) {
		if (rec.migration_status == 0) { // 0 = 未迁移
			result.append(rec.record_id);
		}
	}
	return result;
}

QList<ExamRecord> ExamRecordManager::getMigratedRecords() const
{
	QList<ExamRecord> result;
	for (const auto& rec : m_recordList) {
		if (rec.migration_status == 1) { // 1 = 已迁移
			result.append(rec);
		}
	}
	return result;
}

QList<ExamRecord> ExamRecordManager::getRecordsByMigrationStatus(int status) const
{
	QList<ExamRecord> result;
	for (const auto& rec : m_recordList) {
		if (rec.migration_status == status) {
			result.append(rec);
		}
	}
	return result;
}

int ExamRecordManager::getRecordCountByMigrationStatus(int status) const
{
	int count = 0;
	for (const auto& rec : m_recordList) {
		if (rec.migration_status == status) {
			count++;
		}
	}
	return count;
}

bool ExamRecordManager::updateMigrationStatus(int recordId, int status)
{
	ExamRecordDBCtrl dbCtrl;
	
	// 先在内存中查找并更新
	for (int i = 0; i < m_recordList.size(); ++i) {
		if (m_recordList[i].record_id == recordId) {
			ExamRecord updatedRecord = m_recordList[i];
			updatedRecord.migration_status = status;
			
			// 更新数据库
			if (dbCtrl.updateExamRecord(updatedRecord)) {
				m_recordList[i].migration_status = status;
				return true;
			}
			return false;
		}
	}
	return false;
}

bool ExamRecordManager::batchUpdateMigrationStatus(const QList<int>& recordIds, int status)
{
	ExamRecordDBCtrl dbCtrl;
	bool allSuccess = true;
	
	for (int recordId : recordIds) {
		bool success = updateMigrationStatus(recordId, status);
		if (!success) {
			allSuccess = false;
			qWarning() << "Failed to update migration status for record:" << recordId;
		}
	}
	
	return allSuccess;
}


bool ExamRecordManager::updateScanPicOffSetInfo(int recordId, const std::vector<double> v)
{
	ExamRecordDBCtrl dbCtrl;

	// 先在内存中查找并更新
	for (int i = 0; i < m_recordList.size(); ++i) {
		if (m_recordList[i].record_id == recordId) {
			// 更新数据库
			if (dbCtrl.updateScanPicOffSetInfo(recordId, v)) {
				m_recordList[i].offset_x = v[0];
				m_recordList[i].offset_y = v[1];
				m_recordList[i].angle_of_rotation = v[2];
				return true;
			}
			return false;
		}
	}
	return false;
}
// ========== 备注相关方法实现 ==========

bool ExamRecordManager::updateComment(int recordId, const QString& comment)
{
	ExamRecordDBCtrl dbCtrl;
	
	// 先在内存中查找并更新
	for (int i = 0; i < m_recordList.size(); ++i) {
		if (m_recordList[i].record_id == recordId) {
			// 更新数据库
			if (dbCtrl.updateComment(recordId, comment)) {
				m_recordList[i].comment = comment;
				return true;
			}
			return false;
		}
	}
	return false;
}

QString ExamRecordManager::getComment(int recordId) const
{
	for (const auto& rec : m_recordList) {
		if (rec.record_id == recordId) {
			return rec.comment;
		}
	}
	return QString();
}

QList<ExamRecord> ExamRecordManager::searchByComment(const QString& keyword) const
{
	QList<ExamRecord> result;
	
	for (const auto& rec : m_recordList) {
		if (rec.comment.contains(keyword, Qt::CaseInsensitive)) {
			result.append(rec);
		}
	}
	
	return result;
}

int ExamRecordManager::getIsFixed(int recordId) const
{
	for (const auto& rec : m_recordList) {
		if (rec.record_id == recordId) {
			return rec.is_fixed == 0 || rec.is_fixed == 1 ? rec.is_fixed : 0;
		}
	}
	return -1; // 记录不存在
}

bool ExamRecordManager::updateIsFixed(int recordId, bool isFixed)
{
	ExamRecordDBCtrl dbCtrl;
	
	// 先在内存中查找并更新
	for (int i = 0; i < m_recordList.size(); ++i) {
		if (m_recordList[i].record_id == recordId) {
			ExamRecord updatedRecord = m_recordList[i];
			updatedRecord.is_fixed = isFixed ? 1 : 0;
			
			// 更新数据库
			if (dbCtrl.updateExamRecord(updatedRecord)) {
				m_recordList[i].is_fixed = isFixed ? 1 : 0;
				return true;
			}
			return false;
		}
	}
	return false;
}