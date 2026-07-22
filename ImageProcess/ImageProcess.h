#pragma once
#ifdef _WINDLL
#define ImageProcessDLL __declspec(dllexport) 
#else
#define ImageProcessDLL __declspec(dllimport) 
#endif
#include "string"

class ImageProcessDLL ImageProcess
{
	std::string m_strEndFileName;
public:

	//多次调用完成多文件到tiff的合并,不支持多线程
	//strOneFilePath == null ; 初始化
	//strFileName ！= null; 保存所有文件到strFileName
	ImageProcess(std::string  filePath);
	~ImageProcess() {};
	void MergeFilesByStep(const std::string& strOneFilePath, const std::string& strResFileName, unsigned int CompressionTag);
};

