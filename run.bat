@echo off
setlocal enabledelayedexpansion

echo r-type local runner
echo.

set ROOT=%~dp0

set "TRIPLET=%VCPKG_TARGET_TRIPLET%"
if "%TRIPLET%"=="" (
    set "ARCH=%PROCESSOR_ARCHITECTURE%"
    if defined PROCESSOR_ARCHITEW6432 set "ARCH=%PROCESSOR_ARCHITEW6432%"
    if /I "%ARCH%"=="ARM64" (
        set "TRIPLET=arm64-windows"
    ) else if /I "%ARCH%"=="AMD64" (
        set "TRIPLET=x64-windows"
    ) else (
        set "TRIPLET=x86-windows"
    )
)

set "VCPKG=%ROOT%external\vcpkg\installed\%TRIPLET%"
if not exist "%VCPKG%\Qt6\plugins\platforms\qwindows.dll" (
    for /d %%D in ("%ROOT%external\vcpkg\installed\*") do (
        if exist "%%D\Qt6\plugins\platforms\qwindows.dll" (
            set "VCPKG=%%D"
            goto vcpkg_found
        )
    )
)
:vcpkg_found

set "VCPKG_BIN=%VCPKG%\bin"
set "QT_BIN=%VCPKG%\tools\Qt6\bin"
set "QT_PLUGINS="
set "QT_PLATFORM_PLUGINS="
if exist "%VCPKG%\Qt6\plugins" (
    set "QT_PLUGINS=%VCPKG%\Qt6\plugins"
    if exist "%VCPKG%\Qt6\plugins\platforms" set "QT_PLATFORM_PLUGINS=%VCPKG%\Qt6\plugins\platforms"
)
if not defined QT_PLUGINS if exist "%VCPKG%\plugins" (
    set "QT_PLUGINS=%VCPKG%\plugins"
    if exist "%VCPKG%\plugins\platforms" set "QT_PLATFORM_PLUGINS=%VCPKG%\plugins\platforms"
)

set "CLIENT_BIN=%ROOT%build\src\app\Client\Release"
if not exist "%CLIENT_BIN%\rtype_client.exe" (
    if exist "%ROOT%build\src\app\Client\RelWithDebInfo\rtype_client.exe" set "CLIENT_BIN=%ROOT%build\src\app\Client\RelWithDebInfo"
    if exist "%ROOT%build\src\app\Client\Debug\rtype_client.exe" set "CLIENT_BIN=%ROOT%build\src\app\Client\Debug"
    if exist "%ROOT%build\src\app\Client\rtype_client.exe" set "CLIENT_BIN=%ROOT%build\src\app\Client"
)

set "SERVER_BIN=%ROOT%build\src\app\Server\Release"
if not exist "%SERVER_BIN%\rtype_server.exe" (
    if exist "%ROOT%build\src\app\Server\RelWithDebInfo\rtype_server.exe" set "SERVER_BIN=%ROOT%build\src\app\Server\RelWithDebInfo"
    if exist "%ROOT%build\src\app\Server\Debug\rtype_server.exe" set "SERVER_BIN=%ROOT%build\src\app\Server\Debug"
    if exist "%ROOT%build\src\app\Server\rtype_server.exe" set "SERVER_BIN=%ROOT%build\src\app\Server"
)

REM runtime search path: client folder + vcpkg bins
set "PATH=%CLIENT_BIN%;%VCPKG_BIN%;%QT_BIN%;%PATH%"
set "QT_PLUGIN_PATH=%CLIENT_BIN%\plugins;%CLIENT_BIN%\platforms"
if defined QT_PLUGINS set "QT_PLUGIN_PATH=%QT_PLUGIN_PATH%;%QT_PLUGINS%"
if defined QT_PLATFORM_PLUGINS set "QT_QPA_PLATFORM_PLUGIN_PATH=%QT_PLATFORM_PLUGINS%"

set "MODE=all"
set "CLIENT_IP="
set "CLIENT_PORT="
set "SERVER_PORT="

call :parse_args %*
if errorlevel 1 exit /b 1

if /I "%MODE%"=="all"    goto do_all
if /I "%MODE%"=="server" goto do_server
if /I "%MODE%"=="client" goto do_client
if /I "%MODE%"=="lobby"  goto do_lobby

echo [!] unknown mode "%MODE%".
call :usage
exit /b 1

:do_all
call :run_server
timeout /t 1 >nul
call :run_client
goto end

:do_server
call :run_server
goto end

:do_client
call :run_client
goto end

:do_lobby
call :run_lobby
goto end

:run_server
if exist "%SERVER_BIN%\rtype_server.exe" (
    echo [+] starting server...
    set "SERVER_ARGS="
    if defined SERVER_PORT set "SERVER_ARGS=-p %SERVER_PORT%"
    start "rtype_server" "%SERVER_BIN%\rtype_server.exe" !SERVER_ARGS!
) else (
    echo [!] missing server exe: %SERVER_BIN%\rtype_server.exe (run builder.bat)
)
exit /b 0

:run_client
if exist "%CLIENT_BIN%\rtype_client.exe" (
    echo [+] starting client...
    set "CLIENT_ARGS="
    if defined CLIENT_IP set "CLIENT_ARGS=-i %CLIENT_IP%"
    if defined CLIENT_PORT (
        if defined CLIENT_ARGS (
            set "CLIENT_ARGS=!CLIENT_ARGS! -p %CLIENT_PORT%"
        ) else (
            set "CLIENT_ARGS=-p %CLIENT_PORT%"
        )
    )
    start "rtype_client" "%CLIENT_BIN%\rtype_client.exe" !CLIENT_ARGS!
) else (
    echo [!] missing client exe: %CLIENT_BIN%\rtype_client.exe (run builder.bat)
)
exit /b 0

:run_lobby
if exist "%CLIENT_BIN%\rtype_client.exe" (
    echo [+] starting lobby...
    set "CLIENT_ARGS="
    if defined CLIENT_IP set "CLIENT_ARGS=-i %CLIENT_IP%"
    if defined CLIENT_PORT (
        if defined CLIENT_ARGS (
            set "CLIENT_ARGS=!CLIENT_ARGS! -p %CLIENT_PORT%"
        ) else (
            set "CLIENT_ARGS=-p %CLIENT_PORT%"
        )
    )
    start "rtype_client" "%CLIENT_BIN%\rtype_client.exe" !CLIENT_ARGS!
) else (
    echo [!] missing client exe: %CLIENT_BIN%\rtype_client.exe (run builder.bat)
)
exit /b 0

:end
endlocal
exit /b 0

:usage
echo Usage: run.bat [all^|server^|client^|lobby] [-i IP] [-p PORT]
echo.
echo Examples:
echo   run.bat client -i 10.79.216.11 -p 4242
echo   run.bat all -p 4242
exit /b 0

:parse_args
if "%~1"=="" exit /b 0

if /I "%~1"=="-h" (
    call :usage
    exit /b 1
)
if /I "%~1"=="--help" (
    call :usage
    exit /b 1
)

if /I "%~1"=="all" (
    set "MODE=all"
    shift
    goto parse_args
)
if /I "%~1"=="server" (
    set "MODE=server"
    shift
    goto parse_args
)
if /I "%~1"=="client" (
    set "MODE=client"
    shift
    goto parse_args
)
if /I "%~1"=="lobby" (
    set "MODE=lobby"
    shift
    goto parse_args
)

if /I "%~1"=="-i" (
    shift
    if "%~1"=="" (
        echo [!] -i requires a value.
        exit /b 1
    )
    set "CLIENT_IP=%~1"
    shift
    goto parse_args
)
if /I "%~1"=="--ip" (
    shift
    if "%~1"=="" (
        echo [!] --ip requires a value.
        exit /b 1
    )
    set "CLIENT_IP=%~1"
    shift
    goto parse_args
)

if /I "%~1"=="-p" (
    shift
    if "%~1"=="" (
        echo [!] -p requires a value.
        exit /b 1
    )
    set "CLIENT_PORT=%~1"
    set "SERVER_PORT=%~1"
    shift
    goto parse_args
)
if /I "%~1"=="--port" (
    shift
    if "%~1"=="" (
        echo [!] --port requires a value.
        exit /b 1
    )
    set "CLIENT_PORT=%~1"
    set "SERVER_PORT=%~1"
    shift
    goto parse_args
)

echo [!] unknown argument: %~1
call :usage
exit /b 1
