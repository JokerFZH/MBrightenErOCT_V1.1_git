#include "AwgTrigArt9312N.h"
//#include "Art_DAQ.h"
#include <windows.h>  

#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

#define ArtDAQSuccess                                   (0)
#define ArtDAQFailed(error)                             ((error)<0)
#define ArtDAQSuccessed(error)                          ((error)==0)

#define ArtDAQErrChk(functionCall) if( ArtDAQFailed(error=(functionCall)) ) goto Error; else

typedef int             int32;
typedef unsigned long      uInt32;
typedef uInt32      bool32;
typedef unsigned long long uInt64;

#define ArtDAQ_Val_GroupByChannel                                          0   // Group by Channel
#define ArtDAQ_Val_GroupByScanNumber                                       1   // Group by Scan Number

#define ArtDAQ_Val_Rising                                                  10280 // Rising
#define ArtDAQ_Val_Falling                                                 10171 // Falling
#define ArtDAQ_Val_FiniteSamps                                             10178 // Finite Samples
#define ArtDAQ_Val_ContSamps                                               10123 // Continuous Samples
#define ArtDAQ_Val_Volts                                                   10348 // Volts


#define AWGFailed(error)                            ((error)>0)
#define AWGErrChk(functionCall) if( AWGFailed(error=(functionCall)) ) goto Error; else
#define ArtDAQ_Failed(error)                            ((error)<0)
#define ArtDAQ_ErrChk(functionCall) if( ArtDAQ_Failed(error=(functionCall)) ) goto Error; else

typedef int32(*Dll_funcVoid)(TaskHandle taskHandle);
typedef int32(*Dll_funcCharArrayVoid)(const char taskName[], TaskHandle* taskHandle);
typedef int32(*Dll_funcHandCharCharPara)(TaskHandle taskHandle, const char physicalChannel[], const char nameToAssignToChannel[], float64 minVal, float64 maxVal, int32 units, const char customScaleName[]);
typedef int32(*Dll_funcHandCarFloatPara)(TaskHandle taskHandle, const char source[], float64 rate, int32 activeEdge, int32 sampleMode, uInt64 sampsPerChan);
typedef int32(*Dll_funcHandIntBoolPara)(TaskHandle taskHandle, int32 numSampsPerChan, bool32 autoStart, float64 timeout, bool32 dataLayout, const float64 writeArray[], int32* sampsPerChanWritten, bool32* reserved);
typedef int32(*Dll_funcCharInt)(char errorString[], uInt32 bufferSize);
typedef int32(*Dll_funcHandBool)(TaskHandle taskHandle, bool32* isTaskDone);

Dll_funcVoid ArtDAQ_ResetDevice = NULL;
Dll_funcVoid ArtDAQ_StartTask = NULL;
Dll_funcVoid ArtDAQ_StopTask = NULL;
Dll_funcVoid ArtDAQ_ClearTask = NULL;
Dll_funcCharArrayVoid ArtDAQ_CreateTask = NULL;
Dll_funcHandCharCharPara ArtDAQ_CreateAOVoltageChan = NULL;
Dll_funcHandCarFloatPara ArtDAQ_CfgSampClkTiming = NULL;
Dll_funcHandIntBoolPara ArtDAQ_WriteAnalogF64 = NULL;
Dll_funcCharInt ArtDAQ_GetExtendedErrorInfo = NULL;
Dll_funcHandBool ArtDAQ_IsTaskDone = NULL;
static HINSTANCE hdll = LoadLibrary(L"Art_DAQ.dll"); // 使用LoadLibrary加载

static void loadAPI()
{
	ArtDAQ_ResetDevice = (Dll_funcVoid)GetProcAddress(hdll, "ArtDAQ_ResetDevice");  // 对外开放的接口
	if (ArtDAQ_ResetDevice == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_ResetDevice error");
	}

	ArtDAQ_StartTask = (Dll_funcVoid)GetProcAddress(hdll, "ArtDAQ_StartTask");  // 对外开放的接口
	if (ArtDAQ_StartTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_StartTask error");
	}

	ArtDAQ_StopTask = (Dll_funcVoid)GetProcAddress(hdll, "ArtDAQ_StopTask");  // 对外开放的接口
	if (ArtDAQ_StopTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_StopTask error");
	}

	ArtDAQ_ClearTask = (Dll_funcVoid)GetProcAddress(hdll, "ArtDAQ_ClearTask");  // 对外开放的接口
	if (ArtDAQ_ClearTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_ClearTask error");
	}

	ArtDAQ_CreateTask = (Dll_funcCharArrayVoid)GetProcAddress(hdll, "ArtDAQ_CreateTask");  // 对外开放的接口
	if (ArtDAQ_CreateTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_CreateTask error");
	}

	ArtDAQ_CreateAOVoltageChan = (Dll_funcHandCharCharPara)GetProcAddress(hdll, "ArtDAQ_CreateAOVoltageChan");  // 对外开放的接口
	if (ArtDAQ_CreateAOVoltageChan == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_CreateAOVoltageChan error");
	}
	ArtDAQ_CfgSampClkTiming = (Dll_funcHandCarFloatPara)GetProcAddress(hdll, "ArtDAQ_CfgSampClkTiming");  // 对外开放的接口
	if (ArtDAQ_CfgSampClkTiming == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_CfgSampClkTiming error");
	}

	ArtDAQ_WriteAnalogF64 = (Dll_funcHandIntBoolPara)GetProcAddress(hdll, "ArtDAQ_WriteAnalogF64");  // 对外开放的接口
	if (ArtDAQ_WriteAnalogF64 == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_WriteAnalogF64 error");
	}

	ArtDAQ_GetExtendedErrorInfo = (Dll_funcCharInt)GetProcAddress(hdll, "ArtDAQ_GetExtendedErrorInfo");  // 对外开放的接口
	if (ArtDAQ_GetExtendedErrorInfo == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_GetExtendedErrorInfo error");
	}

	ArtDAQ_IsTaskDone = (Dll_funcHandBool)GetProcAddress(hdll, "ArtDAQ_IsTaskDone");  // 对外开放的接口
	if (ArtDAQ_IsTaskDone == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: ArtDAQ_IsTaskDone error");
	}
}

AwgTrigArt9312N::AwgTrigArt9312N()
{
	loadAPI();

	if (ArtDAQ_ResetDevice != NULL)
	{
		ArtDAQ_ResetDevice("Dev1");
	}
	taskHandle = 0;
	m_errBuff = new char[2048];
	m_traj = NULL;
}

AwgTrigArt9312N::AwgTrigArt9312N(DacCalibration& pDacCali)
{
	m_errBuff = new char[2048];
	taskHandle = 0;
	setAwgCard(pDacCali, 0);
}

AwgTrigArt9312N::~AwgTrigArt9312N()
{
	delete[] m_errBuff;
}

bool AwgTrigArt9312N::triggerTrajectory(bool isStart )
{
	if (hdll== NULL) return false;
	LOG4CPLUS_INFO(_logger, "begin DOC  triggerTrajectory ");
	int			error = 0;
	if (taskHandle != 0)
	{
		ArtDAQ_StopTask(taskHandle);
		ArtDAQ_ClearTask(taskHandle);
		taskHandle = 0;
	}

	/*********************************************/
	// ArtDAQ Configure Code
	/*********************************************/
	ArtDAQErrChk(ArtDAQ_CreateTask("", &taskHandle));


	uInt64 Number  = awg_input.size()/3;
	if (m_traj != NULL)
	{
		Number = m_traj->dacInputData.size() / 3;
	}

	if (Number == 0)
	{
		int  re = 90;
	}
	//ao0   对应 外部的   相机触发
	//ao1  对应 外部的    A轴
	//ao2  对应 外部的    b轴
	ArtDAQErrChk(ArtDAQ_CreateAOVoltageChan(taskHandle, "Dev1/ao0:2", "", -10.0, 10.0, ArtDAQ_Val_Volts, ""));
	ArtDAQErrChk(ArtDAQ_CfgSampClkTiming(taskHandle, "", Rate, ArtDAQ_Val_Rising, ArtDAQ_Val_FiniteSamps, Number));

	if (isStart)
	{
		int32   	written;
		if (m_traj != NULL)
		{
			ArtDAQErrChk(ArtDAQ_WriteAnalogF64(taskHandle, Number, isStart ? 1 : 0, 10.0, ArtDAQ_Val_GroupByScanNumber, this->m_traj->dacInputData.data(), &written, NULL));
			//bool32 isTaskDone = 0;
			//while (true)
			//{
			//	ArtDAQErrChk(ArtDAQ_IsTaskDone(taskHandle, &isTaskDone));
			//	if (isTaskDone) {
			//		break;
			//	}
			//}
		}
		else
		{
			ArtDAQErrChk(ArtDAQ_WriteAnalogF64(taskHandle, Number, isStart ? 1 : 0, 10.0, ArtDAQ_Val_GroupByScanNumber, this->awg_input.data(), &written, NULL));
		}
	}

	m_isStart = true;
	if (error == 0)
	{
		error = 22;
	}
	LOG4CPLUS_INFO(_logger, "Bnd DOC  triggerTrajectory ");
	return true;
Error:
	if (ArtDAQFailed(error))
	{
		ArtDAQ_GetExtendedErrorInfo(m_errBuff, 2048);
		LOG4CPLUS_ERROR(_logger, m_errBuff);
	}
	if (taskHandle != 0) {
		/*********************************************/
		// ArtDAQ Stop Code
		/*********************************************/
		ArtDAQ_StopTask(taskHandle);
		ArtDAQ_ClearTask(taskHandle);
		taskHandle = 0;
	}
	if (ArtDAQFailed(error))
		printf("ArtDAQ Error: %s\n", m_errBuff);
	ArtDAQ_ResetDevice("Dev1");
	return false;
}

bool AwgTrigArt9312N::isTrajTaskDone(long long* TrajNum)
{
	*TrajNum = 0;
	if (m_traj == NULL)
	{
		return false;
	}
	*TrajNum = m_traj->dacInputData.size() / 3;
	return m_isStart;


	if (!m_isStart)
	{
		return false;
	}
	if (taskHandle != 0)
	{
		bool32 isTaskDone = 0;
		ArtDAQ_IsTaskDone(taskHandle, &isTaskDone);
		if (isTaskDone) {
			return true;
		}
		else {
			return false;
		}
	}
	else
	{
		return true;
	}
}
void AwgTrigArt9312N::InitTrajTaskDone()
{
	m_isStart = false;
}

bool AwgTrigArt9312N::triggerStart(bool isTrajectoryStart)
{
	if (ArtDAQ_StartTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "ArtDAQ_StartTask is null.");
		return false;
	}
	uInt64 Number = awg_input.size() / 3;
	double* data = this->awg_input.data();
	if (m_traj != NULL)
	{
		Number = m_traj->dacInputData.size() / 3;
		data = this->m_traj->dacInputData.data();
	}
	int			error = 0;
	if (isTrajectoryStart)
	{
		if (taskHandle != 0)
		{
			ArtDAQ_StopTask(taskHandle);
		}
		error = ArtDAQ_WriteAnalogF64(taskHandle, Number, 1, 10.0, ArtDAQ_Val_GroupByScanNumber, data, NULL, NULL);

		m_isStart = true;
	}
	else
	{
		error = ArtDAQ_WriteAnalogF64(taskHandle, Number, 1, 10.0, ArtDAQ_Val_GroupByScanNumber, data, NULL, NULL);
	}
	return true;

}
bool AwgTrigArt9312N::triggerStart(double* data, long long len, bool isSync)
{
	int			error = 0;
	static int number = 0; len / 3;

	double* dataSend = data;
	//不是一个人任务
	if (number != len / 3)
	{
		number = len / 3;
		if (taskHandle != 0)
		{
			ArtDAQ_StopTask(taskHandle);
			ArtDAQ_ClearTask(taskHandle);
			taskHandle = 0;
		}
	}

	int sendNum = number;
	if (sendNum % 16 != 0)
	{
		sendNum = ((sendNum + 15) / 16) * 16;
		dataSend = new double[sendNum * 3];
		memcpy(dataSend, data, len*sizeof(double));
		for (int i = 0; i < sendNum- number; ++i)
		{
			dataSend[(number+i) * 3] = dataSend[(number - 1) * 3];
			dataSend[(number + i) * 3 + 1] = dataSend[(number - 1) * 3 + 1];
			dataSend[(number + i) * 3 + 2] = dataSend[(number - 1) * 3 + 2];
		}
	}


	if (taskHandle != 0)
	{
		ArtDAQ_StopTask(taskHandle);
	}
	else
	{
		ArtDAQErrChk(ArtDAQ_CreateTask("", &taskHandle));

		int32 written;
		//ao0   对应 外部的   相机触发
		//ao1  对应 外部的    A轴
		//ao2  对应 外部的    b轴
		ArtDAQErrChk(ArtDAQ_CreateAOVoltageChan(taskHandle, "Dev1/ao0:2", "", -10.0, 10.0, ArtDAQ_Val_Volts, ""));
		ArtDAQErrChk(ArtDAQ_CfgSampClkTiming(taskHandle, "", Rate, ArtDAQ_Val_Rising, ArtDAQ_Val_FiniteSamps, sendNum));
	}


	ArtDAQErrChk(ArtDAQ_WriteAnalogF64(taskHandle, sendNum, 1, 10.0, ArtDAQ_Val_GroupByScanNumber, dataSend, NULL, NULL));

	
	bool32 isTaskDone = 0;
	clock_t t1 = clock();
	long long timeOutMs = (number* 1000.0)/ Rate+1000;//ms
	while(isSync)
	{
		ArtDAQErrChk(ArtDAQ_IsTaskDone(taskHandle, &isTaskDone));
		if (isTaskDone) {

			break;
		}
		if ((clock() - t1) > (timeOutMs)) {
			LOG4CPLUS_ERROR(_logger, "ArtDAQ_IsTaskDone TIME OUT:20000");
			break;
		}

	}
Error:
	if (sendNum % 16 != 0)
	{
		delete[] dataSend;
	}
	if (ArtDAQFailed(error))
	{
		ArtDAQ_GetExtendedErrorInfo(m_errBuff, 2048);
		LOG4CPLUS_ERROR(_logger, m_errBuff);
		return false;
	}
	return true;
}
void AwgTrigArt9312N::close()
{
	int error;
	//stop the background  trig
	//if (taskHandle!= 0)
	//{
	//	ArtDAQ_StopTask(taskHandle);
	//	ArtDAQ_ClearTask(taskHandle);
	//	taskHandle = 0;
	//}

//Error:
	//if(ArtDAQFailed(error) )
	//	ArtDAQ_GetExtendedErrorInfo(m_errBuff,2048);
	//throw std::invalid_argument(m_errBuff);
}


bool AwgTrigArt9312N::setAOPortData(double* data, int portFlag)
{
	int error;
	if (taskHandle!= 0)
	{
		ArtDAQ_StopTask(taskHandle);
		ArtDAQ_ClearTask(taskHandle);
		taskHandle = 0;
	}

	ArtDAQErrChk(ArtDAQ_CreateTask("", &taskHandle));

	Rate = 400000;
	Rate = m_pDacCali.m_ulTrajGenRate;
	uInt64 Number = 1024;//数据小了板块不发数据
	awg_input.clear();
	for (int i = 0; i < Number; ++i)
	{
		awg_input.push_back(data[0]);
		awg_input.push_back(data[1]);
		awg_input.push_back(data[2]);
	}

	int32 written;
	//ao0   对应 外部的   相机触发
	//ao1  对应 外部的    A轴
	//ao2  对应 外部的    b轴
	ArtDAQErrChk(ArtDAQ_CreateAOVoltageChan(taskHandle, "Dev1/ao0:2", "", -10.0, 10.0, ArtDAQ_Val_Volts, ""));
	ArtDAQErrChk(ArtDAQ_CfgSampClkTiming(taskHandle, "", Rate, ArtDAQ_Val_Rising, ArtDAQ_Val_FiniteSamps, Number));



	ArtDAQErrChk(ArtDAQ_WriteAnalogF64(taskHandle, Number, 1, 10.0, ArtDAQ_Val_GroupByScanNumber, this->awg_input.data(), &written, NULL));
	bool32 isTaskDone = 0;
	clock_t t1 = clock();
	while (true)
	{
		ArtDAQErrChk(ArtDAQ_IsTaskDone(taskHandle, &isTaskDone));
		if ((clock() - t1) > 1000) {
			ArtDAQ_StopTask(taskHandle);
			ArtDAQ_ClearTask(taskHandle);
			taskHandle = 0;
			LOG4CPLUS_ERROR(_logger, "ArtDAQ_IsTaskDone TIME OUT:20000");
			break;
		}
		if (isTaskDone) {
			ArtDAQ_StopTask(taskHandle);
			ArtDAQ_ClearTask(taskHandle);
			taskHandle = 0;
			break;
		}
	}

Error:
	if (ArtDAQFailed(error))
	{
		ArtDAQ_GetExtendedErrorInfo(m_errBuff, 2048);
		LOG4CPLUS_ERROR(_logger, "ArtDAQ_GetExtendedErrorInfo ERROR :" << m_errBuff);
		return -1;
	}

	return 0;
}