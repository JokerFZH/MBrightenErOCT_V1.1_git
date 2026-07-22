#include <QApplication>  
#include <QWidget> 
#include "PatientManager.h"  

int main(int argc, char* argv[])
{
	QApplication app(argc, argv);
	PatientManager w;
	w.show();
	return app.exec();
}