@echo off
setlocal
cd /d "%~dp0"

rem ---- Visual Studio derleyici ortami ----
set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
  for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
)
if not exist "%VCVARS%" (
  echo [HATA] Visual Studio C++ derleme araclari bulunamadi.
  goto :fail
)
call "%VCVARS%" >nul 2>&1

rem ---- her build icin yeni, tarih-saat damgali dosya adi ----
for /f %%t in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd_HHmmss"') do set "STAMP=%%t"
set "OUT=output\PollingRateTest_%STAMP%.exe"

rem ---- kaynak moduller / source modules ----
set "SOURCES=src\main.c src\security.c src\devinfo.c src\input.c src\stats.c src\ui.c src\lang.c src\settings.c src\logger.c src\overlay.c src\trail.c src\keytest.c src\throttle.c"

if not exist obj mkdir obj
if not exist output mkdir output

echo Derleniyor: %OUT%
rem ---- surum bilgisi kaynagi / version info resource ----
rc /nologo /fo obj\app.res src\app.rc
if errorlevel 1 goto :fail
rem /MT: statik CRT (ek DLL yok)  /GS /sdl /guard:cf: guvenlik sertlestirmeleri
cl /nologo /O2 /MT /W3 /utf-8 /GS /sdl /guard:cf /D_CRT_SECURE_NO_WARNINGS %SOURCES% obj\app.res /Fo:obj\ /Fe:"%OUT%" ^
  /link /SUBSYSTEM:WINDOWS,6.01 /OSVERSION:6.1 /DYNAMICBASE /HIGHENTROPYVA /NXCOMPAT /GUARD:CF /CETCOMPAT ^
  /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" ^
  /DELAYLOAD:hid.dll /DELAYLOAD:cfgmgr32.dll delayimp.lib user32.lib gdi32.lib hid.lib cfgmgr32.lib
set ERR=%ERRORLEVEL%
if exist obj rmdir /s /q obj
if not "%ERR%"=="0" goto :fail
if not exist "%OUT%" goto :fail
copy /y "%OUT%" "output\PollingRateTest.exe" >nul 2>&1

echo.
echo [TAMAM] Yeni exe olusturuldu: %~dp0%OUT%
if /i not "%~1"=="/nopause" pause
exit /b 0

:fail
echo.
echo [HATA] Derleme basarisiz oldu, yeni exe olusturulmadi.
if /i not "%~1"=="/nopause" pause
exit /b 1
