#include "AlignmentThread.h"
#include "../ImageProcess/Registrator.h"
//#include "../ImageProcess/VolumeProjection.h"
#include "../QtCommon/XmlCfgRecord.h"

#include <QDir>
#include <QDirIterator>
#include <QDomDocument>
#include <QCoreApplication>
#include <QProcess>
#include <opencv2/opencv.hpp>

AlignmentThread::FileCleaner::FileCleaner(const QString& path, AlignmentThread* parent)
    : m_path(path), m_parent(parent)
{
}

AlignmentThread::FileCleaner::~FileCleaner()
{
    if (m_needCleanup && m_parent) {
        try {
            m_parent->cleanupIncompleteData(m_partialCleanup);
        }
        catch (...) {

        }
    }
}

AlignmentThread::AlignmentThread()
    : m_StopRequested(0)
    , m_IsRunning(0)
{
    try {
        p_Registrator = std::make_unique<Registrator>();
    }
    catch (const std::exception& e) {
        throw AlignmentException(QString("Registrator初始化失败: %1").arg(e.what()));
    }
}

AlignmentThread::~AlignmentThread()
{
    SafeStop(3000);
}

void AlignmentThread::SafeStop(int timeoutMs)
{
    if (isRunning()) {
        RequestStop();
        if (!wait(timeoutMs)) {
            emit signalProcessLog("警告：线程无法正常停止，强制终止可能造成数据不一致");
        }
    }
}

void AlignmentThread::RequestStop()
{
    m_StopRequested.storeRelaxed(1);
    emit signalProcessLog("用户请求停止对齐操作...");
}

bool AlignmentThread::IsStopped() const
{
    return m_StopRequested.loadRelaxed() == 1;
}

void AlignmentThread::SetOriginPath(const QString& path)
{
    // 运行状态检查
    if (m_IsRunning.loadRelaxed()) {
        throw AlignmentException("线程运行中不能修改路径");
    }
    m_oriPath = path;
}

void AlignmentThread::SetExamRecord(const ExamRecord& record)
{
    // 运行状态检查
    if (m_IsRunning.loadRelaxed()) {
        throw AlignmentException("线程运行中不能修改记录");
    }
    m_Record = record;
    m_oriPath = record.original_file_path;
}

// 清理方法，增加部分清理支持
void AlignmentThread::cleanupIncompleteData(bool partialCleanup)
{
    emit signalProcessLog("开始清理未完成的对齐数据...");

    auto outPath = m_oriPath + "/calibrat3D";
    auto outDenoPath = m_oriPath + "/denoising";

    int totalDeleted = 0;
    int errorCount = 0;  // 错误计数

    // Lambda函数封装文件清理逻辑
    auto safeRemoveFiles = [&](const QString& dirPath, const QString& desc) {
        QDir dir(dirPath);
        if (!dir.exists()) {
            emit signalProcessLog(QString("%1目录不存在，跳过清理").arg(desc));
            return;
        }

        QStringList files = dir.entryList(QStringList() << "*.tiff", QDir::Files);
        int fileCount = files.count();

        if (fileCount > 0) {
            emit signalProcessLog(QString("清理%1，发现 %2 个.tiff文件").arg(desc).arg(fileCount));

            int deletedCount = 0;
            for (const QString& fileName : files) {
                if (IsStopped()) {
                    emit signalProcessLog("清理操作被用户中断");
                    return;
                }

                QString filePath = dirPath + "/" + fileName;
                QFile file(filePath);

                if (file.remove()) {
                    deletedCount++;
                }
                else {
                    errorCount++;  // 错误处理
                    emit signalProcessLog(QString("警告：无法删除文件 %1").arg(filePath));
                }

                // 让出CPU，避免长时间占用
                QThread::msleep(1);
            }

            totalDeleted += deletedCount;
            emit signalProcessLog(QString("%1: 已删除 %2/%3 个文件").arg(desc).arg(deletedCount).arg(fileCount));
        }
        };

    // 根据清理模式决定清理范围
    if (!partialCleanup) {
        safeRemoveFiles(outPath, "calibrat3D文件夹");
        safeRemoveFiles(outDenoPath, "denoising文件夹");
    }
    else {
        // 部分清理逻辑
        QString actualOutPath = m_oriPath + "/calibrat3D";
        safeRemoveFiles(actualOutPath, "当前对齐输出文件夹");
    }

    // 详细的清理结果报告
    if (errorCount > 0) {
        emit signalProcessLog(QString("清理完成，共删除 %1 个文件，%2 个错误").arg(totalDeleted).arg(errorCount));
    }
    else if (totalDeleted > 0) {
        emit signalProcessLog(QString("清理完成，共删除 %1 个文件").arg(totalDeleted));
    }
    else {
        emit signalProcessLog("没有需要清理的对齐数据");
    }
}

// 安全的清理包装方法
void AlignmentThread::safeCleanup()
{
    try {
        cleanupIncompleteData();
    }
    catch (const std::exception& e) {
        emit signalProcessLog(QString("清理过程中发生错误: %1").arg(e.what()));
    }
    catch (...) {
        emit signalProcessLog("清理过程中发生未知错误");
    }
}

// 路径检查方法
bool AlignmentThread::checkPathsAndDirectories()
{
    emit signalProcessLog("检查路径和目录...");

    if (m_oriPath.isEmpty()) {
        throw AlignmentException("原始路径为空");
    }

    QDir oriDir(m_oriPath);
    if (!oriDir.exists()) {
        throw AlignmentException(QString("原始路径不存在: %1").arg(m_oriPath));
    }

    auto path = m_oriPath + "/original";
    QDir originalDir(path);
    if (!originalDir.exists()) {
        throw AlignmentException(QString("original目录不存在: %1").arg(path));
    }

    // 输出目录自动创建
    auto outPath = m_oriPath + "/calibrat3D";
    auto outDenoPath = m_oriPath + "/denoising";

    QDir outDir(outPath);
    if (!outDir.exists()) {
        if (!outDir.mkpath(".")) {
            throw AlignmentException(QString("无法创建输出目录: %1").arg(outPath));
        }
    }

    QDir outDenoDir(outDenoPath);
    if (!outDenoDir.exists()) {
        if (!outDenoDir.mkpath(".")) {
            emit signalProcessLog(QString("警告：无法创建去噪输出目录: %1").arg(outDenoPath));
        }
    }

    return true;
}

// 图像统计方法
std::pair<int, int> AlignmentThread::countImages()
{
    emit signalProcessLog("正在统计图像数量...");

    auto path = m_oriPath + "/original";
    auto denoisingPath = m_oriPath + "/denoising";

    int originalImagesCount = 0;
    QDirIterator originalIt(path, QStringList() << "*.tiff", QDir::Files | QDir::NoDotAndDotDot);
    while (originalIt.hasNext()) {
        originalIt.next();
        if (!originalIt.fileName().contains("10086.tiff")) {
            originalImagesCount++;
        }

        // 密集的中断检查
        if (IsStopped()) throw AlignmentException("操作被用户取消");
    }

    int denoisedImagesCount = 0;
    QDir denoisingDir(denoisingPath);
    if (denoisingDir.exists()) {
        QDirIterator denoiseIt(denoisingPath, QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);
        while (denoiseIt.hasNext()) {
            denoiseIt.next();
            if (!denoiseIt.fileName().contains("10086.tiff")) {
                denoisedImagesCount++;
            }

            if (IsStopped()) throw AlignmentException("操作被用户取消");
        }
    }

    return { originalImagesCount, denoisedImagesCount };
}

// 图像源决策方法
std::pair<bool, QString> AlignmentThread::decideImageSource(int originalCount, int denoisedCount)
{
    emit signalProcessLog(QString("原始图像数量：%1 张").arg(originalCount));

    auto denoisingPath = m_oriPath + "/denoising";
    QDir denoisingDir(denoisingPath);
    bool denoisingDirExists = denoisingDir.exists();

    if (denoisingDirExists) {
        emit signalProcessLog(QString("去噪图像数量：%1 张").arg(denoisedCount));
    }

    bool useDenoisedImages = (denoisingDirExists && (denoisedCount > 0) &&
        (originalCount - denoisedCount < 4));

    auto actualPath = useDenoisedImages ? denoisingPath : (m_oriPath + "/original");

    emit signalProcessLog(useDenoisedImages ? "使用去噪后的图像进行对齐" : "使用原始图像进行对齐");

    return { useDenoisedImages, actualPath };
}

// 图像加载方法
std::pair<std::vector<cv::Mat>, std::vector<QString>>AlignmentThread::loadImages(const QString& path, int totalCount)
{
    emit signalProcessLog("开始读取图像到内存...");

    std::vector<cv::Mat> InAlignMatVec;
    std::vector<QString> OutPathVec;

    // 预分配空间提高性能
    InAlignMatVec.reserve(totalCount + 10);
    OutPathVec.reserve(totalCount + 10);

    auto actualOutPath = path.contains("denoising") ? (m_oriPath + "/denoising") : (m_oriPath + "/calibrat3D");

    QDirIterator it(path, QStringList() << "*.tiff", QDir::Files, QDirIterator::Subdirectories);
    int loadedCount = 0;

    while (it.hasNext()) {
        if (IsStopped()) throw AlignmentException("图像加载被用户取消");

        it.next();
        const QString& fileName = it.fileName();

        if (fileName.contains("10086.tiff"))
            continue;

        const QString& cvPath = it.filePath();
        const QString& cvOutPath = actualOutPath + "/" + fileName;

        // 文件安全检查
        QFileInfo fileInfo(cvPath);
        if (fileInfo.size() == 0) {
            emit signalProcessLog(QString("警告：跳过空文件 %1").arg(fileName));
            continue;
        }

        if (fileInfo.size() > 100 * 1024 * 1024) { // 100MB限制
            emit signalProcessLog(QString("警告：文件过大，跳过 %1").arg(fileName));
            continue;
        }

        try {
            const char* pathCStr = cvPath.toLocal8Bit().constData();
            cv::Mat InAlignMat = cv::imread(pathCStr, cv::IMREAD_GRAYSCALE);

            if (!InAlignMat.empty()) {
                InAlignMatVec.push_back(InAlignMat);
                OutPathVec.push_back(cvOutPath);
                loadedCount++;

                if (loadedCount % 20 == 0 || loadedCount == totalCount) {
                    emit signalProcessLog(QString("读取进度：%1/%2").arg(loadedCount).arg(totalCount));
                    double loadProgress = 20.0 + (static_cast<double>(loadedCount) / totalCount) * 20.0;
                    emit signalAlignmentProgress(loadProgress);
                }
            }
            else {
                emit signalProcessLog(QString("警告：无法读取图像 %1").arg(fileName));
            }
        }
        catch (const cv::Exception& e) {
            // OpenCV特定异常处理
            emit signalProcessLog(QString("OpenCV错误读取 %1: %2").arg(fileName).arg(e.what()));
        }
        catch (...) {
            emit signalProcessLog(QString("未知错误读取图像 %1").arg(fileName));
        }

        // 定期处理事件，保持响应性
        if (loadedCount % 10 == 0) {
            QCoreApplication::processEvents();
        }
    }

    if (InAlignMatVec.empty()) {
        throw AlignmentException("没有找到有效的图像文件");
    }

    emit signalProcessLog(QString("图像读取完成，共读取 %1 张有效图像").arg(InAlignMatVec.size()));
    return { InAlignMatVec, OutPathVec };
}

// 对齐处理方法
void AlignmentThread::processAlignment(const std::vector<cv::Mat>& inputImages,
    const std::vector<QString>& outputPaths,
    const QString& outputDir)
{
    if (IsStopped()) throw AlignmentException("对齐处理被用户取消");

    emit signalProcessLog("正在执行相位相关对齐算法（可能需要较长时间）...");
    emit signalAlignmentProgress(55.0);

    // 空指针检查
    if (!p_Registrator) {
        throw AlignmentException("对齐处理器未正确初始化");
    }

    std::vector<cv::Mat> ResAlignMatVec;
    try {
        ResAlignMatVec = p_Registrator->alignImageSequence_phase(inputImages, 2, nullptr);
    }
    catch (const std::exception& e) {
        throw AlignmentException(QString("对齐算法执行失败: %1").arg(e.what()));
    }

    // 结果验证
    if (ResAlignMatVec.size() != inputImages.size()) {
        throw AlignmentException(QString("对齐结果数量不匹配: 输入%1张, 输出%2张")
            .arg(inputImages.size()).arg(ResAlignMatVec.size()));
    }

    emit signalProcessLog(QString("对齐计算完成，共对齐 %1 张图像").arg(ResAlignMatVec.size()));
    emit signalAlignmentProgress(75.0);

    saveAlignedImages(ResAlignMatVec, outputPaths);
}

// 图像保存方法
void AlignmentThread::saveAlignedImages(const std::vector<cv::Mat>& images,
    const std::vector<QString>& paths)
{
    emit signalProcessLog("正在保存对齐后的图像...");

    int savedCount = 0;
    int totalToSave = images.size();
    int errorCount = 0;

    for (size_t i = 0; i < images.size(); i++) {
        if (IsStopped()) {
            throw AlignmentException(QString("保存操作被用户取消，已保存 %1/%2 张图像").arg(savedCount).arg(totalToSave));
        }

        try {
            QFileInfo fileInfo(paths[i]);
            QDir dir = fileInfo.absoluteDir();
            if (!dir.exists()) {
                if (!dir.mkpath(".")) {
                    emit signalProcessLog(QString("警告：无法创建目录 %1").arg(dir.absolutePath()));
                    errorCount++;
                    continue;
                }
            }

            if (cv::imwrite(paths[i].toStdString(), images[i])) {
                savedCount++;
            }
            else {
                errorCount++;
                emit signalProcessLog(QString("警告：保存失败 %1").arg(paths[i]));
            }
        }
        catch (const cv::Exception& e) {
            errorCount++;
            emit signalProcessLog(QString("OpenCV错误保存 %1: %2").arg(paths[i]).arg(e.what()));
        }
        catch (...) {
            errorCount++;
            emit signalProcessLog(QString("未知错误保存图像 %1").arg(paths[i]));
        }

        if (savedCount % 20 == 0 || savedCount + errorCount == totalToSave) {
            emit signalProcessLog(QString("保存进度：%1/%2，错误：%3").arg(savedCount).arg(totalToSave).arg(errorCount));
            double saveProgress = 85.0 + (static_cast<double>(savedCount) / totalToSave) * 15.0;
            emit signalAlignmentProgress(saveProgress);
        }

        if (savedCount % 10 == 0) {
            QCoreApplication::processEvents();
        }
    }

    if (errorCount > 0) {
        emit signalProcessLog(QString("保存完成：成功%1个，失败%2个").arg(savedCount).arg(errorCount));
    }
    else {
        emit signalProcessLog(QString("所有%1张图像保存成功").arg(savedCount));
    }
}

void AlignmentThread::run()
{
    m_IsRunning.storeRelaxed(1);  
    m_StopRequested.storeRelaxed(0);

    FileCleaner cleaner(m_oriPath, this);

    try {
        emit signalProcessLog("==========开始图像对齐处理==========");
        emit signalAlignmentProgress(0.0);

        // 步骤1: 初始化和路径检查
        if (IsStopped()) throw AlignmentException("操作被用户取消");
        checkPathsAndDirectories();
        emit signalAlignmentProgress(5.0);

        // 步骤2: 统计图像数量
        if (IsStopped()) throw AlignmentException("操作被用户取消");
        auto [originalCount, denoisedCount] = countImages();
        emit signalAlignmentProgress(10.0);

        // 步骤3: 检查是否已对齐
        QDomDocument doc;
        if (!XmlCfgRecord::GetDomDoc("../conf/System.xml", doc)) {
            throw AlignmentException("无法读取系统配置文件");
        }

        auto IsAlign = XmlCfgRecord::GetCfgParaFromNodeInt(doc, "MatAlign");
        auto [useDenoised, actualPath] = decideImageSource(originalCount, denoisedCount);

        auto actualOutPath = useDenoised ? (m_oriPath + "/denoising") : (m_oriPath + "/calibrat3D");
        QDir outDir(actualOutPath);

        if (IsAlign == 0 || !outDir.exists() || outDir.entryList(QStringList() << "*.tiff").isEmpty()) {
            // 需要执行对齐

            // 步骤4: 加载图像
            int totalCount = useDenoised ? denoisedCount : originalCount;
            auto [images, paths] = loadImages(actualPath, totalCount);
            emit signalAlignmentProgress(40.0);

            // 步骤5: 执行对齐
            processAlignment(images, paths, actualOutPath);

            cleaner.disableCleanup();

        }
        else {
            emit signalProcessLog("检测到已存在对齐后的图像，跳过对齐步骤");
        }

        emit signalAlignmentProgress(100.0);
        emit signalProcessLog("==========图像对齐处理完成==========");
        emit signalAlignmentFinished();

    }
    catch (const AlignmentException& e) {
        emit signalProcessLog(QString("错误: %1").arg(e.what()));
        emit signalAlignmentError(e.what());

        if (IsStopped()) {
            emit signalProcessLog("操作被用户取消");
        }

    }
    catch (const std::exception& e) {
        QString errorMsg = QString("系统错误: %1").arg(e.what());
        emit signalProcessLog(errorMsg);
        emit signalAlignmentError(errorMsg);

    }
    catch (...) {
        QString errorMsg = "发生未知错误";
        emit signalProcessLog(errorMsg);
        emit signalAlignmentError(errorMsg);
    }

    m_IsRunning.storeRelaxed(0);
}