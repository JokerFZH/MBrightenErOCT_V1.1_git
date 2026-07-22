#include "ImageProcess.h"
#include "map"
#include "tiff.h"
#include "tiff.h"
#include "tiffio.h"

#include <io.h>  
using namespace std;

ImageProcess::ImageProcess(std::string  filePath)
{
	m_strEndFileName = filePath;
}

void ImageProcess::MergeFilesByStep(const std::string& strOneFilePath, const std::string& strResFileName, unsigned int CompressionTag)

//void octui::ImageQuality::MergeFilesByStepBigTiff(std::string strOneFilePath, std::string strResFileName)
{
	static map<string, TIFF*> endTiff;

	//初始化
	if (strOneFilePath.length() == 4 && strOneFilePath.compare("init") == 0)// && (strResFileName.length() == 0))
	{
		//*_outiff = TIFFOpen(strResFileName.c_str(), "w8");//bigtiff
		endTiff[m_strEndFileName] = TIFFOpen(strResFileName.c_str(), "w");//bigtiff
		//m_outTiff.push_back(outiff);
		return;
	}
	if (endTiff[m_strEndFileName] == NULL) return;
	TIFF* outiff = endTiff[m_strEndFileName];
	if (outiff == NULL) return;
	//写入文件
	if (strOneFilePath.length() != 0)
	{

		TIFF* oneTiff = TIFFOpen(strOneFilePath.c_str(), "r");
		if (oneTiff == NULL) throw "file read error+" + strOneFilePath;
		tsize_t stripSize;
		uint32  imageOffset, result;
		int     stripMax, stripCount;
		uint32 width, height;
		uint16 bitspersample = 1;
		uint16 samplesperpixel = 1;
		uint16 compession = 1;

		//获取源文件的配置信息
		TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);                // 图片得到宽度
		TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);              // 图片得到高度
		TIFFGetField(oneTiff, TIFFTAG_SAMPLESPERPIXEL, &samplesperpixel); // bits per channel (sample) 每个通道（样本）（1bit或者8bit）
		TIFFGetField(oneTiff, TIFFTAG_BITSPERSAMPLE, &bitspersample);     // samples per pixel 每像素采样（1通道或者3通道）

		tsize_t  bufferSize;
		stripSize = TIFFStripSize(oneTiff);
		stripMax = TIFFNumberOfStrips(oneTiff);
		bufferSize = TIFFNumberOfStrips(oneTiff) * stripSize;

		char* buffer;
		if ((buffer = (char*)malloc(bufferSize)) == NULL)
		{
			return;
		}

		imageOffset = 0;
		for (stripCount = 0; stripCount < stripMax; stripCount++)
		{
			if ((result = TIFFReadEncodedStrip(oneTiff, stripCount, buffer + imageOffset, stripSize)) == -1)  //获取此页面数据
			{
				free(buffer);
				return;
			}
			imageOffset += result;
		}
		//TIFFSetField(outiff, TIFFTAG_PAGENUMBER, nTotalFrame);                           //页面数
		//TIFFSetField(outiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);

		//TIFFSetField(outiff, TIFFTAG_BITSPERSAMPLE, 8);
		//TIFFSetField(outiff, TIFFTAG_SAMPLESPERPIXEL, 1);
		TIFFSetField(outiff, TIFFTAG_COMPRESSION, CompressionTag);       //压缩格式 COMPRESSION_LZW

		TIFFSetField(outiff, TIFFTAG_IMAGEWIDTH, width);
		TIFFSetField(outiff, TIFFTAG_IMAGELENGTH, height);
		TIFFSetField(outiff, TIFFTAG_BITSPERSAMPLE, bitspersample);
		TIFFSetField(outiff, TIFFTAG_SAMPLESPERPIXEL, samplesperpixel);
		TIFFSetField(outiff, TIFFTAG_ROWSPERSTRIP, height);
		TIFFSetField(outiff, TIFFTAG_ORIENTATION, (int)ORIENTATION_TOPLEFT);
		TIFFSetField(outiff, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_MINISBLACK);

		TIFFSetField(outiff, TIFFTAG_FILLORDER, FILLORDER_MSB2LSB);
		TIFFSetField(outiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
		TIFFSetField(outiff, TIFFTAG_XRESOLUTION, 1);                //像素分辨率-X
		TIFFSetField(outiff, TIFFTAG_YRESOLUTION, 1);                //像素分辨率-Y
		TIFFSetField(outiff, TIFFTAG_RESOLUTIONUNIT, RESUNIT_INCH);

		TIFFWriteEncodedStrip(outiff, 0, buffer, bufferSize);                   //写文件
		TIFFWriteDirectory(outiff);

		free(buffer);
		TIFFClose(oneTiff);
	}
	if (strResFileName.length() != 0)
	{
		TIFFClose(endTiff[m_strEndFileName]);
		endTiff[m_strEndFileName] = NULL;
		endTiff.erase(m_strEndFileName);
	}
}