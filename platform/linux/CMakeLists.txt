# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

# Bộ gõ DhammaKey cho Linux (IBus). Cần: libibus-1.0-dev, libglib2.0-dev (pkg-config).
find_package(PkgConfig QUIET)
if(NOT PkgConfig_FOUND)
  message(STATUS "Linux: khong co pkg-config, bo qua bo go IBus")
  return()
endif()
pkg_check_modules(IBUS QUIET ibus-1.0)
if(NOT IBUS_FOUND)
  message(STATUS "Linux: khong thay ibus-1.0 (cai libibus-1.0-dev), bo qua bo go IBus")
  return()
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/BUILD" DK_LINUX_BUILD)
string(STRIP "${DK_LINUX_BUILD}" DK_LINUX_BUILD)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/phien-ban.txt" DK_LINUX_VERSION)
string(STRIP "${DK_LINUX_VERSION}" DK_LINUX_VERSION)

add_library(dklinuxlogic STATIC linux_logic.cpp)
target_include_directories(dklinuxlogic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(dklinuxlogic PUBLIC dkcore dkhan)

add_executable(dk_linux_tests linux_logic_test.cpp)
target_link_libraries(dk_linux_tests PRIVATE dklinuxlogic)
add_test(NAME linux_logic COMMAND dk_linux_tests)
target_compile_definitions(dk_linux_tests PRIVATE DK_HAN_FIXTURE="${CMAKE_BINARY_DIR}/han_fixture.bin")

# Bảng dữ liệu gõ tiếng Hoa (Beta): tệp han.bin đặt cạnh bộ gõ, gói cài chép vào bin/
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_FOUND)
  add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/han.bin
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py
            --rime ${CMAKE_SOURCE_DIR}/data/han/pinyin_simp.dict.yaml --opencc ${CMAKE_SOURCE_DIR}/data/han
            --out ${CMAKE_CURRENT_BINARY_DIR}/han.bin
    DEPENDS ${CMAKE_SOURCE_DIR}/tools/han/build_han_data.py ${CMAKE_SOURCE_DIR}/data/han/pinyin_simp.dict.yaml
            ${CMAKE_SOURCE_DIR}/data/han/STCharacters.txt ${CMAKE_SOURCE_DIR}/data/han/STPhrases.txt
    COMMENT "Dựng bảng dữ liệu bộ gõ Hán")
  add_custom_target(dk_linux_han ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/han.bin)
endif()

add_executable(ibus-engine-dhammakey ibus_engine.cpp)
target_include_directories(ibus-engine-dhammakey PRIVATE ${IBUS_INCLUDE_DIRS})
target_link_directories(ibus-engine-dhammakey PRIVATE ${IBUS_LIBRARY_DIRS})
target_link_libraries(ibus-engine-dhammakey PRIVATE dklinuxlogic ${IBUS_LIBRARIES})
target_compile_options(ibus-engine-dhammakey PRIVATE -Wno-cast-function-type)
target_compile_definitions(ibus-engine-dhammakey PRIVATE DK_VERSION="${DK_LINUX_VERSION}"
  DK_SETTINGS_EXE="dhammakey-settings")
