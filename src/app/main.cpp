#include <iostream>
#include <chrono>

#include "core/frame.h"
#include "core/frame_io.h"
#include "platform/win/capturer_factory.h"
#include "platform/win/renderer.h"

int main() {
    SetConsoleOutputCP(CP_UTF8);
    // 工厂探测：DXGI 优先，失败回退 GDI；上层只持有接口指针
    auto capturer = larc::platform::win::CreateScreenCapturer();
    if (capturer == nullptr) {
        std::cerr << "所有采集方案均初始化失败\n";
        return 1;
    }
    larc::platform::win::Renderer renderer;

    larc::ScreenInfo info{};
    if (!capturer->GetScreenInfo(info)) {
        std::cerr << "获取屏幕信息失败\n";
        return 1;
    }
    if (!renderer.Init(info.width, info.height)) {
        std::cerr << "初始化渲染器失败\n";
        return 1;
    }

    // 主循环：抓一帧 → 画一帧 → 顺便处理窗口消息；关窗后退出
    larc::Frame frame;
    while (renderer.PumpMessages()) {
        // if (!capturer.CaptureFrame(frame)) {
        //     std::cerr << "抓帧失败\n";
        //     break;
        // }
        auto t0 = std::chrono::steady_clock::now();
        capturer->CaptureFrame(frame);
        auto t1 = std::chrono::steady_clock::now();
        renderer.RenderFrame(frame);
        auto t2 = std::chrono::steady_clock::now();
        // 每 60 帧打印一次，避免刷屏
        static int count = 0;
        if (++count % 60 == 0) {
            const double capture_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            const double render_ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
            std::cout << "=======================================" << "\n";
            std::cout << "单帧采集耗时: " << capture_ms << " ms\n";
            std::cout << "单帧渲染耗时: " << render_ms << " ms\n";
        }
    }
    return 0;
}