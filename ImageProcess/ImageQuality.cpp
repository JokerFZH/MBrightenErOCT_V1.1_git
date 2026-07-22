#include "ImageQuality.h"
//#include <Magick++.h>
#include <stdexcept>
#include <string>
#include <algorithm>

#include "tiff.h"
#include "tiffio.h"

#include <io.h>  
#include <fstream>  
#include <string>
#include <vector>  
#include <iostream>
#include <numeric>

#include <opencv2/opencv.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui.hpp>
using namespace std;
using namespace cv;

ImageQualityResult::ImageQualityResult()
{
	this->bright_dist = 0;
	this->dark_dist = 0;
	this->img_result_flag = -1;
	this->sample_rate = 0;
	this->sharpness = 0;
}

ImageQuality::ImageQuality()
{
	//this->img_quality_result = new ImageQualityResult();
	this->img_quality_result = nullptr;

//	_outiff = new  TIFF();
}
ImageQuality::~ImageQuality()
{
}
ImageQuality::ImageQuality(string &str)
{
	m_strEndFileName = str;
}


void ImageQuality::init(float sample, float sharpness, float intensity) {
	this->sample = sample;
	this->sharpness = sharpness;
	this->intensity = intensity;
}

// reset the standard for image quality
void ImageQuality::reset(float sample = 0.5, float sharpness = 50, float intensity = 0.08)
{
	this->init(sample, sharpness, intensity);
}

ImageQualityResult* ImageQuality::image_quality(std::string & path) {
	try {
		if (this->img_quality_result != nullptr)
		{
			delete this->img_quality_result;
		}
		this->img_quality_result = new ImageQualityResult();
		im_crop(path);
		if (this->img_quality_result->img_result_flag == LowSampleRate) {
			this->img_quality_result->bright_dist = 0;
			this->img_quality_result->dark_dist = 0;
			this->img_quality_result->sharpness = 0;
			this->img_quality_result->sample_rate = 0;
		}
		else {
			sample_intensity_hist();
			sample_sharpness();
			if (this->img_quality_result->sample_rate < this->sample) {
				this->img_quality_result->img_result_flag = LowSampleRate;
			}
			else if (this->img_quality_result->bright_dist>this->intensity) {
				this->img_quality_result->img_result_flag = ImageTooBright;
			}
			else if (this->img_quality_result->dark_dist>this->intensity) {
				this->img_quality_result->img_result_flag = ImageTooDark;
			}
			else if (this->img_quality_result->sharpness<this->sharpness) {
				this->img_quality_result->img_result_flag = LowSharpness;
			}
			else {
				this->img_quality_result->img_result_flag = HighQuality;
			}
		}
		return this->img_quality_result;
	}
	catch (std::exception& e) {
		throw std::invalid_argument(e.what());
	}
}


ImageQualityResult* ImageQuality::image_quality(std::string& path, int frame)
{
	return NULL;
	//try
	//{
	//	std::fstream _file;
	//	_file.open(path, std::ios::in);
	//	if (!_file) {
	//		throw std::invalid_argument("Image doesn't exist");
	//	}
	//	if (this->img_quality_result != nullptr)
	//	{
	//		delete this->img_quality_result;
	//	}
	//	this->img_quality_result = new ImageQualityResult();
	//	Magick::Image magick_image;
	//	magick_image.read(path + "[" + std::to_string(static_cast<long long>(frame)) + "]");
	//	Magick::Blob blob;
	//	magick_image.write(&blob);
	//	cv::Mat raw_image(magick_image.rows(), magick_image.columns(), CV_8UC1);
	//	//cv::Mat(magick_image.rows(), magick_image.columns(), (void *)blob.data());
	//	//image.write(0, 0, w, h, "BGR", Magick::CharPixel, opencvImage.data);
	//	std::memcpy(raw_image.data, blob.data(), magick_image.rows()*magick_image.columns());
	//	im_crop(raw_image);
	//	if (this->img_quality_result->img_result_flag == LowSampleRate) {
	//		this->img_quality_result->bright_dist = 0;
	//		this->img_quality_result->dark_dist = 0;
	//		this->img_quality_result->sharpness = 0;
	//		this->img_quality_result->sample_rate = 0;
	//	}
	//	else {
	//		sample_intensity_hist();
	//		sample_sharpness();
	//		if (this->img_quality_result->sample_rate < this->sample) {
	//			this->img_quality_result->img_result_flag = LowSampleRate;
	//		}
	//		else if (this->img_quality_result->bright_dist>this->intensity) {
	//			this->img_quality_result->img_result_flag = ImageTooBright;
	//		}
	//		else if (this->img_quality_result->dark_dist>this->intensity) {
	//			this->img_quality_result->img_result_flag = ImageTooDark;
	//		}
	//		else if (this->img_quality_result->sharpness<this->sharpness) {
	//			this->img_quality_result->img_result_flag = LowSharpness;
	//		}
	//		else {
	//			this->img_quality_result->img_result_flag = HighQuality;
	//		}
	//	}
	//	return this->img_quality_result;
	//}
	//catch (const std::exception& e)
	//{
	//	throw e.what();
	//}
}

//void ImageQuality::im_crop(cv::Mat image)
//{
//	//std::vector<float> row_avg_intensity;
//	//int crop_start = 0;
//	//int crop_end = 0;
//	//for (int ix = 0; ix < image.rows; ix++) {
//	//	int row_sum_intensity = 0;
//	//	for (int iy = 0; iy < image.cols; iy++) {
//	//		row_sum_intensity += (int)image.at<uchar>(ix, iy);
//	//	}
//	//	row_avg_intensity.push_back(row_sum_intensity / (float)image.cols);
//	//}
//	////find crop strat
//	//for (int row = 0; row < image.rows - 5; row++) {
//	//	bool start_find = true;
//	//	for (int sub_row = row; sub_row < row + 5; sub_row++) {
//	//		if (row_avg_intensity[sub_row] < 50) {
//	//			start_find = false;
//	//			break;
//	//		}
//	//	}
//	//	if (start_find) {
//	//		crop_start = row;
//	//		break;
//	//	}
//	//}
//	////find crop end
//	//for (int row = image.rows; row > 5; row--) {
//	//	bool end_find = true;
//	//	for (int sub_row = row; sub_row > row - 5; sub_row--) {
//	//		if (row_avg_intensity[sub_row] < 50) {
//	//			end_find = false;
//	//			break;
//	//		}
//	//	}
//	//	if (end_find) {
//	//		crop_end = row;
//	//		break;
//	//	}
//	//}
//	////cout << (crop_end - crop_start) / float(image.rows) << endl;
//	//if (crop_end == 0 && crop_start == 0) {
//	//	this->img_quality_result->img_result_flag = LowSampleRate;
//	//	return;
//	//}
//	//img_quality_result->sample_rate = (crop_end - crop_start) / float(image.rows);
//	//this->sample_crop = image(cv::Rect(0, crop_start, image.cols, crop_end - crop_start));
//}

void ImageQuality::im_crop(std::string path) {
	//std::fstream _file;
	//_file.open(path, std::ios::in);
	//if (!_file) {
	//	throw std::invalid_argument("Image doesn't exist");
	//}
	//cv::Mat image = cv::imread(path);
	//std::vector<float> row_avg_intensity;
	//int crop_start = 0;
	//int crop_end = 0;
	//for (int ix = 0; ix < image.rows; ix++) {
	//	int row_sum_intensity = 0;
	//	for (int iy = 0; iy < image.cols; iy++) {
	//		row_sum_intensity += (int)image.at<uchar>(ix, iy);
	//	}
	//	row_avg_intensity.push_back(row_sum_intensity / (float)image.cols);
	//}
	////find crop strat
	//for (int row = 0; row < image.rows - 5; row++) {
	//	bool start_find = true;
	//	for (int sub_row = row; sub_row < row + 5; sub_row++) {
	//		if (row_avg_intensity[sub_row] < 50) {
	//			start_find = false;
	//			break;
	//		}
	//	}
	//	if (start_find) {
	//		crop_start = row;
	//		break;
	//	}
	//}
	////find crop end
	//for (int row = image.rows; row > 5; row--) {
	//	bool end_find = true;
	//	for (int sub_row = row; sub_row > row - 5; sub_row--) {
	//		if (row_avg_intensity[sub_row] < 50) {
	//			end_find = false;
	//			break;
	//		}
	//	}
	//	if (end_find) {
	//		crop_end = row;
	//		break;
	//	}
	//}
	////cout << (crop_end - crop_start) / float(image.rows) << endl;
	//if (crop_end == 0 && crop_start == 0) {
	//	this->img_quality_result->img_result_flag = LowSampleRate;
	//	return;
	//}
	//img_quality_result->sample_rate = (crop_end - crop_start) / float(image.rows);
	//this->sample_crop = image(cv::Rect(0, crop_start, image.cols, crop_end - crop_start));
}

//sample intensity distribution
void ImageQuality::sample_intensity_hist() {
	//int bright_num = 0, dark_num = 0;
	//for (int ix = 0; ix < this->sample_crop.rows; ix++) {
	//	for (int iy = 0; iy < this->sample_crop.cols; iy++) {
	//		if ((int)this->sample_crop.at<uchar>(ix, iy) > 250) {
	//			bright_num++;
	//		}
	//		if ((int)this->sample_crop.at<uchar>(ix, iy) < 10) {
	//			dark_num++;
	//		}
	//	}
	//}
	//float bright_dis = (float)bright_num / ((this->sample_crop.cols + 1)*(this->sample_crop.rows + 1));
	//float dark_dis = (float)dark_num / ((this->sample_crop.cols + 1)*(this->sample_crop.rows + 1));
	//img_quality_result->bright_dist = bright_dis;
	//img_quality_result->dark_dist = dark_dis;
	/*
	if (bright_dis > this->intensity) {
		//image is too bright
		//std::cout << "Low Quality: Too bright" << std::endl;
		img_quality_result->img_result_flag = ImageTooBright;
		return sample_sharpness();
		//return ImageTooBright;
	}
	else if (dark_dis > this->intensity) {
		//std::cout << "Low Quality: Too dark" << std::endl;
		img_quality_result->img_result_flag = ImageTooDark;
		return sample_sharpness();
		//return ImageTooDark;
	}
	else {
		return sample_sharpness();
	}
	//return NonDefine;
	*/
}

//sanple sharpness
void ImageQuality::sample_sharpness() {
	//float sample_sharpness = 0.0;
	//std::vector<std::vector <float>> x_gradient;
	//std::vector<std::vector <float>> y_gradient;
	//for (int i = 0; i < this->sample_crop.rows; i++) {
	//	x_gradient.push_back(std::vector<float>(this->sample_crop.cols));
	//	y_gradient.push_back(std::vector<float>(this->sample_crop.cols));
	//}
	//for (int ix = 0; ix < this->sample_crop.rows; ix++) {
	//	for (int iy = 0; iy < this->sample_crop.cols; iy++) {
	//		if (ix == 0) {
	//			//cout << (int)this->sample_crop.at<uchar>(1, iy) - (int)this->sample_crop.at<uchar>(0, iy);
	//			//cout << (int)this->sample_crop.at<uchar>(0, iy) << endl;
	//			x_gradient[0][iy] = static_cast<float>((this->sample_crop.at<uchar>(1, iy)) - (this->sample_crop.at<uchar>(0, iy)));
	//		}
	//		else if (ix == this->sample_crop.rows - 1) {
	//			x_gradient[ix][iy] = static_cast<float>((this->sample_crop.at<uchar>(ix, iy)) - (this->sample_crop.at<uchar>(ix - 1, iy)));
	//		}
	//		else {
	//			x_gradient[ix][iy] = static_cast<float>((this->sample_crop.at<uchar>(ix + 1, iy)) - (this->sample_crop.at<uchar>(ix - 1, iy) / 2.0));
	//		}
	//	}
	//}
	//for (int ix = 0; ix < this->sample_crop.rows; ix++) {
	//	for (int iy = 0; iy < this->sample_crop.cols; iy++) {
	//		if (iy == 0) {
	//			y_gradient[ix][0] = static_cast<float>(this->sample_crop.at<uchar>(ix, 1) - this->sample_crop.at<uchar>(ix, 0));
	//		}
	//		else if (iy == this->sample_crop.rows - 1) {
	//			y_gradient[ix][iy] = static_cast<float>(this->sample_crop.at<uchar>(ix, iy) - this->sample_crop.at<uchar>(ix, iy - 1));
	//		}
	//		else {
	//			y_gradient[ix][iy] = static_cast<float>(this->sample_crop.at<uchar>(ix, iy) - this->sample_crop.at<uchar>(ix, iy - 2) / 2.0);
	//		}
	//	}
	//}
	//for (int ix = 1; ix < this->sample_crop.rows; ix++) {
	//	for (int iy = 1; iy < this->sample_crop.cols; iy++) {
	//		sample_sharpness += sqrt(pow(x_gradient[ix][iy], 2) + pow(y_gradient[ix][iy], 2));
	//	}
	//}
	//sample_sharpness = sample_sharpness / (this->sample_crop.cols * this->sample_crop.rows);
	////cout << sample_sharpness << endl;
	//img_quality_result->sharpness = sample_sharpness;
	///*
	//if (sample_sharpness > this->sharpness) {
	//	//std::cout << "High quality" << std::endl;
	//	img_quality_result->img_result_flag = HighQuality;
	//	//ImageQualityResult* final_result = &img_quality_result;
	//	return img_quality_result;
	//	//return HighQuality;
	//}
	//else {
	//	//std::cout << "Low quality: sharpness < " << this->sharpness << std::endl;
	//	img_quality_result->img_result_flag = LowSharpness;
	//	//ImageQualityResult* final_result = &img_quality_result;
	//	return img_quality_result;
	//	//return LowSharpness;
	//}
	//*/
}

void ImageQuality::clear()
{
	//delete this->img_quality_result;
	//sample_crop.release();
}

void getAllFiles(string &path, list<string>& files)
{
	//文件句柄 
	intptr_t hFile = 0;
	//文件信息结构体
	struct _finddata_t fileinfo;
	string p;
	if ((hFile = _findfirst(p.assign(path).append("\\*").c_str(), &fileinfo)) != -1)
	{
		do
		{
			if ((fileinfo.attrib & _A_SUBDIR))
			{
				if (strcmp(fileinfo.name, ".") != 0 && strcmp(fileinfo.name, "..") != 0)
				{
					files.push_back(p.assign(path).append("\\").append(fileinfo.name));
					getAllFiles(p.assign(path).append("\\").append(fileinfo.name), files);
				}
			}
			else
			{
				files.push_back(p.assign(path).append("\\").append(fileinfo.name));
			}
		} while (_findnext(hFile, &fileinfo) == 0);
		_findclose(hFile);
	}
}


void ImageQuality::MergeFiles(std::string &strPath, std::string &strFileName)
{
	//std::vector<Magick::Image> imageList;
	//list<string> fileList;
	//getAllFiles(strPath, fileList);
	//fileList.sort();
	//for each (string item in fileList)
	//{
	//	Magick::Image image;
	//	image.read(item);
	//	imageList.push_back(image);
	//}
	//Magick::writeImages(imageList.begin(), imageList.end(), strFileName);

	TIFF* outiff = TIFFOpen(strFileName.c_str(), "w");

	list<string> fileList;
	getAllFiles(strPath, fileList);
	fileList.sort();
	string str = (*fileList.begin());
	TIFF* tiffFirst = TIFFOpen(str.c_str(), "r");
	if (tiffFirst == NULL)
	{
        return;
	    throw("TIFFOpen error: file " + str);
	}
	tsize_t stripSize;
	uint32  imageOffset, result;
	int     stripMax, stripCount;
	uint32 width, height;
	uint16 bitspersample = 1;
	uint16 samplesperpixel = 1;
	uint16 compession = 1;

	//获取源文件的配置信息
	TIFFGetField(tiffFirst, TIFFTAG_IMAGEWIDTH, &width);                // 图片得到宽度
	TIFFGetField(tiffFirst, TIFFTAG_IMAGELENGTH, &height);              // 图片得到高度
	TIFFGetField(tiffFirst, TIFFTAG_SAMPLESPERPIXEL, &samplesperpixel); // bits per channel (sample) 每个通道（样本）（1bit或者8bit）
	TIFFGetField(tiffFirst, TIFFTAG_BITSPERSAMPLE, &bitspersample);     // samples per pixel 每像素采样（1通道或者3通道）

	uint32  bufferSize;
	stripSize = TIFFStripSize(tiffFirst);
	stripMax = TIFFNumberOfStrips(tiffFirst);
	bufferSize = TIFFNumberOfStrips(tiffFirst) * stripSize;

	TIFFClose(tiffFirst);

	uint32 pageNum = 0;
	char* buffer;
	if ((buffer = (char*)malloc(bufferSize)) == NULL)
	{
		return;
	}

	for (list<string>::iterator iter = fileList.begin(); iter != fileList.end(); iter++)
	{
		TIFF* tiffOne = TIFFOpen((*iter).c_str(), "r");

		if (tiffOne == NULL) 
    	{
            return;
	        throw("TIFFOpen error: file " + str);
	    }

		stripSize = TIFFStripSize(tiffOne);
		stripMax = TIFFNumberOfStrips(tiffOne);
		bufferSize = TIFFNumberOfStrips(tiffOne) * stripSize;

		//TIFFSetDirectory(outiff, pageNum);
		imageOffset = 0;
		for (stripCount = 0; stripCount < stripMax; stripCount++)
		{
			if ((result = TIFFReadEncodedStrip(tiffOne, stripCount, buffer + imageOffset, stripSize)) == -1)  //获取此页面数据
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
		TIFFSetField(outiff, TIFFTAG_COMPRESSION, COMPRESSION_LZW);       //压缩格式 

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

		TIFFClose(tiffOne);
		std::cout << pageNum << endl;
		pageNum++;

	}
	free(buffer);
	TIFFClose(outiff);

}

void ImageQuality::MergeFilesByStepBigTiff(std::string &strOneFilePath, std::string &strResFileName)
//void ImageQuality::MergeFilesByStep(std::string strOneFilePath, std::string strResFileName)
{
	static std::vector<Magick::Image> imageList;
	if (strOneFilePath.length() ==4 && strOneFilePath.compare("init") == 0)// && (strResFileName.length() == 0))
	{
		imageList.swap(std::vector<Magick::Image>());
		return;
	}
	if (strOneFilePath.length() != 0)
	{
		Magick::Image image;
		image.read(strOneFilePath);
		imageList.push_back(image);
	}
	if (strResFileName.length() != 0)
	{
		Magick::writeImages(imageList.begin(), imageList.end(), strResFileName);
	}

}


void ImageQuality::MergeFilesByStep(std::string &strOneFilePath, std::string &strResFileName, unsigned int CompressionTag)

//void ImageQuality::MergeFilesByStepBigTiff(std::string strOneFilePath, std::string strResFileName)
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
		if (oneTiff == NULL) throw "file read error+"+ strOneFilePath;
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

bool ImageQuality::GetBigTiffData(string &pathFile, int  dir, char**data, unsigned int& width, unsigned int& height)
{
	TIFF* oneTiff = TIFFOpen(pathFile.c_str(), "r");
	if (oneTiff == NULL)
	{
		return false;
	}

	//uint32 width, height;
	TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);                // 图片得到宽度
	TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);              // 图片得到高度

	tsize_t  bufferSize;
	tsize_t stripSize = TIFFStripSize(oneTiff);
	tsize_t stripMax = TIFFNumberOfStrips(oneTiff);
	bufferSize = TIFFNumberOfStrips(oneTiff) * stripSize;
	//char* data;
	if ((*data = (char*)malloc(bufferSize)) == NULL)
	{
		return false; 
	}

	int imageOffset = 0;
	tsize_t result = 0;
	for (int stripCount = 0; stripCount < stripMax; stripCount++)
	{
		if ((result = TIFFReadEncodedStrip(oneTiff, stripCount, *data + imageOffset, stripSize)) == -1)  //获取此页面数据
		{
			TIFFClose(oneTiff);
			return false;
		}
		imageOffset += result;
	}
	TIFFClose(oneTiff);
	return true;
}



//获取目标图像顶部在图片中的Y轴位置像素
int ImageQuality::GetTopLinePixel(unsigned char* data, unsigned int width, unsigned int height,
	unsigned int left, unsigned int right, unsigned int result[3], std::vector<int>& top_contours_edge)
{
	top_contours_edge.clear();
	Mat img(height, width, CV_8UC1, data);
	Mat blur_img, thres_img;
	GaussianBlur(img, blur_img, Size(19, 19), 0, 0);
	//threshold(blur_img, thres_img, 70, 255, THRESH_TOZERO);		//先做低阈值0处理过滤部分噪声
	threshold(blur_img, thres_img, 70, 255, THRESH_BINARY | THRESH_OTSU);
	Mat k = getStructuringElement(MORPH_RECT, Size(12, 12));
	dilate(thres_img, thres_img, k);

	vector<vector<Point>> contours;
	findContours(thres_img, contours, RETR_TREE, CHAIN_APPROX_NONE);
	vector<double> area;
	vector<Point2f> centroid;

	for (int j = 0; j < contours.size(); j++) {
		Moments M = moments(contours[j]);
		area.push_back(M.m00);
		centroid.push_back(Point2f(static_cast<float>(M.m10 / M.m00), static_cast<float>(M.m01 / M.m00)));
	}

	if (centroid.size() == 0) {
		return 1;	//没有连通域
	}

	vector<int> idx(area.size());
	iota(idx.begin(), idx.end(), 0);
	sort(idx.begin(), idx.end(), [&area](int i1, int i2) { return area[i1] > area[i2]; });

	vector<int> max_area_ids;
	if (area.size() > 2) {
		max_area_ids.assign(idx.begin(), idx.begin() + 2);
		// 如果最大面积比第二大面积的2倍还大就不考虑高度了
		if (area[max_area_ids[0]] > 2 * area[max_area_ids[1]]) {
			max_area_ids.pop_back();
		}
	}
	else {
		max_area_ids.assign(idx.begin(), idx.end());
	}

	if (max_area_ids.size() == 0 || max_area_ids.size() > 2) {
		return 1;	//没有提取到最大面积
	}

	Mat draw_img = Mat::zeros(thres_img.size(), CV_8UC1);
	int centroid_top = 1000000;
	int final_k = 0;

	// 取得所需的最大、最顶部连通域
	for (int k = 0; k < contours.size(); k++) {
		if (find(max_area_ids.begin(), max_area_ids.end(), k) != max_area_ids.end()) {
			if (centroid[k].y < centroid_top) {
				final_k = k;
				centroid_top = centroid[k].y;
			}
		}
	}

	// 取得连通域的顶端线
	vector<Point> top_contours = contours[final_k];

	if (area[final_k] < (right - left) * height / 10) {
		return 1;	//连通域面积占比小于框选范围的1/10
	}

	sort(top_contours.begin(), top_contours.end(), [top_contours](Point a, Point b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
	int cx = -1;

	for (Point top_contour : top_contours) {
		if (top_contour.x != cx && top_contour.x > left && top_contour.x < right) {
			top_contours_edge.push_back(int(top_contour.x));
			top_contours_edge.push_back(int(top_contour.y));
			cx = top_contour.x;
		}
	}
	if (top_contours_edge.size() == 0) {
		return 1;	//范围内没有有效边缘
	}

	int mean_value;
	int min_value = top_contours_edge[1];
	int max_value = top_contours_edge[1];
	int len = top_contours_edge.size() / 2;
	int sum_value = 0;
	for (int i = 0; i < len; i++)
	{
		sum_value += top_contours_edge[2 * i + 1];
		if (top_contours_edge[2 * i + 1] > max_value) {
			max_value = top_contours_edge[2 * i + 1];
		}
		if (top_contours_edge[2 * i + 1] < min_value) {
			min_value = top_contours_edge[2 * i + 1];
		}
	}
	mean_value = int(sum_value / len);
	
	result[0] = mean_value;
	result[1] = min_value;
	result[2] = max_value;

	return 0;
}




void saveFile(unsigned char* data, unsigned int width, unsigned int height, char * pathFile)
{
	Mat mat(height, width, CV_8UC1, data);
	cv::imwrite(pathFile, mat);
}