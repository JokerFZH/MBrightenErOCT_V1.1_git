#include <omp.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include "niimaq.h" //includes the functions of the IMAQ library
//#include "fftw3.h"
#include <conio.h>
#include <stdlib.h>
#define _USE_MATH_DEFINES
#include "math.h"
#include <string.h>
#include <iostream>
#include <tchar.h>
//#include "bspline.h"
#include "MAQEngine.h"
#include <vector>
#include <fstream>

#include "DAQ_logger.h"

//#define LAMBDA_0 859 // this is for the Basler High Speed B2 system with 160mm lens and 1200 grating

//fixation target constants
#define LED_AUTOBAUD 85
#define LED_CLEARSCREEN 69
#define LED_DRAWrect 114
#define NUM_RING_BUFFERS 10000

// error checking macro
#define errChk(fCall) if (error = (fCall), error < 0) {goto Error;} else

#define IMG_ATTR_EXTENDED_MEMORY (_IMG_BASE + 0x0539) 

static void *ImaqBuffer = NULL;
static short *ImaqBuffers[NUM_RING_BUFFERS];
static int preframe = -1;
BOOL APIENTRY DllMain(HMODULE hModule,
	DWORD  ul_reason_for_call,
	LPVOID lpReserved
	)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}


int DisplayIMAQError(Int32 error)
{
	//debug @Tao 09/30/16
	/*std::ofstream logfile("D:/grabImage_log.txt",std::ofstream::app);
	logfile<<__FUNCTION__<<"	running into Start Grab Image!"<<std::endl;
	logfile.close();*/
	static Int8 ErrorMessage[256];
	memset(ErrorMessage, 0x00, sizeof(ErrorMessage));

	// converts error code to a message
	imgShowError(error, ErrorMessage);

	//save error meaage in file
	/*fopen_s( &debug_file, "C:\\test\\error.txt", "w");
	fwrite(ErrorMessage, sizeof(ErrorMessage), 1, debug_file);
	fwrite("\n", sizeof("\n"), 1, debug_file);
	fclose(debug_file);*/
	DAQ_LOGGER_ERROR << __FUNCTION__ << " ErrorMessage:" << ErrorMessage;
	throw std::invalid_argument(ErrorMessage);
	return 0;

} // end of DisplayIMAQError

void *InitializeSession(const char* interface_name, int numPixels, int numLines)
{
	//printf("in InitializeSession; numPixels:%d, numLines:%d.\n", numPixels, numLines);
	struct InitAcqBlock *initacqblk = (struct InitAcqBlock *) malloc(sizeof(struct InitAcqBlock));
	std::ofstream out_param("log_wh.txt", std::ofstream::app);
	//cslong error ÙxÖµžé0
	Int32 error = 0;

	SESSION_ID   Sid = 0;
	INTERFACE_ID Iid = 0;

	errChk(imgInterfaceOpen(interface_name, &Iid));
	errChk(imgSessionOpen(Iid, &Sid));
	//errChk(imgSetAttribute (Sid, IMG_ATTR_EXTENDED_MEMORY, 0));

	// Set attribute
	
	out_param << "	num Pixels:" << numPixels << "	numLines:" << numLines << std::endl;
	out_param << "--------------------------------------------------------------------" << std::endl;
	out_param.close();
	errChk(imgSetAttribute2(Sid, IMG_ATTR_ACQWINDOW_WIDTH, numPixels));
	errChk(imgSetAttribute2(Sid, IMG_ATTR_ACQWINDOW_HEIGHT, numLines));
	//errChk(imgSetAttribute2 (Sid, IMG_ATTR_ACQWINDOW_WIDTH, numPixels));
	//errChk(imgSetAttribute2 (Sid, IMG_ATTR_ACQWINDOW_HEIGHT, numLines));
	//errChk(imgSetAttribute2 (Sid, IMG_ATTR_ACQWINDOW_HEIGHT, 1));

	// reset works @brian
	//errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROI_WIDTH, numPixels));
	////errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROI_HEIGHT, numLines));
	//errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROI_HEIGHT, 1));
	//errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROWPIXELS, numPixels)); 
	// create acqblk
	(*initacqblk).Sid = Sid;
	(*initacqblk).Iid = Iid;

	//printf("in InitializeSession 2 %d. %d\n", Sid, Iid);

	return initacqblk;

	//if no preview is needed, pass in 0 for all image pointers.

Error:
	if (error < 0)
	{
		out_param.close();
		DAQ_LOGGER_ERROR << __FUNCTION__ << " InitializeSession error";
		DisplayIMAQError(error);

	}
	return 0;
} // end of InitializeSessionRTFFT



bool EndSession(void *initacqblk)
{
	Int32 error;

	struct InitAcqBlock *ab = (struct InitAcqBlock *)initacqblk;
	// add by tao 08/22/2017
	//errChk(imgSessionAbort((*ab).Sid, NULL));

	errChk(imgClose((*ab).Sid, TRUE));
	errChk(imgClose((*ab).Iid, TRUE));
	//printf("in EndSession.\n");
	DAQ_LOGGER_TRACE << __FUNCTION__ << (*ab).Iid << "\t" << (*ab).Sid << "	Session ended";
	return true;
Error:
	if (error < 0)
	{
		DAQ_LOGGER_ERROR << __FUNCTION__ << "EndSession error";
		DisplayIMAQError(error);

		throw;
	}
	return false;
} // end of EndSession


void *AllocateACQMemory(void *initacqblk, long NbPixel, uInt32 *ListNbLine, long NbFrame, long iterations)
{

	if (initacqblk == NULL)
	{
		throw std::invalid_argument("AllocateACQMemory error  initacqblk == null");
		return NULL;
	}
	//std::cout<<"Debug: "<<__FUNCTION__<<" ListNbLine: "<<ListNbLine[0]<<std::endl;
	//DAQ_LOGGER_TRACE << __FUNCTION__;
	//system("pause");
	preframe = -1;
	BUFLIST_ID	 Bid;
	//debug @Tao 10/07/2016
	/*std::ofstream logfile("D:/Imaqbuffers.txt",std::ofstream::app);
	logfile<<"\n-------------------------------------------------------------"<<std::endl;*/

	int i, error;
	struct InitAcqBlock *ab = (struct InitAcqBlock *)initacqblk;
	struct AcqBlock *acqblk = (struct AcqBlock *) malloc(sizeof(struct AcqBlock));
	uInt32    bufCmd, bufSize, bytesPerPixel;
	uInt16   *MemQue;
	// manually define Imaqbuffer number
	//static Int8 *ImaqBuffers[10000];
	//Int8 *ImaqBuffers[250];
	for (int i = 0; i < NUM_RING_BUFFERS; i++)
	//for (int i = 0; i < 256; i++)
	{
		ImaqBuffers[i] = NULL;
	}
	//Int8 *ImaqBuffers = NULL;

	(*acqblk).Iid = (*ab).Iid;
	(*acqblk).Sid = (*ab).Sid;

	// Compute the size of the required buffer
	errChk(imgGetAttribute((*acqblk).Sid, IMG_ATTR_BYTESPERPIXEL, &bytesPerPixel));

	// Create a buffer list with n elements
	std::cout << "	buffer list num:	" << NbFrame << std::endl;
	errChk(imgCreateBufList(NbFrame, &Bid));
	DAQ_LOGGER_TRACE << "	Bid:" << Bid;
	// for finding maximum number of lines
	uInt32 MaxNbLine = ListNbLine[0];
	// for calculating memory queue size
	uInt32 bufSizeTotal = 0;
	//printf("in AllocateACQMemory 2. bytesPerPixel:%d, \n", bytesPerPixel);
	std::cout << ListNbLine[0] << std::endl;
	for (i = 0; i < NbFrame; i++)
	{
		bufSize = ListNbLine[0] * NbPixel * bytesPerPixel;
		//printf("in AllocateACQMemory 2.5 Sid:%d. bufSize:%d\n", (*acqblk).Sid, bufSize);
		errChk(imgCreateBuffer((*acqblk).Sid, IMG_HOST_FRAME, bufSize, (void**)&ImaqBuffers[i]));
		errChk(imgSetBufferElement2(Bid, i, IMG_BUFF_ADDRESS, (uInt32)ImaqBuffers[i]))
		//printf("in AllocateACQMemory 4.\n");
		errChk(imgSetBufferElement2(Bid, i, IMG_BUFF_SIZE, bufSize));
		bufCmd = (i == (NbFrame - 1)) ? IMG_CMD_LOOP : IMG_CMD_NEXT;
		errChk(imgSetBufferElement2(Bid, i, IMG_BUFF_COMMAND, bufCmd));
		//printf("in AllocateACQMemory 5.\n");
		if (ListNbLine[i] > MaxNbLine)
		{
			MaxNbLine = ListNbLine[0];
		}
		bufSizeTotal += ListNbLine[0] * NbPixel;
		//logfile<<*(ImaqBuffers[i])<<std::endl;
	}
	std::cout << "	max line:	" << MaxNbLine << std::endl;
	//logfile<<"bufsizeTotal:"<<bufSizeTotal<<std::endl;
	//printf("in AllocateACQMemory 6.\n");
	// Lock down the buffers contained in the buffer list
	errChk(imgMemLock(Bid));

	// allocate memory queue
	MemQue = (uInt16 *)malloc(bufSizeTotal*iterations*sizeof(uInt16));
	std::cout << "\talloc mem :" << bufSizeTotal*iterations*sizeof(uInt16) << std::endl;

	(*acqblk).Bid = Bid;
	(*acqblk).NbPixel = NbPixel;
	(*acqblk).NbLine = MaxNbLine;
	(*acqblk).NbFrame = NbFrame;
	(*acqblk).MemQue = MemQue;
	//printf("in AllocateACQMemory; NbPixel:%d, NbLine:%d.\n", (*acqblk).NbPixel, (*acqblk).NbLine);
	DAQ_LOGGER_DEBUG << "	acqblk->Bid:" << acqblk->Bid << "	acqblk->Iid:" << acqblk->Iid << "	sizeof(acqblk->MemQue):" << sizeof(acqblk->MemQue) << "	acqblk->NbFrame:" << acqblk->NbFrame << "	acqblk->NbLine:" << acqblk->NbLine << "	acqblk->NbPixel:" << acqblk->NbPixel << "	acqblk->Sid:" << acqblk->Sid;

	return acqblk;

Error:
	if (error < 0)
	{
		DAQ_LOGGER_ERROR << __FUNCTION__ << "AllocateACQMemory error";
		DisplayIMAQError(error);
		//printf("in AllocateACQMemory error.\n");
	}

	return 0;
} //end AllocateACQMemory


bool DeallocateQueMemory(void *acqblk)
{
	Int32 error;
	struct AcqBlock *ab = (struct AcqBlock *)acqblk;

	// Free the grab buffer
	//printf("in DeallocateQueMemory 0.\n");
	errChk(imgDisposeBufList((*ab).Bid, TRUE));

	//printf("in DeallocateQueMemory 1.\n");
	// Free the queue memory

	// revised by Tao 01/05/2017
	if ((*ab).MemQue)
	{
		free((*ab).MemQue);
		(*ab).MemQue = NULL;
	}
	//printf("in DeallocateQueMemory end.\n");
	return true;

Error:
	if (error < 0)
	{
		//printf("in DeallocateQueMemory error.\n");
		DAQ_LOGGER_ERROR << __FUNCTION__ << "DeallocateQueMemory error";
		DisplayIMAQError(error);
	}
	return false;
} //end DeallocateQueMemory

//add by tao @08/21/2017
void* InitGrabImage(void *acqblk)
{
	if (acqblk == NULL)
	{
		throw std::invalid_argument("InitGrabImage error  acqblk == null");
		return NULL;
	}
	//debug @Tao 09/30/16
	/*std::ofstream logfile("D:/grabImage_log.txt",std::ofstream::app);
	logfile<<__FUNCTION__<<"	running into Start Grab Image!"<<std::endl;
	logfile.close();*/
	Int32 error;
	struct AcqBlock *ab = (struct AcqBlock *)acqblk;
	CALL_BACK_PTR callback = NULL;

	//debug @Tao 10/07/16
	/*std::ofstream logfile("D:/grabImage_log.txt",std::ofstream::app);
	logfile<<__FUNCTION__<<"	num of frame:"<<ab->NbFrame<<"	num of lines:"<<ab->NbLine<<"	num of pixels:"<<ab->NbPixel<<std::endl;
	logfile.close();*/

	//Set session attributes
	errChk(imgSetAttribute2((*ab).Sid, IMG_ATTR_ACQWINDOW_WIDTH, (*ab).NbPixel));
	errChk(imgSetAttribute2((*ab).Sid, IMG_ATTR_ACQWINDOW_HEIGHT, (*ab).NbLine));

	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 1";
	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	// Set trigger
	errChk(imgSessionTriggerConfigure2((*ab).Sid, IMG_SIGNAL_EXTERNAL, IMG_EXT_TRIG0, IMG_TRIG_POLAR_ACTIVEH, IMG_FRAMETIME_2SECONDS, IMG_TRIG_ACTION_BUFFER));
	//errChk(imgSessionLineTrigSource2((*ab).Sid, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));

	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 2";
	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	// Configure the session to use this buffer list
	errChk(imgSessionConfigure((*ab).Sid, (*ab).Bid));

	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 3";

Error:
	if (error < 0)
	{
		DAQ_LOGGER_ERROR << "no of errors: " << error;
		//printf("in StartGrabImage error.\n");
		DAQ_LOGGER_ERROR << __FUNCTION__ << "(*ab)->Bid:" << (*ab).Bid << "	(*ab).Iid:" << (*ab).Iid << "	(*ab).Sid:" << (*ab).Sid;
		DAQ_LOGGER_ERROR << __FUNCTION__ << " StartGrabImage error";
		DAQ_LOGGER_DEBUG << "	imgSessionAbort:" << imgSessionAbort((*ab).Sid, NULL);
		imgClose((*ab).Sid, TRUE);
		imgClose((*ab).Iid, TRUE);
		DisplayIMAQError(error);
	}
	return 0;
}

void *StartGrabImage(void *acqblk)
{
	if (acqblk == NULL)
	{
		throw std::invalid_argument("StartGrabImage error  acqblk == null");
		return 0;
	}
	Int32 error;
	struct AcqBlock *ab = (struct AcqBlock *)acqblk;
	CALL_BACK_PTR callback = NULL;
	/*struct AcqBlock *ab = (struct AcqBlock *)acqblk;
	CALL_BACK_PTR callback = NULL;

	//Set session attributes
	errChk(imgSetAttribute2 ((*ab).Sid, IMG_ATTR_ACQWINDOW_WIDTH, (*ab).NbPixel));
	errChk(imgSetAttribute2 ((*ab).Sid, IMG_ATTR_ACQWINDOW_HEIGHT, (*ab).NbLine));

	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 1";
	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	// Set trigger
	errChk(imgSessionTriggerConfigure2((*ab).Sid, IMG_SIGNAL_EXTERNAL, IMG_EXT_TRIG0, IMG_TRIG_POLAR_ACTIVEH, IMG_FRAMETIME_2SECONDS, IMG_TRIG_ACTION_BUFFER));
	//errChk(imgSessionLineTrigSource2((*ab).Sid, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));

	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 2";
	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	// Configure the session to use this buffer list
	errChk(imgSessionConfigure((*ab).Sid, (*ab).Bid));

	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 3";*/

	//IMAQ start
	errChk(imgSessionAcquire((*ab).Sid, TRUE, callback));
	//printf("in StartGrabImage 1.\n");
	DAQ_LOGGER_DEBUG << __FUNCTION__ << (*ab).Sid << "	" << (*ab).Bid;
	DAQ_LOGGER_DEBUG << __FUNCTION__ << " StartGrabImage 4";

	return (void *)(*ab).Sid;

Error:
	if (error < 0)
	{
		DAQ_LOGGER_ERROR << "no of errors: " << error;
		//printf("in StartGrabImage error.\n");
		DAQ_LOGGER_ERROR << __FUNCTION__ << "(*ab)->Bid:" << (*ab).Bid << "	(*ab).Iid:" << (*ab).Iid << "	(*ab).Sid:" << (*ab).Sid;
		DAQ_LOGGER_ERROR << __FUNCTION__ << " StartGrabImage error";
		DAQ_LOGGER_DEBUG << "	imgSessionAbort:" << imgSessionAbort((*ab).Sid, NULL);
		imgClose((*ab).Sid, TRUE);
		imgClose((*ab).Iid, TRUE);
		DisplayIMAQError(error);
	}
	return 0;

} // end StartGrabImage

bool StopGrabImage(void *acqblk)
{
	if (acqblk == NULL)
	{
		throw std::invalid_argument("StartGrabImage error  acqblk == null");
		return false;
	}
	Int32 error;
	struct AcqBlock *ab = (struct AcqBlock *)acqblk;
	// stop the acquisition
	imgSessionAbort((*ab).Sid, NULL);
	//printf("in StopGrabImage 0\n");
	errChk(imgSessionStopAcquisition((*ab).Sid));
	//printf("in StopGrabImage end\n");

	//add by Tao 01/06/2017
	/*if((*ab).MemQue)
	{
		free((*ab).MemQue);
		(*ab).MemQue = NULL;
	}*/

	return true;

Error:
	if (error < 0)
	{
		//printf("in StopGrabImage error\n");
		DAQ_LOGGER_ERROR << __FUNCTION__ << " StopGrabImage error";
		imgClose((*ab).Sid, TRUE);
		imgClose((*ab).Iid, TRUE);
		DisplayIMAQError(error);
	}
	return false;

} // end StopGrabImage


uInt32 QueImage(void *acqblk, uInt32 *ListNbLine, long iteration)
{
	if (acqblk == NULL)
	{
		throw std::invalid_argument("QueImage error  acqblk == null");
		return false;
	}
	Int32 error;
	struct AcqBlock *ab = (struct AcqBlock *)acqblk;
	uInt32 buf_num;
	int bufferNumber;
	//uInt16 *BufAddr;
	//void *BufAddr = NULL;
	errChk(imgGetAttribute((*ab).Sid, IMG_ATTR_LAST_VALID_FRAME, &bufferNumber));
	//bufferNumber %= NUM_RING_BUFFERS;
	// calcuate size of each buffer
	uInt32 bufSizeTot = 0;
	std::cout << "buffer Number:	" << bufferNumber << std::endl;
	for (int frameNumber = preframe + 1; frameNumber <= bufferNumber; frameNumber++)
	{
		std::cout << ListNbLine[0] << "\t" << (*ab).NbPixel << std::endl;
		//bufSizeTot += ListNbLine[frameNumber]*(*ab).NbPixel;
		bufSizeTot += ListNbLine[0] * (*ab).NbPixel;
	}
	std::cout << "buf size total:	" << bufSizeTot << std::endl;

	// copy buffers into memory queue
	uInt32 totLine = 0;
	//for (int frameCounter = 0; frameCounter <=  bufferNumber; frameCounter++)
	//unsigned int start_point = 800 *(*ab).NbPixel * 1;
	
	//std::cout << "	start point:" << start_point << std::endl;
	std::cout << "	preframe:" << preframe << "	bufferNumber:" << bufferNumber << std::endl;
	
	for (int frameCounter = preframe + 1; frameCounter <= bufferNumber; frameCounter++)
	{
		std::cout << "	frameCounter:" << frameCounter << std::endl;
		errChk(imgSessionExamineBuffer2((*ab).Sid, frameCounter, &buf_num, &ImaqBuffer));
		//errChk(imgSessionExamineBuffer2((*ab).Sid, IMG_ATTR_LAST_VALID_FRAME, &buf_num, &ImaqBuffer));
		if (!ImaqBuffer) { //Check if Basler Camera is on and properly connected
			printf("ERROR: e2v Camera is either off, or miscommunication with framegrabber.\n Exiting Program...\n");
			Sleep(2000);
			exit(1);
		}
		//memcpy((*ab).MemQue + iteration*bufSizeTot + totLine*(*ab).NbPixel, (uInt16*)ImaqBuffer, (*ab).NbPixel*ListNbLine[frameCounter] * sizeof(uInt16));
		memcpy((*ab).MemQue + iteration*bufSizeTot + totLine*(*ab).NbPixel, (uInt16*)ImaqBuffer, (*ab).NbPixel*ListNbLine[0] * sizeof(uInt16));

		errChk(imgSessionReleaseBuffer((*ab).Sid));
		//totLine += ListNbLine[frameCounter];
		totLine += ListNbLine[0];
	}





	preframe = bufferNumber;
	return bufSizeTot;

Error:
	if (error < 0)
	{
		//printf("in QueImage error");
		DAQ_LOGGER_ERROR << __FUNCTION__ << " QueImage error";
		//delete BufAddr; BufAddr=NULL;
		imgSessionAbort((*ab).Sid, NULL);
		imgClose((*ab).Sid, TRUE);
		imgClose((*ab).Iid, TRUE);
		DisplayIMAQError(error);
	}
	return -1;

} //end QueImage
