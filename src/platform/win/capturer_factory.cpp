#include "capturer_factory.h"

#include "dxgi_screen_capture.h"
#include "gdi_screen_capture.h"

#include <iostream>

namespace larc::platform::win {

std::unique_ptr<ScreenCapturer> CreateScreenCapturer() {
  // 首选 DXGI：零拷贝路径，性能与稳定性都更好（Win8+ 支持）
  auto dxgi_capturer = std::make_unique<DxgiScreenCapturer>();
  if (dxgi_capturer->Init()) {
        std::cout << "采集方案: DXGI Desktop Duplication" << std::endl;
        return dxgi_capturer;
  }
  // DXGI 不可用（Win7 / 无 GPU 虚拟机 / 驱动问题）：回退 GDI
  std::cout << "采集方案: DXGI 不可用，回退 GDI" << std::endl;
  auto gdi_capturer = std::make_unique<GdiScreenCapturer>();
  if (gdi_capturer->Init()) {
        return gdi_capturer;
  }
    return nullptr;
}

}  // namespace larc::platform::win
