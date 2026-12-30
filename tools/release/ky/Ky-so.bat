@echo off
rem SPDX-FileCopyrightText: 2026 Devamanussānaṃ
rem SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
chcp 65001 >nul
set PYTHONUTF8=1
cd /d "%~dp0"
set PY=python
where python >nul 2>nul || set PY=py -3
%PY% -c "import cryptography" >nul 2>nul || (echo Lan dau: cai thu vien cryptography, can mang mot lan. & %PY% -m pip install --only-binary=:all: cryptography || (echo Khong cai duoc. & pause & exit /b 1))
%PY% dw_app.py
