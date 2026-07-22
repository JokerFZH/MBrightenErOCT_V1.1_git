#pragma once
#ifndef __DahengCamera__
#define __DahengCamera__


#ifdef CPPCONTROL_EXPORTS
#define CAMERAAPIDLL __declspec(dllexport) 
#else
#define CAMERAAPIDLL __declspec(dllimport) 
#endif

#include <stdio.h>
#include "string.h"
#include <iostream>
#include <vector>
#include <atomic>

#include "../libs/Daheng/inc/GalaxyException.h"
#include "../libs/Daheng/inc/GalaxyIncludes.h"

#include <opencv2/core/core.hpp>





#define CAMERA_NUM  3
class CSampleDeviceOfflineEventHandle;              ///< 声明掉线事件处理类
class CSampleCaptureEventHandle;
class CSampleFeatureEventHandle;


class DahengCamera
{
	CAMERAAPIDLL DahengCamera() {};
public:
	CAMERAAPIDLL DahengCamera(const char*ipL, const char* ipR, const char* ipM);
	CAMERAAPIDLL ~DahengCamera();
	
	CAMERAAPIDLL void CameraReset();
	CAMERAAPIDLL bool OpenDevice(std::string &errorInfo);
	CAMERAAPIDLL bool SetExposureTime(int timep[]);
	
	CAMERAAPIDLL bool StartCap(std::string& errorInfo);
	CAMERAAPIDLL void StopCap();
	CAMERAAPIDLL bool GetImage(int i, cv::Mat& image, int tyep = CV_8U);

	CAMERAAPIDLL void TriggerSoftware(int index);

	//return 0，成功； 1 ：未更新
	//isHistory 是否获取历史buff
	//int  GetImageBuff(int index, cv::Mat& data,bool isHistory= false);
	CAMERAAPIDLL int  GetImageBuff(int index, cv::Mat& data, clock_t& time,bool isHistory = false);

	CAMERAAPIDLL bool  isHaveNewImageBuff(int index) {
		if (m_isPicTest) { return true; }
		return m_ImageBuffState[index]; 
	}
	CAMERAAPIDLL bool GetTriggerSoftwareState(int index) {
		return m_TriggerSoftwareState[index];
	};

	bool m_bIsOffline;               ///< 设备掉线标识

	//false null
	//true   更新
	bool m_ImageBuffState[CAMERA_NUM];

	//软件触发状态
	bool m_TriggerSoftwareState[CAMERA_NUM];

	bool m_isPicTest = 0;
	cv::Mat   m_cameraData[CAMERA_NUM];
	int m_ImageType;

	clock_t m_lTimeStamp[CAMERA_NUM];

   int m_testFlag = 0;
   cv::Mutex  g_mutex[CAMERA_NUM];
   int m_ExposureTime[CAMERA_NUM] = {10000,10000,10000};
   
   // 相机帧数统计（线程安全）
   std::atomic<unsigned long long> m_frameCount[CAMERA_NUM] = {0, 0, 0}; // 左、右、中央相机帧数
   
private:


	CGXDevicePointer            m_objDevicePtr[CAMERA_NUM];                       ///< 设备句柄
	CGXStreamPointer                   m_objStreamPtr[CAMERA_NUM];                       ///< 流对象
	CGXFeatureControlPointer           m_objFeatureControlPtr[CAMERA_NUM];               ///< 属性控制器对象
	GxIAPICPP::gxstring                m_strSavePath;                        ///< 设备配置参数文件保存路径
	CSampleDeviceOfflineEventHandle* m_pDeviceOfflineEventHandle;          ///< 掉线事件指针
	gxstring                           m_strIPAddress[CAMERA_NUM];                      ///< 相机MAC地址

	CSampleCaptureEventHandle* m_pCaptureEventHandle;        ///< 采集回调指针


	CSampleFeatureEventHandle *m_pFeatureEventHandle ;
	GX_FEATURE_CALLBACK_HANDLE      m_hCB[CAMERA_NUM];                        ///< 曝光结束事件回调句柄

	GxIAPICPP::gxdeviceinfo_vector m_vectorDeviceInfo;
	bool m_isStartGrab;


private:
	bool InitParam(int i);


};


//--------------------------------------------------
/**
\brief     用户继承掉线处理类
*/
//--------------------------------------------------
class CSampleDeviceOfflineEventHandle :public IDeviceOfflineEventHandler
{
public:
	//--------------------------------------------------
	/**
	\brief     掉线回调函数
	\param     pUserParam      用户参数

	\return    void
	*/
	//--------------------------------------------------
	void DoOnDeviceOfflineEvent(void* pUserParam)
	{
		try
		{ 
			DahengCamera* pGigeRecovery = (DahengCamera*)pUserParam;
			pGigeRecovery->m_bIsOffline = true;
			std::cout << "**********************Device offline**********************" << std::endl;

		}
		catch (CGalaxyException)
		{
			//do nothing
		}
		catch (std::exception)
		{
			//do noting
		}
	}
};

//---------------------------------------------------------------------------------
	/**
	\brief    用户处理采集回调类
	*/
	//----------------------------------------------------------------------------------
class CSampleCaptureEventHandle :public ICaptureEventHandler
{
public:

	//---------------------------------------------------------------------------------
	/**
	\brief    采集回调函数
	\param    objImageDataPointer		采集信息对象
	\param	  pUserParam                用户私有参数

	\return   void
	*/
	//----------------------------------------------------------------------------------
	void DoOnImageCaptured(CImageDataPointer& objImageDataPointer, void* pUserParam);
};


//---------------------------------------------------------------------------------
/**
\brief    用户处理曝光结束事件回调类
*/
//----------------------------------------------------------------------------------
class CSampleFeatureEventHandle :public IFeatureEventHandler
{
public:

	//---------------------------------------------------------------------------------
	/**
	\brief    曝光事件回调函数
	\param    strFeatureName		事件名称
	\param	  pUserParam            用户私有参数

	\return   void
	*/
	//----------------------------------------------------------------------------------
	void DoOnFeatureEvent(const GxIAPICPP::gxstring& strFeatureName, void* pUserParam);
};

#endif // !__DahengCamera__