:: SPDX-FileCopyrightText: 2026 Devamanussānaṃ
:: SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
:: Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

@echo off
rem Dung DhammaKey.dll dang Arm64X cho Windows ARM: ung dung arm64 goi sang DhammaKey_arm64.dll,
rem ung dung x64 (gia lap) goi sang DhammaKey_x64.dll. Ma: shim.cpp, bang ham: shim.def.
rem (Cach "chuyen tiep thuan" bang .def khong dung duoc voi trinh lien ket hien tai, 22/11/2026.)
rem Chay trong moi truong dich cheo sang ARM64 (vcvarsall x64_arm64). Ket qua: arm64x\out\DhammaKey.dll
setlocal
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /c /O1 /MT /GS- /Foout\shim_arm64.obj shim.cpp || exit /b 1
cl /nologo /c /O1 /MT /GS- /arm64EC /Foout\shim_x64.obj shim.cpp || exit /b 1
link /nologo /dll /machine:arm64x /defArm64Native:shim.def /def:shim.def out\shim_arm64.obj out\shim_x64.obj kernel32.lib /out:out\DhammaKey.dll || exit /b 1
echo Xong: %~dp0out\DhammaKey.dll
