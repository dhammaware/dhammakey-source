# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

# Cửa sổ cài đặt DhammaKey (Qt 5.15 Widgets)
# Chỉ biên dịch khi tìm thấy Qt:  cmake ... -DCMAKE_PREFIX_PATH=C:\Qt\5.15.2\msvc2019_64
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(DK_SETTINGS_SOURCES main.cpp net.cpp settings.qrc)
# Cập nhật vá: mã đã viết và thử, nhưng chỉ BẬT khi vỏ của nền tảng đã biết đọc current.json (chưa có: xem doc "Cập nhật vá" mục 8).
# DK_PATCH_ENABLE=ON  : --silent-update tải và đặt bản vá, có công tắc "Tự cập nhật".
# DK_PATCH_TEST=ON    : cho phép đặt máy chủ, khoá và thư mục thử bằng biến môi trường (CHỈ để thử, không dùng khi phát hành).
option(DK_PATCH_ENABLE "Bat cap nhat va" OFF)
option(DK_PATCH_TEST "Cho phep thu cap nhat va bang bien moi truong" OFF)
# Biên dịch thẳng mã dkpatch vào Bảng điều khiển (không nối thư viện tĩnh dkpatch): thư viện ấy dựng với thư viện chạy
# tĩnh (/MT) cho DLL bộ gõ, còn Bảng điều khiển dùng /MD của Qt; nối lẫn gây lỗi LNK2038 trên Windows.
# Công cụ chuyển mã văn bản: biên dịch thẳng phần đổi mã của lõi (cùng lý do /MT–/MD như dkpatch ở dưới)
list(APPEND DK_SETTINGS_SOURCES ${CMAKE_SOURCE_DIR}/core/src/charset.cpp ${CMAKE_SOURCE_DIR}/core/src/vn.cpp)
list(APPEND DK_SETTINGS_SOURCES patch_update.cpp
     ${CMAKE_SOURCE_DIR}/core/patch/dk_patch.cpp ${CMAKE_SOURCE_DIR}/core/patch/monocypher.c ${CMAKE_SOURCE_DIR}/core/patch/monocypher-ed25519.c)
if(APPLE)
  list(APPEND DK_SETTINGS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/res/DhammaKey.icns)
endif()
if(WIN32)
  list(APPEND DK_SETTINGS_SOURCES
       ${CMAKE_SOURCE_DIR}/platform/windows/Conflict.cpp
       settings.rc)
endif()

if(APPLE)
  enable_language(OBJCXX)
  list(APPEND DK_SETTINGS_SOURCES ${CMAKE_SOURCE_DIR}/platform/macos/mac_store.mm
       ${CMAKE_SOURCE_DIR}/platform/macos/MacConflict.mm)
  set_source_files_properties(${CMAKE_SOURCE_DIR}/platform/macos/MacConflict.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
endif()

if(APPLE)
  add_executable(DhammaKeySettings MACOSX_BUNDLE ${DK_SETTINGS_SOURCES})
  set_target_properties(DhammaKeySettings PROPERTIES
    OUTPUT_NAME "DhammaKey Settings"
    MACOSX_BUNDLE_BUNDLE_NAME "DhammaKey Settings"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.dhammaware.dhammakey.settings"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_COPYRIGHT "Copyright © 2026 Devamanussānaṃ"
    MACOSX_BUNDLE_ICON_FILE "DhammaKey"   # bánh xe Pháp cam (bộ nhận diện 2.0)
    RESOURCE "${CMAKE_CURRENT_SOURCE_DIR}/res/DhammaKey.icns")
else()
  add_executable(DhammaKeySettings WIN32 ${DK_SETTINGS_SOURCES})
  if(UNIX)
    set_target_properties(DhammaKeySettings PROPERTIES OUTPUT_NAME "dhammakey-settings")
  endif()
endif()
if(APPLE)
  target_link_libraries(DhammaKeySettings PRIVATE "-framework Foundation" "-framework AppKit" "-framework Carbon")
  target_include_directories(DhammaKeySettings PRIVATE ${CMAKE_SOURCE_DIR}/platform/macos)
endif()
target_link_libraries(DhammaKeySettings PRIVATE ${DK_QT}::Widgets)
target_include_directories(DhammaKeySettings PRIVATE ${CMAKE_SOURCE_DIR}/core/patch)
if(DK_PATCH_ENABLE)
  target_compile_definitions(DhammaKeySettings PRIVATE DK_PATCH_ENABLE)
endif()
if(DK_PATCH_TEST)
  target_compile_definitions(DhammaKeySettings PRIVATE DK_PATCH_TEST)
endif()
if(NOT WIN32)
  target_link_libraries(DhammaKeySettings PRIVATE ${DK_QT}::Network)   # macOS/Linux dùng Qt Network; Windows dùng WinHTTP
endif()
target_include_directories(DhammaKeySettings PRIVATE
  ${CMAKE_SOURCE_DIR}/core/include
  ${CMAKE_SOURCE_DIR}/platform/windows)
if(UNIX AND NOT APPLE)
  target_include_directories(DhammaKeySettings PRIVATE ${CMAKE_SOURCE_DIR}/platform/linux)
endif()
set(DK_SETTINGS_VERSION "${PROJECT_VERSION}")   # bản Mac cùng số phiên bản với Windows
if(UNIX AND NOT APPLE)
  file(READ "${CMAKE_SOURCE_DIR}/platform/linux/phien-ban.txt" DK_SETTINGS_VERSION)   # Linux: bản đầu mang số 0.4.0
  string(STRIP "${DK_SETTINGS_VERSION}" DK_SETTINGS_VERSION)
endif()
# Số bản dựng theo nền tảng (macOS 25/11/2026, Windows 26/11/2026): mọi thay đổi đều phải tăng số này.
if(APPLE)
  set(DK_BUILD_FILE "${CMAKE_SOURCE_DIR}/platform/macos/BUILD")
elseif(WIN32)
  set(DK_BUILD_FILE "${CMAKE_SOURCE_DIR}/platform/windows/BUILD")
elseif(UNIX)
  set(DK_BUILD_FILE "${CMAKE_SOURCE_DIR}/platform/linux/BUILD")
endif()
if(DK_BUILD_FILE AND EXISTS "${DK_BUILD_FILE}")
  file(READ "${DK_BUILD_FILE}" DK_SETTINGS_BUILD)
  string(STRIP "${DK_SETTINGS_BUILD}" DK_SETTINGS_BUILD)
  target_compile_definitions(DhammaKeySettings PRIVATE DK_BUILD="${DK_SETTINGS_BUILD}" DK_VER_BUILD=${DK_SETTINGS_BUILD})
endif()
target_compile_definitions(DhammaKeySettings PRIVATE DK_VERSION="${DK_SETTINGS_VERSION}"
  DK_VER_MAJOR=${PROJECT_VERSION_MAJOR} DK_VER_MINOR=${PROJECT_VERSION_MINOR} DK_VER_PATCH=${PROJECT_VERSION_PATCH})

if(WIN32)
  target_link_libraries(DhammaKeySettings PRIVATE advapi32 user32 shell32 dwmapi winhttp)
  # Qt dùng thư viện C++ dạng DLL → chương trình này cũng phải dùng /MD (khác DLL bộ gõ dùng /MT)
  set_property(TARGET DhammaKeySettings PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

  # Sau khi biên dịch: chép thư viện Qt và thư viện C++ (vcruntime140.dll…) vào cạnh tệp .exe,
  # để thư mục này đem đi cài là chạy được ngay, không cần cài thêm gì.
  get_target_property(_qmake ${DK_QT}::qmake IMPORTED_LOCATION)
  get_filename_component(_qtbin "${_qmake}" DIRECTORY)
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
  include(InstallRequiredSystemLibraries)
  add_custom_command(TARGET DhammaKeySettings POST_BUILD
    COMMAND "${_qtbin}/windeployqt.exe" --release --no-translations --no-system-d3d-compiler
            --no-opengl-sw --no-angle --no-compiler-runtime "$<TARGET_FILE:DhammaKeySettings>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}
            "$<TARGET_FILE_DIR:DhammaKeySettings>"
    COMMENT "Deploy Qt + VC++ runtime next to DhammaKeySettings.exe")

  # Giấy phép đi theo bộ cài (bản 0.3.18): bộ cài WiX gom cả thư mục này nên tự có các tệp dưới.
  # Cửa sổ Về chúng tôi mở LICENSE.vi.txt và THIRD-PARTY-NOTICES.txt; LGPL/GPL đi kèm vì có thư viện Qt.
  add_custom_command(TARGET DhammaKeySettings POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/LICENSE"
            "$<TARGET_FILE_DIR:DhammaKeySettings>/LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/LICENSE.vi.md"
            "$<TARGET_FILE_DIR:DhammaKeySettings>/LICENSE.vi.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/THIRD-PARTY-NOTICES.txt"
            "$<TARGET_FILE_DIR:DhammaKeySettings>/THIRD-PARTY-NOTICES.txt"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:DhammaKeySettings>/licenses"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/LICENSES/LGPL-3.0-only.txt"
            "${CMAKE_SOURCE_DIR}/LICENSES/GPL-3.0-only.txt"
            "${CMAKE_SOURCE_DIR}/LICENSES/OFL-1.1.txt"
            "$<TARGET_FILE_DIR:DhammaKeySettings>/licenses"
    COMMENT "Copy license files next to DhammaKeySettings.exe")
endif()
