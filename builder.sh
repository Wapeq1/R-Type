#!/bin/bash

# builder.sh

set -euo pipefail

usage() {
    cat <<'EOF'
Usage: ./builder.sh [options]

Options:
  --client            Build rtype_client only
  --server            Build rtype_server only
  --offline           Build rtype_ecs_offline only
  --all               Build all targets (default)
  --debug             Set CMAKE_BUILD_TYPE=Debug
  --release           Set CMAKE_BUILD_TYPE=Release (default)
  --relwithdebinfo    Set CMAKE_BUILD_TYPE=RelWithDebInfo
  --build-type TYPE   Set CMAKE_BUILD_TYPE explicitly
  --no-clean          Keep existing build directory
  --clean             Remove build directory before configure
  --no-deps           Skip vcpkg dependency install
  --deps              Force vcpkg dependency install
  --configure-only    Run CMake configure step only
  --build-only        Build using existing build directory
  -h, --help          Show this help
EOF
}

BUILD_TYPE="${BUILD_TYPE:-Release}"
BUILD_TARGETS=()
BUILD_ALL=1
CLEAN_BUILD=1
INSTALL_DEPS=1
CONFIGURE=1
BUILD=1

while [ $# -gt 0 ]; do
    case "$1" in
        -h|--help)
            usage
            exit 0
            ;;
        --debug)
            BUILD_TYPE="Debug"
            ;;
        --release)
            BUILD_TYPE="Release"
            ;;
        --relwithdebinfo)
            BUILD_TYPE="RelWithDebInfo"
            ;;
        --build-type)
            shift
            if [ -z "${1:-}" ]; then
                echo "[!] --build-type requires a value"
                usage
                exit 1
            fi
            BUILD_TYPE="$1"
            ;;
        --client)
            BUILD_TARGETS+=("rtype_client")
            BUILD_ALL=0
            ;;
        --server)
            BUILD_TARGETS+=("rtype_server")
            BUILD_ALL=0
            ;;
        --offline)
            BUILD_TARGETS+=("rtype_ecs_offline")
            BUILD_ALL=0
            ;;
        --all)
            BUILD_TARGETS=()
            BUILD_ALL=1
            ;;
        --no-clean)
            CLEAN_BUILD=0
            ;;
        --clean)
            CLEAN_BUILD=1
            ;;
        --no-deps|--skip-deps)
            INSTALL_DEPS=0
            ;;
        --deps)
            INSTALL_DEPS=1
            ;;
        --configure-only)
            BUILD=0
            ;;
        --build-only)
            CONFIGURE=0
            CLEAN_BUILD=0
            ;;
        *)
            echo "[!] unknown flag: $1"
            usage
            exit 1
            ;;
    esac
    shift
 done

ensure_libtoolize_path() {
    if command -v libtoolize >/dev/null 2>&1; then
        return
    fi

    # brew installs GNU libtool as glibtoolize and exposes a gnubin path with libtoolize
    local gnubin_paths=(
        "/opt/homebrew/opt/libtool/libexec/gnubin"
        "/usr/local/opt/libtool/libexec/gnubin"
    )

    for p in "${gnubin_paths[@]}"; do
        if [ -x "$p/libtoolize" ]; then
            export PATH="$p:$PATH"
            echo "[+] added $p to PATH for libtoolize"
            return
        fi
    done
}

has_autoconf_archive() {
    # autoconf-archive ships macros, not a binary; verify a representative macro exists
    local acdir
    acdir=$(aclocal --print-ac-dir 2>/dev/null || true)
    if [ -n "$acdir" ] && [ -f "$acdir/ax_pthread.m4" ]; then
        return 0
    fi

    for d in /usr/share/aclocal /opt/homebrew/share/aclocal /usr/local/share/aclocal; do
        if [ -f "$d/ax_pthread.m4" ]; then
            return 0
        fi
    done

    return 1
}

check_autotools() {
    ensure_libtoolize_path

    # commands required by qtbase transitive deps (libb2, libxcrypt, libsystemd) and libpq
    local commands=(autoconf automake libtoolize pkg-config gperf perl python3 flex bison)
    local missing=()

    for t in "${commands[@]}"; do
        command -v "$t" >/dev/null 2>&1 || missing+=("$t")
    done

    if ! has_autoconf_archive; then
        missing+=("autoconf-archive")
    fi

    if [ ${#missing[@]} -eq 0 ]; then
        return
    fi

    local pm=""
    if command -v brew >/dev/null 2>&1; then
        pm="brew"
    elif command -v apt-get >/dev/null 2>&1; then
        pm="apt-get"
    elif command -v dnf >/dev/null 2>&1; then
        pm="dnf"
    elif command -v pacman >/dev/null 2>&1; then
        pm="pacman"
    elif command -v zypper >/dev/null 2>&1; then
        pm="zypper"
    fi

    echo "[!] missing build tools required by qtbase/libb2/libxcrypt: ${missing[*]}"

    if [ -z "$pm" ]; then
        echo "[!] no supported package manager detected, install them manually and rerun."
        exit 1
    fi

    printf "[?] install with %s now? [y/N] " "$pm"
    read -r reply

    case "$reply" in
        [yY]*)
            local install_pkgs=()

            map_pkg() {
                local manager="$1"; shift
                local tool="$1"
                case "$manager" in
                    brew)
                        case "$tool" in
                            libtoolize) echo "libtool" ;;
                            pkg-config|pkgconf) echo "pkg-config" ;;
                            python3) echo "python" ;;
                            flex) echo "flex" ;;
                            bison) echo "bison" ;;
                            autoconf-archive) echo "autoconf-archive" ;;
                            *) echo "$tool" ;;
                        esac
                        ;;
                    apt-get)
                        case "$tool" in
                            libtoolize) echo "libtool" ;;
                            pkg-config|pkgconf) echo "pkg-config" ;;
                            python3) echo "python3" ;;
                            flex) echo "flex" ;;
                            bison) echo "bison" ;;
                            autoconf-archive) echo "autoconf-archive" ;;
                            *) echo "$tool" ;;
                        esac
                        ;;
                    dnf)
                        case "$tool" in
                            libtoolize) echo "libtool" ;;
                            pkg-config|pkgconf) echo "pkgconf-pkg-config" ;;
                            python3) echo "python3" ;;
                            flex) echo "flex" ;;
                            bison) echo "bison" ;;
                            autoconf-archive) echo "autoconf-archive" ;;
                            *) echo "$tool" ;;
                        esac
                        ;;
                    pacman)
                        case "$tool" in
                            libtoolize) echo "libtool" ;;
                            pkg-config|pkgconf) echo "pkgconf" ;;
                            python3) echo "python" ;;
                            flex) echo "flex" ;;
                            bison) echo "bison" ;;
                            autoconf-archive) echo "autoconf-archive" ;;
                            *) echo "$tool" ;;
                        esac
                        ;;
                    zypper)
                        case "$tool" in
                            libtoolize) echo "libtool" ;;
                            pkg-config|pkgconf) echo "pkg-config" ;;
                            python3) echo "python3" ;;
                            flex) echo "flex" ;;
                            bison) echo "bison" ;;
                            autoconf-archive) echo "autoconf-archive" ;;
                            *) echo "$tool" ;;
                        esac
                        ;;
                    *)
                        echo "$tool"
                        ;;
                esac
            }

            for m in "${missing[@]}"; do
                install_pkgs+=("$(map_pkg "$pm" "$m")")
            done

            case "$pm" in
                brew)
                    brew install "${install_pkgs[@]}"
                    ensure_libtoolize_path
                    ;;
                apt-get)
                    sudo apt-get update && sudo apt-get install -y "${install_pkgs[@]}"
                    ;;
                dnf)
                    sudo dnf install -y "${install_pkgs[@]}"
                    ;;
                pacman)
                    sudo pacman -Sy --needed "${install_pkgs[@]}"
                    ;;
                zypper)
                    sudo zypper install -y "${install_pkgs[@]}"
                    ;;
            esac
            ;;
        *)
            echo "[!] Please install the missing tools and rerun builder.sh"
            exit 1
            ;;
    esac

    ensure_libtoolize_path

    local remaining=()
    for t in "${commands[@]}"; do
        command -v "$t" >/dev/null 2>&1 || remaining+=("$t")
    done

    if ! has_autoconf_archive; then
        remaining+=("autoconf-archive")
    fi

    if [ ${#remaining[@]} -gt 0 ]; then
        echo "[!] Still missing required build tools: ${remaining[*]}"
        exit 1
    fi
}

check_sfml_linux_system_deps() {
    # SFML on Linux requires system X11/OpenGL/udev dev packages.
    if [ "$(uname -s)" != "Linux" ]; then
        return
    fi

    if ! command -v pkg-config >/dev/null 2>&1; then
        echo "[!] pkg-config missing; cannot check SFML system deps"
        return
    fi

    local pc_deps=(x11 xi xrandr xcursor gl udev)
    local missing_pc=()
    for dep in "${pc_deps[@]}"; do
        pkg-config --exists "$dep" || missing_pc+=("$dep")
    done

    if [ ${#missing_pc[@]} -eq 0 ]; then
        return
    fi

    local pm=""
    if command -v apt-get >/dev/null 2>&1; then
        pm="apt-get"
    elif command -v dnf >/dev/null 2>&1; then
        pm="dnf"
    elif command -v pacman >/dev/null 2>&1; then
        pm="pacman"
    elif command -v zypper >/dev/null 2>&1; then
        pm="zypper"
    fi

    echo "[!] missing SFML system dependencies (pkg-config): ${missing_pc[*]}"

    if [ -z "$pm" ]; then
        echo "[!] No supported Linux package manager detected. Install X11/OpenGL/udev dev packages and rerun."
        exit 1
    fi

    printf "[?] install required system packages with %s now? [y/N] " "$pm"
    read -r reply

    case "$reply" in
        [yY]*)
            local pkgs=()
            case "$pm" in
                apt-get)
                    pkgs=(libx11-dev libxi-dev libxrandr-dev libxcursor-dev libudev-dev libgl1-mesa-dev mesa-common-dev)
                    sudo apt-get update && sudo apt-get install -y "${pkgs[@]}"
                    ;;
                dnf)
                    pkgs=(libX11-devel libXi-devel libXrandr-devel libXcursor-devel systemd-udev mesa-libGL-devel mesa-libGLU-devel)
                    sudo dnf install -y "${pkgs[@]}"
                    ;;
                pacman)
                    pkgs=(libx11 libxi libxrandr libxcursor libgl mesa systemd)
                    sudo pacman -Sy --needed "${pkgs[@]}"
                    ;;
                zypper)
                    pkgs=(libX11-devel libXi-devel libXrandr-devel libXcursor-devel libudev-devel Mesa-libGL-devel Mesa-libGLU-devel)
                    sudo zypper install -y "${pkgs[@]}"
                    ;;
            esac
            ;;
        *)
            echo "[!] Please install the SFML system dependencies and rerun builder.sh"
            exit 1
            ;;
    esac

    # recheck after install
    missing_pc=()
    for dep in "${pc_deps[@]}"; do
        pkg-config --exists "$dep" || missing_pc+=("$dep")
    done
    if [ ${#missing_pc[@]} -gt 0 ]; then
        echo "[!] Still missing SFML system dependencies: ${missing_pc[*]}"
        exit 1
    fi
}

echo "r-type local vcpkg script"
echo ""

if [ "$INSTALL_DEPS" -eq 1 ]; then
    check_autotools
    check_sfml_linux_system_deps
fi

ROOT="$(cd "$(dirname "$0")" && pwd)"
VCPKG_DIR="$ROOT/external/vcpkg"
VCPKG_TOOLCHAIN_FILE="$VCPKG_DIR/scripts/buildsystems/vcpkg.cmake"
BUILD_DIR="$ROOT/build"

detect_package_manager() {
    if command -v apt-get >/dev/null 2>&1; then
        echo "apt-get"
    elif command -v dnf >/dev/null 2>&1; then
        echo "dnf"
    elif command -v pacman >/dev/null 2>&1; then
        echo "pacman"
    elif command -v zypper >/dev/null 2>&1; then
        echo "zypper"
    else
        echo ""
    fi
}

choose_qt_provider() {
    # default: use vcpkg Qt unless the user opts into system Qt
    USE_SYSTEM_QT="${QT_USE_SYSTEM:-}"

    # CI/non-tty: honor env override only
    if [ -z "$USE_SYSTEM_QT" ] && [ ! -t 0 ]; then
        USE_SYSTEM_QT="0"
        return
    fi

    if [ -z "$USE_SYSTEM_QT" ]; then
        echo "[?] Qt provider: system Qt (avoid moc segfaults on Fedora/GCC 15) or vcpkg Qt?"
        printf "    Choose [s]ystem / [v]cpkg (default: vcpkg): "
        read -r choice
        case "$choice" in
            s|S|system) USE_SYSTEM_QT="1" ;;
            v|V|vcpkg|"") USE_SYSTEM_QT="0" ;;
            *) USE_SYSTEM_QT="0" ;;
        esac
    fi
}

find_system_qt_prefix() {
    local candidates=(
        "/usr/lib64/cmake/Qt6"
        "/usr/lib/cmake/Qt6"
        "/usr/local/lib64/cmake/Qt6"
        "/usr/local/lib/cmake/Qt6"
        "/opt/qt6/lib64/cmake/Qt6"
        "/opt/qt6/lib/cmake/Qt6"
    )
    for d in "${candidates[@]}"; do
        if [ -f "$d/Qt6Config.cmake" ]; then
            echo "$d"
            return
        fi
    done
    echo ""
}

ensure_system_qt() {
    QT_CMAKE_DIR="$(find_system_qt_prefix)"
    if [ -n "$QT_CMAKE_DIR" ]; then
        return
    fi

    local pm
    pm=$(detect_package_manager)

    echo "[!] System Qt6 not found (Qt6Config.cmake)."
    if [ -z "$pm" ]; then
        echo "[!] Please install Qt6 dev packages manually and rerun with QT_USE_SYSTEM=1."
        exit 1
    fi

    printf "[?] install Qt6 dev packages via %s now? [y/N] " "$pm"
    read -r reply
    case "$reply" in
        [yY]*)
            case "$pm" in
                apt-get)
                    sudo apt-get update && sudo apt-get install -y qt6-base-dev qt6-base-dev-tools qt6-declarative-dev qt6-tools-dev
                    ;;
                dnf)
                    sudo dnf install -y qt6-qtbase-devel qt6-qttools-devel qt6-qtdeclarative-devel
                    ;;
                pacman)
                    sudo pacman -Sy --needed qt6-base qt6-tools qt6-declarative
                    ;;
                zypper)
                    sudo zypper install -y libqt6-qtbase-devel libqt6-qttools-devel libqt6-qtdeclarative-devel
                    ;;
            esac
            ;;
        *)
            echo "[!] Please install Qt6 dev packages or set QT_USE_SYSTEM=0 to use vcpkg Qt."
            exit 1
            ;;
    esac

    QT_CMAKE_DIR="$(find_system_qt_prefix)"
    if [ -z "$QT_CMAKE_DIR" ]; then
        echo "[!] Qt6 still not found after install. Specify Qt6_DIR manually or use vcpkg Qt."
        exit 1
    fi
}

choose_macos_triplet() {
    # if user already set VCPKG_TARGET_TRIPLET, honor it and skip prompt
    if [ -n "${VCPKG_TARGET_TRIPLET:-}" ]; then
        TRIPLET="$VCPKG_TARGET_TRIPLET"
        echo "[+] VCPKG_TARGET_TRIPLET preset to $TRIPLET"
        return
    fi

    # pick a sensible default based on host architecture
    local host_arch default_triplet
    host_arch=$(uname -m 2>/dev/null || echo unknown)
    if [ "$host_arch" = "arm64" ]; then
        default_triplet="arm64-osx"
    else
        default_triplet="x64-osx"
    fi

    # if stdin is not a TTY (CI), fall back to the default without prompting
    if [ ! -t 0 ]; then
        TRIPLET="$default_triplet"
        echo "[+] using default macOS triplet (non-interactive): $TRIPLET"
        return
    fi

    printf "Select macOS target arch: [a] arm64 / [x] x86_64 (default: %s): " "$default_triplet"
    read -r choice
    case "$choice" in
        a|A|arm64) TRIPLET="arm64-osx" ;;
        x|X|x86_64|x64|intel) TRIPLET="x64-osx" ;;
        ""|*) TRIPLET="$default_triplet" ;;
    esac
    echo "[+] macOS vcpkg triplet set to $TRIPLET"
}

OS="$(uname -s)"
case "$OS" in
    Linux)   TRIPLET=${VCPKG_TARGET_TRIPLET:-x64-linux} ;;
    Darwin)  TRIPLET=${VCPKG_TARGET_TRIPLET:-x64-osx} ;;
    MINGW*|MSYS*|CYGWIN*) TRIPLET=${VCPKG_TARGET_TRIPLET:-x64-windows} ;;
    *)       TRIPLET=${VCPKG_TARGET_TRIPLET:-x64-linux} ;;
esac

# offer macOS users a choice between Intel (x86_64) and Apple Silicon (arm64) builds.
if [ "$OS" = "Darwin" ]; then
    choose_macos_triplet
fi

if [ "$OS" = "Linux" ] && ! command -v dlltool >/dev/null 2>&1; then
    export DLLTOOL="$(command -v true)"
fi

if command -v ninja >/dev/null 2>&1; then
    GEN="-G Ninja"
else
    GEN=""
fi

sleep 1
echo "[+] checking vcpkg directory..."
echo ""

# ensure vcpkg submodule exists
if [ ! -d "$VCPKG_DIR" ]; then
    echo "[!] vcpkg directory missing, fetching submodule..."
    git submodule update --init --recursive
fi

# ensure bootstrap script exists
if [ ! -f "$VCPKG_DIR/bootstrap-vcpkg.sh" ]; then
    echo "[!] bootstrap-vcpkg.sh missing, refetching submodule..."
    git submodule update --init --recursive
fi

# bootstrap if needed
if [ ! -f "$VCPKG_DIR/vcpkg" ]; then
    echo "[false] vcpkg not bootstrapped, bootstrapping now..."
    (cd "$VCPKG_DIR" && ./bootstrap-vcpkg.sh)
else
    echo "[true] vcpkg already bootstrapped"
fi

if [ "$INSTALL_DEPS" -eq 1 ]; then
    echo ""
    echo "[+] installing dependencies using vcpkg (may take a while)"
    echo ""

    "$VCPKG_DIR/vcpkg" install "sfml:$TRIPLET"
    echo ""
    echo "sfml installed"
    echo "^^^^"
    echo ""

    "$VCPKG_DIR/vcpkg" install "asio:$TRIPLET"
    echo ""
    echo "asio installed"
    echo "^^^^"
    echo ""

    "$VCPKG_DIR/vcpkg" install "nlohmann-json:$TRIPLET"
    echo ""
    echo "nlohmann-json installed"
    echo "^^^^"
    echo ""

    "$VCPKG_DIR/vcpkg" install "boost-multiprecision:$TRIPLET"
    echo ""
    echo "boost-multiprecision installed"
    echo "^^^^"
    echo ""
else
    echo "[+] skipping vcpkg dependency install (--no-deps)"
fi

choose_qt_provider
QT_CMAKE_DIR=""
if [ "$USE_SYSTEM_QT" = "1" ]; then
    ensure_system_qt
    echo "[+] using system Qt6 at $QT_CMAKE_DIR"
else
    if [ "$INSTALL_DEPS" -eq 1 ]; then
        "$VCPKG_DIR/vcpkg" install "qtbase:$TRIPLET"
        echo ""
        echo "qtbase installed"
        echo "^^^^"
        echo ""
    else
        echo "[+] skipping qtbase install (--no-deps)"
    fi
fi

if [ ! -f "$VCPKG_TOOLCHAIN_FILE" ]; then
    echo "[!] vcpkg toolchain not found at $VCPKG_TOOLCHAIN_FILE"
    echo "[!] run builder.sh without --no-deps to initialize vcpkg"
    exit 1
fi

if [ "$CLEAN_BUILD" -eq 1 ]; then
    rm -rf "$BUILD_DIR"
fi

if [ "$CONFIGURE" -eq 1 ]; then
    echo "[+] configuring CMake..."
    echo ""
    cmake -B "$BUILD_DIR" -S "$ROOT" \
        -DCMAKE_TOOLCHAIN_FILE="$VCPKG_TOOLCHAIN_FILE" \
        -DVCPKG_TARGET_TRIPLET="$TRIPLET" \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        ${QT_CMAKE_DIR:+-DQt6_DIR="$QT_CMAKE_DIR"} \
        $GEN
fi

if [ "$BUILD" -eq 1 ]; then
    if [ ! -d "$BUILD_DIR" ]; then
        echo "[!] build directory missing. Run without --build-only or pass --configure-only first."
        exit 1
    fi

    if [ "$BUILD_ALL" -eq 1 ] || [ ${#BUILD_TARGETS[@]} -eq 0 ]; then
        echo "[+] building project..."
        cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --parallel
    else
        echo "[+] building targets: ${BUILD_TARGETS[*]}"
        cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --parallel --target "${BUILD_TARGETS[@]}"
    fi

    echo ""
    echo "built successfully"
    echo "binaries: ./build/src/"
    echo ""
else
    echo ""
    echo "configured successfully"
    echo "build dir: ./build"
    echo ""
fi

