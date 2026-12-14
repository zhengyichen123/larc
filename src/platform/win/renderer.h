#pragma once

#include <windows.h>

#include "core/frame.h"

namespace larc::platform::win
{

// Win32 渲染器：把 Frame 画进窗口
class Renderer{
public:
    Renderer() = default;
    ~Renderer();

    bool Init(int width, int height); //注册窗口
    bool RenderFrame(const Frame& frame); //渲染帧
    bool PumpMessages(); // 处理一批窗口消息；用户关窗返回 false
private:
    HWND hwnd_ = nullptr; // 窗口句柄
    int width_ = 0;
    int height_ = 0;
};
}