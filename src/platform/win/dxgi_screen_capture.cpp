#include "dxgi_screen_capture.h"

#include <cstring>
#include <iostream>

namespace larc::platform::win
{

  DxgiScreenCapturer::DxgiScreenCapturer()
  {
    // DPI 感知必须在任何屏幕查询之前（物理像素坐标的前提）
    SetProcessDPIAware();
    // COM 线程初始化：整条 DXGI 链路的前提，析构时 CoUninitialize 配对
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  }

  DxgiScreenCapturer::~DxgiScreenCapturer()
  {
    ReleaseDuplication();
    CoUninitialize();
  }

  bool DxgiScreenCapturer::Init()
  {
    bool result = EnsureDuplication();
    GetScreenInfo();
    return result;
  }

  bool DxgiScreenCapturer::GetScreenInfo()
  {
    // DesktopCoordinates 是物理像素区间（右边-左边即宽度）
    DXGI_OUTPUT_DESC output_desc{};
    if (output_ == nullptr || !SUCCEEDED(output_->GetDesc(&output_desc)))
    {
      return false;
    }
    width_ = output_desc.DesktopCoordinates.right -
                 output_desc.DesktopCoordinates.left;
    height_ = output_desc.DesktopCoordinates.bottom -
                  output_desc.DesktopCoordinates.top;
    return true;
  }

  bool DxgiScreenCapturer::EnsureDuplication()
  {
    if (duplication_ != nullptr)
    {
      return true; // 幂等：链已建好
    }

    // 先清掉旧链（重复调用或重建路径不会泄漏）
    ReleaseDuplication();

    // 0. 预建一个设备只为拿工厂（MinGW 不定义 CLSID_DXGIFactory1，
    //    走"设备→适配器→父工厂"路线；工厂拿到后设备即弃）
    const D3D_FEATURE_LEVEL feature_levels[] = {D3D_FEATURE_LEVEL_11_0};
    ID3D11Device *probe_device = nullptr;
    ID3D11DeviceContext *probe_context = nullptr;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                 feature_levels,
                                 ARRAYSIZE(feature_levels), D3D11_SDK_VERSION,
                                 &probe_device, nullptr, &probe_context)) ||
        probe_device == nullptr)
    {
      std::cout << "DXGI 建链失败: 探测设备创建失败" << std::endl;
      return false;
    }
    IDXGIDevice *probe_dxgi_device = nullptr;
    HRESULT hr = probe_device->QueryInterface(__uuidof(IDXGIDevice),
                                              reinterpret_cast<void **>(&probe_dxgi_device));
    IDXGIAdapter *probe_adapter = nullptr;
    if (SUCCEEDED(hr) && probe_dxgi_device != nullptr &&
        SUCCEEDED(probe_dxgi_device->GetAdapter(&probe_adapter)) &&
        SUCCEEDED(probe_adapter->GetParent(__uuidof(IDXGIFactory1),
                                           reinterpret_cast<void **>(&factory_))))
    {
      // 工厂引用已由 GetParent 写入成员，探测资源全部释放
    }
    if (probe_dxgi_device != nullptr)
    {
      probe_dxgi_device->Release();
    }
    if (probe_adapter != nullptr)
    {
      probe_adapter->Release();
    }
    if (probe_context != nullptr)
    {
      probe_context->Release();
    }
    if (probe_device != nullptr)
    {
      probe_device->Release();
    }
    if (factory_ == nullptr)
    {
      std::cout << "DXGI 建链失败: 拿工厂失败" << std::endl;
      return false;
    }

    // 1. 枚举全部适配器×全部输出：混合 GPU 系统里 Desktop Duplication
    //    只支持核显（D3D11CreateDevice(HARDWARE) 可能绑到独显而失败），
    //    逐个尝试 DuplicateOutput，命中即用——顺带支持多显示器
    for (UINT adapter_index = 0;; ++adapter_index)
    {
      // 现代驱动推荐 EnumAdapters1（IDXGIAdapter1）：部分混合 GPU 驱动
      // 对旧版 EnumAdapters 的输出枚举支持退化（枚举到核显却零输出）
      IDXGIAdapter1* adapter = nullptr;
      if (FAILED(factory_->EnumAdapters1(adapter_index, &adapter)))
      {
        break; // 枚举耗尽
      }
      // 身份诊断：打印适配器名称与厂商 ID（Intel=0x8086 NVIDIA=0x10de）
      DXGI_ADAPTER_DESC1 adapter_desc{};
      if (SUCCEEDED(adapter->GetDesc1(&adapter_desc))) {
        char desc_name[128] = {};
        for (UINT i = 0; i < 128 && adapter_desc.Description[i] != L'\0'; ++i) {
          desc_name[i] = static_cast<char>(adapter_desc.Description[i]);
        }
        std::cout << "  枚举到适配器 " << adapter_index << ": " << desc_name
                  << " (厂商 0x" << std::hex << adapter_desc.VendorId
                  << std::dec << ")" << std::endl;
      }
      for (UINT output_index = 0;; ++output_index)
      {
        IDXGIOutput* output = nullptr;
        // 记录失败 HRESULT：区分"真的没有输出"（DXGI_ERROR_NOT_FOUND）
        // 与其他接口层错误，为驱动层问题保留诊断证据
        HRESULT hr = adapter->EnumOutputs(output_index, &output);
        if (FAILED(hr)) {
          if (output_index == 0) {
            std::cout << "  适配器 " << adapter_index << ": 无可用输出"
                      << " (EnumOutputs HRESULT 0x" << std::hex
                      << static_cast<unsigned>(hr) << std::dec << ")"
                      << std::endl;
          }
          break;  // 该适配器的输出枚举耗尽
        }
        IDXGIOutput1 *output1 = nullptr;
        if (FAILED(output->QueryInterface(__uuidof(IDXGIOutput1),
                                          reinterpret_cast<void **>(&output1))))
        {
          std::cout << "  适配器 " << adapter_index << " 输出 " << output_index
                    << ": QueryInterface(IDXGIOutput1) 失败" << std::endl;
          output->Release();
          continue;
        }
        ID3D11Device *device = nullptr;
        ID3D11DeviceContext *context = nullptr;
        if (FAILED(D3D11CreateDevice(adapter, D3D_DRIVER_TYPE_UNKNOWN,
                                     nullptr, 0, feature_levels,
                                     ARRAYSIZE(feature_levels),
                                     D3D11_SDK_VERSION, &device, nullptr,
                                     &context)))
        {
          std::cout << "  适配器 " << adapter_index << " 输出 " << output_index
                    << ": D3D11CreateDevice 失败" << std::endl;
          if (context != nullptr)
          {
            context->Release();
          }
          if (device != nullptr)
          {
            device->Release();
          }
          output1->Release();
          output->Release();
          continue;
        }
        HRESULT hr_dup = output1->DuplicateOutput(device, &duplication_);
        if (FAILED(hr_dup) || duplication_ == nullptr)
        {
          std::cout << "  适配器 " << adapter_index << " 输出 " << output_index
                    << ": DuplicateOutput 失败 (0x" << std::hex
                    << static_cast<unsigned>(hr_dup) << std::dec << ")"
                    << std::endl;
          if (device != nullptr)
          {
            device->Release();
          }
          if (context != nullptr)
          {
            context->Release();
          }
          if (duplication_ != nullptr)
          {
            duplication_->Release();
            duplication_ = nullptr;
          }
          output1->Release();
          output->Release();
          continue;
        }
        // 命中：接管全部局部引用为成员（不再 Release）
        adapter_ = adapter;
        output_ = output;
        output1_ = output1;
        device_ = device;
        context_ = context;
        std::cout << "DXGI 建链成功: 适配器 " << adapter_index
                  << " 输出 " << output_index << std::endl;
        return true;
      }
      adapter->Release();
    }

    std::cout << "DXGI 建链失败: 所有适配器/输出均不支持 Desktop Duplication" << std::endl;
    return false;
  }

  void DxgiScreenCapturer::ReleaseDuplication()
  {
    // 严格逆序：staging → duplication → D3D 上下文/设备 → 输出 → 适配器 → 工厂
    if (staging_texture_ != nullptr)
    {
      staging_texture_->Release();
      staging_texture_ = nullptr;
    }
    if (duplication_ != nullptr)
    {
      duplication_->Release();
      duplication_ = nullptr;
    }
    if (context_ != nullptr)
    {
      context_->Release();
      context_ = nullptr;
    }
    if (device_ != nullptr)
    {
      device_->Release();
      device_ = nullptr;
    }
    if (output1_ != nullptr)
    {
      output1_->Release();
      output1_ = nullptr;
    }
    if (output_ != nullptr)
    {
      output_->Release();
      output_ = nullptr;
    }
    if (adapter_ != nullptr)
    {
      adapter_->Release();
      adapter_ = nullptr;
    }
    if (factory_ != nullptr)
    {
      factory_->Release();
      factory_ = nullptr;
    }
  }

  bool DxgiScreenCapturer::CaptureFrame(Frame &frame)
  {
    if (!EnsureDuplication())
    {
      return false;
    }

    DXGI_OUTDUPL_FRAME_INFO frame_info{};
    IDXGIResource *desktop_resource = nullptr;
    // 500ms 超时：桌面静止时 AcquireNextFrame 阻塞等数据变化
    if (FAILED(duplication_->AcquireNextFrame(500, &frame_info,
                                              &desktop_resource)) ||
        desktop_resource == nullptr)
    {
      // 分辨率变化/UAC/全屏应用会触发 ACCESS_LOST：重建后重试一次
      ReleaseDuplication();
      if (!EnsureDuplication() || FAILED(duplication_->AcquireNextFrame(500, &frame_info, &desktop_resource)) ||
          desktop_resource == nullptr)
      {
        return false;
      }
    }

    // acquire/release 配对守卫：acquire 已发生后，之后任何失败路径
    // 都由守卫析构统一 ReleaseFrame——单一出口，杜绝漏释放
    // （漏释放会让下帧拿到脏数据，采集器越用越坏）
    struct FrameGuard {
      IDXGIOutputDuplication* dup;
      ~FrameGuard() { dup->ReleaseFrame(); }
    } guard{duplication_};

    // 桌面资源转成 D3D11 纹理才能 CopyResource
    ID3D11Texture2D *desktop_texture = nullptr;
    const bool have_texture = SUCCEEDED(desktop_resource->QueryInterface(
        __uuidof(ID3D11Texture2D),
        reinterpret_cast<void **>(&desktop_texture)));
    desktop_resource->Release(); // AcquireNextFrame 的引用用完即还
    if (!have_texture || desktop_texture == nullptr)
    {
      return false;
    }

    // 分辨率变化检测：帧描述与 staging 缓存不符则重建（同 EnsureBitmap 哲学）
    D3D11_TEXTURE2D_DESC texture_desc{};
    desktop_texture->GetDesc(&texture_desc);
    if (staging_texture_ == nullptr ||
        static_cast<int>(texture_desc.Width) != width_ ||
        static_cast<int>(texture_desc.Height) != height_)
    {
      if (staging_texture_ != nullptr)
      {
        staging_texture_->Release();
        staging_texture_ = nullptr;
      }
      D3D11_TEXTURE2D_DESC staging_desc = texture_desc;
      staging_desc.Usage = D3D11_USAGE_STAGING; // CPU 可读
      staging_desc.BindFlags = 0;               // 不参与 GPU 绑定
      staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
      staging_desc.MiscFlags = 0;
      if (FAILED(device_->CreateTexture2D(&staging_desc, nullptr,
                                          &staging_texture_)))
      {
        desktop_texture->Release();
        return false;
      }
      width_ = static_cast<int>(texture_desc.Width);
      height_ = static_cast<int>(texture_desc.Height);
    }

    // GPU 拷贝：桌面纹理 → staging 纹理
    context_->CopyResource(staging_texture_, desktop_texture);
    desktop_texture->Release();

    // 映射拿 CPU 指针
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(context_->Map(staging_texture_, 0, D3D11_MAP_READ, 0, &mapped)))
    {
      return false;
    }

    const int width = width_;
    const int height = height_;
    if (!frame.Reset(width, height))
    {
      context_->Unmap(staging_texture_, 0);
      return false;
    }

    // 逐行拷贝：rowPitch 可能含对齐填充，整块 memcpy 会错位
    // （BMP 的 stride 概念在 GPU 纹理上同样成立）
    const uint8_t *source = static_cast<const uint8_t *>(mapped.pData);
    uint8_t *destination = frame.data();
    const int row_bytes = width * 4; // BGRA8888
    for (int row = 0; row < height; ++row)
    {
      std::memcpy(destination + row * row_bytes,
                  source + row * mapped.RowPitch, row_bytes);
    }
    context_->Unmap(staging_texture_, 0);

    // ReleaseFrame 由守卫析构统一执行（成功/失败同一出口）
    return true;
  }

} // namespace larc::platform::win
