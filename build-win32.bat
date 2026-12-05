@echo off
setlocal
rem Requires Visual Studio Desktop development with C++ and CMake.
rem Usage: build-win32.bat [Win32^|x64] [Release^|Debug]
set "arch=%~1"
if not defined arch set "arch=Win32"
if /I "%arch%"=="Win32" goto archok
if /I "%arch%"=="x64" goto archok
echo Invalid architecture: %arch%
exit /b 2
:archok
set "cfg=%~2"
if not defined cfg set "cfg=Release"
if /I "%cfg%"=="Debug" goto configok
if /I "%cfg%"=="Release" goto configok
echo Invalid configuration: %cfg%
exit /b 2
:configok
set "build=%~dp0build-%arch%"
cmake -S "%~dp0." -B "%build%" -A "%arch%"
if errorlevel 1 exit /b 1
cmake --build "%build%" --config "%cfg%"
if errorlevel 1 exit /b 1
ctest --test-dir "%build%" -C "%cfg%" --output-on-failure --timeout 60
if errorlevel 1 exit /b 1
echo Build output: "%build%\%cfg%\Copycat.exe"
