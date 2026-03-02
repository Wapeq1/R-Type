#!/usr/bin/env bash
set -euo pipefail

echo "r-type local runner"
echo

OS_NAME="$(uname -s)"
if [ "$OS_NAME" = "Linux" ]; then
  export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-xcb}"
  export QT_X11_NO_MITSHM="${QT_X11_NO_MITSHM:-1}"
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# defaults
SERVER_PORT="${R_TYPE_SERVER_PORT:-8080}"

# try common vcpkg triplets
VCPKG=""
for triplet in arm64-osx arm64-osx-release x64-osx x64-osx-release x64-linux x64-linux-release; do
  if [ -d "$ROOT/external/vcpkg/installed/$triplet" ]; then
    VCPKG="$ROOT/external/vcpkg/installed/$triplet"
    break
  fi
done

if [ -z "$VCPKG" ]; then
  echo "[!] could not find vcpkg installed triplet under $ROOT/external/vcpkg/installed"
  echo "    expected one of: arm64-osx, x64-osx, x64-linux (and -release variants)"
  exit 1
fi

# binaries
LOBBY_BIN="$ROOT/build/src/Tools/Network/Lobby/LobbyClient/Release" # Deprecated
CLIENT_BIN="$ROOT/build/src/app/Client/Release"
SERVER_BIN="$ROOT/build/src/app/Server/Release"
# fallback for single-config generators
[ -x "$ROOT/build/src/Tools/Lobby/LobbyClient/RTypeLobbyClient" ] && LOBBY_BIN="$ROOT/build/src/Tools/Lobby/LobbyClient"
[ -x "$ROOT/build/src/app/Client/rtype_client.app/Contents/MacOS/rtype_client" ] && CLIENT_BIN="$ROOT/build/src/app/Client/rtype_client.app/Contents/MacOS"
[ -x "$ROOT/build/src/app/Client/rtype_client" ] && CLIENT_BIN="$ROOT/build/src/app/Client"
[ -x "$ROOT/build/src/app/Server/rtype_server" ] && SERVER_BIN="$ROOT/build/src/app/Server"

VCPKG_BIN="$VCPKG/bin"
QT_PLUGINS=""
if [ -d "$VCPKG/Qt6/plugins" ]; then
  QT_PLUGINS="$VCPKG/Qt6/plugins"
fi

# if Qt was provided by the system (Fedora, gcc 15) we still want to discover plugins
SYSTEM_QT_PLUGINS=""
for d in /usr/lib64/qt6/plugins /usr/lib/qt6/plugins /usr/local/lib64/qt6/plugins /usr/local/lib/qt6/plugins; do
  if [ -d "$d" ]; then
    SYSTEM_QT_PLUGINS="$d"
    break
  fi
done

# Qt plugin paths (late, after bins are set)
QT_PLUGIN_PATH_COMBINED="$CLIENT_BIN/plugins:$CLIENT_BIN/platforms:$LOBBY_BIN/plugins:$LOBBY_BIN/platforms"
[ -d "$ROOT/build/src/app/Client/rtype_client.app/Contents/PlugIns" ] && QT_PLUGIN_PATH_COMBINED="$QT_PLUGIN_PATH_COMBINED:$ROOT/build/src/app/Client/rtype_client.app/Contents/PlugIns"
[ -n "$QT_PLUGINS" ] && QT_PLUGIN_PATH_COMBINED="$QT_PLUGIN_PATH_COMBINED:$QT_PLUGINS"
[ -n "$SYSTEM_QT_PLUGINS" ] && QT_PLUGIN_PATH_COMBINED="$QT_PLUGIN_PATH_COMBINED:$SYSTEM_QT_PLUGINS"

PLATFORM_PLUGIN_PATH=""
if [ -n "$QT_PLUGINS" ] && [ -d "$QT_PLUGINS/platforms" ]; then
  PLATFORM_PLUGIN_PATH="$QT_PLUGINS/platforms"
elif [ -n "$SYSTEM_QT_PLUGINS" ] && [ -d "$SYSTEM_QT_PLUGINS/platforms" ]; then
  PLATFORM_PLUGIN_PATH="$SYSTEM_QT_PLUGINS/platforms"
fi

export PATH="$CLIENT_BIN:$LOBBY_BIN:$VCPKG_BIN:$PATH"
LD_BASE="$CLIENT_BIN:$LOBBY_BIN:$VCPKG/lib:$VCPKG/lib/manual-link"

if [ -d /lib64 ]; then
  LD_BASE="/lib64:$LD_BASE"
fi
export LD_LIBRARY_PATH="$LD_BASE:${LD_LIBRARY_PATH:-}"
export QT_PLUGIN_PATH="$QT_PLUGIN_PATH_COMBINED"
[ -n "$PLATFORM_PLUGIN_PATH" ] && export QT_QPA_PLATFORM_PLUGIN_PATH="$PLATFORM_PLUGIN_PATH"

server_pid=""
cleanup() {
  if [ -n "$server_pid" ] && kill -0 "$server_pid" 2>/dev/null; then
    kill "$server_pid" 2>/dev/null || true
    wait "$server_pid" 2>/dev/null || true
  fi
}
trap cleanup EXIT INT TERM

check_port_free() {
  local port="$1"
  if command -v ss >/dev/null 2>&1; then
    if ss -ltn "sport = :$port" 2>/dev/null | grep -q ":$port"; then
      return 1
    fi
  elif command -v lsof >/dev/null 2>&1; then
    if lsof -i TCP:"$port" -sTCP:LISTEN >/dev/null 2>&1; then
      return 1
    fi
  elif command -v netstat >/dev/null 2>&1; then
    if netstat -tln 2>/dev/null | grep -q ":$port"; then
      return 1
    fi
  fi
  return 0
}

kill_listeners() {
  local port="$1"
  # lsof first (works on macOS/Linux)
  if command -v lsof >/dev/null 2>&1; then
    local pids
    pids=$(lsof -t -iTCP:"$port" -sTCP:LISTEN 2>/dev/null | tr '\n' ' ')
    if [ -n "$pids" ]; then
      echo "[*] Killing PIDs: $pids on port $port"
      kill $pids 2>/dev/null || true
      sleep 1
    fi
  elif command -v ss >/dev/null 2>&1; then
    # ss with -p requires root sometimes; best effort
    ss -ltnp "sport = :$port" 2>/dev/null | awk 'NR>1 {print $NF}' | tr ',' '\n' | sed -n 's/pid=\\([0-9]*\\).*/\\1/p' | while read -r pid; do
      [ -n "$pid" ] && kill "$pid" 2>/dev/null || true
    done
    sleep 1
  fi
}

ensure_port_free() {
  local port="$1"
  local user_forced="${R_TYPE_SERVER_PORT:-}"
  if check_port_free "$port"; then
    return
  fi
  echo "[!] Port $port appears in use."
  if [ -t 0 ]; then
    if [ -n "$user_forced" ]; then
      printf "[?] Port %s forced by R_TYPE_SERVER_PORT. [k]ill owner / [a]bort (default: abort): " "$port"
      read -r ans
      case "$ans" in
        k|K)
          kill_listeners "$port"
          if ! check_port_free "$port"; then
            echo "[!] Port still busy after kill attempt."
            exit 1
          fi
          return
          ;;
        *)
          exit 1
          ;;
      esac
    else
      printf "[?] Choose: [k]ill owner and reuse %s / [f]ind free port / [a]bort (default: find free): " "$port"
      read -r ans
      case "$ans" in
        k|K)
          kill_listeners "$port"
          if ! check_port_free "$port"; then
            echo "[!] Port still busy after kill attempt."
            exit 1
          fi
          return
          ;;
        a|A)
          exit 1
          ;;
        *)
          local candidate="$port"
          while ! check_port_free "$candidate"; do
            candidate=$((candidate + 1))
          done
          echo "[*] Switching to free port $candidate."
          SERVER_PORT="$candidate"
          return
          ;;
      esac
    fi
  else
    # non-interactive: respect forced port or fail
    echo "[!] Non-interactive shell; cannot prompt."
    exit 1
  fi
}

mode="${1:-all}"
case "$mode" in
  all)
    ensure_port_free "$SERVER_PORT"
    "$SERVER_BIN/rtype_server" -p "$SERVER_PORT" &      # start server in background
    server_pid=$!
    sleep 1
    "$CLIENT_BIN/rtype_client"
    ;;
  server)
    ensure_port_free "$SERVER_PORT"
    exec "$SERVER_BIN/rtype_server" -p "$SERVER_PORT"
    ;;
  client)
    exec "$CLIENT_BIN/rtype_client"
    ;;
  lobby)
    echo "[*] Launching Lobby via rtype_client..."
    exec "$CLIENT_BIN/rtype_client"
    ;;
  *)
    echo "Usage: run.sh [all|server|client|lobby]"
    exit 1
    ;;
esac
