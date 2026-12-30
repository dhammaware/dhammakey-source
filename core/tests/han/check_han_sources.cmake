# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#
# Cam kết Chính sách: mô-đun Hán chỉ làm việc trong bộ nhớ. Mã trong core/src/han không được
# gọi mạng, mở/ghi tệp, ghi nhật ký hay đọc môi trường. Thêm lệnh bị cấm thì kiểm thử này hỏng.
file(GLOB HAN_SRC "${HAN_DIR}/*.cpp" "${HAN_DIR}/*.hpp" "${HAN_DIR}/*.h")
if(NOT HAN_SRC)
  message(FATAL_ERROR "Không thấy mã trong ${HAN_DIR}")
endif()
set(FORBIDDEN
  "fopen" "freopen" "ofstream" "ifstream" "fstream" "fwrite" "fprintf" "printf" "puts" "perror"
  "CreateFile" "WriteFile" "ReadFile" "RegSetValue" "RegCreateKey" "OutputDebugString"
  "socket" "connect" "WinHttp" "WinInet" "URLDownload" "curl" "getaddrinfo" "gethostbyname" "http"
  "getenv" "system(" "popen" "dlopen" "LoadLibrary" "syslog" "std::cout" "std::cerr" "fetch(" "sendBeacon" "XMLHttpRequest")
set(bad "")
foreach(f ${HAN_SRC})
  file(READ "${f}" body)
  string(REGEX REPLACE "//[^\n]*" "" code "${body}")   # bỏ chú thích dòng: chỉ xét mã
  foreach(word ${FORBIDDEN})
    string(FIND "${code}" "${word}" pos)
    if(NOT pos EQUAL -1)
      string(APPEND bad "${f}: dùng '${word}'\n")
    endif()
  endforeach()
endforeach()
if(bad)
  message(FATAL_ERROR "Mô-đun Hán chứa lệnh bị cấm:\n${bad}")
endif()
message(STATUS "Mô-đun Hán sạch: không mạng, không tệp, không nhật ký")
