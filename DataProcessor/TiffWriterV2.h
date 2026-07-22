#pragma once
#ifndef _TIFFWRITERV2_H_
#define _TIFFWRITERV2_H_
#include <string>

#include "tiff.h"
#include "tiffio.h"
#include <Magick++.h>

namespace Tiff
{
	class TiffWriterV2
	{
	public:
		TiffWriterV2(std::string filename);
		~TiffWriterV2();

		void setFileName(std::string filename) { this->filename = filename; };

		void write(const unsigned char* buffer, int width, int height);
		std::string get_filename() { return this->filename; }
		void Dealloc_imageList();
	private:
		TIFF* tiffOut ;
		std::string filename;
	};

	TiffWriterV2::TiffWriterV2(std::string filename) : filename(filename)
	{
		tiffOut = TIFFOpen(filename.c_str(), "w");
	}

	// for example for a 8 bit gray image buffer
	void TiffWriterV2::write(const unsigned char* buffer, int width, int height)
	{
		tsize_t stripSize = width * height;

		uint16 bitspersample = 1;
		uint16 samplesperpixel = 1;

		TIFFSetField(tiffOut, TIFFTAG_IMAGEWIDTH, width);
		TIFFSetField(tiffOut, TIFFTAG_IMAGELENGTH, height);
		TIFFSetField(tiffOut, TIFFTAG_BITSPERSAMPLE, bitspersample);
		TIFFSetField(tiffOut, TIFFTAG_SAMPLESPERPIXEL, samplesperpixel);
		TIFFSetField(tiffOut, TIFFTAG_ROWSPERSTRIP, height);
		TIFFSetField(tiffOut, TIFFTAG_ORIENTATION, (int)ORIENTATION_TOPLEFT);
		TIFFSetField(tiffOut, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_MINISBLACK);

		TIFFSetField(tiffOut, TIFFTAG_FILLORDER, FILLORDER_MSB2LSB);
		TIFFSetField(tiffOut, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
		TIFFSetField(tiffOut, TIFFTAG_XRESOLUTION, 1);                //像素分辨率-X
		TIFFSetField(tiffOut, TIFFTAG_YRESOLUTION, 1);                //像素分辨率-Y
		TIFFSetField(tiffOut, TIFFTAG_RESOLUTIONUNIT, RESUNIT_INCH);
		
		//for (int y= 0; y < height; ++y)
		//{
		//	TIFFWriteScanline(tiffOut, (void *)(buffer+y* width), y, 0);
		//}

		TIFFWriteEncodedStrip(tiffOut, 0, (void *)buffer, stripSize);                   //写文件
		TIFFWriteDirectory(tiffOut);
	}
	void TiffWriterV2::Dealloc_imageList()
	{
		if (tiffOut != NULL)
		{
			TIFFClose(tiffOut);
			tiffOut = NULL;
		}
	}
	TiffWriterV2::~TiffWriterV2()
	{
		if (tiffOut != NULL)
		{
			TIFFClose(tiffOut);
			tiffOut = NULL;
		}
	}
}

#endif