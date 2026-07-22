#pragma once
#ifndef DOCTORDBCTRL_H  
#define DOCTORDBCTRL_H  

#include "DBCtrl.h"   
#include "Common.h"

#include <QVector>  

class DoctorDBCtrl : public DBCtrl {
public:
	DoctorDBCtrl();
 
	int  addDoctor(const Doctor& doctor);
  
	QVector<Doctor> queryAll();
 
	bool updateDoctor(const Doctor& doctor);

	bool deleteDoctor(int doctor_id);
};

#endif //DOCTORDBCTRL_H