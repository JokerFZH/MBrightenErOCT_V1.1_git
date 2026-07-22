#pragma once

#ifndef __DATA_BUFFER__H__
#define __DATA_BUFFER__H__


#ifdef DATABUFFER_EXPORTS
#define DATABUFFERDLL __declspec(dllexport) 
#else
#define DATABUFFERDLL __declspec(dllimport) 
#endif


#include <vector>
#include <iostream>
#include <fstream>
#include "common.h"
#include "omp.h"
#include "time.h"
using namespace std;
#define uint16_t unsigned short



// class to contain the data
class  DataBuffer
{
private:
	//static uInt_32 m_uiInstanceCounter;

	//0 :default 
	//1 :Acqiris  board type   (X+32768)/10
	//2 :ATS7371
	int m_DataType;

	unsigned long long m_ulSampleAcquired;

	unsigned long long m_uiNumPixels;
	unsigned long long m_uiNumAscan;
	unsigned long long m_uiNumBscan;
	unsigned long long m_uiNumBscanTotalRepeat;

	//已经获取数据的帧数  最大为    m_uiNumBscan * uiNumBscanTotalRepeat
	unsigned long long m_uiIndeFrame;

	unsigned long long m_uiPackageSize;

	bool  m_bSuccess;
	clock_t m_clk;//获取的时间
	uint16_t* m_vBuffer;
	unsigned long long m_lBufferSize;
	//uint16_t* m_vBufferOneFrame;
	string m_strScanMode;

	//std::vector<uint16_t> m_vBuffer; // size: m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * (uiNumBscanTotalRepeat * m_uiNumBscanRepeat)
	//std::vector<uint16_t> m_vBufferOneFrame;
public:
	//    DataBuffer(size_t size);
	   // DataBuffer(uInt_32 numPixels, uInt_32 numAscan, uInt_32 numBscan, uInt_32 uiNumBscanTotalRepeat, uInt_32 uiPackageSize);
	   // ~DataBuffer();
	   // void Init(uInt_32 numPixels, uInt_32 numAscan, uInt_32 numBscan, uInt_32 uiNumBscanTotalRepeat, uInt_32 uiPackageSize);
	//   const size_t getSize();
	//   bool bufferCopyIn(unsigned short* pMemory, size_t numSamples);
	   //bool bufferCopyInAdd(unsigned short* pMemory, size_t numSamples,int step = 1);
	//   const bool bufferCopyOut(short* pMemory, size_t starIdx, size_t numSamples);
	   // void print_buf();
	   // std::vector<unsigned short> getFrameData();
	   //size_t getFrameDataLen();
	   // void copyFrameData(std::vector<unsigned short> &data);

	unsigned long long  PicHight() { return   m_uiNumPixels; };

	unsigned long long  PicTotalFrame() { return   m_uiNumBscan * m_uiNumBscanTotalRepeat; };

	//全部数据
	unsigned long long  PicWidth() { return m_uiNumAscan* m_uiNumBscan* m_uiNumBscanTotalRepeat; };
	
    //一张图片
	unsigned long      PicWidthOnePic() { return m_uiNumAscan; };

	void setBoardType(string type) { 
		if (type == "Acqiris") {
			m_DataType = 1;
		}
		else if (type == "ATS7371"){
			m_DataType = 2;
		}
		else
		{
			m_DataType = 0;
		}

	}
	const size_t getSize() { return m_lBufferSize;/* m_vBuffer.size();*/ }

	void scanMode(string strScanMode) {
		m_strScanMode = strScanMode;
	};
	string ScanMode() {
		return m_strScanMode;
	}

	   //拷贝新的数据
	void InitLen()
	{
		m_uiIndeFrame = 0;
		m_clk = clock();
	}
	int GetFramesNum()
	{
		return m_uiIndeFrame;
	}
	void AddFramesNum(int num = 1)
	{
		m_uiIndeFrame +=num;
	}
	void SetIndexFrame(int frameNum)
	{
		m_uiIndeFrame = frameNum;
	}
	void setData(DataBuffer& data)//赋值运算符
	{
		if (this != &data)
		{

			//if (this->m_vBuffer.size() !=0) this->m_vBuffer.swap(std::vector<uint16_t>());
			//m_vBuffer = data.m_vBuffer;

			if (m_vBuffer != NULL) { delete[] m_vBuffer; m_vBuffer = NULL; }
			m_vBuffer = new uint16_t[data.getSize()];
			memcpy(m_vBuffer, data.getFrameData(), data.getSize() * sizeof(uint16_t));
			m_clk = data.getClock();
		}
	}

	//获取采集到的原始数据
	uint16_t * GetOriginalDataPoint()
	{
		return  &m_vBuffer[0];
	}
	//不同采集卡采集的数据格式不一致，需进行转换为统一的数据格式。uint16_t 
	//为保证获取采集卡的数据的效率，数据转换统一在数据处理时转换，不在获取采集数据时处理
	uint16_t * GetTranDataPoint(std::vector<uint16_t>& buffer, int iFrameIndex, int iFrameStep)
	{
		if (iFrameIndex + iFrameStep - 1 < m_uiNumBscan* m_uiNumBscanTotalRepeat)
		{
			long long  len = m_uiNumPixels * m_uiNumAscan * iFrameStep;
			buffer.resize(len);
			memcpy(&buffer[0], &m_vBuffer[m_uiNumPixels * m_uiNumAscan  * iFrameIndex], sizeof(uint16_t)*len);
			
			//效率提升在Bcgr 的   ProcessorApi::processBg函数中处理
			return  &buffer[0];
		}
		else
		{
			return NULL;
		}
	}
	void Success(bool isSuccess) { m_bSuccess = isSuccess; if (!isSuccess)m_uiIndeFrame = 0; };
	bool Success() { return m_bSuccess; };
	DataBuffer() {
		m_vBuffer = NULL;
		//m_vBufferOneFrame = NULL;
		m_lBufferSize = 0;
		//m_vBuffer.resize(size);
		m_uiIndeFrame = -1;
		m_uiPackageSize = 0;
		m_bSuccess = false;
		m_DataType = 1;
	};
	DataBuffer(size_t size)
	{
		m_vBuffer = NULL;
		//m_vBufferOneFrame = NULL;
		m_lBufferSize = 0;
		//m_vBuffer.resize(size);
		m_uiIndeFrame = -1;
		m_uiPackageSize = 0;
		m_bSuccess = true;
		m_DataType = 1;
	}

	DataBuffer(uInt_32 numPixels, uInt_32 numAscan, uInt_32 numBscan, uInt_32 uiNumBscanTotalRepeat, uInt_32 uiPackageSize)
	{
		m_vBuffer = NULL;
		//m_vBufferOneFrame = NULL;
		m_lBufferSize = 0;
		//cout << " uiNumBscanTotalRepeat " << uiNumBscanTotalRepeat << endl;
		m_uiNumPixels = numPixels;
		m_uiNumAscan = numAscan;
		m_uiNumBscan = numBscan;
		m_uiNumBscanTotalRepeat = uiNumBscanTotalRepeat;
		m_ulSampleAcquired = 0;
		
		//m_vBuffer.resize(m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * uiNumBscanTotalRepeat);
		m_lBufferSize = m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * uiNumBscanTotalRepeat;
		m_vBuffer = new uint16_t[m_lBufferSize];
		
		m_uiIndeFrame = 0;

		m_uiPackageSize = uiPackageSize;
		m_bSuccess = true;
		m_DataType = 1;
		//std::cout << "buffer size:" << m_vBuffer.size() << std::endl;
	}

	void Init(uInt_32 numPixels, uInt_32 numAscan, uInt_32 numBscan, uInt_32 uiNumBscanTotalRepeat, uInt_32 uiPackageSize)
	{
		m_uiNumPixels = numPixels;
		m_uiNumAscan = numAscan;
		m_uiNumBscan = numBscan;
		m_uiNumBscanTotalRepeat = uiNumBscanTotalRepeat;
		m_ulSampleAcquired = 0;



		if (m_lBufferSize != m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * uiNumBscanTotalRepeat)
		{
			m_lBufferSize = m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * uiNumBscanTotalRepeat;
			if (m_vBuffer != NULL) { delete[] m_vBuffer; m_vBuffer = NULL; }
			m_vBuffer = new uint16_t[m_lBufferSize];
		}

		//if (m_vBuffer.size() != m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * m_uiNumBscanTotalRepeat)
		//{
		//	//cslong  升级vs
		//	m_vBuffer.clear();
		//	//m_vBuffer.swap(std::vector<uint16_t>());
		//	m_vBuffer.resize(m_uiNumPixels * m_uiNumAscan * m_uiNumBscan * m_uiNumBscanTotalRepeat);
		//}

		//if (m_vBufferOneFrame.size() != m_uiNumPixels * m_uiNumAscan *  m_uiNumBscanTotalRepeat * 8)
		//{
		//	//cslong  升级vs
		//	m_vBufferOneFrame.clear();
		//	//m_vBufferOneFrame.swap(std::vector<uint16_t>());
		//	m_vBufferOneFrame.resize(m_uiNumPixels * m_uiNumAscan *  m_uiNumBscanTotalRepeat * 8);
		//}
		//long long len = m_uiNumPixels * m_uiNumAscan *  m_uiNumBscanTotalRepeat * 8;
		//if (m_vBufferOneFrame != NULL) { delete[] m_vBufferOneFrame; m_vBufferOneFrame = NULL; }
		//m_vBufferOneFrame = new uint16_t[len];

		m_uiIndeFrame = 0;

		m_uiPackageSize = m_uiPackageSize;
		m_bSuccess = true;
		m_clk = clock();
	}
	~DataBuffer()
	{
		if (m_vBuffer != NULL) { delete[] m_vBuffer; m_vBuffer = NULL; }
		//if (m_vBufferOneFrame != NULL) { delete[] m_vBufferOneFrame; m_vBufferOneFrame = NULL; }

		//m_vBuffer.swap(std::vector<uint16_t>());
		//m_vBufferOneFrame.swap(std::vector<uint16_t>());
	}

	//pMemory中的深度数据大于NumPixels，仅取NumPixels个
	//totalPointPixels   z轴深度数据大小
	bool bufferCopyInAddEx(uint16_t* pMemory, size_t numSamples, int FrameNum, int totalPointPixels)
	{
		if (m_uiIndeFrame * m_uiNumPixels * m_uiNumAscan + numSamples > m_lBufferSize)
		{
			return false;
		}
		if (m_uiIndeFrame >= m_uiNumBscan * m_uiNumBscanTotalRepeat)
		{
			return false;
		}

		for (int i = 0; i < FrameNum; ++i)
		{
			memcpy(&m_vBuffer[m_uiIndeFrame * m_uiNumPixels * m_uiNumAscan], pMemory + i * totalPointPixels, sizeof(uint16_t) * m_uiNumPixels * m_uiNumAscan);
			m_uiIndeFrame++;
		}
		//m_uiIndeFrame += FrameNum;
		return true;
	}


	//一次可以增加多张图片数据（多Bscan），数据大小 m_uiNumPixels * m_uiNumAscan 
	bool bufferCopyInAdd(uint16_t* pMemory, size_t numSamples, int FrameNum=1)
	{
		if (m_uiIndeFrame*m_uiNumPixels * m_uiNumAscan + numSamples > m_lBufferSize)
		{
			return false;
		}
		if (m_uiIndeFrame >= m_uiNumBscan * m_uiNumBscanTotalRepeat)
		{
			return false;
		}

		//一帧一帧的增加  ：帧 逻辑概论，一张切图
		if (FrameNum == 1)
		{
			memcpy(&m_vBuffer[m_uiIndeFrame * m_uiNumPixels * m_uiNumAscan], pMemory, sizeof(uint16_t) * numSamples);
		}
		else//一包一包的增加 ，一包有多个帧
		{
			memcpy(&m_vBuffer[m_uiIndeFrame * m_uiNumPixels * m_uiNumAscan], pMemory, sizeof(uint16_t) * numSamples);
		}
		m_uiIndeFrame += FrameNum;
		return true;
	}


	// copy the data from DAQ card to m_vBuffer
	bool bufferCopyIn(unsigned short* pMemory, size_t numSamples)
	{
		if (numSamples > m_lBufferSize) { return false; }
		size_t numAvailable = m_lBufferSize - m_ulSampleAcquired;
		if (numSamples > numAvailable) { return false; }

		//debug @Tao
		std::cout << __FUNCTION__ << "	numSamples:	" << numSamples;

		memcpy(&m_vBuffer[0], pMemory, sizeof(unsigned short)*numSamples);
		m_ulSampleAcquired = numSamples;
		return true;
	}

	// copy the data from m_vBuffer to destination pMemory
	const bool bufferCopyOut(short* pMemory, size_t starIdx, size_t numSamples)
	{
		if (starIdx + numSamples > m_ulSampleAcquired) { return false; }
		memcpy(pMemory, &m_vBuffer[starIdx], sizeof(short)*numSamples);
		return true;
	}

	// print the buf size or save the data if you want
	void print_buf()
	{

		//save_buf("E:\\test\\raw_data.txt");
	}

	void TranData()
	{
		if (m_DataType == 1)
		{
			if (m_vBuffer == NULL) return;
			omp_set_dynamic(0); //disable dynamic thread team size
			omp_set_num_threads(4); // fix the number of threads to 6
#pragma omp parallel  for
			for (int i = 0; i < m_lBufferSize; ++i)
			{
				m_vBuffer[i] = ((int16_t)m_vBuffer[i] + 32768)>>2;//
			}
		}
		else if (m_DataType == 2)
		{
			if (m_vBuffer == NULL) return;
			omp_set_dynamic(0); //disable dynamic thread team size
			omp_set_num_threads(4); // fix the number of threads to 6
#pragma omp parallel  for
			for (int i = 0; i < m_lBufferSize; ++i)
			{
				m_vBuffer[i] = m_vBuffer[i] >> 4;
			}
		}
	}

	// save the data to "file".txt in the disk
	//void DataBuffer::save_buf(std::string file)
	//{
		//std::ofstream myfile;
		//myfile.open (file);
		//std::string data = "";
		//for(int i = 0; i< m_vBuffer.size(); i++){
		//	if(i%1024==0 && i != 0)
		//	{
		//		data += '\n';
		//	}
		//	data += to_string(m_vBuffer.at(i)) + '\t';
		//}
		//myfile << data;
		//myfile.close();
	//}

	//// get the acquired data
	//std::vector<unsigned short>  DataBuffer::getFrameData()
	//{
	//	return  m_vBuffer;
	//}

	unsigned short *  getFrameData()
	{
		return  m_vBuffer;
	}
	unsigned short* getAvailableAddr()
	{
		return &m_vBuffer[m_uiIndeFrame * m_uiNumPixels * m_uiNumAscan];
	}

	void copyFrameData(std::vector<unsigned short> &data)
	{
		data.resize(m_lBufferSize);
		memcpy(&data[0], m_vBuffer, sizeof(unsigned short)*m_lBufferSize);
		//data.swap(m_vBuffer);
	}

	clock_t getClock() { return m_clk; }
};

#endif