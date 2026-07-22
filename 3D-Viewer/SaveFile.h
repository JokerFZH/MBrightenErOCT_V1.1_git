#pragma once
#include <qobject.h>
#include <QThread.h>
class vtkImageData;
class SaveFile :
    public QThread
{
    Q_OBJECT
public:
    SaveFile(QObject* parent = NULL) ;
    void SetFileName(QString name) { m_FileName = name; };
    void SetImageData(vtkImageData* data) { m_imageData = data; };
private:
    void run();
    QString m_FileName;
    vtkImageData* m_imageData;
};

