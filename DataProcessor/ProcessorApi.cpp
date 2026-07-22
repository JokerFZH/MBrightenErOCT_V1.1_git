#define _CRT_SECURE_NO_WARNINGS
#include "ProcessorApi.h"
#include "ProcessorWrapper.h"
#include <fstream>
#include <iostream>
#include <time.h>
#include "output.cuh"
#include "ProcessOCTA.h"
#include "../ImageProcess/SlidingWindowAverager.h"
#include "../ImageProcess/OCTImageCorrection.h"
#include "../ImageProcess/Denoised.h"
#include "../Common/Pubh/OCTProcessParams.h"
//#include "SSADA.cuh"
#include "OCTA_Processer.cuh"
#include "../ImageProcess/Registrator.h"
//#include "../libs/Matlab/matlab_omag_dll.h"
#define __CUDA_INTERNAL_COMPILATION__
//#include "math_functions.h"
#include <omp.h>
#include <filesystem>

#include <fstream>
#include <iostream>
#include <log4cplus/logger.h>
#include <log4cplus/loggingmacros.h>
#include <log4cplus/configurator.h>
#include <log4cplus/consoleappender.h>
#include <log4cplus/layout.h>
//#include <log4cplus/helpers/sleep.h>
#include <log4cplus/helpers/loglog.h>
#include <iostream>
#include <vector>
#include <string>
#include <filesystem> 

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// OpenCV Headers
#include <opencv2/opencv.hpp>

using namespace log4cplus;
using namespace log4cplus::helpers;

static Logger _logger = Logger::getInstance(LOG4CPLUS_TEXT("log"));

bool ProcessorApi::m_isOCTImgCorrection;
int  ProcessorApi::m_DataType = 0;
int ProcessorApi::m_octa_do_auto_range = 1;

using namespace cv;
using namespace std;

bool  ProcessorApi::isGpuMemBusy(float &current_radio, float radio ) {
	size_t gpu_total_size = 16000000;
	size_t gpu_free_size = 0;
	
	cudaError_t cuda_status = cudaMemGetInfo(&gpu_free_size, &gpu_total_size);
	float x = static_cast<float>(gpu_free_size) / gpu_total_size;
	current_radio=x;
	if(x<radio){
		return true;
	}
	else{
		return false;
	}
}

void ProcessorApi::waitGpuFree(int max_times){
	int wait_time=0;
	float c=1;
	size_t gpu_total_size = 0;
	size_t gpu_free_size = 0;
	cudaMemGetInfo(&gpu_free_size, &gpu_total_size);
	int x = 0;
	while (gpu_free_size < 1610612736 && x < 10) //1.5G
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(50 + rand() % 100));
		cudaMemGetInfo(&gpu_free_size, &gpu_total_size);
		++x;
	}
}
ProcessorApi::ProcessorApi()
{
	m_octPrcssr = new ProcessorWrapper();
	m_ProcessOCTA = new ProcessOCTA();
	m_OCTProcessParamsCfg = OCTProcessParams::GetInstance();
	m_OCTProcessParamsCfg->LoadDBInfo();
}


ProcessorApi::~ProcessorApi()
{
	if (m_octPrcssr != NULL)
	{
		m_octPrcssr->destroy();

		delete m_octPrcssr;
		m_octPrcssr = NULL;
	}
	if (m_ProcessOCTA) {
		delete m_ProcessOCTA;
		m_ProcessOCTA = NULL;
	}
}

void ProcessorApi::resetDispersion(bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3)
{
	m_octPrcssr->setDispModeGS(dispModeGS);
	m_octPrcssr->setDispFrame(dispFrame);
	m_octPrcssr->setDispTests(dispTests);
	m_octPrcssr->setDispA2(dispA2);
	m_octPrcssr->setDispA3(dispA3);
	setPrames();
}


void ProcessorApi::setParameters(Parameters* para)
{
	m_octPrcssr->InitPara(para);
	setPrames();
}

void ProcessorApi::setPrames()
{
	//m_octPrcssr->initDLL();
	int result = m_octPrcssr->param();
	if (result != 0) { 
		throw invalid_argument("param error");
	}

	//result = octPrcssr->data();
	//if (result != 0) { throw invalid_argument("octPrcssr->data error"); }
	//result = octPrcssr->interp();
	//if (result != 0) { throw invalid_argument("interp error"); }
}

bool ProcessorApi::processBg()
{
	time_t now = time(0);
	tm *ltm = localtime(&now);
	//cout<<1+ltm->tm_hour<<":"<<1+ltm->tm_min<<":"<<1 + ltm->tm_sec<<"\t";
	//cout<<"processbg 0"<<endl;

	int result = 0;
	try
	{
		//octPrcssr->initDLL();
		//result = octPrcssr->param();
		//if (result != 0) { throw invalid_argument("param error"); }

		//result = octPrcssr->data();
		//if (result != 0) { throw invalid_argument("data error"); }

		//result = octPrcssr->interp();
		//if (result != 0) { throw invalid_argument("interp error"); }

		result = m_octPrcssr->disp();
		if (result != 0) { throw invalid_argument("disp error"); }



		result = m_octPrcssr->bg();
		if (result != 0) { throw invalid_argument("bg error"); }



		//result = octPrcssr->output();

		now = time(0);
		ltm = localtime(&now);
		//cout<<1+ltm->tm_hour<<":"<<1+ltm->tm_min<<":"<<1 + ltm->tm_sec<<"\t";
		//cout<<"processbg 6"<<endl;

		if (result != 0) { throw invalid_argument("processBg output error"); }

		//DP_LOGGER_INFO << __FUNCTION__ << "\t\tprocessBg done.";
		return true;

	}
	catch (std::exception &e)
	{
		std::cout << "Error: " << __FUNCTION__ << " " << result << std::endl;
		//DP_LOGGER_ERROR << __FUNCTION__ << "\t\tprocessBg error:";
		m_octPrcssr->destroy();
		delete m_octPrcssr; m_octPrcssr = NULL;	// Not sure if this does anything
		return false;
	}

}

bool ProcessorApi::processBg(int dispModeGS, float &a2, float &a3)
{
	int result = 0;

	//octPrcssr->initDLL();
	//result = octPrcssr->param();
	//std::cout<<"Debug: "<<__FUNCTION__<<" param: "<<result<<std::endl;
	if (result != 0) { throw invalid_argument("param error"); }

	//cout<<"before data"<<endl;
	//result = octPrcssr->data();
	//if (result != 0) { throw invalid_argument("octPrcssr->data error"); }
	//result = octPrcssr->interp();
	//if (result != 0) { throw invalid_argument("interp error"); }
	result = m_octPrcssr->disp(dispModeGS, a2, a3);
	if (result != 0) { throw invalid_argument("disp error"); }


	result = m_octPrcssr->bg();
	if (result != 0) { throw invalid_argument("bg error"); }


	//result = octPrcssr->output();
	//if (result != 0) { throw invalid_argument("output error"); }

	//DP_LOGGER_INFO << __FUNCTION__ << "\t\tprocessBg done.";
	//std::cout << __FUNCTION__ << "\t\tprocessBg done." << std::endl;

	//octPrcssr->destroy();
	//delete octPrcssr; octPrcssr = NULL;	// Not sure if this does anything
	return true;
}

bool ProcessorApi::processBg(int dispModeGS, float &a2, float &a3, uint16_t *mem_bg_ptr, uint16_t *mem_data_ptr)
{
	int result = 0;

	//octPrcssr->initDLL();
	//result = octPrcssr->param();
	//std::cout<<"Debug: "<<__FUNCTION__<<" param: "<<result<<std::endl;
	if (result != 0) { throw invalid_argument("param error"); }

	////cout<<"before data"<<endl;
	//result = octPrcssr->data();
	//if (result != 0) { throw invalid_argument("octPrcssr->data error"); }
	//result = octPrcssr->interp();
	//if (result != 0) { throw invalid_argument("interp error"); }

	this->setMemData(mem_data_ptr);
	this->setMemBg(mem_bg_ptr);
	//result = octPrcssr->disp(dispModeGS, a2, a3, mem_data_ptr);
	result = m_octPrcssr->disp(dispModeGS, a2, a3);
	if (result != 0) { throw invalid_argument("disp error"); }
	result = m_octPrcssr->bg();
	//result - octPrcssr->bg(mem_bg_ptr);
	//std::cout << "result:" << result << std::endl;
	if (result != 0) { throw invalid_argument("bg error"); }
	//result = octPrcssr->output();
	//if (result != 0) { throw invalid_argument("output error"); }

	//DP_LOGGER_INFO << __FUNCTION__ << "\t\tprocessBg done.";
	//std::cout << __FUNCTION__ << "\t\tprocessBg done." << std::endl;

	//octPrcssr->destroy();
	//delete octPrcssr; octPrcssr = NULL;	// Not sure if this does anything
	return true;
}
bool ProcessorApi::processBg(int dispModeGS, float& a2, float& a3, uint16_t* mem_data_ptr, int isOneByOneFrames)
{
	/*std::vector<uint16_t> mem_bg;*/
	uint16_t* mem_bg_ptr = (uint16_t*)malloc(sizeof(uint16_t)* this->m_octPrcssr->getNumCameraPixels());
	
	this->setBg(mem_bg_ptr, mem_data_ptr, isOneByOneFrames);
	int result = 0;

	result = m_octPrcssr->param();
	if (result != 0)
	{
		free(mem_bg_ptr);
		return false;
		throw invalid_argument("param error");
	}

	result = m_octPrcssr->data();
	if (result != 0) {
		free(mem_bg_ptr);
		return false;
		throw invalid_argument("octPrcssr->data");
	}
	result = m_octPrcssr->interp();
	if (result != 0) {
		free(mem_bg_ptr);
		return false;
		throw invalid_argument("interp error");
	}

	this->setMemData(mem_data_ptr);

	this->setMemBg(mem_bg_ptr);

	result = m_octPrcssr->disp(dispModeGS, a2, a3);
	if (result != 0) {
		free(mem_bg_ptr);
		return false;
		throw invalid_argument("disp error");
	}

	result = m_octPrcssr->bg();
	if (result != 0) {
		free(mem_bg_ptr);
		return false;
		throw invalid_argument("bg error");
	}
	free(mem_bg_ptr);
	return true;
}

bool ProcessorApi::processBg(int dispModeGS, float &a2, float &a3, uint16_t* mem_bg_ptr, uint16_t *mem_data_ptr,int isOneByOneFrames, ProcessorWrapper* octPrcssr)
{
	/*std::vector<uint16_t> mem_bg;*/
	uint16_t *mem_bg_ptr_Tmp = (uint16_t*)malloc(sizeof(uint16_t)* this->m_octPrcssr->getNumCameraPixels() );

	if (mem_bg_ptr == NULL)   //使用原数据
	{
		this->setBg(mem_bg_ptr_Tmp, mem_data_ptr, isOneByOneFrames);
	}
	else
	{
		this->setBg(mem_bg_ptr_Tmp, mem_bg_ptr, isOneByOneFrames);
	}
	int result = 0;

	//cslong 初始化
	octPrcssr->InitPara(m_octPrcssr->m_pPrcssr);
	
	result = octPrcssr->param();
	if (result != 0) 
	{ 
		free(mem_bg_ptr_Tmp);
		LOG4CPLUS_ERROR(_logger, "octPrcssr->param");
		throw invalid_argument("octPrcssr->param");
		return false;
	}

	result = octPrcssr->data();
	if (result != 0) { 
		free(mem_bg_ptr_Tmp);
		LOG4CPLUS_ERROR(_logger, "octPrcssr->data");
		throw invalid_argument("octPrcssr->data"); 
		return false;
	}
	result = octPrcssr->interp();
	if (result != 0) { 
		free(mem_bg_ptr_Tmp);
		LOG4CPLUS_ERROR(_logger, "octPrcssr->interp");
		throw invalid_argument("interp error"); 
		return false;
	}

	//this->setMemData(mem_data_ptr);
	octPrcssr->setMemData(mem_data_ptr);

	//this->setMemBg(mem_bg_ptr);
	octPrcssr->setMemBg(mem_bg_ptr_Tmp);

	//result = octPrcssr->disp(dispModeGS, a2, a3, mem_data_ptr);
	result = octPrcssr->disp(dispModeGS, a2, a3);
	if (result != 0) { 
		free(mem_bg_ptr_Tmp);
		LOG4CPLUS_ERROR(_logger, "octPrcssr->disp");
		throw invalid_argument("disp error"); 
		return false;
	}
	
	result = octPrcssr->bg();
	//result - octPrcssr->bg(mem_bg_ptr);
	if (result != 0) { 
		free(mem_bg_ptr_Tmp);
		LOG4CPLUS_ERROR(_logger, "octPrcssr->bg");
		throw invalid_argument("bg error");
		return false;
	}
	free(mem_bg_ptr_Tmp);
	return true;
}

//@wp start 2018/5/4
bool ProcessorApi::setBg(uint16_t *mem_bg, uint16_t *mem_data_ptr, int isOneByOneFrames)
{
	//each bscan has its bg
	memset(&mem_bg[0], 0, this->m_octPrcssr->getNumCameraPixels() * sizeof(uint16_t));
	
	std::vector<uint64_t> avg(this->m_octPrcssr->getNumCameraPixels(), 0);

	int framesCnt = this->m_octPrcssr->getNumBScans();//   m_numBScans;

	int NumAscansPerBscan = this->m_octPrcssr->getNumAscansPerBscan();
	//如果是一帧一帧的处理m_numBScans 每次只处理一个
	if (isOneByOneFrames != 0)
	{
		framesCnt = isOneByOneFrames;
	}

	if ((Prcssr::m_dbgFlg & (1 << 3)) != 0)
	{
		framesCnt = 1;
		NumAscansPerBscan = NumAscansPerBscan > 3000 ? 3000 : NumAscansPerBscan;
	}

	//framesCnt = 1;
	//NumAscansPerBscan = NumAscansPerBscan > 200 ? 200 : NumAscansPerBscan;
	try
	{
		int max_ = 0; 
		for (__int64 k = 0; k < framesCnt; k++)
		{
			for (__int64 i = 0; i < NumAscansPerBscan; ++i)
			{
#pragma omp parallel  for
				for (__int64 j = 0; j < this->m_octPrcssr->getNumCameraPixels(); ++j)
				{
					int index = k * NumAscansPerBscan * this->m_octPrcssr->getNumCameraPixels() + i * this->m_octPrcssr->getNumCameraPixels() + j;
					if ((Prcssr::m_dbgFlg & (1 << 3)) == 0)
					{
						if (m_DataType == 1) {
							mem_data_ptr[index] = ((((short)mem_data_ptr[index]) + 32768) >> 1);
							//mem_data_ptr[index] = ((((short)mem_data_ptr[index]) + 32768/2));
						}
						else if (m_DataType == 2)
						{
							mem_data_ptr[index] = (mem_data_ptr[index] >> 1);
						}
						avg[j] += mem_data_ptr[index];
					}					
					else
					{
						if (m_DataType == 1) {
							avg[j] += ((((short)mem_data_ptr[index]) + 32768) >> 1);
						}
						else if (m_DataType == 2)
						{
							avg[j] += (mem_data_ptr[index] >> 1);
						}
					}
					//avg[j] += mem_data_ptr[k* NumAscansPerBscan *this->m_octPrcssr->getNumCameraPixels()
					//	+ i * this->m_octPrcssr->getNumCameraPixels() + j];
				}
			}
		}
	}
	catch (Exception ex)
	{
		int i = 30;
	}

#pragma omp parallel  for
	for (__int64 i = 0; i < this->m_octPrcssr->getNumCameraPixels(); ++i)
	{
		mem_bg[i] =  (float)avg[i]/ (1.0 * NumAscansPerBscan * framesCnt);
	}

	return true;
}


bool ProcessorApi::processOCTAPre(bool isOCTA,int AcqStepTotal , int AcqStepIndex)
{
	m_ProcessOCTA->get_AcqStepTotal(AcqStepTotal, AcqStepIndex);

	m_AcqStepTotal = AcqStepTotal;
	m_AcqStepNum = AcqStepIndex;
	unsigned long long  trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
	int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	int Num = m_octPrcssr->m_pPrcssr->numBScans;//

	if (isOCTA)   //OCTA 只保留其中一张图片
	{
		Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;
		m_octa_mask_img = new uint8_t[trim_width_h * Aline_w * Num];
		memset(m_octa_mask_img, 0, trim_width_h * Aline_w * Num);
	}
	else
	{
		m_octa_mask_img = NULL;
	}

	m_struct_img = new uint8_t[trim_width_h* Aline_w* Num];
	memset(m_struct_img, 0, trim_width_h * Aline_w * Num);

	if (m_struct_enface_img.size() != Aline_w * Num)
	{
		m_struct_enface_img.resize(Aline_w * Num);
	}
	//m_struct_enface_img = new uint8_t[Aline_w * Num];
	//gpuErrchk(cudaHostAlloc((void**)&m_struct_img, sizeof(uint8_t) * trim_width_h * Aline_w * Num, cudaHostAllocDefault));
	//gpuErrchk(cudaHostAlloc((void**)&m_octa_mask_img, sizeof(uint8_t) * trim_width_h * Aline_w * Num, cudaHostAllocDefault));
	return true; 

}



bool ProcessorApi::processEnfaceSMPre(int AcqStepTotal, int AcqStepIndex)
{
	m_ProcessOCTA->get_AcqStepTotal(AcqStepTotal, AcqStepIndex);

	m_AcqStepTotal = AcqStepTotal;
	m_AcqStepNum = AcqStepIndex;
	unsigned long long  trim_width_h = m_octPrcssr->m_pPrcssr->endPixel_EnfaceSM - m_octPrcssr->m_pPrcssr->startPixel_EnfaceSM + 1;
	int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan_EnfaceSM;
	int Num = m_octPrcssr->m_pPrcssr->numBScans_EnfaceSM / m_octPrcssr->m_pPrcssr->numBScansRepeat_EnfaceSM;

	m_struct_img = new uint8_t[trim_width_h * Aline_w * Num];
	//m_octa_mask_img = new uint8_t[trim_width_h * Aline_w * Num];
	memset(m_struct_img, 0, trim_width_h * Aline_w * Num);
	//memset(m_octa_mask_img, 0, trim_width_h * Aline_w * Num);

	if (m_struct_enface_img.size() != Aline_w * Num)
	{
		m_struct_enface_img.resize(Aline_w * Num);
	}
	//m_struct_enface_img = new uint8_t[Aline_w * Num];
	//gpuErrchk(cudaHostAlloc((void**)&m_struct_img, sizeof(uint8_t) * trim_width_h * Aline_w * Num, cudaHostAllocDefault));
	//gpuErrchk(cudaHostAlloc((void**)&m_octa_mask_img, sizeof(uint8_t) * trim_width_h * Aline_w * Num, cudaHostAllocDefault));
	return true;

}

bool ProcessorApi::processFrameDataOCTA(int frameIndex, int framesStep, std::string savePath, std::string datatype, int16_t* buffer)
{
	int retry=0;
	int retry_times=0;
	bool r=true;
	do{
		r=processFrameDataOCTA_inner(frameIndex, framesStep, savePath, datatype, buffer, retry);
		retry_times+=1;
	}
	while(retry==1 && retry_times <3);
	return r;
}

bool ProcessorApi::isScatterFlip(int frameIndex, int frameOffset)
{
	return ((frameIndex + frameOffset) / m_octPrcssr->m_pPrcssr->numBScansRepeat) % 2;

}

bool ProcessorApi::processFrameDataOCTA_inner(unsigned long long  frameIndex, int framesStep, std::string savePath, std::string datatype, int16_t* buffer,int& retry)
{

	uint8_t* struct_img_OCT = nullptr;
	bool isOCTA = false;
	float dispParam[4] = { m_octPrcssr->m_pPrcssr->dispA2,m_octPrcssr->m_pPrcssr->dispA3,0,0 };
	//waitGpuFree();
	retry=0;
	int numBScansRepeat = m_octPrcssr->m_pPrcssr->numBScansRepeat;;

	int batch_size = framesStep;
	int  NumBscan = framesStep / numBScansRepeat;;
	if (m_octPrcssr->m_pPrcssr->numBScansRepeat == 3 && (datatype.find("acquire_3D") != datatype.npos))   //3D  repeat==3
	{
		NumBscan = framesStep / numBScansRepeat; 
		isOCTA = true;
	}
	else
	{
		NumBscan = framesStep;//
	}
	//int Aline = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	//int trim_width = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;

	int contrast_A = 300;
	int contrast_B = -30;
	int gray_level = 32;
	bool do_y_flip = 1;
	bool do_x_flip = 0;
	bool do_img_reg = 0;
	int trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
	int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;


	OCTA_config octa_cfg;
	octa_cfg.Aline = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	octa_cfg.NumPixels = m_octPrcssr->m_pPrcssr->numUsedPixels;
	octa_cfg.repeatNumber = numBScansRepeat;
	octa_cfg.NumBscan = NumBscan;
	octa_cfg.img_start_pixel = m_octPrcssr->m_pPrcssr->startPixel;
	octa_cfg.img_end_pixel = m_octPrcssr->m_pPrcssr->endPixel;
	octa_cfg.batch_size = batch_size;
	octa_cfg.dispParam2 = m_octPrcssr->m_pPrcssr->dispA2;
	octa_cfg.dispParam3 = m_octPrcssr->m_pPrcssr->dispA3;
	octa_cfg.contrast_A = m_octPrcssr->m_pPrcssr->contrastA;
	octa_cfg.contrast_B = m_octPrcssr->m_pPrcssr->contrastB;
	octa_cfg.gray_level = m_octPrcssr->m_pPrcssr->grayLevel;
	octa_cfg.oct_auto_range = m_OCTProcessParamsCfg->oct_auto_range;// true;
	octa_cfg.oct_clip_mode = (CLIP_MODE)m_OCTProcessParamsCfg->oct_clip_mode;  //CLIP_MODE::CLIP_PRCTILE;
	octa_cfg.oct_clip_min_prctile = m_OCTProcessParamsCfg->oct_clip_min_prctile;// 10.5f;
	octa_cfg.oct_clip_max_prctile = m_OCTProcessParamsCfg->oct_clip_max_prctile;// 99.99f;
	octa_cfg.oct_clip_min_value = m_OCTProcessParamsCfg->oct_clip_min_value[m_OCTProcessParamsCfg->curMode]; //120.0f;
	octa_cfg.oct_clip_max_value = m_OCTProcessParamsCfg->oct_clip_max_value[m_OCTProcessParamsCfg->curMode];//190.0f;

	octa_cfg.x_flip = do_x_flip;
	octa_cfg.y_flip = do_y_flip;

	octa_cfg.NumEV = m_OCTProcessParamsCfg->NumEV;
	octa_cfg.do_img_reg = m_OCTProcessParamsCfg->do_img_reg; //false;
	octa_cfg.do_covariance_norm = m_OCTProcessParamsCfg->do_covariance_norm;// true;
	octa_cfg.cov_norm_coef = m_OCTProcessParamsCfg->cov_norm_coef;
	octa_cfg.mask_threshold = m_OCTProcessParamsCfg->mask_threshold;
	bool do_auto_range = true;
	if ((datatype.find("preview") != datatype.npos)) {
		do_auto_range = m_octa_do_auto_range != 0 ? true : false;
	}
	//octa_cfg.omag_oct_auto_range = do_auto_range;
	//octa_cfg.omag_octa_auto_range = do_auto_range;
	octa_cfg.omag_oct_auto_range = m_OCTProcessParamsCfg->omag_oct_auto_range;;
	octa_cfg.omag_octa_auto_range = m_OCTProcessParamsCfg->omag_octa_auto_range;
	octa_cfg.omag_oct_clip_mode = (CLIP_MODE)m_OCTProcessParamsCfg->omag_oct_clip_mode;//CLIP_MODE::CLIP_PRCTILE;
	octa_cfg.omag_octa_clip_mode = (CLIP_MODE)m_OCTProcessParamsCfg->omag_octa_clip_mode;//CLIP_MODE::CLIP_PRCTILE;
	octa_cfg.omag_oct_clip_min_prctile = m_OCTProcessParamsCfg->omag_oct_clip_min_prctile;//15.0f;
	octa_cfg.omag_oct_clip_max_prctile = m_OCTProcessParamsCfg->omag_oct_clip_max_prctile;//99.9f;
	octa_cfg.omag_octa_clip_min_prctile = m_OCTProcessParamsCfg->omag_octa_clip_min_prctile;//15.0f;
	octa_cfg.omag_octa_clip_max_prctile = m_OCTProcessParamsCfg->omag_octa_clip_max_prctile;//99.9f;
	octa_cfg.omag_oct_clip_min_value = m_OCTProcessParamsCfg->omag_oct_clip_min_value[m_OCTProcessParamsCfg->curMode];//120.0f;
	octa_cfg.omag_oct_clip_max_value = m_OCTProcessParamsCfg->omag_oct_clip_max_value[m_OCTProcessParamsCfg->curMode];//190.0f;
	octa_cfg.omag_octa_clip_min_value = m_OCTProcessParamsCfg->omag_octa_clip_min_value[m_OCTProcessParamsCfg->curMode];//120.0f;
	octa_cfg.omag_octa_clip_max_value = m_OCTProcessParamsCfg->omag_octa_clip_max_value[m_OCTProcessParamsCfg->curMode];//190.0f;
	OCTA_gpu main_process = OCTA_gpu(OCTA_STATUS::OMAG_PROCESS);
	try
	{

		if (isOCTA)
		{
			NumBscan = framesStep / numBScansRepeat;

			int Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;  //总的
			int StepNum = Num * (m_AcqStepNum - 1);
			if (m_AcqStepTotal != 1)
			{
				savePath += "/../";
			}

			octa_cfg.NumBscan = NumBscan;
			main_process.setConfig(octa_cfg);
			main_process.OCTA_OMAG_init_v2();

			for (int i = 0; i < NumBscan; ++i)
			{

				uint8_t* struct_img = m_struct_img + (frameIndex / numBScansRepeat + i) * trim_width_h * Aline_w;
				uint8_t* octa_mask_img = m_octa_mask_img + (frameIndex / numBScansRepeat + i) * trim_width_h * Aline_w;
				//main_process.SSADA_processer_v4(buffer+(i* m_octPrcssr->m_pPrcssr->numUsedPixels* Aline* numBScansRepeat), struct_img, octa_mask_img);
				main_process.OMAG_processer_v2(buffer + (i * m_octPrcssr->m_pPrcssr->numUsedPixels * Aline_w * numBScansRepeat), struct_img, octa_mask_img);
				if (datatype.find("preview_") != datatype.npos)
				{
					OCTA_config curConfig = main_process.getConfig();
					m_OCTProcessParamsCfg->SetClipValue(m_OCTProcessParamsCfg->curMode, curConfig.omag_oct_clip_min_value, curConfig.omag_oct_clip_max_value, true);
					m_OCTProcessParamsCfg->NotifyDataChanged();
				}
				if (m_isOCTImgCorrection)
				{
					OCTImageCorrection::ImageCorrection(struct_img, Aline_w, trim_width_h, 1, m_ImageRangeV);
					OCTImageCorrection::ImageCorrection(octa_mask_img, Aline_w, trim_width_h, 1, m_ImageRangeV);
				}

				Output::writeToDisk(struct_img, Aline_w, trim_width_h, frameIndex / numBScansRepeat + i, 1, datatype, savePath, StepNum, false, 3);
				Output::writeToDisk(octa_mask_img, Aline_w, trim_width_h, frameIndex / numBScansRepeat + i, 1, datatype, savePath + "/octa_mask_img", StepNum, false, 3);
			}
			main_process.OCTA_OMAG_free_v2();
		}
		else
		{

			bool isSnakeScan = false;
			bool isNeedEnface = false;
			uint8_t* struct_img_enface = NULL;
			if (datatype.find("acquire") != datatype.npos)
			{
				if (datatype.find("acquire_single") != datatype.npos)
				{
					numBScansRepeat = 1;
					isSnakeScan = true;
				}
				else if (datatype.find("ACQ_ENFACE") != datatype.npos)
				{
					isNeedEnface = true;
					isSnakeScan = true;
					//struct_img_enface = &m_struct_enface_img[0] + frameIndex * Aline;
				}
			}
			octa_cfg.repeatNumber = numBScansRepeat;

			main_process.setConfig(octa_cfg);
			
			if (m_struct_img == NULL)
			{
				struct_img_OCT = new uint8_t[batch_size * Aline_w * trim_width_h];
			}
			else
			{
				struct_img_OCT = m_struct_img + frameIndex  * trim_width_h * Aline_w;
			}
			//struct_img_enface = NULL;
			//uint8_t* struct_img;//todo 改到pre中申请为类变量
			//gpuErrchk(cudaHostAlloc((void**)&struct_img, sizeof(uint8_t) * batch_size * Aline * trim_width, cudaHostAllocDefault));

			//uint16_t* pinned_buffer;//todo 改到pre中申请为类变量
			//gpuErrchk(cudaHostAlloc((void**)&pinned_buffer, sizeof(uint16_t) * batch_size * Aline * m_octPrcssr->m_pPrcssr->numUsedPixels, cudaHostAllocDefault));
			//memcpy


			main_process.OCT_init();

			main_process.OCT_processer_v1(buffer, struct_img_OCT, struct_img_enface);
			if (octa_cfg.oct_clip_mode == CLIP_MODE::CLIP_PRCTILE && datatype.find("preview_") != datatype.npos)
			{
				OCTA_config curConfig = main_process.getConfig();
				m_OCTProcessParamsCfg->SetClipValue(m_OCTProcessParamsCfg->curMode,curConfig.oct_clip_min_value,curConfig.oct_clip_max_value,false);
				m_OCTProcessParamsCfg->NotifyDataChanged();
			}
			

			if (m_isOCTImgCorrection && fabs(m_ImageRangeV) > 1e-6)
			{
				OCTImageCorrection::ImageCorrection(struct_img_OCT, Aline_w, trim_width_h, batch_size,m_ImageRangeV);
			}

			int frames_total = framesStep;
			int AcqStepStartIndex = 0;
			if (m_AcqStepTotal > 1) {
				AcqStepStartIndex = (m_AcqStepNum - 1) * m_octPrcssr->m_pPrcssr->numBScans;
			}
			bool isSharp = false;
			if (isSharp) {
#pragma omp parallel  for
				for (int i = 0; i < frames_total; i++)
				{
					cv::Mat sharpTemp(trim_width_h, Aline_w, CV_8UC1, (void*)(struct_img_OCT + (i * trim_width_h * Aline_w)));
					Denoised::usmSharpenInPlace(sharpTemp, 7.0, 0.7, 0);
				}
			}

			if (datatype.find("acquire_scatter") != datatype.npos) {
				for (int i = 0; i < frames_total; i++) {
					if (isScatterFlip(frameIndex, i)) {
						cv::Mat mTemp(trim_width_h, Aline_w, CV_8UC1, (void*)(struct_img_OCT + (i * trim_width_h * Aline_w)));
						cv::flip(mTemp, mTemp, 1);
					}
				}
				
			}


			if (isSnakeScan)
			{
				for (int i = 0; i < frames_total; i++)
				{
					int indexOfAll = frameIndex + i + AcqStepStartIndex;
					int indexFrame = indexOfAll / numBScansRepeat;//同一位置，第几次扫描
					if (indexFrame % 2 == 1)
					{
						cv::Mat mTemp(trim_width_h, Aline_w, CV_8UC1, (void*)(struct_img_OCT + (i * trim_width_h * Aline_w)));
						cv::flip(mTemp, mTemp, 1);

						if (struct_img_enface != NULL)
						{
							cv::Mat enTemp(1, Aline_w, CV_8UC1, (void*)(struct_img_enface + (i * Aline_w)));
							cv::flip(enTemp, enTemp, 1);
						}

					}

					if(isNeedEnface){
						struct_img_enface = &m_struct_enface_img[0] + frameIndex * Aline_w;
					}

					if (struct_img_enface != NULL)
					{
#pragma omp parallel  for
						for (int w = 0; w < Aline_w; ++w)
						{
							long long tmp = 0;
							for (int h = 0; h < trim_width_h; ++h)
							{
								tmp += struct_img_OCT[i * Aline_w * trim_width_h + w + h * Aline_w];
							}
							struct_img_enface[w + i * Aline_w] = tmp / trim_width_h;
						}
					}
				}
			}
			//for (int i = 0; i < frames_total; i++)
			//{
			//	cv::Mat mtemp1(trim_width, aline, cv_8uc1, (uint8_t*)(struct_img+i* trim_width* aline));
			//	//do change;
			//}
			
			if (m_AcqStepTotal > 1)
			{
				savePath += "/../";
				//必须保证numBScans 必须被 m_AcqStepTotal整除
				int Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;  //总的
				//frameIndex += Num * (m_AcqStepNum-1);
				Output::writeToDisk(struct_img_OCT, Aline_w, trim_width_h, frameIndex, framesStep, datatype, savePath, (m_AcqStepNum - 1) * m_octPrcssr->m_pPrcssr->numBScans,isSnakeScan,numBScansRepeat);
			}
			else
			{
				if (struct_img_enface == NULL)
				{
					Output::writeToDisk(struct_img_OCT, Aline_w, trim_width_h, frameIndex, framesStep, datatype, savePath, 0, isSnakeScan, numBScansRepeat);
				} 
			}
			main_process.OCT_free();
			if (m_struct_img == NULL)
			{
				delete[]struct_img_OCT;
			}
			//cudaFreeHost(struct_img);
		}
	}
	catch (exception ex)
	{
		std::string msg=ex.what();
		if(msg.find("CUDA Error") != std::string::npos){
			retry=1;
		}

		if (isOCTA)
		{
			main_process.OCTA_OMAG_free_v2();
		}
		else
		{
			main_process.OCT_free();
		}
		if (m_struct_img == NULL && struct_img_OCT != nullptr) 		delete[]struct_img_OCT;


		cudaDeviceReset();
		cudaSetDevice(0);      // dev 就是你一直用的设备号，比如 0
		cudaFree(0);             // 触发重新创建 primary context（可选但常用）
		LOG4CPLUS_WARN(_logger, "OCTA_gpu main_process:"<<ex.what());
	}

	return true;
}




void ProcessorApi::reset_enface_para(int mode ) {

}


void ProcessorApi::snapshot_enface_para(int mode) {
	switch (mode)
	{
	case 0:
		break;
	case 1:
		//sm enface

			m_octPrcssr->m_pPrcssr->numAscansPerBscan_EnfaceSM = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
			m_AcqStepNum_EnfaceSM = m_AcqStepNum;
			m_AcqStepTotal_EnfaceSM = m_AcqStepTotal;
			m_octPrcssr->m_pPrcssr->contrastA_EnfaceSM = m_octPrcssr->m_pPrcssr->contrastA;
			m_octPrcssr->m_pPrcssr->contrastB_EnfaceSM = m_octPrcssr->m_pPrcssr->contrastB;
			m_octPrcssr->m_pPrcssr->dispA2_EnfaceSM = m_octPrcssr->m_pPrcssr->dispA2;
			m_octPrcssr->m_pPrcssr->dispA3_EnfaceSM = m_octPrcssr->m_pPrcssr->dispA3;
			m_octPrcssr->m_pPrcssr->endPixel_EnfaceSM = m_octPrcssr->m_pPrcssr->endPixel;
			m_octPrcssr->m_pPrcssr->grayLevel_EnfaceSM = m_octPrcssr->m_pPrcssr->grayLevel;
			m_octPrcssr->m_pPrcssr->numBScans_EnfaceSM = m_octPrcssr->m_pPrcssr->numBScans;
			m_octPrcssr->m_pPrcssr->numBScansRepeat_EnfaceSM = m_octPrcssr->m_pPrcssr->numBScansRepeat;
			m_octPrcssr->m_pPrcssr->numUsedPixels_EnfaceSM = m_octPrcssr->m_pPrcssr->numUsedPixels;
			m_octPrcssr->m_pPrcssr->startPixel_EnfaceSM =m_octPrcssr->m_pPrcssr->startPixel;
		break;
	default:
		break;
	}
}


bool ProcessorApi::processFrameDataEnfaceSM(int frameIndex, int framesStep, std::string savePath, std::string datatype, int16_t* buffer)
{
	uint8_t* struct_img_OCT = nullptr;
	bool isOCTA = false;
	float dispParam[4] = { m_octPrcssr->m_pPrcssr->dispA2_EnfaceSM,m_octPrcssr->m_pPrcssr->dispA3_EnfaceSM,0,0 };
	int NumEV = 2;
	//waitGpuFree();
	int numBScansRepeat = 1;

	int batch_size = framesStep;
	int  NumBscan = framesStep;
	if (m_octPrcssr->m_pPrcssr->numBScansRepeat_EnfaceSM != 1 && (datatype.find("acquire_3D") != datatype.npos))
	{
		numBScansRepeat = m_octPrcssr->m_pPrcssr->numBScansRepeat_EnfaceSM;
		NumBscan = framesStep / numBScansRepeat;
		batch_size = framesStep;
		isOCTA = true;
	}
	//int Aline = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	//int trim_width = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;

	int contrast_A = 300;
	int contrast_B = -30;
	int gray_level = 32;
	bool do_y_flip = 1;
	bool do_x_flip = 0;
	bool do_img_reg = 0;
	bool do_auto_range = false;
	do_auto_range = true;
	int trim_width_h = m_octPrcssr->m_pPrcssr->endPixel_EnfaceSM - m_octPrcssr->m_pPrcssr->startPixel_EnfaceSM + 1;
	int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan_EnfaceSM;
	try
	{
		OCTA_config octa_cfg;
		octa_cfg.Aline = m_octPrcssr->m_pPrcssr->numAscansPerBscan_EnfaceSM;
		octa_cfg.NumPixels = m_octPrcssr->m_pPrcssr->numUsedPixels_EnfaceSM;
		octa_cfg.repeatNumber = numBScansRepeat;
		octa_cfg.NumBscan = NumBscan;
		octa_cfg.img_start_pixel = m_octPrcssr->m_pPrcssr->startPixel;
		octa_cfg.img_end_pixel = m_octPrcssr->m_pPrcssr->endPixel;
		octa_cfg.batch_size = batch_size;
		octa_cfg.dispParam2 = m_octPrcssr->m_pPrcssr->dispA2;
		octa_cfg.dispParam3 = m_octPrcssr->m_pPrcssr->dispA3;
		octa_cfg.contrast_A = m_octPrcssr->m_pPrcssr->contrastA;
		octa_cfg.contrast_B = m_octPrcssr->m_pPrcssr->contrastB;
		octa_cfg.gray_level = m_octPrcssr->m_pPrcssr->grayLevel;
		octa_cfg.x_flip = do_x_flip;
		octa_cfg.y_flip = do_y_flip;

		octa_cfg.NumEV = 2;
		octa_cfg.do_img_reg = false;
		octa_cfg.do_covariance_norm = true;
		octa_cfg.cov_norm_coef = 12.0f;
		octa_cfg.mask_threshold = 1.5;
		bool do_auto_range = true;
		if ((datatype.find("preview") != datatype.npos)) {
			do_auto_range = m_octa_do_auto_range != 0 ? true : false;
		}
		octa_cfg.oct_auto_range = m_OCTProcessParamsCfg->oct_auto_range;// true;
		octa_cfg.oct_clip_mode = (CLIP_MODE)m_OCTProcessParamsCfg->oct_clip_mode;  //CLIP_MODE::CLIP_PRCTILE;
		octa_cfg.oct_clip_min_prctile = m_OCTProcessParamsCfg->oct_clip_min_prctile;// 10.5f;
		octa_cfg.oct_clip_max_prctile = m_OCTProcessParamsCfg->oct_clip_max_prctile;// 99.99f;
		octa_cfg.oct_clip_min_value = m_OCTProcessParamsCfg->oct_clip_min_value[m_OCTProcessParamsCfg->curMode]; //120.0f;
		octa_cfg.oct_clip_max_value = m_OCTProcessParamsCfg->oct_clip_max_value[m_OCTProcessParamsCfg->curMode];//190.0f;
		octa_cfg.omag_oct_auto_range = m_OCTProcessParamsCfg->omag_oct_auto_range;;
		octa_cfg.omag_octa_auto_range = m_OCTProcessParamsCfg->omag_octa_auto_range;
		octa_cfg.omag_oct_clip_mode = (CLIP_MODE)m_OCTProcessParamsCfg->omag_oct_clip_mode;//CLIP_MODE::CLIP_PRCTILE;
		octa_cfg.omag_octa_clip_mode = (CLIP_MODE)m_OCTProcessParamsCfg->omag_octa_clip_mode;//CLIP_MODE::CLIP_PRCTILE;
		octa_cfg.omag_oct_clip_min_prctile = m_OCTProcessParamsCfg->omag_oct_clip_min_prctile;//15.0f;
		octa_cfg.omag_oct_clip_max_prctile = m_OCTProcessParamsCfg->omag_oct_clip_max_prctile;//99.9f;
		octa_cfg.omag_octa_clip_min_prctile = m_OCTProcessParamsCfg->omag_octa_clip_min_prctile;//15.0f;
		octa_cfg.omag_octa_clip_max_prctile = m_OCTProcessParamsCfg->omag_octa_clip_max_prctile;//99.9f;
		octa_cfg.omag_oct_clip_min_value = m_OCTProcessParamsCfg->omag_oct_clip_min_value[m_OCTProcessParamsCfg->curMode];//120.0f;
		octa_cfg.omag_oct_clip_max_value = m_OCTProcessParamsCfg->omag_oct_clip_max_value[m_OCTProcessParamsCfg->curMode];//190.0f;
		octa_cfg.omag_octa_clip_min_value = m_OCTProcessParamsCfg->omag_octa_clip_min_value[m_OCTProcessParamsCfg->curMode];//120.0f;
		octa_cfg.omag_octa_clip_max_value = m_OCTProcessParamsCfg->omag_octa_clip_max_value[m_OCTProcessParamsCfg->curMode];//190.0f;



		bool isSnakeScan = false;
		bool isNeedEnface = false;
		uint8_t* struct_img_enface = NULL;
		if (datatype.find("acquire") != datatype.npos)
		{
			if ((datatype.find("grid") != datatype.npos) ||
				(datatype.find("scatter") != datatype.npos) ||
				((datatype.find("3D") != datatype.npos) && (m_octPrcssr->m_pPrcssr->numUsedPixels_EnfaceSM > 4096)))
			{
				//这两种还没有处理蛇形扫描
			}
			else
			{
				isSnakeScan = true;
			}

			if (datatype.find("ACQ_ENFACE") != datatype.npos)
			{
				isNeedEnface = true;
				isSnakeScan = true;
				//struct_img_enface = &m_struct_enface_img[0] + frameIndex * Aline;
			}
		}
		OCTA_gpu main_process = OCTA_gpu(OCTA_STATUS::OMAG_PROCESS);
		main_process.setConfig(octa_cfg);

		if (m_struct_img == NULL)
		{
			struct_img_OCT = new uint8_t[batch_size * Aline_w * trim_width_h];
		}
		else
		{
			struct_img_OCT = m_struct_img + frameIndex * trim_width_h * Aline_w;
		}


		main_process.OCT_init();

		main_process.OCT_processer_v1(buffer, struct_img_OCT, struct_img_enface);

		if (m_isOCTImgCorrection && fabs(m_ImageRangeV) > 1e-6)
		{
			OCTImageCorrection::ImageCorrection(struct_img_OCT, Aline_w, trim_width_h, batch_size, m_ImageRangeV);
		}

		int frames_total = framesStep;
		int AcqStepStartIndex = 0;
		if (m_AcqStepTotal_EnfaceSM > 1) {
			AcqStepStartIndex = (m_AcqStepNum_EnfaceSM - 1) * m_octPrcssr->m_pPrcssr->numBScans_EnfaceSM;
		}
		bool isSharp = TRUE;
		if (isSharp) {
			for (int i = 0; i < frames_total; i++)
			{
				cv::Mat sharpTemp(trim_width_h, Aline_w, CV_8UC1, (void*)(struct_img_OCT + (i * trim_width_h * Aline_w)));
				Denoised::usmSharpenInPlace(sharpTemp, 7.0, 0.7, 0);
			}
		}

		if (datatype.find("acquire_scatter") != datatype.npos) {
			for (int i = 0; i < frames_total; i++) {
				if (isScatterFlip(frameIndex, i)) {
					cv::Mat mTemp(trim_width_h, Aline_w, CV_8UC1, (void*)(struct_img_OCT + (i * trim_width_h * Aline_w)));
					cv::flip(mTemp, mTemp, 1);
				}
			}
		}

		if (isSnakeScan)
		{
			for (int i = 0; i < frames_total; i++)
			{
				int indexOfAll = frameIndex + i + AcqStepStartIndex;
				int indexFrame = indexOfAll / numBScansRepeat;//同一位置，第几次扫描
				if (indexFrame % 2 == 1)
				{
					cv::Mat mTemp(trim_width_h, Aline_w, CV_8UC1, (void*)(struct_img_OCT + (i * trim_width_h * Aline_w)));
					cv::flip(mTemp, mTemp, 1);

					if (struct_img_enface != NULL)
					{
						cv::Mat enTemp(1, Aline_w, CV_8UC1, (void*)(struct_img_enface + (i * Aline_w)));
						cv::flip(enTemp, enTemp, 1);
					}

				}

				if (isNeedEnface) {
					struct_img_enface = &m_struct_enface_img[0] + frameIndex * Aline_w;
				}

				if (struct_img_enface != NULL)
				{
#pragma omp parallel  for
					for (int w = 0; w < Aline_w; ++w)
					{
						long long tmp = 0;
						for (int h = 0; h < trim_width_h; ++h)
						{
							tmp += struct_img_OCT[i * Aline_w * trim_width_h + w + h * Aline_w];
						}
						struct_img_enface[w + i * Aline_w] = tmp / trim_width_h;
					}
				}
			}
		}

		main_process.OCT_free();
		if (m_struct_img == NULL)
		{
			delete[]struct_img_OCT;
		}
		//cudaFreeHost(struct_img);
	}
	catch (exception ex)
	{
		if (m_struct_img == NULL && struct_img_OCT != nullptr) 		delete[]struct_img_OCT;
		LOG4CPLUS_WARN(_logger, "OCTA_gpu main_process sm efnace:" << ex.what());
	}

	return true;
}

bool ProcessorApi::ProcessOCTAEnd(std::string savePath, bool isOCTA, bool isAlign,bool isDenoising,bool isCalibrat3D)
{
	if (isOCTA)
	{
		std::string  path = savePath + "/octa";
		int trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
		int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
		int Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;

		m_ProcessOCTA->get_OCTA_Projection(m_struct_img, m_octa_mask_img, Aline_w, trim_width_h, Num, (m_AcqStepNum - 1) * Num, path, isAlign);

		if (m_AcqStepNum == 1)
		{
			std::vector<int> ids;  // 待处理图像ID列表
			ids.reserve(m_AcqStepTotal);
			for (int i = 1; i <= m_AcqStepTotal; ++i) {
				ids.push_back((i - 1) * Num);
			}

			m_ProcessOCTA->stitchImages(path, ids);
		}
	}

	if (isDenoising)
	{
		std::string  path = savePath + "/denoising";
		SlidingWindowAverager averager(4, 6);
		unsigned long long  trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
		int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
		int Num = m_octPrcssr->m_pPrcssr->numBScans;//

		if (isOCTA)   //OCTA 只保留其中repeat中的一张图片
		{
			Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;
		}

		clock_t beg = clock();
		std::string alignPath = savePath + "/calibrat3D/";
		std::ifstream ifs(alignPath, std::ios::binary);
		if (!ifs.is_open() && isAlign)
		{
			Registrator::alignImageSequence_phase(m_struct_img, Aline_w, trim_width_h, Num, 2, alignPath);
		}
		LOG4CPLUS_INFO(_logger, " oct Registrator::alignImageSequence_phase: " << std::to_string((clock() - beg)).c_str());

		char oneFrameFileName[512];
		int empty_count = 0;
		bool empty_need_filled = true;
		for (int i = 0; i < Num; ++i)
		{
			cv::Mat grayImage(trim_width_h, Aline_w, CV_8UC1, m_struct_img + (i * trim_width_h * Aline_w));
			// 应用滑动窗口平均
			cv::Mat denoised = averager.processImage(grayImage);
			if (denoised.empty())
			{
				//sprintf(oneFrameFileName, "%s\\%04i.tiff", path.c_str(), i);
				//Output::SaveFile(oneFrameFileName, (const uint8_t*)grayImage.data, trim_width_h, Aline_w, 7);
				++empty_count;
			}
			else
			{
				sprintf(oneFrameFileName, "%s\\%04i.tiff", path.c_str(), i);
				Output::SaveFile(oneFrameFileName, (const uint8_t*)denoised.data, trim_width_h, Aline_w, 7);
				if (empty_need_filled) {
					for (int j = 0; j < empty_count; j++) {
						sprintf(oneFrameFileName, "%s\\%04i.tiff", path.c_str(), j);
						Output::SaveFile(oneFrameFileName, (const uint8_t*)denoised.data, trim_width_h, Aline_w, 7);
					}
					empty_need_filled = false;
				}
			}
		}


	}
	
	if (m_struct_img != NULL) {
		delete[] m_struct_img;
		m_struct_img = NULL;
	}
	if (m_octa_mask_img != NULL) {
		delete[]m_octa_mask_img;
		m_octa_mask_img = NULL;
	}
	//cv::Mat img(Num, Aline_w,CV_8UC1, m_struct_enface_img);
	//cv::imwrite("gray.png", img);
	//delete[] m_struct_enface_img;
	//cudaFreeHost(m_struct_img);
	//cudaFreeHost(m_octa_mask_img);
	return true;
}

bool ProcessorApi::getEnface(uint8_t** data, int& w, int& h)
{
	//int trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
	//int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	//int Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;

	*data = &m_struct_enface_img[0];
	w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	h = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;
	return true;
}

bool ProcessorApi::getEnfaceSM(uint8_t** data, int& w, int& h)
{
	//int trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
	//int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	//int Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;

	*data = &m_struct_enface_img[0];
	w = m_octPrcssr->m_pPrcssr->numAscansPerBscan_EnfaceSM;
	h = m_octPrcssr->m_pPrcssr->numBScans_EnfaceSM / m_octPrcssr->m_pPrcssr->numBScansRepeat_EnfaceSM;
	return true;
}

bool ProcessorApi::ProcessOCTAPost(std::string folderPath, int cutHead, int cutTail)
{
	std::vector<std::string> files;
	std::string searchPath = folderPath + "\\original\\*.tif*"; // 匹配 .tif 和 .tiff
	WIN32_FIND_DATAA findData;
	HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);
	if (hFind == INVALID_HANDLE_VALUE) {
		return false;
	}
	do {
		std::string name = findData.cFileName;
		if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
			//files.push_back(folderPath + "\\original\\" + name);
			files.push_back(name);

		}
	} while (FindNextFileA(hFind, &findData));
	FindClose(hFind);

	int fileNum = files.size();
	if (fileNum == 0) return false;
	cv::Mat img = cv::imread(folderPath + "\\original\\"+files[1], cv::IMREAD_UNCHANGED);
	int h = img.rows;
	int w = img.cols;
	int h_new = h - cutHead - cutTail;

	uint8_t* struct_img = new uint8_t[h_new*w* fileNum];

	uint8_t* octa_mask_img = new uint8_t[h_new * w* fileNum];

	long begin = clock();
	int i = 0;
#pragma omp parallel  for
	for(int i=0; i < files.size();++i)
	{
		std::string imgName = folderPath + "\\original\\"+ files[i];
		cv::Mat img = cv::imread(imgName, cv::IMREAD_UNCHANGED);
		cv::Mat imgCut = img(cv::Rect(0, cutHead, w, h_new));
		memcpy(struct_img + imgCut.cols * imgCut.rows * i, imgCut.data, imgCut.cols * imgCut.rows);

		imgName = folderPath + "\\original\\octa_mask_img\\" + files[i];
		cv::Mat imgOCT = cv::imread(imgName, cv::IMREAD_UNCHANGED);
		cv::Mat imgCutOCT = imgOCT(cv::Rect(0, cutHead, w, h_new));
		memcpy(octa_mask_img + imgCutOCT.cols * imgCutOCT.rows * i, imgCutOCT.data, imgCutOCT.cols * imgCutOCT.rows);
	}
	LOG4CPLUS_INFO(_logger, "OCTA post process file Load :" << (clock() - begin));
	begin = clock();
	m_ProcessOCTA->get_AcqStepTotal(1, 1);
	m_ProcessOCTA->get_OCTA_Projection(struct_img, octa_mask_img, w, h_new, fileNum, 0, folderPath+"\\octa", true);
	std::vector<int> ids;
	m_ProcessOCTA->stitchImages(folderPath + "\\octa",ids);
	delete[]struct_img;
	delete[]octa_mask_img;
	LOG4CPLUS_INFO(_logger, "OCTA post process analysis :" << (clock() - begin));
	std::vector<int> v;
	m_ProcessOCTA->stitchImages(folderPath + "\\octa", v);
	return false;
}

//OCT预览处理与采集处理分开
bool ProcessorApi::processPriviewPre()//浏览预处理
{

	int numBScansRepeat = m_octPrcssr->m_pPrcssr->numBScansRepeat;
	int NumBscan = m_octPrcssr->m_pPrcssr->numBScans;
	float dispParam[4] = { m_octPrcssr->m_pPrcssr->dispA2,m_octPrcssr->m_pPrcssr->dispA3,0,0 };
	int NumEv = 2;
	int batch_size = NumBscan;
	bool do_y_flip = 1;
	bool do_x_flip = 1;
	bool do_img_reg = 0;
	bool do_auto_range = 0;
	//waitGpuFree();
	int trim_width_h = m_octPrcssr->m_pPrcssr->endPixel - m_octPrcssr->m_pPrcssr->startPixel + 1;
	int Aline_w = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	int Num = m_octPrcssr->m_pPrcssr->numBScans / m_octPrcssr->m_pPrcssr->numBScansRepeat;

	//m_struct_img = new uint8_t[trim_width_h* Aline_w* Num];
	//m_octa_mask_img = new uint8_t[trim_width_h * Aline_w * Num];
	//gpuErrchk(cudaHostAlloc((void**)&m_struct_img, sizeof(uint8_t) * trim_width_h * Aline_w * Num, cudaHostAllocDefault));
	//gpuErrchk(cudaHostAlloc((void**)&m_octa_mask_img, sizeof(uint8_t) * trim_width_h * Aline_w * Num, cudaHostAllocDefault));

	return true;
}
bool ProcessorApi::processPriviewData(int16_t* buffer)//浏览数据处理
{
	//int batch_size = m_octPrcssr->m_pPrcssr->numBScans;
	//uint8_t* struct_img;
	//int Aline = m_octPrcssr->m_pPrcssr->numAscansPerBscan;
	//gpuErrchk(cudaHostAlloc((void**)&struct_img, sizeof(uint8_t) * batch_size * Aline * trim_width, cudaHostAllocDefault));
	//m_octagpu->OCT_init();
	//m_octagpu->OCT_processer_v3(buffer, struct_img);

	return true;
}
bool ProcessorApi::processPriviewEnd()//浏览结束处理
{
	//cudaFreeHost(m_struct_img);
	//cudaFreeHost(m_octa_mask_img);


	return true;
}




bool ProcessorApi::processFrameData(int frameIndex, int framesStep, std::string fnameData2, std::string datatype, ProcessorWrapper* octPrcssr)
{
	int result;
	result = octPrcssr->output(frameIndex, framesStep,fnameData2, datatype);
	if (result != 0) {
		return false;
	}
	return true;
}
bool ProcessorApi::processFrameData(std::string fnameData2, std::string datatype)
{
	//debug @Tao 10/02/16
	//DP_LOGGER_ERROR << "	fnameData2:" << fnameData2 << "	datatype:" << datatype << endl;

	int result;
	result = m_octPrcssr->output(fnameData2, datatype);
	if (result != 0) {
		//DP_LOGGER_ERROR << __FUNCTION__ << "\t\tprocessFrameData error.";
		std::cout << __FUNCTION__ << "\t\tprocessFrameData output error."<< result;
		//throw invalid_argument("processFrameData output error");
		return false;

	}

	//std::cout << __FUNCTION__ << "\t\tprocessFrameData done." << std::endl;

	return true;
}

//add by tao @ 06/21/2017 to process the memory data
bool ProcessorApi::processFrameData(uint16_t *mem_data_ptr, std::string datatype)
{

	int result;
	result = m_octPrcssr->output(mem_data_ptr, datatype);
	if (result != 0) {
		//DP_LOGGER_ERROR << __FUNCTION__ << "\t\tprocessFrameData error.";
		std::cout << __FUNCTION__ << "\t\tprocessFrameData error."<< result;
		//throw invalid_argument("processFrameData output error");
		this->setMemData(nullptr);
		this->setMemBg(nullptr);
		return false;
	}

	//std::cout << __FUNCTION__ << "\t\tprocessFrameData done." << std::endl;

	//set the ptr of data and bg to nullptr
	this->setMemData(nullptr);
	this->setMemBg(nullptr);

	return true;
}

// add by tao @06/21/2017
void ProcessorApi::setMemData(uint16_t *mem_data_ptr)
{
	m_octPrcssr->setMemData(mem_data_ptr);
}

void ProcessorApi::setMemBg(uint16_t *mem_bg_ptr)
{
	m_octPrcssr->setMemBg(mem_bg_ptr);
}

void ProcessorApi::setGrayDynamic(int gray)
{
	this->m_octPrcssr->setGrayDynamic(gray);
}

void ProcessorApi::setDataPath(std::string &fnameData)
{
	m_octPrcssr->setDataPath(fnameData);
}

void ProcessorApi::setFlatFlag(bool flat)
{
	m_octPrcssr->setFlatFlag(flat);
}

void ProcessorApi::CorrectDiff(std::string path)
{
	cv::Mat srcImage = cv::imread(path);

	vector<cv::Mat> channels;
	split(srcImage.clone(), channels);
	cv::Mat gray = channels.at(0);
	int height = gray.size().height;
	int width = gray.size().width;
	vector<int> diff(width, 0);
	cv::Point_<uchar> *p;

	for (int i = height / 3; i < height; i++) {
		for (int j = 0; j < width; j++) {
			p = gray.ptr<cv::Point_<uchar> >(i, j);
			p->x = 0;
		}

	}
	threshold(gray.clone(), gray, 50, 255, THRESH_BINARY);
	Sobel(gray.clone(), gray, CV_8U, 0, 1, 7);

	Mat element1 = getStructuringElement(0, Size(1, 3), Point(0, 0));

	erode(gray.clone(), gray, element1);


	Mat temp = Mat::zeros(height, width, CV_8U) + 255;
	vector<vector<Point>> contours;
	vector<Vec4i> hierarchy;
	findContours(gray, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_NONE, Point());
	sort(contours.begin(), contours.end(),
		[](vector<Point> a, vector<Point> b) {return a.size() > b.size(); });


	int count = contours.size();

	int max_ = 5;
	for (int i = 0; i < count - max_; i++) {
		contours.erase(contours.begin() + max_);
	}
	drawContours(temp, contours, -1, (0, 0, 0), 1);

	Point_<ushort> *p1;
	Mat y(1, width, CV_16U, Scalar::all(0));
	for (int j = 0; j < width; j++) {
		int flag = 1;
		p1 = y.ptr<Point_<ushort> >(0, j);

		for (int i = 0; i < height; i++) {
			p = temp.ptr<Point_<uchar> >(i, j);
			if (p->x == 0) {
				flag = 0;
				p1->x = i;
				break;
			}
		}
		if (flag == 1 && j != 0) {

			p = y.ptr<Point_<uchar> >(0, j - 1);
			p1->x = p->x;
		}

	}

	int mid = cv::mean(y)[0];
	for (int j = 0; j < width; j++) {
		p1 = y.ptr<Point_<ushort> >(0, j);


		if (j != 0) diff[j] = (int)(mid - p1->x + 0.5);//+ diff[j];
		//cout << diff[j] << endl;
		//outFile << diff[j] << endl;
	}
	this->blurDiff(diff);
	ofstream outFile;
	outFile.open("../conf/diff.csv", ios::out);
	for (int j = 0; j < width; j++) 
	{
		outFile << diff[j] << endl;
	}
	outFile.close();
	outFile.clear();
}
void ProcessorApi::blurDiff(vector<int> &diff) 
{
	float sum = 0;
	int size = 100;
	int count = 0;
	for (int i = 0; i < diff.size(); i++) 
	{
		count = 0;
		sum = 0;
		for (int j = -size; j <= size; j++) 
		{
			if (i + j >= 0 && i + j < diff.size() && diff[i] != 0) 
			{
				count++;
				sum += diff[i + j];
			}
		}

		if (count > 0) 
		{

			diff[i] = (int)sum / count;
			cout << sum << " " << diff[i] << endl;
		}
	}
}


void ProcessorApi::SetLogFlag(int flag)
{
	Output::m_LogFlag = flag;
	Prcssr::m_dbgFlg = flag;
}

void ProcessorApi::setDataCallBack(pDataCallBack  func) 
{ 
	Output::m_DataCallBack = func;
	m_octPrcssr->setDataCallBack(func);
};

int ProcessorApi::SetPolar(PolarInfo &info)
{
	if (Output::m_pPolarInfo == NULL)
	{
		Output::m_pPolarInfo = new PolarInfo();
	}
	Output::m_pPolarInfo->Init(info);
	return 0;
}
unsigned char * ProcessorApi::PolarProcess(void * pData, int iWidth, int iHeigh, int &iReWidth, int &iReHeigh)
{
	cv::Mat image(iHeigh, iWidth, CV_8UC1, pData);
    static cv::Mat re;
    Output::PolarCoordinate(image, re,*Output::m_pPolarInfo);
    
    iReWidth = re.cols;
	iReHeigh = re.rows;
	return re.data;
	//return (unsigned char *) IplImage(re).imageData;//   re.data;
}



int ProcessorApi::SaveDataToFile(std::string filePath, int flag)
{
	return Output::SaveDataToFile(filePath, flag);
}

int ProcessorApi::RawDataTransform(uint16_t* pData, int iWidth, int iHeigh, const std::string &Type)
{
	return Output::RawDataTransform(pData, iWidth, iHeigh, Type);
}

void ProcessorApi::SetInfo(double* data)
{
	memcpy(Output::m_pos, data, sizeof(double) * 1);
}

 void ProcessorApi::setBoardType(std::string type) 
 {
	if (type == "Acqiris") {
		m_DataType = 1;
	}
	else if (type == "ATS7371") {
		m_DataType = 2;
	}
	else if (type == "Teledyne_Adq7")
	{
		m_DataType = 3;
	}
	else
	{
		m_DataType = 0;
	}

	Output::s_BoardType = m_DataType;
}

 void ProcessorApi::setOCTImgCorrection(bool isOpen, double para[])
 {
	 m_isOCTImgCorrection = isOpen;
	 OCTImageCorrection::SetCorrectionPara(para);
 }
 void ProcessorApi::setOCTImgRange(float data)
 {
	 m_ImageRangeV = data;
 }

 bool ProcessorApi::setOctaAutoRangeFlag(std::string filename, int* octa_auto_range_flag) {
	 std::ifstream file(filename);
	 if (!file.is_open()) {
		 return false;
	 }

	 if (file >> *octa_auto_range_flag) {
		 return true;
	 }
	 else {
		 return false;
	 }
 }

