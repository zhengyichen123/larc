#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace larc {
// 一帧 BGRA8888 像素数据，平台无关
static constexpr int kBytesPerPixel = 4;  // BGRA8888，每像素字节数

class Frame {
 public:
  // 默认构造：宽高为 0，像素缓冲为空
  Frame() = default;
  // 按给定宽高分配像素缓冲（stride 由类内部按 4 字节对齐计算）
  Frame(int width, int height);

  // 释放旧缓冲并按新宽高重新分配；后续帧复用此对象时调用
  bool Reset(int width, int height);

  // 帧的像素宽（横向像素数）
  int width() const { return width_; }
  // 帧的像素高（纵向像素数）
  int height() const { return height_; }
  // 每行像素占用的字节数，已按 4 字节对齐；读写字素必须按它逐行跳
  int stride() const { return stride_; }
  // 整帧像素数据的总字节数（stride × height）
  std::size_t size_bytes() const {
    return static_cast<std::size_t>(stride_) * height_;
  }
  // 缓冲是否为空（宽高为 0 或未分配）
  bool empty() const { return height_ == 0 || width_ == 0; }

  // 像素数据首地址，调用方只读不拥有，禁止释放
  std::uint8_t* data() { return pixels_.data(); }
  // 只读版本：const 调用方使用
  const std::uint8_t* data() const {return pixels_.data(); }

private:
    int width_ = 0;
    int height_ = 0;
    int stride_ = 0;
    std::vector<std::uint8_t> pixels_;
};

}