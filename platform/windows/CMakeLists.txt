# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

# Bộ gõ TSF cho Windows 7 SP1 → Windows 11 (x86 và x64)
add_library(DhammaKey SHARED
  DllMain.cpp
  TextService.cpp
  LangBar.cpp
  MenuArt.cpp
  Conflict.cpp
  Guard.cpp
  Hud.cpp
  HanWindow.cpp
  ${CMAKE_SOURCE_DIR}/core/loader/dk_core_loader.cpp
  DhammaKey.def
  DhammaKey.rc)
target_link_libraries(DhammaKey PRIVATE dkcore dkpatch dkhan ole32 oleaut32 uuid advapi32 user32 gdi32 shell32 gdiplus oleacc)
target_include_directories(DhammaKey PRIVATE ${CMAKE_SOURCE_DIR}/core/include ${CMAKE_SOURCE_DIR}/core/loader)
set_target_properties(DhammaKey PROPERTIES OUTPUT_NAME "DhammaKey")
# Số phiên bản cho thông tin tệp (DhammaKey.rc) lấy từ project VERSION ở CMakeLists.txt gốc
file(READ "${CMAKE_SOURCE_DIR}/platform/windows/BUILD" DK_WIN_BUILD)   # số bản dựng Windows (26/11/2026)
string(STRIP "${DK_WIN_BUILD}" DK_WIN_BUILD)
target_compile_definitions(DhammaKey PRIVATE DKX_BUNDLED_VERSION="${PROJECT_VERSION}.${DK_WIN_BUILD}")
target_compile_definitions(DhammaKey PRIVATE DK_BUILD="${DK_WIN_BUILD}" DK_VER_BUILD=${DK_WIN_BUILD})
target_compile_definitions(DhammaKey PRIVATE DK_VERSION="${PROJECT_VERSION}"
  DK_VER_MAJOR=${PROJECT_VERSION_MAJOR} DK_VER_MINOR=${PROJECT_VERSION_MINOR} DK_VER_PATCH=${PROJECT_VERSION_PATCH})

# Bộ gõ Hán (Beta): dựng bảng dữ liệu từ data/han rồi nhúng vào DLL làm tài nguyên (chỉ đọc, không cần tệp riêng khi cài).
# Không có Python thì bỏ qua: DLL vẫn dựng, kiểu gõ Hán tự ẩn.
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_FOUND)
  set(DK_HAN_BIN ${CMAKE_CURRENT_BINARY_DIR}/han.bin)
  add_custom_command(OUTPUT ${DK_HAN_BIN}
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py
            --rime ${CMAKE_SOURCE_DIR}/data/han/pinyin_simp.dict.yaml --opencc ${CMAKE_SOURCE_DIR}/data/han --out ${DK_HAN_BIN}
    DEPENDS ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py ${CMAKE_SOURCE_DIR}/data/han/pinyin_simp.dict.yaml
            ${CMAKE_SOURCE_DIR}/data/han/STCharacters.txt ${CMAKE_SOURCE_DIR}/data/han/STPhrases.txt
    COMMENT "Dựng bảng dữ liệu bộ gõ Hán")
  target_sources(DhammaKey PRIVATE ${DK_HAN_BIN})
  set_source_files_properties(DhammaKey.rc PROPERTIES OBJECT_DEPENDS ${DK_HAN_BIN})
  target_include_directories(DhammaKey PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
  target_compile_definitions(DhammaKey PRIVATE DK_HAS_HAN_DATA)
endif()
