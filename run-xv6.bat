@echo off
setlocal EnableExtensions
cd /d "%~dp0"
for /F "delims=" %%A in ('echo prompt $E^| cmd') do set "ESC=%%A"

echo %ESC%[96m[REQUIREMENTS]%ESC%[0m
echo   Windows with WSL and Ubuntu (WSL2 recommended)
echo   Internet connection for first-time setup
echo   Ubuntu tools: make, gcc, bc, perl, RISC-V GCC/binutils, QEMU
echo   Administrator approval and a restart may be needed to enable WSL
echo.

if not exist Makefile (
    echo %ESC%[91m[ERROR]%ESC%[0m Makefile not found. Keep this file in the project folder.
    exit /b 1
)

where wsl.exe >nul 2>&1
if errorlevel 1 (
    echo %ESC%[91m[ERROR]%ESC%[0m WSL is unavailable. Install or enable WSL, restart Windows if requested, then run this file again.
    exit /b 1
)

echo %ESC%[96m[CHECK]%ESC%[0m Checking Ubuntu on WSL...
wsl.exe --distribution Ubuntu --user root --exec /bin/true >nul 2>&1
if errorlevel 1 (
    if /i not "%~1"=="elevated" (
        echo %ESC%[93m[SETUP]%ESC%[0m Windows needs administrator approval to install WSL and Ubuntu...
        powershell.exe -NoProfile -Command "Start-Process -FilePath '%~f0' -ArgumentList 'elevated' -WorkingDirectory '%~dp0' -Verb RunAs -Wait"
        exit /b
    )
    echo %ESC%[93m[SETUP]%ESC%[0m Installing Ubuntu on WSL...
    rem Resume automatically at the next Windows sign-in if WSL setup needs a restart.
    reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\RunOnce" /v KernelAlchemyXv6 /t REG_SZ /d "\"%~f0\"" /f >nul
    wsl.exe --install --no-launch --distribution Ubuntu
    if errorlevel 1 (
        echo %ESC%[91m[ERROR]%ESC%[0m WSL setup needs a restart or administrator approval. Restart Windows to resume automatically.
        exit /b 1
    )
    wsl.exe --distribution Ubuntu --user root --exec /bin/true >nul 2>&1
    if errorlevel 1 (
        echo %ESC%[93m[SETUP]%ESC%[0m Windows needs to restart to finish WSL. Restart and setup will resume automatically.
        exit /b 1
    )
    reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\RunOnce" /v KernelAlchemyXv6 /f >nul 2>&1
)

echo %ESC%[96m[CHECK]%ESC%[0m Checking build tools...
wsl.exe --distribution Ubuntu --user root --exec bash -lc "command -v make >/dev/null && command -v gcc >/dev/null && command -v bc >/dev/null && command -v perl >/dev/null && command -v qemu-system-riscv64 >/dev/null && { { command -v riscv64-unknown-elf-gcc >/dev/null && command -v riscv64-unknown-elf-objdump >/dev/null; } || { command -v riscv64-elf-gcc >/dev/null && command -v riscv64-elf-objdump >/dev/null; } || { command -v riscv64-none-elf-gcc >/dev/null && command -v riscv64-none-elf-objdump >/dev/null; } || { command -v riscv64-linux-gnu-gcc >/dev/null && command -v riscv64-linux-gnu-objdump >/dev/null; } || { command -v riscv64-unknown-linux-gnu-gcc >/dev/null && command -v riscv64-unknown-linux-gnu-objdump >/dev/null; }; }" >nul 2>&1
if errorlevel 1 (
    echo %ESC%[93m[SETUP]%ESC%[0m Installing missing xv6 build tools in Ubuntu...
    wsl.exe --distribution Ubuntu --user root --exec bash -lc "export DEBIAN_FRONTEND=noninteractive; apt-get update && apt-get install -y build-essential bc perl qemu-system-misc gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf"
    if errorlevel 1 (
        echo %ESC%[91m[ERROR]%ESC%[0m Tool installation failed. Check the package manager output and network connection.
        exit /b 1
    )
)

echo %ESC%[96m[CHECK]%ESC%[0m Verifying requirements...
wsl.exe --distribution Ubuntu --user root --exec bash -lc "command -v make >/dev/null && command -v gcc >/dev/null && command -v bc >/dev/null && command -v perl >/dev/null && command -v qemu-system-riscv64 >/dev/null && { { command -v riscv64-unknown-elf-gcc >/dev/null && command -v riscv64-unknown-elf-objdump >/dev/null; } || { command -v riscv64-elf-gcc >/dev/null && command -v riscv64-elf-objdump >/dev/null; } || { command -v riscv64-none-elf-gcc >/dev/null && command -v riscv64-none-elf-objdump >/dev/null; } || { command -v riscv64-linux-gnu-gcc >/dev/null && command -v riscv64-linux-gnu-objdump >/dev/null; } || { command -v riscv64-unknown-linux-gnu-gcc >/dev/null && command -v riscv64-unknown-linux-gnu-objdump >/dev/null; }; }"
if errorlevel 1 (
    echo %ESC%[91m[ERROR]%ESC%[0m Required tools are still missing. Review the setup output above.
    exit /b 1
)

echo %ESC%[92m[RUN]%ESC%[0m Building xv6 and opening QEMU in a new window...
where wt.exe >nul 2>&1
if not errorlevel 1 (
    start "Kernel Alchemy - QEMU" wt.exe -w 0 new-tab --title "Kernel Alchemy - xv6" wsl.exe --distribution Ubuntu --cd "%CD%" --exec make qemu
) else (
    start "Kernel Alchemy - QEMU" wsl.exe --distribution Ubuntu --cd "%CD%" --exec bash -lc "make qemu"
)
echo %ESC%[92m[DONE]%ESC%[0m QEMU launch command was sent to the terminal. Exit xv6 with Ctrl+A, then X.
exit /b 0
