#include "Show3DModelThread.h"

#include <QDirIterator>
#include <QDir>
#include <QDomDocument>
//#include <QtConcurrent>
#include <thread>
#include <vector>
#include <future>
#include <algorithm>

#include <vtkImageData.h>
#include <vtkSmartPointer.h>
#include <vtkImageImport.h>
#include <vtkImageResample.h>
#include <vtkImageChangeInformation.h>

#include "../3D-Viewer/WaitTimeDialog.h"
#include "../ImageProcess/Registrator.h"
#include "../QtCommon/XmlCfgRecord.h"
#include "../ImageProcess/VolumeProjection.h"
#include <opencv2/opencv.hpp>

Show3DModelThread::Show3DModelThread()
{
	p_Registrator = new Registrator;
	p_AlignHandle = new AlignHandle;
}

Show3DModelThread::~Show3DModelThread()
{
	if (p_Registrator)
	{
		delete p_Registrator;
		p_Registrator = nullptr;
	}

	if (p_AlignHandle)
	{
		delete p_AlignHandle;
		p_AlignHandle = nullptr;
	}
}

void Show3DModelThread::SetOriginPath(const QString & path)
{
	m_oriPath = path;
}

bool Show3DModelThread::GenerateEnfaceFromOriginalImages(const QString& originalPath, const QString& outputPath)
{
	// 检查输入路径是否存在
	QDir dir(originalPath);
	if (!dir.exists())
	{
		qWarning() << "Original image path does not exist:" << originalPath;
		return false;
	}

	// 一：快速收集所有图像文件路径
	QStringList imagePaths;
	QDirIterator it(originalPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);

	while (it.hasNext())
	{
		it.next();
		const QString& fileName = it.fileName();

		if (fileName.contains("10086.tiff"))
			continue;

		imagePaths.append(it.filePath());
	}

	if (imagePaths.isEmpty())
	{
		qWarning() << "No valid images found in:" << originalPath;
		return false;
	}

	qDebug() << "找到" << imagePaths.size() << "张图像，开始并行读取...";

	// 二：并行读取所有图像
	std::vector<std::future<cv::Mat>> futures;
	futures.reserve(imagePaths.size());

	// 启动所有异步任务
	for (const QString& path : imagePaths)
	{
		futures.push_back(std::async(std::launch::async, [path]() -> cv::Mat {
			const char* pathCStr = path.toLocal8Bit().constData();
			return cv::imread(pathCStr, cv::IMREAD_GRAYSCALE);
			}));
	}

	// 三：收集结果并过滤空图像
	std::vector<cv::Mat> imageSequence;
	imageSequence.reserve(imagePaths.size());

	for (auto& future : futures)
	{
		cv::Mat img = future.get();  // 等待并获取结果
		if (!img.empty())
		{
			imageSequence.push_back(std::move(img));
		}
	}

	if (imageSequence.empty())
	{
		qWarning() << "No valid images loaded";
		return false;
	}

	qDebug() << "图像读取完成，共" << imageSequence.size() << "张有效图像，开始生成 enface...";

	// 四：生成 enface 投影
	cv::Mat enface = generateVolumeProjection(imageSequence);

	// 五：保存 enface 图像
	std::string outputPathStr = outputPath.toStdString();
	bool success = cv::imwrite(outputPathStr, enface);

	if (!success)
	{
		qWarning() << "Failed to save enface image to:" << outputPath;
		return false;
	}

	qDebug() << "Enface 图像生成成功:" << outputPath;
	return true;
}

void Show3DModelThread::GetCurrentFixedStatus(int fixStatus)
{
	currentFixedStatus = fixStatus;
}

void Show3DModelThread::run()
{
	auto path = m_oriPath + "/original";
	auto denoisingPath = m_oriPath + "/denoising";
	auto outPath = m_oriPath + "/calibrat3D";
	std::string alignPath = m_oriPath.toUtf8().toStdString() + "/calibrat3D";
	auto outDenoPath = m_oriPath + "/denoising";
	QDirIterator itde(outPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);

	//计算origianl文件夹下图像数量
	int originalImagesCount = 0;
	QDirIterator originalIt(path, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
	while (originalIt.hasNext())
	{
		originalIt.next();
		if (!originalIt.fileName().contains("10086.tiff"))
		{
			originalImagesCount++;
		}
	}

	//如果去噪文件夹下有去噪完成后的图像，计算去噪后的图像数量
	int denoisedImagesCount = 0;
	QDir denoisingDir(denoisingPath);
	bool denoisingDirExists = denoisingDir.exists();
	if (denoisingDirExists)
	{
		//QDirIterator denoiseIt(denoisingPath, QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);
		QDirIterator denoiseIt(denoisingPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
		while (denoiseIt.hasNext())
		{
			denoiseIt.next();
			if (!denoiseIt.fileName().contains("10086.tiff"))
			{
				denoisedImagesCount++;
			}
		}
	}

	//如果去噪后的图像数量和原始图像数量相差数量少于4，则使用去噪后的图像进行3D模型渲染,否则使用原始图像进行3D模型渲染
	//bool useDenoisedImages = denoisingDirExists && (denoisedImagesCount > 0) && (denoisedImagesCount == originalImagesCount);
	bool useDenoisedImages = (denoisingDirExists && (denoisedImagesCount > 0) && (qAbs(originalImagesCount - denoisedImagesCount) < 4));

	// 根据是否使用去噪图像选择输入路径和输出路径
	auto actualPath = useDenoisedImages ? denoisingPath : path;
	auto actualOutPath = useDenoisedImages ? outDenoPath : outPath;
	//auto actualOutPath = outPath;

	QDir octStepFisrt(actualPath + "/999");
	if (octStepFisrt.exists())
	{
		for (int i = 1;i<10;i++)
		{
			auto pathStep = actualPath + "/" + QString::number(i);
			QDir octStep(pathStep);
			if (!octStep.exists()) break;


			//是否对齐以及是否对齐过
			std::vector<cv::Mat> InAlignMatVec;
			std::vector<QString> OutPathVec;
			//QDirIterator it(pathStep, QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);
			QDirIterator it(pathStep, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
			while (it.hasNext())
			{
				it.next();
				if (!it.fileName().contains("10086.tiff"))
				{
					QString cvPath = pathStep + "/" + it.fileName();

					cv::Mat InAlignMat = cv::imread(cvPath.toStdString(), cv::IMREAD_GRAYSCALE);
					InAlignMatVec.push_back(InAlignMat);

					QString cvOutPath = actualOutPath + "/" + it.fileName();
					OutPathVec.push_back(cvOutPath);
				}
			}
			if (InAlignMatVec.size() != 0)
			{
				cv::Mat enface = generateVolumeProjection(InAlignMatVec);
				//cv::imwrite(path.toStdString() + "/" + std::to_string(i) + "enface0.tif", enface);
				cv::imwrite(actualPath.toStdString() + "/" + std::to_string(i) + "enface0.tiff", enface);

				auto ResAlignMatVec = p_Registrator->alignImageSequence_phase(InAlignMatVec, 2, alignPath);

				enface = generateVolumeProjection(ResAlignMatVec);
				//cv::imwrite(path.toStdString() + "/" + std::to_string(i) + "enface1.tif", enface);
				cv::imwrite(actualPath.toStdString() + "/" + std::to_string(i) + "enface1.tiff", enface);
			}
		}

		WaitTimeDialogInstance->CloseWaitTimeDialog();
		return;
	}

	QDomDocument doc;
	XmlCfgRecord::GetDomDoc("../conf/System.xml", doc);
	auto IsAlign = XmlCfgRecord::GetCfgParaFromNodeInt(doc, "MatAlign");
	//QDirIterator itdeNew(outPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
	QDirIterator itdeNew(outPath, QStringList() << "offset_y_inter.bin", QDir::Files | QDir::NoDotAndDotDot);

	if (currentFixedStatus == 1)
	{
		IsAlign = 1;
	}

	if (IsAlign == 0 && !itdeNew.hasNext())
	{
		//是否对齐以及是否对齐过
		std::vector<cv::Mat> InAlignMatVec;
		std::vector<QString> OutPathVec;
		//QDirIterator it(actualPath, QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);
		QDirIterator it(actualPath, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
		while (it.hasNext())
		{
			if (isInterruptionRequested())
			{
				qDebug() << "3D model loading interrupted";
				return;
			}
			it.next();
			const QString& fileName = it.fileName();

			// 1. 提前过滤不需要的文件（避免后续无效操作）
			if (fileName.contains("10086.tiff"))
				continue;

			// 2. 复用路径字符串，减少内存分配
			const QString& cvPath = it.filePath();  // 直接使用迭代器的完整路径，避免手动拼接
			const QString& cvOutPath = actualOutPath + "/" + fileName;

			// 3. 预分配Mat容器空间（减少动态扩容开销）
			if (InAlignMatVec.capacity() <= InAlignMatVec.size())
			{
				InAlignMatVec.reserve(InAlignMatVec.size() + 100);  // 一次多预留100个位置
				OutPathVec.reserve(OutPathVec.size() + 100);
			}

			// 4. 优化图像读取（减少IO开销）
			// 4.1 直接使用C字符串接口，减少string转换
			const char* pathCStr = cvPath.toLocal8Bit().constData();
			cv::Mat InAlignMat = cv::imread(pathCStr, cv::IMREAD_GRAYSCALE);

			// 4.2 提前检查图像是否读取成功（避免无效存储）
			if (!InAlignMat.empty())
			{
				InAlignMatVec.push_back(InAlignMat);
				OutPathVec.push_back(cvOutPath);
			}
		}
		if (InAlignMatVec.size() != 0)
		{
			cv::Mat enface = generateVolumeProjection(InAlignMatVec);
			cv::imwrite(m_oriPath.toStdString() + "/enface0.tiff", enface);

			auto ResAlignMatVec = p_Registrator->alignImageSequence_phase(InAlignMatVec, 2, alignPath);

			enface = generateVolumeProjection(ResAlignMatVec);
			cv::imwrite(m_oriPath.toStdString() + "/enface1.tiff", enface);

			/*for (int i = 0; i < ResAlignMatVec.size(); i++)
			{
				cv::imwrite(OutPathVec[i].toStdString(), ResAlignMatVec[i]);
			}*/
		}
	}
	WaitTimeDialogInstance->SetDialogText(QString::fromLocal8Bit("图像渲染中..."));

	QThread::msleep(20);

	emit signalShow3DModel(m_oriPath, currentFixedStatus);
}
