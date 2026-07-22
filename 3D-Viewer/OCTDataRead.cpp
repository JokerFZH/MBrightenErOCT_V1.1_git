#include "OCTDataRead.h"

#include "tiff.h"
#include "tiffio.h"

#include <vtkImageData.h>

using namespace std;
bool OCTDataRead::GetTiffData(const string& pathFile, vtkImageData* imageData)
{
	if (0 == pathFile.find(".tiff") &&
		0 == pathFile.find(".tif"))
	{
		return false;
	}

	char* data = (char*)imageData->GetScalarPointer();
	GetBigTiffData(pathFile, data);
	return true;
}

bool OCTDataRead::GetTiffInfo(const string& pathFile, unsigned int& width, unsigned int& height, unsigned int& frames)
{
	TIFF* oneTiff = TIFFOpen(pathFile.c_str(), "r");
	if (oneTiff == NULL)
	{
		return false;
	}
	frames = TIFFNumberOfDirectories(oneTiff);
	TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &width);                // 图片得到宽度
	TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &height);              // 图片得到高度

	// 验证所有目录尺寸一致
	for (unsigned i = 1; i < frames; i++) {
		TIFFSetDirectory(oneTiff, i);
		unsigned int w, h;
		TIFFGetField(oneTiff, TIFFTAG_IMAGEWIDTH, &w);
		TIFFGetField(oneTiff, TIFFTAG_IMAGELENGTH, &h);
		if (w != width || h != height) {
			cerr << "Warning: Inconsistent dimensions in multi-directory TIFF" << endl;
			TIFFClose(oneTiff);
			return false;
		}
	}


	TIFFClose(oneTiff);
	return true;
}

//bool OCTDataRead::GetBigTiffData(const string& pathFile, char* data, unsigned int sliceOffset)
//{
//	TIFF* oneTiff = TIFFOpen(pathFile.c_str(), "r");
//	if (oneTiff == NULL)
//	{
//		return false;
//	}
//
//	int frames = TIFFNumberOfDirectories(oneTiff);
//	char* currentPos = data + sliceOffset;
//
//	for (int i = 0; i < frames; ++i)
//	{
//		//char* tmp = data + i * bufferSize;
//		TIFFSetDirectory(oneTiff, i);
//		//tsize_t result = 0;
//
//		tsize_t stripSize = TIFFStripSize(oneTiff);
//		tsize_t stripMax = TIFFNumberOfStrips(oneTiff);
//		tsize_t bufferSize = 0;
//		TIFFGetField(oneTiff, TIFFTAG_ROWSPERSTRIP, &bufferSize);
//
//		for (int stripCount = 0; stripCount < stripMax; stripCount++)
//		{
//			tsize_t result = TIFFReadEncodedStrip(oneTiff, stripCount, currentPos, stripSize);
//
//			if (result == -1)  
//			{
//				TIFFClose(oneTiff);
//				return false;
//			}
//			currentPos += result;
//		}
//	}
//	TIFFClose(oneTiff);
//	return true;
//}

bool OCTDataRead::GetBigTiffData(const string& pathFile, char* data, unsigned int sliceOffset)
{
	TIFF* oneTiff = TIFFOpen(pathFile.c_str(), "r");
	if (oneTiff == NULL) return false;

	int frames = TIFFNumberOfDirectories(oneTiff);
	char* currentPos = data + sliceOffset;

	// 预计算所有帧的信息，避免重复的目录切换
	std::vector<std::pair<tsize_t, tsize_t>> frameInfo(frames);
	tsize_t maxStripSize = 0;

	// 一次性获取所有帧的信息
	for (int i = 0; i < frames; ++i) {
		TIFFSetDirectory(oneTiff, i);
		frameInfo[i].first = TIFFStripSize(oneTiff);  // stripSize
		frameInfo[i].second = TIFFNumberOfStrips(oneTiff); // stripMax
		maxStripSize = std::max(maxStripSize, frameInfo[i].first);
	}

	// 使用临时缓冲区
	std::vector<char> tempBuffer(maxStripSize);

	// 优化读取循环
	for (int i = 0; i < frames; ++i) {
		TIFFSetDirectory(oneTiff, i);
		tsize_t stripSize = frameInfo[i].first;
		tsize_t stripMax = frameInfo[i].second;

		// 一次性读取整个帧（如果可能）
		if (stripMax == 1) {
			// 单条带帧，直接读取
			tsize_t result = TIFFReadEncodedStrip(oneTiff, 0, currentPos, stripSize);
			if (result == -1) {
				TIFFClose(oneTiff);
				return false;
			}
			currentPos += result;
		}
		else {
			// 多条带帧，使用优化读取
			for (int stripCount = 0; stripCount < stripMax; stripCount++) {
				tsize_t result = TIFFReadEncodedStrip(oneTiff, stripCount, tempBuffer.data(), stripSize);
				if (result == -1) {
					TIFFClose(oneTiff);
					return false;
				}
				memcpy(currentPos, tempBuffer.data(), result);
				currentPos += result;
			}
		}
	}

	TIFFClose(oneTiff);
	return true;
}

bool OCTDataRead::ReadyLoadTiff(const std::vector<std::string>& filePaths, vtkImageData* imageData)
{
	if (filePaths.empty())
		return false;

	// 并行获取文件信息
	std::vector<std::tuple<unsigned int, unsigned int, unsigned int>> fileInfos(filePaths.size());

#pragma omp parallel for
	for (int i = 0; i < filePaths.size(); i++) {
		unsigned int w, h, f;
		GetTiffInfo(filePaths[i], w, h, f);
		fileInfos[i] = std::make_tuple(w, h, f);
	}

	// 验证一致性并计算总尺寸
	unsigned int width = std::get<0>(fileInfos[0]);
	unsigned int height = std::get<1>(fileInfos[0]);
	size_t totalFrames = 0;

	for (const auto& info : fileInfos) {
		if (std::get<0>(info) != width || std::get<1>(info) != height) {
			return false;
		}
		totalFrames += std::get<2>(info);
	}

	// 设置图像维度
	int dims[3] = {
		static_cast<int>(width),
		static_cast<int>(height),
		static_cast<int>(totalFrames)
	};

	imageData->SetDimensions(dims);
	imageData->AllocateScalars(VTK_UNSIGNED_CHAR, 1);

	return true;
}

bool OCTDataRead::LoadTiffToVolume(std::string filePath, vtkImageData* imageData, size_t& offSet)
{
	unsigned int w, h, frames;
	GetTiffInfo(filePath, w, h, frames);

	if (!GetBigTiffData(filePath, static_cast<char*>(imageData->GetScalarPointer()), offSet))
	{
		return false;
	}

	offSet += w * h * frames;

	return true;
}

bool OCTDataRead::LoadMultipleTiffsToVolume(const std::vector<std::string>& filePaths, vtkImageData* imageData)
{
	if (filePaths.empty())
		return false;
	
	// 获取基准文件信息
	unsigned int width, height, framesPerFile;
	if (!GetTiffInfo(filePaths[0], width, height, framesPerFile))
		return false;

	// 验证所有文件一致性
	for (size_t i = 1; i < filePaths.size(); i++) {
		unsigned int w, h, f;
		if (!GetTiffInfo(filePaths[i], w, h, f) || w != width || h != height)
			return false;
		
		framesPerFile += f; // 累计总帧数
	}


	// 设置体数据维度
	int dims[3] = { static_cast<int>(width), static_cast<int>(height), static_cast<int>(filePaths.size() * framesPerFile) };
	imageData->SetDimensions(dims);
	//imageData->AllocateScalars(VTK_UNSIGNED_CHAR, 1);

	// 逐个文件加载数据
	size_t sliceOffset = 0;
	for (const auto& filePath : filePaths)
	{
		unsigned int w, h, frames;
		GetTiffInfo(filePath, w, h, frames);

		if (!GetBigTiffData(filePath, static_cast<char*>(imageData->GetScalarPointer()), sliceOffset))
		{
			return false;
		}

		sliceOffset += w * h * frames;
	}

	return true;
}

bool OCTDataRead::LoadTiffToVolumeWithYOffset(std::string filePath, vtkImageData* imageData, size_t& offSet, int yOffsetPx)
{
	unsigned int w, h, frames;
	if (!GetTiffInfo(filePath, w, h, frames))
		return false;
	const size_t frameBytes = (size_t)w * (size_t)h;
	const size_t totalBytes = frameBytes * (size_t)frames;
	std::vector<unsigned char> tmp(totalBytes);
	if (!GetBigTiffData(filePath, reinterpret_cast<char*>(tmp.data()), 0))
		return false;
	unsigned char* dstBase = static_cast<unsigned char*>(imageData->GetScalarPointer()) + offSet;
	for (unsigned int f = 0; f < frames; ++f)
	{
		const unsigned char* srcFrame = tmp.data() + (size_t)f * frameBytes;
		unsigned char* dstFrame = dstBase + (size_t)f * frameBytes;
		memset(dstFrame, 0, frameBytes);
		for (unsigned int y = 0; y < h; ++y)
		{
			int y2 = (int)y + yOffsetPx;
			if (y2 < 0 || y2 >= (int)h)
				continue;
			const unsigned char* srcRow = srcFrame + (size_t)y * (size_t)w;
			unsigned char* dstRow = dstFrame + (size_t)y2 * (size_t)w;
			memcpy(dstRow, srcRow, (size_t)w);
		}
	}
	offSet += (size_t)w * (size_t)h * (size_t)frames;
	return true;
}
