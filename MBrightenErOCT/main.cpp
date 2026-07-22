#include "CrashHandler\CrashHandler.h"
#include "MBrightenErOCT.h"
#include <QtWidgets/QApplication>

#include <vtkOutputWindow.h>
#include <QFile>
#include <vtkOpenGLRenderWindow.h>
#include "vtkInteractorStyleTrackballCamera.h"
#include <vtkAutoInit.h>
#include <QSplashScreen>
#include <QPixmap>
#include <QMovie>
#include <QSharedMemory>
#include <QSplashScreen>

#include"LoginWidget.h"
#include "../Common/Pubh/CfgPara.h"
#include <QIcon>
#include "BackupCheckDialog.h"
#include "../Migration/Migration.h"

#include <windows.h>
#include <tlhelp32.h>
#include <QString>

#include <QFileInfo>


VTK_MODULE_INIT(vtkRenderingOpenGL2);
VTK_MODULE_INIT(vtkInteractionStyle);
VTK_MODULE_INIT(vtkRenderingVolumeOpenGL2);
VTK_MODULE_INIT(vtkRenderingContextOpenGL2);

#define vtkRenderingCore_AUTOINIT 4(vtkInteractionStyle,vtkRenderingFreeType,vtkRenderingFreeTypeOpenGL2,vtkRenderingOpenGL2)
#define vtkRenderingVolume_AUTOINIT 1(vtkRenderingVolumeOpenGL2)

void UpdateGif(QSplashScreen* screen, QMovie* movie)
{
    screen->setPixmap(movie->currentPixmap());
}



bool isProcessRunning(const QString& exeName)
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);

    bool found = false;
    if (Process32First(hSnapshot, &pe)) {
        do {
            if (QString::fromWCharArray(pe.szExeFile).compare(exeName, Qt::CaseInsensitive) == 0) {
                // 排除自己（可选）
                if (pe.th32ProcessID != GetCurrentProcessId()) {
                    found = true;
                    break;
                }
            }
        } while (Process32Next(hSnapshot, &pe));
    }

    CloseHandle(hSnapshot);
    return found;
}

int main(int argc, char *argv[])
{
    if (argc > 2 &&argv[1]=="nodump") {
        std::cout << "start with No dump" << std::endl;
    }
    else {
        if (!CrashHandler::Initialize("mybright", "C:\\tmp\\CrashDumps")) {
            qCritical() << "Failed to initialize crash handler!";
            //return 1;
        }
    }
    try {
        //没有次设置 RenderWindow  增加 vtkGenericRenderWindowInteractor是全黑
        vtkOpenGLRenderWindow::SetGlobalMaximumNumberOfMultiSamples(8);

        QApplication a(argc, argv);

        // 使用
        if (isProcessRunning("MyBright.exe")) {
            QMessageBox::information(nullptr, "提示", "程序已在运行！");
            return 0;
        }

        // 设置唯一的共享内存 key
        QSharedMemory sharedMemory("MyBright-oct");
        if (!sharedMemory.create(1)) { // 创建失败说明已有实例
            QMessageBox::information(nullptr, "提示", "程序已在运行！");
            return 0;
        }


        a.setWindowIcon(QIcon("../resources/logo64.ico"));
        QString styleSheet =
            //"QLabel { color: white;border-radius: 4px; }"
            //"QPushButton { color: white;  cursor: point-hand; }"
            "QPushButton:hover { cursor: point-hand;}"
            ;

        a.setStyleSheet(styleSheet);

        CfgPara::GetInstance();
        int r;
        // 加载启动屏幕图片
        QPixmap pixmap("../resources/main_logo.png");
        auto screen = new QSplashScreen(pixmap);
        screen->show();// 显示启动屏幕

        // 	// 1. 创建启动屏（初始为空）
        // 	QSplashScreen* screen = new QSplashScreen();
        // 	// 2. 创建标签，父对象设为启动屏
        // 	QLabel label(screen);  // 移除不必要的强制类型转换，直接传splash即可
        // 
        // 	// 3. 加载GIF并配置循环播放
        // 	QMovie mv(":/logo/resource/logo.gif");
        // 	label.setMovie(&mv);
        // 
        // 	// 4. 关键：让label自适应GIF尺寸
        // 	mv.jumpToFrame(0);  // 先定位到第一帧，获取GIF尺寸
        // 	label.setAlignment(Qt::AlignCenter);
        // 	label.resize(mv.currentPixmap().size());  // label尺寸匹配GIF
        // 	screen->resize(label.size());  // 启动屏尺寸匹配label（即GIF尺寸）
        // 	screen->move((1920 - label.width()) / 2, (1080 - label.height()) / 2);
        // 
        // 	// 5. 启动GIF播放并显示启动屏
        // 	mv.start();
        // 	screen->show();
        // 	screen->setCursor(Qt::BlankCursor);
        // 
        // 	// 6. 循环等待（保持界面响应）
        // 	for (int i = 0; i < 3000; i += mv.speed())
        // 	{
        // 		a.processEvents();  // 防止界面无响应
        // 		qDebug() << QString::number(mv.speed());
        // 		QThread::msleep(mv.speed());
        // 	}
        {
            MBrightenErOCT w;
            screen->finish(&w);   // 关闭启动屏 
            LoginWidget login(LoginWidget::Startup);
            // 登录成功就关闭 splash，隐藏登录，显示主窗口  
            QObject::connect(&login, &LoginWidget::loginSuccess, [&]() {
                w.updateButtonVisibility();

                auto* config = CfgPara::GetInstance();

                // 初始化迁移服务
                auto* migrationService = MigrationService::GetInstance();

                // 设置路径
                QString primaryPath = QString::fromStdString(config->sysForderFolder);
                QString backupPath = QString::fromStdString(config->backupPath);
                migrationService->initialize(primaryPath, backupPath);
                migrationService->setThreadCount(4); // 使用4个线程

                // 连接监控
                QObject::connect(migrationService, &MigrationService::capacityThresholdReached,
                    &w, &MBrightenErOCT::onCapacityThresholdReached);
                QObject::connect(migrationService, &MigrationService::scheduledMigrationDue,
                    &w, &MBrightenErOCT::onScheduledMigrationDue);

                // 启动后台监控（每分钟检查一次）
                // 根据配置的自动监控容量和定时迁移
                migrationService->startMonitoring(10000); // 60秒检查一次

                // 显示主窗口
                w.show();
                });
            // 登录取消或关闭就退出程序  
            QObject::connect(&login, &LoginWidget::loginCanceled, [&]() {
                a.quit();
                });
            login.show();
            r = a.exec();
        }
        CrashHandler::Shutdown();

        return r;
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return -1; // → main_result = -1 → exit(-1)
    }    
}
