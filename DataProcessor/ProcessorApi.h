#pragma once
#ifndef __ProcessorApi_H
#define __ProcessorApi_H
#include "string"
#include <vector>
#include <opencv.hpp>
class ProcessorWrapper;
class PolarInfo;
class Parameters;
class ProcessOCTA;
class OCTA_gpu;
class OCTProcessParams;
using namespace std;
//typedef unsigned short     uint16_t;

typedef void(__stdcall *pDataCallBack)(void * pData, int iLen, int iWidth, int iHeigh);
#ifdef ProcessorApiDLL_EXPORTS
#define ProcessorApiAPIDLL __declspec(dllexport) 
#else
#define ProcessorApiAPIDLL __declspec(dllimport) 
#endif

class ProcessorApiAPIDLL ProcessorApi
{
private:
	ProcessorWrapper* m_octPrcssr;
	void setPrames();

public:
	ProcessorApi();
	~ProcessorApi();

	void reset_enface_para(int mode=1);
	void snapshot_enface_para(int mode=1);
	void resetDispersion(bool dispModeGS, int dispFrame, int dispTests, float dispA2, float dispA3);

	void setParameters(Parameters* para);
	bool processBg();
	bool processBg(int dispModeGS, float &a2, float &a3);
	bool processBg(int dispModeGS, float &a2, float &a3, uint16_t *mem_bg_ptr, uint16_t *mem_data_ptr);
	//override: use avg ascan to be bg
	//isOneByOneFrames true:一边采图一边计算；故需要一帧一帧的处理
	bool processBg(int dispModeGS, float& a2, float& a3, uint16_t* mem_data_ptr,int  isOneByOneFrames = 0);

	//cslong  多线程处理
	bool processBg(int dispModeGS, float& a2, float& a3, uint16_t* mem_bg_ptr, uint16_t* mem_data_ptr, int isOneByOneFrames, ProcessorWrapper* octPrcssr);
	void waitGpuFree(int max_times=20);
	bool isGpuMemBusy(float& current_radio, float radio = 0.25);
	bool processFrameData(std::string fnameData2, std::string datatype);
	bool processFrameData(uint16_t *mem_data_ptr, std::string datatype);
	bool processFrameData(int frameIndex, int framesStep, std::string fnameData2, std::string datatype, ProcessorWrapper* octPrcssr);
	
	//OCTA 处理
	//申请后处理空间
	bool processOCTAPre(bool isOCTA,int AcqStepTotal = 1, int AcqStepIndex = 1);
	bool processEnfaceSMPre(int AcqStepTotal = 1, int AcqStepIndex = 1);
	bool processFrameDataOCTA(int frameIndex, int framesStep, std::string fnameData2, std::string datatype, int16_t* buffer);
	bool processFrameDataOCTA_inner( unsigned long long frameIndex, int framesStep, std::string fnameData2, std::string datatype, int16_t* buffer,int& retry);
	bool processFrameDataEnfaceSM(int frameIndex, int framesStep, std::string fnameData2, std::string datatype, int16_t* buffer);
	bool isScatterFlip(int frameIndex, int frameOffset);

	//isAlign  是否视神经
	//isDenoising  是否去噪
	//calibrat3D   是否3D对齐，防抖动
	bool ProcessOCTAEnd(std::string savePath,bool isOCTA, bool isAlign, bool isDenoising, bool isCalibrat3D);
	bool getEnface(uint8_t** data,int &w,int &h);
	bool getEnfaceSM(uint8_t** data, int& w, int& h);
	//OCTA 后处理，根据OCTA 血流图与OCT图路径
	bool ProcessOCTAPost(std::string filesPath,int cutHead, int cutTail);


	//OCT预览处理与采集处理分开
	bool processPriviewPre();//浏览预处理
	bool processPriviewData(int16_t* buffer);//浏览数据处理
	bool processPriviewEnd();//浏览结束处理


	void setMemData(uint16_t *mem_data_ptr);
	void setMemBg(uint16_t *mem_bg_ptr);
	void setDataPath(std::string &fnameData);
	void setFlatFlag(bool flat);
	bool setBg(uint16_t *mem_bg, uint16_t *mem_data_ptr, int isOneByOneFrames = 1);
	void setGrayDynamic(int gray);
	// re-correct diff
	void CorrectDiff(std::string path);
	void blurDiff(vector<int> &diff);

	void SetLogFlag(int flag);
	void setDataCallBack(pDataCallBack  func); 

	//void SetPolar(int flag,int iInnerNum,int iOuterNum);

	unsigned char * PolarProcess(void * pData, int iWidth, int iHeigh, int &iReWidth, int &iReHeigh);

	int SetPolar(PolarInfo &info);
	int SaveDataToFile(std::string filePath, int flag);
	
	int RawDataTransform(uint16_t* pData, int iWidth, int iHeigh, const std::string& Type);

	void SetInfo(double* data);

	static void setBoardType(std::string type);

	void setOCTImgCorrection(bool isOpen,double para[]);
	void setOCTImgRange(float data);
	bool setOctaAutoRangeFlag(std::string filename, int* octa_auto_range_flag);
		
	static int  m_DataType;

	uint8_t* m_struct_img;
	uint8_t* m_octa_mask_img;
	//uint8_t* m_struct_enface_img;
	std::vector<uint8_t> m_struct_enface_img;

	ProcessOCTA* m_ProcessOCTA;
	int m_AcqStepTotal = 1;
	int m_AcqStepTotal_EnfaceSM=1;
	int m_AcqStepNum = 1;
	int m_AcqStepNum_EnfaceSM=1;
	//struct_img


	bool isSnakeScan = false;

	static bool m_isOCTImgCorrection;
	float m_ImageRangeV=0;//图片电压区间大小
	static int m_octa_do_auto_range;
	OCTProcessParams* m_OCTProcessParamsCfg;
};

#endif
