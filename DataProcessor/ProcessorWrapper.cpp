#include "ProcessorWrapper.h"
#include "Output.cuh"
#include <string>
using namespace std;
// using namespace cv;
ProcessorWrapper::ProcessorWrapper()
{
	m_pPrcssr = new Prcssr();
	//returnValue = 0;
}


ProcessorWrapper::~ProcessorWrapper()
{
	if (m_pPrcssr != NULL)
	{
		delete m_pPrcssr;
		m_pPrcssr = NULL;
	}
}

void ProcessorWrapper::InitPara(Parameters* para)
{
	m_pPrcssr->init(*para);
	returnValue = 0;
}


int ProcessorWrapper::param()
{
	try { m_pPrcssr->runParam(); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::data()
{
	try { m_pPrcssr->runData(); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::interp()
{
	try { m_pPrcssr->runInterp(); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::disp()
{
	try { m_pPrcssr->runDisp(); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::disp(int dispModeGS, float &a2, float &a3)
{
	try { m_pPrcssr->runDisp(dispModeGS, a2, a3); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::disp(int dispModeGS, float &a2, float &a3, uint16_t *mem_init_data_ptr)
{
	try { m_pPrcssr->runDisp(dispModeGS, a2, a3, mem_init_data_ptr); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}


int ProcessorWrapper::bg()
{
	try { m_pPrcssr->runBg(); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::bg(uint16_t *mem_bg_ptr)
{
	try { m_pPrcssr->runBg(mem_bg_ptr); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::output()
{
	try { m_pPrcssr->runOutput(); }
	catch (std::exception &ex)
	{
		//DP_LOGGER_ERROR << __FUNCTION__ << " output Error";
		std::cout << __FUNCTION__ << " ProcessorWrapper::output  Error";
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}


int ProcessorWrapper::output(int framesIndex, int framesStep, std::string str, std::string datatype)
{
	string cppStr = sysStrToStdStr(str);
	try { 
		m_pPrcssr->SetFramesIndex(framesIndex, framesStep);
		m_pPrcssr->runOutput(cppStr, datatype);
	}
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}
int ProcessorWrapper::output(std::string str, std::string datatype)
{
	string cppStr = sysStrToStdStr(str);
	try { m_pPrcssr->runOutput(cppStr, datatype); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

int ProcessorWrapper::output(uint16_t *mem_data_ptr, std::string datatype)
{
	try { m_pPrcssr->runOutput(mem_data_ptr, datatype); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

// Errors if this conversion is done directly. Some sort of bug in vs2010, workaround with method.
// Not a bug anymore? Not sure, can't find the stack overflow post. I'm leaving it wrapped in the function.

string ProcessorWrapper::sysStrToStdStr(std::string str)
{
	//string cppString = msclr::interop::marshal_as<std::string>(str);
	string cppString = str;
	return cppString;
}

// When batching directories, we need to recalculate the background for each folder. To do this, the background
//  class needs to be freed and recreated. This function handles that, passing in the path to the new background file.
int ProcessorWrapper::freeBg(std::string str)
{
	string cppStr = sysStrToStdStr(str);
	try { m_pPrcssr->freeBg(cppStr); }
	catch (std::exception &ex)
	{
		runErrorCheck(ex, returnValue);
	}
	return returnValue;
}

void ProcessorWrapper::destroy()
{
	returnValue = 0;
	if (m_pPrcssr != NULL)
	{
		delete m_pPrcssr;
		m_pPrcssr = NULL;
	}
}

// Turn the error string into an error code which the GUI understands.
void ProcessorWrapper::runErrorCheck(std::exception e, int &rv)
{
	std::cout << "Debug: " << __FUNCTION__ << " " << rv << std::endl;
	if (e.what() == std::string("Calibration File Error"))
	{
		rv = 1;
		//DP_LOGGER_ERROR << __FUNCTION__ << " Calibration File Error";
		std::cout << __FUNCTION__ << " Calibration File Error";
	}
	else if (e.what() == std::string("File Open Error"))
	{
		rv = 2;
		//DP_LOGGER_ERROR << __FUNCTION__ << " File Open Error";
		std::cout << __FUNCTION__ << " File Open Error";
	}
	else if (e.what() == std::string("; File Error"))
	{
		rv = 3;
		//DP_LOGGER_ERROR << __FUNCTION__ << " File Error";
		std::cout << __FUNCTION__ << " ile Error";
	}
	else if (e.what() == std::string("Gridsearch Error"))
	{
		rv = 4;
		//DP_LOGGER_ERROR << __FUNCTION__ << " Gridsearch Error";
		std::cout << __FUNCTION__ << " Gridsearch Error";
	}
	else if (e.what() == std::string("CUDA Error"))
	{
		rv = 5;
		//DP_LOGGER_ERROR << __FUNCTION__ << " CUDA Error";
		std::cout << __FUNCTION__ << " CUDA Error";
	}
	else if (e.what() == std::string("CUFFT Error"))
	{
		rv = 6;
		//DP_LOGGER_ERROR << __FUNCTION__ << " CUFFT Error";
		std::cout << __FUNCTION__ << " CUFFT Error";
	}
	else if (e.what() == std::string("ROI Error"))
	{
		rv = 9;
		//DP_LOGGER_ERROR << __FUNCTION__ << " ROI Error";
		std::cout << __FUNCTION__ << " ROI Error";
	}
	else
	{
		rv = 7;
		//DP_LOGGER_ERROR << __FUNCTION__ << " Unknown Error";
		std::cout << __FUNCTION__ << " Unknown Error";
	}
}

// getters and setters.
void ProcessorWrapper::setBatchFrames(int batchFrames){ this->m_pPrcssr->batchFrames = batchFrames; }
void ProcessorWrapper::setBatchAscans(int batchAscans){ this->m_pPrcssr->batchAscans = batchAscans; }
void ProcessorWrapper::setPrevFreq(int prevFreq){ this->m_pPrcssr->prevFreq = prevFreq; }
void ProcessorWrapper::setReslice(bool reslice){ this->m_pPrcssr->reslice = reslice; }

void ProcessorWrapper::setNumAscansPerBscan(int numAscansPerBscan){ this->m_pPrcssr->numAscansPerBscan = numAscansPerBscan; }
void ProcessorWrapper::setNumBScans(int numBScans){ this->m_pPrcssr->numBScans = numBScans; }

void ProcessorWrapper::setavgBscan(int avgBscan){ this->m_pPrcssr->avgBscan = avgBscan; }

void ProcessorWrapper::setNumCameraPixels(int numCameraPixels){ this->m_pPrcssr->numCameraPixels = numCameraPixels; }
void ProcessorWrapper::setNumBgFrame(int numBgFrame){ this->m_pPrcssr->numBgFrame = numBgFrame; }
void ProcessorWrapper::setStartPixel(int startPixel){ this->m_pPrcssr->startPixel = startPixel; }
void ProcessorWrapper::setEndPixel(int endPixel){ this->m_pPrcssr->endPixel = endPixel; }

//revise by Tao 11/17/2016
void ProcessorWrapper::setContrastA(int contrastA){ this->m_pPrcssr->contrastA = contrastA; }
void ProcessorWrapper::setContrastB(int contrastB){ this->m_pPrcssr->contrastB = contrastB; }
void ProcessorWrapper::setAlpha(float alpha){ this->m_pPrcssr->alpha = alpha; }

// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
void ProcessorWrapper::setCameraStartPixel(int cameraStartPixel){ this->m_pPrcssr->camStartPixel = cameraStartPixel; }
void ProcessorWrapper::setCameraEndPixel(int cameraEndPixel){ this->m_pPrcssr->camEndPixel = cameraEndPixel; }
void ProcessorWrapper::setNumUsedPixels(int numUsedPixels){ this->m_pPrcssr->numUsedPixels = numUsedPixels; }

void ProcessorWrapper::setGrayLevel(int grayLevel){ this->m_pPrcssr->grayLevel = grayLevel; }
void ProcessorWrapper::setInterpLinear(bool interpLinear){ this->m_pPrcssr->interpLinear = interpLinear; }

void ProcessorWrapper::setDispModeGS(bool dispModeGS){ this->m_pPrcssr->dispModeGS = dispModeGS; }
void ProcessorWrapper::setDispFrame(int dispFrame){ this->m_pPrcssr->dispFrame = dispFrame; }
void ProcessorWrapper::setDispTests(int dispTests){ this->m_pPrcssr->dispTests = dispTests; }
void ProcessorWrapper::setDispA2(float dispA2){ this->m_pPrcssr->dispA2 = dispA2; }
void ProcessorWrapper::setDispA3(float dispA3){ this->m_pPrcssr->dispA3 = dispA3; }

void ProcessorWrapper::setFnamePhase(std::string fnamePhase){ this->m_pPrcssr->fnamePhase = fnamePhase; }
void ProcessorWrapper::setFnameBg(std::string fnameBg){ this->m_pPrcssr->fnameBg = fnameBg; }
void ProcessorWrapper::setFnameData(std::string fnameData){ this->m_pPrcssr->fnameData = fnameData; }
void ProcessorWrapper::setCuttingNum(int h_cutting_num,int t_cutting_num) 
{ 
	this->m_pPrcssr->h_cutting_num = h_cutting_num;
	this->m_pPrcssr->t_cutting_num = t_cutting_num;
}
void ProcessorWrapper::setMemData(uint16_t *mem_data_ptr)
{
	this->m_pPrcssr->setMemData(mem_data_ptr);
}

void ProcessorWrapper::setMemBg(uint16_t *mem_bg_ptr)
{
	this->m_pPrcssr->setMemBg(mem_bg_ptr);
}

void ProcessorWrapper::setGrayDynamic(int gray)
{
	this->m_pPrcssr->setGrayDynamic(gray);
}

void ProcessorWrapper::setDataPath(std::string fnameData)
{
	this->m_pPrcssr->setDataPath(fnameData);
}
void ProcessorWrapper::setFlatFlag(bool flat)
{
	this->m_pPrcssr->setFlatFlag(flat);
}



void ProcessorWrapper::setBgNoise(float bg_noise) { this->m_pPrcssr->bg_noise = bg_noise; }
void ProcessorWrapper::setBgMaskCorrect(float bg_mask_correct) { this->m_pPrcssr->bg_mask_correct = bg_mask_correct; }
int ProcessorWrapper::getBatchFrames(){ return this->m_pPrcssr->batchFrames; }
int ProcessorWrapper::getBatchAscans(){ return this->m_pPrcssr->batchAscans; }
int ProcessorWrapper::getPrevFreq(){ return this->m_pPrcssr->prevFreq; }
bool ProcessorWrapper::getReslice(){ return this->m_pPrcssr->reslice; }

int ProcessorWrapper::getNumAscansPerBscan(){ return this->m_pPrcssr->numAscansPerBscan; }
int ProcessorWrapper::getNumBScans(){ return this->m_pPrcssr->numBScans; }
int ProcessorWrapper::getNumCameraPixels(){ return this->m_pPrcssr->numCameraPixels; }
int ProcessorWrapper::getNumBgFrame(){ return this->m_pPrcssr->numBgFrame; }
int ProcessorWrapper::getStartPixel(){ return this->m_pPrcssr->startPixel; }
int ProcessorWrapper::getEndPixel(){ return this->m_pPrcssr->endPixel; }
float ProcessorWrapper::getAlpha(){ return this->m_pPrcssr->alpha; }
int ProcessorWrapper::getGrayLevel(){ return this->m_pPrcssr->grayLevel; }
bool ProcessorWrapper::getInterpLinear(){ return this->m_pPrcssr->interpLinear; }

bool ProcessorWrapper::getDispModeGS(){ return this->m_pPrcssr->dispModeGS; }
int ProcessorWrapper::getDispFrame(){ return this->m_pPrcssr->dispFrame; }
int ProcessorWrapper::getDispTests(){ return this->m_pPrcssr->dispTests; }
float ProcessorWrapper::getDispA2(){ return this->m_pPrcssr->dispA2; }
float ProcessorWrapper::getDispA3(){ return this->m_pPrcssr->dispA3; }

std::string ProcessorWrapper::getFnamePhase(){ return this->m_pPrcssr->fnamePhase; }
std::string ProcessorWrapper::getFnameBg(){ return this->m_pPrcssr->fnameBg; }
std::string ProcessorWrapper::getFnameData(){ return this->m_pPrcssr->fnameData; }

void ProcessorWrapper::setCropPercent(float crop_percent) { this->m_pPrcssr->crop_percent = crop_percent; }
void ProcessorWrapper::setMedianFilterSize(int median_filter_size) { this->m_pPrcssr->median_filter_size = median_filter_size; }

void ProcessorWrapper::setBScansRepeat(int numBScansRepeat) {
	this->m_pPrcssr->numBScansRepeat = numBScansRepeat;
}
