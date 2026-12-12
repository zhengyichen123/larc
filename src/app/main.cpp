#include <iostream>

#include "core/frame.h"
#include "core/frame_io.h"
#include "platform/win/screen_capture.h"

int main() {
    SetConsoleOutputCP(CP_UTF8);
    larc::platform::win::ScreenCapturer capturer;

    larc::platform::win::ScreenInfo info{};
    if (!capturer.GetScreenInfo(info)) {
        std::cerr << "获取屏幕信息失败\n";
        return 1;
    }
    std::cout << "width: " << info.width << "\n"
                << "height: " << info.height << "\n"
                << "bpp: " << info.bpp << "\n";

    larc::Frame frame;
    if (!capturer.CaptureFrame(frame)) {
        std::cerr << "抓帧失败\n";
        return 1;
    }
    std::cout << "stride: " << frame.stride() << "\n"
                << "size_bytes: " << frame.size_bytes() << "\n";
    const auto* pixel = frame.data();
    std::cout << "左上角像素 BGRA: " << static_cast<int>(pixel[0]) << " "
                << static_cast<int>(pixel[1]) << " "
                << static_cast<int>(pixel[2]) << " "
                << static_cast<int>(pixel[3]) << "\n";
    
    if(!larc::WriteBmp(frame, "./test.bmp")){
        std::cerr << "write BMP failed !" << "\n";
        return 1;
    }
    std::cout << "success !!!" << "\n";
}