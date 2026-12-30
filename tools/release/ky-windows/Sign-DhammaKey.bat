@echo off
rem SPDX-FileCopyrightText: 2026 Devamanussānaṃ
rem SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
chcp 65001 >nul
cd /d "%~dp0"
where python >nul 2>nul && (python signer_app.py) || (where py >nul 2>nul && (py -3 signer_app.py) || (echo Chua co Python. Cai tu https://www.python.org/downloads/ roi bam lai. & pause & exit /b 1))
