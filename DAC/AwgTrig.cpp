#include "AwgTrig.h"
//#include "cbw.h"
#include <fstream>
//#include "NIDAQmx.h"
#include <windows.h>  

#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
//#include <log4cplus/helpers/sleep.h>
#include <log4cplus/helpers/loglog.h>
using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

typedef int             int32;
typedef unsigned long      uInt32;
typedef uInt32      bool32;
typedef unsigned long long uInt64;

#define DAQmx_Val_GroupByChannel                                          0   // Group by Channel
#define DAQmx_Val_GroupByScanNumber                                       1   // Group by Scan Number

#define DAQmx_Val_Rising                                                  10280 // Rising
#define DAQmx_Val_Falling                                                 10171 // Falling
#define DAQmx_Val_FiniteSamps                                             10178 // Finite Samples
#define DAQmx_Val_ContSamps                                               10123 // Continuous Samples
#define DAQmx_Val_Volts                                                   10348 // Volts


#define AWGFailed(error)                            ((error)>0)
#define AWGErrChk(functionCall) if( AWGFailed(error=(functionCall)) ) goto Error; else
#define DAQmxFailed(error)                            ((error)<0)
#define DAQmxErrChk(functionCall) if( DAQmxFailed(error=(functionCall)) ) goto Error; else

typedef int32(*Dll_funcVoid)(TaskHandle taskHandle);
typedef int32(*Dll_funcCharArrayVoid)(const char taskName[], TaskHandle* taskHandle);
typedef int32(*Dll_funcHandCharCharPara)(TaskHandle taskHandle, const char physicalChannel[], const char nameToAssignToChannel[], float64 minVal, float64 maxVal, int32 units, const char customScaleName[]);
typedef int32(*Dll_funcHandCarFloatPara)(TaskHandle taskHandle, const char source[], float64 rate, int32 activeEdge, int32 sampleMode, uInt64 sampsPerChan);
typedef int32(*Dll_funcHandIntBoolPara)(TaskHandle taskHandle, int32 numSampsPerChan, bool32 autoStart, float64 timeout, bool32 dataLayout, const float64 writeArray[], int32* sampsPerChanWritten, bool32* reserved);
typedef int32(*Dll_funcCharInt)(char errorString[], uInt32 bufferSize);
typedef int32(*Dll_funcHandBool)(TaskHandle taskHandle, bool32* isTaskDone);



Dll_funcVoid DAQmxStopTask = NULL;
Dll_funcVoid DAQmxClearTask = NULL;
Dll_funcCharArrayVoid DAQmxCreateTask = NULL;
Dll_funcHandCharCharPara DAQmxCreateAOVoltageChan = NULL;
Dll_funcHandCarFloatPara DAQmxCfgSampClkTiming = NULL;
Dll_funcHandIntBoolPara DAQmxWriteAnalogF64 = NULL;
Dll_funcCharInt DAQmxGetExtendedErrorInfo = NULL;
Dll_funcHandBool DAQmxIsTaskDone = NULL;
HINSTANCE hdll = LoadLibrary(L"nicaiu.dll"); // 使用LoadLibrary加载

void loadAPI()
{
	DAQmxStopTask = (Dll_funcVoid)GetProcAddress(hdll, "DAQmxStopTask");  // 对外开放的接口
	if (DAQmxStopTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxStopTask error");
	}

	DAQmxClearTask = (Dll_funcVoid)GetProcAddress(hdll, "DAQmxClearTask");  // 对外开放的接口
	if (DAQmxClearTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxClearTask error");
	}

	DAQmxCreateTask = (Dll_funcCharArrayVoid)GetProcAddress(hdll, "DAQmxCreateTask");  // 对外开放的接口
	if (DAQmxCreateTask == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxCreateTask error");
	}

	DAQmxCreateAOVoltageChan = (Dll_funcHandCharCharPara)GetProcAddress(hdll, "DAQmxCreateAOVoltageChan");  // 对外开放的接口
	if (DAQmxCreateAOVoltageChan == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxCreateAOVoltageChan error");
	}
	DAQmxCfgSampClkTiming = (Dll_funcHandCarFloatPara)GetProcAddress(hdll, "DAQmxCfgSampClkTiming");  // 对外开放的接口
	if (DAQmxCfgSampClkTiming == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxCfgSampClkTiming error");
	}

	DAQmxWriteAnalogF64 = (Dll_funcHandIntBoolPara)GetProcAddress(hdll, "DAQmxWriteAnalogF64");  // 对外开放的接口
	if (DAQmxWriteAnalogF64 == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxWriteAnalogF64 error");
	}

	DAQmxGetExtendedErrorInfo = (Dll_funcCharInt)GetProcAddress(hdll, "DAQmxGetExtendedErrorInfo");  // 对外开放的接口
	if (DAQmxGetExtendedErrorInfo == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxGetExtendedErrorInfo error");
	}

	DAQmxIsTaskDone = (Dll_funcHandBool)GetProcAddress(hdll, "DAQmxIsTaskDone");  // 对外开放的接口
	if (DAQmxIsTaskDone == NULL)
	{
		LOG4CPLUS_ERROR(_logger, "load Api: DAQmxIsTaskDone error");
	}
}

AwgTrig::AwgTrig()
{
	taskHandle = 0;
	m_errBuff = new char[2048];

	loadAPI();

}

AwgTrig::AwgTrig(DacCalibration& pDacCali)
{
	m_errBuff = new char[2048];
	taskHandle = 0;
	setAwgCard(pDacCali,0);
}

AwgTrig::~AwgTrig()
{
	delete[] m_errBuff;
}


//cslong    修改
//bool AwgTrig::triggerTrajectory()
//{
//	int error;
//	//int Options = BACKGROUND | CONTINUOUS | SIMULTANEOUS;
//	AWGErrChk(cbStopBackground(this->boardNum, AOFUNCTION));
//	int Options = SIMULTANEOUS;
//	AWGErrChk(cbAOutScan(boardNum, /*lowChan*/0, /*highChan*/3, this->awg_input.size(), &Rate, Gain, this->awg_input.data(), Options));
//	return true;
//Error:
//	if (AWGFailed(error))
//	{
//		cbGetErrMsg(error, this->m_errBuff);
//	}
//	DAC_LOGGER_ERROR << __FUNCTION__ << "\t\t Awg triggerTrajectory error";
//	DAC_LOGGER_ERROR << __FUNCTION__ << "\t\t " << m_errBuff;
//	throw std::invalid_argument(m_errBuff);
//	return false;
//}

bool AwgTrig::triggerTrajectory()
{
 	LOG4CPLUS_INFO(_logger,"begin DOC  triggerTrajectory ");
	int			error=0;
	if (taskHandle!= 0)
	{
		DAQmxStopTask(taskHandle);
		DAQmxClearTask(taskHandle);
		taskHandle = 0;
	}

	/*********************************************/
	// DAQmx Configure Code
	/*********************************************/
	DAQmxErrChk (DAQmxCreateTask("DAQtrigger",&taskHandle));


	uInt64 Number  = awg_input.size()/3;
	if (m_traj != NULL)
	{
		Number = m_traj->dacInputData.size() / 3;
	}

	if (Number == 0)
	{
		int  re = 90;
	}
	//ao0   对应 外部的   xiji
	//ao1  对应 外部的    A轴
	//ao2  对应 外部的    b轴
	//DAQmxErrChk (DAQmxCreateAOVoltageChan(taskHandle,"Dev1/ao0:2","",-10.0,10.0,DAQmx_Val_Volts,""));
	//DAQmxErrChk (DAQmxCfgSampClkTiming(taskHandle,"",Rate,DAQmx_Val_Rising,DAQmx_Val_FiniteSamps,this->awg_input.size()/3));

	/*********************************************/
	// DAQmx Write Code
	/*********************************************/
	//DAQmxErrChk (DAQmxWriteAnalogF64(taskHandle,this->awg_input.size()/3,0,10.0,DAQmx_Val_GroupByScanNumber,this->awg_input.data(),NULL,NULL));




	DAQmxErrChk(DAQmxCreateAOVoltageChan(taskHandle, "Dev1/ao0:2", "", -10.0, 10.0, DAQmx_Val_Volts, ""));
	DAQmxErrChk (DAQmxCfgSampClkTiming(taskHandle,"",Rate,DAQmx_Val_Rising,DAQmx_Val_FiniteSamps,Number));
	
	
	//DAQmxErrChk (DAQmxWriteAnalogF64(taskHandle,Number,1,10.0,DAQmx_Val_GroupByScanNumber,this->awg_input.data(),NULL,NULL));
	

	if (m_traj != NULL)
	{
		DAQmxErrChk(DAQmxWriteAnalogF64(taskHandle, Number, 1, 10.0, DAQmx_Val_GroupByScanNumber, this->m_traj->dacInputData.data(), NULL, NULL));
	}
	else
	{
		DAQmxErrChk(DAQmxWriteAnalogF64(taskHandle, Number, 1, 10.0, DAQmx_Val_GroupByScanNumber, this->awg_input.data(), NULL, NULL));
	}

	isStart = true;
	if (error==0)
	{
		error=22;
	}
	LOG4CPLUS_INFO(_logger, "Bnd DOC  triggerTrajectory ");
	return true;
Error:
	if( DAQmxFailed(error) )
		DAQmxGetExtendedErrorInfo(m_errBuff,2048);
	if( taskHandle!=0 ) {
		/*********************************************/
		// DAQmx Stop Code
		/*********************************************/
		DAQmxStopTask(taskHandle);
		DAQmxClearTask(taskHandle);
		taskHandle = 0;
	}
	if( DAQmxFailed(error) )
		printf("DAQmx Error: %s\n",m_errBuff);
	return false;
}

bool AwgTrig::isTrajTaskDone(int *TrajNum)
{
	if (m_traj == NULL)
	{
		return false;
	}
	*TrajNum = m_traj->dacInputData.size() / 3;
	return isStart;

	if (!isStart)
	{
		return false;
	}
	if (taskHandle != 0)
	{
		bool32 isTaskDone = 0;
		DAQmxIsTaskDone(taskHandle, &isTaskDone);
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
void AwgTrig::InitTrajTaskDone() 
{ 
	isStart = false; 
}

bool AwgTrig::triggerStart()
{
	if (taskHandle != 0)
	{
		bool32 isTaskDone = 0;
		DAQmxIsTaskDone(taskHandle, &isTaskDone);
		int i = 0;
		while (!isTaskDone)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
			//sleepmillis(2);
			DAQmxIsTaskDone(taskHandle, &isTaskDone);
			++i;
			if (i > 1000) { 
				break; 
			}
		}

		DAQmxStopTask(taskHandle);
		int Number  = awg_input.size()/3;
		DAQmxWriteAnalogF64(taskHandle, Number, 1, 10.0, DAQmx_Val_GroupByScanNumber, this->awg_input.data(), NULL, NULL);
		isStart = true;
	}
	return true;
}
void AwgTrig::close()
{
	int error;
	//stop the background  trig
	//if (taskHandle!= 0)
	//{
	//	DAQmxStopTask(taskHandle);
	//	DAQmxClearTask(taskHandle);
	//	taskHandle = 0;
	//}

//Error:
//	if( DAQmxFailed(error) )
//		DAQmxGetExtendedErrorInfo(m_errBuff,2048);
//
//	DAC_LOGGER_ERROR << __FUNCTION__ << "\t\t Awg close error";
//	DAC_LOGGER_ERROR << __FUNCTION__ << "\t\t " << m_errBuff;
//	throw std::invalid_argument(m_errBuff);
}


void AwgTrig::SetLogFlag(int flag)
{ 
	m_logFlag = flag;
}


bool AwgTrig::SetData(std::vector <double> data, char * port) 
{
    int	error = 0;
    if (taskHandle != 0)
    {
		DAQmxErrChk(DAQmxStopTask(taskHandle));
		DAQmxErrChk(DAQmxClearTask(taskHandle));
        taskHandle = 0;
    }
    /*********************************************/
    // DAQmx Configure Code
    /*********************************************/
    DAQmxErrChk(DAQmxCreateTask("DAQtrigger", &taskHandle));


    uInt64 Number = data.size();


    DAQmxErrChk(DAQmxCreateAOVoltageChan(taskHandle, port, "", -10.0, 10.0, DAQmx_Val_Volts, ""));
    DAQmxErrChk(DAQmxCfgSampClkTiming(taskHandle, "", Rate, DAQmx_Val_Rising, DAQmx_Val_FiniteSamps, Number));

    DAQmxErrChk(DAQmxWriteAnalogF64(taskHandle, Number, 1, 10.0, DAQmx_Val_GroupByScanNumber, data.data(), NULL, NULL));

    isStart = true;
    if (error == 0)
    {
        error = 22;
    }
    return true;
Error:
    if (DAQmxFailed(error))
        DAQmxGetExtendedErrorInfo(m_errBuff, 2048);
    if (taskHandle != 0) {
        /*********************************************/
        // DAQmx Stop Code
        /*********************************************/
        DAQmxStopTask(taskHandle);
        DAQmxClearTask(taskHandle);
        taskHandle = 0;
    }
    if (DAQmxFailed(error))
        printf("DAQmx Error: %s\n", m_errBuff);
    return false;
};