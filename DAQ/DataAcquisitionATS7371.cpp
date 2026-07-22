#include "DataAcquisitionATS7371.h"

#include "AlazarError.h"
#include "AlazarApi.h"
#include "AlazarCmd.h"

#include "DaqCalibration.h"
#include "../Common/DataBuffer.h"


#include<iostream>
#include <stdio.h>
#include <string.h>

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




DataAcquisitionATS7371::DataAcquisitionATS7371(char *) 
{
    m_pBuffer = 0;
    m_AcquisitionMode = 0;
    m_samplesPerSec = 0.0;
    U32 systemId = 1;
    U32 boardId = 1;
    m_boardHandle = AlazarGetBoardBySystemID(systemId, boardId);
    if (m_boardHandle == NULL)
    {
        LOG4CPLUS_ERROR(_logger,"Error: Unable to open board system Id : board Id: "<<systemId<<boardId);
        return ;
    }
    ConfigureBoard();
    bStartAcquisition = false;
};

BOOL DataAcquisitionATS7371::ConfigureBoard()
{
    RETURN_CODE retCode;

    // TODO: Specify the sample rate (see sample rate id below)
    m_samplesPerSec = 1000000000.0;

    // TODO: Select clock parameters as required to generate this sample rate.
    //
    // For example: if samplesPerSec is 100.e6 (100 MS/s), then:
    // - select clock source INTERNAL_CLOCK and sample rate SAMPLE_RATE_100MSPS
    // - select clock source FAST_EXTERNAL_CLOCK, sample rate SAMPLE_RATE_USER_DEF, and connect a
    //   100 MHz signal to the EXT CLK BNC connector.

    //cslong 20220929
    //retCode = AlazarSetCaptureClock(m_boardHandle,
    //                                INTERNAL_CLOCK,
    //                                SAMPLE_RATE_1000MSPS,
    //                                CLOCK_EDGE_RISING,
    //                                0);

    retCode = AlazarSetCaptureClock(m_boardHandle,
        FAST_EXTERNAL_CLOCK,
        SAMPLE_RATE_USER_DEF,
        CLOCK_EDGE_RISING,
        1);

    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarSetCaptureClock failed :"<<AlazarErrorToText(retCode));
        return FALSE;
    }


    // TODO: Select channel A input parameters as required

    retCode = AlazarInputControlEx(m_boardHandle,
        CHANNEL_A,
        DC_COUPLING,
        INPUT_RANGE_PM_400_MV,
        IMPEDANCE_50_OHM);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarInputControlEx failed : "<<AlazarErrorToText(retCode));
        return FALSE;
    }

    // TODO: Select channel B input parameters as required

    retCode = AlazarInputControlEx(m_boardHandle,
        CHANNEL_B,
        DC_COUPLING,
        INPUT_RANGE_PM_400_MV,
        IMPEDANCE_50_OHM);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarInputControlEx failed:"<<AlazarErrorToText(retCode));
        return FALSE;
    }

    // TODO: Select trigger inputs and levels as required

    //cslong 20220929
    //retCode = AlazarSetTriggerOperation(boardHandle,
    //                                    TRIG_ENGINE_OP_J,
    //                                    TRIG_ENGINE_J,
    //                                    TRIG_CHAN_A,
    //                                    TRIGGER_SLOPE_POSITIVE,
    //                                    150,
    //                                    TRIG_ENGINE_K,
    //                                    TRIG_DISABLE,
    //                                    TRIGGER_SLOPE_POSITIVE,
    //                                    128);

    retCode = AlazarSetTriggerOperation(m_boardHandle,
        TRIG_ENGINE_OP_J,
        TRIG_ENGINE_J,
        TRIG_EXTERNAL,//////////////&&&&&&&&
        TRIGGER_SLOPE_POSITIVE,
        150,
        TRIG_ENGINE_K,
        TRIG_DISABLE,
        TRIGGER_SLOPE_POSITIVE,
        128);

    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarSetTriggerOperation failed :"<<AlazarErrorToText(retCode));
        return FALSE;
    }

    // TODO: Select external trigger parameters as required

    retCode = AlazarSetExternalTrigger(m_boardHandle,
        DC_COUPLING,
        ETR_1V_50OHM);

    // TODO: Set trigger delay as required.

    double triggerDelay_sec = 0;
    U32 triggerDelay_samples = (U32)(triggerDelay_sec * m_samplesPerSec + 0.5);
    retCode = AlazarSetTriggerDelay(m_boardHandle, triggerDelay_samples);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarSetTriggerDelay failed :"<<AlazarErrorToText(retCode));
        return FALSE;
    }

    // TODO: Set trigger timeout as required.

    // NOTE:
    // The board will wait for a for this amount of time for a trigger event.  If a trigger event
    // does not arrive, then
    // the board will automatically trigger. Set the trigger timeout value to 0 to force the board
    // to wait forever for a
    // trigger event.
    //
    // IMPORTANT:
    // The trigger timeout value should be set to zero after appropriate trigger parameters have
    // been determined,
    // otherwise the board may trigger if the timeout interval expires before a hardware trigger
    // event arrives.

    double triggerTimeout_sec = 0;
    U32 triggerTimeout_clocks = (U32)(triggerTimeout_sec / 10.e-6 + 0.5);

    retCode = AlazarSetTriggerTimeOut(m_boardHandle, triggerTimeout_clocks);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarSetTriggerTimeOut failed:"<<AlazarErrorToText(retCode));
        return FALSE;
    }

    // TODO: Configure AUX I/O connector as required
    retCode = AlazarConfigureAuxIO(m_boardHandle, AUX_IN_TRIGGER_ENABLE, TRIGGER_SLOPE_POSITIVE);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarConfigureAuxIO failed:"<<AlazarErrorToText(retCode));
        return FALSE;
    }

}

DataAcquisitionATS7371::~DataAcquisitionATS7371() 
{
    if (m_pBuffer != NULL)
    {
        delete[] m_pBuffer;
        m_pBuffer = NULL;
    }
};
void DataAcquisitionATS7371::setDaqCalibration(DaqCalibration* daqCalibration) 
{
    m_pDaqCali = daqCalibration;
    // There are no pre-trigger samples in NPT mode
    U32 preTriggerSamples = 0;

    // TODO: Select the number of post-trigger samples per record
    //U32 postTriggerSamples = 2048;

    m_postTriggerSamples = daqCalibration->m_uiNumPixels;  //4092 error ;4090 err ;   4094  err

    // TODO: Specify the number of records per DMA buffer 
    U32 recordsPerBuffer = daqCalibration->m_uiNumAscan;


    // TODO: Specify the total number of buffers to capture
    U32 buffersPerAcquisition = daqCalibration->m_uiNumBscan* daqCalibration->m_uiNumBscanRepeat;

    // TODO: Select which channels to capture (A, B, or both)
    U32 channelMask = CHANNEL_A;

    // TODO: Select if you wish to save the sample data to a file
    BOOL saveData = true;

    // Calculate the number of enabled channels from the channel mask
    int channelCount = 0;
    int channelsPerBoard = 2;
    for (int channel = 0; channel < channelsPerBoard; channel++)
    {
        U32 channelId = 1U << channel;
        if (channelMask & channelId)
            channelCount++;
    }
    RETURN_CODE retCode;
    // Get the sample size in bits, and the on-board memory size in samples per channel
    U8 bitsPerSample=12;
    U32 maxSamplesPerChannel;
    retCode = AlazarGetChannelInfo(m_boardHandle, &maxSamplesPerChannel, &bitsPerSample);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger,"Error: AlazarGetChannelInfo failed: "<<AlazarErrorToText(retCode));
        return ;
    }

    // Calculate the size of each DMA buffer in bytes
    //U8 bitsPerSample = 12;
    float bytesPerSample = (float)((bitsPerSample + 7) / 8);
    U32 samplesPerRecord = preTriggerSamples + m_postTriggerSamples;
    U32 bytesPerRecord = (U32)(bytesPerSample * samplesPerRecord +
        0.5); // 0.5 compensates for double to integer conversion 
    m_bytesPerBuffer = bytesPerRecord * recordsPerBuffer * channelCount;

    // Create a data file if required
    FILE* fpData = NULL;


    if (saveData)
    {
        //std::string strpostTriggerSamples = "P" + std::to_string(postTriggerSamples) + "_" +
        //    "A" + std::to_string(recordsPerBuffer) + "_" + "B" + std::to_string(buffersPerAcquisition) + "_M4_3";
        //std::string str = "data_" + strpostTriggerSamples + ".bin";

        //printf("save file:   %s  \n", str.c_str());
        //fpData = fopen(str.c_str(), "wb");
        fpData = fopen("data.bin", "wb");
        if (fpData == NULL)
        {
            printf("Error: Unable to create data file -- %u\n", GetLastError());
            return ;
        }
    }
    BOOL success = TRUE;

    // Allocate memory for DMA buffers
    //BOOL success = TRUE;
    //U32 bufferIndex;
    //for (bufferIndex = 0; (bufferIndex < BUFFER_COUNT) && success; bufferIndex++)
    //{
    //    if (BufferArray[bufferIndex] != NULL)
    //    {
    //        AlazarFreeBufferU16(m_boardHandle, BufferArray[bufferIndex]);
    //    }

    //    // Allocate page aligned memory
    //    BufferArray[bufferIndex] =
    //        (U16*)AlazarAllocBufferU16(m_boardHandle, m_bytesPerBuffer);
    //    if (BufferArray[bufferIndex] == NULL)
    //    {
    //        LOG4CPLUS_ERROR(_logger, "Error: Alloc %u bytes failed:" << m_bytesPerBuffer);
    //        success = FALSE;
    //    }
    //}
    if (m_pBuffer != NULL)
    {
        delete[] m_pBuffer;
        m_pBuffer = NULL;
    }
    m_pBuffer = new U16[m_bytesPerBuffer];

    // Configure the record size
    if (success)
    {
        retCode = AlazarSetRecordSize(m_boardHandle, preTriggerSamples, m_postTriggerSamples);
        if (retCode != ApiSuccess)
        {
            LOG4CPLUS_ERROR(_logger, "Error: AlazarSetRecordSize failed:" << AlazarErrorToText(retCode));
            success = FALSE;
        }
    }
};
void DataAcquisitionATS7371::startAcquire() 
{

    BOOL success = TRUE;
    U32 bufferIndex;
    RETURN_CODE retCode;
    U32 channelMask = CHANNEL_A;
    // There are no pre-trigger samples in NPT mode
    U32 preTriggerSamples = 0;

    // TODO: Specify the total number of buffers to capture
    U32 buffersPerAcquisition = m_pDaqCali->m_uiNumBscan* m_pDaqCali->m_uiNumBscanRepeat;
    // TODO: Specify the number of records per DMA buffer 
    U32 recordsPerBuffer = m_pDaqCali->m_uiNumAscan;
    U8 bitsPerSample = 12;
    float bytesPerSample = (float)((bitsPerSample + 7) / 8);
    U32 samplesPerRecord = preTriggerSamples + m_postTriggerSamples;
    U32 bytesPerRecord = (U32)(bytesPerSample * samplesPerRecord +
        0.5); // 0.5 compensates for double to integer conversion 
    m_bytesPerBuffer = bytesPerRecord * recordsPerBuffer * 1;


    //LOG4CPLUS_TRACE(_logger, "begin DataAcquisitionATS7371::startAcquire ");

    m_CopyDataCnt = 0;

    // Configure the board to make an NPT AutoDMA acquisition
    if (success)
    {
        //U32 recordsPerAcquisition = 0x7FFFFFFF;
        U32 recordsPerAcquisition = recordsPerBuffer * buffersPerAcquisition;

        U32 admaFlags = ADMA_EXTERNAL_STARTCAPTURE | ADMA_NPT | ADMA_FIFO_ONLY_STREAMING | ADMA_ALLOC_BUFFERS; //      

        retCode = AlazarBeforeAsyncRead(m_boardHandle, channelMask, -(long)preTriggerSamples,
            samplesPerRecord, recordsPerBuffer, recordsPerAcquisition,
            admaFlags);
        if (retCode != ApiSuccess)
        {
            LOG4CPLUS_ERROR(_logger, "Error: AlazarBeforeAsyncRead failed:" << AlazarErrorToText(retCode));
            success = FALSE;
        }
    }
    //LOG4CPLUS_TRACE(_logger, "end DataAcquisitionATS7371::AlazarBeforeAsyncRead "<< success);


    // Arm the board system to wait for a trigger event to begin the acquisition
    if (success)
    {
        RETURN_CODE retCode = AlazarStartCapture(m_boardHandle);
        if (retCode != ApiSuccess)
        {
            LOG4CPLUS_ERROR(_logger, "Error: AlazarStartCapture failed :"<<AlazarErrorToText(retCode));
            success = FALSE;
        }
    }

    bStartAcquisition = true;
    //LOG4CPLUS_TRACE(_logger, "End DataAcquisitionATS7371::startAcquire ");
};


void DataAcquisitionATS7371::copyData(DataBuffer& pBuf) 
{ 
    // There are no pre-trigger samples in NPT mode
    U32 preTriggerSamples = 0;
    // TODO: Specify the total number of buffers to capture
    U32 buffersPerAcquisition = m_pDaqCali->m_uiNumBscan * m_pDaqCali->m_uiNumBscanRepeat;
    // TODO: Specify the number of records per DMA buffer 
    U32 recordsPerBuffer = m_pDaqCali->m_uiNumAscan;
    U8 bitsPerSample = 12;
    float bytesPerSample = (float)((bitsPerSample + 7) / 8);
    U32 samplesPerRecord = preTriggerSamples + m_postTriggerSamples;
    U32 bytesPerRecord = (U32)(bytesPerSample * samplesPerRecord +
        0.5); // 0.5 compensates for double to integer conversion 
    m_bytesPerBuffer = bytesPerRecord * recordsPerBuffer * 1;


    //cslong 模拟相机数据返回
    bool   isSimTest = false;
    string strTestFile = "c:\\testData\\202308_3D_2.5x2.5_P0015.bin";
    try
    {
        pBuf.InitLen();

        BOOL success = TRUE;
        RETURN_CODE retCode;

        U32 buffersCompleted = 0;
        INT64 bytesTransferred = 0;
        int bufferIndex = 0;

        ifstream is;
        if (isSimTest)
        {
            is.open(strTestFile, ios::in | ios::binary);
        }

        while (buffersCompleted < buffersPerAcquisition)
        {
            // TODO: Set a buffer timeout that is longer than the time
            //       required to capture all the records in one buffer.
            U32 timeout_ms = 5000;

            // Wait for the buffer at the head of the list of available buffers
            // to be filled by the board.
            bufferIndex = buffersCompleted % BUFFER_COUNT;
             
            //bufferIndex = m_CopyDataCnt % BUFFER_COUNT;
            // m_CopyDataCnt++;

            //U16* pBuffer = BufferArray[bufferIndex];


            if (isSimTest)
            {
                if (m_pBuffer == NULL)
                {
                    m_pBuffer = new U16[m_bytesPerBuffer];
                }
                if (is)
                {
                    if (m_AcquisitionMode == 3)
                    {
                        srand(clock());
                        int num = rand() % 4; //保证测试的数据是privew 的4倍，保证浏览图像有变化
                        is.seekg(m_bytesPerBuffer * 2 * num, ios::beg);
                    }
                    is.read(reinterpret_cast<char*>(m_pBuffer), m_bytesPerBuffer * 2);
                }
                else
                {
                    memset(m_pBuffer, 100, m_bytesPerBuffer);
                }
                retCode = ApiSuccess;
            }
            else
            {
                //LOG4CPLUS_TRACE(_logger, "begin AlazarWaitAsyncBufferComplete ");

                //retCode = AlazarWaitNextAsyncBufferComplete(m_boardHandle, pBuffer, m_bytesPerBuffer, timeout_ms);
                //retCode = AlazarWaitAsyncBufferComplete(m_boardHandle, pBuffer, timeout_ms);
                retCode = AlazarWaitNextAsyncBufferComplete(m_boardHandle, m_pBuffer, m_bytesPerBuffer, timeout_ms);
                
               // LOG4CPLUS_TRACE(_logger, "End AlazarWaitAsyncBufferComplete ");
            }

            if (retCode == ApiSuccess)
            {
                int dddd = 60;
               // printf("retCode == ApiSuccess  %i\n", buffersCompleted);
                // This buffer is complete, but there are more buffers in the acquisition.
            }
            else if (retCode == ApiTransferComplete)
            {
                int dddd = 60;
               // printf("retCode == ApiTransferComplete  %i \n", buffersCompleted);
                // This buffer is complete, and it is the last buffer of the acqusition.
            }
            else
            {
                pBuf.Success(false);
                printf("Error: AlazarWaitNextAsyncBufferComplete failed -- %s\n", AlazarErrorToText(retCode));

                LOG4CPLUS_WARN(_logger, "buffersCompleted :" << buffersCompleted << "buffersPerAcquisition:" << buffersPerAcquisition<< " "<< AlazarErrorToText(retCode));
                success = FALSE;
            }

            if (success)
            {

                buffersCompleted++;
                
                if (!isSimTest)
                {
                    //#pragma omp parallel for
                    //for (int i = 0; i < m_pDaqCali->m_uiNumAscan * m_postTriggerSamples; ++i)
                    //{
                    //    m_pBuffer[i] = m_pBuffer[i] >> 4;
                    //}
                }
                pBuf.bufferCopyInAdd((unsigned short*)m_pBuffer, m_pDaqCali->m_uiNumAscan * m_postTriggerSamples);

                // The buffer is full and has been removed from the list
                // of buffers available for the board

                //buffersCompleted++;
                //bytesTransferred += bytesPerBuffer;

                // TODO: Process sample data in this buffer.

                // NOTE:
                //
                // While you are processing this buffer, the board is already filling the next
                // available buffer(s).
                //
                // You MUST finish processing this buffer and post it back to the board before
                // the board fills all of its available DMA buffers and on-board memory.
                //
                // Samples are arranged in the buffer as follows: S0A, S0B, ..., S1A, S1B, ...
                // with SXY the sample number X of channel Y.
                //
                // A 12-bit sample code is stored in the most significant bits of in each 16-bit
                // sample value. 
                // Sample codes are unsigned by default. As a result:
                // - a sample code of 0x0000 represents a negative full scale input signal.
                // - a sample code of 0x8000 represents a ~0V signal.
                // - a sample code of 0xFFFF represents a positive full scale input signal.  
                //if (saveData)
                //{
                //    // Write record to file
                //    size_t bytesWritten = fwrite(pBuffer, sizeof(BYTE), bytesPerBuffer, fpData);
                //    if (bytesWritten != bytesPerBuffer)
                //    {
                //        printf("Error: Write buffer %u failed -- %u\n", buffersCompleted,
                //            GetLastError());
                //        success = FALSE;
                //    }
                //}


            }

            // Add the buffer to the end of the list of available buffers.

            // If the acquisition failed, exit the acquisition loop
            if (!success)
                break;

            // Display progress
           // printf("Completed %u buffers\r", buffersCompleted);
        }
        if (isSimTest)
        {
            is.close();
        }
    }
    catch (std::exception& ex) {
        throw std::invalid_argument("DataAcquisition bufferCopyIn error");
    }
};

void DataAcquisitionATS7371::ResetAcquisition()
{
    
};

bool  DataAcquisitionATS7371::IsStartAcquire()
{ 
    return bStartAcquisition; 
};
void DataAcquisitionATS7371::stopAcquire() 
{
    // Arm the board system to wait for a trigger event to begin the acquisition

    RETURN_CODE retCode = AlazarAbortAsyncRead(m_boardHandle);
    if (retCode != ApiSuccess)
    {
        LOG4CPLUS_ERROR(_logger, "Error: AlazarAbortAsyncRead failed :" << AlazarErrorToText(retCode));
    }
    bStartAcquisition = false;
};
void DataAcquisitionATS7371::setAcquireMode(int mode) 
{ 
    m_AcquisitionMode = mode;
};