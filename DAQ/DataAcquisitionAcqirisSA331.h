#pragma once

#include "iDataAcquisition.h"
//#include "AlazarApi.h"



#if ((!defined(_WIN32)) && (!defined(_DRIVER_)))
#    include <stdbool.h>
#endif

#include "AlazarCmd.h"
#include "AlazarError.h"

#ifdef _WIN32
#    include "wchar.h"
#endif // _WIN32

/**
 *  @cond INTERNAL_DECLARATIONS
 */
#ifdef _WIN32
#    ifndef _DRIVER_
#        include <windows.h>
#    endif
typedef signed char S8, * PS8;
typedef unsigned char U8, * PU8, BOOLEAN;
typedef signed short S16, * PS16;
typedef unsigned short U16, * PU16;
typedef signed long S32, * PS32;
typedef unsigned long U32, * PU32;
typedef __int64 S64, * PS64;
typedef unsigned __int64 U64, * PU64;
typedef void* HANDLE;
#elif defined(_OSX_)
typedef uint8_t BOOLEAN;
typedef void* HANDLE;
typedef void* PVOID;
typedef int16_t S16;
typedef int32_t S32;
typedef int64_t S64;
typedef uint8_t UCHAR;
typedef uint16_t USHORT;
typedef uint8_t U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;
#else
#    include <linux/types.h>
#    ifndef __PCITYPES_H // Types are already defined in PciTypes.h
typedef __s8 S8, * PS8;
typedef __u8 U8, * PU8, BOOLEAN;
typedef __s16 S16, * PS16;
typedef __u16 U16, * PU16;
typedef __s32 S32, * PS32;
typedef __u32 U32, * PU32;
typedef __s64 LONGLONG, S64, * PS64;
typedef __u64 ULONGLONG, U64, * PU64;
typedef void* HANDLE;
typedef int PLX_DRIVER_HANDLE; // Linux-specific driver handle
typedef void VOID, * PVOID;
#        define INVALID_HANDLE_VALUE (HANDLE) - 1
#    endif // __PCITYPES_H
#endif     // _WIN32

#ifndef EXPORT
#    define EXPORT
#endif

#ifndef BOOL
#    define BOOL int
#endif

#ifndef TRUE
#    define TRUE 1
#endif

#ifndef FALSE
#    define FALSE 0
#endif

#ifndef BYTE
#    define BYTE U8
#endif

#ifndef INT64
#    define INT64 S64
#endif


#define BUFFER_COUNT 4

enum class  BOARDTYPE
{
	ADQ_220 = 0,
	ADQ_240,
	ADQ_331
};

class DataAcquisitionAcqirisSA331 :public iDataAcquisition
{
private:
	HANDLE m_boardHandle;
	BOOL ConfigureBoard();

	DaqCalibration* m_pDaqCali;
	// Globals variables
	//U16* BufferArray[BUFFER_COUNT];
	double m_samplesPerSec;
	U32 m_postTriggerSamples;
	U32 m_bytesPerBuffer;

	int m_AcquisitionMode;

	U16* m_pBuffer;
	//TODO test
	unsigned long long m_CopyDataCnt;
	int m_AcquireKClockState;
	void SetAcquireKClockState();

	BOARDTYPE  m_boardTYpe;
public:
	DataAcquisitionAcqirisSA331(char * resource) ;
	~DataAcquisitionAcqirisSA331() ;
	virtual void setDaqCalibration(DaqCalibration* daqCalibration) ;
	virtual void startAcquire() ;

	virtual bool  IsStartAcquire() ;
	virtual void stopAcquire() ;
	virtual void setAcquireMode(int mode) ;
	virtual void copyData(DataBuffer& pBuf) ;
	virtual void getData(void* pBuf, __int64 maxFrame, __int64& recActualFrame);
	virtual void ResetAcquisition() ;
};

