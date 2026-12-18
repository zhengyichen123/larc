#include <iostream>
#include <chrono>

#include "core/frame.h"
#include "core/frame_io.h"
#include "platform/win/capturer_factory.h"
#include "platform/win/renderer.h"

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    // 工厂探测：DXGI 优先，失败回退 GDI；上层只持有接口指针
    auto capturer = larc::platform::win::CreateScreenCapturer();
    if (capturer == nullptr)
    {
        std::cerr << "所有采集方案均初始化失败\n";
        return 1;
    }
    larc::platform::win::Renderer renderer;

    if (!renderer.Init(capturer->width(), capturer->height()))
    {
        std::cerr << "初始化渲染器失败\n";
        return 1;
    }

    // 主循环：抓一帧 → 画一帧 → 顺便处理窗口消息；关窗后退出
    larc::Frame frame;
    int fail_count = 0;
    while (renderer.PumpMessages())
    {
        auto t0 = std::chrono::steady_clock::now();
        if (!capturer->CaptureFrame(frame))
        {
            // 采集失败的帧不渲染（避免画脏数据）；
            // 连续失败达阈值才退出——DPI 切换等短暂抖动不应终止程序
            if (++fail_count >= 30)
            {
                std::cerr << "连续 " << fail_count << " 次抓帧失败，退出\n";
                break;
            }
            continue;
        }
        fail_count = 0;
        auto t1 = std::chrono::steady_clock::now();
        renderer.RenderFrame(frame);
        auto t2 = std::chrono::steady_clock::now();
        // 每 60 帧打印一次，避免刷屏
        static int count = 0;
        if (++count % 60 == 0)
        {
            const double capture_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            const double render_ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
            std::cout << "=======================================" << "\n";
            std::cout << "单帧采集耗时: " << capture_ms << " ms\n";
            std::cout << "单帧渲染耗时: " << render_ms << " ms\n";
        }
    }
    return 0;
}