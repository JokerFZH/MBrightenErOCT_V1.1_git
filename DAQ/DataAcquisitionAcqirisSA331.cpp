#include "DataAcquisitionAcqirisSA331.h"


#include "DaqCalibration.h"
#include "../Common/DataBuffer.h"

#include <omp.h>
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
#include "../Util/readini.h"

using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));



#include <string>
using std::string;
#include <vector>
using std::vector;
#include <fstream>
using std::ofstream;
using std::ios_base;
#include <iostream>
using std::cerr;
#include <iomanip>
using std::setw;
using std::hex;
using std::setfill;
#include <chrono>
using std::chrono::seconds;
using std::chrono::milliseconds;
using std::chrono::system_clock;
#include <thread>
using std::this_thread::sleep_for;


#pragma region 全局定以
#include <Aq4Ssoct_MDll.h>

#include <string>
using std::string;
#include <vector>
using std::vector;
#include <fstream>
using std::ofstream;
using std::ios_base;
#include <iostream>
using std::cerr;
#include <iomanip>
using std::setw;
using std::hex;
using std::setfill;
#include <chrono>
using std::chrono::seconds;
using std::chrono::milliseconds;
using std::chrono::system_clock;
#include <cstring>
using std::strcmp;
#include <thread>
using std::this_thread::sleep_for;

// Utility function to check status error during driver API call.
ViStatus st_g;
void checkApiCallImpl(ViStatus status, char const* functionName);
#define checkApiCallRes(st,call) do { st = call; checkApiCallImpl(st, #call); } while (false)
#define checkApiCall(call) do { st_g = call; checkApiCallImpl(st_g, #call); } while (false)
// Utility function to write the current configuration of #session into a file
void WriteConfig();

// Instrument's handle
static ViSession session = VI_NULL;

// User Configuration

// Channel and stream names
char octChannelName[64] = "Channel1";
char octStreamName[64] = "StreamCh1";
char  kClkChannelName[64] = "Channel3";
char kClkStreamName[64] = "StreamCh3";
const char descrStreamName[] = "StreamDescr";

// Output file names
const char configFileName[] = "Aq4Ssoct_configuration.cfg";
const std::string octDataFileName("Aq4Ssoct_OctStream.bin");
const std::string kClkDataFileName("Aq4Ssoct_KClockStream.bin");
const std::string descrDataFileName("Aq4Ssoct_Descriptor.bin");

// Edit resource and options as needed. Resource is ignored if option Simulate=true.
// To get it easily type "lspxi" in a command line window.
char AcqMDResource[100] = "PXI8::0::0::INSTR";

///////////////////////////////////////////////////////////////////////////////
// Configure the channels.
// Set the full scale for the OCT channel (IN1) and the K-clock channel (IN2 for SA2xx or IN3 for SA331).
// You can check your signal levels by using the AQ4 SS-OCT GUI.
ViReal64 octChannelRange =0.8, octChannelOffset = 0;
ViReal64 kClkChannelRange = 1.1, kClkChannelOffset = 0.4;
///////////////////////////////////////////////////////////////////////////////
// Configure the A-scan sub-system
//
// Select the acquisition size in terms of number of samples.
// In the standard configuration acquisitionSize= aScanSize.
// The acquisitionSize can be different(>= ) of the aScanSize. In this case a dowsampling is performed
// by the acquisitionSize / aScanSize ratio.
static ViInt32 acquisitionSize = 4992;   //2048   6976  3456
// Select the trigger mechanism.
// Possible values:
// - AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE
//   Positive edge of the A-scan trigger
// - AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE
//   Negating edge of the A-scan trigger
const ViInt32 primarySweepSync = AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE;
// Specifies whether the secondary sweep for the A-scans is enabled.
// This choice depends on the light source characteristics.
const ViBoolean secondarySweepEnabled = VI_FALSE;

///////////////////////////////////////////////////////////////////////////////
// Configure the A-scan trigger sub-system
//
// Set the A-scan trigger level in volts.
const ViReal64 trLevel = 1;
// Set the relative trigger delay for the primary sweep with respect to the OCT channel.
// A value of 0 means that the A-scan trigger and the OCT and K clock signals are aligned.
static ViInt32 trMdDelayPrimarySweep = 112, trDelaySecondarySweep = 0;

///////////////////////////////////////////////////////////////////////////////
//Configure the image attributes
//
// Select type of data to readout :
// - AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW
//   Raw data
// - AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED
//   Remapped data
//cslong
//const ViInt32 dataFormat = AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED;
 const ViInt32 dataFormat = AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED;
// Select the A-scan size in number of samples hence the number of points of the FFT.
// Because the FFT takes only powers of 2, if the A-Scan size is not a power of 2 it is padded with zeroes
// to the next power of 2 before computing the FFT.
static ViInt64 aScanSize = 4096;//
// Select the B-scan size in terms of number of A-scans and when a B-scan should be acquired.
// Possible trigger mode are:
// - AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING
//   Free running (next acquisition starts immediately at the end of the previous B-scan)
// - AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE
//   Wait for a software trigger send by Aq4Ssoct_SendBScanSoftwareTrigger
// - AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER
//   B-scan sync (waiting on a pulse on IO2 to starts the acquisition of the next B-scan)
static ViInt32 bScanSize = 4096;
//cslong
static ViInt32  bScanDelay = 0, bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING;// AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING;
// Select the C-scan size in terms of number of B-scans and when a C-scan should start.
// Possible trigger mode are:
// - AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING
//   Free running (next acquisition starts immediately at the end of the previous B-scan)
// - AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE
//   Wait for a software trigger send by Aq4Ssoct_SendBScanSoftwareTrigger
// - AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER
//   C-scan sync (waiting for a pulse on IO3 to starts the acquisition of the next C-scan)
static ViInt32 cScanSize = 1;
const ViInt32 cScanDelay = 0, cScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING;

// Generate or not the descriptors
//cslong 
const ViBoolean descriptorEnabled = VI_FALSE;//VI_TRUE

///////////////////////////////////////////////////////////////////////////////
// Configure the K-Clock attributes
//
static ViInt32 kClkDelayPrimarySweep = 0, kClkDelaySecondarySweep = 0;
// Digital filter on the K clock channel.
// Possible values:
// - AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED
//   No filter
// - AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DEFAULT
//   Additional filtering to be used for digital K-Clock or noisy K-Clock
// - AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_CUSTOM
//   Custom filter loaded with Aq4Ssoct_SetKClockFilter
const ViInt32 kClkFilterMode = AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED;

const ViReal64 kClkHilbertGain = 1.0;
const ViInt32 kClkHilbertOffset = 0;

///////////////////////////////////////////////////////////////////////////////
// Readout and acquisition duration
// Set the stop condition for the test program.The first one reached will determine
// when the application stops.
ViInt32 maxAScansToRead = bScanSize * cScanSize;
static auto duration = seconds(20);

// Set the minimum number of A-scans to fetch for each readout time
// Allow to fine tune the PCIe throughput vs the expected latency.
// Some recommended value can be found in the chapter performance optimization
// of the SS-OCT User Manual.
static ViInt32 nbrAScansToFetch = 100;



void checkApiCallImpl(ViStatus status, char const* functionName)
{
    ViInt32 ErrorCode;
    ViChar ErrorMessage[1024];
    string input;

    if (status > 0) // Warning occurred.
    {
        Aq4Ssoct_GetError(session, &ErrorCode, sizeof(ErrorMessage), ErrorMessage);
        cerr << "** Warning during " << functionName << ": " << hex << setfill('0') << setw(8) << ErrorCode << ", " << ErrorMessage;
        LOG4CPLUS_WARN(_logger, "DAQ SA331 warn!" << functionName);
    }
    else if (status < 0) // Error occurred.
    {
        Aq4Ssoct_GetError(session, &ErrorCode, sizeof(ErrorMessage), ErrorMessage);
        cerr << "** Error during " << functionName << ": " << hex << setfill('0') << setw(8) << ErrorCode << ", " << ErrorMessage;
        cerr << "\nDone - Press enter to exit";
        //getchar();
        //exit(-1);
        LOG4CPLUS_INFO(_logger, "DAQ SA331 error!" << ErrorMessage<< "  "<< functionName);
        LOG4CPLUS_ERROR(_logger, "DAQ SA331 error!"<< functionName);
    }
}

void WriteConfig()
{
    LOG4CPLUS_INFO(_logger, "WriteConfig 开始执行");
    ViChar str[128] = { '\0' };
    ViChar instrumentModel[128] = { '\0' };
    ViReal64 real64 = 0.0;
    ViInt32 int32 = 0;
    ViBoolean boolean = VI_FALSE;

    ofstream os1;

    os1.open(configFileName, ios_base::out | ios_base::trunc);

    /* Info */
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_SPECIFIC_DRIVER_DESCRIPTION, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_SPECIFIC_DRIVER_DESCRIPTION=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_MANUFACTURER, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_INSTRUMENT_MANUFACTURER=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_SPECIFIC_DRIVER_REVISION, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_SPECIFIC_DRIVER_REVISION=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_MODEL, sizeof(instrumentModel), instrumentModel));
    os1 << "AQ4SSOCT_ATTR_INSTRUMENT_MODEL=" << instrumentModel << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_INFO_SERIAL_NUMBER_STRING, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_INSTRUMENT_INFO_SERIAL_NUMBER_STRING=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_INFO_OPTIONS, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_INSTRUMENT_INFO_OPTIONS=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_FIRMWARE_REVISION, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_INSTRUMENT_FIRMWARE_REVISION=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_IO_RESOURCE_DESCRIPTOR, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_IO_RESOURCE_DESCRIPTOR=" << str << '\n';

    /*- AScan */
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_ASCAN_PRIMARY_SWEEP_SYNC, &int32));
    os1 << "AQ4SSOCT_ATTR_ASCAN_PRIMARY_SWEEP_SYNC=";
    switch (int32)
    {
    case AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE:
        os1 << "AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE\n";
        break;
    case AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE:
        os1 << "AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE\n";
        break;
    case AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_ASCAN_PULSE:
        os1 << "AQ4SSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_ASCAN_PULSE\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }
    checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, "", AQ4SSOCT_ATTR_ASCAN_SECONDARY_SWEEP_ENABLED, &boolean));
    os1 << "AQ4SSOCT_ATTR_ASCAN_SECONDARY_SWEEP_ENABLED=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViReal64(session, "", AQ4SSOCT_ATTR_ASCAN_TRIGGER_LEVEL, &real64));
    os1 << "AQ4SSOCT_ATTR_ASCAN_TRIGGER_LEVEL=" << real64 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_ASCAN_TRIGGER_DELAY_PRIMARY_SWEEP, &int32));
    os1 << "AQ4SSOCT_ATTR_ASCAN_TRIGGER_DELAY_PRIMARY_SWEEP=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_ASCAN_TRIGGER_DELAY_SECONDARY_SWEEP, &int32));
    os1 << "AQ4SSOCT_ATTR_ASCAN_TRIGGER_DELAY_SECONDARY_SWEEP=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_ASCAN_ACQUISITION_SIZE, &int32));
    os1 << "AQ4SSOCT_ATTR_ASCAN_ACQUISITION_SIZE=" << int32 << '\n';

    /*- Image */
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_IMAGE_ASCAN_SIZE, &int32));
    os1 << "AQ4SSOCT_ATTR_IMAGE_ASCAN_SIZE=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_IMAGE_BSCAN_SIZE, &int32));
    os1 << "AQ4SSOCT_ATTR_IMAGE_BSCAN_SIZE=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE, &int32));
    os1 << "AQ4SSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE=";
    switch (int32)
    {
    case AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE:
        os1 << "AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE\n";
        break;
    case AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER:
        os1 << "AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER\n";
        break;
    case AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING:
        os1 << "AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_IMAGE_CSCAN_SIZE, &int32));
    os1 << "AQ4SSOCT_ATTR_IMAGE_CSCAN_SIZE=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_IMAGE_CSCAN_TRIGGER_MODE, &int32));
    os1 << "AQ4SSOCT_ATTR_IMAGE_CSCAN_TRIGGER_MODE=";
    switch (int32)
    {
    case AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE:
        os1 << "AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE\n";
        break;
    case AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER:
        os1 << "AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER\n";
        break;
    case AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING:
        os1 << "AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }

    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_IMAGE_DATA_FORMAT, &int32));
    os1 << "AQ4SSOCT_ATTR_IMAGE_DATA_FORMAT=";
    switch (int32)
    {
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_HALF_LOW:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_HALF_LOW\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_HALF_LOW:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_HALF_LOW\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_PHASE:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_PHASE\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_COMPLEX:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_COMPLEX\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_PHASE:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_PHASE\n";
        break;
    case AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED:
        os1 << "AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }

    checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, "", AQ4SSOCT_ATTR_IMAGE_DESCRIPTOR_ENABLED, &boolean));
    os1 << "AQ4SSOCT_ATTR_IMAGE_DESCRIPTOR_ENABLED=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';

    /*- KClock */
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP, &int32));
    os1 << "AQ4SSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_KCLOCK_DELAY_SECONDARY_SWEEP, &int32));
    os1 << "AQ4SSOCT_ATTR_KCLOCK_DELAY_SECONDARY_SWEEP=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViReal64(session, "", AQ4SSOCT_ATTR_KCLOCK_HILBERT_GAIN, &real64));
    os1 << "AQ4SSOCT_ATTR_KCLOCK_HILBERT_GAIN=" << real64 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_KCLOCK_HILBERT_OFFSET, &int32));
    os1 << "AQ4SSOCT_ATTR_KCLOCK_HILBERT_OFFSET=" << int32 << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViInt32(session, "", AQ4SSOCT_ATTR_KCLOCK_FILTER_MODE, &int32));
    os1 << "AQ4SSOCT_ATTR_KCLOCK_FILTER_MODE=";
    switch (int32)
    {
    case AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED:
        os1 << "AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED\n";
        break;
    case AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DEFAULT:
        os1 << "AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_DEFAULT\n";
        break;
    case AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_CUSTOM:
        os1 << "AQ4SSOCT_VAL_KCLOCK_FILTER_MODE_CUSTOM\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }

    /*- ControlIO */
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "ControlIO1", AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL|ControlIO1=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "ControlIO2", AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL|ControlIO2=" << str << '\n';
    checkApiCall(Aq4Ssoct_GetAttributeViString(session, "ControlIO3", AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL, sizeof(str), str));
    os1 << "AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL|ControlIO3=" << str << '\n';

    /*- Channels */
    for (auto  channelName : {octChannelName, kClkChannelName})
    {
        checkApiCall(Aq4Ssoct_GetAttributeViReal64(session, channelName, AQ4SSOCT_ATTR_VERTICAL_RANGE, &real64));
        os1 << "AQ4SSOCT_ATTR_VERTICAL_RANGE|" << channelName << "=" << real64 << '\n';

        checkApiCall(Aq4Ssoct_GetAttributeViReal64(session, channelName, AQ4SSOCT_ATTR_VERTICAL_OFFSET, &real64));
        os1 << "AQ4SSOCT_ATTR_VERTICAL_OFFSET|" << channelName << "=" << real64 << '\n';
    }

    os1.close();
    LOG4CPLUS_INFO(_logger, "WriteConfig 执行完成");
}
#pragma endregion

DataAcquisitionAcqirisSA331::DataAcquisitionAcqirisSA331(char * resource)
{
    LOG4CPLUS_INFO(_logger, "DAQ SA331 Init begins"); // 构造函数开始初始化
    ReadIni ini("../conf/Acqiris.ini");

    m_pBuffer = 0;
    m_AcquisitionMode = 0;
    m_samplesPerSec = 0.0;
    if (!load_aq4_dll_Func(L"Aq4Ssoct_64.dll"))
    {
        LOG4CPLUS_ERROR(_logger, "DAQ SA331 ,Aq4Ssoct.dll api load error!");
        return;
    }

    LOG4CPLUS_INFO(_logger, "DAQ SA331 DLL Loaded successfully"); // DLL加载成功
    std::string str = ini.GetString("MD", "resource", "PXI8::0::0::INSTR");
    memcpy_s(AcqMDResource, 99, str.c_str(), str.size());
    AcqMDResource[str.size()] = '\0';
    acquisitionSize = ini.GetInt("MD", "acquisitionSize", 3072);
    trMdDelayPrimarySweep = ini.GetInt("MD", "trMdDelayPrimarySweep", 32);
    kClkDelayPrimarySweep = ini.GetInt("MD", "kClkDelayPrimarySweep", 0);
    // 配置文件读取完成，开始配置板卡
    LOG4CPLUS_INFO(_logger, "DAQ SA331 The configuration file has been read successfully. Now, the board card configuration is starting"); 

	try {
		ConfigureBoard();
		LOG4CPLUS_INFO(_logger, "DAQ SA331 The board card configuration has been successfully completed"); // 板卡配置成功完成
	}
	catch (const std::exception& e) {
		LOG4CPLUS_ERROR(_logger, "DAQ SA331 Board card configuration is abnormal: " << e.what()); // 板卡配置异常
		throw;
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "DAQ SA331 There is an unknown abnormality in the board card configuration"); // 板卡配置发生未知异常
		throw;
	}
};

BOOL DataAcquisitionAcqirisSA331::ConfigureBoard()
{
    LOG4CPLUS_INFO(_logger, "ConfigureBoard 开始执行");
    ViChar str[128] = { '\0' };
    ViChar instrumentModel[128] = { '\0' };
    ViBoolean simulate;
    ViBoolean idQuery = VI_FALSE;
    ViBoolean reset = VI_FALSE;
    string input;

    // An input signal is necessary if the example is run in non simulated mode, otherwise
    // the acquisition will time out.
    char options[] = "Simulate=false, DriverSetup= Model=SA220P-SS6";

    LOG4CPLUS_INFO(_logger, "开始初始化驱动程序");
	LOG4CPLUS_INFO(_logger, "初始化参数 - Resource: " << AcqMDResource << ", idQuery: " << (idQuery == VI_TRUE ? "True" : "False")
		<< ", reset: " << (reset == VI_TRUE ? "True" : "False") << ", options: " << options);
    cerr << "  CPP_IVIC_SS_OCT Example Code\n\n";

    // Initialize the driver. See driver help topic "Initializing the IVI-C Driver" for additional information.
    //checkApiCall(Aq4Ssoct_InitWithOptions(AcqMDResource, idQuery, reset, options, &session));
	try {
		checkApiCall(Aq4Ssoct_InitWithOptions(AcqMDResource, idQuery, reset, options, &session));
		LOG4CPLUS_INFO(_logger, "驱动程序初始化成功，session=" << session);
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "驱动程序初始化失败，resource=" << AcqMDResource);
		return FALSE;
	}
    LOG4CPLUS_INFO(_logger, "开始读取设备属性");
    // Read and output a few attributes.
    try {
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_SPECIFIC_DRIVER_PREFIX, sizeof(str), str));
        cerr << "Driver prefix:      " << str << '\n';
        LOG4CPLUS_INFO(_logger, "Driver prefix: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_SPECIFIC_DRIVER_REVISION, sizeof(str), str));
        cerr << "Driver revision:    " << str << '\n';
        LOG4CPLUS_INFO(_logger, "Driver revision: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_SPECIFIC_DRIVER_VENDOR, sizeof(str), str));
        cerr << "Driver vendor:      " << str << '\n';
        LOG4CPLUS_INFO(_logger, "Driver vendor: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_SPECIFIC_DRIVER_DESCRIPTION, sizeof(str), str));
        cerr << "Driver description: " << str << '\n';
        LOG4CPLUS_INFO(_logger, "Driver description: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_MODEL, sizeof(instrumentModel), instrumentModel));
        cerr << "Instrument model:   " << instrumentModel << '\n';
        LOG4CPLUS_INFO(_logger, "Driver model: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_FIRMWARE_REVISION, sizeof(str), str));
        cerr << "Firmware revision:  " << str << '\n';
        LOG4CPLUS_INFO(_logger, "Driver revision: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViString(session, "", AQ4SSOCT_ATTR_INSTRUMENT_INFO_SERIAL_NUMBER_STRING, sizeof(str), str));
        cerr << "Serial number:      " << str << '\n';
        LOG4CPLUS_INFO(_logger, "Driver number: " << str);
        checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, "", AQ4SSOCT_ATTR_SIMULATE, &simulate));
        cerr << "\nSimulate:            " << (simulate == VI_TRUE ? "True" : "False") << "\n\n";
    }
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "读取设备属性失败");
		return FALSE;
	}
    LOG4CPLUS_INFO(_logger, "开始根据设备型号配置参数，model=" << instrumentModel);
    bool isSA240 = (strcmp(instrumentModel, "SA240P") == 0);

    if (strcmp(instrumentModel, "SA220P") == 0)
    {
        LOG4CPLUS_INFO(_logger, "配置SA220P参数");
        m_boardTYpe = BOARDTYPE::ADQ_220;
        aScanSize = 3072;   //3072
        //ViReal64 Channel1RangeSA2xx = 2.5, Channel1RangeU53xx = 2.0, Channel1Offset = 0.0;
        //ViReal64 Channel2RangeSA2xx = 2.5, Channel2RangeU53xx = 2.0, Channel2Offset = 0.0;

        octChannelRange = 2.5, octChannelOffset = 0;
        kClkChannelRange = 2.5, kClkChannelOffset = 0.0;

        memcpy_s(kClkChannelName, 64, "Channel2", sizeof("Channel2"));
        memcpy_s(kClkStreamName, 64, "StreamCh2", sizeof("StreamCh2"));
        //acquisitionSize = 3072;//2560

    }
    else if (strcmp(instrumentModel, "SA240P") == 0)
    {
        LOG4CPLUS_INFO(_logger, "配置SA240P参数");
        m_boardTYpe = BOARDTYPE::ADQ_240;
        aScanSize = 6144;//6144 6656    7680
        //ViReal64 channel1RrangeSA240 = 1.0, channel1RangeSA2xx = 2.5, channel1Offset = 0.0;
        //ViReal64 channel2RrangeSA240 = 1.0, channel2RangeSA2xx = 2.5, channel2Offset = 0.0;

        octChannelRange = 1.0, octChannelOffset = 0;
        kClkChannelRange = 1.0, kClkChannelOffset = 0.0;

        memcpy_s(kClkChannelName, 64, "Channel2", sizeof("Channel2"));
        memcpy_s(kClkStreamName, 64, "StreamCh2", sizeof("StreamCh2"));
        //acquisitionSize = 6144;

    }
    else if (strcmp(instrumentModel, "SA331P") == 0)
    {
        LOG4CPLUS_INFO(_logger, "配置SA331P参数");
        m_boardTYpe = BOARDTYPE::ADQ_331;
    }
	else {
		LOG4CPLUS_ERROR(_logger, "未知的设备型号: " << instrumentModel);
		return FALSE;
	}

    cerr << "\nConfiguring the OCT channel (" << octChannelName << "):\n";
    cerr << "    Range:                     " << octChannelRange << '\n';
    cerr << "    Offset:                    " << octChannelOffset << '\n';

    cerr << "\nConfiguring the K-clock channel (" << kClkChannelName << "):\n";
    cerr << "    Range:                     " << kClkChannelRange << '\n';
    cerr << "    Offset:                    " << kClkChannelOffset << '\n';
    // Configure the channels
    LOG4CPLUS_INFO(_logger, "开始配置通道");
    try {
        if (m_boardTYpe == BOARDTYPE::ADQ_331)
        {
            checkApiCall(Aq4Ssoct_ConfigureChannel(session, octChannelName, octChannelRange, octChannelOffset));
            checkApiCall(Aq4Ssoct_ConfigureChannel(session, kClkChannelName, kClkChannelRange, kClkChannelOffset));
        }
        else if (m_boardTYpe == BOARDTYPE::ADQ_220 || m_boardTYpe == BOARDTYPE::ADQ_240)
        {
            // Configure the OCT channel and K-clock channel sub-systems
            checkApiCall(Aq4Ssoct_ConfigureChannel(session, "Channel1", octChannelRange, octChannelOffset));
            checkApiCall(Aq4Ssoct_ConfigureChannel(session, "Channel2", kClkChannelRange, kClkChannelOffset));
        }
		LOG4CPLUS_INFO(_logger, "通道配置完成");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "通道配置失败");
		return FALSE;
	}
    cerr << "\nConfiguring the A-scan Sub-system\n";
    cerr << "    acquisition size:          " << acquisitionSize << '\n';
    cerr << "    primary sweep sync:        " << primarySweepSync << '\n';
    cerr << "    secondary sweep enabled:   " << secondarySweepEnabled << '\n';
    // Configure the A-scan sub-system
    LOG4CPLUS_INFO(_logger, "开始配置A-scan子系统");
    try {
    checkApiCall(Aq4Ssoct_ConfigureAScan(session, acquisitionSize, primarySweepSync, secondarySweepEnabled));
    LOG4CPLUS_INFO(_logger, "A-scan子系统配置完成");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "A-scan子系统配置失败");
		return FALSE;
	}
    cerr << "\nConfiguring the A-scan Trigger Sub-system\n";
    cerr << "    level:                     " << trLevel << '\n';
    cerr << "    primary sweep delay:       " << trMdDelayPrimarySweep << '\n';
    cerr << "    secondary sweep delay:     " << trDelaySecondarySweep << '\n';
    // Configure the A-scan trigger sub-system
    LOG4CPLUS_INFO(_logger, "开始配置A-scan触发子系统");
    try {
    checkApiCall(Aq4Ssoct_ConfigureAScanTrigger(session, trLevel, trMdDelayPrimarySweep, trDelaySecondarySweep));
	LOG4CPLUS_INFO(_logger, "A-scan触发子系统配置完成");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "A-scan触发子系统配置失败");
		return FALSE;
	}

    cerr << "\nConfiguring the image Sub-system \n";
    cerr << "    data format:               " << dataFormat << '\n';
    cerr << "    A-scan size:               " << aScanSize << '\n';
    cerr << "    B-scan size:               " << bScanSize << '\n';
    cerr << "    B-scan delay:              " << bScanDelay << '\n';
    cerr << "    B-scan trigger mode:       " << bScanTrigMode << '\n';
    cerr << "    C-scan size:               " << cScanSize << '\n';
    cerr << "    C-scan delay:              " << cScanDelay << '\n';
    cerr << "    C-scan trigger mode:       " << cScanTrigMode << '\n';

    // Configure the image attributes
 //   LOG4CPLUS_INFO(_logger, "开始配置图像子系统");
 //   try {
 //   checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
	//LOG4CPLUS_INFO(_logger, "图像子系统配置完成");
	//}
	//catch (...) {
	//	LOG4CPLUS_ERROR(_logger, "图像子系统配置失败");
	//	return FALSE;
	//}
    LOG4CPLUS_INFO(_logger, "开始设置各种属性");
    try {
    // Specify if the descriptors are generated for each A-scan
    checkApiCall(Aq4Ssoct_SetAttributeViBoolean(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_DESCRIPTOR_ENABLED, descriptorEnabled));

    checkApiCall(Aq4Ssoct_SetAttributeViString(session, "ControlIO1", AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL, "Out-AScanSync"));
    // In-BScanSync and In-CScanSync are not used in free running mode
    checkApiCall(Aq4Ssoct_SetAttributeViString(session, "ControlIO2", AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL, "In-BScanSync"));
    checkApiCall(Aq4Ssoct_SetAttributeViString(session, "ControlIO3", AQ4SSOCT_ATTR_CONTROL_IO_SIGNAL, "In-CScanSync"));

    // The following attributes depends on the light source characteristics
    cerr << "\nConfiguring the K-Clock Sub-system\n";
    cerr << "    primary sweep delay:       " << kClkDelayPrimarySweep << '\n';
    cerr << "    secondary sweep delay:     " << kClkDelaySecondarySweep << '\n';
    cerr << "    filter mode:               " << kClkFilterMode << '\n';
    cerr << "    hilbert gain:              " << kClkHilbertGain << '\n';
    cerr << "    hilbert offset:            " << kClkHilbertOffset << '\n';
    // Specifies the delay between the A-scan trigger and the K-clock for a primary sweep.
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP, kClkDelayPrimarySweep));
    // Specifies the delay between the A-scan trigger and the K-clock for a secondary sweep.
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_KCLOCK_DELAY_SECONDARY_SWEEP, kClkDelaySecondarySweep));
    // Selects if a filter is applied to the K-clock signal.
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_KCLOCK_FILTER_MODE, kClkFilterMode));
    // Specifies the gain applied to the imaginary part of the K-clock signal for the Hilbert transform.
    checkApiCall(Aq4Ssoct_SetAttributeViReal64(session, VI_NULL, AQ4SSOCT_ATTR_KCLOCK_HILBERT_GAIN, kClkHilbertGain));
    // Specifies the offset applied to the imaginary part of the K-clock signal for the Hilbert transform.
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_KCLOCK_HILBERT_OFFSET, kClkHilbertOffset));
	LOG4CPLUS_INFO(_logger, "属性设置完成");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "属性设置失败");
		return FALSE;
	}
    // Apply the configuration to the DAQ card
    LOG4CPLUS_INFO(_logger, "开始应用配置到DAQ卡");
    try {
    checkApiCall(Aq4Ssoct_ApplySetup(session));
	LOG4CPLUS_INFO(_logger, "配置应用成功");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "配置应用失败");
		return FALSE;
	}

    //WriteConfig();
    LOG4CPLUS_INFO(_logger, "开始检查校准状态");
    // Check if a self-calibration is required and perform a self-calibration if needed
    try {
    ViBoolean calibrationIsRequired = VI_TRUE;
    checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, VI_NULL, AQ4SSOCT_ATTR_CALIBRATION_IS_REQUIRED, &calibrationIsRequired));
    if (calibrationIsRequired == VI_TRUE)
    {
        LOG4CPLUS_INFO(_logger, "需要执行自校准");
        cerr << "\nTurn off or reduce power of all active signals connected to the DAQ card inputs. Press enter to continue.";

        // Perform the self-calibration.
        checkApiCall(Aq4Ssoct_SelfCalibrate(session));
        LOG4CPLUS_INFO(_logger, "自校准完成");

    }
	else {
		LOG4CPLUS_INFO(_logger, "无需执行自校准");
	}
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "校准过程失败");
		return FALSE;
	}

  


  //  LOG4CPLUS_INFO(_logger, "开始K-Clock获取");
  //  if (dataFormat != AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW)
  //  {
  //      try {
  //      // Capture the K-clock to extract resampling information.
  //      checkApiCallRes(m_AcquireKClockState, Aq4Ssoct_AcquireKClock(session, 1000));
		//LOG4CPLUS_INFO(_logger, "K-Clock获取完成，状态=" << m_AcquireKClockState);
		//}
		//catch (...) {
		//	LOG4CPLUS_ERROR(_logger, "K-Clock获取失败");
		//	return FALSE;
		//}
  //      cerr << "\nCapture the K-clock to extract resampling information.";
  //  }
    LOG4CPLUS_INFO(_logger, "开始设置B-scan触发模式");
    try {
    bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER;
    // Configure the image attributes
    //checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE, bScanTrigMode));
    m_AcquireKClockState = -1;
	LOG4CPLUS_INFO(_logger, "B-scan触发模式设置完成");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "B-scan触发模式设置失败");
		return FALSE;
	}
	LOG4CPLUS_INFO(_logger, "开始写入配置文件");
	try {
    WriteConfig();
	LOG4CPLUS_INFO(_logger, "配置文件写入完成");
	}
	catch (...) {
		LOG4CPLUS_ERROR(_logger, "配置文件写入失败");
		return FALSE;
	}
    LOG4CPLUS_INFO(_logger, "ConfigureBoard 执行完成");
    return true;
}

DataAcquisitionAcqirisSA331::~DataAcquisitionAcqirisSA331() 
{
    if (m_pBuffer != NULL)
    {
        delete[] m_pBuffer;
        m_pBuffer = NULL;
    }
    // Close the driver.
    checkApiCall(Aq4Ssoct_close(session));
};
void DataAcquisitionAcqirisSA331::setDaqCalibration(DaqCalibration* daqCalibration) 
{
    m_pDaqCali = daqCalibration;
    // There are no pre-trigger samples in NPT mode

 

    static const ViInt32 nCoeff = 15;

  //  ViReal64 coeffsChannel1[nCoeff] = { 3.34393066e-04, - 2.78977043e-03,  1.19169246e-02, - 3.41682313e-02,
  //7.29483343e-02 , -1.22113697e-01 , 1.64800815e-01,  8.18142464e-01,
  //1.64800815e-01 ,- 1.22113697e-01,  7.29483343e-02, - 3.41682313e-02,
  //1.19169246e-02 ,- 2.78977043e-03,  3.34393066e-04
  // }; //900  -1999
    //ViReal64 coeffsChannel1[nCoeff] = { 3.47467648e-04 ,-2.86287806e-03 , 1.21118678e-02, -3.44710264e-02,
    //7.31907729e-02, - 1.22053372e-01 , 1.64350362e-01 , 8.18773613e-01,
    //    1.64350362e-01, - 1.22053372e-01,  7.31907729e-02 ,- 3.44710264e-02,
    //    1.21118678e-02 ,- 2.86287806e-03,  3.47467648e-04
    //};  //910   1999
  //  ViReal64 coeffsChannel1[nCoeff] = { 4.06829477e-04 ,- 3.18287158e-03 , 1.29413135e-02, - 3.57293719e-02,
  //7.41715464e-02 ,- 1.21775795e-01,  1.62480793e-01,  8.21375113e-01,
  //1.62480793e-01, - 1.21775795e-01,  7.41715464e-02, - 3.57293719e-02,
  //1.29413135e-02 ,- 3.18287158e-03,  4.06829477e-04
  //  };  //950    1999

   
    //   ViReal64 coeffsChannel1[nCoeff] = { -0.0028406 ,  0.01130217 ,- 0.01971529 , 0.00844855 , 0.04419201, - 0.13609619,
    // 0.22836671 , 0.73268528,  0.22836671, - 0.13609619,  0.04419201,  0.00844855,
    //- 0.01971529 , 0.01130217, - 0.0028406
    //   };  //1000

       

  //     ViReal64 coeffsChannel1[nCoeff] = { 0.00127488, - 0.00670783,  0.02040044, - 0.04533712,  0.08029928, - 0.11823735,
  //0.14802576,  0.84056388,  0.14802576, - 0.11823735,  0.08029928, - 0.04533712,
  //0.02040044, - 0.00670783,  0.00127488
  //     };//1200  1999

    ViReal64 coeffsChannel1[nCoeff] = {0.0028676 , -0.01109352,  0.02738928, -0.05234976,  0.08319759, -0.11382157,
    0.13653441 , 0.85455192,  0.13653441, - 0.11382157,  0.08319759, - 0.05234976,
        0.02738928 ,- 0.01109352 , 0.0028676
    };//1350  1999


    //ViReal64 coeffsChannel1[nCoeff] = { 0.00165383, -0.00790338 , 0.02248519 ,-0.04759658,  0.08139069 ,-0.11701424,
    //0.14447002 , 0.84502893 , 0.14447002 ,- 0.11701424,  0.08139069, - 0.04759658,
    //    0.02248519 ,- 0.00790338 , 0.00165383
    //};//1250  1999

    //ViReal64 coeffsChannel2[nCoeff] = { 0    , 0
    //    , 0
    //    , 0
    //    , 0
    //    , 0
    //    , 0
    //    , 1
    //    , 0
    //    , 0
    //    , 0
    //    , 0
    //    , 0
    //    , 0
    //    , 0 }; 

    ViReal64 coeffsChannel2[nCoeff] = { -0.005139135038373457,
        -0.03479976023996232,
        -0.06119939500758464,
        -0.04697062436951792,
        0.03283415263226225,
        0.16253242570199836,
        0.2850521570140814,
        0.3353803586141928,
        0.2850521570140814,
        0.16253242570199836,
        0.03283415263226225,
        -0.04697062436951792,
        -0.06119939500758464,
        -0.03479976023996232,
        -0.005139135038373457 };


    if (m_boardTYpe == BOARDTYPE::ADQ_240)
    {
        checkApiCall(Aq4Ssoct_SetChannelFilter(session, "Channel1", nCoeff, coeffsChannel1));
        checkApiCall(Aq4Ssoct_SetChannelFilter(session, "Channel2", nCoeff, coeffsChannel2));
    }
    //U32 postTriggerSamples = 2048;
    if (aScanSize != daqCalibration->m_uiNumPixels)
    {
        aScanSize = daqCalibration->m_uiNumPixels;

        if (m_pDaqCali->m_isRoundScan)
        {
            bScanSize = daqCalibration->m_uiNumAscan / 2;
            cScanSize = daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat * 2;
        }
        else
        {
            bScanSize = daqCalibration->m_uiNumAscan;
            cScanSize = daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat;

        }
        maxAScansToRead = bScanSize * cScanSize;
        nbrAScansToFetch = bScanSize;
        m_AcquireKClockState = -1;

        //bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING;
        //checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
        //checkApiCallRes(m_AcquireKClockState, Aq4Ssoct_AcquireKClock(session, 2000));
    }
    else if (bScanSize != daqCalibration->m_uiNumAscan ||
        cScanSize != daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat)
    {
        aScanSize = daqCalibration->m_uiNumPixels;
        if (m_pDaqCali->m_isRoundScan)
        {
            bScanSize = daqCalibration->m_uiNumAscan / 2;
            cScanSize = daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat * 2;
        }
        else
        {
            bScanSize = daqCalibration->m_uiNumAscan;
            cScanSize = daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat;

        }


        maxAScansToRead = bScanSize * cScanSize;
        nbrAScansToFetch = bScanSize;
        //nbrAScansToFetch = 20 * 1024 * 1024 / (aScanSize*2);
        //nbrAScansToFetch = nbrAScansToFetch < bScanSize ? bScanSize : nbrAScansToFetch;
    }
    else
    {
        return;
    }
    if (m_AcquireKClockState != 0)
    {
        bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING ;
        checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
        if (dataFormat != AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW)
        {
            checkApiCallRes(m_AcquireKClockState, Aq4Ssoct_AcquireKClock(session, 2000));
        }
        else
        {
            m_AcquireKClockState = 0;
        }
    }
    LOG4CPLUS_DEBUG(_logger, "DAQ SA331 AcquireKClock " << m_AcquireKClockState);

    bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER;
    // Configure the image attributes
    //checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE, bScanTrigMode));

    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_ASCAN_SIZE, aScanSize));
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_BSCAN_SIZE, bScanSize));
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_CSCAN_SIZE, cScanSize));
    
    
    WriteConfig();
};

void DataAcquisitionAcqirisSA331::SetAcquireKClockState()
{

    ReadIni ini("../conf/Acqiris.ini");
    acquisitionSize = ini.GetInt("MD", "acquisitionSize", 3072);
    trMdDelayPrimarySweep = ini.GetInt("MD", "trMdDelayPrimarySweep", 32);
    kClkDelayPrimarySweep = ini.GetInt("MD", "kClkDelayPrimarySweep", 0);
    checkApiCall(Aq4Ssoct_ConfigureAScan(session, acquisitionSize, primarySweepSync, secondarySweepEnabled));
    checkApiCall(Aq4Ssoct_ConfigureAScanTrigger(session, trLevel, trMdDelayPrimarySweep, trDelaySecondarySweep));
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP, kClkDelayPrimarySweep));

    bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING;
    checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
    if (dataFormat != AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW)
    {
        checkApiCallRes(m_AcquireKClockState, Aq4Ssoct_AcquireKClock(session, 1000));
        cerr << "\nCapture the K-clock to extract resampling information.";
    }
    else {
        m_AcquireKClockState = 0;
    }
    bScanTrigMode = AQ4SSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER;
    // Configure the image attributes
    //checkApiCall(Aq4Ssoct_ConfigureImage(session, dataFormat, aScanSize, bScanSize, bScanDelay, bScanTrigMode, cScanSize, cScanDelay, cScanTrigMode));
    checkApiCall(Aq4Ssoct_SetAttributeViInt32(session, VI_NULL, AQ4SSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE, bScanTrigMode));

}

void DataAcquisitionAcqirisSA331::startAcquire() 
{
    if (m_AcquireKClockState !=0 )
    {
        SetAcquireKClockState();
    }
    

    ViStatus st = Aq4Ssoct_StartAScan(session); 
    checkApiCallImpl(st, "first  Aq4Ssoct_StartAScan");
    if (st == 0xbffa4802)
    {
        stopAcquire();
        checkApiCall(Aq4Ssoct_StartAScan(session));
    }

};


void DataAcquisitionAcqirisSA331::copyData(DataBuffer& pBuf) 
{ 
    pBuf.InitLen();

    bool isSimTest = false;
    if (isSimTest)
    {
        pBuf.SetIndexFrame(cScanSize);
        string strTestFile = "e://original.bin";
        ifstream is;
        is.open(strTestFile, ios::in | ios::binary);
        is.seekg(m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels * 2 * 50, ios::beg);
        is.read(reinterpret_cast<char*>(pBuf.GetOriginalDataPoint()), m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels * cScanSize * 2);
        is.close();
        pBuf.Success(true);
        return;
    }
    ViInt32 maxAscanToRead = bScanSize * cScanSize;


    // Create one binary file for each channel
    const bool saveData = false;
    ofstream octFileStream, kClkFileStream, descrFileStream;
    if (saveData)
    {
        octFileStream.open(octDataFileName, ios_base::out | ios_base::trunc | ios_base::binary);
        kClkFileStream.open(kClkDataFileName, ios_base::out | ios_base::trunc | ios_base::binary);
        if (descriptorEnabled)
        {
            descrFileStream.open(descrDataFileName, ios_base::out | ios_base::trunc | ios_base::binary);
        }
    }


    ViInt32 actualDataFormat = 0;
    ViInt64 descriptorSize = 0;
    ViInt64 dataSize = 0;

    ViInt64 totalOctScanCount = 0;
    ViInt64 totalKClkScanCount = 0;
    ViInt64 totalDescriptorCount = 0;
    ViInt64 totalOctDataElements = 0;
    ViInt64 totalKClkDataElements = 0;
    ViInt64 totalDescrElements = 0;

    const int maxDescriptorsToDisplay = 20;
    int nbrDisplayedDescriptors = 0;
    duration = seconds((maxAscanToRead * 5 / 1000 / 1000)*2+10);
    auto startTime = system_clock::now();
    auto endTime = startTime + duration;
    auto firstFetchTimeout = startTime + seconds(3);// 
    

    ViInt64 arrayActualSize = 0;
    ViInt64 availableAScanCount = 0;
    ViInt64 actualAScanCount = 0;
    ViInt64 firstValidElement = 0;

    int one20MFetch = (int(20 * 1024 * 1024 / (aScanSize * m_pDaqCali->m_uiNumAscan))) * m_pDaqCali->m_uiNumAscan;
   // int one20MFetch = (   int (20 * 1024 * 1024 / (aScanSize* bScanSize)))* bScanSize;
    nbrAScansToFetch = one20MFetch;//默认



    ViInt32 dataWidth = 16;
    ViInt64 numElements = 0;
    // Determine the minimum amount of memory that is needed to fetch the image data with maximum performance.
    checkApiCall(Aq4Ssoct_QueryMinDataMemory(session, dataFormat, dataWidth, nbrAScansToFetch, &numElements));

    const ViInt32 descriptorDataWidth = 32;
    ViInt64 numDescriptorElements = 0;
    // Determine the minimum amount of memory that is needed to fetch the image descriptors with maximum performance.
    checkApiCall(Aq4Ssoct_QueryMinDescriptorMemory(session, descriptorDataWidth, nbrAScansToFetch, &numDescriptorElements));

    // Allocate memory for the data to fetch
    //vector<ViInt16> elements(static_cast<size_t>(numElements));

    // Allocate memory for the descriptors to fetch
    vector<ViInt32> elementsDesc(static_cast<size_t>(numDescriptorElements));

    auto preDataGetTime = system_clock::now();
    for (int64_t loop = 0; ; ++loop)
    {
        arrayActualSize = 0;
        availableAScanCount = 0;
        actualAScanCount = 0;
        firstValidElement = 0;

        if (maxAScansToRead <= totalOctScanCount)
            break;

        if (totalOctScanCount + one20MFetch < maxAScansToRead)
        {
            nbrAScansToFetch = one20MFetch;
        }
        else
        {
            nbrAScansToFetch = maxAScansToRead - totalOctScanCount;

            numElements = 0;
            // Determine the minimum amount of memory that is needed to fetch the image data with maximum performance.
            checkApiCall(Aq4Ssoct_QueryMinDataMemory(session, dataFormat, dataWidth, nbrAScansToFetch, &numElements));

            numDescriptorElements = 0;
            // Determine the minimum amount of memory that is needed to fetch the image descriptors with maximum performance.
            checkApiCall(Aq4Ssoct_QueryMinDescriptorMemory(session, descriptorDataWidth, nbrAScansToFetch, &numDescriptorElements));

            //elements.resize(static_cast<size_t>(numElements));
            if (descriptorEnabled) {
                elementsDesc.resize(static_cast<size_t>(numDescriptorElements));
            }
        }


        auto startTimeFetchImage = clock();

        int tempDataTime = clock();
        //LOG4CPLUS_INFO(_logger, "Aq4Ssoct_FetchImageInt16 time:" << tempDataTime);
        checkApiCall(Aq4Ssoct_FetchImageInt16(session
            , octStreamName
            , nbrAScansToFetch
            //, elements.size()
            ,numElements
            //, elements.data()
            , (ViInt16 *)pBuf.getAvailableAddr()
            , &arrayActualSize
            , &actualDataFormat
            , &dataSize
            , &availableAScanCount
            , &actualAScanCount
            , &firstValidElement
        ));
       //LOG4CPLUS_INFO(_logger, "Aq4Ssoct_FetchImageInt16 time end:" <<tempDataTime<< "  "<< clock()- tempDataTime << " " << "  "<< availableAScanCount<<"  "<<loop);

        if (actualAScanCount == 0)
        {
            if ((system_clock::now() - preDataGetTime) > seconds(3))
            {
                cerr << "\n DAQ SA331  No data available. Check input signal and trigger configuration.\n";
                LOG4CPLUS_INFO(_logger, " DAQ SA331  No data available. Check input signal and trigger configuration." );

                break;
            }
            sleep_for(milliseconds(1));
            continue;
        }
        preDataGetTime = system_clock::now();

        totalOctDataElements += arrayActualSize;
        totalOctScanCount += actualAScanCount;

        if (saveData)
        {
            octFileStream.write(
                reinterpret_cast<char const*>(pBuf.getAvailableAddr()
                    )
                , sizeof(ViInt16) * arrayActualSize
            );
        }

        if (loop % 500 == 0  && loop != 0)
        {
            cerr << octStreamName
                << " fetch: " << actualAScanCount << " actual A-scans"
                << " out of " << availableAScanCount << " available"
                << " - total A-scans: " << totalOctScanCount << '\n';
        }

        if (actualDataFormat == AQ4SSOCT_VAL_IMAGE_DATA_FORMAT_RAW)
        {
            checkApiCall(Aq4Ssoct_FetchImageInt16(session
                , kClkStreamName
                , nbrAScansToFetch
                , numElements
                , (ViInt16*)pBuf.getAvailableAddr()
                , &arrayActualSize
                , &actualDataFormat
                , &dataSize
                , &availableAScanCount
                , &actualAScanCount
                , &firstValidElement
            ));

            if (actualAScanCount != nbrAScansToFetch)
            {
                cerr << kClkStreamName << " fetch: " << actualAScanCount << " actual Ascans"
                    << " out of " << availableAScanCount << " availableAScanCount"
                    << " - totalAscanRead:" << totalKClkScanCount << '\n';

                cerr << "\nERROR: K-clock data not available for readout\n";
                break;
            }

            totalKClkDataElements += arrayActualSize;
            totalKClkScanCount += actualAScanCount;
            if (saveData)
            {
                kClkFileStream.write(
                    reinterpret_cast<char const*>(
                      pBuf.getAvailableAddr()
                        )
                    , sizeof(ViInt16) * arrayActualSize
                );
            }

            if (loop % 500 == 0)
            {
                cerr << kClkStreamName
                    << " fetch: " << actualAScanCount << " actual A-scans"
                    << " out of " << availableAScanCount << " available"
                    << " - total A-scans: " << totalKClkScanCount << '\n';
            }
        }
        ViInt64 actualDescriptors = 0;
        if (descriptorEnabled)
        {
            ViInt64 descriptorArrayActualSize = 0;
            ViInt64 availableDescriptors = 0;
            //ViInt64 actualDescriptors = 0;
            ViInt64 descriptorFirstValidElement = 0;

            checkApiCall(Aq4Ssoct_FetchDescriptorInt32(
                session
                , descrStreamName
                , nbrAScansToFetch
                , elementsDesc.size()
                , elementsDesc.data()
                , &descriptorArrayActualSize
                , &descriptorSize
                , &availableDescriptors
                , &actualDescriptors
                , &descriptorFirstValidElement
            ));

            totalDescriptorCount += actualDescriptors;

            if (actualDescriptors != nbrAScansToFetch)
            {
                cerr << descrStreamName << " fetch: " << actualDescriptors << " actual descriptors"
                    << " out of " << availableDescriptors << " available"
                    << " - total descriptors:" << totalDescriptorCount << '\n';

                cerr << "\nERROR: Descriptor data not available for readout\n";
                break;
            }
        
            if (saveData)
            {
                descrFileStream.write(
                    reinterpret_cast<char const*>(
                        &elementsDesc.at(static_cast<size_t>(descriptorFirstValidElement))
                        )
                    , sizeof(ViInt32) * descriptorArrayActualSize
                );
            }

            if (loop % 500 == 0 && loop != 0)
            {
                cerr << descrStreamName << " fetch: " << actualDescriptors << " actual descriptors"
                    << " out of " << availableDescriptors << " available"
                    << " - total descriptors:" << totalDescriptorCount << '\n';
            }     
        }
        int frame = arrayActualSize / (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels);
        int tmp = arrayActualSize % (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels);

        if (tmp != 0)
        {
            int dddd = 0;
            LOG4CPLUS_WARN(_logger, "Aq4Ssoct_FetchImageInt16  is not file  data!  " << arrayActualSize<<"  " << tmp << " " << frame << "  " << totalOctDataElements / (float)(m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels) << "  " <<
                 " times:" << (clock() - startTimeFetchImage));
        }

        //LOG4CPLUS_INFO(_logger, "   copy data beg:"<<(long)clock());
        //pBuf.bufferCopyInAddEx((unsigned short*)&elements[0], m_pDaqCali->m_uiNumAscan* m_pDaqCali->m_uiNumPixels, frame,acquisitionSize);
        //pBuf.bufferCopyInAdd((unsigned short*)&elements[0], m_pDaqCali->m_uiNumAscan* m_pDaqCali->m_uiNumPixels*frame, frame);
        pBuf.AddFramesNum(frame);
        //LOG4CPLUS_INFO(_logger, "   copy data end:"<< (long)clock());
        firstFetchTimeout = system_clock::now() + seconds(3);

        // Read the overflow
        //if (loop % 500 == 0 && loop != 0)
        //{
        //    ViBoolean octStreamOverflow = VI_FALSE, kClkStreamOverflow = VI_FALSE, descrOverflow = VI_FALSE;
        //    checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, octStreamName, AQ4SSOCT_ATTR_IMAGE_IS_STREAM_OVERFLOW, &octStreamOverflow));
        //    checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, kClkStreamName, AQ4SSOCT_ATTR_IMAGE_IS_STREAM_OVERFLOW, &kClkStreamOverflow));
        //    checkApiCall(Aq4Ssoct_GetAttributeViBoolean(session, descrStreamName, AQ4SSOCT_ATTR_IMAGE_IS_STREAM_OVERFLOW, &descrOverflow));
        //    cerr << "Overflow: OCT stream: " << ((octStreamOverflow == VI_TRUE) ? "Yes" : "No")
        //        << " - K-clock stream: " << ((kClkStreamOverflow == VI_TRUE) ? "Yes" : "No")
        //        << " - Descriptor stream: " << ((descrOverflow == VI_TRUE) ? "Yes" : "No") << '\n';
        //}


        if (totalOctScanCount >= maxAscanToRead)
        {
            break;
        }

        if (system_clock::now() > endTime)
        {
            break;
        }
    }
    if (totalOctScanCount < maxAscanToRead)
    {
        pBuf.Success(false);
    }
    else
    {
        pBuf.Success(true);

    }
    // Abort the A-scan acquisition and SS-OCT processing, invalidating any unread data.
    // The A-scan acquisition and SS-OCT processing can be re-started through the Aq4Ssoct_StartAScan function
    //checkApiCall(Aq4Ssoct_AbortAScan(session));

    if (saveData)
    {
        octFileStream.close();
        kClkFileStream.close();
        descrFileStream.close();
    }

    // Append fetch info to the configuration file
    //octFileStream.open(configFileName, ios_base::app);
    //octFileStream << "#ArrayActualSize = " << totalOctDataElements << '\n';
    //octFileStream << "#DataFormat = " << actualDataFormat << '\n';
    //octFileStream << "#DescriptorSize = " << descriptorSize << '\n';
    //octFileStream << "#DataSize = " << dataSize << '\n';
    //octFileStream << "#ActualAScans = " << totalOctScanCount << '\n';
    //octFileStream << "#ActualDescriptor = " << totalDescriptorCount << '\n';
    //octFileStream.close();
};
void DataAcquisitionAcqirisSA331::getData(void* pBuf, __int64 maxFrame, __int64 &recActualFrame)
{
    bool isSimTest = false;
    if (isSimTest)
    {
        string strTestFile = "e://original.bin";
        ifstream is;
        is.open(strTestFile, ios::in | ios::binary);
        is.seekg(m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels * 2 * 50, ios::beg);
        is.read(reinterpret_cast<char*>(pBuf), m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels* maxFrame*2);
        is.close();
        recActualFrame = maxFrame;
        return;
    }


    ViInt32 actualDataFormat = 0;
    ViInt64 descriptorSize = 0;
    ViInt64 dataSize = 0;
    ViInt64   arrayActualSize = 0;
    ViInt64   availableAScanCount = 0;
    ViInt64   actualAScanCount = 0;
    ViInt64   firstValidElement = 0;

    int one20MFetch = (int(20 * 1024 * 1024 / (aScanSize * m_pDaqCali->m_uiNumAscan))) * m_pDaqCali->m_uiNumAscan;
    // int one20MFetch = (   int (20 * 1024 * 1024 / (aScanSize* bScanSize)))* bScanSize;
    

    long long maxReAScans = maxFrame * m_pDaqCali->m_uiNumAscan;
    if (one20MFetch   > maxReAScans)
    {
        nbrAScansToFetch = maxReAScans;
    }
    else
    {
        nbrAScansToFetch = one20MFetch;//默认
    }
    
    ViInt32 dataWidth = 16;
    ViInt64 numElements = 0;
    clock_t start = clock();
    // Determine the minimum amount of memory that is needed to fetch the image data with maximum performance.
    checkApiCall(Aq4Ssoct_QueryMinDataMemory(session, dataFormat, dataWidth, nbrAScansToFetch, &numElements));
    
    checkApiCall(Aq4Ssoct_FetchImageInt16(session
        , octStreamName
        , nbrAScansToFetch
        //, elements.size()
        , numElements
        //, elements.data()
        , (ViInt16*)pBuf
        , &arrayActualSize
        , &actualDataFormat
        , &dataSize
        , &availableAScanCount
        , &actualAScanCount
        , &firstValidElement
    ));
    clock_t end = clock();

    int t = end - start;
    if (t > 20)
    {
        LOG4CPLUS_WARN(_logger, "Aq4Ssoct_FetchImageInt16 cost:(" << t << ")ms actualSize:" << arrayActualSize << " maxFrame: " << maxFrame);
    }

    if (st_g != 0) {
        LOG4CPLUS_WARN(_logger, "Aq4Ssoct_QueryMinDataMemory:" << nbrAScansToFetch << " numElements:" << numElements << " availableAScanCount:" << availableAScanCount << " arrayActualSize: " << arrayActualSize);
    }

    //LOG4CPLUS_WARN(_logger, "Aq4Ssoct_QueryMinDataMemory:" << nbrAScansToFetch <<" availableAScanCount:" << availableAScanCount << " arrayActualSize: " << arrayActualSize);

    recActualFrame = arrayActualSize / (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels);


    int tmp = arrayActualSize % (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels);

    if (tmp != 0)
    {
        LOG4CPLUS_WARN(_logger, "Aq4Ssoct_FetchImageInt16  is not file  data!  " << arrayActualSize << "  " << tmp << " " << recActualFrame << "  ");
    }

}
void DataAcquisitionAcqirisSA331::ResetAcquisition()
{
    m_AcquireKClockState = -1;
};

bool  DataAcquisitionAcqirisSA331::IsStartAcquire() { return true; };
void DataAcquisitionAcqirisSA331::stopAcquire() 
{
    checkApiCall(Aq4Ssoct_AbortAScan(session));
};
void DataAcquisitionAcqirisSA331::setAcquireMode(int mode) 
{ 
    m_AcquisitionMode = mode;
};