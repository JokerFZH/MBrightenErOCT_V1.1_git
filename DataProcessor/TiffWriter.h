#pragma once

#ifndef _TIFFWRITER_H_
#define _TIFFWRITER_H_

#include <windows.h>
#include <WinBase.h>


#include <string>
using namespace std;
using namespace cv;
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include "../Common/Pubh/ThreadsPool.h"
#include "..\Common\Pubh\SemMgr.h"
#include "process.h"

//added by tao, 
namespace MagickTiff
{
	struct FileInfo
	{
		string strFileName;
		int width;
		int height;
        int widthOut = 0;//期望输出的图像宽度，0 ：输出为width
		unsigned char * data;
  	};
	class TiffWriter
	{
	public:
		TiffWriter(std::string filename);
		//TiffWriter(const TiffWriter&) = delete;
		//TiffWriter& operator=(const TiffWriter&) = delete;
		~TiffWriter();

		TiffWriter();
		//void setFileName(std::string filename) { this->filename = filename; };
		void write(string fileName, const unsigned char* buffer, int width, int height,int saveFlag);
		void write(const unsigned char* buffer, int width, int height);
		std::vector<Magick::Image>::iterator begin(){ return this->imageList.begin(); }
		std::vector<Magick::Image>::iterator end(){ return this->imageList.end(); }
		std::string get_filename(){ return this->filename; }
		void SetFileName(string &filePath) { this->filename = filePath; }
		void Dealloc_imageList();
		void SaveFile(int flag);
		static void SaveFileThread(void* pThis, void* pPara);
		ThreadsPool::Manage< FileInfo, 4> _filePool;

		cv::Mutex m_muxAddFiledata;
        int  widthOut = 0;
	private:
		
		std::string filename;
	public:
		std::map<string, FileInfo> _mapImageFileInfo;
		std::vector<Magick::Image> imageList;
	};
    void MagickTiff::TiffWriter::write(string fileName, const unsigned char* buffer, int width, int height, int saveFlag)
    {
        if (saveFlag == 0)
        {
            FileInfo info;
            info.width = width;
            info.height = height;
            info.widthOut = widthOut;
            info.strFileName = fileName;
            info.data = new unsigned char[width * height];
            //info.data = std::make_unique<unsigned char[]>(width * height);
            memcpy(info.data, buffer, width * height);
            _filePool.push(info);
        }
        else if (saveFlag == 1)
        {
            //Magick::Blob gray8Blob(buffer, width * height);
            //Magick::Geometry size(height, width);
            //Magick::Image gray8Image(gray8Blob, size, 8, "GRAY");
            //imageList.push_back(gray8Image);
            cv::AutoLock dd(m_muxAddFiledata);
            FileInfo info;
            info.width = width;
            info.height = height;
            info.strFileName = fileName;
            info.data = new unsigned char[width * height];
            memcpy(info.data, buffer, width * height);

            _mapImageFileInfo[fileName] = info;
            //LOG4CPLUS_INFO(_logger, "TiffWriter::write  " << _mapImageFileInfo.size() << " " << fileName);
            //LocalUnlock(this);
        }
        else
        {
            int stest = 70;
        }

        //将数据写于共享内存中
        int HeadLen = 256;
#ifdef _UNICODE_
#define PROCESS_NAME  L"OCTTOOL_MemoryShare"  //访问地址的标志，类似于字典中的key
#else
#define PROCESS_NAME  "OCTTOOL_MemoryShare"  //访问地址的标志，类似于字典中的key
#endif
        //打开共享的文件对象
        HANDLE hFileMap_Handle = OpenFileMapping(FILE_MAP_ALL_ACCESS, NULL, PROCESS_NAME);
        //判断句柄是否存在
        if (hFileMap_Handle == NULL)
        {
            return;
        }
        unsigned int period_split = fileName.find_last_of(".");
        unsigned int beg = fileName.find_last_of("\\");
        string r_name = fileName.substr(beg + 1, 4);
        unsigned long long num = stoul(r_name);
        LPVOID lpBase = MapViewOfFile(hFileMap_Handle, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        
        //异常情况
        int* head = (int*)lpBase;
        if (head[0] != height || head[1] != width || head[2] <= num)
        {
            UnmapViewOfFile(lpBase);
            CloseHandle(hFileMap_Handle);
            return;
        }

        memcpy((char*)lpBase + HeadLen + ((unsigned long long) width) * height * num, buffer, width * height);
        UnmapViewOfFile(lpBase);
        CloseHandle(hFileMap_Handle);
    }
    void readParam(const vector<int>& params, int key, int& value)
    {
        for (size_t i = 0; i + 1 < params.size(); i += 2)
            if (params[i] == key)
            {
                value = params[i + 1];
                break;
            }
    }

    bool writeLibTiff(string m_filename, const Mat& img, const vector<int>& params)
    {
        int channels = img.channels();
        int width = img.cols, height = img.rows;
        int depth = img.depth();

        int bitsPerChannel = -1;
        switch (depth)
        {
        case CV_8U:
        {
            bitsPerChannel = 8;
            break;
        }
        case CV_16U:
        {
            bitsPerChannel = 16;
            break;
        }
        default:
        {
            return false;
        }
        }

        const int bitsPerByte = 8;
        size_t fileStep = (width * channels * bitsPerChannel) / bitsPerByte;

        int rowsPerStrip = (int)((1 << 13) / fileStep);
        readParam(params, TIFFTAG_ROWSPERSTRIP, rowsPerStrip);

        if (rowsPerStrip < 1)
            rowsPerStrip = 1;

        if (rowsPerStrip > height)
            rowsPerStrip = height;


        // do NOT put "wb" as the mode, because the b means "big endian" mode, not "binary" mode.
        // http://www.remotesensing.org/libtiff/man/TIFFOpen.3tiff.html
        TIFF* pTiffHandle = TIFFOpen(m_filename.c_str(), "a");
        if (!pTiffHandle)
        {
            return false;
        }

        // defaults for now, maybe base them on params in the future
        int   compression = COMPRESSION_LZW;
        int   predictor = PREDICTOR_HORIZONTAL;

        readParam(params, TIFFTAG_COMPRESSION, compression);
        readParam(params, TIFFTAG_PREDICTOR, predictor);

        int   colorspace = channels > 1 ? PHOTOMETRIC_RGB : PHOTOMETRIC_MINISBLACK;

        if (!TIFFSetField(pTiffHandle, TIFFTAG_IMAGEWIDTH, width)
            || !TIFFSetField(pTiffHandle, TIFFTAG_IMAGELENGTH, height)
            || !TIFFSetField(pTiffHandle, TIFFTAG_BITSPERSAMPLE, bitsPerChannel)
            || !TIFFSetField(pTiffHandle, TIFFTAG_COMPRESSION, compression)
            || !TIFFSetField(pTiffHandle, TIFFTAG_PHOTOMETRIC, colorspace)
            || !TIFFSetField(pTiffHandle, TIFFTAG_SAMPLESPERPIXEL, channels)
            || !TIFFSetField(pTiffHandle, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG)
            //|| !TIFFSetField(pTiffHandle, TIFFTAG_ROWSPERSTRIP, rowsPerStrip)
            || !TIFFSetField(pTiffHandle, TIFFTAG_PREDICTOR, predictor)
            )
        {
            TIFFClose(pTiffHandle);
            return false;
        }

        // row buffer, because TIFFWriteScanline modifies the original data!
        size_t scanlineSize = TIFFScanlineSize(pTiffHandle);
        cv::AutoBuffer<uchar> _buffer(scanlineSize + 32);
        uchar* buffer = _buffer;
        if (!buffer)
        {
            TIFFClose(pTiffHandle);
            return false;
        }

        for (int y = 0; y < height; ++y)
        {
            switch (channels)
            {
            case 1:
            {
                memcpy(buffer, img.data + img.step * y, scanlineSize);
                break;
            }
            default:
            {
                TIFFClose(pTiffHandle);
                return false;
            }
            }

            int writeResult = TIFFWriteScanline(pTiffHandle, buffer, y, 0);
            if (writeResult != 1)
            {
                TIFFClose(pTiffHandle);
                return false;
            }
        }

        TIFFClose(pTiffHandle);
        return true;
    }
    bool writeLibTiff(string m_filename, string fileType, const std::vector<cv::Mat>& imgs, const vector<int>& params)
    {
        // do NOT put "wb" as the mode, because the b means "big endian" mode, not "binary" mode.
        // http://www.remotesensing.org/libtiff/man/TIFFOpen.3tiff.html
        TIFF* pTiffHandle = TIFFOpen(m_filename.c_str(), fileType.c_str());
        if (!pTiffHandle)
        {
            return false;
        }
        // defaults for now, maybe base them on params in the future
        int   compression = COMPRESSION_LZW;
        int   predictor = PREDICTOR_HORIZONTAL;

        readParam(params, TIFFTAG_COMPRESSION, compression);
        readParam(params, TIFFTAG_PREDICTOR, predictor);

        for (size_t i = 0; i < imgs.size(); i++)
        {
            Mat img = imgs[i];

            int channels = img.channels();
            int width = img.cols, height = img.rows;
            int depth = img.depth();

            int bitsPerChannel = -1;
            switch (depth)
            {
            case CV_8U:
            {
                bitsPerChannel = 8;
                break;
            }
            case CV_16U:
            {
                bitsPerChannel = 16;
                break;
            }
            default:
            {
                return false;
            }
            }

            const int bitsPerByte = 8;
            size_t fileStep = (width * channels * bitsPerChannel) / bitsPerByte;

            int rowsPerStrip = (int)((1 << 13) / fileStep);
            readParam(params, TIFFTAG_ROWSPERSTRIP, rowsPerStrip);

            if (rowsPerStrip < 1)
                rowsPerStrip = 1;

            if (rowsPerStrip > height)
                rowsPerStrip = height;

            int   colorspace = channels > 1 ? PHOTOMETRIC_RGB : PHOTOMETRIC_MINISBLACK;

            if (!TIFFSetField(pTiffHandle, TIFFTAG_IMAGEWIDTH, width)
                || !TIFFSetField(pTiffHandle, TIFFTAG_IMAGELENGTH, height)
                || !TIFFSetField(pTiffHandle, TIFFTAG_BITSPERSAMPLE, bitsPerChannel)
                || !TIFFSetField(pTiffHandle, TIFFTAG_COMPRESSION, compression)
                || !TIFFSetField(pTiffHandle, TIFFTAG_PHOTOMETRIC, colorspace)
                || !TIFFSetField(pTiffHandle, TIFFTAG_SAMPLESPERPIXEL, channels)
                || !TIFFSetField(pTiffHandle, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG)
                //|| !TIFFSetField(pTiffHandle, TIFFTAG_ROWSPERSTRIP, rowsPerStrip)
                || !TIFFSetField(pTiffHandle, TIFFTAG_PREDICTOR, predictor)
                )
            {
                TIFFClose(pTiffHandle);
                return false;
            }

            // row buffer, because TIFFWriteScanline modifies the original data!
            size_t scanlineSize = TIFFScanlineSize(pTiffHandle);
            AutoBuffer<uchar> _buffer(scanlineSize + 32);
            uchar* buffer = _buffer;
            if (!buffer)
            {
                TIFFClose(pTiffHandle);
                return false;
            }

            for (int y = 0; y < height; ++y)
            {
                switch (channels)
                {
                case 1:
                {
                    memcpy(buffer, img.data + img.step * y, scanlineSize);
                    break;
                }
                default:
                {
                    TIFFClose(pTiffHandle);
                    return false;
                }
                }

                int writeResult = TIFFWriteScanline(pTiffHandle, buffer, y, 0);
                if (writeResult != 1)
                {
                    TIFFClose(pTiffHandle);
                    return false;
                }
            }
            TIFFWriteDirectory(pTiffHandle);
        }
        TIFFClose(pTiffHandle);
        return true;
    }


    TiffWriter::TiffWriter(std::string filename) : filename(filename)
    {
        Magick::InitializeMagick(NULL);
    }

    // for example for a 8 bit gray image buffer
    void TiffWriter::write(const unsigned char* buffer, int width, int height)
    {
        Magick::Blob gray8Blob(buffer, width * height);
        Magick::Geometry size(height, width);
        Magick::Image gray8Image(gray8Blob, size, 8, "GRAY");
        imageList.push_back(gray8Image);
    }
    void TiffWriter::Dealloc_imageList()
    {
        if (imageList.size() != 0)
        {
            imageList.swap(std::vector<Magick::Image>());
        }
        _mapImageFileInfo.swap(map<string, FileInfo>());
    }
    TiffWriter::~TiffWriter()
    {
        ;//Magick::writeImages(imageList.begin(), imageList.end(), filename);
    }
    TiffWriter::TiffWriter()
    {
        _filePool.RegProcessFun(TiffWriter::SaveFileThread, this);
    };

    void TiffWriter::SaveFileThread(void* pThis, void* pPara)
    {
        TiffWriter* obj = (TiffWriter*)pThis;
        FileInfo* _para = (FileInfo*)pPara;
        int width = _para->width;
        int height = _para->height;
        int widthOut = _para->widthOut;

        cv::Mat  imData(width, height, CV_8U, _para->data);
        cv::Mat dst;
        if (widthOut != 0)
        {
            cv::Size sz(widthOut, width);
            cv::resize(imData, dst, sz);
        }
        else
        {
            dst = imData;
        }
        //cv::imwrite(_para->strFileName.c_str(), imData);
        vector<int> para;
        para.push_back(TIFFTAG_COMPRESSION);//TIFFTAG_COMPRESSION, COMPRESSION_NONE); 
        para.push_back(COMPRESSION_LZW);
        //cv::imwrite(_para->strFileName.c_str(), imData, para);
        cv::imwrite(_para->strFileName.c_str(), dst, para);
        if (_para->data) {
            delete(_para->data);
            _para->data = NULL;
        }
    }


    void TiffWriter::SaveFile(int flag)
    {
        try
        {
            //Magick::writeImages(this->begin(), this->end(), this->get_filename());
            imageList.clear();
            std::vector<cv::Mat> imgs;

            for (auto iter_String = _mapImageFileInfo.cbegin(); iter_String != _mapImageFileInfo.cend(); iter_String++)
            {
                FileInfo _para = iter_String->second;
                int width = _para.width;
                int height = _para.height;
                cv::Mat  imData(width, height, CV_8U, _para.data);
                imgs.emplace_back(imData);
            }
            string fileType = "w";
            if ((flag & 0x1008) == 0x1008)
            {
                fileType = "w8";
            }
            vector<int> para;
            writeLibTiff(filename, fileType, imgs, para);

        }
        catch (exception ex)
        {
            int dd = 90;
        }
    }
}
#endif