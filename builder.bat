@echo off
setlocal enabledelayedexpansion

rem builder.bat

set "ROOT=%~dp0"
rem Avoid trailing backslash in quoted -S path (cmd treats it as an escape).
set "ROOT_DIR=%ROOT%"
if "%ROOT_DIR:~-1%"=="\" set "ROOT_DIR=%ROOT_DIR:~0,-1%"
set "VCPKG_DIR=%ROOT%external\vcpkg"
set "VCPKG_TOOLCHAIN_FILE=%VCPKG_DIR%\scripts\buildsystems\vcpkg.cmake"
set "BUILD_DIR=%ROOT%build"

set "BUILD_TYPE=Release"
set "BUILD_ALL=1"
set "CLEAN_BUILD=1"
set "INSTALL_DEPS=1"
set "CONFIGURE=1"
set "BUILD=1"
set "BUILD_TARGETS="
set "PKG_MGR="

call :parse_args %*
if errorlevel 2 exit /b 0
if errorlevel 1 exit /b 1

call :detect_triplet

call :ensure_tool git Git.Git git git
if errorlevel 1 exit /b 1

call :ensure_tool cmake Kitware.CMake cmake cmake
if errorlevel 1 exit /b 1

call :ensure_build_tools
if errorlevel 1 exit /b 1

set "GEN="
where ninja >nul 2>nul && set "GEN=-G Ninja"

echo r-type local vcpkg script
echo.

if not exist "%VCPKG_DIR%" (
    echo [!] vcpkg directory missing, fetching submodule...
    git submodule update --init --recursive
)

if not exist "%VCPKG_DIR%\bootstrap-vcpkg.bat" (
    echo [!] bootstrap-vcpkg.bat missing, refetching submodule...
    git submodule update --init --recursive
)

if not exist "%VCPKG_DIR%\vcpkg.exe" (
    echo [false] vcpkg not bootstrapped, bootstrapping now...
    pushd "%VCPKG_DIR%"
    call bootstrap-vcpkg.bat
    popd
) else (
    echo [true] vcpkg already bootstrapped
)

echo.

if "%INSTALL_DEPS%"=="1" (
    echo [+] installing dependencies using vcpkg (may take a while)
    echo.

    "%VCPKG_DIR%\vcpkg.exe" install "sfml:%TRIPLET%"
    echo.
    echo sfml installed
    echo ^^^^
    echo.

    "%VCPKG_DIR%\vcpkg.exe" install "asio:%TRIPLET%"
    echo.
    echo asio installed
    echo ^^^^
    echo.

    "%VCPKG_DIR%\vcpkg.exe" install "nlohmann-json:%TRIPLET%"
    echo.
    echo nlohmann-json installed
    echo ^^^^
    echo.

    "%VCPKG_DIR%\vcpkg.exe" install "boost-multiprecision:%TRIPLET%"
    echo.
    echo boost-multiprecision installed
    echo ^^^^
    echo.

    "%VCPKG_DIR%\vcpkg.exe" install "qtbase:%TRIPLET%"
    echo.
    echo qtbase installed
    echo ^^^^
    echo.
) else (
    echo [+] skipping vcpkg dependency install (--no-deps)
)

if not exist "%VCPKG_TOOLCHAIN_FILE%" (
    echo [!] vcpkg toolchain not found at %VCPKG_TOOLCHAIN_FILE%
    echo [!] run builder.bat without --no-deps to initialize vcpkg
    exit /b 1
)

if "%CLEAN_BUILD%"=="1" (
    if exist "%BUILD_DIR%" rmdir /S /Q "%BUILD_DIR%"
)

if "%CONFIGURE%"=="1" (
    echo [+] configuring CMake...
    echo.
    cmake -B "%BUILD_DIR%" -S "%ROOT_DIR%" ^
        -DCMAKE_TOOLCHAIN_FILE="%VCPKG_TOOLCHAIN_FILE%" ^
        -DVCPKG_TARGET_TRIPLET="%TRIPLET%" ^
        -DCMAKE_BUILD_TYPE="%BUILD_TYPE%" ^
        %GEN%
    if errorlevel 1 exit /b 1
)

if "%BUILD%"=="1" (
    if not exist "%BUILD_DIR%" (
        echo [!] build directory missing. Run without --build-only or pass --configure-only first.
        exit /b 1
    )

    if "%BUILD_ALL%"=="1" (
        echo [+] building project...
        cmake --build "%BUILD_DIR%" --config "%BUILD_TYPE%" --parallel
    ) else (
        if "%BUILD_TARGETS%"=="" (
            echo [+] building project...
            cmake --build "%BUILD_DIR%" --config "%BUILD_TYPE%" --parallel
        ) else (
            echo [+] building targets:%BUILD_TARGETS%
            cmake --build "%BUILD_DIR%" --config "%BUILD_TYPE%" --parallel --target %BUILD_TARGETS%
        )
    )

    if errorlevel 1 exit /b 1
    echo.
    echo built successfully
    echo binaries: build\src\
    echo.
) else (
    echo.
    echo configured successfully
    echo build dir: build
    echo.
)

endlocal
exit /b 0

:usage
echo Usage: builder.bat [options]
echo.
echo Options:
echo   --client            Build rtype_client only
echo   --server            Build rtype_server only
echo   --offline           Build rtype_ecs_offline only
echo   --all               Build all targets (default)
echo   --debug             Set CMAKE_BUILD_TYPE=Debug
echo   --release           Set CMAKE_BUILD_TYPE=Release (default)
echo   --relwithdebinfo    Set CMAKE_BUILD_TYPE=RelWithDebInfo
echo   --build-type TYPE   Set CMAKE_BUILD_TYPE explicitly
echo   --no-clean          Keep existing build directory
echo   --clean             Remove build directory before configure
echo   --no-deps           Skip vcpkg dependency install
echo   --deps              Force vcpkg dependency install
echo   --configure-only    Run CMake configure step only
echo   --build-only        Build using existing build directory
echo   -h, --help          Show this help
exit /b 0

:parse_args
if "%~1"=="" exit /b 0

:parse_loop
if "%~1"=="" exit /b 0

if /I "%~1"=="-h" (
    call :usage
    exit /b 2
)
if /I "%~1"=="--help" (
    call :usage
    exit /b 2
)

if /I "%~1"=="--debug" (
    set "BUILD_TYPE=Debug"
    shift
    goto parse_loop
)
if /I "%~1"=="--release" (
    set "BUILD_TYPE=Release"
    shift
    goto parse_loop
)
if /I "%~1"=="--relwithdebinfo" (
    set "BUILD_TYPE=RelWithDebInfo"
    shift
    goto parse_loop
)
if /I "%~1"=="--build-type" (
    shift
    if "%~1"=="" (
        echo [!] --build-type requires a value
        call :usage
        exit /b 1
    )
    set "BUILD_TYPE=%~1"
    shift
    goto parse_loop
)

if /I "%~1"=="--client" (
    set "BUILD_TARGETS=%BUILD_TARGETS% rtype_client"
    set "BUILD_ALL=0"
    shift
    goto parse_loop
)
if /I "%~1"=="--server" (
    set "BUILD_TARGETS=%BUILD_TARGETS% rtype_server"
    set "BUILD_ALL=0"
    shift
    goto parse_loop
)
if /I "%~1"=="--offline" (
    set "BUILD_TARGETS=%BUILD_TARGETS% rtype_ecs_offline"
    set "BUILD_ALL=0"
    shift
    goto parse_loop
)
if /I "%~1"=="--all" (
    set "BUILD_TARGETS="
    set "BUILD_ALL=1"
    shift
    goto parse_loop
)

if /I "%~1"=="--no-clean" (
    set "CLEAN_BUILD=0"
    shift
    goto parse_loop
)
if /I "%~1"=="--clean" (
    set "CLEAN_BUILD=1"
    shift
    goto parse_loop
)

if /I "%~1"=="--no-deps" (
    set "INSTALL_DEPS=0"
    shift
    goto parse_loop
)
if /I "%~1"=="--deps" (
    set "INSTALL_DEPS=1"
    shift
    goto parse_loop
)

if /I "%~1"=="--configure-only" (
    set "BUILD=0"
    shift
    goto parse_loop
)
if /I "%~1"=="--build-only" (
    set "CONFIGURE=0"
    set "CLEAN_BUILD=0"
    shift
    goto parse_loop
)

echo [!] unknown flag: %~1
call :usage
exit /b 1

goto parse_loop

:detect_triplet
if defined VCPKG_TARGET_TRIPLET (
    set "TRIPLET=%VCPKG_TARGET_TRIPLET%"
    exit /b 0
)

set "ARCH=%PROCESSOR_ARCHITECTURE%"
if defined PROCESSOR_ARCHITEW6432 set "ARCH=%PROCESSOR_ARCHITEW6432%"

if /I "%ARCH%"=="ARM64" (
    set "TRIPLET=arm64-windows"
) else if /I "%ARCH%"=="AMD64" (
    set "TRIPLET=x64-windows"
) else (
    set "TRIPLET=x86-windows"
)
exit /b 0

:require_admin
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo [!] This step requires Administrator privileges.
    echo [!] Please re-run builder.bat as Administrator.
    exit /b 1
)
exit /b 0

:ensure_package_manager
if defined PKG_MGR exit /b 0

where winget >nul 2>nul
if %errorlevel%==0 (
    set "PKG_MGR=winget"
    exit /b 0
)

where choco >nul 2>nul
if %errorlevel%==0 (
    set "PKG_MGR=choco"
    exit /b 0
)

where scoop >nul 2>nul
if %errorlevel%==0 (
    set "PKG_MGR=scoop"
    exit /b 0
)

echo [!] No package manager found. Attempting to install Chocolatey...
call :require_admin
if errorlevel 1 exit /b 1

powershell -NoProfile -ExecutionPolicy Bypass -Command "Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))"
if %errorlevel% neq 0 (
    echo [!] Failed to install Chocolatey.
    exit /b 1
)

set "PKG_MGR=choco"
exit /b 0

:install_pkg
set "WINGET_ID=%~1"
set "CHOCO_PKG=%~2"
set "SCOOP_PKG=%~3"

if /I "%PKG_MGR%"=="winget" (
    winget install -e --id "%WINGET_ID%" --accept-source-agreements --accept-package-agreements
    exit /b %errorlevel%
)

if /I "%PKG_MGR%"=="choco" (
    call :require_admin
    if errorlevel 1 exit /b 1
    choco install "%CHOCO_PKG%" -y
    exit /b %errorlevel%
)

if /I "%PKG_MGR%"=="scoop" (
    scoop install "%SCOOP_PKG%"
    exit /b %errorlevel%
)

echo [!] No package manager available to install %WINGET_ID%
exit /b 1

:ensure_tool
set "TOOL=%~1"
set "WINGET_ID=%~2"
set "CHOCO_PKG=%~3"
set "SCOOP_PKG=%~4"

where "%TOOL%" >nul 2>nul
if %errorlevel%==0 exit /b 0

call :ensure_package_manager
if errorlevel 1 exit /b 1

echo [+] installing %TOOL%...
call :install_pkg "%WINGET_ID%" "%CHOCO_PKG%" "%SCOOP_PKG%"
if errorlevel 1 exit /b 1

if /I "%TOOL%"=="cmake" (
    if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "PATH=%ProgramFiles%\CMake\bin;%PATH%"
)
if /I "%TOOL%"=="git" (
    if exist "%ProgramFiles%\Git\cmd\git.exe" set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
    if exist "%ProgramFiles%\Git\bin\git.exe" set "PATH=%ProgramFiles%\Git\bin;%PATH%"
)

where "%TOOL%" >nul 2>nul
if %errorlevel% neq 0 (
    echo [!] %TOOL% still missing after install.
    exit /b 1
)
exit /b 0

:detect_vs_install
set "VSINSTALL="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
)
exit /b 0

:ensure_build_tools
call :detect_vs_install
if defined VSINSTALL exit /b 0

echo [!] Visual Studio C++ build tools not found. Installing...
call :ensure_package_manager
if errorlevel 1 exit /b 1

if /I "%PKG_MGR%"=="winget" (
    winget install -e --id Microsoft.VisualStudio.2022.BuildTools --source winget --accept-source-agreements --accept-package-agreements --override "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive --wait"
) else if /I "%PKG_MGR%"=="choco" (
    call :require_admin
    if errorlevel 1 exit /b 1
    choco install visualstudio2022buildtools -y --package-parameters "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive --wait"
) else (
    echo [!] Please install Visual Studio 2022 Build Tools with the C++ workload.
    exit /b 1
)

call :detect_vs_install
if not defined VSINSTALL (
    echo [!] Build tools still missing. Re-run after install completes.
    exit /b 1
)
exit /b 0
