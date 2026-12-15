#pragma once

#include "core/screen_capture.h"

#include <windows.h>

namespace larc::platform::win {

// GDI 采集器：BitBlt 回读 DWM 合成结果，Win7 / 无 GPU 环境的兜底方案
class GdiScreenCapturer : public ScreenCapturer {
 public:
  GdiScreenCapturer();
  ~GdiScreenCapturer() override;

  bool Init() override;
  bool GetScreenInfo(ScreenInfo& info) override;
  bool CaptureFrame(Frame& frame) override;

 private:
  // 尺寸变化或首次调用时重建画布；命中缓存直接复用
  bool EnsureBitmap(int width, int height);

  int cached_width_ = 0;
  int cached_height_ = 0;
  HDC mem_dc_ = nullptr;
  HBITMAP bitmap_ = nullptr;
  HGDIOBJ old_object_ = nullptr;
};

}  // namespace larc::platform::win
