#include "DebugTest.h"
#include "Controller.h"
#include <QFileDialog>
#include "CfgPara.h"
#include <QProgressDialog>
#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QtConcurrent/QtConcurrentRun>

#include "../ImageProcess/RealTimeDenoised.h"
#include "../ImageProcess/Denoised.h"
#include "../ImageProcess/ThreeDimDenoised.h"
#include "../ImageProcess/OCTImageCorrection.h"


DebugTest::DebugTest(QWidget* parent)
    : QWidget(parent), m_progressDialog(nullptr), m_cancelRequested(false)
{
    ui.setupUi(this);
    this->setWindowTitle("Expert Application Center");
    //connect(ui.btOCTAPostProRun, &QPushButton::clicked, this, &DebugTest::on_btOCTAPostProRun_clicked);
  //  connect(ui.btOCTAPostProOpen, &QPushButton::clicked, this, &DebugTest::on_btOCTAPostProOpen_clicked);
    for (const auto& m : CfgPara::GetInstance()->m_aimode_items) {
        ui.denoiseItemItems->addItem(QCoreApplication::translate("DebugTestClass", m.name.c_str(), nullptr), m.id);
    }
	if (ui.denoiseItemItems->count() > 3)
		ui.denoiseItemItems->setCurrentIndex(3);
}

DebugTest::~DebugTest()
{
    if (m_progressDialog) {
        m_progressDialog->close();
        delete m_progressDialog;
        m_progressDialog = nullptr;
    }
}

void DebugTest::on_btOCTAPostProRun_clicked()
{
    if (!m_octCtrl) {
        qDebug() << "m_octCtrl is not initialized";
        return;
    }

    CfgPara* m_cfg = CfgPara::GetInstance();

    if (ui.ckOptic->isChecked())
    {
        m_cfg->pythonModelType = 2;
    }
    else
    {
        m_cfg->pythonModelType = 0;
    }

    m_octCtrl->ProcessOCTAPost(ui.edOCTAPostProPath->text().toStdString(), ui.edHeadLen->text().toUInt(), ui.edTailLen->text().toUInt());
}

void DebugTest::on_btOCTAPostProOpen_clicked()
{
    QString currentDir = ui.edOCTAPostProPath->text();
    QString selectedDir = QFileDialog::getExistingDirectory(
        this,
        "select path", //tr("选择文件夹"),
        currentDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );

    if (!selectedDir.isEmpty()) {
        // 验证路径安全性
        QFileInfo dirInfo(selectedDir);
        if (!dirInfo.isDir() || !dirInfo.isReadable()) {
            qDebug() << "Selected directory is not valid or not readable";
            return;
        }

        ui.edOCTAPostProPath->setText(selectedDir);
    }
}

std::vector<QString> DebugTest::getTiffFilesNameFromPath(QString& base_path, QString sub_dir, QString out_sub_dir, int start, int end) {
    std::vector<QString> fileVec;

    if (base_path.isEmpty() || sub_dir.isEmpty() || out_sub_dir.isEmpty()) {
        qDebug() << "some filepath is empty";
        return fileVec;
    }

    // 路径安全验证
    QFileInfo baseInfo(base_path);
    if (!baseInfo.isDir() || !baseInfo.isReadable()) {
        qDebug() << "Base path is not a valid directory or not readable";
        return fileVec;
    }

    QString filepath = base_path + sub_dir;
    QDir dir(filepath);

    if (!dir.exists()) {
        qDebug() << "Directory does not exist: " << filepath;
        return fileVec;
    }

    QStringList filters;
    filters << "*.tiff" << "*.TIFF";
    dir.setNameFilters(filters);
    dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);
    dir.setSorting(QDir::Name);

    auto fileList = dir.entryInfoList();
    int fileCount = fileList.count();

    if (fileCount == 0) {
        qDebug() << "No TIFF files found in directory";
        return fileVec;
    }

    QString outDirpath = base_path + out_sub_dir;
    QDir outDir(outDirpath);
    if (!outDir.exists()) {
        if (!outDir.mkpath(".")) {
            qDebug() << "Failed to create output directory: " << outDirpath;
            return fileVec;
        }
    }

    // 参数验证和边界检查
    int startIndex = (start >= 0) ? start : 0;
    int endIndex = (end > 0 && end <= fileCount) ? end : fileCount;

    // 确保索引在有效范围内
    startIndex = qMax(0, startIndex);
    endIndex = qMin(fileCount, endIndex);
    endIndex = qMax(startIndex, endIndex);

    // 防止整数溢出
    if (startIndex > fileCount || endIndex > fileCount || startIndex > endIndex) {
        qDebug() << "Invalid index range";
        return fileVec;
    }

    for (int i = startIndex; i < endIndex; i++) {
        QString filename = QString("%1.tiff").arg(i, 4, 10, QLatin1Char('0'));
        QString fullFilePath = filepath + "/" + filename;

        // 验证文件名安全性 - 使用QDir::cleanPath确保路径安全
        QString cleanPath = QDir::cleanPath(fullFilePath);
        fileVec.push_back(cleanPath);
    }
    return fileVec;
}

cv::Mat DebugTest::loadImageSafely(const QString& filePath) {
    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isReadable()) {
        qDebug() << "File does not exist or not readable:" << filePath;
        return cv::Mat();
    }

    cv::Mat image;

   image = cv::imread(filePath.toStdString());

    if (image.empty()) {
        qDebug() << "Failed to load image:" << filePath;
    }

    return image;
}

bool DebugTest::readSharp3VarsFromFile(std::string filename, int& flag, double& a,double&b) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    if (file >> flag >> a>>b) {
        return true;
    }
    else {
        return false;
    }
}
bool DebugTest::doDenoiseTaskOnDebugTest(QString filepath, int start, int end)
{
    // 执行去噪
    try {
        // 重置取消标志
        m_cancelRequested.store(false);

        std::vector<QString> fileVec;
        QString base_path = ui.edOCTAPostProPath->text();
        QString src_sub_path = "/original";
        if(ui.ckDenoisCon->isChecked()) 
        {
            src_sub_path = "/denoising";
        }
        QString out_sub_path = "/denoising";
        fileVec = getTiffFilesNameFromPath(base_path, src_sub_path, out_sub_path, start, end);
        std::vector<cv::Mat> inputImages;
        std::vector<cv::Mat> resultImages;
        int batchsize = 4;

        std::unique_ptr<Denoised> p_RealTimeDenoised;
        AiModeType mode_type = CfgPara::GetInstance()->m_current_denosise_conf.ai_mode_type;
        std::vector<const char*> p1 = { CfgPara::GetInstance()->m_current_denosise_conf.inputNodeNames.c_str() };
        std::vector<const char*> p2 = { CfgPara::GetInstance()->m_current_denosise_conf.onputNodeNames.c_str() };
        const ORTCHAR_T* p3 = CfgPara::GetInstance()->m_current_denosise_conf.modelPath.c_str();
        switch (mode_type)
        {
        case AiModeType::AIMODE_2D:
            p_RealTimeDenoised = std::make_unique<RealTimeDenoised>(p1, p2, p3);
            batchsize = 1;
            break;
        case AiModeType::AIMODE_3D:
            p_RealTimeDenoised = std::make_unique<ThreeDimDenoised>(p1, p2, p3);
            batchsize = 8;
            break;
        default:
            emit errorOccurred("Unsupported AI mode type");
            return false;
        }

        int imgs_size = static_cast<int>(fileVec.size());
        if (imgs_size == 0) {
            emit errorOccurred("No image files to process");
            return true;
        }

        // 更新进度条
        emit progressUpdate(0, imgs_size);
        auto f = "c:\\tmp\\sharp.txt";
        int is_sharp_flag = 1;
        double sigma = 6;
        double amount = 0.6;
        readSharp3VarsFromFile(f, is_sharp_flag, sigma, amount);
        for (int i = 0; i < (imgs_size / batchsize) * batchsize; i += batchsize)
        {
            if (m_cancelRequested.load()) {
                qDebug() << "Denoise task cancelled by user";
                return false;
            }

            inputImages.clear();
            resultImages.clear();

            // 检查是否超出范围
            if (i + batchsize > imgs_size) {
                break; // 避免越界
            }

            for (int j = 0; j < batchsize; j++) {
                if (m_cancelRequested.load()) {
                    qDebug() << "Denoise task cancelled by user";
                    return false;
                }

                auto file = fileVec[i + j];
                cv::Mat image = loadImageSafely(file);

                if (image.empty()) {
                    continue; // 跳过无法加载的图像
                }

                inputImages.push_back(image);
            }

            if (static_cast<int>(inputImages.size()) != batchsize) {
                continue; // 如果加载的图像数量不足，跳过此批次
            }

            cv::Mat resultGray;
            p_RealTimeDenoised->RunSession(inputImages, resultImages, batchsize);

            for (int j = 0; j < batchsize; j++) {
                if (m_cancelRequested.load()) {
                    qDebug() << "Denoise task cancelled by user";
                    return false;
                }

                auto file = fileVec[i + j];
                QFileInfo fileInfo(file);
                QString fileName = fileInfo.fileName();
                QString outputPath = base_path + out_sub_path + "/" + fileName;

                // 安全验证输出路径
                QString outputPathFinal = QDir::cleanPath(outputPath);
     
                resultGray = resultImages[j];               

                if (!resultGray.empty()) {
                    if (is_sharp_flag==1) {
                        Denoised::usmSharpenInPlace(resultGray,sigma,amount);
                    }                    
                    bool success = cv::imwrite(outputPathFinal.toStdString(), resultGray);
                    if (!success) {
                        qDebug() << "Failed to write image:" << outputPathFinal;
                    }
                }
                else {
                    qDebug() << "Result image is empty:" << outputPathFinal;
                }
            }

            // 更新进度
            int processed = qMin(i + batchsize, imgs_size);
            emit progressUpdate(processed, imgs_size);

            // 处理事件以保持UI响应
            QApplication::processEvents();
        }

        // 处理剩余的图像（如果总数不是batchsize的倍数）
        int remainingStart = (imgs_size / batchsize) * batchsize;
        if (remainingStart < imgs_size && !m_cancelRequested.load()) {
            inputImages.clear();
            resultImages.clear();

            for (int i = remainingStart; i < imgs_size && !m_cancelRequested.load(); i++) {
                auto file = fileVec[i];
                cv::Mat image = loadImageSafely(file);

                if (image.empty()) {
                    continue; // 跳过无法加载的图像
                }

                inputImages.push_back(image);
            }

            if (!inputImages.empty()) {
                // 对于剩余图像，可能需要特殊处理或单独批次运行
                cv::Mat resultGray;
                int remainingBatchSize = static_cast<int>(inputImages.size());
                p_RealTimeDenoised->RunSession(inputImages, resultImages, remainingBatchSize);

                for (size_t j = 0; j < resultImages.size() && j < inputImages.size(); j++) {
                    if (m_cancelRequested.load()) {
                        qDebug() << "Denoise task cancelled by user";
                        return false;
                    }

                    auto file = fileVec[remainingStart + j];
                    QFileInfo fileInfo(file);
                    QString fileName = fileInfo.fileName();
                    QString outputPath = base_path + out_sub_path + "/" + fileName;

                    // 验证输出路径安全性
                    QString outputPathFinal = QDir::cleanPath(outputPath);
      

                    cv::Mat resultImg = resultImages[j];
                    resultGray = resultImg;       

                    if (!resultGray.empty()) {
                        if (is_sharp_flag == 1) {
                            Denoised::usmSharpenInPlace(resultGray, sigma, amount);
                        }
                        bool success = cv::imwrite(outputPathFinal.toStdString(), resultGray);
                        if (!success) {
                            qDebug() << "Failed to write image:" << outputPathFinal;
                        }
                    }
                    else {
                        qDebug() << "Result image is empty:" << outputPathFinal;
                    }
                }

                // 更新最终进度
                emit progressUpdate(imgs_size, imgs_size);
            }
        }

        return true;
    }
    catch (const std::exception& e) {
        emit errorOccurred(QString::fromStdString(e.what()));
        return false;
    }
}

void DebugTest::on_btDenoiseItemConfirm_clicked()
{
    ui.btDenoiseItemConfirm->setEnabled(false);
    for (const auto& m : CfgPara::GetInstance()->m_aimode_items) {

        if (m.id == ui.denoiseItemItems->currentData().toInt()) {
            CfgPara::GetInstance()->m_current_denosise_conf.id = m.id;
            CfgPara::GetInstance()->m_current_denosise_conf.name = m.name;
            CfgPara::GetInstance()->m_current_denosise_conf.ai_mode_type = m.ai_mode_type;
            CfgPara::GetInstance()->m_current_denosise_conf.inputNodeNames = m.inputNodeNames;
            CfgPara::GetInstance()->m_current_denosise_conf.onputNodeNames = m.onputNodeNames;
            CfgPara::GetInstance()->m_current_denosise_conf.modelPath = m.modelPath;
            break;
        }
    }

    // 创建进度对话框
    if (m_progressDialog) {
        delete m_progressDialog;
        m_progressDialog = nullptr;
    }
    m_progressDialog = new QProgressDialog("Processing images...", "Cancel", 0, 100, this);
    m_progressDialog->setWindowModality(Qt::WindowModal);
    m_progressDialog->setMinimumDuration(1);
    m_progressDialog->setValue(0);

    connect(m_progressDialog, &QProgressDialog::canceled, this, [this]() {
        m_cancelRequested.store(true);
        });

    QString path = ui.edOCTAPostProPath->text();

    auto task = [path, this]() -> bool {
        try {
            return doDenoiseTaskOnDebugTest(path, 0, 0);
        }
        catch (const std::exception& e) {
            emit errorOccurred(QString("Denoise failed: %1").arg(e.what()));
            return false;
        }
    };

    auto m_future = QtConcurrent::run(task);

    auto* watcher = new QFutureWatcher<bool>(this);
    // 确保watcher在父对象销毁时自动清理
    watcher->setParent(this);

    // 连接进度更新信号
    connect(this, &DebugTest::progressUpdate, m_progressDialog, [this](int current, int total) {
        if (total > 0) {
            int progressValue = static_cast<int>((static_cast<double>(current) / total) * 100);
            m_progressDialog->setValue(progressValue);
            m_progressDialog->setLabelText(QString("Processing... (%1/%2)").arg(current).arg(total));
        }
        });

    connect(this, &DebugTest::errorOccurred, m_progressDialog, [this](const QString& errorMsg) {
        m_progressDialog->setLabelText("Error occurred: " + errorMsg);
        });

    connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher]() {
        ui.btDenoiseItemConfirm->setEnabled(true);

        if (m_progressDialog) {
            m_progressDialog->close();
            delete m_progressDialog;
            m_progressDialog = nullptr;
        }

        bool result = false;
        try {
            result = watcher->result();
        }
        catch (const std::exception& e) {
            QMessageBox::warning(this, "Error", QString("Denoise failed: %1").arg(e.what()));
            watcher->deleteLater();
            return;
        }

        if (result) {
            QMessageBox::information(this, "Success", "Denoise completed successfully!");
        }
        else {
            if (m_cancelRequested.load()) {
                QMessageBox::information(this, "Cancelled", "Denoise task was cancelled by user.");
            }
            else {
                QMessageBox::warning(this, "Error", "Denoise task failed.");
            }
        }
        watcher->deleteLater();
        });

    watcher->setFuture(m_future);
}


void DebugTest::on_btOCTPicCorr_clicked()
{
    OCTImageCorrection imgCorr;
    QString filepath = ui.edOCTAPostProPath->text()+"/original";

    QDir dirCorrection;
    dirCorrection.mkpath(ui.edOCTAPostProPath->text() + "/Correction");

    QDir dir(filepath);
    if (!dir.exists()) {
        return ;
    }

    QStringList filters;
    filters << "*.tiff";
    dir.setNameFilters(filters);
    dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);
    dir.setSorting(QDir::Name);

    auto fileList = dir.entryInfoList();

    for (int i = 0; i < fileList.size(); i++)
    {
        QString file = fileList.at(i).filePath();
        cv::Mat image = cv::imread(file.toStdString(), cv::IMREAD_GRAYSCALE);
        imgCorr.ImageCorrection(image,17.0);
        QString outputPath = ui.edOCTAPostProPath->text() + "/Correction/" + fileList.at(i).fileName();
        cv::imwrite(outputPath.toStdString(), image);
    }
}