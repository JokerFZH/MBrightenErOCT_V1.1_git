#pragma once

#ifndef IMAGE_COMPRESSOR_H
#define IMAGE_COMPRESSOR_H

#include <vector>
#include <cstdint>
#include <string>
#include <memory>
#include <fstream>
#include <chrono>
// 压缩算法选项
enum class CompressionAlgorithm {
    ZLIB,        // 使用zlib压缩
    LZ4,         // 使用LZ4压缩
    RLE,         // 行程编码
    NONE         // 不压缩
};

// 加密选项
enum class EncryptionMethod {
    XOR,         // 异或加密
    SHIFT,       // 位移加密
    RANDOM_XOR,  // 随机异或
    NONE         // 不加密
};

// 图片信息结构
struct ImageInfo {
    uint32_t width;      // 图片宽度
    uint32_t height;     // 图片高度
    uint32_t dataSize;   // 原始数据大小
    uint32_t compressedSize;  // 压缩后大小
    CompressionAlgorithm compression;  // 压缩算法
    EncryptionMethod encryption;       // 加密方法
    uint32_t checksum;   // 校验和
    time_t timestamp;    // 时间戳
};

// 8位图片数据压缩器
class ImageMyBrightProcess {
public:
    // 构造函数
    ImageMyBrightProcess();

    // 设置压缩参数
    void setCompressionLevel(int level) { compressionLevel = level; }
    void setCompressionAlgorithm(CompressionAlgorithm algo) { algorithm = algo; }
    void setEncryptionMethod(EncryptionMethod method) { encryptionMethod = method; }
    void setEncryptionKey(uint32_t key) { encryptionKey = key; }

    // 压缩并保存图片
    bool saveImage(const std::string& filename,
        const uint8_t* data,
        uint32_t width,
        uint32_t height);

    // 从文件加载图片
    bool loadImage(const std::string& filename,
        std::vector<uint8_t>& outData,
        uint32_t& outWidth,
        uint32_t& outHeight);

    // 直接压缩数据
    bool compressData(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output);

    // 直接解压数据
    bool decompressData(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output, uint32_t originalSize);

    // 获取压缩比
    double getCompressionRatio() const { return compressionRatio; }

    // 获取处理时间
    double getProcessTimeMs() const { return processTimeMs; }

private:
    // 计算校验和
    uint32_t calculateChecksum(const uint8_t* data, uint32_t size) const;

    // 压缩算法实现
    bool compressZLIB(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output);
    bool compressLZ4(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output);
    bool compressRLE(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output);

    // 解压算法实现
    bool decompressZLIB(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output, uint32_t originalSize);
    bool decompressLZ4(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output, uint32_t originalSize);
    bool decompressRLE(const uint8_t* input, uint32_t inputSize,
        std::vector<uint8_t>& output, uint32_t originalSize);

    // 加密算法实现
    void encryptXOR(uint8_t* data, uint32_t size);
    void encryptShift(uint8_t* data, uint32_t size);
    void encryptRandomXOR(uint8_t* data, uint32_t size, uint32_t seed);

    // 解密算法实现
    void decryptXOR(uint8_t* data, uint32_t size);
    void decryptShift(uint8_t* data, uint32_t size);
    void decryptRandomXOR(uint8_t* data, uint32_t size, uint32_t seed);

    // 写入文件头
    bool writeHeader(std::ofstream& file, const ImageInfo& info);

    // 读取文件头
    bool readHeader(std::ifstream& file, ImageInfo& info);

private:
    int compressionLevel;  // 压缩级别
    CompressionAlgorithm algorithm;
    EncryptionMethod encryptionMethod;
    uint32_t encryptionKey;

    // 统计信息
    double compressionRatio;
    double processTimeMs;

    // 时间测量
    class Timer {
    public:
        void start() { startTime = std::chrono::high_resolution_clock::now(); }
        double elapsedMs() {
            auto endTime = std::chrono::high_resolution_clock::now();
            return std::chrono::duration<double, std::milli>(endTime - startTime).count();
        }
    private:
        std::chrono::high_resolution_clock::time_point startTime;
    };
};

#endif // IMAGE_COMPRESSOR_H