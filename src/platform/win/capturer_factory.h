#pragma once

#include "core/screen_capture.h"

#include <memory>

namespace larc::platform::win {

// 采集器工厂：能力探测（DXGI 优先）→ 失败回退 GDI
// 上层只拿到 ScreenCapturer 接口指针，不感知具体方案
std::unique_ptr<ScreenCapturer> CreateScreenCapturer();

}  // namespace larc::platform::win