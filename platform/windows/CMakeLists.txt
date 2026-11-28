# SPDX-FileCopyrightText: 2026 Ujudhammo
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Ujudhammo. See LICENSE.

# Bộ gõ TSF cho Windows 7 SP1 → Windows 11 (x86 và x64)
add_library(DhammaKey SHARED
  DllMain.cpp
  TextService.cpp
  LangBar.cpp
  MenuArt.cpp
  Conflict.cpp
  Guard.cpp
  Hud.cpp
  ${CMAKE_SOURCE_DIR}/core/loader/dk_core_loader.cpp
  DhammaKey.def
  DhammaKey.rc)
target_link_libraries(DhammaKey PRIVATE dkcore dkpatch ole32 oleaut32 uuid advapi32 user32 gdi32 shell32 gdiplus oleacc uxtheme)
target_include_directories(DhammaKey PRIVATE ${CMAKE_SOURCE_DIR}/core/include ${CMAKE_SOURCE_DIR}/core/loader)
set_target_properties(DhammaKey PROPERTIES OUTPUT_NAME "DhammaKey")
# Số phiên bản cho thông tin tệp (DhammaKey.rc) lấy từ project VERSION ở CMakeLists.txt gốc
file(READ "${CMAKE_SOURCE_DIR}/platform/windows/BUILD" DK_WIN_BUILD)   # số bản dựng Windows (26/11/2026)
string(STRIP "${DK_WIN_BUILD}" DK_WIN_BUILD)
target_compile_definitions(DhammaKey PRIVATE DKX_BUNDLED_VERSION="${PROJECT_VERSION}.${DK_WIN_BUILD}")
target_compile_definitions(DhammaKey PRIVATE DK_BUILD="${DK_WIN_BUILD}" DK_VER_BUILD=${DK_WIN_BUILD})
target_compile_definitions(DhammaKey PRIVATE DK_VERSION="${PROJECT_VERSION}"
  DK_VER_MAJOR=${PROJECT_VERSION_MAJOR} DK_VER_MINOR=${PROJECT_VERSION_MINOR} DK_VER_PATCH=${PROJECT_VERSION_PATCH})
