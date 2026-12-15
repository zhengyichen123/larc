#pragma once

#include "core/screen_capture.h"

#include <d3d11.h>
#include <dxgi1_2.h>

namespace larc::platform::win {

// DXGI Desktop Duplication 采集器：
// 直接拿 DWM 维护的桌面纹理，替代 GDI 的"回读合成结果"路径
class DxgiScreenCapturer : public ScreenCapturer {
public:
    DxgiScreenCapturer();
    ~DxgiScreenCapturer() override;

    bool Init() override;
    bool GetScreenInfo(ScreenInfo& info) override;
    bool CaptureFrame(Frame& frame) override;

private:
    // 建链：D3D11 设备 → 适配器 → 父工厂 → 输出 → Duplication
    // 幂等：已建好则直接返回 true
    bool EnsureDuplication();

    // 释放整条 COM 链（严格逆序，AGENTS.md 6.4）
    void ReleaseDuplication();

    // 成员全部是裸 COM 指针：成对配对靠 Ensure/Release 纪律管理，
    // 与 GDI 版的"严格成对释放"同一哲学；后续可封装 RAII 包装类
    IDXGIFactory1* factory_ = nullptr;
    IDXGIAdapter* adapter_ = nullptr;
    IDXGIOutput* output_ = nullptr;
    IDXGIOutput1* output1_ = nullptr;
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    IDXGIOutputDuplication* duplication_ = nullptr;

    // AcquireNextFrame 返回的桌面资源：每帧 ReleaseFrame 后失效
    IDXGIResource* desktop_resource_ = nullptr;
    // CPU 可读的暂存纹理：尺寸缓存复用，变化才重建（同 EnsureBitmap 的缓存哲学）
    ID3D11Texture2D* staging_texture_ = nullptr;
    int staging_width_ = 0;
    int staging_height_ = 0;
};

}  // namespace larc::platform::win
