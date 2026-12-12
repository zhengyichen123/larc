#pragma once

#include <string>

#include "frame.h"

namespace larc {

// 14 字节
#pragma pack(push, 1)
struct BmpFileHeader {
    std::uint16_t type;        // 'B' 'M' 两字节
    std::uint32_t size;        // 整个文件字节数
    std::uint16_t reserved1;   // 0
    std::uint16_t reserved2;   // 0
    std::uint32_t offset;      // 像素数据从第几字节开始 = 54
};
#pragma pack(pop)

// 40 字节
struct BmpInfoHeader {
    std::uint32_t header_size;    // 40
    std::int32_t  width;
    std::int32_t  height;        // 正数 = 自下而上
    std::uint16_t planes;        // 1
    std::uint16_t bit_count;     // 24
    std::uint32_t compression;   // 0
    std::uint32_t image_size;    // 像素区字节数
    std::uint32_t x_pixels_per_meter;   // 0
    std::uint32_t y_pixels_per_meter;   // 0
    std::uint32_t colors_used;          // 0
    std::uint32_t colors_important;     // 0
};

// 把帧序列化为 BMP 文件；失败返回 false
bool WriteBmp(const Frame& frame, const std::string& path);

}  // namespace larc