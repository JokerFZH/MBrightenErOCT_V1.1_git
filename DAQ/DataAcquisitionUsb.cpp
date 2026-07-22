#include "DataAcquisitionUsb.h"
//#include "MAQEngine.h"
//#include "DAQ_logger.h"
#include <ctime>
#include <fstream>

#include<WinSock2.h>
#pragma comment(lib,"ws2_32.lib")
using namespace std;

#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));


#define LOG4CPLUS_INFO(logger, logEvent) 
 
#define LOG4CPLUS_ERROR(logger, logEvent) 


bool  DataAcquisitionUsb::bStartAcquisition = false;
DataAcquisitionUsb::DataAcquisitionUsb(char *)
{
	//m_ulAscanList = new unsigned long[20000];  //[20000]
	m_pDaqCali = NULL;
    m_pSession = NULL;
    m_pMemory  = NULL;
	std::cout << "DataAcquisition::DataAcquisition" << std::endl;

	g_hCamera = NULL;
	m_AcquisitionMode = 0;
    InitVameraAndOpen();

}

//DataAcquisitionUsb::DataAcquisitionUsb(DaqCalibration* daqCalibration)
//{
//	std::cout << "DataAcquisition::DataAcquisition" << std::endl;
//	//m_ulAscanList = new unsigned long[20000];
//	m_pDaqCali = NULL;
//    m_pSession = NULL;
//    m_pMemory  = NULL;
//	g_hCamera = NULL;
//
//	InitVameraAndOpen();
//
//    setDaqCalibration(daqCalibration);
//}

DataAcquisitionUsb::~DataAcquisitionUsb()
{
	try
	{
		if (g_hCamera != NULL)
		{
			USB3_FlushBuffers(g_hCamera);
			USB3_CloseCamera(g_hCamera);

		}
		USB3_TerminateLibrary();
	}
	catch(CMyException e)
	{
	}

}

void DataAcquisitionUsb::InitVameraAndOpen()
{
	int nError;
	try
	{
		if (g_hCamera != NULL)
		{
			USB3_CloseCamera(g_hCamera);
		}
		nError = USB3_TerminateLibrary();
		if (nError != CAM_ERR_SUCCESS)
		{
			//DAQ_LOGGER_INFO << __FUNCTION__ << "   USB3_TerminateLibrary  error:" << nError;
		}
		printf("USB3_InitializeLibrary\n");
		nError = USB3_InitializeLibrary();
		if (nError != CAM_ERR_SUCCESS)
		{
			//DAQ_LOGGER_ERROR << __FUNCTION__<< "   USB3_InitializeLibrary  error:" << nError;
			return;
		}

		//unsigned long ulNbCameras;
		printf("USB3_UpdateCameraList\n");
		nError = USB3_UpdateCameraList(&g_ulNbCameras);
		if (nError != CAM_ERR_SUCCESS)
		{
			//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_UpdateCameraList  error:" << nError;
			return;
		}

		printf("%lu camera(s) found\n", g_ulNbCameras);

		if (g_ulNbCameras != 1)
		{
			//DAQ_LOGGER_ERROR << __FUNCTION__<< "g_ulNbCameras==0  error:" << nError;
			return;
		}

		//tCameraInfo CameraInfo;
		for (unsigned long ulIndex = 0; ulIndex < g_ulNbCameras; ulIndex ++)
		{
			printf("USB3_GetCameraInfo for camera index %lu\n", ulIndex);
			nError = USB3_GetCameraInfo(ulIndex, &m_CameraInfo);
			if (nError == CAM_ERR_SUCCESS)
			{
				printf("%s\n", m_CameraInfo.pcID);
				break;
			}
			else
			{
				if (nError != CAM_ERR_SUCCESS)
				{
					//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_GetCameraInfo  error:" << nError;
					return;
				}
			}
		}
		
		g_hCamera = NULL;
		

		//printf("USB3_OpenCamera\n");
		//nError = USB3_OpenCamera(&m_CameraInfo, &g_hCamera);
		//if (nError != CAM_ERR_SUCCESS)
		//{
		//	//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_OpenCamera  error:" << nError;
		//	return;
		//}

		//
		//unsigned long ulAddress = 0x1210C;//拍照模式
		//unsigned long ulValue = 7;
		//size_t iSize = sizeof(ulValue);
		//nError = USB3_WriteRegister(g_hCamera, ulAddress, &ulValue, &iSize);
		//if (nError != CAM_ERR_SUCCESS)
		//{
		//	//DAQ_LOGGER_ERROR << __FUNCTION__ << "USB3_ReadRegister  error:" << nError;
		//	return;
		//}
		//printf("USB3_ReadRegister    Trigger mode (0x1210C):  %x  \n", ulValue);
	}
	catch (CMyException e) // catch own CMyException
	{
		// Print XRayUsb error reason
		//DAQ_LOGGER_ERROR << __FUNCTION__<< "  error:" ;
		e.ShowReason();
	}
}

void DataAcquisitionUsb::setDaqCalibration(DaqCalibration* daqCalibration)
{
	try
	{
		LOG4CPLUS_INFO(_logger, "Open and set Camera is begin: "<< (DWORD)(&g_hCamera));
		m_pDaqCali = daqCalibration;

		if (g_hCamera != NULL)
		{
			int iFlag = 0;
			unsigned long ulAddress = 0x12128;  //0x12128    0x4F00000C
			unsigned long ulValue = 0;// m_pDaqCali->m_uiNumAscan;
			size_t iSize = sizeof(ulValue);
			USB3_ReadRegister(g_hCamera, ulAddress, &ulValue, &iSize);
			unsigned long should = m_pDaqCali->m_uiNumAscan;
			if (m_pDaqCali->m_uiPackageSize != 0)
			{
				should = m_pDaqCali->m_uiPackageSize;
			}

			if (ulValue != should)
			{
				iFlag |= 1;
			}


			ulAddress = 0x12100;//Period line (SM2) 
			ulValue = 0;//m_pDaqCali->m_fExposureTime * 1000000 * 100;
			nError = USB3_ReadRegister(g_hCamera, ulAddress, &ulValue, &iSize);

			if (ulValue != m_pDaqCali->m_fExposureTime * 1000000 * 100)
			{
				iFlag |= 1;
			}

			//参数一致不需要重新设置相机
			if (iFlag == 0)
			{
				return; 
			}
			if (this->bStartAcquisition)
			{
				stopAcquire();
			}
			nError = USB3_FlushBuffers(g_hCamera);
			if (nError != CAM_ERR_SUCCESS)
			{
				//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_FlushBuffers  error :"<<nError ;
			}

			if (g_hCamera != NULL)
			{
				LOG4CPLUS_INFO(_logger, "USB3_CloseCamera code:");
				//InitVameraAndOpen();
				stopAcquire();
				Sleep(10);
				printf("USB3_CloseCamera:0x%x \n",&g_hCamera);
				nError = USB3_CloseCamera(g_hCamera);
				if (nError != CAM_ERR_SUCCESS)
				{
					LOG4CPLUS_ERROR(_logger, "USB3_CloseCamera  error:" << nError);
					return;
				}
				g_hCamera = NULL;
			}
		}
		LOG4CPLUS_INFO(_logger, "USB3_OpenCamera begin");

		bStartAcquisition = false;

		USB3_GetCameraInfo(0, &m_CameraInfo);
		nError = USB3_OpenCamera(&m_CameraInfo, &g_hCamera);
		if (nError != CAM_ERR_SUCCESS)
		{
			LOG4CPLUS_ERROR(_logger, "USB3_OpenCamera  error:"<< nError);
			return;
		}

		LOG4CPLUS_INFO(_logger, "USB3_OpenCamera");

		int nError;

		//int totalFrame = m_pDaqCali->m_uiNumBscan * m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat;
		size_t iImageHeight = m_pDaqCali->m_uiNumPixels;//2048
		size_t iNbOfBuffer = m_pDaqCali->m_uiNumBscan * m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat;

		//大帧访问
		if (m_pDaqCali->m_uiTotalPackages != 0)
		{
			iNbOfBuffer = m_pDaqCali->m_uiTotalPackages;
		}
		printf("USB3_SetImageParameters\n");
		nError = USB3_SetImageParameters(g_hCamera, iImageHeight, iNbOfBuffer);
		if (nError != CAM_ERR_SUCCESS)
		{
			//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_SetImageParameters  error:" << nError;
			return;
		}


		//0x4F00000C    2334 默认Image height
		unsigned long ulAddress = 0x12128;  //0x12128    0x4F00000C
		unsigned long ulValue = m_pDaqCali->m_uiNumAscan;
		if (m_pDaqCali->m_uiPackageSize != 0)
		{
			ulValue = m_pDaqCali->m_uiPackageSize;
		}
		m_MaxTimeOut = ulValue * m_pDaqCali->m_fExposureTime * 1000 + MAX_TIMEOUT_ACQ_IN_MS;
		size_t iSize = sizeof(ulValue);
		//nError = USB3_ReadRegister(g_hCamera, ulAddress, &ulValue, &iSize);
		//if (nError != CAM_ERR_SUCCESS)
		//    throw CMyException("USB3_SetImageParameters", nError);
		//ulValue = 1000;
		//iSize = sizeof(ulValue);
		nError = USB3_WriteRegister(g_hCamera, ulAddress, &ulValue, &iSize);
		if (nError != CAM_ERR_SUCCESS)
		{
			//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_WriteRegister  error:" << nError;
			return;
		}

		//拍照模式
		// 0: Internal line trigger with programmable exposure timeand line period
		//1: Internal line trigger with max exposure time and programmable line period
		//7: External frame trigger and internal line trigger 	with max exposure timeand programmable line	period
		ulAddress = 0x1210C;
		ulValue = 7;//
		nError = USB3_WriteRegister(g_hCamera, ulAddress, &ulValue, &iSize);
		if (nError != CAM_ERR_SUCCESS)
		{
			//DAQ_LOGGER_ERROR << __FUNCTION__ << "USB3_ReadRegister  error:" << nError;
			return;
		}
		
		//ulValue = (m_pDaqCali->m_fExposureTime*m_pDaqCali->m_uiNumAscan)*1000*1000 / 20.48 + 10;

		ulAddress = 0x12210;//Max trigger period. Timeout between 2 triggers
		if (m_AcquisitionMode == 3) //preview  提高帧率
		{
			ulValue = 1500;// 250;// 默认值  48828，   1 秒；1500  30ms    Step of 20.48µs
		}
		else
		{
			ulValue = 3000;// 默认值  48828，   1 秒；1500  30ms    Step of 20.48µs
		}
		nError = USB3_WriteRegister(g_hCamera, ulAddress, &ulValue, &iSize);

		


		ulAddress = 0x12100;//Period line (SM2) 
		ulValue = m_pDaqCali->m_fExposureTime*1000000*100;
		nError = USB3_WriteRegister(g_hCamera, ulAddress, &ulValue, &iSize);
		

		LOG4CPLUS_INFO(_logger, "Open and set Camera is end:");
	}
	catch (CMyException e) // catch own CMyException
	{
		// Print XRayUsb error reason
		e.ShowReason();
	}
}





void DataAcquisitionUsb::ResetAcquisition()
{
	unsigned long ulAddress = 0x12290;  //0x12128    0x4F00000C
	unsigned long ulValue = 0;
	size_t iSize = sizeof(ulValue);
	//int nError = USB3_WriteRegister(g_hCamera, ulAddress, &ulValue, &iSize);
	clock_t start = clock(), end;
	int nError = USB3_FlushBuffers(g_hCamera);
	//Sleep(m_pDaqCali->m_fExposureTime*m_pDaqCali->m_uiNumAscan* 1000);
	end = clock();
	std::cout << "\t" << "time for USB3_FlushBuffers:  time :" << end - start << "ms" << std::endl;

	if (nError != CAM_ERR_SUCCESS)
	{
		//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_ReadRegister  error:" << nError;
		return;
	}
}

void DataAcquisitionUsb::startAcquire()
{
	try
	{
		nError = USB3_StartAcquisition(g_hCamera);
		if (nError != CAM_ERR_SUCCESS)
		{
			////DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_StartAcquisition  error:" << nError;
		}
		bStartAcquisition = true;
	}
	catch (CMyException e) // catch own CMyException
	{
		//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_StartAcquisition :" ;
	}
	printf("USB3_StartAcquisition \n");
}


bool DataAcquisitionUsb::IsStartAcquire()
{
	return bStartAcquisition;
}
void DataAcquisitionUsb::stopAcquire()
{
	try
	{
		if (g_hCamera != NULL)
		{
			printf("USB3_StopAcquisition:0x%x \n",g_hCamera);
			nError = USB3_StopAcquisition(g_hCamera);
			if (nError != CAM_ERR_SUCCESS)
			{
				//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_StopAcquisition  error :"<<nError ;
			}
			printf("USB3_FlushBuffers\n");
			nError = USB3_FlushBuffers(g_hCamera);
			if (nError != CAM_ERR_SUCCESS)
			{
				//DAQ_LOGGER_ERROR << __FUNCTION__<< "USB3_FlushBuffers  error :"<<nError ;
				//throw CMyException("USB3_FlushBuffers", nError);
			}
			bStartAcquisition = false;
		}
	}
    catch (CMyException e) // catch own CMyException
	{
		e.ShowReason();
	}
}

void DataAcquisitionUsb::setAcquireMode(int mode)
{
	m_AcquisitionMode = mode;

}

void DataAcquisitionUsb::copyData(DataBuffer &pBuf)
{	
	//cslong 模拟相机数据返回
	bool   isSimTest = true;
	pBuf.Success(true);
	string strTestFile = "C:\\testData\\3333_3D_2.5x2.5_P0185.bin";
	try{
		tImageInfos ImageInfos;
		pBuf.InitLen();
		int totalFrame = m_pDaqCali->m_uiNumBscan * m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat;
		if (m_pDaqCali->m_uiTotalPackages != 0)
		{
			totalFrame = m_pDaqCali->m_uiTotalPackages;
		}
		
		ifstream is;

		if (isSimTest)
		{
			is.open(strTestFile, ios::in | ios::binary);
		}

		for (int i = 0; i < totalFrame;++i)
		{
			clock_t start = clock(), end;
			//printf("USB3_GetBuffer :total:%i  cur:%i   \n", totalFrame, i + 1);
			long long iDataLen;
			if (isSimTest)
			{
				ImageInfos.iImageWidth = 2048;
				if (m_pDaqCali->m_uiPackageSize != 0)
				{
					iDataLen = m_pDaqCali->m_uiPackageSize * ImageInfos.iImageWidth;
				}
				else
				{
					iDataLen = m_pDaqCali->m_uiNumAscan * ImageInfos.iImageWidth;
				}

				nError = CAM_ERR_SUCCESS;
				ImageInfos.pDatas = new unsigned short[iDataLen];

				if (is)
				{
					if (m_AcquisitionMode == 3)
					{
						srand(clock());
						int num = rand() % 4; //保证测试的数据是privew 的4倍，保证浏览图像有变化
						is.seekg(iDataLen * 2*num, ios::beg);
					}
						is.read(reinterpret_cast<char*>(ImageInfos.pDatas), iDataLen * 2);
				}
				else
				{
					memset(ImageInfos.pDatas, 100, iDataLen);
				}
			}
			else
			{
				nError = USB3_GetBuffer(g_hCamera, &ImageInfos, MAX_TIMEOUT_ACQ_IN_MS);
			}


			if (nError != CAM_ERR_SUCCESS)
			{
				USB3_RequeueBuffer(g_hCamera, ImageInfos.hBuffer);
				pBuf.Success(false);
				char pcErrText[512];
				size_t iSize = sizeof(pcErrText);
 				if (USB3_GetErrorText(nError, pcErrText, &iSize) != CAM_ERR_SUCCESS)
					pcErrText[0] = '\0';

				//ImageInfos.iImageWidth = 2048;
				//if (m_pDaqCali->m_uiPackageSize != 0)
				//{
				//	iDataLen = m_pDaqCali->m_uiPackageSize * ImageInfos.iImageWidth;
				//}
				//else
				//{
				//	iDataLen = m_pDaqCali->m_uiNumAscan * ImageInfos.iImageWidth;
				//}

				MEMORYSTATUS ms;
				GlobalMemoryStatus(&ms);
				ms.dwMemoryLoad;
				LOG4CPLUS_ERROR(_logger, "USB3_GetBuffer  error index:  "<< i<<"  total:"<< totalFrame << "  info: " << pcErrText);
				LOG4CPLUS_ERROR(_logger,"MemoryLoad %:" << ms.dwMemoryLoad);
				InitVameraAndOpen();
				setDaqCalibration(m_pDaqCali);
	
				break;
			}
			else
			{
				//printf("mageInfos.pDatas    0x%x   \n", ImageInfos.pDatas);
				//printf("mageInfos.hBuffer:0x%x  iBufferSize %i\n", ImageInfos.hBuffer,ImageInfos.iBufferSize);
				//printf("mageInfos.iImageHeight    %i  iImageWidth:%i\n", ImageInfos.iImageHeight,ImageInfos.iImageWidth);
				//printf("mageInfos.iImageSize:    %i  iFrameTriggerNbValidLines: %i\n", ImageInfos.iImageSize,ImageInfos.iFrameTriggerNbValidLines);
				if (m_pDaqCali->m_uiPackageSize != 0)
				{
					pBuf.bufferCopyInAdd((unsigned short*)ImageInfos.pDatas, m_pDaqCali->m_uiPackageSize*ImageInfos.iImageWidth, m_pDaqCali->m_uiPackageSize/m_pDaqCali->m_uiNumAscan);
				}
				else
				{
					pBuf.bufferCopyInAdd((unsigned short*)ImageInfos.pDatas, m_pDaqCali->m_uiNumAscan * ImageInfos.iImageWidth);
				}
				if (isSimTest)
				{
					delete[] ImageInfos.pDatas;
				}
				else
				{
					nError = USB3_RequeueBuffer(g_hCamera, ImageInfos.hBuffer);
				}
			}
		}

		if (isSimTest)
		{
			is.close();
		}
	}
	catch (CMyException e) // catch own CMyException
	{
		e.ShowReason();
		pBuf.Success(false);
	}
	catch (std::exception &ex) {
		pBuf.Success(false);
		throw std::invalid_argument("DataAcquisition bufferCopyIn error");
	}
}
