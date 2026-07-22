#include "DataAcquisition.h"
#include "MAQEngine.h"
#include "DAQ_logger.h"
#include <ctime>
#include <fstream>
using namespace std;

DataAcquisition::DataAcquisition()
{
	m_ulAscanList = new unsigned long[20000];  //[20000]
	m_pDaqCali = NULL;
    m_pSession = NULL;
    m_pMemory  = NULL;
	std::cout << "DataAcquisition::DataAcquisition" << std::endl;

}

DataAcquisition::DataAcquisition(DaqCalibration* daqCalibration)
{
	std::cout << "DataAcquisition::DataAcquisition" << std::endl;
	m_ulAscanList = new unsigned long[20000];
	m_pDaqCali = NULL;
    m_pSession = NULL;
    m_pMemory  = NULL;
    setDaqCalibration(daqCalibration);
}

DataAcquisition::~DataAcquisition()
{

	delete [] m_ulAscanList;

	if (this->m_pMemory)
	{
		if (!StopGrabImage(m_pMemory))
			throw std::invalid_argument("DataAcquisition StopGrabImage error");

		if (!DeallocateQueMemory(m_pMemory))
			throw std::invalid_argument("DataAcquisition StopGrabImage error");
	}
	if (!EndSession(m_pSession)) {
		throw std::invalid_argument("DataAcquisition stopAcquire error");
	}
}

void DataAcquisition::setDaqCalibration(DaqCalibration* daqCalibration)
{
	m_pDaqCali = daqCalibration;
    //m_pSession = InitializeSession("img0", m_pDaqCali->m_uiNumPixels, m_pDaqCali->m_uiNumAscan);
	m_pSession = InitializeSession(daqCalibration->m_sCardName.c_str(), m_pDaqCali->m_uiNumPixels, m_pDaqCali->m_uiNumAscan);
    //cslong  Ö¸ÕëÎªnull    &m_pSession == 0 
	if (m_pSession == NULL) {
		DAQ_LOGGER_ERROR << __FUNCTION__ << " InitializeSession error";
        throw std::invalid_argument("DataAcquisition InitializeSession error");
    }
    //std::fill_n(m_ulAscanList, m_pDaqCali->m_uiNumBscan * (1+ m_pDaqCali->m_uiNumBscanRepeat), m_pDaqCali->m_uiNumAscan);
	std::fill_n(m_ulAscanList, m_pDaqCali->m_uiNumBscan * (m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat), m_pDaqCali->m_uiNumAscan);
	//DAQ_LOGGER_DEBUG << __FUNCTION__ << " m_ulAscanList len " << m_pDaqCali->m_uiNumBscan * (m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat);
	clock_t start = 0, end = 0;
	ofstream outfile("timing_daq.txt", ofstream::app);
	start = clock();
	if (&m_pSession == 0) {
		m_pSession = InitializeSession("img0", m_pDaqCali->m_uiNumPixels, m_pDaqCali->m_uiNumAscan);
		end = clock();
		outfile << "init session:\t" << end - start << std::endl;
		start = end;
		if (&m_pSession == 0) {
			DAQ_LOGGER_ERROR << __FUNCTION__ << " InitializeSession error";
			throw std::invalid_argument("DataAcquisition InitializeSession error");
		}
	}

	struct InitAcqBlock *ab = (struct InitAcqBlock *)m_pSession;
	try
	{
		m_pMemory = AllocateACQMemory(ab, m_pDaqCali->m_uiNumPixels, m_ulAscanList, m_pDaqCali->m_uiNumBscan * (m_pDaqCali->m_uiNumBscanAvgRepeat * m_pDaqCali->m_uiNumBscanRepeat), 1);
		end = clock();
		outfile << "alloc memory:\t" << end - start << std::endl;
		start = end;
		/*DAQ_LOGGER_DEBUG<<"	pixels:"<<m_pDaqCali->m_uiNumPixels<<"	no A scan:"<<m_ulAscanList[0]<<"	no B scan:"<<m_pDaqCali->m_uiNumBscan<<"	B scan avg repeat:"
		<<m_pDaqCali->m_uiNumBscanAvgRepeat<<"	no Bscan repeat:"<<m_pDaqCali->m_uiNumBscanRepeat;*/
	}
	catch (std::exception &ex)
	{
		DAQ_LOGGER_ERROR << __FUNCTION__ << " AllocateACQMemory error";
		stopAcquire();
		throw std::invalid_argument("DataAcquisition AllocateACQMemory error");
	}
	//DAQ_LOGGER_TRACE << __FUNCTION__ << " InitializeSession done";
	InitGrabImage(m_pMemory);
	std::cout << "finish the InitGrabImage" << std::endl;
}


void DataAcquisition::startAcquire()
{
	void* image = NULL;
	try
	{
		DAQ_LOGGER_TRACE<<__FUNCTION__<<"	start acquiring data....";
		image = StartGrabImage(m_pMemory);
		DAQ_LOGGER_TRACE<<__FUNCTION__<<"	end acquiring data....";
	} catch (std::exception &ex)
	{
		DAQ_LOGGER_ERROR << __FUNCTION__ << " StartGrabImage error";
		stopAcquire();
		throw std::invalid_argument("DataAcquisition StartGrabImage error");
	}

    if (&image == 0)
    {
        if (!StopGrabImage(m_pMemory) || !DeallocateQueMemory(m_pMemory))
		{
			DAQ_LOGGER_ERROR << __FUNCTION__ << " StopGrabImage or DeallocateQueMemory error";
			stopAcquire();
            throw std::invalid_argument("DataAcquisition StopGrabImage error");
		}
    }
}

void DataAcquisition::stopAcquire()
{
    /*if (!EndSession(m_pSession)) {
        throw std::invalid_argument("DataAcquisition stopAcquire error");
    }*/
}


void DataAcquisition::copyData(DataBuffer *pBuf)
{
	if (m_pMemory == NULL)
	{
		throw std::invalid_argument("DataAcquisition::copyData  error m_pMemory == null ");
		return ;
	}
    struct AcqBlock* ab = (struct AcqBlock *)m_pMemory;
    for (int i = 0; i < 1; i++) // INTERATION = 1
	{
		unsigned long buffersize;
		try{
			buffersize = QueImage(m_pMemory, m_ulAscanList, i);
			//DAQ_LOGGER_DEBUG<<__FUNCTION__<<"	bufffersize:	"<<buffersize;
		} catch (std::exception &ex) {
			throw std::invalid_argument("DataAcquisition QueImage error");
		}

		/*
		try{
			SaveQueImage(ab, "E:\\test\\raw_data", m_ulAscanList, buffersize, i+1);
		} catch (std::exception &ex) {
			throw std::invalid_argument("DataAcquisition SaveQueImage error");
		}
        */

		try{
			pBuf->bufferCopyIn((*ab).MemQue + i * buffersize, buffersize);
		} catch (std::exception &ex) {
			throw std::invalid_argument("DataAcquisition bufferCopyIn error");
		}
    }

	//revised by Tao;
    /*if(!StopGrabImage(m_pMemory))
		throw std::invalid_argument("DataAcquisition StopGrabImage error");

	if(!DeallocateQueMemory(m_pMemory))
		throw std::invalid_argument("DataAcquisition StopGrabImage error");*/

}
