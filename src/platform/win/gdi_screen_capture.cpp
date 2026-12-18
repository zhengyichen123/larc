#include "gdi_screen_capture.h"

namespace larc::platform::win
{

  GdiScreenCapturer::GdiScreenCapturer()
  {
    // DPI 感知：否则 GetDeviceCaps 返回缩放后的逻辑分辨率(老程序用的分辨率标准)。
    SetProcessDPIAware();
  }

  GdiScreenCapturer::~GdiScreenCapturer()
  {
    // 释放资源：还原选中对象 → 删位图 → 删内存 DC
    Release();
  }

  bool GdiScreenCapturer::Init()
  {
    mem_dc_ = CreateCompatibleDC(nullptr);
    if (mem_dc_ == nullptr)
    {
      return false;
    }
    screen_dc_ = GetDC(nullptr);
    if (screen_dc_ == nullptr)
    {
      DeleteDC(mem_dc_);
      mem_dc_ = nullptr;
      return false;
    }
    int width = GetDeviceCaps(screen_dc_, HORZRES);
    int height = GetDeviceCaps(screen_dc_, VERTRES);
    bitmap_ = CreateCompatibleBitmap(screen_dc_, width, height);
    if (bitmap_ == nullptr)
    {
      DeleteDC(mem_dc_);
      mem_dc_ = nullptr;
      DeleteDC(screen_dc_);
      screen_dc_ = nullptr;
      return false;
    }
    old_object_ = SelectObject(mem_dc_, bitmap_);
    width_ = width;
    height_ = height;
    return true;
  }

  bool GdiScreenCapturer::GetScreenInfo()
  {
    // 每帧查询的真实尺寸
    if (screen_dc_ != nullptr)
      DeleteDC(screen_dc_);
    screen_dc_ = GetDC(nullptr);
    if (screen_dc_ == nullptr)
    {
      return false;
    }
    width_ = GetDeviceCaps(screen_dc_, HORZRES);
    height_ = GetDeviceCaps(screen_dc_, VERTRES);
    return true;
  }

  void GdiScreenCapturer::Release()
  {
    // 释放资源：还原选中对象 → 删位图 → 删内存 DC
    if (bitmap_ != nullptr)
    {
      SelectObject(mem_dc_, old_object_);
      DeleteObject(bitmap_);
      bitmap_ = nullptr;
    }
    if (mem_dc_ != nullptr)
    {
      DeleteDC(mem_dc_);
      mem_dc_ = nullptr;
    }
    if (screen_dc_ != nullptr)
    {
      DeleteDC(screen_dc_);
      screen_dc_ = nullptr;
    }
  }

  bool GdiScreenCapturer::UpdateDPI()
  {
    Release();
    return Init();
  }

  bool GdiScreenCapturer::CaptureFrame(Frame &frame)
  {
    // 错误判断
    if (width_ == 0 || mem_dc_ == nullptr || bitmap_ == nullptr || height_ == 0)
    {
      return false;
    }
    // 回读 DWM 合成结果到内存 DC 画布
    if (BitBlt(mem_dc_, 0, 0, width_, height_, screen_dc_, 0, 0,
               SRCCOPY) == 0)
    {
      return false;
    }
    // 32bpp 取像素：负 biHeight = 自上而下行序，与 Frame 契约一致
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width_;
    bmi.bmiHeader.biHeight = -height_;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    if (GetDIBits(mem_dc_, bitmap_, 0, height_, frame.data(), &bmi,
                  DIB_RGB_COLORS) == 0)
    {
      return false;
    }
    return true;
  }

} // namespace larc::platform::win
