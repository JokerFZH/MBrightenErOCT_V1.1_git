#include "DataAcquisitionApi.h"
#include <fstream>

#include "DataAcquisitionUsb.h"
#include "DaqCalibration.h"
#include "DataAcquisitionATS7371.h"
#include "DataAcquisitionAcqiris.h"
#include "DataAcquisitionAcqirisSA331.h"


#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
#include <log4cplus/helpers/loglog.h>
#include <time.h>
using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

DataAcquisitionApi::DataAcquisitionApi(std::string boardType, const char * resource)
{
	if (boardType == "Acqiris")
	{
		//m_pDaq = new DataAcquisitionAcqiris();
		m_pDaq = new DataAcquisitionAcqirisSA331(NULL);
	}

	else if (boardType == "ATS7371")
	{
		m_pDaq = new DataAcquisitionATS7371(NULL);
	}
	else if (boardType == "Test")
	{
		m_pDaq = new iDataAcquisition(NULL);
	}
	else 
	{
		m_pDaq = new DataAcquisitionUsb(NULL);
	}

	LOG4CPLUS_INFO(_logger, "DataAcquisitionApi(): ");
	m_pDaqCali = new DaqCalibration();
}


DataAcquisitionApi::~DataAcquisitionApi(void)
{
	delete m_pDaq; m_pDaq = NULL;
	delete m_pDaqCali; m_pDaqCali = NULL;
}

void DataAcquisitionApi::generateDaq()
{
	//m_pDaq = new DataAcquisition(m_pDaqCali);
	//DAQ_LOGGER_TRACE << __FUNCTION__<< "  beg  DataAcquisitionApi::generateDaq";;
	m_pDaq->setDaqCalibration(m_pDaqCali);
	//DAQ_LOGGER_TRACE << __FUNCTION__<< " end  DataAcquisitionApi::generateDaq";;
}

void DataAcquisitionApi::setDaqCalibration(uInt_32 uiNumPixel, uInt_32 uiNumAscan, uInt_32 uiNumBscan, uInt_32 uiNumBscanRepeat, uInt_32 uiNumBscanAvgRepeat,float fExposureTime, uInt_32 uiPackageSize)
{
	//m_pDaqCali = new DaqCalibration(uiNumPixel, uiNumAscan, uiNumBscan);
	///DAQ_LOGGER_TRACE << __FUNCTION__;
	m_pDaqCali->setDaqCalibration(uiNumPixel, uiNumAscan, uiNumBscan, uiNumBscanRepeat, uiNumBscanAvgRepeat, fExposureTime, uiPackageSize);
	//DAQ_LOGGER_TRACE << __FUNCTION__;
	generateDaq();
}
void DataAcquisitionApi::startDataAcquire()
{
	//debug @Tao 09/29/16
	/*std::ofstream logfile("log_trace.txt",std::ofstream::app);
	logfile<<__FUNCTION__<< "start data acquire"<<std::endl;
	logfile.close();*/
	//DAQ_LOGGER_TRACE << __FUNCTION__<< "  beg  startDataAcquire";;
	m_pDaq->startAcquire();
	//DAQ_LOGGER_TRACE << __FUNCTION__<< "  end  startDataAcquire";
	
}

bool  DataAcquisitionApi::IsStartDataAcquire()
{
	return m_pDaq->IsStartAcquire();
}

void DataAcquisitionApi::ResetAcquisition()
{
	m_pDaq->ResetAcquisition();
}
void DataAcquisitionApi::stopDataAcquire()
{
	m_pDaq->stopAcquire();
}
void DataAcquisitionApi::copyData(DataBuffer& pBuf)
{
	m_pDaq->copyData(pBuf);
}
void DataAcquisitionApi::getData(void* pBuf, __int64 maxFrame, __int64& recActualFrame) 
{
	m_pDaq->getData(pBuf, maxFrame, recActualFrame);
}
void DataAcquisitionApi::setAcquireMode(int mode)
{
	m_pDaq->setAcquireMode(mode);
}

void DataAcquisitionApi::setSnakeScan(bool isSnake)
{
	m_pDaqCali->setSnakeScan(isSnake);
}

void DataAcquisitionApi::setRoundScan(int isRound)

{	m_pDaqCali->setRoundScan(isRound);
}