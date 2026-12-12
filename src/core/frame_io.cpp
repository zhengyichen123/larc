#include <cstdint>
#include <fstream>
#include <string>

#include "frame_io.h"

namespace larc {

// 把帧序列化为 BMP 文件；失败返回 false
bool WriteBmp(const Frame& frame, const std::string& path){
    // 24bpp 每行字节数：width*3 后按 4 字节对齐
    const int frame_width = frame.width();
    const int row_bytes = ((frame_width * 3) + 3) & ~3 ;
    // 像素区总大小；file_size = 54 字节头 + 像素区
    const std::uint32_t image_size =
        static_cast<std::uint32_t>(row_bytes) * frame.height();
    const std::uint32_t file_size = 54 + image_size;

    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;  // 打不开文件（路径非法、无权限等）
    }

    // 14 字节文件头；type 两字节 'B''M'，小端下低字节在前
    BmpFileHeader file_header{};
    file_header.type = 0x4D42;  // 0x42='B' 低字节，0x4D='M' 高字节
    file_header.size = file_size;
    file_header.reserved1 = 0;
    file_header.reserved2 = 0;
    file_header.offset = 54;

    // 40 字节信息头；height 传正数 = 数据自下而上（BMP 标准方向）
    BmpInfoHeader info_header{};
    info_header.header_size = 40;
    info_header.width = frame.width();
    info_header.height = frame.height();
    info_header.planes = 1;
    info_header.bit_count = 24;
    info_header.compression = 0;
    info_header.image_size = image_size;

    // write 要 const char*，字节数组用 reinterpret_cast 转类型
    file.write(reinterpret_cast<const char*>(&file_header), sizeof(file_header));
    file.write(reinterpret_cast<const char*>(&info_header), sizeof(info_header));

    // 像素区：frame 是 32bpp 自上而下，BMP 要 24bpp 自下而上——双重转换
    const std::uint8_t* src = frame.data();
    const int frame_stride = frame.stride();  // 32bpp 行字节数
    std::vector<std::uint8_t> row(3 * frame_width);  // 一行最多 1920 像素 × 3 字节
    for (int y = frame.height() - 1; y >= 0; --y) {        // 自下而上
        int out = 0;
        for (int x = 0; x < frame.width(); ++x) {            // 从左到右
        const std::uint8_t* pixel = src + y * frame_stride + x * 4;
        row[out++] = pixel[0];  // B
        row[out++] = pixel[1];  // G
        row[out++] = pixel[2];  // R
        // pixel[3] 是 alpha，BMP 24bpp 不要，丢弃
        }
        const int padding = (4 - (frame.width() * 3) % 4) % 4;  // 行尾补 0
        for (int p = 0; p < padding; ++p) {
        row[out++] = 0;
        }
        file.write(reinterpret_cast<const char*>(row.data()),
                static_cast<std::streamsize>(out));
    }

    file.close();
    return file.good();  // 全程无写入错误才算成功
}

}