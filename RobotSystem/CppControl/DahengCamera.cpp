#include "DahengCamera.h"
#include <thread>

#include <mutex>
#include <iostream>
#include <string>
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include "opencv2/imgproc.hpp"
#include "FastMemcpy_Avx.h"
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
#include <log4cplus/tstring.h>
#include <log4cplus/helpers/stringhelper.h>

using namespace std;


using namespace log4cplus;
using namespace log4cplus::helpers;
static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));
namespace
{
	inline log4cplus::tstring ToLogString(const std::string& value)
	{
		return LOG4CPLUS_STRING_TO_TSTRING(value);
	}
}

DahengCamera::DahengCamera(const char* ipL, const char* ipR, const char* ipM)
{
	m_isPicTest = false;
	m_strSavePath = "";
	m_strIPAddress[0] = ipL;// "192.168.10.75";//左侧
	m_strIPAddress[1] = ipR;// "192.168.10.76";//右侧

	m_strIPAddress[2] = ipM;// "192.168.10.78";//中间

	m_bIsOffline = false;

	m_pDeviceOfflineEventHandle = new CSampleDeviceOfflineEventHandle();
	m_pCaptureEventHandle = new CSampleCaptureEventHandle();        ///< 采集回调指针

	m_pFeatureEventHandle = new CSampleFeatureEventHandle();

	////初始化设备库
	//IGXFactory::GetInstance().Init();

	////获取当前路径，用于保存设备配置参数

	//char chModulePath[512] = { 0 };
	//string strPath = "";
	//::GetModuleFileName(NULL, (LPTSTR)chModulePath, 512);
	//strPath = chModulePath;
	//strPath = strPath.substr(0, strPath.rfind('\\') + 1);
	//strPath = strPath + "ConfigFile.ini";
	//m_strSavePath = strPath.c_str();

	m_ImageType = CV_8UC1;//CV_8UC1  CV_8UC3
	for (int i = 0; i < CAMERA_NUM; ++i)
	{
		m_ImageBuffState[i] = false;
		m_TriggerSoftwareState[i] = false;
		m_hCB[i] = NULL;
		m_frameCount[i] = 0;  // 初始化相机帧数计数器
	}

	//初始化设备库
  	IGXFactory::GetInstance().Init();

	IGXFactory::GetInstance().UpdateDeviceList(1000, m_vectorDeviceInfo);

	m_isStartGrab = false;
}

DahengCamera::~DahengCamera()
{

	if (m_pDeviceOfflineEventHandle) {
		delete m_pDeviceOfflineEventHandle; m_pDeviceOfflineEventHandle = NULL;
	}

	if (m_pCaptureEventHandle) {
		delete m_pCaptureEventHandle; m_pCaptureEventHandle = NULL;
	}
	if (m_pFeatureEventHandle) {
		delete m_pFeatureEventHandle; m_pFeatureEventHandle = NULL;
	}
	if (m_isStartGrab)
	{
		StopCap();
	}
	for (int i = 0; i < CAMERA_NUM; ++i)
	{
		if (m_objStreamPtr[i].IsNull())
		{
			continue;
		}

		if (m_objDevicePtr[i].IsNull())
		{
			continue;
		}

		try
		{

			//判断设备是否打开
			//if (m_bIsOpen)
			{
				//注销掉线回调函数
				cout << "<Unregister device Offline callback>" << endl;
				//m_objDevicePtr[i]->UnregisterDeviceOfflineCallback(m_hCB);
				if (m_hCB[i] != NULL)
				{
					m_objFeatureControlPtr[i]->UnregisterFeatureCallback(m_hCB[i]);
				}

				m_objStreamPtr[i]->UnregisterCaptureCallback();

				//关闭流和设备
				cout << "<Close Device>" << endl;
				m_objStreamPtr[i]->Close();
				m_objDevicePtr[i]->Close();
			}
		}
		catch (CGalaxyException& e)
		{
			cout << "<" << e.GetErrorCode() << ">" << "<" << e.what() << ">" << endl;
			//do noting
		}
		catch (std::exception)
		{
			//do noting
		}
	}
	try
	{
		IGXFactory::GetInstance().Uninit();
	}
	catch (std::exception)
	{

	}
}

bool DahengCamera::StartCap(std::string& errorInfo)
{
	try
	{
		for (int i = 0; i < CAMERA_NUM; ++i)
		{
			if (m_objStreamPtr[i].IsNull())
			{
				break;
			}

			if (m_objFeatureControlPtr[i].IsNull())
			{
				break;
			}


			//开启流层通道
			m_objStreamPtr[i]->StartGrab();

			m_isStartGrab = true;

			//发送开采命令
			cout << "<Send start snap command to device>" << endl;
			m_objFeatureControlPtr[i]->GetCommandFeature("AcquisitionStart")->Execute();

			//发送软触发命令
			//TriggerSoftware(i);
			//m_objFeatureControlPtr[i]->GetCommandFeature("TriggerSoftware")->Execute();
		}
	}
	catch (CGalaxyException& e)
	{
		cout << "<" << e.GetErrorCode() << ">" << "<" << e.what() << ">" << endl;
		errorInfo = e.what();
		LOG4CPLUS_ERROR(_logger, LOG4CPLUS_TEXT("StartCap failed: ") << ToLogString(errorInfo));
		return false;

	}
	catch (std::exception& e)
	{
		cout << "<" << e.what() << ">" << endl;
		errorInfo = e.what();
		LOG4CPLUS_ERROR(_logger, LOG4CPLUS_TEXT("StartCap std::exception: ") << ToLogString(errorInfo));
		return false;

	}
	return true;
}
void DahengCamera::StopCap()
{
	for (int i = 0; i < CAMERA_NUM; ++i)
	{
		try
		{
			cout << "====================CGigeRecovery::__OnStopSnap()====================" << endl;

			//发送停采命令
			cout << "<Send stop snap command to device>" << endl;
			m_objDevicePtr[i]->GetRemoteFeatureControl()->GetCommandFeature("AcquisitionStop")->Execute();

			//关闭流层通道
			m_objStreamPtr[i]->StopGrab();

			m_isStartGrab = false;

		}
		catch (CGalaxyException& e)
		{
			cout << "<" << e.GetErrorCode() << ">" << "<" << e.what() << ">" << endl;

		}
		catch (std::exception& e)
		{
			cout << "<" << e.what() << ">" << endl;
		}
	}
}
bool DahengCamera::OpenDevice(std::string &errorInfo)
{
	GxIAPICPP::gxstring strMACAddress=NULL;
	static long long para[3][2];
	try
	{
		int num = m_vectorDeviceInfo.size();
		if (num != CAMERA_NUM)
		{
			m_vectorDeviceInfo.clear();
			IGXFactory::GetInstance().Uninit();
			////初始化设备库
			IGXFactory::GetInstance().Init();

			IGXFactory::GetInstance().UpdateDeviceList(1000, m_vectorDeviceInfo);
		}
		//IGXFactory::GetInstance().Uninit();
		//初始化设备库
		//IGXFactory::GetInstance().Init();

		//获取当前路径，用于保存设备配置参数


		char chModulePath[512] = { 0 };
		string strPath = "";
		::GetModuleFileName(NULL, (LPTSTR)chModulePath, 512);
		strPath = chModulePath;
		strPath = strPath.substr(0, strPath.rfind('\\') + 1);
		strPath = strPath + "ConfigFile.ini";
		m_strSavePath = strPath.c_str();

		//子网枚举设备
		//GxIAPICPP::gxdeviceinfo_vector vectorDeviceInfo;
		//IGXFactory::GetInstance().UpdateDeviceList(1000, vectorDeviceInfo);
		//IGXFactory::GetInstance().UpdateDeviceList(1000, m_vectorDeviceInfo);
		num = m_vectorDeviceInfo.size();
		//判断当前设备连接个数
		if (m_vectorDeviceInfo.size() < CAMERA_NUM)
		{
			cout << " Camera No Device! Num:" << num<< endl;
			errorInfo = "No Device! " + std::to_string(num);
			LOG4CPLUS_ERROR(_logger, LOG4CPLUS_TEXT("OpenDevice failed: ") << ToLogString(errorInfo));
			return false;
			//return false;
		}

		//for (int i = 0; i < m_vectorDeviceInfo.size(); ++i)
		for (int i = 0; i < CAMERA_NUM; ++i)
		{

			//判断枚举到的设备是否为Gige
			//if (m_vectorDeviceInfo[i].GetDeviceClass() != GX_DEVICE_CLASS_GEV)
			//{
			//	cout << "The device is not GEV" << endl;
			//	return false;
			//}

			//GxIAPICPP::gxstring strIPAddress = vectorDeviceInfo[i].GetIP();

			//strMACAddress = m_vectorDeviceInfo[i].GetMAC();

			//IGXFactory::GetInstance().GigEResetDevice(strMACAddress, GX_MANUFACTURER_SPECIFIC_RESET);
			//int d = 90;
			//Sleep(3000);
			//cout << "<Open device by MAC:" << m_strMACAddress << endl;
			m_objDevicePtr[i] = IGXFactory::GetInstance().OpenDeviceByIP(m_strIPAddress[i], GX_ACCESS_EXCLUSIVE);
			//m_objDevicePtr[i] = IGXFactory::GetInstance().OpenDeviceByMAC(strMACAddress, GX_ACCESS_EXCLUSIVE);

			m_objFeatureControlPtr[i] = m_objDevicePtr[i]->GetRemoteFeatureControl();


			InitParam(i);

			//判断流个数
			int32_t nStreamCount = m_objDevicePtr[i]->GetStreamCount();
			if (nStreamCount > 0)
			{
				try
				{
					m_objStreamPtr[i] = m_objDevicePtr[i]->OpenStream(0);
				}
				catch (CGalaxyException& e) 
				{
					LOG4CPLUS_WARN(_logger, LOG4CPLUS_TEXT("Camera OpenStream ") << i << LOG4CPLUS_TEXT(" :") << ToLogString(std::string(e.what())));
				}

			}
			else
			{
				throw exception("未发现设备流!");
				return false;
			}

			// 判断设备是否支持流通道数据包功能
			if (true == m_objFeatureControlPtr[i]->IsImplemented("GevSCPSPacketSize"))
			{
				// 获取当前网络环境的最优包长值
				int nPacketSize = m_objStreamPtr[i]->GetOptimalPacketSize();
				// 将最优包长值设置为当前设备的流通道包长值
				m_objFeatureControlPtr[i]->GetIntFeature("GevSCPSPacketSize")->SetValue(nPacketSize);
			}


			m_objFeatureControlPtr[i]->GetFloatFeature("ExposureTime")->SetValue(m_ExposureTime[i]);

			//导入配置文件
			//cout << "<Import config file>" << endl;
			//m_objDevicePtr[i]->ImportConfigFile(m_strSavePath);
			//注册采集回调函数

			para[i][0] = (long long)this;
			para[i][1] = i;
			m_objStreamPtr[i]->RegisterCaptureCallback(m_pCaptureEventHandle, para[i]);

			//m_hCB[i] = m_objFeatureControlPtr[i]->RegisterFeatureCallback("EventExposureEnd", m_pFeatureEventHandle, para[i]);

		}
	}
	catch (CGalaxyException& e)
	{

		cout << "<" << e.GetErrorCode() << ">" << "<" << e.what() << ">" << endl;
		errorInfo = e.GetErrorCode() +"  "+string(e.what());
		LOG4CPLUS_ERROR(_logger, LOG4CPLUS_TEXT("OpenDevice Galaxy exception: ") << ToLogString(errorInfo));
		return false;

	}
	catch (std::exception& e)
	{
		errorInfo = string(e.what());
		cout << "<" << e.what() << ">" << endl;
		LOG4CPLUS_ERROR(_logger, LOG4CPLUS_TEXT("OpenDevice std::exception: ") << ToLogString(errorInfo));
		return false;
	}
	return true;
}
bool DahengCamera::SetExposureTime(int exposureTime[])
{
	for (int i = 0; i < CAMERA_NUM; ++i)
	{
		m_ExposureTime[i] = exposureTime[i];
		if (!m_objFeatureControlPtr[i].IsNull())
		{
			m_objFeatureControlPtr[i]->GetFloatFeature("ExposureTime")->SetValue(m_ExposureTime[i]);
		}
	}
	return true;
}
void DahengCamera::CameraReset()
{ 
	try
	{
		IGXFactory::GetInstance().Uninit();

		//初始化设备库
		IGXFactory::GetInstance().Init();
		m_vectorDeviceInfo.clear();
		IGXFactory::GetInstance().UpdateDeviceList(1000, m_vectorDeviceInfo);

		int ddd = m_vectorDeviceInfo.size();
		for (int i = 0; i < m_vectorDeviceInfo.size(); ++i)
		{
			GxIAPICPP::gxstring strMACAddress = m_vectorDeviceInfo[i].GetMAC();
			IGXFactory::GetInstance().GigEResetDevice(strMACAddress, GX_MANUFACTURER_SPECIFIC_RESET);
		}
		m_vectorDeviceInfo.clear();
	}
	catch (std::exception& e)
	{

	}
}

//int  DahengCamera::GetImageBuff(int index, cv::Mat& data, bool isHistory)
//{
//	if (m_isPicTest)
//	{
//		data = cv::imread(to_string(index) + ".bmp", cv::IMREAD_GRAYSCALE);
//		return 0;
//	}
//	if (isHistory == false && m_ImageBuffState[index] == false)
//	{
//		return 1;
//	}
//	cv::AutoLock lock(g_mutex[index]);
//    data = m_cameraData[index].clone();
//
//	if (isHistory == false)
//	{
//		m_ImageBuffState[index] = false;
//	}
//	m_frameCount[index]++;
//	return 0;
//}

int  DahengCamera::GetImageBuff(int index, cv::Mat& data, clock_t& time,bool isHistory)
{
	time = 0; 
	if (m_isPicTest)
	{
		data = cv::imread(to_string(index) + ".bmp", cv::IMREAD_GRAYSCALE);
		return 0;
	}
	if (isHistory == false && m_ImageBuffState[index] == false)
	{
		return 1;
	}
	cv::AutoLock lock(g_mutex[index]);
	data = m_cameraData[index].clone();
	if (isHistory == false)
	{
		m_ImageBuffState[index] = false;
	}
	time = m_lTimeStamp[index];

	m_frameCount[index]++;
	return 0;
}
 
void DahengCamera::TriggerSoftware(int index)
{
	//上层业务逻辑不动，屏蔽TriggerSoftware功能
	return;

	if (index == -1)
	{
		for (int i = 0; i < CAMERA_NUM; ++i)
		{
			if (m_objFeatureControlPtr[i].IsNull()) return;
			//发送软触发命令
			if (m_objFeatureControlPtr[i]->GetCommandFeature("TriggerSoftware").IsNull()) return;

			try
			{
				m_objFeatureControlPtr[i]->GetCommandFeature("TriggerSoftware")->Execute();
				m_TriggerSoftwareState[i] = 1;
				m_ImageBuffState[i] = false;
			}
			catch (exception ex)
			{
				std::cout << "TriggerSoftware catch error:  " << ex.what() << std::endl;
				return;
			}
		}
	}
	else
	{
		if (m_objFeatureControlPtr[index] == NULL) return;
		try
		{
			m_objFeatureControlPtr[index]->GetCommandFeature("TriggerSoftware")->Execute();
			m_TriggerSoftwareState[index] = 1;
			m_ImageBuffState[index] = false;
		}
		catch (exception ex)
		{
			std::cout << "TriggerSoftware catch error:  " << ex.what() << std::endl;
			return;
		}
	}
}
bool DahengCamera::GetImage(int i, cv::Mat& image, int tyep)
{
	CImageDataPointer objImageDataPtr = m_objStreamPtr[i]->GetImage(500);

	IImageData* data = objImageDataPtr.getPtr();
	if (tyep == CV_8U)
	{
		cv::Mat img(data->GetHeight(), data->GetWidth(), CV_8UC1, data->GetBuffer());
		image = img.clone();
		//image.create(data->GetHeight(), data->GetWidth(), CV_8UC1, data->GetBuffer());

	}
	else
	{
		BYTE* pBuffer = (BYTE*)objImageDataPtr->ConvertToRGB24(GX_BIT_0_7, GX_RAW2RGB_NEIGHBOUR, false);
		cv::Mat img(data->GetHeight(), data->GetWidth(), CV_8UC3, pBuffer);
		image = img.clone();
		//cv::flip(image, image, 0);//进行垂直翻转
	}
	//cv::imwrite("./output1.jpg", mat);
	return 0;
}

bool DahengCamera::InitParam(int i)
{
	//设置采集模式为连续
	m_objFeatureControlPtr[i]->GetEnumFeature("AcquisitionMode")->SetValue("Continuous");

	//设置触发模式为关
	m_objFeatureControlPtr[i]->GetEnumFeature("TriggerMode")->SetValue("Off");

	//设置心跳超时时间为1s
	//针对千兆网相机，程序在Debug模式下调试运行时，相机的心跳超时时间自动设置为5min，
	//这样做是为了不让相机的心跳超时影响程序的调试和单步执行，同时这也意味着相机在这5min内无法断开，除非使相机断电再上电
	//为了解决掉线重连问题，将相机的心跳超时时间设置为1s，方便程序掉线后可以重新连接
	//m_objFeatureControlPtr[i]->GetIntFeature("GevHeartbeatTimeout")->SetValue(1000);


	//设置触发模式为开
	//m_objFeatureControlPtr[i]->GetEnumFeature("TriggerMode")->SetValue("On");

	//设置触发源为软触发
	//m_objFeatureControlPtr[i]->GetEnumFeature("TriggerSource")->SetValue("Software");
	//m_objFeatureControlPtr[i]->GetEnumFeature("TriggerSource")->SetValue("Line2");//硬触发

	//设置事件为曝光结束事件
	//m_objFeatureControlPtr[i]->GetEnumFeature("EventSelector")->SetValue("ExposureEnd");

	//打开事件使能
	m_objFeatureControlPtr[i]->GetEnumFeature("EventNotification")->SetValue("On");


	//设置Buffer处理模式
	try
	{

		//m_objFeatureControlPtr[i]->GetEnumFeature("StreamBufferHandlingMode")->SetValue("OldestFirst");
		m_objFeatureControlPtr[i]->GetEnumFeature("StreamBufferHandlingMode")->SetValue("‌NewestOnly");
		
	}
	catch (...)
	{
	}

	//导出配置参数到文件
	//cout << "<Export config file>" << endl;
	//m_objDevicePtr[i]->ExportConfigFile(m_strSavePath);

	return true;
}


void CSampleCaptureEventHandle::DoOnImageCaptured(CImageDataPointer& objImageDataPointer, void* pUserParam)
{
	long long* para = (long long*)pUserParam;

	DahengCamera* Camera = (DahengCamera*)para[0];
	long long index = para[1];

	try
	{
		IImageData* data = objImageDataPointer.getPtr();

		//uint64_t time  = data->GetTimeStamp();
		//std::cout << index<<"        GetTimeStamp :      " << time << "   clock:"<< clock() << endl;
		Camera->m_lTimeStamp[index] = clock();

		cv::AutoLock lock(Camera->g_mutex[index]);

		if (Camera->m_ImageType == CV_8UC1)
		{
			cv::Mat img(data->GetHeight(), data->GetWidth(), CV_8UC1, data->GetBuffer());
			//std::cout << "1 DoOnImageCaptured[" << index << "] :   " << clock() << std::endl;

			if (index == 2)
			{
				Camera->m_cameraData[index] = img.clone();

			}
			else
			{
				cv::resize(img, Camera->m_cameraData[index], cv::Size(), 0.5, 0.5);
			}





			//LOG4CPLUS_INFO(_logger, "DoOnImageCaptured:  " << clock() << "  " << index);
			//std::cout << "2 DoOnImageCaptured[" << index << "] :   " << clock() << std::endl;
			//if (Camera->m_cameraData[index].size() != img.size())
			//{
			//	Camera->m_cameraData[index].create(data->GetHeight(), data->GetWidth(), CV_8UC1);
			//}
			//memcpy_fast((void*)Camera->m_cameraData[index].ptr(), (void*)img.ptr(), data->GetHeight()*data->GetWidth());
			//std::cout << "3 DoOnImageCaptured[" << index << "] :   " << clock() << std::endl;


			//std::cout << "DoOnImageCaptured[" << index << "] :   " << clock() << "\nCamera->m_lTimeStamp[" << index << "] :   " << Camera->m_lTimeStamp[index] << endl;

			if ((Camera->m_testFlag & 0x02) != 0)
			{
				std::cout << "DoOnImageCaptured[" << index << "] :   "<< clock() << "\nCamera->m_lTimeStamp[" << index << "] :   " << Camera->m_lTimeStamp[index] << endl;
			}
			if ((Camera->m_testFlag & 0x02) != 0  && index == 2)
			{
				int mSecond = 0;
				SYSTEMTIME sys;
				GetLocalTime(&sys);
				mSecond = sys.wMilliseconds;
				int64_t timeStamp = ((int64_t)time(NULL)) * 1000 + mSecond;
				char filename[100];
				sprintf_s(filename, "./cam/%i.png", timeStamp);
				cv::imwrite(filename, img);
			}

		}
		else
		{
			BYTE* pBuffer = (BYTE*)objImageDataPointer->ConvertToRGB24(GX_BIT_0_7, GX_RAW2RGB_NEIGHBOUR, false);
			cv::Mat img(data->GetHeight(), data->GetWidth(), CV_8UC3, pBuffer);
			Camera->m_cameraData[index] = img.clone();
		}
		Camera->m_ImageBuffState[index] = true;

		Camera ->m_TriggerSoftwareState[index] = 0;
		
		//相机连续模式，采用getbuff方式计算帧率
		// 增加对应相机的帧数计数
		//if (index >= 0 && index < CAMERA_NUM) {
		//	Camera->m_frameCount[index]++;
		//}
	}
	catch (CGalaxyException)
	{
		//do nothing
	}
	catch (std::exception)
	{
		//do nothing
	}

}



void CSampleFeatureEventHandle::DoOnFeatureEvent(const GxIAPICPP::gxstring& strFeatureName, void* pUserParam)
{
	try
	{
		long long* para = (long long*)pUserParam;

		DahengCamera* Camera = (DahengCamera*)para[0];
		long long index = para[1];
		//Camera->m_lTimeStamp[index] = clock();

		//CGxCameraEventsDlg* pDlg = (CGxCameraEventsDlg*)pUserParam;
		//double              dElapsedtime = 0;
		//char                chTemp[8] = "ms";
		//if (strFeatureName == "EventExposureEnd")
		//{
		//	//获取曝光结束事件时间,由于计时器精度问题，测量帧周期过小的相机的时候会出现误差
		//	dElapsedtime = pDlg->m_objShutterTime.Stop();

		//	//记录曝光结束时间
		//	CString strInformation = "";
		//	strInformation.Format("开始发送软触发命令到曝光结束时间历时: %0.2f%s", dElapsedtime, chTemp);
		//	std::string strPrintInformation = strInformation.GetBuffer(0);
		//	pDlg->PrintInfotoWnd(strPrintInformation);
		//}
	}
	catch (CGalaxyException)
	{
		//do nothing
	}
	catch (std::exception)
	{
		//do nothing
	}
}