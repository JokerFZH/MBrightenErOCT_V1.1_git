#pragma once  

#include <QtCore/qglobal.h>  

#ifndef BUILD_STATIC  
# if defined(DBCONTROL_LIB)  
#  define DBCONTROL_EXPORT Q_DECL_EXPORT  
# else  
#  define DBCONTROL_EXPORT Q_DECL_IMPORT  
# endif  
#else  
# define DBCONTROL_EXPORT  
#endif  