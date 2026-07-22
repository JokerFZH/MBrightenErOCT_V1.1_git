#include "AverageImageCalculatorThread.h"
#include <QImage>
#include <QDebug>
//#include <windows.h>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
#include <fstream>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>

static log4cplus::Logger g_octLogger = log4cplus::Logger::getInstance(LOG4CPLUS_TEXT("log"));

AverageImageCalculatorThread::AverageImageCalculatorThread(QObject* parent)
	: QThread(parent)
	, m_stopped(false)
{
}

AverageImageCalculatorThread::~AverageImageCalculatorThread()
{
	stopThread();
	wait();
}

void AverageImageCalculatorThread::addTask(int processedIndex, int averageWindowSize,
	const QList<int>& originalIndices, const QString& recordPath,
	const QStringList& sortedFileList)
{
	QMutexLocker locker(&m_mutex);

	AverageImageTask task;
	task.processedIndex = processedIndex;
	task.averageWindowSize = averageWindowSize;
	task.originalIndices = originalIndices;
	task.recordPath = recordPath;
	task.sortedFileList = sortedFileList;
	task.canceled = false;

	m_taskQueue.enqueue(task);
	m_condition.wakeOne();
}

void AverageImageCalculatorThread::clearTasks()
{
	QMutexLocker locker(&m_mutex);

	// 将所有任务标记为已取消
	for (int i = 0; i < m_taskQueue.size(); ++i)
	{
		m_taskQueue[i].canceled = true;
	}

	// 清空队列
	m_taskQueue.clear();
}

void AverageImageCalculatorThread::stopThread()
{
	m_mutex.lock();
	m_stopped = true;
	m_condition.wakeOne();
	m_mutex.unlock();
}

bool avgReadMode(std::string filename, int& mode)
{
	std::ifstream file(filename);
	if (!file.is_open()) {
		return false;
	}

	if (file >> mode) {
		return true;
	}
	else {
		return false;
	}
}

void AverageImageCalculatorThread::run()
{
	while (!m_stopped)
	{
		m_mutex.lock();

		// 等待任务
		while (m_taskQueue.isEmpty() && !m_stopped)
		{
			m_condition.wait(&m_mutex);
		}

		if (m_stopped)
		{
			m_mutex.unlock();
			break;
		}

		// 取出任务
		AverageImageTask task = m_taskQueue.dequeue();
		m_mutex.unlock();

		// 检查是否已取消
		if (task.canceled)
		{
			continue;
		}
		QPixmap pixmap;

		// 计算平均图像
		int flag = 1;
		avgReadMode("c:\\tmp\\avgmode.txt", flag);
		//clock_t start = clock();
		if (flag > 0) {
			pixmap = calculateAverageImageNew(task, flag);
		}
		else {
			pixmap = calculateAverageImage(task);
		}
		//LOG4CPLUS_INFO(g_octLogger, "avg time：" << clock() - start << " mode:" << flag << " size:" << task.originalIndices.size() << " idx:" << task.processedIndex);

		if (!pixmap.isNull())
		{
			emit averageImageCalculated(task.processedIndex, pixmap);
		}
		else
		{
			emit calculationFailed(task.processedIndex);
		}
	}
}

cv::Mat scanFuseImagesPhaseAligned(const std::deque<cv::Mat>& images)
{
	//size_t start = clock();

	if (images.empty()) {
		return cv::Mat();
	}
	// ---------- 基本信息 ----------
	const cv::Mat& ref = images[0];
	cv::Size size = ref.size();
	int channels = ref.channels();
	int type = ref.type();



	// ---------- 参考帧（32F） ----------
	cv::Mat ref32;
	ref.convertTo(ref32, CV_32F);

	// ---------- Hanning 窗 ----------
	cv::Mat hann;
	cv::createHanningWindow(hann, size, CV_32F);

	// ---------- 累加器 ----------
	cv::Mat acc = cv::Mat::zeros(size, CV_32FC(channels));
	//cv::Mat maxImg;
	bool isFirst = true;
	int validCount = 0;
	//LARGE_INTEGER freq, start, mid, end;
	//QueryPerformanceFrequency(&freq);
	
	// ---------- 遍历帧 ----------
	for (size_t i = 0; i < images.size(); ++i)
	{
		cv::Mat img32;
		images[i].convertTo(img32, CV_32F);

		cv::Mat aligned = img32;

		// ---------- phaseCorrelate 对齐（跳过参考帧） ----------
		if (i > 0)
		{
			//QueryPerformanceCounter(&start);
			cv::Point2d shift =
				cv::phaseCorrelate(ref32.mul(hann), img32.mul(hann));
			//QueryPerformanceCounter(&mid);

			// ---------- 位移筛选（防错帧） ----------
			if (std::abs(shift.x) > 20 || std::abs(shift.y) > 20) {
				continue;   // 丢弃异常帧
			}

			cv::Mat M = (cv::Mat_<double>(2, 3) <<
				1, 0, -shift.x,
				0, 1, -shift.y);

			cv::warpAffine(img32, aligned, M, size,
				cv::INTER_LINEAR, cv::BORDER_REFLECT101);
			//QueryPerformanceCounter(&end);

			//double time_use1 = (double)(mid.QuadPart - start.QuadPart) / freq.QuadPart;
			//double time_use2 = (double)(end.QuadPart - mid.QuadPart) / freq.QuadPart;

//			LOG4CPLUS_INFO(g_octLogger, "shift x：" << shift.x << " y:" << shift.y << " 1time:" << time_use1 << " 2:" << time_use2);
		}

		// ---------- 累加 ----------
		acc += aligned;
		++validCount;

		// ---------- max ----------
		//if (isFirst) {
		//	maxImg = aligned.clone();
		//	isFirst = false;
		//}
		//else {
		//	cv::max(maxImg, aligned, maxImg);
		//}
	}

	if (validCount < 2) {
		//return cv::Mat();
	}

	// ---------- 平均 ----------
	acc /= static_cast<float>(validCount);

	// ---------- avg + max 融合 ----------
	cv::Mat result;
	//cv::addWeighted(acc, 0.35f, maxImg, 0.65f, 0.0, result);
	//result.convertTo(result, type);
	acc.convertTo(result, type);
	//LOG4CPLUS_DEBUG(g_octLogger, "avg time：" << clock()-start);
	return result;
}

cv::Mat scanFuseImagesPhaseAlignedGauss(const std::deque<cv::Mat>& images, int& validCount)
{
	if (images.empty()) {
		return cv::Mat();
	}

	// ---------- 基本信息 ----------
	const cv::Mat& ref = images[0];
	cv::Size size = ref.size();
	int channels = ref.channels();
	int type = ref.type();



	// ---------- 参考帧（32F） ----------
	cv::Mat ref32;
	ref.convertTo(ref32, CV_32F);

	// ---------- Hanning 窗 ----------
	cv::Mat hann;
	cv::createHanningWindow(hann, size, CV_32F);

	// ---------- 累加器 ----------
	cv::Mat acc = cv::Mat::zeros(size, CV_32FC(channels));
	cv::Mat maxImg;
	bool isFirst = true;
	validCount = 0;

	// ---------- 遍历帧 ----------
	for (size_t i = 0; i < images.size(); ++i)
	{
		cv::Mat img32;
		images[i].convertTo(img32, CV_32F);

		cv::Mat aligned = img32;

		// ---------- phaseCorrelate 对齐（跳过参考帧） ----------
		if (i > 0)
		{
			cv::Point2d shift =
				cv::phaseCorrelate(ref32.mul(hann), img32.mul(hann));

			// ---------- 位移筛选（防错帧） ----------
			if (std::abs(shift.x) > 20 || std::abs(shift.y) > 20) {
				continue;   // 丢弃异常帧
			}

			cv::Mat M = (cv::Mat_<double>(2, 3) <<
				1, 0, -shift.x,
				0, 1, -shift.y);

			cv::warpAffine(img32, aligned, M, size,
				cv::INTER_LINEAR, cv::BORDER_REFLECT101);
		}

		// ---------- 累加 ----------
		acc += aligned;
		++validCount;

		// ---------- max ----------
		if (isFirst) {
			maxImg = aligned.clone();
			isFirst = false;
		}
		else {
			cv::max(maxImg, aligned, maxImg);
		}
	}

	if (validCount == 0) {
		return cv::Mat();
	}

	// ---------- 平均 ----------
	acc /= static_cast<float>(validCount);

	// ---------- avg + max 融合 ----------
	cv::Mat result;
	cv::addWeighted(acc, 0.1f, maxImg, 0.9f, 0.0, result);//0.35,0.65
	cv::Mat resultBlurred;
	// 参数解释：
	// ksize - 高斯核大小，必须为奇数，例如 3x3, 5x5
	// sigmaX - X方向标准差，0表示根据核自动计算
	cv::GaussianBlur(result, resultBlurred, cv::Size(3, 3), 0);
	// 如果需要覆盖原 result
	result = resultBlurred;

	result.convertTo(result, type);
	return result;
}

QPixmap AverageImageCalculatorThread::calculateAverageImageNew(const AverageImageTask& task, int flag)
{
	if (task.originalIndices.isEmpty())
		return QPixmap();

	std::deque<cv::Mat> images;

	// 加载所有原始图像
	for (int idx : task.originalIndices)
	{
		if (idx < 0 || idx >= task.sortedFileList.size())
			continue;

		QString imagePath = task.recordPath + "/" + task.sortedFileList[idx];
		QImage qimg(imagePath);
		if (qimg.isNull())
			continue;

		// 转换为灰度图
		if (qimg.format() != QImage::Format_Grayscale8)
		{
			qimg = qimg.convertToFormat(QImage::Format_Grayscale8);
		}

		// 转换为cv::Mat
		cv::Mat mat(qimg.height(), qimg.width(), CV_8UC1,
			(void*)qimg.constBits(), qimg.bytesPerLine());

		if (!mat.empty())
		{
			images.push_back(mat.clone());  // 深拷贝
		}
	}

	if (images.empty())
		return QPixmap();

	// 检查所有图像尺寸是否一致
	cv::Size firstSize = images[0].size();
	for (const auto& img : images)
	{
		if (img.size() != firstSize)
		{
			qWarning() << "Image sizes don't match, cannot average";
			return QPixmap();
		}
	}
	int validCount;
	cv::Mat result;
	if (flag == 1)
		result = scanFuseImagesPhaseAligned(images);
	else
		result = scanFuseImagesPhaseAlignedGauss(images, validCount);


	// 转换为QPixmap
	QImage qimg(result.data, result.cols, result.rows, result.step, QImage::Format_Grayscale8);
	qimg = qimg.copy();  // 深拷贝

	return QPixmap::fromImage(qimg);
}

QPixmap AverageImageCalculatorThread::calculateAverageImage(const AverageImageTask& task)
{
	if (task.originalIndices.isEmpty())
		return QPixmap();

	std::vector<cv::Mat> images;

	// 加载所有原始图像
	for (int idx : task.originalIndices)
	{
		if (idx < 0 || idx >= task.sortedFileList.size())
			continue;

		QString imagePath = task.recordPath + "/" + task.sortedFileList[idx];
		QImage qimg(imagePath);
		if (qimg.isNull())
			continue;

		// 转换为灰度图
		if (qimg.format() != QImage::Format_Grayscale8)
		{
			qimg = qimg.convertToFormat(QImage::Format_Grayscale8);
		}

		// 转换为cv::Mat
		cv::Mat mat(qimg.height(), qimg.width(), CV_8UC1,
			(void*)qimg.constBits(), qimg.bytesPerLine());

		if (!mat.empty())
		{
			images.push_back(mat.clone());  // 深拷贝
		}
	}

	if (images.empty())
		return QPixmap();

	// 检查所有图像尺寸是否一致
	cv::Size firstSize = images[0].size();
	for (const auto& img : images)
	{
		if (img.size() != firstSize)
		{
			qWarning() << "Image sizes don't match, cannot average";
			return QPixmap();
		}
	}

	// 计算平均
	cv::Mat sum = cv::Mat::zeros(firstSize, CV_32F);
	for (const auto& img : images)
	{
		cv::Mat floatImg;
		img.convertTo(floatImg, CV_32F);
		sum += floatImg;
	}
	sum /= static_cast<float>(images.size());

	// 转换回8位
	cv::Mat result;
	sum.convertTo(result, CV_8U);

	// 转换为QPixmap
	QImage qimg(result.data, result.cols, result.rows, result.step, QImage::Format_Grayscale8);
	qimg = qimg.copy();  // 深拷贝

	return QPixmap::fromImage(qimg);
}