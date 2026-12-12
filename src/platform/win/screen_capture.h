#pragma once

#include <windows.h>

#include "core/frame.h"

namespace larc::platform::win {

// 屏幕参数，纯数据容器（符合 6.5：纯数据用 struct）
struct ScreenInfo {
  int width = 0;   // 像素宽
  int height = 0;  // 像素高
  int bpp = 0;     // 每像素位数（GDI 抓屏恒为 32）
};

// Windows 屏幕采集器：当前 GDI 实现，后续可被 DXGI 替换
// 上层只依赖本类的接口，不接触任何 Win32 类型
class ScreenCapturer {
 public:
  ScreenCapturer();

  // 查询屏幕参数，失败返回 false
  bool GetScreenInfo(ScreenInfo& info) const;

  // 抓取一帧写入 frame；frame 尺寸不符时内部重新分配
  bool CaptureFrame(Frame& frame) const;
};

}  // namespace larc::platform::win
