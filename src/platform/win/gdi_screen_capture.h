#pragma once

#include "core/screen_capture.h"

#include <windows.h>
/*
windows 窗口模型
为了安全，窗口对象(..)的状态由系统内核维护，系统只给上层应用窗口句柄(编号)，用于指定系统操作哪个窗口对象。
并且上层应用只能用系统给定的绘图api(GDI)，给出对象句柄，让系统具体针查该对象并执行具体操作。

ui如何呈现到显示屏的？
每个顶层窗口对象都有一张离屏表面，存在内存或显存中。每个窗口的绘制指令会重定向到其离屏表面，然后由DWM按
每个窗口Z序/透明度..，合成一张桌面纹理，给显示器。
windows系统登录时会自动创建一个桌面窗口，它用位图来绘制壁纸；explorer.exe绘制了任务栏、应用图标...
然后有DWM合成后呈现我们看到的模样。所以当explorer.exe卡死/退出的时候，你的桌面就只剩壁纸和你打开的窗口。

窗口如何处理用户操作？
每个窗口对象只认一个线程，当线程首次调用某个用户或 GDI 函数时，系统会创建线程的消息队列，系统根据用户操作..
构造通知给上层应用，上层应用可以定义处理函数，交给窗口对象。
*/


namespace larc::platform::win {

// GDI 采集器：BitBlt 回读 DWM 合成结果，Win7 / 无 GPU 环境的兜底方案
class GdiScreenCapturer : public ScreenCapturer {
 public:
  GdiScreenCapturer();
  ~GdiScreenCapturer() override;

  bool Init() override;
  void Release();
  bool GetScreenInfo() override;
  bool CaptureFrame(Frame& frame) override;
  bool UpdateDPI();

 private:
  HDC mem_dc_ = nullptr;
  HDC screen_dc_ = nullptr;
  HBITMAP bitmap_ = nullptr;
  HGDIOBJ old_object_ = nullptr;
};

}  // namespace larc::platform::win
