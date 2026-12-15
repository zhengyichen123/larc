#include "frame.h"

namespace larc {

// 构造函数转调 Reset：参数校验、stride 计算、缓冲分配只维护一份逻辑
Frame::Frame(int width, int height) {
  Reset(width, height);
}

bool Frame::Reset(int width, int height) {
  // 检查传入的参数，而不是对象当前的成员（width_/height_ 是旧状态）
  if (width == width_ && height == height_){
      return true;
  }
  if (width <= 0 || height <= 0) {
      return false;  // 失败时保持帧原状，不清空
  }
  width_ = width;
  height_ = height;
  stride_ = width_ * kBytesPerPixel;
  // buffer 大小必须严格等于 stride × height，resize 到精确大小
  pixels_.resize(static_cast<std::size_t>(stride_) * height_);
  return true;
}

}  // namespace larc
