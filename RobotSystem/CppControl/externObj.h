#pragma once

#ifndef  __externObj__H__
#define __externObj__H__


#ifdef CPPCONTROL_EXPORTS
#define externObjAPIDLL __declspec(dllexport) 
#else
#define externObjAPIDLL __declspec(dllimport) 
#endif


#include "IAlgEyeDetect.h"
#ifdef __cplusplus
 extern "C" {
#endif
     externObjAPIDLL IAlgEyeDetect* NewAlgEyeDetectObj(int i);
#ifdef __cplusplus
};
#endif

#endif //  __externObj__H__
