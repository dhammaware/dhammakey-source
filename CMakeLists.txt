# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

cmake_minimum_required(VERSION 3.16)
project(DhammaKey VERSION 0.4.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  # Chỉ áp cho C/C++ — trình biên dịch tài nguyên (rc.exe) không nhận các tuỳ chọn này
  add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:/utf-8> $<$<COMPILE_LANGUAGE:C,CXX>:/W4>)
  # Chạy được từ Windows 7 SP1
  add_compile_definitions(_WIN32_WINNT=0x0601 WINVER=0x0601 UNICODE _UNICODE)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # không cần cài VC++ runtime
else()
  add_compile_options(-Wall -Wextra)
endif()

# ---- Lõi ----
add_library(dkcore STATIC
  core/src/vn.cpp
  core/src/pali.cpp
  core/src/engine.cpp
  core/src/charset.cpp
  core/src/capi.cpp)
target_include_directories(dkcore PUBLIC core/include)
set_target_properties(dkcore PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Lõi dạng thư viện động: đây là phần được gói vào bản vá (core/<phiên bản>/). Vỏ bộ gõ (core/loader) nạp nó khi đã kiểm chữ ký.
# Tên tệp: DhammaKeyCore.dll (Windows), libDhammaKeyCore.dylib (macOS), libDhammaKeyCore.so (Linux).
add_library(dkcore_shared SHARED
  core/src/vn.cpp core/src/pali.cpp core/src/engine.cpp core/src/charset.cpp core/src/capi.cpp)
target_include_directories(dkcore_shared PUBLIC core/include)
set_target_properties(dkcore_shared PROPERTIES OUTPUT_NAME "DhammaKeyCore")
target_compile_definitions(dkcore_shared PRIVATE DK_BUILD_SHARED)   # Windows: xuất các hàm dk_* ra DLL

# ---- Mô-đun Hán (Pinyin → chữ Hán Giản/Phồn): thư viện riêng, KHÔNG nằm trong lõi Việt/Pāli (không đổi ABI) ----
add_library(dkhan STATIC core/src/han/han.cpp)
target_include_directories(dkhan PUBLIC core/include)
set_target_properties(dkhan PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---- Cập nhật vá: kiểm chữ ký Ed25519, đọc bản kê, dựng thư mục phiên bản (doc "DhammaKey — Cập nhật vá 1.0") ----
add_library(dkpatch STATIC core/patch/dk_patch.cpp core/patch/monocypher.c core/patch/monocypher-ed25519.c)
target_include_directories(dkpatch PUBLIC core/patch)
set_target_properties(dkpatch PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---- Thử vỏ nạp lõi (Linux/macOS; chạy bằng tools/release/test_loader.sh) ----
if(UNIX)
  add_executable(dk_loader_test core/tests/loader_test.cpp core/loader/dk_core_loader.cpp)
  target_include_directories(dk_loader_test PRIVATE core/loader)
  target_compile_definitions(dk_loader_test PRIVATE DKX_BUNDLED_VERSION="0.0.0.1" DKX_TEST_ROOT_ENV DKX_TEST_KEY_ENV)
  target_link_libraries(dk_loader_test PRIVATE dkcore dkpatch ${CMAKE_DL_LIBS})
endif()

# ---- Kiểm thử ----
enable_testing()
add_executable(dk_tests core/tests/test_main.cpp)
target_link_libraries(dk_tests PRIVATE dkcore)
add_test(NAME core COMMAND dk_tests)
# Bảng chữ giao diện: đủ mọi ngôn ngữ
add_executable(strings_test core/tests/strings_test.cpp)
add_test(NAME strings COMMAND strings_test)
# Mô-đun Hán: dựng bảng thử bằng công cụ rồi chạy kiểm thử; thêm kiểm chặn mã mạng/ghi tệp trong core/src/han
find_package(Python3 QUIET COMPONENTS Interpreter)
add_executable(han_test core/tests/han/han_test.cpp)
target_link_libraries(han_test PRIVATE dkhan)
add_test(NAME han_sources COMMAND ${CMAKE_COMMAND} -DHAN_DIR=${CMAKE_SOURCE_DIR}/core/src/han -P ${CMAKE_SOURCE_DIR}/core/tests/han/check_han_sources.cmake)
if(Python3_FOUND)
  add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/han_fixture.bin
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py
            --rime ${CMAKE_SOURCE_DIR}/tools/han/fixture/fixture.dict.yaml
            --opencc ${CMAKE_SOURCE_DIR}/tools/han/fixture --out ${CMAKE_BINARY_DIR}/han_fixture.bin
    DEPENDS tools/han/build_han_data.py tools/han/fixture/fixture.dict.yaml tools/han/fixture/STCharacters.txt tools/han/fixture/STPhrases.txt)
  add_custom_target(han_fixture ALL DEPENDS ${CMAKE_BINARY_DIR}/han_fixture.bin)
  add_dependencies(han_test han_fixture)
  add_test(NAME han COMMAND han_test ${CMAKE_BINARY_DIR}/han_fixture.bin)
endif()
# Thử cập nhật vá trọn vòng (cần python3 + cryptography): tools/release/test_patch.sh
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_FOUND AND NOT WIN32)
  add_test(NAME patch COMMAND bash ${CMAKE_SOURCE_DIR}/tools/release/test_patch.sh)
endif()

# ---- Công cụ gõ thử trên dòng lệnh ----
add_executable(dkdemo tools/dkdemo.cpp)
target_link_libraries(dkdemo PRIVATE dkcore)

# ---- Windows: bộ gõ TSF ----
if(WIN32)
  add_subdirectory(platform/windows)
  # Chương trình nhỏ kiểm bộ gõ đã cài nạp được vào tiến trình x86 / x64 / arm64 (CI Windows ARM)
  add_executable(dkprobe tools/probe/dkprobe.cpp)
  target_link_libraries(dkprobe PRIVATE ole32 psapi)
endif()

# ---- macOS: bộ gõ Input Method Kit (khung đầu tiên, chưa thử trên máy thật) ----
if(APPLE)
  add_subdirectory(platform/macos)
  add_subdirectory(installer/macos)   # trình cài 6 trang (DhammaKey Installer.app), chưa thử trên máy thật
endif()

# ---- Linux: bộ gõ IBus ----
if(UNIX AND NOT APPLE)
  add_subdirectory(platform/linux)
endif()

# ---- Cửa sổ cài đặt (Qt 5.15) — chỉ biên dịch khi tìm thấy Qt ----
#   cmake -S . -B build-x64 -A x64 -DCMAKE_PREFIX_PATH=C:/Qt/5.15.2/msvc2019_64
# Bảng điều khiển: Qt 5.15 (Windows, macOS Intel) hoặc Qt 6 (macOS Apple Silicon:
# Qt 5.15.2 dựng sẵn chỉ có x86_64). Tìm Qt 5 trước; không có thì tìm Qt 6.
find_package(Qt5 5.15 COMPONENTS Widgets Network QUIET)
if(Qt5Widgets_FOUND)
  set(DK_QT Qt5)
else()
  find_package(Qt6 6.2 COMPONENTS Widgets Network QUIET)
  if(Qt6Widgets_FOUND)
    set(DK_QT Qt6)
  endif()
endif()
if(DK_QT)
  message(STATUS "Bang dieu khien dung ${DK_QT}")
  add_compile_definitions(NOMINMAX)
  add_subdirectory(settings)
else()
  message(STATUS "Khong thay Qt 5.15 hoac Qt 6: bo qua cua so cai dat (them -DCMAKE_PREFIX_PATH=C:/Qt/5.15.2/msvc2019_64)")
endif()
