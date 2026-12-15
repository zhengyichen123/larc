# LARC 构建入口（AGENTS.md 6.1：引入 CMake 后不再手敲 g++）
cmake_minimum_required(VERSION 3.15)
project(larc VERSION 1.0 LANGUAGES CXX)

# —— 语言标准 ——
set(CMAKE_CXX_STANDARD 20)           # C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # 强制 C++20，不允许编译器静默降级
set(CMAKE_CXX_EXTENSIONS OFF)        # 关闭 GNU/MSVC 私有扩展，写纯标准 C++

# 编译警告视为错误（AGENTS.md 6.4）；MSVC 对应 /W4 /WX
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
  add_compile_options(-Wall -Wextra -Werror)
endif()

# Win32 宽字符 API：UNICODE 宏让 CreateWindowEx 等映射到 W 版（AGENTS.md 已记录）
add_compile_definitions(UNICODE _UNICODE)

# —— 构建目标 ——
add_executable(larc
  src/app/main.cpp
  src/core/frame.cpp
  src/core/frame_io.cpp
  src/platform/win/capturer_factory.cpp
  src/platform/win/dxgi_screen_capture.cpp
  src/platform/win/gdi_screen_capture.cpp
  src/platform/win/renderer.cpp
)

# 头文件搜索路径：源码内统一写 "core/frame.h"、"platform/win/xxx.h" 形式
target_include_directories(larc PRIVATE src)

# Windows 平台库：GDI32（采集）+ USER32（窗口/消息循环）+ DXGI/D3D11（新采集链路）
if(WIN32)
  # ole32：CoCreateInstance/CoInitializeEx（COM 基础）
  target_link_libraries(larc PRIVATE gdi32 user32 d3d11 dxgi ole32)
endif()

# 可执行文件输出到 项目根目录/bin
set_target_properties(larc PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
