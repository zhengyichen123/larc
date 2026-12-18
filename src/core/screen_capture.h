#pragma once

#include "core/frame.h"

#include <cstdint>
#include <memory>

namespace larc
{

  // 采集器抽象接口（策略模式）：
  // 平台实现（Win32 GDI / DXGI、macOS ScreenCaptureKit）各自继承，
  // 上层只依赖本接口，不感知具体方案——真正的多态边界（AGENTS.md 6.5）
  class ScreenCapturer
  {
  public:
    virtual ~ScreenCapturer() = default;

    // 平台相关建链（D3D11 设备 / GDI 画布等），可重复调用幂等
    virtual bool Init() = 0;
    virtual bool GetScreenInfo() = 0;
    // 非 const：内部会写入缓存
    virtual bool CaptureFrame(Frame &frame) = 0;
    int width() const {return width_; }
    int height() const {return height_; }
  protected:
    int width_ = 0;
    int height_ = 0;
  };

} // namespace larc
