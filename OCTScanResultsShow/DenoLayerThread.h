#pragma once

#include <QThread>
#include <QAtomicInt>
#include <memory>
#include <vector>
#include <opencv2/opencv.hpp>
#include "../DBControl/Common.h"
#include "../ImageProcess/LayerSegInference.h"
//class LayerSegInference;
class RealTimeDenoised;
class Denoised;
class DenoLayerThread : public QThread
{
	Q_OBJECT

public:
	// 添加explicit，使用正确的大小写
	explicit DenoLayerThread(QObject* parent = nullptr, const ExamRecord& record = ExamRecord());
	~DenoLayerThread();

	// 禁止拷贝构造和赋值操作
	DenoLayerThread(const DenoLayerThread&) = delete;
	DenoLayerThread& operator=(const DenoLayerThread&) = delete;

signals:
	// 去噪
	void signalSetDenoSliderMaxValue(int Value);
	void signalSetCurDenoSliderValue(int Value);
	void signalDenoFinished();
	void signalDenoProgress(double progress);
	void signalDenoProgressWithCount(int progressCount, int totalCount);

	// 分层
	void signalSetLayerSliderMaxValue(int Value);
	void signalSetCurLayerSliderValue(int Value);
	void signalLayerFinished(const std::vector<std::vector<std::vector<int>>>& layerData);
	void signalLayerProgress(double progress);

	// 日志
	void signalProcessLog(const QString& log);

	void signalErrorOccurred(const QString& error);

public:
	//void SetExamRecord(const ExamRecord& record);

	void SetThreadMode(int mode);

	void SetDenoisingRange(int startIndex, int endIndex, int totalCount);

	// isAdmin = 0
	std::vector<std::vector<std::vector<int>>> GetLayerLineDirVec() const;

	//中断控制方法
	void RequestStop();
	bool IsStopped() const;

	void SafeStop(int timeoutMs = 5000);
	// 强制停止
	void EmergencyStop();

protected:
	void run() override;

private:
	void Init();

	// 清理未完成数据方法
	void cleanupIncompleteData();

	void processDenoising();
	void processLayerSegmentation();

	bool safeImageRead(const QString& path, cv::Mat& image);
	bool safeImageWrite(const QString& path, const cv::Mat& image);

	int countImages(const QString& path);

	QString SelectImagePath(const ExamItem examItem, const ExamRecord record) const;

private:
	// 区别去噪和分层
	int m_Mode;

	//std::unique_ptr<LayerSegInference> p_LayerSegInference;
	LayerSegInference* p_LayerSegInference;
	std::unique_ptr<Denoised> p_RealTimeDenoised;

	ExamRecord m_Record;

	// 去噪处理范围
	int m_DenoStartIndex = -1;
	int m_DenoEndIndex = -1;
	int m_DenoTotalCount = -1;

	// 文件夹下面所有文件的分层线
	std::vector<std::vector<std::vector<int>>> m_LayerLineDirVec;

	QAtomicInt m_StopRequested;

	std::atomic<bool> m_SafeTerminationRequested{ false };

	QAtomicInt m_IsRunning;
};