#include "DenoLayerThread.h"

#include <QDir>
#include <QFile>
#include <QElapsedTimer>
#include <QProcess>
#include <QCoreApplication>
#include <vector>

#include "../ImageProcess/RealTimeDenoised.h"
#include "../DBControl/ExamItemManager.h"

#include <opencv2/opencv.hpp>

//#include <log4cplus/logger.h>
//#include <log4cplus/loggingmacros.h>
//#include <log4cplus/configurator.h>
//#include <log4cplus/consoleappender.h>
//#include <log4cplus/layout.h>
//#include <log4cplus/helpers/loglog.h>

//using namespace log4cplus;
//using namespace log4cplus::helpers;

//static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

DenoLayerThread::DenoLayerThread(QObject* parent, const ExamRecord& record)
	: QThread(parent)
	, m_Mode(0)
	, m_StopRequested(0)
	, m_IsRunning(0)
	, p_LayerSegInference(0)
{
	m_Record = record;
	Init();
}

DenoLayerThread::~DenoLayerThread()
{
	if (isRunning()) {
		m_StopRequested.storeRelaxed(1);
		m_SafeTerminationRequested.store(true, std::memory_order_release);

		// 不发射信号，直接停止
		terminate();
		if (!wait(2000)) {
			qWarning() << "DenoLayerThread 强制终止失败";
		}
	}

	// 清理资源，但不发射信号
	try {
		if (p_LayerSegInference) {
			p_LayerSegInference->SafeShutdown();
			delete p_LayerSegInference;
			p_LayerSegInference = nullptr;
		}
		if (p_RealTimeDenoised) {
			p_RealTimeDenoised->SafeShutdown();
		}
		
	}
	catch (...) {
		qWarning() << "清理资源时发生异常";
	}
}

void DenoLayerThread::SafeStop(int timeoutMs)
{
	if (isRunning()) {
		m_SafeTerminationRequested.store(true, std::memory_order_release);
		RequestStop();

		if (!wait(timeoutMs)) {
			emit signalProcessLog("警告：线程停止超时，资源可能未完全释放");
		}
	}

	try {
		if (p_LayerSegInference) {
			p_LayerSegInference->SafeShutdown();
			delete p_LayerSegInference;
			p_LayerSegInference = nullptr;
		}
		if (p_RealTimeDenoised) {
			p_RealTimeDenoised->SafeShutdown();
		}
	}
	catch (...) {
	}
}

void DenoLayerThread::EmergencyStop()
{
	m_StopRequested.storeRelaxed(1);
	m_SafeTerminationRequested.store(true, std::memory_order_release);

	// 强制终止模型推理（如果有相关方法）
	if (p_RealTimeDenoised) {
		p_RealTimeDenoised->SafeShutdown();
		delete p_LayerSegInference;
		p_LayerSegInference = nullptr;
	}
	if (p_LayerSegInference) {
		p_LayerSegInference->SafeShutdown();
	}

	// 不等待，直接退出
	if (isRunning()) {
		terminate();
		wait(1000);  // 短暂等待
	}
}

void DenoLayerThread::run()
{
	m_IsRunning.storeRelaxed(1);
	m_StopRequested.storeRelaxed(0);
	m_SafeTerminationRequested.store(false, std::memory_order_release);

	try {
		emit signalProcessLog("==========开始处理==========");

		if (IsStopped()) {
			emit signalProcessLog("操作在开始前已被取消");
			return;
		}

		if (m_Record.original_file_path.isEmpty()) {
			emit signalProcessLog("错误：原始文件路径为空");
			return;
		}

		// 根据模式调用不同的处理方法
		if (m_Mode == 0) {
			processDenoising();
		}
		else if (m_Mode == 1) {
			processLayerSegmentation();
		}
		else {
			emit signalProcessLog(QString("错误：未知的处理模式: %1").arg(m_Mode));
			return;
		}

		emit signalProcessLog("==========处理完成==========");

	}
	catch (const std::exception& e) {
		QString errorMsg = QString("处理异常: %1").arg(e.what());
		emit signalProcessLog(errorMsg);
		emit signalErrorOccurred(errorMsg);
		cleanupIncompleteData();
	}
	catch (...) {
		QString errorMsg = "发生未知异常";
		emit signalProcessLog(errorMsg);
		emit signalErrorOccurred(errorMsg);
		cleanupIncompleteData();
	}

	m_IsRunning.storeRelaxed(0);
}

void DenoLayerThread::processDenoising()
{
	emit signalProcessLog("开始去噪处理...");
	emit signalDenoProgress(0.0);

	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << m_Record.mode_id;
		return;
	}
	ExamItem itemImage = *itemPtr;
	QString filepath = SelectImagePath(itemImage, m_Record);

	QDir dir(filepath);

	if (!dir.exists()) {
		emit signalProcessLog(QString("错误：目录不存在: %1").arg(filepath));
		return;
	}

	QStringList filters;
	filters << "*.tiff";
	dir.setNameFilters(filters);
	dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);
	dir.setSorting(QDir::Name);

	auto fileList = dir.entryInfoList();
	int fileCount = fileList.count();

	if (fileCount == 0) {
		emit signalProcessLog("错误：没有找到可处理的图像文件");
		return;
	}

	int startIndex = 0;
	int endIndex = fileCount;
	int totalCount = fileCount;
	if (m_DenoStartIndex >= 0 && m_DenoEndIndex >= 0 && m_DenoTotalCount > 0) {
		// 使用指定的处理范围
		startIndex = m_DenoStartIndex;
		endIndex = m_DenoEndIndex;
		totalCount = m_DenoTotalCount;
		emit signalProcessLog(QString("线程处理范围: %1-%2 (共%3张图像)").arg(startIndex).arg(endIndex - 1).arg(endIndex - startIndex));
	}
	else {
		emit signalSetDenoSliderMaxValue(fileCount);
		emit signalProcessLog(QString("共需去噪处理 %1 张图像").arg(fileCount));
	}

	QString outDirpath = m_Record.original_file_path + "/denoising";
	QDir outDir(outDirpath);
	if (!outDir.exists()) {
		if (!outDir.mkpath(".")) {
			emit signalProcessLog(QString("错误：无法创建输出目录: %1").arg(outDirpath));
			return;
		}
	}

	std::vector<QString> fileVec;
	for (int i = startIndex; i < endIndex; i++) {
		fileVec.push_back(filepath + "/" + QString("%1.tiff").arg(i, 4, 10, QLatin1Char('0')));
	}

	int batchSize = 1;
	int totalProcessed = 0;
	int rangeSize = endIndex - startIndex;

	for (int i = 0; i < rangeSize; i += batchSize) {
		if (m_SafeTerminationRequested.load(std::memory_order_acquire) || IsStopped()) {
			emit signalProcessLog("去噪处理被用户取消");
			cleanupIncompleteData();
			return;
		}

		std::vector<cv::Mat> inputImages;
		std::vector<cv::Mat> resultImages;

		// 读取批次图像
		for (int j = 0; j < batchSize && (i + j) < rangeSize; j++) {
			if (IsStopped()) break;
			cv::Mat image = cv::imread(fileVec[i + j].toStdString());
			if (image.empty()) {
				emit signalProcessLog(QString("警告：无法读取图像 %1").arg(fileVec[i + j]));
				continue;
			}
			inputImages.push_back(image);
		}

		if (inputImages.empty()) {
			continue;
		}

		if (!p_RealTimeDenoised) {
			emit signalProcessLog("错误：去噪处理器未初始化");
			return;
		}

		if (IsStopped()) break;

		// 执行去噪
		try {
			p_RealTimeDenoised->RunSession(inputImages, resultImages, batchSize);
		}
		catch (const std::exception& e) {
			if (!IsStopped())
			{
				emit signalProcessLog(QString("去噪处理失败: %1").arg(e.what()));
			}
			return;
		}

		// 保存结果
		for (size_t j = 0; j < resultImages.size(); j++) {
			int actualIndex = startIndex + i + j;
			QString outputPath = outDirpath + "/" + QString("%1.tiff").arg(actualIndex, 4, 10, QLatin1Char('0'));
			cv::Mat resultGray;
			cv::cvtColor(resultImages[j], resultGray, cv::COLOR_BGR2GRAY);

			if (!cv::imwrite(outputPath.toStdString(), resultGray)) {
				emit signalProcessLog(QString("警告：无法保存图像 %1").arg(outputPath));
			}
		}

		totalProcessed += resultImages.size();

		// 更新进度
		double progress = (static_cast<double>(startIndex + totalProcessed) / totalCount) * 100.0;
		progress = std::min(progress, 100.0);

		emit signalSetCurDenoSliderValue(startIndex + totalProcessed);
		emit signalDenoProgress(progress);
		emit signalDenoProgressWithCount(totalProcessed, totalCount);

		// 定期输出日志
		if (totalProcessed % 20 == 0) {
			emit signalProcessLog(QString("去噪进度：%1/%2 (线程范围: %3-%4)").arg(startIndex + totalProcessed).arg(endIndex).arg(startIndex).arg(endIndex - 1));
		}

		if (totalProcessed % 10 == 0) {
			QCoreApplication::processEvents();
		}
	}

	emit signalDenoProgress(100.0);
	emit signalDenoProgressWithCount(totalCount, totalCount);
	emit signalProcessLog(QString("去噪处理完成 (范围: %1-%2)").arg(startIndex).arg(endIndex - 1));
	emit signalDenoFinished();
}

void DenoLayerThread::processLayerSegmentation()
{
	emit signalProcessLog("开始分层处理...");
	emit signalLayerProgress(0.0);

	const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
	if (!itemPtr) {
		qWarning() << "无效的mode_id，无法获取ExamItem：" << m_Record.mode_id;
		return;
	}
	ExamItem itemImage = *itemPtr;
	QString filepath = SelectImagePath(itemImage, m_Record);
	
	int fileCount = countImages(filepath);

	if (fileCount == 0) {
		emit signalProcessLog("错误：没有找到可处理的图像文件");
		return;
	}

	emit signalSetLayerSliderMaxValue(fileCount);
	emit signalProcessLog(QString("共需分层处理 %1 张图像").arg(fileCount));

	m_LayerLineDirVec.clear();
	m_LayerLineDirVec.reserve(fileCount);

	for (int i = 0; i < fileCount; i++) {
		if (m_SafeTerminationRequested.load(std::memory_order_acquire) || IsStopped()) {
			emit signalProcessLog("分层处理被用户取消");
			cleanupIncompleteData();
			return;
		}

		QString path = filepath + "/" + QString("%1.tiff").arg(i, 4, 10, QLatin1Char('0'));
		cv::Mat inputImage = cv::imread(path.toStdString(), cv::IMREAD_GRAYSCALE);

		if (inputImage.empty()) {
			emit signalProcessLog(QString("警告：无法读取图像 %1").arg(path));
			continue;
		}

		if (!p_LayerSegInference) {
			emit signalProcessLog("错误：分层处理器未初始化");
			return;
		}

		cv::Mat resultImage;
		std::vector<std::vector<int>> layerLineVec;

		// 执行分层处理
		try {
			p_LayerSegInference->RunSession(inputImage, layerLineVec, resultImage);
		}
		catch (const std::exception& e) {
			emit signalProcessLog(QString("分层处理失败: %1").arg(e.what()));
			return;
		}

		m_LayerLineDirVec.push_back(layerLineVec);
		emit signalSetCurLayerSliderValue(i + 1);

		// 更新进度
		double progress = (static_cast<double>(i + 1) / fileCount) * 100.0;
		emit signalLayerProgress(progress);

		// 定期输出日志
		if ((i + 1) % 40 == 0) {
			emit signalProcessLog(QString("分层进度：%1/%2").arg(i + 1).arg(fileCount));
		}

		if ((i + 1) % 20 == 0) {
			QCoreApplication::processEvents();
		}
	}

	emit signalLayerProgress(100.0);
	emit signalProcessLog("分层处理完成");
	emit signalLayerFinished(m_LayerLineDirVec);
}

int DenoLayerThread::countImages(const QString& path)
{
	QDir dir(path);
	if (!dir.exists()) {
		return 0;
	}

	QStringList filters;
	filters << "*.tiff";
	dir.setNameFilters(filters);
	dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);

	int count = 0;
	auto fileList = dir.entryInfoList();
	for (const auto& fileInfo : fileList) {
		if (!fileInfo.fileName().contains("10086.tiff")) {
			count++;
		}
	}
	return count;
}

bool DenoLayerThread::safeImageRead(const QString& path, cv::Mat& image)
{
	try {
		image = cv::imread(path.toStdString());
		return !image.empty();
	}
	catch (const std::exception& e) {
		emit signalProcessLog(QString("读取图像失败 %1: %2").arg(path).arg(e.what()));
		return false;
	}
}

bool DenoLayerThread::safeImageWrite(const QString& path, const cv::Mat& image)
{
	try {
		return cv::imwrite(path.toStdString(), image);
	}
	catch (const std::exception& e) {
		emit signalProcessLog(QString("保存图像失败 %1: %2").arg(path).arg(e.what()));
		return false;
	}
}

void DenoLayerThread::Init()
{
	try {
		QString itemName = ExamItemManager::GetInstance()->getNameById(m_Record.mode_id);
		int ModelType = 0;
		if (itemName != "ONH") {
			ModelType = 3;
		}
		else
		{
			ModelType = 2;
		}
		
		p_LayerSegInference = new LayerSegInference(ModelType);
		//p_LayerSegInference = std::make_unique<LayerSegInference>(ModelType);
		std::vector<const char*> p1 = {};
		std::vector<const char*> p2 = {};
		p_RealTimeDenoised = std::make_unique<RealTimeDenoised>(p1, p2, nullptr);
	}
	catch (const std::exception& e) {
		emit signalProcessLog(QString("初始化失败: %1").arg(e.what()));
	}
}

//void DenoLayerThread::SetExamRecord(const ExamRecord& record)
//{
//	m_Record = record;
//}

void DenoLayerThread::SetThreadMode(int mode)
{
	m_Mode = mode;
}

void DenoLayerThread::SetDenoisingRange(int startIndex, int endIndex, int totalCount)
{
	m_DenoStartIndex = startIndex;
	m_DenoEndIndex = endIndex;
	m_DenoTotalCount = totalCount;
}

std::vector<std::vector<std::vector<int>>> DenoLayerThread::GetLayerLineDirVec() const
{
	return m_LayerLineDirVec;
}

void DenoLayerThread::RequestStop()
{
	m_StopRequested.storeRelaxed(1);
	emit signalProcessLog("用户请求停止操作...");
}

bool DenoLayerThread::IsStopped() const
{
	return m_StopRequested.loadRelaxed() == 1;
}

void DenoLayerThread::cleanupIncompleteData()
{
	emit signalProcessLog("开始清理未完成的数据...");

	if (m_Mode == 0) {
		// 清理去噪数据
		const ExamItem* itemPtr = ExamItemManager::GetInstance()->getExamItemById(m_Record.mode_id);
		if (!itemPtr) {
			qWarning() << "无效的mode_id，无法获取ExamItem：" << m_Record.mode_id;
			return;
		}
		ExamItem itemImage = *itemPtr;
		QString denoisingPath = m_Record.original_file_path + "/denoising";
		QDir dir(denoisingPath);

		if (dir.exists()) {
			int deletedCount = 0;
			auto files = dir.entryList(QStringList() << "*.tiff", QDir::Files);

			for (const QString& file : files) {
				if (dir.remove(file)) {
					deletedCount++;
				}
			}

			emit signalProcessLog(QString("清理去噪数据：删除 %1 个文件").arg(deletedCount));
		}
	}
	else if (m_Mode == 1) {
		// 清理分层数据
		QString layerFile = m_Record.original_file_path + "/LayerSeg/layerseg.bin";
		QFile file(layerFile);

		if (file.exists()) {
			if (file.remove()) {
				emit signalProcessLog("已清理分层数据文件");
			}
		}

		// 清理LayerSeg目录
		QString layerSegDir = m_Record.original_file_path + "/LayerSeg";
		QDir dir(layerSegDir);
		if (dir.exists()) {
			dir.removeRecursively();
			dir.mkpath(".");
		}
	}

	emit signalProcessLog("数据清理完成");
}

QString DenoLayerThread::SelectImagePath(const ExamItem examItem, const ExamRecord record) const
{
	if (examItem.mode == "3D" && examItem.bscan_repeat == 3) // OCTA
	{
		return record.original_file_path + "/calibrat3D";
	}
	else if ((examItem.mode == "3D" && examItem.bscan_repeat == 1) || examItem.mode != "3D")
	{
		return record.original_file_path + "/original";
	}
	else
	{
		return record.original_file_path + "/original";
	}
}