@echo off
rem Boot the ISO. Use "run-iso.bat usb" to test a USB keyboard (default is PS/2).
set "Q=C:\Program Files\qemu"
set "ISO="
for %%f in ("%~dp0..\out\*.iso") do set "ISO=%%f"
if not defined ISO (echo Put the ISO in the out folder first. & pause & exit /b 1)
set "KBD="
if /i "%~1"=="usb" set "KBD=-device qemu-xhci -device usb-kbd"
"%Q%\qemu-system-x86_64.exe" -accel whpx,kernel-irqchip=off -accel tcg -m 2048 -smp 2 %KBD% -drive "if=pflash,format=raw,readonly=on,file=%Q%\share\edk2-x86_64-code.fd" -cdrom "%ISO%"
if errorlevel 1 pause
