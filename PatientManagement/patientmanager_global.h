#pragma once  

#include <QtCore/qglobal.h>  

#ifndef BUILD_STATIC  
# if defined(PATIENTMANAGER_LIB)  
#  define PATIENTMANAGER_EXPORT Q_DECL_EXPORT  
# else  
#  define PATIENTMANAGER_EXPORT Q_DECL_IMPORT  
# endif  
#else  
# define PATIENTMANAGER_EXPORT  
#endif  