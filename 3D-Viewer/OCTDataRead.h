#pragma once

#include <string>

#include <vtkSmartPointer.h>

#include <vector>
#include <tuple>
#include <omp.h>

class vtkImageData;
class OCTDataRead
{
	
public:
	OCTDataRead() {};

	static bool GetTiffData(const std::string& pathFile, vtkImageData* imageData);

	static bool GetTiffInfo(const std::string& pathFile, unsigned int& width, unsigned int& height, unsigned int& frames);
	static bool GetBigTiffData(const std::string& pathFile, char* data, unsigned int sliceOffset = 0);

	static bool ReadyLoadTiff(const std::vector<std::string>& filePaths, vtkImageData* imageData);
	static bool LoadTiffToVolume(std::string filePath, vtkImageData* imageData, size_t& offSet);

	static bool LoadMultipleTiffsToVolume(const std::vector<std::string>& filePaths, vtkImageData* imageData);

	static bool LoadTiffToVolumeWithYOffset(std::string filePath, vtkImageData* imageData, size_t& offSet, int yOffsetPx);
};

