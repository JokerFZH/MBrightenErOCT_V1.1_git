#pragma once
#ifndef ProcessorWrapper_H
#define ProcessorWrapper_H

#ifdef ProcessorWrapper_EXPORTS
#define ProcessorWrapperDLL __declspec(dllexport) 
#else
#define ProcessorWrapperDLL __declspec(dllimport) 
#endif


#include "prcssr.h"
class ProcessorWrapperDLL ProcessorWrapper
{
private:

	int returnValue;
public:
	Prcssr* m_pPrcssr;
	ProcessorWrapper();
	~ProcessorWrapper();

	void InitPara(Parameters* para);

	int param();

	int data();

	int interp();

	int disp();
	int disp(int dispModeGS, float &a2, float &a3);
	int disp(int dispModeGS, float &a2, float &a3, uint16_t *mem_init_data_ptr);

	int bg();
	int bg(uint16_t *mem_bg_ptr);

	int output();

	int output(int framesIndex, int framesStep, std::string str, std::string datatype);

	int output(std::string str, std::string datatype);

	int output(uint16_t *mem_data_ptr, std::string datatype);

	// Errors if this conversion is done directly. Some sort of bug in vs2010, workaround with method.
	// Not a bug anymore? Not sure, can't find the stack overflow post. I'm leaving it wrapped in the function.

	string sysStrToStdStr(std::string str);

	// When batching directories, we need to recalculate the background for each folder. To do this, the background
	//  class needs to be freed and recreated. This function handles that, passing in the path to the new background file.
	int freeBg(std::string str);

	void destroy();
	// Turn the error string into an error code which the GUI understands.
	void runErrorCheck(std::exception e, int &rv);

	// getters and setters.
	void setBatchFrames(int batchFrames);
	void setBatchAscans(int batchAscans);
	void setPrevFreq(int prevFreq);
	void setReslice(bool reslice);

	void setNumAscansPerBscan(int numAscansPerBscan);
	void setNumBScans(int numBScans);

	void setavgBscan(int avgBscan);

	void setNumCameraPixels(int numCameraPixels);
	void setNumBgFrame(int numBgFrame);
	void setStartPixel(int startPixel);
	void setEndPixel(int endPixel);

	//revised by Tao 11/17/2016
	void setContrastA(int contrastA);
	void setContrastB(int contrastB);
	void setAlpha(float alpha);

	// add by tao @2017 04 06: to crop the raw data being in the range of [cameraStartPixel, cameraEndPixel]
	void setCameraStartPixel(int cameraStartPixel);
	void setCameraEndPixel(int cameraEndPixel);
	void setNumUsedPixels(int numUsedPixels);

	void setGrayLevel(int grayLevel);
	void setInterpLinear(bool interpLinear);

	void setDispModeGS(bool dispModeGS);
	void setDispFrame(int dispFrame);
	void setDispTests(int dispTests);
	void setDispA2(float dispA2);
	void setDispA3(float dispA3);

	void setFnamePhase(std::string fnamePhase);
	void setFnameBg(std::string fnameBg);
	void setFnameData(std::string fnameData);

	void setMemData(uint16_t *mem_data_ptr);
	void setMemBg(uint16_t *mem_bg_ptr);
	void setGrayDynamic(int gray);
	//dynamically set the path to store the data
	void setDataPath(std::string fnameData);
	void setBgNoise(float bg_noise);
	void setBgMaskCorrect(float bg_mask_correct);
	//dynamically set the flat flag to store the data
	void setFlatFlag(bool flat);

	void setCuttingNum(int h_cutting_num, int t_cutting_num);

	int getBatchFrames();
	int getBatchAscans();
	int getPrevFreq();
	bool getReslice();

	int getNumAscansPerBscan();
	int getNumBScans();
	int getNumCameraPixels();
	int getNumBgFrame();
	int getStartPixel();
	int getEndPixel();
	float getAlpha();
	int getGrayLevel();
	bool getInterpLinear();

	bool getDispModeGS();
	int getDispFrame();
	int getDispTests();
	float getDispA2();
	float getDispA3();

	std::string getFnamePhase();
	std::string getFnameBg();
	std::string getFnameData();

	void setCropPercent(float crop_percent);
	void setMedianFilterSize(int median_filter_size);
	void setBScansRepeat(int numBScansRepeat);
	void setDataCallBack(pDataCallBack  func) { m_pPrcssr->setDataCallBack(func); };
    
};
#endif
