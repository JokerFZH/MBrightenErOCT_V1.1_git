#include "LayerHandle.h"
#include <fstream>
#include <windows.h>
#include <direct.h>
#include <io.h>
#include <climits>
#include <iostream>

const int FILE_FLAG = 0x5AA1;
const int FILE_VER = 0x0101;

AlignHandle* LayerHandle::alignHandle = nullptr;

LayerHandle::LayerHandle() 
{
}

LayerHandle::~LayerHandle() 
{
    if (alignHandle != nullptr) {
        delete alignHandle;
        alignHandle = nullptr;
    }
}

bool /*LayerHandle::*/PathExists(const std::string& path) 
{
    return _access(path.c_str(), 0) == 0;
}

bool /*LayerHandle::*/IsDirectory(const std::string& path) 
{
    DWORD fileAttrib = GetFileAttributesA(path.c_str());
    return (fileAttrib != INVALID_FILE_ATTRIBUTES && (fileAttrib & FILE_ATTRIBUTE_DIRECTORY));
}

bool /*LayerHandle::*/CreateSingleDirectory(const std::string& path) 
{
    return _mkdir(path.c_str()) == 0;
}

bool /*LayerHandle::*/CreateDirectories(const std::string& path) 
{
    if (path.empty()) {
        return false;
    }

    if (PathExists(path) && IsDirectory(path)) {
        return true;
    }

    std::string temp = path;
    std::string currentPath;

    if (temp.size() >= 2 && temp[1] == ':') {
        currentPath = temp.substr(0, 2);
        temp = temp.substr(2);
    }

    while (!temp.empty()) {
        if (!temp.empty() && (temp[0] == '\\' || temp[0] == '/')) {
            currentPath += "\\";
            temp = temp.substr(1);
        }

        size_t pos = temp.find_first_of("\\/");
        if (pos == std::string::npos) {
            currentPath += temp;
            temp.clear();
        }
        else {
            currentPath += temp.substr(0, pos);
            temp = temp.substr(pos);
        }

        if (!currentPath.empty() && !PathExists(currentPath)) {
            if (!CreateSingleDirectory(currentPath)) {
                DWORD error = GetLastError();
                std::cerr << "Error: Failed to create directory: " << currentPath
                    << ", error code: " << error << std::endl;
                return false;
            }
        }
    }
    return true;
}

std::string /*LayerHandle::*/GetDirectoryFromPath(const std::string& filepath) 
{
    // 找到最后一个路径分隔符
    size_t pos1 = filepath.find_last_of('\\');
    size_t pos2 = filepath.find_last_of('/');
    size_t pos = (pos1 == std::string::npos) ? pos2 :
        (pos2 == std::string::npos) ? pos1 :
        (pos1 > pos2) ? pos1 : pos2;

    if (pos == std::string::npos) {
        return "";  // 没有目录部分
    }

    return filepath.substr(0, pos);
}

bool /*LayerHandle::*/EnsureDirectoryExists(const std::string& filepath) 
{
    std::string dir = GetDirectoryFromPath(filepath);
    if (dir.empty()) return true;
    return CreateDirectories(dir);
}

bool LayerHandle::SaveLayerSegData(std::vector<std::vector<std::vector<int>>> layerData, int picHeight, std::string filename)
{
    if (!EnsureDirectoryExists(filename)) {
        std::cerr << "Error: Failed to create directory for file: " << filename << std::endl;
        return false;
    }

    std::ofstream stream(filename, std::ios::binary);
    if (!stream) return false;

    const uint16_t fileNum = static_cast<uint16_t>(layerData.size());
    const uint16_t fileW = static_cast<uint16_t>(layerData[0][0].size());
    const uint16_t LineNum = 6;

    uint16_t fileHead[8] = { FILE_FLAG, FILE_VER, fileNum, fileW, LineNum, picHeight, 0, 0 };
    stream.write(reinterpret_cast<const char*>(fileHead), sizeof(fileHead));

    for (auto& layer : layerData) {
        for (auto& linePoints : layer) {
            stream.write(reinterpret_cast<const char*>(linePoints.data()), linePoints.size() * sizeof(int));
        }
    }

    stream.close();
    return true;
}

bool LayerHandle::SaveLayerSegData(std::vector<std::vector<std::vector<int>>> layerData, std::string filename) 
{
    return SaveLayerSegData(layerData,0, filename);
}

bool LayerHandle::GetLayerSegData(std::string path, std::vector<cv::Mat>& data) 
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << path << std::endl;
        return false;
    }

    uint16_t fileHead[8];
    file.read(reinterpret_cast<char*>(fileHead), sizeof(fileHead));
    if (file.gcount() != sizeof(fileHead)) {
        std::cerr << "Error: Failed to read file header" << std::endl;
        file.close();
        return false;
    }

    if (fileHead[0] != FILE_FLAG) {
        std::cerr << "Error: Invalid file flag" << std::endl;
        file.close();
        return false;
    }

    if (fileHead[1] != FILE_VER) {
        std::cerr << "Error: Unsupported file version" << std::endl;
        file.close();
        return false;
    }

    uint16_t fileNum = fileHead[2];
    uint16_t fileW = fileHead[3];
    uint16_t lineNum = fileHead[4];

    data.clear();
    data.reserve(fileNum);

    for (int bscanIdx = 0; bscanIdx < fileNum; ++bscanIdx) {
        cv::Mat bscanMat(lineNum, fileW, CV_32S);
        int* dataPtr = bscanMat.ptr<int>(0);
        size_t bscanDataSize = lineNum * fileW * sizeof(int);
        file.read(reinterpret_cast<char*>(dataPtr), bscanDataSize);

        if (file.gcount() != bscanDataSize) {
            std::cerr << "Error: Failed to read B-scan " << bscanIdx << std::endl;
            file.close();
            return false;
        }

        data.push_back(bscanMat.clone());
    }

    file.close();
    return true;
}

std::vector<std::vector<std::vector<int>>> LayerHandle::GetLayerSegData(std::string path) 
{
    std::vector<std::vector<std::vector<int>>> result;
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << path << std::endl;
        return result;
    }

    uint16_t fileHead[8];
    file.read(reinterpret_cast<char*>(fileHead), sizeof(fileHead));

    if (file.gcount() != sizeof(fileHead)) {
        std::cerr << "Error: Failed to read file header" << std::endl;
        file.close();
        return result;
    }

    if (fileHead[0] != FILE_FLAG) {
        file.close();
        return ReadLayerSegDataFormFileV1_0(path);
    }

    if (fileHead[1] != FILE_VER) {
        std::cerr << "Error: Unsupported file version" << std::endl;
        file.close();
        return result;
    }

    uint16_t fileNum = fileHead[2];
    uint16_t fileW = fileHead[3];
    uint16_t lineNum = fileHead[4];

    result.reserve(fileNum);

    for (int bscanIdx = 0; bscanIdx < fileNum; ++bscanIdx) {
        std::vector<std::vector<int>> bscanData;
        bscanData.reserve(lineNum);

        for (int lineIdx = 0; lineIdx < lineNum; ++lineIdx) {
            std::vector<int> lineData(fileW);
            file.read(reinterpret_cast<char*>(lineData.data()), fileW * sizeof(int));
            bscanData.push_back(std::move(lineData));
        }

        result.push_back(std::move(bscanData));
    }

    file.close();
    return result;
}

std::vector<std::vector<std::vector<int>>> LayerHandle::GetAlignLayerSegData(std::string layerPath, std::string alignPath) 
{
    if (alignHandle == nullptr) {
        alignHandle = new AlignHandle();
    }

    std::vector<std::vector<std::vector<int>>> layerDate = GetLayerSegData(layerPath);
    std::vector<double> offset_y_inter = alignHandle->GetAlignData(alignPath);

    int oct_size = static_cast<int>(layerDate.size());

    if (oct_size == 0 || offset_y_inter.empty() || oct_size != static_cast<int>(offset_y_inter.size())) {
        std::cerr << "Warning: Frame count mismatch!" << std::endl;
        return layerDate;
    }

    int layerNums = static_cast<int>(layerDate[0].size());
    int cols = static_cast<int>(layerDate[0][0].size());

    // 执行对齐：对齐前Y - offset = 对齐后Y
    for (int i = 0; i < oct_size; i++) {
        double offset = offset_y_inter[i];
        for (int l = 0; l < layerNums; l++) {
            for (int x = 0; x < cols; x++) {
                if (layerDate[i][l][x] > 0) {
                    layerDate[i][l][x] -= static_cast<int>(offset);
                }
            }
        }
    }

    return layerDate;
}

std::vector<std::vector<std::vector<int>>> LayerHandle::ReadLayerSegDataFormFileV1_0(const std::string& filename) 
{
    struct stat fileInfo;
    if (stat(filename.c_str(), &fileInfo) != 0 || fileInfo.st_size == 0) {
        return {};
    }

    std::ifstream inFile(filename, std::ios::binary);
    if (!inFile) return {};

    size_t fileSize = static_cast<size_t>(fileInfo.st_size);
    const size_t MAX_POINTS_PER_LINE = 100000;
    const size_t MAX_FOLDERS = 10000;

    size_t numFolders = 0;
    inFile.read(reinterpret_cast<char*>(&numFolders), sizeof(numFolders));

    if (!inFile.good() || numFolders == 0 || numFolders > MAX_FOLDERS) {
        inFile.close();
        return {};
    }

    std::vector<std::vector<std::vector<int>>> data(numFolders);
    for (auto& folder : data) {
        folder.resize(6);
        for (auto& linePoints : folder) {
            size_t numPoints;
            inFile.read(reinterpret_cast<char*>(&numPoints), sizeof(numPoints));

            if (!inFile.good() || numPoints == 0 || numPoints > MAX_POINTS_PER_LINE) {
                inFile.close();
                return {};
            }

            size_t currentPos = static_cast<size_t>(inFile.tellg());
            size_t requiredSize = numPoints * sizeof(int);
            if (currentPos + requiredSize > fileSize) {
                inFile.close();
                return {};
            }

            try {
                linePoints.resize(numPoints);
                inFile.read(reinterpret_cast<char*>(linePoints.data()), requiredSize);
            }
            catch (...) {
                inFile.close();
                return {};
            }
        }
    }

    inFile.close();
    return data;
}