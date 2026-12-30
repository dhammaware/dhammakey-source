# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

# Bộ gõ macOS (InputMethodKit). Khung đầu tiên, chưa thử trên máy thật.
# Cấu hình ví dụ (Intel, macOS 10.13 trở lên):
#   cmake -S . -B build-x64 -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_OSX_DEPLOYMENT_TARGET=10.13
# Apple Silicon (macOS 11 trở lên):
#   cmake -S . -B build-arm64 -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
# (hai biến này phải đặt trên dòng lệnh, trước khi project() chạy)
# Số phiên bản bản Mac = số phiên bản chung của DhammaKey (project VERSION ở CMakeLists.txt gốc), giống Windows
set(DK_MAC_VERSION "${PROJECT_VERSION}")
# Số bản dựng Mac: tệp BUILD, tăng 1 mỗi lần con đẩy mã mới (ZIP của GitHub không có lịch sử git nên không đọc được số commit)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/BUILD" DK_MAC_BUILD)
string(STRIP "${DK_MAC_BUILD}" DK_MAC_BUILD)
enable_language(OBJCXX)
set(CMAKE_OBJCXX_STANDARD 17)

# Biểu tượng thanh menu (Tổng Biên tập chọn 02/12/2026): phím ṃ cố định; bản thử theo chế độ Vi/Pā/EN
option(DK_MAC_MODE_ICONS "Thu bieu tuong thanh menu theo che do (Vi/Pa/EN)" OFF)
if(DK_MAC_MODE_ICONS)
  set(DK_ICON_VIET mode-vi.icns)
  set(DK_ICON_PALI mode-pali.icns)
  set(DK_ICON_OFF mode-off.icns)
else()
  set(DK_ICON_VIET icon.icns)
  set(DK_ICON_PALI icon.icns)
  set(DK_ICON_OFF icon.icns)
endif()
set(DK_RES Resources/icon.icns Resources/mode-vi.icns Resources/mode-pali.icns Resources/mode-off.icns)
set_source_files_properties(${DK_RES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
foreach(L vi en)
  set(S Resources/${L}.lproj/InfoPlist.strings)
  set_source_files_properties(${S} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/${L}.lproj)
  list(APPEND DK_RES ${S})
endforeach()
# Bảng dữ liệu gõ tiếng Hoa (Beta) và ghi công nguồn, đặt trong Resources của bộ gõ
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(DK_HAN_BIN ${CMAKE_CURRENT_BINARY_DIR}/han.bin)
add_custom_command(OUTPUT ${DK_HAN_BIN}
  COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py
          --rime ${CMAKE_SOURCE_DIR}/data/han/pinyin_simp.dict.yaml --opencc ${CMAKE_SOURCE_DIR}/data/han --out ${DK_HAN_BIN}
  DEPENDS ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py ${CMAKE_SOURCE_DIR}/data/han/pinyin_simp.dict.yaml
          ${CMAKE_SOURCE_DIR}/data/han/STCharacters.txt ${CMAKE_SOURCE_DIR}/data/han/STPhrases.txt
  VERBATIM)
list(APPEND DK_RES ${DK_HAN_BIN} ${CMAKE_SOURCE_DIR}/THIRD-PARTY-NOTICES.txt)
set_source_files_properties(${DK_HAN_BIN} ${CMAKE_SOURCE_DIR}/THIRD-PARTY-NOTICES.txt PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
add_executable(DhammaKeyMac MACOSX_BUNDLE main.mm DhammaKeyController.mm MacConflict.mm ${CMAKE_SOURCE_DIR}/core/loader/dk_core_loader.cpp ${DK_RES})
set_target_properties(DhammaKeyMac PROPERTIES
  OUTPUT_NAME "DhammaKey"
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
configure_file(Info.plist.in "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" @ONLY)
target_include_directories(DhammaKeyMac PRIVATE ${CMAKE_SOURCE_DIR}/core/include ${CMAKE_SOURCE_DIR}/core/loader)
target_compile_definitions(DhammaKeyMac PRIVATE DKX_BUNDLED_VERSION="${DK_MAC_VERSION}.${DK_MAC_BUILD}")
target_compile_options(DhammaKeyMac PRIVATE -fobjc-arc)
target_link_libraries(DhammaKeyMac PRIVATE dkcore dkhan dkpatch "-framework Cocoa" "-framework InputMethodKit" "-framework Carbon")
