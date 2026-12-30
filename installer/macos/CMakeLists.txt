# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

# Trình cài 6 trang cho macOS (DhammaKey Installer.app): ngôn ngữ, giới thiệu, điều khoản,
# chọn kiểu gõ mặc định, hỏi tắt bộ gõ khác, tiến trình. Dùng chung MacConflict.mm với
# Bảng điều khiển. Chưa thử trên máy thật — xem installer/macos/DhammaKeyInstallerApp/main.mm.
enable_language(OBJCXX)
set(CMAKE_OBJCXX_STANDARD 17)

add_executable(DhammaKeyInstaller MACOSX_BUNDLE
  DhammaKeyInstallerApp/main.mm
  ${CMAKE_SOURCE_DIR}/platform/macos/MacConflict.mm)
set_source_files_properties(
  DhammaKeyInstallerApp/main.mm
  ${CMAKE_SOURCE_DIR}/platform/macos/MacConflict.mm
  PROPERTIES COMPILE_FLAGS "-fobjc-arc")

set(DK_INSTALLER_VERSION "${PROJECT_VERSION}")   # cùng số phiên bản với bộ gõ Mac và Windows
if(EXISTS "${CMAKE_SOURCE_DIR}/platform/macos/BUILD")
  file(READ "${CMAKE_SOURCE_DIR}/platform/macos/BUILD" DK_INSTALLER_BUILD)
  string(STRIP "${DK_INSTALLER_BUILD}" DK_INSTALLER_BUILD)
endif()

set_target_properties(DhammaKeyInstaller PROPERTIES
  OUTPUT_NAME "DhammaKey Installer"
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
configure_file(DhammaKeyInstallerApp/Info.plist.in "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" @ONLY)

target_include_directories(DhammaKeyInstaller PRIVATE
  ${CMAKE_SOURCE_DIR}/core/include
  ${CMAKE_SOURCE_DIR}/platform/macos)
target_link_libraries(DhammaKeyInstaller PRIVATE
  "-framework Cocoa" "-framework Carbon")

# Biểu tượng ứng dụng: dùng chung icon.icns của bộ gõ (bánh xe/ṃ) cho tới khi có biểu tượng riêng.
if(EXISTS "${CMAKE_SOURCE_DIR}/platform/macos/Resources/icon.icns")
  target_sources(DhammaKeyInstaller PRIVATE ${CMAKE_SOURCE_DIR}/platform/macos/Resources/icon.icns)
  set_source_files_properties(${CMAKE_SOURCE_DIR}/platform/macos/Resources/icon.icns
    PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()
