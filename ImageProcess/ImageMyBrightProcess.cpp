#include "ImageMyBrightProcess.h"

#include "ImageMyBrightProcess.h"
#include <chrono>
#include <cstring>
#include <algorithm>
#include <random>
#include "./../libs/VTK/include/vtk-9.3/vtkzlib/zlib.h"
#include "./../libs/VTK/include/vtk-9.3/vtklz4/lib/lz4.h"
//#include <zlib.h>  // 需要安装zlib库

//E:\octCode\MBrightenErOCTV1.1\libs\VTK\include\vtk - 9.3\vtklz4\lib


// 文件格式版本
#define FILE_VERSION 1

// 文件魔数
const uint8_t FILE_MAGIC[4] = { 'I', 'M', 'G', 0x1A };

ImageMyBrightProcess::ImageMyBrightProcess()
    : compressionLevel(6)  // 默认压缩级别
    , algorithm(CompressionAlgorithm::ZLIB)
    , encryptionMethod(EncryptionMethod::XOR)
    , encryptionKey(0x5A3C9F71)  // 默认密钥
    , compressionRatio(1.0)
    , processTimeMs(0.0) {}

bool ImageMyBrightProcess::saveImage(const std::string& filename,
    const uint8_t* data,
    uint32_t width,
    uint32_t height) {
    Timer timer;
    timer.start();

    // 计算数据大小
    uint32_t dataSize = width * height;

    // 压缩数据
    std::vector<uint8_t> compressedData;
    if (!compressData(data, dataSize, compressedData)) {
        return false;
    }

    // 计算压缩比
    compressionRatio = static_cast<double>(compressedData.size()) / dataSize;

    // 应用加密
    if (encryptionMethod != EncryptionMethod::NONE) {
        switch (encryptionMethod) {
        case EncryptionMethod::XOR:
            encryptXOR(compressedData.data(), compressedData.size());
            break;
        case EncryptionMethod::SHIFT:
            encryptShift(compressedData.data(), compressedData.size());
            break;
        case EncryptionMethod::RANDOM_XOR:
            encryptRandomXOR(compressedData.data(), compressedData.size(), encryptionKey);
            break;
        default:
            break;
        }
    }

    // 创建文件
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }

    // 准备文件头信息
    ImageInfo info;
    info.width = width;
    info.height = height;
    info.dataSize = dataSize;
    info.compressedSize = compressedData.size();
    info.compression = algorithm;
    info.encryption = encryptionMethod;
    info.checksum = calculateChecksum(data, dataSize);
    info.timestamp = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());

    // 写入文件头
    if (!writeHeader(file, info)) {
        file.close();
        return false;
    }

    // 写入压缩数据
    file.write(reinterpret_cast<const char*>(compressedData.data()),
        compressedData.size());

    if (!file) {
        file.close();
        return false;
    }

    file.close();

    processTimeMs = timer.elapsedMs();
    return true;
}

bool ImageMyBrightProcess::loadImage(const std::string& filename,
    std::vector<uint8_t>& outData,
    uint32_t& outWidth,
    uint32_t& outHeight) {
    Timer timer;
    timer.start();

    // 打开文件
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }

    // 读取文件头
    ImageInfo info;
    if (!readHeader(file, info)) {
        file.close();
        return false;
    }

    outWidth = info.width;
    outHeight = info.height;

    // 读取压缩数据
    std::vector<uint8_t> compressedData(info.compressedSize);
    file.read(reinterpret_cast<char*>(compressedData.data()),
        info.compressedSize);

    if (!file) {
        file.close();
        return false;
    }
    file.close();

    // 应用解密
    if (info.encryption != EncryptionMethod::NONE) {
        switch (info.encryption) {
        case EncryptionMethod::XOR:
            decryptXOR(compressedData.data(), compressedData.size());
            break;
        case EncryptionMethod::SHIFT:
            decryptShift(compressedData.data(), compressedData.size());
            break;
        case EncryptionMethod::RANDOM_XOR:
            decryptRandomXOR(compressedData.data(), compressedData.size(), encryptionKey);
            break;
        default:
            break;
        }
    }

    // 解压数据
    if (!decompressData(compressedData.data(), compressedData.size(),
        outData, info.dataSize)) {
        return false;
    }

    // 验证数据
    if (outData.size() != info.dataSize) {
        return false;
    }

    // 验证校验和
    uint32_t checksum = calculateChecksum(outData.data(), outData.size());
    if (checksum != info.checksum) {
        return false;
    }

    processTimeMs = timer.elapsedMs();
    return true;
}

// 压缩算法实现
bool ImageMyBrightProcess::compressZLIB(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output) {
    // 计算最大压缩大小
    uLongf destSize = compressBound(inputSize);
    output.resize(destSize);

    int result = compress2(output.data(), &destSize,
        input, inputSize,
        compressionLevel);

    if (result != Z_OK) {
        return false;
    }

    output.resize(destSize);
    return true;
}

bool ImageMyBrightProcess::compressLZ4(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output) {
    int maxCompressedSize = LZ4_compressBound(inputSize);
    output.resize(maxCompressedSize);

    int compressedSize = LZ4_compress_default(
        reinterpret_cast<const char*>(input),
        reinterpret_cast<char*>(output.data()),
        inputSize,
        maxCompressedSize);

    if (compressedSize <= 0) {
        return false;
    }

    output.resize(compressedSize);
    return true;
}

bool ImageMyBrightProcess::compressRLE(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output) {
    output.clear();
    output.reserve(inputSize);

    uint32_t i = 0;
    while (i < inputSize) {
        uint8_t value = input[i];
        uint32_t count = 1;

        // 计算连续相同值的个数
        while (i + count < inputSize && count < 255 && input[i + count] == value) {
            count++;
        }

        if (count > 1) {
            // 压缩模式: 0xFF + 重复次数 + 值
            output.push_back(0xFF);
            output.push_back(static_cast<uint8_t>(count));
            output.push_back(value);
            i += count;
        }
        else {
            // 文字模式: 直接存储值
            output.push_back(value);
            i++;
        }
    }

    return true;
}

bool ImageMyBrightProcess::compressData(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output) {
    switch (algorithm) {
    case CompressionAlgorithm::ZLIB:
        return compressZLIB(input, inputSize, output);
    case CompressionAlgorithm::LZ4:
        return compressLZ4(input, inputSize, output);
    case CompressionAlgorithm::RLE:
        return compressRLE(input, inputSize, output);
    case CompressionAlgorithm::NONE:
        output.assign(input, input + inputSize);
        return true;
    default:
        return false;
    }
}

// 解压算法实现
bool ImageMyBrightProcess::decompressZLIB(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output, uint32_t originalSize) {
    output.resize(originalSize);
    uLongf destSize = originalSize;

    int result = uncompress(output.data(), &destSize,
        input, inputSize);

    if (result != Z_OK || destSize != originalSize) {
        return false;
    }

    return true;
}

bool ImageMyBrightProcess::decompressLZ4(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output, uint32_t originalSize) {
    output.resize(originalSize);

    int decompressedSize = LZ4_decompress_safe(
        reinterpret_cast<const char*>(input),
        reinterpret_cast<char*>(output.data()),
        inputSize,
        originalSize);

    if (decompressedSize != static_cast<int>(originalSize)) {
        return false;
    }

    return true;
}

bool ImageMyBrightProcess::decompressRLE(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output, uint32_t originalSize) {
    output.clear();
    output.reserve(originalSize);

    uint32_t i = 0;
    while (i < inputSize && output.size() < originalSize) {
        if (input[i] == 0xFF && i + 2 < inputSize) {
            // 压缩模式
            uint8_t count = input[i + 1];
            uint8_t value = input[i + 2];

            for (int j = 0; j < count; j++) {
                output.push_back(value);
            }

            i += 3;
        }
        else {
            // 文字模式
            output.push_back(input[i]);
            i++;
        }
    }

    return output.size() == originalSize;
}

bool ImageMyBrightProcess::decompressData(const uint8_t* input, uint32_t inputSize,
    std::vector<uint8_t>& output, uint32_t originalSize) {
    switch (algorithm) {
    case CompressionAlgorithm::ZLIB:
        return decompressZLIB(input, inputSize, output, originalSize);
    case CompressionAlgorithm::LZ4:
        return decompressLZ4(input, inputSize, output, originalSize);
    case CompressionAlgorithm::RLE:
        return decompressRLE(input, inputSize, output, originalSize);
    case CompressionAlgorithm::NONE:
        output.assign(input, input + inputSize);
        return output.size() == originalSize;
    default:
        return false;
    }
}

// 加密算法实现
void ImageMyBrightProcess::encryptXOR(uint8_t* data, uint32_t size) {
    uint8_t key = static_cast<uint8_t>(encryptionKey & 0xFF);
    for (uint32_t i = 0; i < size; i++) {
        data[i] ^= key;
    }
}

void ImageMyBrightProcess::encryptShift(uint8_t* data, uint32_t size) {
    uint8_t shift = static_cast<uint8_t>((encryptionKey >> 8) & 0x07) + 1;  // 1-8位
    for (uint32_t i = 0; i < size; i++) {
        data[i] = (data[i] << shift) | (data[i] >> (8 - shift));
    }
}

void ImageMyBrightProcess::encryptRandomXOR(uint8_t* data, uint32_t size, uint32_t seed) {
    // 使用线性同余生成器
    uint32_t state = seed;
    for (uint32_t i = 0; i < size; i++) {
        // 简单的伪随机数生成
        state = state * 1103515245 + 12345;
        uint8_t key = static_cast<uint8_t>((state >> 16) & 0xFF);
        data[i] ^= key;
    }
}

// 解密算法实现
void ImageMyBrightProcess::decryptXOR(uint8_t* data, uint32_t size) {
    encryptXOR(data, size);  // 异或解密就是再异或一次
}

void ImageMyBrightProcess::decryptShift(uint8_t* data, uint32_t size) {
    uint8_t shift = static_cast<uint8_t>((encryptionKey >> 8) & 0x07) + 1;  // 1-8位
    for (uint32_t i = 0; i < size; i++) {
        data[i] = (data[i] >> shift) | (data[i] << (8 - shift));
    }
}

void ImageMyBrightProcess::decryptRandomXOR(uint8_t* data, uint32_t size, uint32_t seed) {
    encryptRandomXOR(data, size, seed);  // 随机异或解密就是再异或一次
}

// 计算校验和
uint32_t ImageMyBrightProcess::calculateChecksum(const uint8_t* data, uint32_t size) const {
    uint32_t checksum = 0;
    for (uint32_t i = 0; i < size; i++) {
        checksum = (checksum << 3) ^ data[i] ^ (checksum >> 29);
    }
    return checksum;
}

// 写入文件头
bool ImageMyBrightProcess::writeHeader(std::ofstream& file, const ImageInfo& info) {
    // 写入魔数
    file.write(reinterpret_cast<const char*>(FILE_MAGIC), sizeof(FILE_MAGIC));

    // 写入版本
    uint8_t version = FILE_VERSION;
    file.write(reinterpret_cast<const char*>(&version), sizeof(version));

    // 写入宽度和高度
    file.write(reinterpret_cast<const char*>(&info.width), sizeof(info.width));
    file.write(reinterpret_cast<const char*>(&info.height), sizeof(info.height));

    // 写入数据大小
    file.write(reinterpret_cast<const char*>(&info.dataSize), sizeof(info.dataSize));
    file.write(reinterpret_cast<const char*>(&info.compressedSize), sizeof(info.compressedSize));

    // 写入压缩算法
    uint8_t compression = static_cast<uint8_t>(info.compression);
    file.write(reinterpret_cast<const char*>(&compression), sizeof(compression));

    // 写入加密方法
    uint8_t encryption = static_cast<uint8_t>(info.encryption);
    file.write(reinterpret_cast<const char*>(&encryption), sizeof(encryption));

    // 写入校验和
    file.write(reinterpret_cast<const char*>(&info.checksum), sizeof(info.checksum));

    // 写入时间戳
    file.write(reinterpret_cast<const char*>(&info.timestamp), sizeof(info.timestamp));

    return file.good();
}

// 读取文件头
bool ImageMyBrightProcess::readHeader(std::ifstream& file, ImageInfo& info) {
    // 读取魔数
    uint8_t magic[4];
    file.read(reinterpret_cast<char*>(magic), sizeof(magic));
    if (memcmp(magic, FILE_MAGIC, sizeof(FILE_MAGIC)) != 0) {
        return false;
    }

    // 读取版本
    uint8_t version;
    file.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (version != FILE_VERSION) {
        return false;
    }

    // 读取宽度和高度
    file.read(reinterpret_cast<char*>(&info.width), sizeof(info.width));
    file.read(reinterpret_cast<char*>(&info.height), sizeof(info.height));

    // 读取数据大小
    file.read(reinterpret_cast<char*>(&info.dataSize), sizeof(info.dataSize));
    file.read(reinterpret_cast<char*>(&info.compressedSize), sizeof(info.compressedSize));

    // 读取压缩算法
    uint8_t compression;
    file.read(reinterpret_cast<char*>(&compression), sizeof(compression));
    info.compression = static_cast<CompressionAlgorithm>(compression);

    // 读取加密方法
    uint8_t encryption;
    file.read(reinterpret_cast<char*>(&encryption), sizeof(encryption));
    info.encryption = static_cast<EncryptionMethod>(encryption);

    // 读取校验和
    file.read(reinterpret_cast<char*>(&info.checksum), sizeof(info.checksum));

    // 读取时间戳
    file.read(reinterpret_cast<char*>(&info.timestamp), sizeof(info.timestamp));

    return file.good();
}