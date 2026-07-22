#include "GOYI_3DViewer.h"
#include "QMutex"
#include <QFile>
#include <QtWidgets/QApplication>
#include <QMessageBox>

#include <vtkOutputWindow.h>

#include <vtkOpenGLRenderWindow.h>
#include "vtkInteractorStyleTrackballCamera.h"
#include <vtkAutoInit.h>
VTK_MODULE_INIT(vtkRenderingOpenGL2);
VTK_MODULE_INIT(vtkInteractionStyle);
VTK_MODULE_INIT(vtkRenderingVolumeOpenGL2);
VTK_MODULE_INIT(vtkRenderingContextOpenGL2);
#define vtkRenderingCore_AUTOINIT 4(vtkInteractionStyle,vtkRenderingFreeType,vtkRenderingFreeTypeOpenGL2,vtkRenderingOpenGL2)
#define vtkRenderingVolume_AUTOINIT 1(vtkRenderingVolumeOpenGL2)


void outputMessage(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    static QMutex mutex;
    mutex.lock();

    QString text;
    switch (type)
    {
    case QtDebugMsg:
        text = QString("Debug:");
        break;

    case QtWarningMsg:
        text = QString("Warning:");
        break;

    case QtCriticalMsg:
        text = QString("Critical:");
        break;
    case QtFatalMsg:
        text = QString("Fatal:");
        break;
    case QtInfoMsg:
        text = QString("Info:");
        break;
    }

    QString context_info = QString("File:(%1) Line:(%2)").arg(QString(context.file)).arg(context.line);
    QString current_date_time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss ddd");
    QString current_date = QString("(%1)").arg(current_date_time);
    QString message = QString("%1 %2 %3 %4").arg(text).arg(context_info).arg(current_date).arg(msg);

    QFile file("log.txt");
    file.open(QIODevice::WriteOnly | QIODevice::Append);
    QTextStream text_stream(&file);
    text_stream << message << "\r\n";
    file.flush();
    file.close();

    mutex.unlock();
}


int main(int argc, char *argv[])
{
    vtkOutputWindow::SetGlobalWarningDisplay(1);// 0 不弹出vtkOutputWindow窗口 1 弹出vtkOutputWindow窗口

    //没有次设置 RenderWindow  增加 vtkGenericRenderWindowInteractor是全黑
    vtkOpenGLRenderWindow::SetGlobalMaximumNumberOfMultiSamples(8);
    QSurfaceFormat::setDefaultFormat(QSurfaceFormat::defaultFormat());

    qInstallMessageHandler(outputMessage);
  
    QApplication a(argc, argv);

    //Certification  cert;
    //if (!cert.checkKey())
    //{
    //    cert.makeComputerInfo();
    //    QMessageBox::warning(NULL,"warning",QString::fromLocal8Bit("程序未认证，请联系供应商进行认证！"), QMessageBox::Yes);
    //    return 0;
    //}
    

    GOYI_3DViewer w;
    w.setAttribute(Qt::WA_DeleteOnClose);
    a.connect(&a, SIGNAL(lastWindowClosed()),
        & a,SLOT(quit()));
    w.show();
    return a.exec();

}
