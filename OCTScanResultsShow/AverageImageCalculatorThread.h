#pragma once

#ifndef __AVERAGEIMAGECALCULATORTHREAD__
#define __AVERAGEIMAGECALCULATORTHREAD__

#include <QThread>
#include <QPixmap>
#include <QString>
#include <QMutex>
#include <QWaitCondition>
#include <QQueue>
#include <QList>
#include <deque>              
#include <opencv2/core.hpp>   

// 平均图像计算任务结构
struct AverageImageTask
{
	int processedIndex;				// 处理后的图像索引
	int averageWindowSize;			// 平均窗口大小
	QList<int> originalIndices;		// 原始图像索引列表
	QString recordPath;				// 记录路径
	QStringList sortedFileList;		// 排序后的文件列表
	bool canceled;					// 是否已取消

	AverageImageTask() : processedIndex(-1), averageWindowSize(3), canceled(false) {}
};


cv::Mat scanFuseImagesPhaseAligned(const std::deque < cv::Mat > &images);
cv::Mat scanFuseImagesPhaseAlignedGauss(const std::deque < cv::Mat > &images, int& validCount);
// 异步平均图像计算线程
class AverageImageCalculatorThread : public QThread
{
	Q_OBJECT

public:
	AverageImageCalculatorThread(QObject* parent = nullptr);
	~AverageImageCalculatorThread();

	// 添加计算任务
	void addTask(int processedIndex, int averageWindowSize,
		const QList<int>& originalIndices, const QString& recordPath,
		const QStringList& sortedFileList);

	// 清空任务队列
	void clearTasks();

	// 停止线程
	void stopThread();

signals:
	// 平均图像计算完成信号
	void averageImageCalculated(int processedIndex, const QPixmap& pixmap);

	// 计算失败信号
	void calculationFailed(int processedIndex);

protected:
	void run() override;

private:
	QQueue<AverageImageTask> m_taskQueue;
	QMutex m_mutex;
	QWaitCondition m_condition;
	bool m_stopped;

	// 计算平均图像
	QPixmap calculateAverageImage(const AverageImageTask& task);
	QPixmap calculateAverageImageNew(const AverageImageTask& task, int flag);
};

#endif // __AVERAGEIMAGECALCULATORTHREAD__