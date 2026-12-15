#include "gdi_screen_capture.h"

namespace larc::platform::win {

GdiScreenCapturer::GdiScreenCapturer() {
  // DPI 感知：否则 GetDeviceCaps 返回缩放后的逻辑尺寸（1536×864 而非 1920×1080）
  SetProcessDPIAware();
  // 初始缓存值，运行期以每帧查询为准
  HDC screen_dc = GetDC(nullptr);
  if (screen_dc != nullptr) {
    cached_width_ = GetDeviceCaps(screen_dc, HORZRES);
    cached_height_ = GetDeviceCaps(screen_dc, VERTRES);
    ReleaseDC(nullptr, screen_dc);
  }
}

GdiScreenCapturer::~GdiScreenCapturer() {
  // 严格成对释放（AGENTS.md 6.4）：还原选中对象 → 删位图 → 删内存 DC
  if (bitmap_ != nullptr) {
    SelectObject(mem_dc_, old_object_);
    DeleteObject(bitmap_);
    bitmap_ = nullptr;
  }
  if (mem_dc_ != nullptr) {
    DeleteDC(mem_dc_);
    mem_dc_ = nullptr;
  }
}

bool GdiScreenCapturer::Init() {
  // GDI 无建链步骤：画布在 EnsureBitmap 里懒初始化，这里预热一次
  return EnsureBitmap(cached_width_, cached_height_);
}

bool GdiScreenCapturer::GetScreenInfo(ScreenInfo& info) {
  // 每帧查询的真实尺寸（GetDeviceCaps 是微秒级，不构成开销）
  HDC screen_dc = GetDC(nullptr);
  if (screen_dc == nullptr) {
    return false;
  }
  info.width = GetDeviceCaps(screen_dc, HORZRES);
  info.height = GetDeviceCaps(screen_dc, VERTRES);
  info.bpp = GetDeviceCaps(screen_dc, BITSPIXEL) *
             GetDeviceCaps(screen_dc, PLANES);
  ReleaseDC(nullptr, screen_dc);
  return true;
}

bool GdiScreenCapturer::EnsureBitmap(int width, int height) {
  // 非法尺寸直接拒绝，避免用 0 尺寸反复重建
  if (width <= 0 || height <= 0) {
    return false;
  }
  // 命中缓存：当前屏幕尺寸与缓存一致直接复用
  if (mem_dc_ != nullptr && bitmap_ != nullptr &&
      cached_width_ == width && cached_height_ == height) {
    return true;
  }
  // 尺寸变化或首次调用：释放旧对象后重建
  if (bitmap_ != nullptr) {
    SelectObject(mem_dc_, old_object_);
    DeleteObject(bitmap_);
    bitmap_ = nullptr;
  }
  if (mem_dc_ != nullptr) {
    DeleteDC(mem_dc_);
    mem_dc_ = nullptr;
  }

  mem_dc_ = CreateCompatibleDC(nullptr);
  if (mem_dc_ == nullptr) {
    return false;
  }
  HDC screen_dc = GetDC(nullptr);
  if (screen_dc == nullptr) {
    DeleteDC(mem_dc_);
    mem_dc_ = nullptr;
    return false;
  }
  bitmap_ = CreateCompatibleBitmap(screen_dc, width, height);
  ReleaseDC(nullptr, screen_dc);  // 与 GetDC 严格配对
  if (bitmap_ == nullptr) {
    DeleteDC(mem_dc_);
    mem_dc_ = nullptr;
    return false;
  }
  old_object_ = SelectObject(mem_dc_, bitmap_);
  cached_width_ = width;
  cached_height_ = height;
  return true;
}

bool GdiScreenCapturer::CaptureFrame(Frame& frame) {
  // 每帧查询真实屏幕尺寸：传入缓存值会让比较恒真、重建路径成死代码
  HDC screen_dc = GetDC(nullptr);
  if (screen_dc == nullptr) {
    return false;
  }
  const int width = GetDeviceCaps(screen_dc, HORZRES);
  const int height = GetDeviceCaps(screen_dc, VERTRES);
  if (!EnsureBitmap(width, height)) {
    ReleaseDC(nullptr, screen_dc);
    return false;
  }
  if (!frame.Reset(width, height)) {
    ReleaseDC(nullptr, screen_dc);
    return false;
  }

  // 回读 DWM 合成结果到内存 DC 画布
  BitBlt(mem_dc_, 0, 0, width, height, screen_dc, 0, 0, SRCCOPY);
  ReleaseDC(nullptr, screen_dc);

  // 24bpp BMP 风格取像素：负 biHeight = 自上而下行序，与 Frame 契约一致
  BITMAPINFO bmi{};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = width;
  bmi.bmiHeader.biHeight = -height;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  if (GetDIBits(mem_dc_, bitmap_, 0, height, frame.data(), &bmi,
                DIB_RGB_COLORS) == 0) {
    return false;
  }
  return true;
}

}  // namespace larc::platform::win
