#pragma once

#include <QWidget>
#include "ui_DebugTest.h"
#include <QMessageBox>
#include <QtConcurrent/QtConcurrent>
#include <QFutureWatcher>
#include <QProgressDialog>
#include <atomic>
#include "Controller.h"
#include <sstream>
#include <iomanip>
#include <vector>

class DebugTest : public QWidget
{
    Q_OBJECT

public:
    DebugTest(QWidget* parent = nullptr);
    ~DebugTest();
    void setOCTCtrl(Controller* octCtrl) {
        if (!octCtrl) {
            QMessageBox::warning(nullptr, "Warning", "Controller pointer is null");
            return;
        }
        m_octCtrl = octCtrl;
        CfgPara* cfg = CfgPara::GetInstance();
        if (!cfg) {
            QMessageBox::critical(nullptr, "Error", "Failed to get configuration instance");
            return;
        }
        std::string strPath = cfg->forderFolder + "/" + cfg->SampleName;
        std::ostringstream oss;
        oss << std::setw(4) << std::setfill('0') << cfg->SampleIndex;
        strPath += "/" + oss.str();
        // 确保在GUI线程中更新UI
        if (QThread::currentThread() == this->thread()) {
            ui.edOCTAPostProPath->setText(QString::fromStdString(strPath));
        }
        else {
            QMetaObject::invokeMethod(this, [this, strPath]() {
                ui.edOCTAPostProPath->setText(QString::fromStdString(strPath));
                }, Qt::BlockingQueuedConnection);
        }
    }

    std::vector<QString> getTiffFilesNameFromPath(QString& base_path, QString sub_dir = "/original", QString out_sub_dir = "/denoising", int start = -1, int end = -1);
    bool doDenoiseTaskOnDebugTest(QString filepath, int start, int end);
    static bool readSharp3VarsFromFile(std::string filename, int& flag, double& a, double& b);
    cv::Mat loadImageSafely(const QString& filePath);
signals:
    void progressUpdate(int current, int total);
    void errorOccurred(const QString& errorMsg);

private slots:

	// 滑动条值变化的槽函数  
	void on_btOCTAPostProRun_clicked();
	void on_btOCTAPostProOpen_clicked();
	void on_btDenoiseItemConfirm_clicked();
	void on_btOCTPicCorr_clicked();

private:
    Ui::DebugTestClass ui;
    Controller* m_octCtrl = nullptr;
    QFuture<bool> m_future;
    QProgressDialog* m_progressDialog = nullptr;
    std::atomic<bool> m_cancelRequested{ false };    

};