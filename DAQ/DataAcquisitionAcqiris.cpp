#include "DataAcquisitionAcqiris.h"


#include "DaqCalibration.h"
#include "../Common/DataBuffer.h"

#include <omp.h>
#include<iostream>
#include <stdio.h>
#include <string.h>

#include <AqSsoct.h>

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



// File names
const char configFileName[] = "AqSsoct.cfg";
const char channel1DataFileName[] = "AqSsoct_Ch1.bin";
const char channel2DataFileName[] = "AqSsoct_Ch2.bin";

// Edit resource and options as needed. Resource is ignored if option Simulate=true.
// To get it easily type "lspxi" in a command line window.
char resource[] = "PXI8::0::0::INSTR";

// Configure the acquisition.
// Set the full scale for the OCT channel (IN1) and the K-clock channel (IN2).
// You can check your signal levels by using the MD3 SFP GUI.
//ViReal64 Channel1RangeSA2xx = 2.5, Channel1RangeU53xx = 2.0, Channel1Offset = 0.0;
//ViReal64 Channel2RangeSA2xx = 2.5, Channel2RangeU53xx = 2.0, Channel2Offset = 0.0;
ViReal64 Channel1RangeSA2xx = 2.5, Channel1RangeU53xx = 2.0, Channel1Offset = 0.0;
ViReal64 Channel2RangeSA2xx = 2.5, Channel2RangeU53xx = 2.0, Channel2Offset = 0.0;


// Configure the processing attribute
//
// Set the number of averaging to perform on the FFT data. It is done in real time into the FPGA.
// The PCIe throughput requirements will be reduced by the number of nAscanAvg selected.
ViInt32 nAscanAvg = 1; // number of A-scan averaging, allowed values: 1, 2, 4, 8, 16, 32, 64, 128
//
// Type of windows to apply before the FFT.Possible choices are :
// - AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_NONE, to bypass the FFT window
// - AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_DEFAULT window is Hann.
// - AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_CUSTOM that requires to first upload the corresponding coefficient.
ViInt32 fftProcessing = AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_DEFAULT;

//Configure the image attributes
//
// Select type of data to readout :
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_RAW
//   Raw data
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED
//   Remapped data
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN
//   FFT magnitude with linear scale data
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_HALF_LOW
//   FFT magnitude with linear scale data, contains only the lower half of the spectrum.
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_PHASE
//   FFT magnitude (with linear scale) and phase data
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG
//   FFT magnitude with logarithmic scale data
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_HALF_LOW
//   FFT magnitude with logarithmic scale data, contains only the lower half of the spectrum.
// - AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_PHASE
//   FFT magnitude (with logarithmic scale) and phase data
// - 
//   FFT complex data
//cslong  
ViInt32 dataFormat = AQSSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED /*AQSSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED*/; //Magnitude Log Scale
// Select the A-scan size in number of samples hence the number of points of the FFT.
// Because the FFT takes only powers of 2, if the A-Scan size is not a power of 2 it is padded with zeroes
// to the next power of 2 before computing the FFT.
// For SS4 option: 16 <= ascanSize <= 65520, multiple of 16
// For SS4 optAQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_COMPLEXion: 16 <= ascanSize <= 4096, multiple of 16
ViInt64 ascanSize = 2048;
// Select the B-scan size in terms of number of A-scans and when a B-scan should be acquired.
// Possible trigger mode are:
// - AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING
//   Free running (next acquisition starts immediately at the end of the previous B-scan)
// - AQSSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE
//   Wait for a software trigger send by AqSsoct_SendBScanSoftwareTrigger
// - AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER
//   B-scan sync (waiting on a pulse on IO2 to starts the acquisition of the next B-scan)
ViInt32 bscanSize = 800, bscanDelay = 0, bscanTrigMode = AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER/*AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING*/;
// Select the C-scan size in terms of number of B-scans and when a C-scan should start.
// Possible trigger mode are:
// - AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING
//   Free running (next acquisition starts immediately at the end of the previous B-scan)
// - AQSSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE
//   Wait for a software trigger send by AqSsoct_SendBScanSoftwareTrigger
// - AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER
//   C-scan sync (waiting for a pulse on IO3 to starts the acquisition of the next C-scan)
ViInt32 cscanSize = 2, cscanDelay = 0, cscanTrigMode = AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING;


//cslong    A-scan
// Configure the A-scan sub-system
//
// Select the acquisition size in terms of number of samples.
// In the standard configuration acquisitionSize= ascanSize.
// The acquisitionSize can be different(>= ) of the ascanSize. In this case a dowsampling is performed
// by the acquisitionSize / ascanSize ratio.
//3328  128;

//200K
//ViInt32 acquisitionSize = 8064; //200K   8064   ：400K 2944  ;  4096    3840  3328   4224   3264-128*3-64
//400K
//ViInt32 acquisitionSize = 3264 - 128 * 3 - 64; //200K   8064   ：400K 2944  ;  4096    3840  3328   4224   3264-128*3-64=2816
ViInt32 acquisitionSize = 2560;// 2560   2592      2560

//ViInt32 delayCnt = 128 - 16;    //4096 0;  3264 128  64   156  128   128-16
// decimationRatio allows to select the sample rate before the processing.
// 1 is full rate. 2 is half of the rate, 4 is a quarter of the rate and 8 is a eighth of the rate
ViInt32 decimationRatio = 1;//1
// Select the trigger mechanism.
// Possible values:
// - AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE
//   Positive edge of the A-scan trigger
// - AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE
//   Negating edge of the A-scan trigger
ViInt32 primarySweepSync = AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE;//AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE
// Specifies whether the secondary sweep for the A-scans is enabled.
// This choice depends on the light source characteristics.
ViBoolean secondarySweepEnabled = VI_FALSE;

// Configure the A-scan trigger sub-system
//
// Set the A-scan trigger level in volts.
ViReal64 level = 1;//0.5
// Set the relative trigger delay for the primary sweep with respect to the OCT channel.
// A value of 0 means that the A-scan trigger and the OCT and K clock signals are aligned.
ViInt32 trDelayPrimarySweep = 0, trDelaySecondarySweep = 0;     

// Configure the K-Clock attributes
ViInt32 delayPrimarySweep = 0, delaySecondarySweep =0;
// Digital filter on the K clock channel.
// Possible values:
// - AQSSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED
//   No filter
// - AQSSOCT_VAL_KCLOCK_FILTER_MODE_DEFAULT
//   Additional filtering to be used for digital K-Clock or noisy K-Clock
// - AQSSOCT_VAL_KCLOCK_FILTER_MODE_CUSTOM
//   Custom filter loaded with AqSsoct_KClockLoadFilter
ViInt32 filterMode = AQSSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED;//AQSSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED

ViReal64 hilbertGain = 1.0;
ViInt32 hilbertOffset = 0.0;

//cslong 
// Include or not the header in the returned data
ViBoolean headerEnabled = VI_FALSE;//VI_TRUE

// Set the stop condition for the test program.The first one reached will determine
// when the application stops.

auto duration = seconds(10);

//cslong
// Set the minimum number of A-scans to fetch for each readout time
// Allow to fine tune the PCIe throughput vs the expected latency.
// Some recommended value can be found in the chapter performance optimization
// of the SS-OCT User Manual.
ViInt32 numAScansToFetch = 800;//100

//cslong 
// Set if the background is removed.
bool backgroundRemovalEnabled = false;  //true
int backgroundRemovalAverage = 20;

//cslong 
// Set if advanced Resampling is Enable
bool advancedResamplingEnable = false;//true
ViInt32 resamplingStep;

// Configure the scanner control (Not available on U5303A).
//
// Selection of the mode. See the SS-OCT User Manual for pictures of the different mode.
// Possible values:
// - AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_SAWTOOTH
//   Unidirectional sweep
// - AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_DUAL_SWEEP
//   Bidirectional sweep
// - AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM
//   Custom sweep pattern loaded using AqSsoct_AnalogOutLoadPattern
//   X will be updated for each A-scan trigger, Y will be updated for each B-scan trigger
// - AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YB
//   Equivalent to AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM
// - AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YA
//   Custom sweep pattern loaded using AqSsoct_AnalogOutLoadPattern
//   X and Y will be updated for each A-scan trigger, values will repeat for each C-scan
// - AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XBA_YBA
//   Custom sweep pattern loaded using AqSsoct_AnalogOutLoadPattern
//   X and Y will be updated for each A-scan trigger, values will be different for each C-scan
ViInt32 scannerControlAnalogOutMode = AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_SAWTOOTH;
// Definition of Voltage Offset and voltage range. Used for mode SAWTOOTH and DUAL_SWEEP.
ViReal64 scannerControlAnalogOutVoltageOffset = -10.0, scannerControlAnalogOutVoltageRange = 20.0;
// Specifies the additional delay on the scanner control analog output, in 4 ns interval.
ViInt32 scannerControlAnalogOutSettlingDelay = 0;
// Specifies whether the scanner control analog output is enabled.
//cslong 
ViBoolean scannerControlAnalogOutEnabled = VI_FALSE;  //VI_TRUE  

ViSession session;

// Utility function to check status error during driver API call.
static void checkApiCallImpl(ViStatus status, char const* functionName)
{
    ViInt32 ErrorCode;
    ViChar ErrorMessage[1024];
    string input;

    if (status > 0) // Warning occurred.
    {
        AqSsoct_GetError(session, &ErrorCode, sizeof(ErrorMessage), ErrorMessage);
        cerr << "** Warning during " << functionName << ": " << hex << setfill('0') << setw(8) << ErrorCode << ", " << ErrorMessage;
    }
    else if (status < 0) // Error occurred.
    {
        AqSsoct_GetError(session, &ErrorCode, sizeof(ErrorMessage), ErrorMessage);
        cerr << "** Error during " << functionName << ": " << hex << setfill('0') << setw(8) << ErrorCode << ", " << ErrorMessage;
        cerr << "\nDone - Press enter to exit";
        getchar();
        //exit(-1);
    }
}

#define  checkApiCall(call) do { ViStatus st = call; checkApiCallImpl(st, #call); } while (false)

static void WriteConfig()
{
    ViChar str[128] = { '\0' };
    ViChar instrumentModel[128] = { '\0' };
    ViReal64 real64 = 0.0;
    ViInt32 int32 = 0;
    ViBoolean boolean = VI_FALSE;

    ofstream os1;

    os1.open(configFileName, ios_base::out | ios_base::trunc);

    /* Info */
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_SPECIFIC_DRIVER_DESCRIPTION, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_SPECIFIC_DRIVER_DESCRIPTION=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_INSTRUMENT_MANUFACTURER, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_INSTRUMENT_MANUFACTURER=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_SPECIFIC_DRIVER_REVISION, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_SPECIFIC_DRIVER_REVISION=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_INSTRUMENT_MODEL, sizeof(instrumentModel), instrumentModel));
    os1 << "AQSSOCT_ATTR_INSTRUMENT_MODEL=" << instrumentModel << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_INSTRUMENT_INFO_SERIAL_NUMBER_STRING, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_INSTRUMENT_INFO_SERIAL_NUMBER_STRING=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_INSTRUMENT_INFO_OPTIONS, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_INSTRUMENT_INFO_OPTIONS=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_INSTRUMENT_FIRMWARE_REVISION, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_INSTRUMENT_FIRMWARE_REVISION=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_IO_RESOURCE_DESCRIPTOR, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_IO_RESOURCE_DESCRIPTOR=" << str << '\n';

    /*- AScan */
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_ASCAN_DECIMATION_RATIO, &int32));
    os1 << "AQSSOCT_ATTR_ASCAN_DECIMATION_RATIO=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_ASCAN_PRIMARY_SWEEP_SYNC, &int32));
    os1 << "AQSSOCT_ATTR_ASCAN_PRIMARY_SWEEP_SYNC=";
    switch (int32)
    {
    case AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE:
        os1 << "AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_POSITIVE\n";
        break;
    case AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE:
        os1 << "AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_EDGE_NEGATIVE\n";
        break;
    case AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_ASCAN_PULSE:
        os1 << "AQSSOCT_VAL_ASCAN_PRIMARY_SWEEP_SYNC_ASCAN_PULSE\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }
    checkApiCall(AqSsoct_GetAttributeViBoolean(session, "", AQSSOCT_ATTR_ASCAN_SECONDARY_SWEEP_ENABLED, &boolean));
    os1 << "AQSSOCT_ATTR_ASCAN_SECONDARY_SWEEP_ENABLED=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';
    checkApiCall(AqSsoct_GetAttributeViReal64(session, "", AQSSOCT_ATTR_ASCAN_TRIGGER_LEVEL, &real64));
    os1 << "AQSSOCT_ATTR_ASCAN_TRIGGER_LEVEL=" << real64 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_ASCAN_TRIGGER_DELAY_PRIMARY_SWEEP, &int32));
    os1 << "AQSSOCT_ATTR_ASCAN_TRIGGER_DELAY_PRIMARY_SWEEP=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_ASCAN_TRIGGER_DELAY_SECONDARY_SWEEP, &int32));
    os1 << "AQSSOCT_ATTR_ASCAN_TRIGGER_DELAY_SECONDARY_SWEEP=" << int32 << '\n';
    //checkApiCall(AqSsoct_GetAttributeViReal64(session, "", AQSSOCT_ATTR_ASCAN_TRIGGER_RATE, &real64)); // NOT SUPPORTED
    //os1 << "AQSSOCT_ATTR_ASCAN_TRIGGER_RATE=" << real64 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_ASCAN_ACQUISITION_SIZE, &int32));
    os1 << "AQSSOCT_ATTR_ASCAN_ACQUISITION_SIZE=" << int32 << '\n';

    /*- Image */
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_ASCAN_SIZE, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_ASCAN_SIZE=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_BSCAN_SIZE, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_BSCAN_SIZE=" << int32 << '\n';
    //checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_BSCAN_DELAY, &int32));
    //os1 << "AQSSOCT_ATTR_IMAGE_BSCAN_DELAY=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_BSCAN_TRIGGER_MODE=";
    switch (int32)
    {
    case AQSSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE:
        os1 << "AQSSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE\n";
        break;
    case AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER:
        os1 << "AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER\n";
        break;
    case AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING:
        os1 << "AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_CSCAN_SIZE, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_CSCAN_SIZE=" << int32 << '\n';
    //checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_CSCAN_DELAY, &int32)); // NOT SUPPORTED
    //os1 << "AQSSOCT_ATTR_IMAGE_CSCAN_DELAY=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_CSCAN_TRIGGER_MODE, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_CSCAN_TRIGGER_MODE=";
    switch (int32)
    {
    case AQSSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE:
        os1 << "AQSSOCT_VAL_SCAN_TRIGGER_MODE_SOFTWARE\n";
        break;
    case AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER:
        os1 << "AQSSOCT_VAL_SCAN_TRIGGER_MODE_PIO_TRIGGER\n";
        break;
    case AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING:
        os1 << "AQSSOCT_VAL_SCAN_TRIGGER_MODE_FREE_RUNNING\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_DATA_FORMAT, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_DATA_FORMAT=";
    switch (int32)
    {
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_RAW:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_RAW\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_HALF_LOW:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_HALF_LOW\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_HALF_LOW:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_HALF_LOW\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_PHASE:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LIN_PHASE\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_COMPLEX:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_COMPLEX\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_PHASE:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_FFT_MAGNITUDE_LOG_PHASE\n";
        break;
    case AQSSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED:
        os1 << "AQSSOCT_VAL_IMAGE_DATA_FORMAT_REMAPPED\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }

    /*- Processing */
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_PROCESSING_ASCAN_NUMBER_OF_AVERAGES, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_PROCESSING_ASCAN_NUMBER_OF_AVERAGES=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViBoolean(session, "", AQSSOCT_ATTR_IMAGE_PROCESSING_BACKGROUND_REMOVAL_ENABLED, &boolean));
    os1 << "AQSSOCT_ATTR_IMAGE_PROCESSING_BACKGROUND_REMOVAL_ENABLED=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_IMAGE_PROCESSING_FFT_WINDOW_TYPE, &int32));
    os1 << "AQSSOCT_ATTR_IMAGE_PROCESSING_FFT_WINDOW_TYPE=";
    switch (int32)
    {
    case AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_NONE:
        os1 << "AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_NONE\n";
        break;
    case AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_DEFAULT:
        os1 << "AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_DEFAULT\n";
        break;
    case AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_CUSTOM:
        os1 << "AQSSOCT_VAL_IMAGE_PROCESSING_FFT_WINDOW_CUSTOM\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }

    /*- Advanced */
    checkApiCall(AqSsoct_GetAttributeViBoolean(session, "", AQSSOCT_ATTR_IMAGE_ADVANCED_HEADER_ENABLED, &boolean));
    os1 << "AQSSOCT_ATTR_IMAGE_ADVANCED_HEADER_ENABLED=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';

    /*- KClock */
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP, &int32));
    os1 << "AQSSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_KCLOCK_DELAY_SECONDARY_SWEEP, &int32));
    os1 << "AQSSOCT_ATTR_KCLOCK_DELAY_SECONDARY_SWEEP=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViReal64(session, "", AQSSOCT_ATTR_KCLOCK_HILBERT_GAIN, &real64));
    os1 << "AQSSOCT_ATTR_KCLOCK_HILBERT_GAIN=" << real64 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_KCLOCK_HILBERT_OFFSET, &int32));
    os1 << "AQSSOCT_ATTR_KCLOCK_HILBERT_OFFSET=" << int32 << '\n';
    //checkApiCall(AqSsoct_GetAttributeViReal64(session, "", AQSSOCT_ATTR_KCLOCK_CENTER_FREQUENCY, &real64)); // NOT SUPPORTED
    //os1 << "AQSSOCT_ATTR_KCLOCK_CENTER_FREQUENCY=" << real64 << '\n';
    //checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_KCLOCK_REMAPPING_MODE, &int32)); // NOT SUPPORTED
    //os1 << "AQSSOCT_ATTR_KCLOCK_REMAPPING_MODE=" << int32 << '\n';
    checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_KCLOCK_FILTER_MODE, &int32));
    os1 << "AQSSOCT_ATTR_KCLOCK_FILTER_MODE=";
    switch (int32)
    {
    case AQSSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED:
        os1 << "AQSSOCT_VAL_KCLOCK_FILTER_MODE_DISABLED\n";
        break;
    case AQSSOCT_VAL_KCLOCK_FILTER_MODE_DEFAULT:
        os1 << "AQSSOCT_VAL_KCLOCK_FILTER_MODE_DEFAULT\n";
        break;
    case AQSSOCT_VAL_KCLOCK_FILTER_MODE_CUSTOM:
        os1 << "AQSSOCT_VAL_KCLOCK_FILTER_MODE_CUSTOM\n";
        break;
    default:
        os1 << "Unknown\n";
        break;
    }

    // Scanner control is not available on U5303A
    if (strcmp(instrumentModel, "U5303A") != 0)
    {
        /*- ScannerControl */
        checkApiCall(AqSsoct_GetAttributeViInt32(session, "", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_MODE, &int32));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_MODE=";
        switch (int32)
        {
        case AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_SAWTOOTH:
            os1 << "AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_SAWTOOTH\n";
            break;
        case AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_DUAL_SWEEP:
            os1 << "AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_DUAL_SWEEP\n";
            break;
        case AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM:
            os1 << "AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM\n";
            break;
        case AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YB:
            os1 << "AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YB\n";
            break;
        case AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YA:
            os1 << "AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YA\n";
            break;
        case AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XBA_YBA:
            os1 << "AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XBA_YBA\n";
            break;
        default:
            os1 << "Unknown\n";
            break;
        }

        /*- AnalogOut AnalogOutX,AnalogOutY */
        checkApiCall(AqSsoct_GetAttributeViBoolean(session, "AnalogOutX", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_ENABLED, &boolean));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_ENABLED|AnalogOutX=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';
        checkApiCall(AqSsoct_GetAttributeViBoolean(session, "AnalogOutY", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_ENABLED, &boolean));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_ENABLED|AnalogOutY=" << ((boolean == VI_TRUE) ? "True" : "False") << '\n';
        checkApiCall(AqSsoct_GetAttributeViReal64(session, "AnalogOutX", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_RANGE, &real64));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_RANGE|AnalogOutX=" << real64 << '\n';
        checkApiCall(AqSsoct_GetAttributeViReal64(session, "AnalogOutY", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_RANGE, &real64));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_RANGE|AnalogOutY=" << real64 << '\n';
        checkApiCall(AqSsoct_GetAttributeViReal64(session, "AnalogOutX", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_OFFSET, &real64));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_OFFSET|AnalogOutX=" << real64 << '\n';
        checkApiCall(AqSsoct_GetAttributeViReal64(session, "AnalogOutY", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_OFFSET, &real64));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_OFFSET|AnalogOutY=" << real64 << '\n';
        checkApiCall(AqSsoct_GetAttributeViInt32(session, "AnalogOutX", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_SETTLING_DELAY, &int32));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_SETTLING_DELAY|AnalogOutX=" << int32 << '\n';
        checkApiCall(AqSsoct_GetAttributeViInt32(session, "AnalogOutY", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_SETTLING_DELAY, &int32));
        os1 << "AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_SETTLING_DELAY|AnalogOutY=" << int32 << '\n';
    }

    /*- ControlIO */
    checkApiCall(AqSsoct_GetAttributeViString(session, "ControlIO1", AQSSOCT_ATTR_CONTROL_IO_SIGNAL, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_CONTROL_IO_SIGNAL|ControlIO1=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "ControlIO2", AQSSOCT_ATTR_CONTROL_IO_SIGNAL, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_CONTROL_IO_SIGNAL|ControlIO2=" << str << '\n';
    checkApiCall(AqSsoct_GetAttributeViString(session, "ControlIO3", AQSSOCT_ATTR_CONTROL_IO_SIGNAL, sizeof(str), str));
    os1 << "AQSSOCT_ATTR_CONTROL_IO_SIGNAL|ControlIO3=" << str << '\n';

    /*- Channels */
    checkApiCall(AqSsoct_GetAttributeViReal64(session, "Channel1", AQSSOCT_ATTR_VERTICAL_RANGE, &real64));
    os1 << "AQSSOCT_ATTR_VERTICAL_RANGE|Channel1=" << real64 << '\n';
    checkApiCall(AqSsoct_GetAttributeViReal64(session, "Channel2", AQSSOCT_ATTR_VERTICAL_RANGE, &real64));
    os1 << "AQSSOCT_ATTR_VERTICAL_RANGE|Channel2=" << real64 << '\n';
    checkApiCall(AqSsoct_GetAttributeViReal64(session, "Channel1", AQSSOCT_ATTR_VERTICAL_OFFSET, &real64));
    os1 << "AQSSOCT_ATTR_VERTICAL_OFFSET|Channel1=" << real64 << '\n';
    checkApiCall(AqSsoct_GetAttributeViReal64(session, "Channel2", AQSSOCT_ATTR_VERTICAL_OFFSET, &real64));
    os1 << "AQSSOCT_ATTR_VERTICAL_OFFSET|Channel2=" << real64 << '\n';

    os1.close();
}
#pragma endregion

DataAcquisitionAcqiris::DataAcquisitionAcqiris(char * resource)
{
    m_pBuffer = 0;
    m_AcquisitionMode = 0;
    m_samplesPerSec = 0.0;

    ConfigureBoard();
};

BOOL DataAcquisitionAcqiris::ConfigureBoard()
{
    ViChar str[128] = { '\0' };
    ViChar instrumentModel[128] = { '\0' };
    ViBoolean simulate;
    ViBoolean idQuery = VI_FALSE;
    ViBoolean reset = VI_FALSE;
    string input;

    // An input signal is necessary if the example is run in non simulated mode, otherwise
    // the acquisition will time out.
    char options[] = "Simulate=false, DriverSetup= Model=SA220P";

    cerr << "  CPP_IVIC_SS_OCT Example Code\n\n";

    // Initialize the driver. See driver help topic "Initializing the IVI-C Driver" for additional information.
    checkApiCall(AqSsoct_InitWithOptions(resource, idQuery, reset, options, &session));

    checkApiCall(AqSsoct_GetAttributeViString(session, "", AQSSOCT_ATTR_INSTRUMENT_MODEL, sizeof(instrumentModel), instrumentModel));
    cerr << "Instrument model:   " << instrumentModel << '\n';
    checkApiCall(AqSsoct_GetAttributeViBoolean(session, "", AQSSOCT_ATTR_SIMULATE, &simulate));
    cerr << "\nSimulate:            " << (simulate == VI_TRUE ? "True" : "False") << "\n\n";

    bool isU53 = false;

    // Configure the OCT channel and K-clock channel sub-systems
    checkApiCall(AqSsoct_ConfigureChannel(session, "Channel1", (isU53 ? Channel1RangeU53xx : Channel1RangeSA2xx), Channel1Offset));
    checkApiCall(AqSsoct_ConfigureChannel(session, "Channel2", (isU53 ? Channel2RangeU53xx : Channel2RangeSA2xx), Channel2Offset));

    // Configure the number of consecutive A-scans to average
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_IMAGE_PROCESSING_ASCAN_NUMBER_OF_AVERAGES, nAscanAvg));

    // Configure the image attributes
    checkApiCall(AqSsoct_ImageConfigure(session, dataFormat, ascanSize, bscanSize, bscanDelay, bscanTrigMode, cscanSize, cscanDelay, cscanTrigMode));

    // Configure the type of FFT window to apply
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_IMAGE_PROCESSING_FFT_WINDOW_TYPE, fftProcessing));

    checkApiCall(AqSsoct_SetAttributeViString(session, "ControlIO1", AQSSOCT_ATTR_CONTROL_IO_SIGNAL, "Out-AScanSync"));
    // In-BScanSync and In-CScanSync are not used in free running mode
    checkApiCall(AqSsoct_SetAttributeViString(session, "ControlIO2", AQSSOCT_ATTR_CONTROL_IO_SIGNAL, "In-BScanSync"));
    checkApiCall(AqSsoct_SetAttributeViString(session, "ControlIO3", AQSSOCT_ATTR_CONTROL_IO_SIGNAL, "In-CScanSync"));

    // Configure the A-scan sub-system
    checkApiCall(AqSsoct_AScanConfigure(session, acquisitionSize, decimationRatio, primarySweepSync, secondarySweepEnabled));

    // Configure the A-scan trigger sub-system
    checkApiCall(AqSsoct_AScanConfigureTrigger(session, level, trDelayPrimarySweep, trDelaySecondarySweep));

    // The following attributes depends on the light source characteristics
    // Specifies the delay between the A-scan trigger and the K-clock for a primary sweep.
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP, delayPrimarySweep));
    // Specifies the delay between the A-scan trigger and the K-clock for a secondary sweep.
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_KCLOCK_DELAY_SECONDARY_SWEEP, delaySecondarySweep));
    // Selects if a filter is applied to the K-clock signal.
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_KCLOCK_FILTER_MODE, filterMode));
    // Specifies the gain applied to the imaginary part of the K-clock signal for the Hilbert transform.
    checkApiCall(AqSsoct_SetAttributeViReal64(session, VI_NULL, AQSSOCT_ATTR_KCLOCK_HILBERT_GAIN, hilbertGain));
    // Specifies the offset applied to the imaginary part of the K-clock signal for the Hilbert transform.
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_KCLOCK_HILBERT_OFFSET, hilbertOffset));

    // Specify if the header is returned for each A-scan
    checkApiCall(AqSsoct_SetAttributeViBoolean(session, VI_NULL, AQSSOCT_ATTR_IMAGE_ADVANCED_HEADER_ENABLED, headerEnabled));


    // The B-scan size, C-scan size and analog out mode must be set before loading the custom pattern
    checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_MODE, scannerControlAnalogOutMode));


    //cslong add  同 trDelayPrimarySweep
    //checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_ASCAN_TRIGGER_DELAY_PRIMARY_SWEEP, trDelayPrimarySweep));

    

    ViInt32 dataWidth = 16;
    ViInt64 numElements = 0;
    // Determine the minimum amount of memory that is needed to fetch the image data with maximum performance.
    checkApiCall(AqSsoct_QueryMinDataMemory(session, dataFormat, dataWidth, numAScansToFetch, &numElements));
    
    // Save the current configuration
    //WriteConfig();

    // Check if a self-calibration is required and perform a self-calibration if needed
    ViBoolean calibrationIsRequired = VI_FALSE;//VI_TRUE
    checkApiCall(AqSsoct_GetAttributeViBoolean(session, VI_NULL, AQSSOCT_ATTR_CALIBRATION_IS_REQUIRED, &calibrationIsRequired));
    if ((calibrationIsRequired == VI_TRUE) || (backgroundRemovalEnabled == true))
    {
        if (calibrationIsRequired == VI_TRUE)
        {
            // Perform the self-calibration.
           checkApiCall(AqSsoct_SelfCalibrate(session));
        }
    }
    else
    {
        cerr << "\nPress to start the acquisition";
    }
    // Set the background removal
    checkApiCall(AqSsoct_SetAttributeViBoolean(session, VI_NULL, AQSSOCT_ATTR_IMAGE_PROCESSING_BACKGROUND_REMOVAL_ENABLED, backgroundRemovalEnabled));

  

    if (advancedResamplingEnable && (!isU53))
    {
        cerr << "\n\nConfiguring Advanced Resampling Mode";
        if ((!headerEnabled) || (bscanSize < 128) || (dataFormat == AQSSOCT_VAL_IMAGE_DATA_FORMAT_RAW))
        {
            cerr << "\n'Acquire K-clock' can be run under the following conditions:";
            cerr << "\n o	Data Format must be in Remapped or FFT mode:";
            cerr << "\n o	Header is enabled:";
            cerr << "\n o	B-scan size >= 128:";
        }
        else
        {
            // Set the resampling mode to Default resampling mode.
            checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_IMAGE_PROCESSING_RESAMPLING_MODE, AQSSOCT_VAL_RESAMPLING_MODE_DEFAULT));

            // Capture the K-clock to extract resampling information. 
            checkApiCall(AqSsoct_ProcessingAcquireKClock(session, 1000));
            cerr << "\nCapture the K-clock to extract resampling information.";

            // Set the resampling mode to Advanced resampling mode.
            checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_IMAGE_PROCESSING_RESAMPLING_MODE, AQSSOCT_VAL_RESAMPLING_MODE_ADVANCED));
            cerr << "\nSet the resampling mode to Advanced resampling mode.";

            // Read the current resampling step.
            checkApiCall(AqSsoct_GetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_IMAGE_PROCESSING_RESAMPLING_STEP, &resamplingStep));
            cerr << "\nResampling Step: " << resamplingStep;
        }
    }

    return true;
}

DataAcquisitionAcqiris::~DataAcquisitionAcqiris() 
{
    if (m_pBuffer != NULL)
    {
        delete[] m_pBuffer;
        m_pBuffer = NULL;
    }
    checkApiCall(AqSsoct_close(session));
};
void DataAcquisitionAcqiris::setDaqCalibration(DaqCalibration* daqCalibration) 
{
    m_pDaqCali = daqCalibration;
    // There are no pre-trigger samples in NPT mode


    //U32 postTriggerSamples = 2048;

    if (ascanSize != daqCalibration->m_uiNumPixels ||
        bscanSize != daqCalibration->m_uiNumAscan ||
        cscanSize != daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat)
    {
        ascanSize = daqCalibration->m_uiNumPixels;

        bscanSize = daqCalibration->m_uiNumAscan;
        cscanSize = daqCalibration->m_uiNumBscan * daqCalibration->m_uiNumBscanRepeat;
        //numAScansToFetch = cscanSize <40 ? bscanSize *cscanSize : bscanSize * 40;
        numAScansToFetch = bscanSize;
    }
    else
    {
        return;
    }
    
    // Configure the image attributes
    checkApiCall(AqSsoct_ImageConfigure(session, dataFormat, ascanSize, bscanSize, bscanDelay, bscanTrigMode, cscanSize, cscanDelay, cscanTrigMode));

   // checkApiCall(AqSsoct_SelfCalibrate(session));

    // TODO: Specify the total number of buffers to capture
    U32 buffersPerAcquisition = daqCalibration->m_uiNumBscan* daqCalibration->m_uiNumBscanRepeat;


    //ConfigureBoard();


    // TODO: Select which channels to capture (A, B, or both)
    U32 channelMask = CHANNEL_A;

    // TODO: Select if you wish to save the sample data to a file
    BOOL saveData = true;

 
  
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
    WriteConfig();
};
void DataAcquisitionAcqiris::startAcquire() 
{
    
    //static int   delayCnt = 1024;
    //delayCnt -=8 ;
    //if (delayCnt < -1024)
    //{
    //    delayCnt = 1024;
    // }
    ////256
    // checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_ASCAN_TRIGGER_DELAY_PRIMARY_SWEEP, delayCnt));
    // checkApiCall(AqSsoct_SetAttributeViInt32(session, VI_NULL, AQSSOCT_ATTR_KCLOCK_DELAY_PRIMARY_SWEEP, 0));
     

//
//    static const ViInt32 nCoeff = 48;
//    ViReal64 coeffsChannel1[nCoeff] = {
//
//5.23139396e-04 ,-8.79950204e-04,  1.39312254e-03, -1.83624587e-03,
//  1.99808608e-03, -1.63259072e-03,  5.16899689e-04,  1.47248227e-03,
// -4.27895797e-03,  7.60256276e-03, -1.08749496e-02,  1.32862463e-02,
// -1.38731607e-02,  1.16645687e-02, -5.85979076e-03, -3.98771708e-03,
//  1.78172875e-02, -3.49807599e-02,  5.42508613e-02, -7.39361531e-02,
//  9.20857685e-02, -1.06757572e-01,  1.16301694e-01,  8.80387351e-01,
//  1.16301694e-01, -1.06757572e-01,  9.20857685e-02, -7.39361531e-02,
//  5.42508613e-02, -3.49807599e-02,  1.78172875e-02, -3.98771708e-03,
// -5.85979076e-03,  1.16645687e-02, -1.38731607e-02,  1.32862463e-02,
// -1.08749496e-02,  7.60256276e-03, -4.27895797e-03,  1.47248227e-03,
//  5.16899689e-04, -1.63259072e-03,  1.99808608e-03, -1.83624587e-03,
//  1.39312254e-03, -8.79950204e-04,  5.23139396e-04,  0.0
//    };
//    ViReal64 coeffsChannel2[nCoeff] = {
//        -2.37110071e-06,  1.31526530e-03 , 1.06412387e-06, -1.01719364e-02,
//        4.32947506e-06,  5.36237176e-03, -2.74017983e-06,  1.08733822e-02,
//        -5.33067571e-06, -2.50683455e-02,  3.38825685e-06,  1.05139039e-02,
//        6.35011143e-07,  3.40630428e-02, -4.88006064e-06, -6.30982459e-02,
//        3.09700845e-06,  1.46627592e-02,  2.58441956e-06,  1.23399976e-01,
//        -3.50997908e-06, -2.80335093e-01,  3.73370104e-06,  3.49619407e-01,
//        3.73370104e-06, -2.80335093e-01, -3.50997908e-06,  1.23399976e-01,
//        2.58441956e-06,  1.46627592e-02,  3.09700845e-06, -6.30982459e-02,
//        -4.88006064e-06,  3.40630428e-02,  6.35011143e-07,  1.05139039e-02,
//        3.38825685e-06, -2.50683455e-02, -5.33067571e-06,  1.08733822e-02,
//        -2.74017983e-06,  5.36237176e-03,  4.32947506e-06, -1.01719364e-02,
//        1.06412387e-06,  1.31526530e-03, -2.37110071e-06, 0.0 };
//    checkApiCall(AqSsoct_LoadChannelFilter(session, "Channel1", nCoeff, coeffsChannel1));
//    checkApiCall(AqSsoct_LoadChannelFilter(session, "Channel2", nCoeff, coeffsChannel2));



    checkApiCall(AqSsoct_AScanStart(session));

    //LOG4CPLUS_TRACE(_logger, "End DataAcquisitionAcqiris::startAcquire ");
};


void DataAcquisitionAcqiris::copyData(DataBuffer& pBuf) 
{ 
//    if (!isSimTest)
//    {
//#pragma omp parallel for
//        for (int i = 0; i < m_pDaqCali->m_uiNumAscan * m_postTriggerSamples; ++i)
//        {
//            m_pBuffer[i] = m_pBuffer[i] >> 4;
//        }
//    }
//    pBuf.bufferCopyInAdd((unsigned short*)m_pBuffer, m_pDaqCali->m_uiNumAscan * m_postTriggerSamples);


    //cslong 模拟相机数据返回
    bool   isSimTest = false;
    string strTestFile = "c:\\testData\\202211_Cro_2.5x2.5_P0106.bin";
    try
    {
        pBuf.InitLen();
        bool saveData = false;

        ViInt32 dataWidth = 16;
        ViInt64 numElements = 0;
        // Determine the minimum amount of memory that is needed to fetch the image data with maximum performance.
        checkApiCall(AqSsoct_QueryMinDataMemory(session, dataFormat, dataWidth, numAScansToFetch, &numElements));
        // Allocate memory for the data to fetch
        vector<ViInt16> elements(numElements);


        bool isU53 = false;
        ViInt32 arrayActualSize = 0;
        ViInt64 headerSize = 0;
        ViInt64 dataSize = 0;
        ViInt64 availableAscans = 0;
        ViInt64 actualAscans = 0;
        ViInt64 firstValidElement = 0;

        BOOL success = TRUE;
        RETURN_CODE retCode;

        U32 buffersCompleted = 0;
        INT64 bytesTransferred = 0;
        int bufferIndex = 0;
        ViInt32 maxAscanToRead = bscanSize * cscanSize;
        ifstream is;
        if (isSimTest)
        {
            is.open(strTestFile, ios::in | ios::binary);
        }
        ofstream os1;
        if (saveData)
        {
            os1.open(channel1DataFileName, ios_base::out | ios_base::trunc | ios_base::binary);
        }

        ofstream os2;
        if (saveData)
        {
            os2.open(channel2DataFileName, ios_base::out | ios_base::trunc | ios_base::binary);
        }

        ViInt64 totalAscanRead = 0;
        ViInt64 totalArrraySize = 0;

        auto startTime = system_clock::now();
        auto endTime = startTime + duration;
        auto firstFetchTimeout = startTime + seconds(5);
        ViInt64 loop = 0;

        const int maxHeaderToDisplay = 20;
        int nHeaderDisplayed = 0;

        auto anOutOffsetUpdateAt = system_clock::now() + seconds(1);
        double anOutOffset = 0.0;
        double anOutOffsetIncrement = 1;

        while (system_clock::now() <= endTime || totalAscanRead < maxAscanToRead)
        {
            loop++;

            // Returns the image data which the ADC Card has acquired. Once the A-scan acquisition has been started,
            // this function must be called continuously to retrieve the acquired data. The function returns the requested number of completed A-scans.
            // If the number of available A-scans ready for transfer is less than the requested number, the function will instead return the number of available A-scans.
            checkApiCall(AqSsoct_FetchImageInt16(session, "Channel1", numAScansToFetch, elements.size(), elements.data(), &arrayActualSize, &dataFormat, &headerSize, &dataSize, &availableAscans, &actualAscans, &firstValidElement));

            // Move the custom ramp on AnalogOutX and AnalogOutY
            if (((scannerControlAnalogOutMode == AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YA) ||
                (scannerControlAnalogOutMode == AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XA_YB) ||
                (scannerControlAnalogOutMode == AQSSOCT_VAL_SCANNER_CONTROL_ANALOG_OUT_MODE_CUSTOM_XBA_YBA)) &&
                system_clock::now() >= anOutOffsetUpdateAt)
            {
                anOutOffset += anOutOffsetIncrement;
                if ((anOutOffset < -3.0) || (anOutOffset > 3.0))
                {
                    anOutOffsetIncrement *= -1;
                    anOutOffset += 2 * anOutOffsetIncrement;
                }
                checkApiCall(AqSsoct_SetAttributeViReal64(session, "AnalogOutX", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_OFFSET, +1 * anOutOffset));
                checkApiCall(AqSsoct_SetAttributeViReal64(session, "AnalogOutY", AQSSOCT_ATTR_SCANNER_CONTROL_ANALOG_OUT_VOLTAGE_OFFSET, -1 * anOutOffset));
                anOutOffsetUpdateAt = system_clock::now() + seconds(1);
            }

            //if (loop % 500 == 0)
            {
                ViBoolean overflow = VI_FALSE;
                checkApiCall(AqSsoct_GetAttributeViBoolean(session, VI_NULL, AQSSOCT_ATTR_IMAGE_ADVANCED_IS_STREAM_OVERFLOW, &overflow));
                if (overflow)
                {
                    LOG4CPLUS_INFO(_logger, "AqSsoct_GetAttributeViBoolean:" << overflow);
                }
            }

            if (actualAscans == 0)
            {
                sleep_for(std::chrono::milliseconds(2));

                if (totalAscanRead == 0 && system_clock::now() > firstFetchTimeout)
                {
                    pBuf.Success(false);
                    cerr << "\nNo data available. Check input signal and trigger configuration.\n";
                    break;
                }
            }
            else
            {
                int frame = arrayActualSize / (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels);
                int tmp = arrayActualSize % (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels);
                if (tmp != 0)
                {
                    int ddd = 90;
                }
                if (m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels != arrayActualSize
                    || firstValidElement != 0)
                {
                    int eee = 90;
                    //return;
                    
                }
                pBuf.bufferCopyInAdd((unsigned short*)&elements[0], m_pDaqCali->m_uiNumAscan * m_pDaqCali->m_uiNumPixels, frame);

                if (saveData)
                {
                    os1.write(reinterpret_cast<char const*>(&elements.at(firstValidElement)), sizeof(ViInt16) * arrayActualSize);
                }

                if (dataFormat == AQSSOCT_VAL_IMAGE_DATA_FORMAT_RAW)
                {
                    checkApiCall(AqSsoct_FetchImageInt16(session, "Channel2", numAScansToFetch, elements.size(), elements.data(), &arrayActualSize, &dataFormat, &headerSize, &dataSize, &availableAscans, &actualAscans, &firstValidElement));
                    //checkApiCall(AqSsoct_FetchImageInt16((unsigned short*)&elements[0], "Channel2", numAScansToFetch, elements.size(), elements.data(), &arrayActualSize, &dataFormat, &headerSize, &dataSize, &availableAscans, &actualAscans, &firstValidElement));
                    if (saveData)
                    {
                        os2.write(reinterpret_cast<char const*>(&elements.at(firstValidElement)), sizeof(ViInt16) * arrayActualSize);
                    }
                }

                totalArrraySize += arrayActualSize;
                totalAscanRead += actualAscans;

                if (totalAscanRead >= maxAscanToRead) 
                {
                    break;
                }
            }
        }
        if (isSimTest)
        {
            is.close();
        }
        if (saveData)
        {
            os1.close();
        }
        if (saveData)
        {
            os2.close();
        }
        pBuf.Success(true);
    }
    catch (std::exception& ex) {
        throw std::invalid_argument("DataAcquisition bufferCopyIn error");
        pBuf.Success(false);
    }
};

void DataAcquisitionAcqiris::ResetAcquisition()
{
    
};

bool  DataAcquisitionAcqiris::IsStartAcquire() { return true; };
void DataAcquisitionAcqiris::stopAcquire() 
{
    checkApiCall(AqSsoct_AScanAbort(session));
};
void DataAcquisitionAcqiris::setAcquireMode(int mode) 
{ 
    m_AcquisitionMode = mode;
};