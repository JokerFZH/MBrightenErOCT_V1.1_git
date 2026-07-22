#pragma once
#include "prcssr.h"
#include "output.cuh"

using namespace std;
pDataCallBack Prcssr::funcDataCallBack = NULL;

Prcssr::Prcssr(int batchFrames, int batchAscans,
	int prevFreq, bool reslice,
	int numAscansPerBscan, int numBScans, int avgBscan,
	int numCameraPixels, int numUsedPixels, int camStartPixel, int camEndPixel, int numBgFrame,
	int startPixel, int endPixel,
	float alpha, float grayLevel,
	int contrastA, int contrastB,
	bool interpLinear, bool dispModeGS,
	int dispFrame, int dispTests,
	float dispA2, float dispA3,
	string fnamePhase, string fnameData,
	float crop_percent, int median_filter_size,
	float bg_noise, float bg_mask_correct,int framesIndex, int framesStep,
	int h_cutting_num, int t_cutting_num,int numBScansRepeat,bool flat
):
	Parameters(batchFrames, batchAscans,
		prevFreq, reslice,
		numAscansPerBscan, numBScans, avgBscan,
		numCameraPixels, numUsedPixels, camStartPixel, camEndPixel, numBgFrame,
		startPixel, endPixel,
		alpha, grayLevel,
		contrastA, contrastB,
		interpLinear, dispModeGS,
		dispFrame, dispTests,
		dispA2, dispA3,
		fnamePhase, fnameData,
		crop_percent, median_filter_size,
		bg_noise, bg_mask_correct, framesIndex, framesStep, h_cutting_num, t_cutting_num, numBScansRepeat,flat
	)
{
	p = NULL;
	data = NULL;
	interp = NULL;
	disp = NULL;
	bg = NULL;
	out = NULL;
}
Prcssr::~Prcssr()
{
	if (bg) { delete bg; bg = NULL; }
	if (disp) { delete disp; disp = NULL; }
	if (interp) { delete interp; interp = NULL; }
	if (data) { delete data; data = NULL; }
	if (p) { delete p; p = NULL; }
}

void Prcssr::runParam()
{
	//cudaDeviceReset();

	if (p != NULL) { delete p; p = NULL; }
	p = new Parameters(batchFrames, batchAscans,
		prevFreq, reslice,
		numAscansPerBscan, numBScans, avgBscan,
		numCameraPixels, numUsedPixels, camStartPixel, camEndPixel, numBgFrame,
		startPixel, endPixel,
		alpha, grayLevel,
		contrastA, contrastB,
		interpLinear, dispModeGS,
		dispFrame, dispTests,
		dispA2, dispA3,
		fnamePhase, fnameData,
		crop_percent, median_filter_size,
		bg_noise, bg_mask_correct, framesIndex, framesStep, h_cutting_num, t_cutting_num,numBScansRepeat,flat
		);
	//std::cout << "crop_percent:	" << crop_percent << std::endl;
	//std::cout << "median_filter_size:	" << median_filter_size << std::endl; 
}

void Prcssr::runData()
{
	if (data != NULL) delete data;
	data = new Data(*p);
}

void Prcssr::runInterp()
{
	if (interp != NULL) delete interp;
	interp = new Interpolation(*p, *data);
	interp->init();
}

void Prcssr::runDisp()
{
	if (disp != NULL) delete disp;
	disp = new Dispersion(*p, *data, *interp);
	disp->process();
}

void Prcssr::runDisp(int dispModeGS, float &a2, float &a3)
{
	if (disp != NULL) delete disp;
	disp = new Dispersion(*p, *data, *interp);
	disp->process(dispModeGS, a2, a3);
}

void Prcssr::runDisp(int dispModeGS, float &a2, float &a3, uint16_t *mem_init_data_ptr)
{
	p->mem_data_ptr = mem_init_data_ptr;
	if (disp != NULL) delete disp;
	disp = new Dispersion(*p, *data, *interp);
	disp->process(dispModeGS, a2, a3);
	
}

void Prcssr::runBg()
{
	if (bg != NULL) { delete bg; }
	bg = new Background(*p, *data, *interp, *disp);
	bg->process();
}

void Prcssr::runBg(uint16_t *mem_bg_ptr)
{
	p->mem_bg_ptr = mem_bg_ptr;
	if (bg != NULL) { delete bg; }
	bg = new Background(*p, *data, *interp, *disp);
	bg->process();
	
}

void Prcssr::runOutput()
{
	out = new Output(*p, *data, *interp, *disp, *bg);
	//out->process();
	if (out) { delete out; out = NULL; }
}

void Prcssr::runOutput(string str)
{
	p->fnameData = str;
	out = new Output(*p, *data, *interp, *disp, *bg);
	//out->process();
	if (out) { delete out; out = NULL; }
}
void Prcssr::SetFramesIndex(int framesIndex, int framesStep)
{
	p->framesIndex = framesIndex;
	p->framesStep = framesStep;
}
void Prcssr::runOutput(string str, std::string datatype)
{
	p->fnameData = str;
	if (out) { delete out; out = NULL; }
	if (p == NULL || data == NULL)
	{
		int ddd = 90;
	}
	out = new Output(*p, *data, *interp, *disp, *bg);
	out->setDataCallBack(funcDataCallBack);
	out->process(datatype);
}

void Prcssr::runOutput(uint16_t *mem_data_ptr, std::string datatype)
{
	try
	{
		p->mem_data_ptr = mem_data_ptr;
		if (out) { delete out; out = NULL; }
		out = new Output(*p, *data, *interp, *disp, *bg);
		out->setDataCallBack(funcDataCallBack);
		out->process(datatype);

		//if (out) { delete out; out = NULL; }
	}
	catch(cv::Exception &ex)
	{
		int u = 90;
		std::cout << "Output::process!  " << ex.msg << std::endl;

	}
}

void Prcssr::setMemData(uint16_t *mem_data_ptr)
{
	this->p->mem_data_ptr = mem_data_ptr;
}

void Prcssr::setMemBg(uint16_t *mem_bg_ptr)
{
	this->p->mem_bg_ptr = mem_bg_ptr;
}

void Prcssr::setGrayDynamic(int gray)
{
	this->p->grayLevel = gray;
}

void Prcssr::setDataPath(std::string fnamePath)
{
	this->p->fnameData = fnamePath;
}

void Prcssr::setFlatFlag(bool flat)
{
	this->p->flat = flat;
}

void Prcssr::freeBg(string str)
{
	if (bg) { delete bg; bg = NULL; }
	p->fnameBg = str;
}
void Prcssr::setDataCallBack(pDataCallBack  func) 
{
	funcDataCallBack = func;
}