#pragma once
#include <qobject.h>
#include <QThread>
#include <iostream>
#include <vtkSmartPointer.h>
//using namespace std;
class ViewPanel3D;
class vtkImageData;

class AlgorithmObj : public QThread
{
    Q_OBJECT
public:
    AlgorithmObj(QObject* parent = NULL);
    void SetDim(int dim[3]) {
        this->dim[0] = dim[0];
        this->dim[1] = dim[1];
        this->dim[2] = dim[2];
    }
    QString  PythonPath;
signals:
    void end();
private:
    void run();
public:
    vtkSmartPointer<vtkImageData>  m_imageData;
    std::string modeFunc;
    unsigned char* dstData;
    unsigned char* srcData;
    int dim[3];
    long long AnPixels;
    int Res;

};

