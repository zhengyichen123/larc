#include "screen_capture.h"

namespace larc::platform::win {
namespace {

// —— GDI 句柄 RAII 包装 ——
// AGENTS.md 6.4：句柄必须配对释放；RAII 让任何提前 return 都不会泄漏

// 屏幕 DC：GetDC 配对 ReleaseDC
class ScreenDc {
 public:
  ScreenDc() : dc_(GetDC(nullptr)) {}
  ~ScreenDc() {
    if (dc_ != nullptr) {
      ReleaseDC(nullptr, dc_);
    }
  }
  ScreenDc(const ScreenDc&) = delete;
  ScreenDc& operator=(const ScreenDc&) = delete;

  HDC get() const { return dc_; }
  explicit operator bool() const { return dc_ != nullptr; }

 private:
  HDC dc_ = nullptr;
};

// 内存 DC：CreateCompatibleDC 配对 DeleteDC
class MemoryDc {
 public:
  explicit MemoryDc(HDC reference) : dc_(CreateCompatibleDC(reference)) {}
  ~MemoryDc() {
    if (dc_ != nullptr) {
      DeleteDC(dc_);
    }
  }
  MemoryDc(const MemoryDc&) = delete;
  MemoryDc& operator=(const MemoryDc&) = delete;

  HDC get() const { return dc_; }
  explicit operator bool() const { return dc_ != nullptr; }

 private:
  HDC dc_ = nullptr;
};

// 位图：CreateCompatibleBitmap 配对 DeleteObject
class CompatibleBitmap {
 public:
  CompatibleBitmap(HDC reference, int width, int height)
      : bitmap_(CreateCompatibleBitmap(reference, width, height)) {}
  ~CompatibleBitmap() {
    if (bitmap_ != nullptr) {
      DeleteObject(bitmap_);
    }
  }
  CompatibleBitmap(const CompatibleBitmap&) = delete;
  CompatibleBitmap& operator=(const CompatibleBitmap&) = delete;

  HGDIOBJ get() const { return bitmap_; }
  explicit operator bool() const { return bitmap_ != nullptr; }

 private:
  HGDIOBJ bitmap_ = nullptr;
};

}  // namespace

ScreenCapturer::ScreenCapturer() {
  // DPI 感知必须在任何屏幕查询之前完成一次；
  // 平台初始化属于平台模块，app 层不再直接碰 Win32 API
  SetProcessDPIAware();
}

bool ScreenCapturer::GetScreenInfo(ScreenInfo& info) const {
    ScreenDc screen_dc;
    if (!screen_dc) {
        return false;  // GetDC 失败
    }
    info.width = GetDeviceCaps(screen_dc.get(), HORZRES);
    info.height = GetDeviceCaps(screen_dc.get(), VERTRES);
    info.bpp = GetDeviceCaps(screen_dc.get(), BITSPIXEL);
    return true;
}

bool ScreenCapturer::CaptureFrame(Frame& frame) const {
  ScreenInfo info{};
  if (!GetScreenInfo(info)) {
    return false;
  }
  // 尺寸不符时内部重新分配；失败则 frame 保持原状（与 Frame::Reset 语义一致）
  if (!frame.Reset(info.width, info.height)) {
    return false;
  }

  ScreenDc screen_dc;
  if (!screen_dc) {
    return false;
  }
  MemoryDc mem_dc(screen_dc.get());
  if (!mem_dc) {
    return false;
  }
  CompatibleBitmap bitmap(screen_dc.get(), info.width, info.height);
  if (!bitmap) {
    return false;
  }

  // 选入内存画布；记住旧对象，收尾时还原
  const HGDIOBJ old_object = SelectObject(mem_dc.get(), bitmap.get());
  BitBlt(mem_dc.get(), 0, 0, info.width, info.height, screen_dc.get(), 0, 0,
         SRCCOPY);
  // 绘制一结束就还原：GetDIBits 直接按位图句柄读取，不再依赖选中状态
  SelectObject(mem_dc.get(), old_object);

  // biHeight 为负：数据自上而下，第一行就是屏幕顶部
  BITMAPINFO bmi{};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = info.width;
  bmi.bmiHeader.biHeight = -info.height;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;

  if (GetDIBits(mem_dc.get(), static_cast<HBITMAP>(bitmap.get()), 0,
                info.height, frame.data(), &bmi, DIB_RGB_COLORS) == 0) {
    return false;  // GetDIBits 失败
  }
  return true;
}

}  // namespace larc::platform::win
