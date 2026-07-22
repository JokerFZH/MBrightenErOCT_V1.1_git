#pragma once
#include "dbcontrol_global.h"
#ifndef EXAMRECORDMANAGER_H
#define EXAMRECORDMANAGER_H
#include "Common.h"
#include <QList>

class DBCONTROL_EXPORT ExamRecordManager {
public:
	static ExamRecordManager* GetInstance();

	const QList<ExamRecord>& getExamRecordList() const;

	// 新增
	bool addRecord(ExamRecord& er);

	// 更新
	bool updateRecord(const ExamRecord& er);

	// 删除
	bool deleteRecord(int recordId);

	// 刷新DB
	bool reloadFromDB();

	// 通过ID获取
	const ExamRecord* getRecordById(int recordId) const;

	// 根据exam_id获取对应的ExamRecord列表
	QList<ExamRecord> getRecordsByExamId(int exam_id) const;

	// 根据record_index获取记录
	const ExamRecord* getRecordByIndex(int record_index) const;

	// 根据exam_id和record_index获取记录
	const ExamRecord* getRecordByExamIdAndIndex(int exam_id, int record_index) const;

	// 判断是否存在指定exam_id和record_index的记录
	bool hasRecordByExamIdAndIndex(int exam_id, int record_index) const;

	// 获取所有记录（返回副本，用于迁移操作）
	QList<ExamRecord> getAllRecords() const;

	// 获取最旧的N条记录（按exam_time排序）
	QList<ExamRecord> getOldestRecords(int count) const;

	// 根据具体日期获取记录
	QList<ExamRecord> getDayRecords(const QDate& date) const;

	// 根据时间范围获取记录
	QList<ExamRecord> getRecordsByDateRange(const QDateTime& startTime, const QDateTime& endTime) const;

	// 根据路径前缀获取记录（用于区分主路径和备份路径）
	QList<ExamRecord> getRecordsByPathPrefix(const QString& pathPrefix) const;

	// 获取指定路径下的记录总数
	int getRecordCountByPathPrefix(const QString& pathPrefix) const;

	// 获取指定路径下所有记录的总文件大小（遍历文件系统）
	qint64 getTotalFileSizeByPathPrefix(const QString& pathPrefix) const;

	int getMaxRecordIndexByExamId(int exam_id) const;

	// ========== 迁移相关方法 ==========
	// 获取所有未迁移的记录
	QList<ExamRecord> getNotMigratedRecords() const;

	// 获取所有未迁移记录的ID列表
	QList<int> getUnmigratedRecords() const;

	// 获取所有已迁移的记录
	QList<ExamRecord> getMigratedRecords() const;

	// 获取指定迁移状态的记录列表
	QList<ExamRecord> getRecordsByMigrationStatus(int status) const;

	// 获取指定迁移状态的记录数量
	int getRecordCountByMigrationStatus(int status) const;

	// 更新记录的迁移状态
	bool updateMigrationStatus(int recordId, int status);

	// 批量更新迁移状态
	bool batchUpdateMigrationStatus(const QList<int>& recordIds, int status);

	// ========== 备注相关方法 ==========
	// 更新指定记录的备注
	bool updateComment(int recordId, const QString& comment);

	// 获取指定记录的备注
	QString getComment(int recordId) const;

	// 根据备注内容搜索记录
	QList<ExamRecord> searchByComment(const QString& keyword) const;

	// ========== is_fixed相关方法 ==========
	// 获取指定记录的is_fixed状态
	int getIsFixed(int recordId) const;

	// 更新指定记录的is_fixed状态
	bool updateIsFixed(int recordId, bool isFixed);
	bool updateScanPicOffSetInfo(int recordId, const std::vector<double> v);
private:
	ExamRecordManager();
	QList<ExamRecord> m_recordList;

private:
	// 计算目录大小
	qint64 calculateDirectorySize(const QString& dirPath) const;
};
#endif // EXAMRECORDMANAGER_H