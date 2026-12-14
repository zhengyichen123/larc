#include <windows.h>
#include <iostream>

#include "renderer.h"

namespace larc::platform::win
{
// 窗口过程：Win32 的回调函数，窗口发生事件时系统替你调用它。
// 必须是自由函数（C API 要求），不能是成员函数——
// 所以用 GWLP_USERDATA 把 Renderer* 存进窗口，过程里再取回来。
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam){
    Renderer* renderer = reinterpret_cast<Renderer*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_DESTROY:
            // 用户点了关闭按钮：投递 WM_QUIT，让 GetMessage 返回 0
            PostQuitMessage(0);
            return 0;
        case WM_PAINT: {
            // 窗口需要重绘时触发；先 BeginPaint 再 EndPaint 是强制配对
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            return 0;
        }
        default:
            return DefWindowProc(hwnd, msg, wparam, lparam);  // 系统默认处理
    }
}

Renderer::~Renderer(){
    if(hwnd_){
        DestroyWindow(hwnd_);
    }
}

bool Renderer::Init(int width, int height) {
    std::cout << "Init 被调用\n";

    width_ = width;
    height_ = height;

    // 1. 注册窗口类：窗口的"模板"，lpfnWndProc 指向你的回调
    WNDCLASS wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"LarcRenderer";  // 宽字符字面量，Win32 类名要求
    RegisterClass(&wc);

    // 2. 按模板建窗口
    hwnd_ = CreateWindowEx(0, L"LarcRenderer", L"LARC 远程控制",
                            WS_OVERLAPPEDWINDOW,
                            CW_USEDEFAULT, CW_USEDEFAULT, width, height,
                            nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
    if (!hwnd_) {
        return false;
    }

    // 3. 把 this 存进窗口，消息循环里才能找回自己的 Renderer
    SetWindowLongPtr(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    ShowWindow(hwnd_, SW_SHOW);
    return true;
}

bool Renderer::RenderFrame(const Frame& frame) {
    if (!hwnd_) {
        return false;
    }

    HDC screen_dc = GetDC(hwnd_);
    if (!screen_dc) {
        return false;
    }

    // 双缓冲：内存 DC 画好再整块刷到窗口，避免闪烁
    HDC mem_dc = CreateCompatibleDC(screen_dc);
    HBITMAP bitmap = CreateCompatibleBitmap(screen_dc, frame.width(), frame.height());
    const HGDIOBJ old_object = SelectObject(mem_dc, bitmap);

    // SetDIBits 是 GetDIBits 的反向：把 frame 的 BGRA 字节装进位图
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = frame.width();
    bmi.bmiHeader.biHeight = -frame.height();  // 负数 = 自上而下，和 frame 一致
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    SetDIBits(mem_dc, bitmap, 0, frame.height(), frame.data(), &bmi, DIB_RGB_COLORS);

    // 整块刷到窗口
    BitBlt(screen_dc, 0, 0, frame.width(), frame.height(),
            mem_dc, 0, 0, SRCCOPY);

    // 反向释放：还原选中对象 → 删位图 → 删内存 DC → 释放屏幕 DC
    SelectObject(mem_dc, old_object);
    DeleteObject(bitmap);
    DeleteDC(mem_dc);
    ReleaseDC(hwnd_, screen_dc);
    return true;
}

// 处理一批消息；收到 WM_QUIT（关窗）返回 false
bool Renderer::PumpMessages() {
    MSG msg{};
    if (GetMessage(&msg, nullptr, 0, 0) <= 0) {
        return false;  // WM_QUIT 或错误
    }
    TranslateMessage(&msg);  // 把某些键消息翻译成字符消息
    DispatchMessage(&msg);  // 分发给 WndProc
    return true;
}
} // namespace larc

